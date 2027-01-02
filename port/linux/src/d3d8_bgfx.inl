/*
D3D8_BGFX.INL

A test renderer: the Xbox Direct3D 8 device drawn with bgfx instead of
OpenGL, so that each platform can draw with its own API: Metal on macOS,
Vulkan on Windows and Linux, and on Windows Direct3D 11 when display.renderer
= "d3d11" asks for it (for testing). display.renderer = "bgfx" (HALO_RENDERER=bgfx)
chooses it at start-up, in every 64-bit desktop build (configure.py
--without-bgfx leaves it out); when bgfx cannot start, the game draws with
OpenGL as usual (platform_video_reopen_for_gl). It is part of
d3d8_gl.c, included at its end, and shares the device's state: what the game
sets through the XDK's inline functions and the entry points above is read at
each draw, as the OpenGL path reads it. OpenGL is never initialized while it
runs (gl_ready stays FALSE), so the OpenGL path's entry points do nothing.

The idea of drawing the Xbox's Direct3D through bgfx comes from Theseus by
Milenko (UIX Desktop), whose desktop renderer does it for the dashboard. The
game cannot use Theseus's precompiled fixed-function shaders, though: its
vertex shaders are Xbox microcode and its pixel shaders register combiner
states, translated at run time (nv2a_vsh.c, nv2a_psh.c). Their GLSL is
rewritten for Vulkan's rules (bg_vulkan_glsl) and compiled to SPIR-V with
glslang; Vulkan takes the SPIR-V, and on macOS SPIRV-Cross turns it into
Metal's shading language. Either goes to bgfx in its shader container, which
is kept on disk by the GLSL's hash, so a shader is translated once.

The frame is bgfx views, in order: each target change, clear after draws,
viewport move or copy into a texture starts the next view. Render targets
are bgfx textures found by the surface's address, as the OpenGL path's are
(render_target_get), and a texture at a target's address samples it.
Visibility tests are bgfx occlusion queries (counting samples). bgfx has no depth bias, depth range or stencil write
mask of its own: the depth range is applied in the vertex shader, a biased
draw's pixel shader writes its depth offset as polygon offset does, and the
stencil write mask rides in the back stencil's read mask, as bgfx reads it. The port's own pictures
(the high-res text and HUD, menu art, the overlay) are bgfx textures too.
*/

#include <SDL3/SDL.h>
#include <bgfx/c99/bgfx.h>
#include <glslang/Include/glslang_c_interface.h>
#include <glslang/Public/resource_limits_c.h>
#if defined(__APPLE__) || defined(_WIN32)
#include "spirv_cross_c.h"
#endif

#include "hud_hires.h"
#include "menu_files.h"
#include "text_hires.h"
#include "ui_overlay_cellwall.h"
#ifdef HALO_OPENXR
#include "vr_openxr.h"
/* Same-thread submission result from the existing Vulkan queue (bgfx patch). */
extern int bgfx_vk_openxr_finish_frame(void);
#endif

/* a 2D copy of width x height from the source's top left (mip level) to the
destination's (bgfx's texture regions) */
static void bg_blit_2d(bgfx_view_id_t view, bgfx_texture_handle_t destination, uint8_t level,
	bgfx_texture_handle_t source, uint16_t width, uint16_t height)
{
	bgfx_texture_region_t to = { 0 }, from = { 0 };

	if (!BGFX_HANDLE_IS_VALID(destination) || !BGFX_HANDLE_IS_VALID(source))
		return;

	to.handle = destination;
	to.mip = level;
	to.width = width;
	to.height = height;
	to.depth = 1;
	from.handle = source;
	from.width = width;
	from.height = height;
	from.depth = 1;
	bgfx_blit(view, &to, &from);
}

/* a read-back of the texture's top mip level into data */
static uint32_t bg_read_texture(bgfx_texture_handle_t texture, void *data)
{
	bgfx_texture_region_t region = { 0 };

	if (!BGFX_HANDLE_IS_VALID(texture))
		return 0;
	region.handle = texture;
	region.depth = 1;
	return bgfx_read_texture(&region, data);
}

SDL_Window *platform_sdl_window(void);

BOOL xgpu_bgfx;

/* the backend bgfx draws with: Vulkan (Windows, Linux) takes SPIR-V and
its uniforms' table, Metal (macOS) its own language, which it reflects */
static BOOL bg_vulkan;
/* Direct3D 11 (Windows, with display.renderer = "d3d11"): the shaders as Metal's GLSL, through SPIRV-Cross to HLSL and
d3dcompiler_47 to DXBC (bg_hlsl, bg_dxbc), in the container Vulkan's go in */
static BOOL bg_d3d11;

#define BG_SHADER_BUCKETS 1024
#define BG_TEXTURE_BUCKETS 4096
#define BG_TARGET_BUCKETS 256
/* views a frame may use (bgfx allows 4096); the last is the present's */
#define BG_MAXIMUM_VIEWS 1023
/* each staged vertex is all sixteen input registers, four floats each */
#define BG_VERTEX_BYTES (XGPU_VERTEX_ATTRIBUTE_COUNT * 16)
/* the vertex cache: its buckets, the most it holds, how long an unused
range stays and how a range the game keeps rewriting is left to stream
(as the OpenGL path's mirror: rewrites no more than BG_VERTEX_REWRITE_FRAMES
apart, BG_VERTEX_VOLATILE_REWRITES in a row, stream for
BG_VERTEX_VOLATILE_FRAMES) */
#define BG_VERTEX_BUCKETS 4096
#define BG_VERTEX_CACHE_BUDGET (512UL << 20)
#define BG_VERTEX_EVICTIONS_PER_FRAME 64
#define BG_VERTEX_UNUSED_FRAMES 300
#define BG_VERTEX_VULKAN_TRIM_FRAMES 64
#define BG_VERTEX_REWRITE_FRAMES 2
#define BG_VERTEX_VOLATILE_REWRITES 4
#define BG_VERTEX_VOLATILE_FRAMES 600
/* Metal's uniform space a frame (bgfx built with 32 MB), less a margin:
draws past it are skipped rather than overrun it */
#define BG_UNIFORM_BUDGET ((32UL << 20) - (1UL << 20))

/* the frame's transient vertices the scene leaves for the overlay
(xgpu_bgfx_overlay_draw), drawn after it at the present: 1 MB, in the
scene's vertices. A busy view that used them all up took the overlay's
screens and text with it */
#define BG_OVERLAY_RESERVE_VERTICES ((1UL << 20) / BG_VERTEX_BYTES)
/* Leave room for native meters, reticles, text and widgets as well as the
 * desktop overlay. This reserves capacity in the existing frame buffers. */
#define BG_HUD_RESERVE_VERTICES 1024
#define BG_HUD_RESERVE_INDICES 8192
/* The ordinary transient path is unchanged. Limit exceptional upload bytes
 * and handles so repeated pressure cannot flood the render thread. */
#define BG_GEOMETRY_SPILL_BYTES (16UL << 20)
#define BG_GEOMETRY_SPILL_DRAWS 256
/* occlusion queries, used as a ring (bgfx built with 4096) */
#define BG_QUERY_COUNT 4096
#define BG_COMPOSITE_LEVELS 16
/* frames until a visibility test's queries have their results (bgfx's
frame latency, 3, and the frame that reads them) */
#define BG_QUERY_LATENCY 5
/* a slot's tests waiting for their results (the game tests each again every
frame) */
#define BG_TESTS_PENDING 8

/* ---------- uniforms

The translators' uniforms, each a bgfx uniform of the same name. bgfx's
Metal renderer knows only vec4 (and matrix) members, so a float or a
shorter vector becomes a vec4 named <name>_v4 (bg_vulkan_glsl). */

static struct draw_uniforms bg_uniforms;
/* the viewport's depth range (x MinZ, y MaxZ - MinZ), and a biased draw's
offset (x slope factor, y constant in depth units) */
static float bg_depth_range[4], bg_depth_bias[4];
/* The same native light registers prepare_draw uploads for OpenGL. */
/* display.glow's bloom textures (bg_glow): half the back buffer's size, then
halved again for each (modern_lighting.c's BLOOM_LEVELS) */
#define BG_GLOW_LEVELS 7
static float bg_model_lights[XGPU_MODEL_LIGHT_COUNT][4];
/* an OpenSauce map's model shader extensions' values for the draw
(bg_opensauce_model_update; nv2a_psh.c's os_model) */
#define BG_OPENSAUCE_MODEL_ROWS 8
static float bg_opensauce_model[BG_OPENSAUCE_MODEL_ROWS][4];

#define BG_OPENSAUCE_STAGE 8 /* stages 6-7 are Forerunner plasma */

static const struct
{
	const char *name;
	const float *source;
	unsigned short count;
	unsigned short components;
} bg_uniform_sources[] =
{
	{ "c", &device.constants[0][0], XGPU_VERTEX_CONSTANT_COUNT, 4 },
	{ "viewport_scale", bg_uniforms.viewport_scale, 1, 4 },
	{ "viewport_offset", bg_uniforms.viewport_offset, 1, 4 },
	{ "point_size_v4", &bg_uniforms.point_size, 1, 1 },
	{ "screen_offset_v4", &bg_uniforms.screen_offset, 1, 1 },
	{ "ps_c0", &bg_uniforms.ps_c0[0][0], 8, 4 },
	{ "ps_c1", &bg_uniforms.ps_c1[0][0], 8, 4 },
	{ "ps_final_c0", bg_uniforms.ps_final_c0, 1, 4 },
	{ "ps_final_c1", bg_uniforms.ps_final_c1, 1, 4 },
	{ "fog_color", bg_uniforms.fog_color, 1, 4 },
	{ "fog_parameters", bg_uniforms.fog_parameters, 1, 4 },
	{ "alpha_reference_v4", &bg_uniforms.alpha_reference, 1, 1 },
	{ "bump_matrix", &bg_uniforms.bump_matrix[0][0], 4, 4 },
	{ "bump_luminance", &bg_uniforms.bump_luminance[0][0], 4, 4 },
	{ "texture_scale", &bg_uniforms.texture_scale[0][0], 4, 4 },
	{ "texture_lod_bias", bg_uniforms.texture_lod_bias, 1, 4 },
	{ "depth_range", bg_depth_range, 1, 4 },
	{ "depth_bias", bg_depth_bias, 1, 4 },
	{ "model_lights", &bg_model_lights[0][0], XGPU_MODEL_LIGHT_COUNT, 4 },
	{ "os_model", &bg_opensauce_model[0][0], BG_OPENSAUCE_MODEL_ROWS, 4 },
};
#define BG_UNIFORM_COUNT (sizeof(bg_uniform_sources) / sizeof(bg_uniform_sources[0]))
#define BG_UNIFORM_OPENSAUCE_MODEL (BG_UNIFORM_COUNT - 1)

/* the varyings, at the same locations in both stages */
static const char *const bg_varyings[] =
{
	"xD0", "xD1", "xB0", "xB1", "xT0", "xT1", "xT2", "xT3", "xFog", "xWorldNormal", "xWorldPosition",
#if defined(HALO_HALO2) && !defined(HALO_GLES)
	/* (a Halo 3 object material's: nv2a_vsh.c's nv2a_vertex_extra_output) */
	"xVertexExtra",
	/* (Halo 2 mode's model passes': the lights' and eye's directions,
	h2_materials_render.c) */
	"xL0", "xL1", "xE",
#endif
};
/* their types, as the translators declare them */
static const char *const bg_varying_types[] =
{
	"vec4", "vec4", "vec4", "vec4", "vec4", "vec4", "vec4", "vec4", "float", "vec4", "vec3",
#if defined(HALO_HALO2) && !defined(HALO_GLES)
	"vec2",
	"vec3", "vec3", "vec3",
#endif
};

/* the input registers v0 to v15 as bgfx's attributes, which its Metal
renderer finds by these names */
static const char *const bg_attribute_names[XGPU_VERTEX_ATTRIBUTE_COUNT] =
{
	"a_position", "a_normal", "a_tangent", "a_bitangent", "a_color0", "a_color1", "a_color2", "a_color3",
	"a_indices", "a_weight", "a_texcoord0", "a_texcoord1", "a_texcoord2", "a_texcoord3", "a_texcoord4", "a_texcoord5",
};

/* bg_shader_get's variants */
enum
{
	/* a pixel shader that offsets its depth (bg_vulkan_glsl) */
	_bg_shader_depth_bias = 1,
};

#if defined(HALO_HALO2) && !defined(HALO_GLES)
#define BG_STAGES 16
#endif
struct bg_shader
{
	struct bg_shader *next;
	Uint64 hash;
	bgfx_shader_handle_t shader;
	/* its uniform block's bytes, which Metal copies at each draw */
	unsigned long uniform_size;
#if defined(HALO_HALO2) && !defined(HALO_GLES) && defined(HALO_SHADER_PREP)
	uint32_t sampler_types;
#endif
	BOOL fragment, failed;
	/* while a compiler thread makes it (bg_shader_ready): its job, and
	(under bg_jobs.lock) the code it made (Metal source, or Vulkan's
	shader container) and its bytes, or why it failed */
	struct bg_shader_job *job;
	BOOL done;
	char *code;
	unsigned long code_size;
	char *error;
};

struct bg_fragment
{
	struct bg_fragment *next;
	unsigned long hash;
	struct nv2a_pixel_shader_key key;
	int flags;
	struct bg_shader *shader;
};

struct bg_program
{
	struct bg_program *next;
	struct bg_shader *vertex, *fragment;
	bgfx_program_handle_t program;
#ifdef HALO_SHADER_PREP
	/* the map whose shader key list has it (d3d8_shader_prep.inl) */
	unsigned long noted;
	unsigned long pipeline_map;
	uint64_t recent_pipelines[8];
	unsigned int recent_pipeline_count, recent_pipeline_next;
#endif
};

/* Milenko, ChupathingyCE 84c347bcc3 (#3504). Only an exact cache-key
 * match can reuse the page scan. Take the serial before scanning so a
 * concurrent write invalidates it. Rescan on a new frame too: the Win32
 * write handler increments the serial before publishing the page stamp. */
struct bg_page_watch
{
	unsigned long serial, frame, generation;
};

static BOOL bg_page_watch_hit(const struct bg_page_watch *watch, unsigned long serial, unsigned long frame)
{
	return serial && watch->serial == serial && watch->frame == frame;
}

/* Force a fresh upload across wrap. An old high stamp on one page can
 * hide a newer low stamp on another in the range's numeric maximum. */
static BOOL bg_page_watch_store(struct bg_page_watch *watch, unsigned long serial, unsigned long frame,
	unsigned long generation)
{
	BOOL refresh = !serial || !watch->serial || serial < watch->serial ||
		generation > serial || watch->generation > serial;

	watch->serial = serial;
	watch->frame = frame;
	watch->generation = generation;
	return refresh;
}

struct bg_texture
{
	struct bg_texture *next;
	DWORD data, format_word, size_word;
	unsigned long palette_hash;
	unsigned long address, size, generation;
	struct bg_page_watch watch;
	struct xgpu_texture_description description;
	bgfx_texture_handle_t texture;
	BOOL created, mipmapped, failed;
	/* the frame it was last bound in: a change after that is a new
	texture, so the frame's earlier draws keep what they drew with */
	unsigned long used_frame;
	/* the high-res HUD texture drawn in its place (hud_hires.h), or -1, as
	of its settings' changes */
	long override;
	unsigned long override_settings;
};

/* a render target: a surface's address, its size and kind, at a scale */
struct bg_target
{
	struct bg_target *next;
	DWORD data;
	unsigned long width, height, pixel_width, pixel_height;
	float scale[2];
	BOOL depth, fresh;
	BOOL readable;
	BOOL screen_buffer;
	bgfx_texture_format_t format;
	/* samples a pixel (0: not multisampled; bg_screen_samples) */
	int samples;
	bgfx_texture_handle_t texture;
	unsigned long last_rendered, written;
};

struct bg_framebuffer
{
	struct bg_framebuffer *next;
	uint16_t color, depth;
	bgfx_frame_buffer_handle_t handle;
};

#ifdef HALO_OPENXR
/* One imported texture per runtime image. Optional MSAA uses bgfx's
 * ordinary resolve path and a bounded pair of owned eye targets. */
struct bg_openxr_image
{
	struct bg_openxr_image *next;
	uint64_t handle;
	int bgra;
	struct bg_target target;
};
static struct
{
	struct bg_openxr_image *images, *current, *eye[2];
	struct bg_target msaa[2], *draw_target;
	int begun, rendering_eye, rendered[2], failed;
	int menu_requested, menu_rendered, cinematic;
	const float *hud_transform;
	bgfx_texture_handle_t scope_texture;
	float menu_aspect;
} bg_openxr;
#endif

/* a texture the game renders one level at a time (the water's ripples), its
levels' targets copied into one mipmapped texture */
struct bg_composite
{
	struct bg_composite *next;
	DWORD data;
	unsigned long width, height, levels;
	bgfx_texture_handle_t texture;
	uint16_t sources[BG_COMPOSITE_LEVELS];
	unsigned long written[BG_COMPOSITE_LEVELS];
	/* One bit per authored level. Gaps are generated from the nearest
	   larger level, without overwriting a smaller authored target. */
	unsigned long rendered_mask;
	bgfx_texture_handle_t scratch[BG_COMPOSITE_LEVELS];
	bgfx_frame_buffer_handle_t scratch_framebuffer[BG_COMPOSITE_LEVELS], level_framebuffer[BG_COMPOSITE_LEVELS];
	/* the frame the levels were last made for, and whether they were */
	unsigned long filled_frame;
	BOOL filled;
};

static struct
{
	BOOL ready;
	SDL_Window *window;
	/* the depth buffers' format, the first of bg_depth_formats the renderer
	draws into, and whether it has a stencil (bg_formats_choose) */
	bgfx_texture_format_t depth_format;
	BOOL depth_stencil;
	/* display.glow's bloom (bg_glow): its programs (bright, down, up,
	combine) and uniform, its copy of the back buffer (of the back buffer's
	format and size) and its levels, made for that size */
	bgfx_program_handle_t glow_programs[4];
	bgfx_uniform_handle_t glow;
	bgfx_texture_handle_t glow_copy;
	bgfx_texture_format_t glow_format;
	bgfx_texture_handle_t glow_levels[BG_GLOW_LEVELS];
	bgfx_frame_buffer_handle_t glow_framebuffers[BG_GLOW_LEVELS];
	unsigned long glow_width, glow_height;
	/* (they could not all be made at glow_width x glow_height: no bloom
	until the back buffer's size or format changes) */
	BOOL glow_failed;
	bgfx_vertex_layout_t layout;
	bgfx_uniform_handle_t uniforms[BG_UNIFORM_COUNT];
	bgfx_uniform_handle_t samplers[4];
#if defined(HALO_HALO2) && !defined(HALO_GLES)
	bgfx_uniform_handle_t material_samplers[BG_STAGES - 4];
	bgfx_uniform_handle_t h2u;
#endif
	/* GulchCE's existing model falloff and visibility fields, units 6/7. */
	bgfx_uniform_handle_t plasma_uniforms[4], plasma_samplers[2];
	/* OpenSauce's model shader extensions' (BG_OPENSAUCE_STAGE) */
	bgfx_uniform_handle_t opensauce_samplers[NUMBER_OF_OPENSAUCE_MODEL_TEXTURES];
	bgfx_texture_handle_t plasma_white;
	unsigned long frame;

	/* the window's pixels, as bgfx's back buffer was last reset to */
	int window_width, window_height;
	unsigned long reset_flags;

	/* the bound targets: their frame buffer, pixels a unit and pixels */
	struct bg_target *target_color, *target_depth;
	bgfx_frame_buffer_handle_t framebuffer;
	float target_scale[2];
	unsigned long target_width, target_height;
	int target_samples;
	unsigned long write_serial;

	/* the frame's views: the one being drawn, its frame buffer and
	rectangle, whether it has drawn or cleared yet, and the copies the next
	one starts with */
	unsigned short view;
	bgfx_frame_buffer_handle_t view_framebuffer;
	unsigned short view_rect[4];
	BOOL view_used;
	unsigned short present_view;

	bgfx_texture_handle_t blank, blank_cube, blank_volume;
	/* (1x1 white: a clear of some color channels, bg_clear_channels) */
	bgfx_texture_handle_t white;
	bgfx_texture_handle_t loading_picture;
	long loading_width, loading_height;
	struct bg_shader *shaders[BG_SHADER_BUCKETS];
	/* Render thread only, while resolving the stages of an actual draw. */
	BOOL selecting_draw;
	struct bg_fragment *fragments[BG_SHADER_BUCKETS];
	struct bg_program *programs[BG_SHADER_BUCKETS];
	struct bg_texture *textures[BG_TEXTURE_BUCKETS];
	struct bg_target *targets[BG_TARGET_BUCKETS];
	struct bg_framebuffer *framebuffers;
	struct bg_composite *composites;
	bgfx_program_handle_t blit, crt, copy;
	bgfx_uniform_handle_t crt_parameters[3];
	bgfx_uniform_handle_t output_gamma;
	/* One source copy, shared in view order across windows/eyes. Resizing
	 * retires the old handles through bgfx, rather than growing a cache. */
	bgfx_texture_handle_t post_texture;
	bgfx_frame_buffer_handle_t post_framebuffer;
	unsigned long post_width, post_height;
	bgfx_texture_format_t post_format;
	bgfx_uniform_handle_t fxaa_metrics, fxaa_bounds, fxaa_sampler;
	struct bg_shader *fxaa_vertex, *fxaa_fragment;
	bgfx_uniform_handle_t hdr_tone;
	struct bg_shader *hdr_fragment;
	BOOL hdr_failed;
#if defined(HALO_HALO2) && !defined(HALO_GLES)
	BOOL wide_targets;
	/* Halo 2's own bloom over a Halo 2 level (bg_h2_bloom, h2_bloom.c's
	halo_bloom_pass): its programs (threshold, blur, composite) and
	uniform, its copy of the back buffer and its four targets (480 lines,
	half, and two of a quarter), made for the back buffer's size */
	bgfx_program_handle_t h2_bloom_programs[3];
	/* (LIGHTING "max"'s corners' shade, bg_h2_occlusion) */
	bgfx_program_handle_t h2_occlusion_program;
	bgfx_uniform_handle_t h2_bloom;
	bgfx_texture_handle_t h2_bloom_copy, h2_bloom_textures[4];
	bgfx_frame_buffer_handle_t h2_bloom_framebuffers[4];
	unsigned long h2_bloom_width, h2_bloom_height;
	bgfx_texture_format_t h2_bloom_format;
	BOOL h2_bloom_failed;
#endif
	/* the quads that are drawn every frame, kept out of the frame's transient
	vertices: when a busy view used those up, the present drew only its
	clear, and the whole window went black (#1047). The present's is the
	picture's letterboxed corners, written again when they change; a
	channel clear's covers its view */
	bgfx_dynamic_vertex_buffer_handle_t present_quad;
	float present_quad_corner[2];
	bgfx_vertex_buffer_handle_t full_quad;

	/* the visibility tests: the queries of the one running, and each slot's
	latest, its count (in the game's pixels) and its target's pixels per
	game pixel */
	bgfx_occlusion_query_handle_t queries[BG_QUERY_COUNT];
	unsigned long query_next;
	BOOL test_active;
	unsigned long test_first, test_count;
	struct
	{
		/* its tests still waiting for their queries, oldest first */
		struct
		{
			unsigned long first, count, frame;
			float area;
			/* the test's number (D3DDevice_EndVisibilityTest) */
			unsigned long number;
		} pending[BG_TESTS_PENDING];
		unsigned char pending_count;
		UINT known;
		/* the number of the test known is of (0: none yet) */
		unsigned long known_number;
	} tests[VISIBILITY_TEST_SLOTS];

	/* the overlay's (xgpu_bgfx_overlay_draw) */
	bgfx_program_handle_t overlay;
	bgfx_vertex_layout_t overlay_layout;
	bgfx_texture_handle_t overlay_atlas, overlay_icons, overlay_picture, overlay_plasma, overlay_medals;
	bgfx_uniform_handle_t overlay_uniforms[5], overlay_samplers[5];
	BOOL overlay_medals_ready;
	/* (which of ui_overlay.c's atlases it is) */
	int overlay_medals_serial;
	int overlay_picture_serial, overlay_plasma_serial;
	BOOL overlay_failed;

	/* vertices converted once and kept on the GPU (bg_vertex_cache_get) */
	struct bg_vertex_entry *vertex_buckets[BG_VERTEX_BUCKETS];
	struct bg_vertex_entry *vertex_oldest, *vertex_newest;
	unsigned long vertex_cache_bytes, vertex_kept, vertex_evictions;
	unsigned long stat_cached_vertices, stat_streamed_vertices;
#ifdef HALO_SHADER_PREP
	unsigned long enumerate_submitted, enumerate_repeated, enumerate_no_room;
	unsigned long pipeline_warm_frame, pipeline_warm_count;
	double pipeline_warm_cost;
	uint16_t pipeline_warm_views;
#endif
	/* this frame's shader and vertex work (bg_frame_account) */
	struct
	{
		unsigned long translated, loaded, programs;
		double translate_seconds, load_seconds, vertex_seconds;
		uint32_t libraries, pipelines;
		double library_seconds, pipeline_seconds;
	} account;

	/* debug.screenshot_every's copy of the back buffer, read back */
	bgfx_texture_handle_t capture;
	unsigned long capture_width, capture_height;
	unsigned char *capture_pixels;
	uint32_t capture_ready;
	BOOL capture_pending, capture_for_menu;
	char capture_path[512];
#ifdef HALO_CAPTURE
	/* a player's screenshot (capture.c): bgfx's screenshot of the window,
the overlay on the picture, asked for at a present (bg_shot_start), cut to
the picture's part of the window when bgfx hands it over (bg_shot_taken),
and passed on after the frame (bg_present) */
	BOOL shot_pending;
	int shot_frames;
	int shot_crop[4];
	unsigned char *shot_pixels;
	long shot_width, shot_height;
	int shot_bgra;
	/* the clips' frames (capture_clips.c): the back buffer read back whole
	into one of a few buffers, each lent to the encoder once bgfx has
	filled it (bgfx's blit cannot scale; the encoder scales) */
	struct
	{
		bgfx_texture_handle_t texture;
		unsigned long width, height;
		unsigned char *pixels;
		uint32_t ready;
		int state;
		volatile int released;
		double time;
	} clip[3];
#endif

	unsigned long uniform_bytes;
	unsigned long drawn, skipped, stat_tests, stat_seen, stat_waited;
	/* draws left out because the frame's transient vertices or indices ran
	out */
	unsigned long stat_starved, stat_spilled, stat_interface_starved;
	unsigned long geometry_spill_bytes, geometry_spill_draws;
	/* time in bgfx_frame (waiting for the render thread and the GPU) */
	double stat_frame_wait;
} bg;

static struct bg_shader bg_failed_shader = { .failed = TRUE };

static BOOL bg_active(void)
{
	return bg.ready;
}

static void bg_log_once(const char *what)
{
	static const char *logged[32];
	int index;

	for (index = 0; index < 32 && logged[index]; index++)
	{
		if (logged[index] == what)
			return;
	}
	if (index < 32)
		logged[index] = what;
	platform_log("bgfx: %s (not drawn yet)", what);
}

static Uint64 bg_hash(const void *data, unsigned long size, Uint64 hash)
{
	const unsigned char *bytes = data;

	while (size--)
		hash = (hash ^ *bytes++) * 1099511628211ULL;
	return hash;
}

/* ---------- GLSL for Vulkan

The translators write GLSL for OpenGL: loose uniforms, varyings matched by
name. SPIR-V wants the uniforms in a block and the varyings at locations;
bgfx wants the vertex inputs named as its attributes and the block's members
as vec4s. Each line the translators write declares one thing, so the rewrite
goes line by line. The clip-space fix for OpenGL without glClipControl comes
out: Metal's clip space is Direct3D's, as the Xbox's is, and so is Vulkan's
as bgfx sets its viewport (upside down).

The bindings are each backend's: Metal's are given by SPIRV-Cross (bg_msl),
Vulkan's are bgfx's own (its shader compiler's): the vertex shader's
uniform block at 0, the pixel shader's at 1, and a sampler at its stage
plus 2 as a texture and its stage plus 18 as a sampler, since bgfx's
Vulkan renderer binds them apart.

Two things OpenGL does in fixed function are added: a vertex shader maps
its depth into the viewport's range (glDepthRange's), and a biased pixel
shader moves its depth as glPolygonOffset does (its slope from the depth's
derivatives). Both wrap the shader's own main. */

static void bg_replace_all(struct xgpu_text *text, const char *from, const char *to)
{
	struct xgpu_text out = { 0 };
	const char *cursor = text->buffer, *found;
	unsigned long length = (unsigned long)strlen(from);

	if (!cursor)
		return;
	while ((found = strstr(cursor, from)) != NULL)
	{
		/* (whole identifiers only) */
		char after = found[length];
		char before = found > text->buffer ? found[-1] : ' ';
		BOOL inside = (after >= 'a' && after <= 'z') || (after >= 'A' && after <= 'Z') ||
			(after >= '0' && after <= '9') || after == '_' ||
			(before >= 'a' && before <= 'z') || (before >= 'A' && before <= 'Z') ||
			(before >= '0' && before <= '9') || before == '_';

		if (inside)
			xgpu_text_append(&out, "%.*s", (int)(found - cursor + length), cursor);
		else
			xgpu_text_append(&out, "%.*s%s", (int)(found - cursor), cursor, to);
		cursor = found + length;
	}
	xgpu_text_append(&out, "%s", cursor);
	free(text->buffer);
	*text = out;
}

/* the vertex constants a shader reads: all of them with relative
addressing, otherwise up to its highest */
static unsigned long bg_constants_used(const char *source)
{
	const char *cursor = source;
	unsigned long highest = 0;

	if (strstr(source, "clamp(a0"))
		return XGPU_VERTEX_CONSTANT_COUNT;
	while ((cursor = strstr(cursor, "c[")) != NULL)
	{
		if (cursor == source || !((cursor[-1] >= 'a' && cursor[-1] <= 'z') || cursor[-1] == '_' ||
			(cursor[-1] >= 'A' && cursor[-1] <= 'Z') || (cursor[-1] >= '0' && cursor[-1] <= '9')))
		{
			unsigned long index = (unsigned long)strtoul(cursor + 2, NULL, 10);

			if (cursor[2] >= '0' && cursor[2] <= '9' && index + 1 > highest)
				highest = index + 1;
		}
		cursor += 2;
	}
	return highest ? (highest > XGPU_VERTEX_CONSTANT_COUNT ? XGPU_VERTEX_CONSTANT_COUNT : highest) : 1;
}

/* the stage a sampler named tex<n> is read at: its number - the device's four
stages, and in a build with Halo 3 mode the twelve past them its material
passes' programs name (h3_materials_bgfx.inl). -1: not such a name */
static int bg_stage_of_name(const char *name)
{
	int stage;

	if (strncmp(name, "tex", 3) != 0 || name[3] < '0' || name[3] > '9')
		return -1;
	stage = name[3] - '0';
	if (name[4] >= '0' && name[4] <= '9' && !name[5])
		stage = stage * 10 + name[4] - '0';
	else if (name[4])
		return -1;
#if defined(HALO_HALO2) && !defined(HALO_GLES)
	return stage < BG_STAGES ? stage : -1;
#else
	return stage < D3DTSS_MAXSTAGES ? stage : -1;
#endif
}

static char *bg_vulkan_glsl(const char *source, BOOL fragment, int flags, unsigned long *uniform_size)
{
	struct xgpu_text block = { 0 }, defines = { 0 }, body = { 0 }, all = { 0 };
	const char *line = source;
	unsigned long index, size = 0;
	int sampler_next = 0;
	BOOL declared[sizeof(bg_varyings) / sizeof(bg_varyings[0])] = { FALSE };

	xgpu_text_append(&block, "#version 450\n");
	xgpu_text_append(&block, "layout(set = 0, binding = %d, std140) uniform Uniforms\n{\n",
		bg_vulkan ? (fragment ? 1 : 0) : 8);
	while (*line)
	{
		const char *end = strchr(line, '\n');
		unsigned long length = end ? (unsigned long)(end - line) : (unsigned long)strlen(line);
		char text[512], type[64], name[64];

		if (length >= sizeof(text))
		{
			xgpu_text_append(&body, "%.*s\n", (int)length, line);
			line += length + (end ? 1 : 0);
			continue;
		}
		memcpy(text, line, length);
		text[length] = 0;
		line += length + (end ? 1 : 0);
		/* (Vulkan keeps the position invariant, as OpenGL does: the game
		draws a surface again in passes that test for the same depth, from
		vertex shaders that would otherwise round it apart) */
		if (strncmp(text, "#version", 8) == 0 || strncmp(text, "precision ", 10) == 0 ||
			(!bg_vulkan && !bg_d3d11 && strcmp(text, "invariant gl_Position;") == 0) ||
			strcmp(text, "\tgl_Position.y = -gl_Position.y;") == 0 ||
			strcmp(text, "\tgl_Position.z = 2.0 * gl_Position.z - gl_Position.w;") == 0)
			continue;
		if (sscanf(text, "uniform %63s %63[A-Za-z0-9_]", type, name) == 2)
		{
			const char *bracket = strchr(text, '[');
			unsigned long count = bracket ? (unsigned long)atol(bracket + 1) : 1;

			if (strncmp(type, "sampler", 7) == 0)
			{
				int stage = bg_stage_of_name(name);
				int binding = stage >= 0 ? stage : sampler_next;
				/* Shared by vertex and pixel lighting, independent of which
				 * ordinary material stages either shader declares. */
				if (!strcmp(name, "plasma_occ_texture0")) binding = 6;
				if (!strcmp(name, "plasma_occ_texture1")) binding = 7;
				if (!strncmp(name, "os_tex", 6) && name[6] >= '0' && name[6] <= '3' && !name[7])
					binding = BG_OPENSAUCE_STAGE + name[6] - '0';
				if (!strncmp(name, "pp_s", 4) && name[4] >= '0' && name[4] <= '9')
					binding = atoi(name + 4);

				sampler_next = binding + 1;
				if (bg_vulkan)
				{
					/* (sampler2D tex0 as a texture2D and a sampler, and the
					name for the two together) */
					xgpu_text_append(&body,
						"layout(set = 0, binding = %d) uniform texture%s %s_texture;\n"
						"layout(set = 0, binding = %d) uniform sampler %s_sampler;\n"
						"#define %s %s(%s_texture, %s_sampler)\n",
						binding + 2, type + 7, name, binding + 18, name, name, type, name, name);
				}
				else
				{
					xgpu_text_append(&body, "layout(set = 0, binding = %d) %s\n", binding, text);
				}
				continue;
			}
			if (!fragment && strcmp(name, "c") == 0)
			{
				count = bg_constants_used(source);
				xgpu_text_append(&block, "\tvec4 c[%lu];\n", count);
			}
			else if (strcmp(type, "float") == 0 || strcmp(type, "vec2") == 0 || strcmp(type, "vec3") == 0)
			{
				xgpu_text_append(&block, "\tvec4 %s_v4;\n", name);
				xgpu_text_append(&defines, "#define %s %s_v4.%s\n", name, name,
					type[0] == 'f' ? "x" : type[3] == '2' ? "xy" : "xyz");
			}
			else
			{
				xgpu_text_append(&block, "\t%s\n", text + 8);
			}
			size += 16 * count;
			continue;
		}
		if ((strncmp(text, "in ", 3) == 0 || strncmp(text, "out ", 4) == 0) &&
			sscanf(text, "%*s %63s %63[A-Za-z0-9_];", type, name) == 2)
		{
			for (index = 0; index < sizeof(bg_varyings) / sizeof(bg_varyings[0]); index++)
			{
				if (strcmp(name, bg_varyings[index]) == 0)
					break;
			}
			if (index < sizeof(bg_varyings) / sizeof(bg_varyings[0]))
			{
				xgpu_text_append(&body, "layout(location = %lu) %s\n", index, text);
				declared[index] = TRUE;
				continue;
			}
		}
		if (strcmp(text, "void main()") == 0)
		{
			xgpu_text_append(&body, "void bg_main()\n");
			continue;
		}
		xgpu_text_append(&body, "%s\n", text);
	}
	/* (Direct3D 11 joins the stages by register, not by name or location:
	both declare every varying, in order, so that a pixel shader that reads
	a few finds them where the vertex shader wrote them) */
	if (bg_d3d11)
	{
		for (index = 0; index < sizeof(bg_varyings) / sizeof(bg_varyings[0]); index++)
		{
			if (!declared[index])
				xgpu_text_append(&body, "layout(location = %lu) %s %s %s;\n", index, fragment ? "in" : "out",
					bg_varying_types[index], bg_varyings[index]);
		}
		/* (and the pixel shader reads each, so that each stays in its
		signature) */
		if (fragment)
		{
			xgpu_text_append(&body, "float bg_kept;\nfloat bg_read_varyings()\n{\n\tfloat all = 0.0;\n");
			for (index = 0; index < sizeof(bg_varyings) / sizeof(bg_varyings[0]); index++)
				xgpu_text_append(&body, "\tall += %s.x;\n", bg_varyings[index]);
			xgpu_text_append(&body, "\treturn all;\n}\n");
		}
	}
	if (!fragment)
	{
		/* (glDepthRange's: the viewport's MinZ to MaxZ) */
		xgpu_text_append(&block, "\tvec4 depth_range;\n");
		xgpu_text_append(&body, "void main()\n{\n");
		for (index = 0; bg_d3d11 && index < sizeof(bg_varyings) / sizeof(bg_varyings[0]); index++)
		{
			if (!declared[index])
				xgpu_text_append(&body, "\t%s = %s(0.0);\n", bg_varyings[index], bg_varying_types[index]);
		}
		xgpu_text_append(&body,
			"\tbg_main();\n"
			"\tgl_Position.z = gl_Position.z * depth_range.y + depth_range.x * gl_Position.w;\n"
			"}\n");
	}
	else if (flags & _bg_shader_depth_bias)
	{
		/* (glPolygonOffset's: the slope's factor and a constant in the
		depth buffer's units) */
		xgpu_text_append(&block, "\tvec4 depth_bias;\n");
		xgpu_text_append(&body,
			"void main()\n"
			"{\n"
			"%s"
			"\tbg_main();\n"
			"\tfloat slope = max(abs(dFdx(gl_FragCoord.z)), abs(dFdy(gl_FragCoord.z)));\n"
			"\tgl_FragDepth = clamp(gl_FragCoord.z + depth_bias.x * slope + depth_bias.y, 0.0, 1.0);\n"
			"}\n", bg_d3d11 ? "\tbg_kept = bg_read_varyings();\n" : "");
	}
	else
	{
		xgpu_text_append(&body, "void main()\n{\n%s\tbg_main();\n}\n",
			bg_d3d11 && fragment ? "\tbg_kept = bg_read_varyings();\n" : "");
	}
	size += 16;
	/* (a block may not be empty) */
	if (fragment && !(flags & _bg_shader_depth_bias) && size == 16)
		xgpu_text_append(&block, "\tvec4 unused_v4;\n");
	xgpu_text_append(&all, "%s};\n%s%s", block.buffer, defines.buffer ? defines.buffer : "",
		body.buffer ? body.buffer : "");
	free(block.buffer);
	free(defines.buffer);
	free(body.buffer);
	for (index = 0; index < XGPU_VERTEX_ATTRIBUTE_COUNT; index++)
	{
		char from[16];

		snprintf(from, sizeof(from), "v%lu_in", index);
		bg_replace_all(&all, from, bg_attribute_names[index]);
	}
	if (uniform_size)
		*uniform_size = size;
	return all.buffer;
}

/* ---------- shader compilation: GLSL, SPIR-V, Metal's language, bgfx's container */

/* SPIR-V for Vulkan's GLSL (malloc'd words), or NULL with why (malloc'd):
glslang, as bgfx's shader compiler has it, with the varyings and outputs
given no location placed by it */
static unsigned int *bg_spirv(const char *source, BOOL fragment, unsigned long *count, char **error)
{
	glslang_input_t input;
	glslang_shader_t *shader;
	glslang_program_t *program = NULL;
	glslang_stage_t stage = fragment ? GLSLANG_STAGE_FRAGMENT : GLSLANG_STAGE_VERTEX;
	int messages = GLSLANG_MSG_SPV_RULES_BIT | GLSLANG_MSG_VULKAN_RULES_BIT;
	unsigned int *words = NULL;

	memset(&input, 0, sizeof(input));
	input.language = GLSLANG_SOURCE_GLSL;
	input.stage = stage;
	input.client = GLSLANG_CLIENT_VULKAN;
	input.client_version = GLSLANG_TARGET_VULKAN_1_0;
	input.target_language = GLSLANG_TARGET_SPV;
	input.target_language_version = GLSLANG_TARGET_SPV_1_0;
	input.code = source;
	input.default_version = 450;
	input.default_profile = GLSLANG_NO_PROFILE;
	input.messages = (glslang_messages_t)messages;
	input.resource = glslang_default_resource();
	if ((shader = glslang_shader_create(&input)) == NULL)
	{
		*error = strdup("glslang");
		return NULL;
	}
	glslang_shader_set_options(shader, GLSLANG_SHADER_AUTO_MAP_LOCATIONS);
	if (!glslang_shader_preprocess(shader, &input) || !glslang_shader_parse(shader, &input))
	{
		*error = strdup(glslang_shader_get_info_log(shader));
		goto done;
	}
	program = glslang_program_create();
	glslang_program_add_shader(program, shader);
	if (!glslang_program_link(program, messages) || !glslang_program_map_io(program))
	{
		*error = strdup(glslang_program_get_info_log(program));
		goto done;
	}
	glslang_program_SPIRV_generate(program, stage);
	*count = (unsigned long)glslang_program_SPIRV_get_size(program);
	if (*count && (words = malloc(*count * sizeof(*words))) != NULL)
		glslang_program_SPIRV_get(program, words);
	else
		*error = strdup("glslang made no SPIR-V");
done:
	if (program)
		glslang_program_delete(program);
	glslang_shader_delete(shader);
	return words;
}

#ifdef __APPLE__
/* Metal's shading language for the SPIR-V: the uniform block is bgfx's
_mtl_u in buffer 0, each sampler at its binding, the entry point bgfx's */
static char *bg_msl(const unsigned int *words, unsigned long word_count, BOOL fragment, char **error)
{
	spvc_context context = NULL;
	spvc_parsed_ir ir;
	spvc_compiler compiler;
	spvc_compiler_options options;
	spvc_resources resources;
	const spvc_reflected_resource *list;
	size_t count, index;
	const char *source = NULL;
	char *copy = NULL;
	SpvExecutionModel model = fragment ? SpvExecutionModelFragment : SpvExecutionModelVertex;

	*error = NULL;
	if (spvc_context_create(&context) != SPVC_SUCCESS)
		return NULL;
	if (spvc_context_parse_spirv(context, (const SpvId *)words, word_count, &ir) != SPVC_SUCCESS ||
		spvc_context_create_compiler(context, SPVC_BACKEND_MSL, ir, SPVC_CAPTURE_MODE_TAKE_OWNERSHIP, &compiler) !=
			SPVC_SUCCESS)
		goto done;
	spvc_compiler_create_compiler_options(compiler, &options);
	spvc_compiler_options_set_uint(options, SPVC_COMPILER_OPTION_MSL_VERSION, SPVC_MAKE_MSL_VERSION(2, 1, 0));
	spvc_compiler_options_set_uint(options, SPVC_COMPILER_OPTION_MSL_PLATFORM, SPVC_MSL_PLATFORM_MACOS);
	spvc_compiler_install_compiler_options(compiler, options);
	spvc_compiler_rename_entry_point(compiler, "main", "xlatMtlMain", model);
	spvc_compiler_create_shader_resources(compiler, &resources);
	spvc_resources_get_resource_list_for_type(resources, SPVC_RESOURCE_TYPE_UNIFORM_BUFFER, &list, &count);
	for (index = 0; index < count; index++)
	{
		spvc_msl_resource_binding binding;

		spvc_compiler_set_name(compiler, list[index].id, "_mtl_u");
		spvc_msl_resource_binding_init(&binding);
		binding.stage = model;
		binding.desc_set = spvc_compiler_get_decoration(compiler, list[index].id, SpvDecorationDescriptorSet);
		binding.binding = spvc_compiler_get_decoration(compiler, list[index].id, SpvDecorationBinding);
		binding.msl_buffer = 0;
		spvc_compiler_msl_add_resource_binding(compiler, &binding);
	}
	spvc_resources_get_resource_list_for_type(resources, SPVC_RESOURCE_TYPE_SAMPLED_IMAGE, &list, &count);
	for (index = 0; index < count; index++)
	{
		spvc_msl_resource_binding binding;
		unsigned stage = spvc_compiler_get_decoration(compiler, list[index].id, SpvDecorationBinding);

		spvc_msl_resource_binding_init(&binding);
		binding.stage = model;
		binding.desc_set = 0;
		binding.binding = stage;
		binding.msl_texture = stage;
		binding.msl_sampler = stage;
		spvc_compiler_msl_add_resource_binding(compiler, &binding);
	}
	if (spvc_compiler_compile(compiler, &source) == SPVC_SUCCESS && source)
		copy = strdup(source);
done:
	/* (the context's error, copied: it goes with the context) */
	if (!copy)
	{
		const char *why = spvc_context_get_last_error_string(context);

		platform_log("bgfx: SPIRV-Cross: %s", why);
		*error = strdup(why && *why ? why : "SPIRV-Cross");
	}
	spvc_context_destroy(context);
	return copy;
}
#endif

#ifdef _WIN32
/* Direct3D 11's semantics for the inputs, by location: bgfx's input layout
names bgfx's attributes so (renderer_d3d11.cpp's s_attrib), in the order
bg_attribute_ids gives them */
static const struct
{
	const char *name;
	unsigned index;
} bg_hlsl_semantics[XGPU_VERTEX_ATTRIBUTE_COUNT] =
{
	{ "POSITION", 0 }, { "NORMAL", 0 }, { "TANGENT", 0 }, { "BITANGENT", 0 }, { "COLOR", 0 }, { "COLOR", 1 },
	{ "COLOR", 2 }, { "COLOR", 3 }, { "BLENDINDICES", 0 }, { "BLENDWEIGHT", 0 }, { "TEXCOORD", 0 },
	{ "TEXCOORD", 1 }, { "TEXCOORD", 2 }, { "TEXCOORD", 3 }, { "TEXCOORD", 4 }, { "TEXCOORD", 5 },
};

/* HLSL (shader model 5.0) for the SPIR-V of Metal's GLSL: the uniform block
is the stage's constant buffer 0, where bgfx puts its uniforms, at the
block's std140 offsets; each sampler a texture and a sampler state at its
stage (t and s); the inputs at bgfx's semantics */
static char *bg_hlsl(const unsigned int *words, unsigned long word_count, BOOL fragment, char **error)
{
	spvc_context context = NULL;
	spvc_parsed_ir ir;
	spvc_compiler compiler;
	spvc_compiler_options options;
	spvc_resources resources;
	const spvc_reflected_resource *list;
	size_t count, index;
	const char *source = NULL;
	char *copy = NULL;

	*error = NULL;
	if (spvc_context_create(&context) != SPVC_SUCCESS)
		return NULL;
	if (spvc_context_parse_spirv(context, (const SpvId *)words, word_count, &ir) != SPVC_SUCCESS ||
		spvc_context_create_compiler(context, SPVC_BACKEND_HLSL, ir, SPVC_CAPTURE_MODE_TAKE_OWNERSHIP, &compiler) !=
			SPVC_SUCCESS)
		goto done;
	spvc_compiler_create_compiler_options(compiler, &options);
	spvc_compiler_options_set_uint(options, SPVC_COMPILER_OPTION_HLSL_SHADER_MODEL, 50);
	/* (Direct3D has no point size: the vertex shaders' gl_PointSize is
	left out, as Direct3D 11 draws points one pixel wide) */
	spvc_compiler_options_set_bool(options, SPVC_COMPILER_OPTION_HLSL_POINT_SIZE_COMPAT, SPVC_TRUE);
	spvc_compiler_options_set_bool(options, SPVC_COMPILER_OPTION_HLSL_POINT_COORD_COMPAT, SPVC_TRUE);
	spvc_compiler_install_compiler_options(compiler, options);
	spvc_compiler_create_shader_resources(compiler, &resources);
	spvc_resources_get_resource_list_for_type(resources, SPVC_RESOURCE_TYPE_UNIFORM_BUFFER, &list, &count);
	for (index = 0; index < count; index++)
	{
		spvc_compiler_set_decoration(compiler, list[index].id, SpvDecorationDescriptorSet, 0);
		spvc_compiler_set_decoration(compiler, list[index].id, SpvDecorationBinding, 0);
	}
	if (!fragment)
	{
		for (index = 0; index < XGPU_VERTEX_ATTRIBUTE_COUNT; index++)
		{
			spvc_hlsl_vertex_attribute_remap remap;
			char semantic[24];

			snprintf(semantic, sizeof(semantic), "%s%u", bg_hlsl_semantics[index].name,
				bg_hlsl_semantics[index].index);
			remap.location = (unsigned)index;
			remap.semantic = semantic;
			spvc_compiler_hlsl_add_vertex_attribute_remap(compiler, &remap, 1);
		}
	}
	if (spvc_compiler_compile(compiler, &source) == SPVC_SUCCESS && source)
		copy = strdup(source);
done:
	/* (the context's error, copied: it goes with the context) */
	if (!copy)
	{
		const char *why = spvc_context_get_last_error_string(context);

		platform_log("bgfx: SPIRV-Cross (HLSL): %s", why);
		*error = strdup(why && *why ? why : "SPIRV-Cross");
	}
	spvc_context_destroy(context);
	return copy;
}

/* d3dcompiler_47.dll's D3DCompile and its blobs (ID3DBlob), declared here
so that the Xbox's Direct3D 8 headers this file has need no Windows ones */
struct bg_blob;
struct bg_blob_table
{
	long (__stdcall *query_interface)(struct bg_blob *self, const void *id, void **out);
	unsigned long (__stdcall *add_reference)(struct bg_blob *self);
	unsigned long (__stdcall *release)(struct bg_blob *self);
	void *(__stdcall *buffer)(struct bg_blob *self);
	size_t (__stdcall *buffer_size)(struct bg_blob *self);
};
struct bg_blob
{
	const struct bg_blob_table *table;
};
typedef long (__stdcall *bg_d3d_compile)(const void *source, size_t size, const char *name, const void *defines,
	void *include, const char *entry, const char *target, unsigned flags, unsigned effect_flags,
	struct bg_blob **code, struct bg_blob **errors);
/* D3DCOMPILE_OPTIMIZATION_LEVEL3 */
#define BG_D3DCOMPILE_FLAGS (1u << 15)

static bg_d3d_compile bg_d3d_compiler;
/* the compiler's file and version ("10.0.22621.1 native", or Wine's), part
of the shader cache's key with BG_D3DCOMPILE_FLAGS */
static char bg_d3d_compiler_identity[96] = "none";

/* win32_posix.c's: a DLL from System32 only; a loaded module's file version
and whether it is Wine's, as text */
void *win32_system_library(const char *name);
void win32_library_identity(void *module, char *text, unsigned long size);

/* whether Direct3D's shader compiler is there (bg_initialize, before bgfx
starts on Direct3D 11) */
static BOOL bg_dxbc_available(void)
{
	SDL_SharedObject *library;

	if (bg_d3d_compiler)
		return TRUE;
	/* (System32's only: never one in the game's folder or the working
	directory) */
	library = (SDL_SharedObject *)win32_system_library("d3dcompiler_47.dll");
	if (library)
	{
		bg_d3d_compiler = (bg_d3d_compile)SDL_LoadFunction(library, "D3DCompile");
		win32_library_identity(library, bg_d3d_compiler_identity, sizeof(bg_d3d_compiler_identity));
		platform_log("bgfx: d3dcompiler_47.dll %s", bg_d3d_compiler_identity);
	}
	if (!bg_d3d_compiler)
		platform_log("bgfx: Direct3D 11 needs d3dcompiler_47.dll, which is missing");
	return bg_d3d_compiler != NULL;
}

/* the DXBC for the HLSL (malloc'd, *size its bytes), or NULL with why */
static unsigned int *bg_dxbc(const char *hlsl, BOOL fragment, unsigned long *size, char **error)
{
	struct bg_blob *code = NULL, *errors = NULL;
	unsigned int *words = NULL;
	long result;

	*size = 0;
	result = bg_d3d_compiler(hlsl, strlen(hlsl), fragment ? "pixel" : "vertex", NULL, NULL, "main",
		fragment ? "ps_5_0" : "vs_5_0", BG_D3DCOMPILE_FLAGS, 0, &code, &errors);
	if (result >= 0 && code)
	{
		size_t length = code->table->buffer_size(code);

		if ((words = malloc(length + 4)) != NULL)
		{
			memcpy(words, code->table->buffer(code), length);
			*size = (unsigned long)length;
		}
	}
	else
	{
		*error = strdup(errors ? (const char *)errors->table->buffer(errors) : "D3DCompile failed");
	}
	if (code)
		code->table->release(code);
	if (errors)
		errors->table->release(errors);
	return words;
}
#endif

/* bgfx's attributes' numbers in its shader container, in its attributes'
order (bgfx's vertexlayout.cpp, which says they never change) */
/* the shader binary format bgfx reads (its shaderc's BGFX_SHADER_BIN_VERSION:
after the hashes, the raw bindings; a uniform's count in two bytes) */
#define BG_SHADER_BINARY_VERSION 14

static const Uint16 bg_attribute_ids[XGPU_VERTEX_ATTRIBUTE_COUNT] =
{
	0x0001, 0x0002, 0x0003, 0x0004, 0x0005, 0x0006, 0x0018, 0x0019,
	0x000e, 0x000f, 0x0010, 0x0011, 0x0012, 0x0013, 0x0014, 0x0015,
};

static void bg_put(unsigned char **bytes, unsigned long *size, unsigned long *capacity, const void *data,
	unsigned long length)
{
	if (*size + length > *capacity)
	{
		unsigned char *grown;

		*capacity = (*size + length) * 2 + 256;
		if ((grown = realloc(*bytes, *capacity)) == NULL)
		{
			free(*bytes);
			*bytes = NULL;
		}
		else
		{
			*bytes = grown;
		}
	}
	if (*bytes)
		memcpy(*bytes + *size, data, length);
	*size += length;
}

/* bgfx's shader container for Vulkan (malloc'd, *size its bytes): the
uniforms' table, the SPIR-V, the vertex inputs and the uniform block's
size. bgfx's Vulkan renderer does not reflect the SPIR-V, so the table is
read off the rewritten GLSL (bg_vulkan_glsl): the block's members, each a
vec4 or an array of them, at their std140 offsets, and the samplers with
their stages and kinds; the inputs are at the locations of bgfx's attributes
(bg_attribute_names), which the list follows. Both hashes are 0 so that any
vertex shader goes with any pixel shader. */
static char *bg_vulkan_container(const void *code, unsigned long code_size, const char *source,
	BOOL fragment, unsigned long *size)
{
	unsigned char *bytes = NULL;
	unsigned long capacity = 0, offset = 0, block = 0, count_at;
	const char *line, *end;
	Uint16 count = 0, highest = 0, index;
	Uint32 value;
	BOOL inside = FALSE, used[XGPU_VERTEX_ATTRIBUTE_COUNT] = { FALSE };
	unsigned char byte;

	*size = 0;
	byte = fragment ? 'F' : 'V';
	bg_put(&bytes, &offset, &capacity, &byte, 1);
	bg_put(&bytes, &offset, &capacity, "SH", 2);
	byte = BG_SHADER_BINARY_VERSION;
	bg_put(&bytes, &offset, &capacity, &byte, 1);
	value = 0;
	bg_put(&bytes, &offset, &capacity, &value, 4); /* hash in */
	bg_put(&bytes, &offset, &capacity, &value, 4); /* hash out */
	bg_put(&bytes, &offset, &capacity, &value, 4); /* raw texture bindings */
	bg_put(&bytes, &offset, &capacity, &value, 4); /* raw storage bindings */
	count_at = offset;
	bg_put(&bytes, &offset, &capacity, &count, 2);
	for (line = source; line && *line; line = end ? end + 1 : NULL)
	{
		char name[64], type[32];
		unsigned long elements = 1;
		int location, binding;

		end = strchr(line, '\n');
		if (strncmp(line, "layout(set = 0, binding = ", 26) == 0 && strstr(line, "uniform Uniforms") &&
			(!end || strstr(line, "uniform Uniforms") < end))
		{
			inside = TRUE;
			continue;
		}
		if (inside && line[0] == '{')
			continue;
		if (inside && line[0] == '}')
		{
			inside = FALSE;
			continue;
		}
		if (inside)
		{
			const char *bracket;
			unsigned char entry[9];

			if (sscanf(line, "\tvec4 %63[A-Za-z0-9_]", name) != 1)
			{
				free(bytes);
				return NULL;
			}
			bracket = strchr(line, '[');
			if (bracket && (!end || bracket < end))
				elements = strtoul(bracket + 1, NULL, 10);
			/* (the block's filler, not a uniform of bgfx's) */
			if (strcmp(name, "unused_v4") != 0)
			{
				byte = (unsigned char)strlen(name);
				bg_put(&bytes, &offset, &capacity, &byte, 1);
				bg_put(&bytes, &offset, &capacity, name, byte);
				/* vec4, the array's length, its offset, its registers, no
				texture's component, kind or format */
				entry[0] = (unsigned char)BGFX_UNIFORM_TYPE_VEC4;
				value = (Uint32)elements;
				memcpy(entry + 1, &value, 2);
				value = (Uint32)block;
				memcpy(entry + 3, &value, 2);
				value = (Uint32)elements;
				memcpy(entry + 5, &value, 2);
				entry[7] = entry[8] = 0;
				bg_put(&bytes, &offset, &capacity, entry, 9);
				value = 0;
				bg_put(&bytes, &offset, &capacity, &value, 2);
				count++;
			}
			block += 16 * elements;
			continue;
		}
		/* (Vulkan's textures, or Direct3D 11's samplers, which are Metal's
		GLSL: sampler2D NAME at its stage) */
		if (sscanf(line, bg_vulkan ? "layout(set = 0, binding = %d) uniform texture%31s %63[A-Za-z0-9_]" :
			"layout(set = 0, binding = %d) uniform sampler%31s %63[A-Za-z0-9_]", &binding, type, name) == 3)
		{
			unsigned char entry[9];
			size_t length = strlen(name);

			/* (NAME_texture: the sampler's uniform is NAME) */
			if (length > 8 && strcmp(name + length - 8, "_texture") == 0)
				name[length - 8] = 0;
			byte = (unsigned char)strlen(name);
			bg_put(&bytes, &offset, &capacity, &byte, 1);
			bg_put(&bytes, &offset, &capacity, name, byte);
			/* a sampler (kUniformSamplerBit), at its texture's binding, of
			its kind (bgfx's shader.cpp TextureDimension ids) */
			entry[0] = (unsigned char)(BGFX_UNIFORM_TYPE_SAMPLER | 0x20 | (fragment ? 0x10 : 0));
			value = 1;
			memcpy(entry + 1, &value, 2);
			value = (Uint32)binding;
			memcpy(entry + 3, &value, 2);
			entry[5] = entry[6] = 0;
			entry[7] = 0;
			entry[8] = strcmp(type, "Cube") == 0 ? 0x04 : strcmp(type, "3D") == 0 ? 0x06 :
				strcmp(type, "2DArray") == 0 ? 0x03 : 0x02;
			bg_put(&bytes, &offset, &capacity, entry, 9);
			value = 0;
			bg_put(&bytes, &offset, &capacity, &value, 2);
			count++;
			continue;
		}
		if (!fragment && sscanf(line, "layout(location = %d) in ", &location) == 1 && location >= 0 &&
			location < XGPU_VERTEX_ATTRIBUTE_COUNT)
		{
			used[location] = TRUE;
			if (location + 1 > highest)
				highest = (Uint16)(location + 1);
		}
	}
	if (bytes)
		memcpy(bytes + count_at, &count, 2);
	value = (Uint32)code_size;
	bg_put(&bytes, &offset, &capacity, &value, 4);
	bg_put(&bytes, &offset, &capacity, code, value);
	byte = 0;
	bg_put(&bytes, &offset, &capacity, &byte, 1);
	/* (the inputs by location: a location not read has no attribute, 0xfffe.
	Not 0xffff, which bgfx's Vulkan renderer reads as instance data and
	gives a fallback input at a location another attribute has, which the
	spec forbids and AMD's drivers may refuse: tools/bgfx-patches/0005) */
	byte = (unsigned char)highest;
	bg_put(&bytes, &offset, &capacity, &byte, 1);
	for (index = 0; index < highest; index++)
	{
		Uint16 id = used[index] ? bg_attribute_ids[index] : 0xfffe;

		bg_put(&bytes, &offset, &capacity, &id, 2);
	}
	value = (Uint32)block;
	bg_put(&bytes, &offset, &capacity, &value, 2);
	*size = offset;
	return (char *)bytes;
}

/* bgfx's shader container for Metal source: its uniforms are found by
reflection, so the table is empty, and both hashes are 0 so that any vertex
shader goes with any pixel shader */
static bgfx_shader_handle_t bg_container(const char *msl, BOOL fragment)
{
	unsigned long length = (unsigned long)strlen(msl);
	unsigned char *bytes = malloc(length + 40);
	unsigned long offset = 0;
	Uint32 value;
	Uint16 count = 0;
	bgfx_shader_handle_t handle;

	bytes[offset++] = fragment ? 'F' : 'V';
	bytes[offset++] = 'S';
	bytes[offset++] = 'H';
	bytes[offset++] = BG_SHADER_BINARY_VERSION;
	value = 0;
	memcpy(bytes + offset, &value, 4), offset += 4; /* hash in */
	memcpy(bytes + offset, &value, 4), offset += 4; /* hash out */
	memcpy(bytes + offset, &value, 4), offset += 4; /* raw texture bindings */
	memcpy(bytes + offset, &value, 4), offset += 4; /* raw storage bindings */
	memcpy(bytes + offset, &count, 2), offset += 2;
	value = (Uint32)length;
	memcpy(bytes + offset, &value, 4), offset += 4;
	memcpy(bytes + offset, msl, length + 1), offset += length + 1;
	handle = bgfx_create_shader(bgfx_copy(bytes, (uint32_t)offset));
	free(bytes);
	return handle;
}

/* ---------- the shader cache and the compiler threads

A draw's shaders are made from the translators' GLSL: SPIR-V (glslang),
then Metal's language (SPIRV-Cross) or Vulkan's container, a few
milliseconds each. That is done
on compiler threads, never in a frame: a draw whose shaders are not made
yet is left out until they are (a frame or two, the first time a shader is
seen). What they make is kept in the cache folder (paths.cache, safe to
delete: bgfx/<backend>/<hash>.shader, by a hash of the shader's GLSL, the
backend and the compilers' versions; an entry that does not match is
ignored and made again), and each map's programs are listed there
(map-<name>.programs) so that the next time the map loads they are all made
during its loading screen (bg_warm). Vulkan's pipelines are kept there
too (<hash>.pipeline: bg_callback_cache_write). Past
BG_SHADER_CACHE_MAXIMUM, trim at startup, oldest driver pipelines first. */

/* (a new number when what is cached changes: the Metal source's or the
Vulkan container's layout, the entries' format) */
#define BG_SHADER_CACHE_FORMAT 3
#define BG_SHADER_CACHE_MAGIC "HXBS"
#define BG_SHADER_CACHE_MAXIMUM (64UL << 20)
#define BG_COMPILER_THREADS 2
/* the most of a map's programs made in one frame of its loading screen */
#define BG_WARM_PER_FRAME 48

struct bg_shader_job
{
	/* Queue links and priority are only accessed under bg_jobs.lock. */
	struct bg_shader_job *next, *previous;
	BOOL queued, hurried;
	struct bg_shader *shader;
	char *source;
	char what[32];
};

/* bgfx owns the callback bytes only until it returns. One writer at a
 * time preserves publication order for repeated pipeline ids. */
struct bg_pipeline_save
{
	struct bg_pipeline_save *next;
	uint64_t id;
	uint32_t size;
	unsigned char data[];
};

static void bg_pipeline_store(uint64_t id, const void *data, uint32_t size);

struct bg_pair
{
	struct bg_pair *next;
	Uint64 vertex, fragment;
};

static struct
{
	pthread_mutex_t lock;
	pthread_cond_t wake, finished;
	struct bg_shader_job *first, *last, *hurried_last;
	struct bg_pipeline_save *saves, *last_save;
	size_t save_bytes;
	BOOL saving, save_enabled;
	BOOL started;
	/* the cache's folder and the versions its entries are made with */
	char folder[1024];
	Uint64 versions;
	/* the current map's programs, as listed (bg_pair_record), and the map
	whose loading screen makes them (bg_warm) */
	char map[64];
	struct bg_pair *pairs[BG_SHADER_BUCKETS];
	FILE *pairs_file;
	char warm_map[64];
	BOOL warm_pending;
	Uint64 *warm_list;
	unsigned long warm_count, warm_next;
} bg_jobs = { PTHREAD_MUTEX_INITIALIZER, PTHREAD_COND_INITIALIZER, PTHREAD_COND_INITIALIZER };

static void bg_cache_entry_path(char *path, size_t size, Uint64 hash)
{
	snprintf(path, size, "%s/%016llx.shader", bg_jobs.folder, (unsigned long long)hash);
}

/* a cache entry: the magic, the format, the versions, the shader's hash,
its uniform block's bytes, the code's length and hash, the code (Metal
source, or Vulkan's shader container) */
struct bg_cache_header
{
	char magic[4];
	Uint32 format;
	Uint64 versions, hash;
	Uint32 uniform_size, length;
	Uint64 check;
};

/* the cached code of a shader (malloc'd, *size its bytes, followed by a
0), or NULL */
static char *bg_cache_read(Uint64 hash, unsigned long *uniform_size, unsigned long *size)
{
	char path[1100];
	struct bg_cache_header header;
	char *msl = NULL;
	FILE *file;

	if (!*bg_jobs.folder)
		return NULL;
	bg_cache_entry_path(path, sizeof(path), hash);
	file = fopen(path, "rb");
	if (!file)
		return NULL;
	if (fread(&header, sizeof(header), 1, file) == 1 && !memcmp(header.magic, BG_SHADER_CACHE_MAGIC, 4) &&
		header.format == BG_SHADER_CACHE_FORMAT && header.versions == bg_jobs.versions && header.hash == hash &&
		header.length < (16U << 20) && (msl = malloc(header.length + 1)) != NULL)
	{
		if (fread(msl, 1, header.length, file) != header.length ||
			bg_hash(msl, header.length, 14695981039346656037ULL) != header.check)
		{
			free(msl);
			msl = NULL;
		}
		else
		{
			msl[header.length] = 0;
			*size = header.length;
			if (uniform_size)
				*uniform_size = header.uniform_size;
		}
	}
	fclose(file);
	return msl;
}

static void bg_cache_write(Uint64 hash, unsigned long uniform_size, const char *msl, unsigned long size)
{
	char path[1100], temporary[1120];
	struct bg_cache_header header;
	FILE *file;
	BOOL written;

	if (!*bg_jobs.folder)
		return;
	bg_cache_entry_path(path, sizeof(path), hash);
	snprintf(temporary, sizeof(temporary), "%s.%lu.tmp", path, (unsigned long)(uintptr_t)pthread_self() & 0xffff);
	memcpy(header.magic, BG_SHADER_CACHE_MAGIC, 4);
	header.format = BG_SHADER_CACHE_FORMAT;
	header.versions = bg_jobs.versions;
	header.hash = hash;
	header.uniform_size = (Uint32)uniform_size;
	header.length = (Uint32)size;
	header.check = bg_hash(msl, header.length, 14695981039346656037ULL);
	file = fopen(temporary, "wb");
	if (!file)
		return;
	written = fwrite(&header, sizeof(header), 1, file) == 1 &&
		fwrite(msl, 1, header.length, file) == header.length;
	/* SDL replaces an existing cache entry on Windows as well. */
	if (fclose(file) != 0 || !written || !SDL_RenamePath(temporary, path))
		remove(temporary);
}

/* the backend's code for a shader's Vulkan GLSL (malloc'd, *size its
bytes): Metal source, or the shader container with Vulkan's SPIR-V or
Direct3D 11's DXBC; or NULL with why */
static char *bg_compile(const char *source, BOOL fragment, const char *what, char **error, unsigned long *size)
{
	unsigned long count = 0;
	unsigned int *words = bg_spirv(source, fragment, &count, error);
	char *code = NULL;

	(void)what;
	*size = 0;
	if (!words)
		return NULL;
	if (bg_vulkan)
	{
		if ((code = bg_vulkan_container(words, count * sizeof(*words), source, fragment, size)) == NULL)
			*error = strdup("its uniforms are not vec4s");
	}
#ifdef _WIN32
	else if (bg_d3d11)
	{
		char *why = NULL;
		char *hlsl = bg_hlsl(words, count, fragment, &why);
		unsigned long dxbc_size = 0;
		unsigned int *dxbc;

		if (!hlsl)
			*error = why ? why : strdup("SPIRV-Cross");
		else if ((dxbc = bg_dxbc(hlsl, fragment, &dxbc_size, error)) != NULL)
		{
			if ((code = bg_vulkan_container(dxbc, dxbc_size, source, fragment, size)) == NULL)
				*error = strdup("its uniforms are not vec4s");
			free(dxbc);
		}
		free(hlsl);
	}
#endif
#ifdef __APPLE__
	else
	{
		char *why = NULL;

		if ((code = bg_msl(words, count, fragment, &why)) != NULL)
			*size = (unsigned long)strlen(code);
		else
			*error = why ? why : strdup("SPIRV-Cross");
	}
#endif
	free(words);
	return code;
}

#ifdef HALO_SHADER_PREP
/* (port/linux/game/render_enumerate.c: a map's first frame is being drawn
through every shader, unseen) */
int render_enumerate_active(void);
#endif

/* Draw priority adapted from Milenko, ChupathingyCE #2173, GPL-3.0-or-later
 * https://github.com/ChupathingyCE/chupathingyce/commit/d5966d5f76f0df7c6c34f7dbe9cf1281c2643070
 * Forerunner moves pending stages at the existing readiness check. Keep
 * both groups FIFO without scanning a map's prep list under the mutex. */
static void bg_shader_link_locked(struct bg_shader_job *job, struct bg_shader_job *after)
{
	job->previous = after;
	job->next = after ? after->next : bg_jobs.first;
	if (job->next)
		job->next->previous = job;
	else
		bg_jobs.last = job;
	if (after)
		after->next = job;
	else
		bg_jobs.first = job;
	job->queued = TRUE;
}

static void bg_shader_unlink_locked(struct bg_shader_job *job)
{
	if (job->previous)
		job->previous->next = job->next;
	else
		bg_jobs.first = job->next;
	if (job->next)
		job->next->previous = job->previous;
	else
		bg_jobs.last = job->previous;
	if (bg_jobs.hurried_last == job)
		bg_jobs.hurried_last = job->previous;
	job->next = job->previous = NULL;
	job->queued = FALSE;
}

static void bg_shader_hurry_locked(struct bg_shader_job *job)
{
	if (!bg.selecting_draw || bg.test_active || !job->queued || job->hurried)
		return;
#ifdef HALO_SHADER_PREP
	if (render_enumerate_active())
		return;
#endif
	if (job->previous != bg_jobs.hurried_last)
	{
		bg_shader_unlink_locked(job);
		bg_shader_link_locked(job, bg_jobs.hurried_last);
	}
	job->hurried = TRUE;
	bg_jobs.hurried_last = job;
}

static void *bg_compiler_thread(void *unused)
{
	(void)unused;
	pthread_mutex_lock(&bg_jobs.lock);
	for (;;)
	{
		struct bg_shader_job *job;
		char *msl, *error = NULL;
		unsigned long size = 0;

		/* Always give shader compilation priority over disk writes. */
		while (!bg_jobs.first && (!bg_jobs.saves || bg_jobs.saving))
			pthread_cond_wait(&bg_jobs.wake, &bg_jobs.lock);
		if (!bg_jobs.first)
		{
			struct bg_pipeline_save *save = bg_jobs.saves;
			bg_jobs.saves = save->next;
			if (!bg_jobs.saves)
				bg_jobs.last_save = NULL;
			bg_jobs.saving = TRUE;
			pthread_mutex_unlock(&bg_jobs.lock);
			bg_pipeline_store(save->id, save->data, save->size);
			pthread_mutex_lock(&bg_jobs.lock);
			bg_jobs.save_bytes -= sizeof(*save) + save->size;
			free(save);
			bg_jobs.saving = FALSE;
			pthread_cond_broadcast(&bg_jobs.finished);
			continue;
		}
		job = bg_jobs.first;
		bg_shader_unlink_locked(job);
		pthread_mutex_unlock(&bg_jobs.lock);

		msl = bg_compile(job->source, job->shader->fragment, job->what, &error, &size);
		if (msl)
			bg_cache_write(job->shader->hash, job->shader->uniform_size, msl, size);

		pthread_mutex_lock(&bg_jobs.lock);
		job->shader->code = msl;
		job->shader->code_size = size;
		job->shader->error = error;
		job->shader->done = TRUE;
		pthread_cond_broadcast(&bg_jobs.finished);
	}
	return NULL;
}

/* the backend's name in the cache: its folder, and part of its versions */
static const char *bg_backend_folder(void)
{
	return bg_vulkan ? "vulkan" : bg_d3d11 ? "d3d11" : "metal";
}

static void bg_pipeline_drain(void)
{
	pthread_mutex_lock(&bg_jobs.lock);
	bg_jobs.save_enabled = FALSE;
	while (bg_jobs.save_bytes)
		pthread_cond_wait(&bg_jobs.finished, &bg_jobs.lock);
	pthread_mutex_unlock(&bg_jobs.lock);
}

struct bg_disk_entry
{
	const char *name;
	Uint64 time, size;
	int priority;
};

/* Keep the small translated shaders and map lists a pipeline depends
 * on. On PC a single map's driver blobs alone can exceed the budget.
 * Only admit final names produced by this backend, never staging files. */
static int bg_disk_priority(const char *name)
{
	if (strspn(name, "0123456789abcdef") == 16)
	{
		if (!strcmp(name + 16, ".pipeline"))
			return 0;
		if (!strcmp(name + 16, ".shader"))
			return 1;
	}
	if (!strncmp(name, "map-", 4))
	{
		size_t length = strlen(name);
		size_t passes = sizeof("map-.passes") - 1;
		if (length > passes && length < passes + sizeof(bg_jobs.map) &&
			!strcmp(name + length - (sizeof(".passes") - 1), ".passes") && !strpbrk(name, "/\\:"))
			return 2;
		size_t fixed = sizeof("map-.programs") - 1;

		if (length > fixed && length < fixed + sizeof(bg_jobs.map) &&
			!strcmp(name + length - (sizeof(".programs") - 1), ".programs") && !strpbrk(name, "/\\:"))
			return 2;
	}
	return -1;
}

static int bg_disk_compare(const void *first, const void *second)
{
	const struct bg_disk_entry *a = first, *b = second;

	if (a->priority != b->priority)
		return a->priority - b->priority;
	if (a->time != b->time)
		return a->time < b->time ? -1 : 1;
	return strcmp(a->name, b->name);
}

static void bg_cache_trim(const char *folder)
{
	int count = 0, index, used = 0;
	char **names = SDL_GlobDirectory(folder, "*", 0, &count);
	struct bg_disk_entry *entries = names && count > 0 ? calloc((size_t)count, sizeof(*entries)) : NULL;
	Uint64 total = 0;
	char path[1200];

	for (index = 0; entries && index < count; index++)
	{
		SDL_PathInfo info;
		int priority = bg_disk_priority(names[index]);
		int length;

		if (priority < 0)
			continue;
		length = snprintf(path, sizeof(path), "%s/%s", folder, names[index]);
		if (length < 0 || (size_t)length >= sizeof(path) || !SDL_GetPathInfo(path, &info) ||
			info.type != SDL_PATHTYPE_FILE || !info.size)
			continue;
		entries[used].name = names[index];
		entries[used].priority = priority;
		entries[used].time = (Uint64)info.modify_time;
		entries[used].size = info.size;
		total += info.size;
		used++;
	}
	if (total > BG_SHADER_CACHE_MAXIMUM)
	{
		qsort(entries, (size_t)used, sizeof(*entries), bg_disk_compare);
		for (index = 0; index < used && total > BG_SHADER_CACHE_MAXIMUM; index++)
		{
			snprintf(path, sizeof(path), "%s/%s", folder, entries[index].name);
			if (remove(path) == 0)
				total -= entries[index].size;
		}
	}
	free(entries);
	SDL_free(names);
}
static void bg_cache_start(void)
{
	unsigned int major = 0, minor = 0, patch = 0;
	glslang_version_t glslang;
	char versions[160];
	int index;

	glslang_get_version(&glslang);
#if defined(__APPLE__) || defined(_WIN32)
	spvc_get_version(&major, &minor, &patch);
#endif
	snprintf(versions, sizeof(versions), "%s %d glslang %d.%d.%d%s spirv-cross %u.%u.%u bgfx %d",
		bg_backend_folder(), BG_SHADER_CACHE_FORMAT, glslang.major, glslang.minor, glslang.patch,
		glslang.flavor ? glslang.flavor : "", major, minor, patch, BGFX_API_VERSION);
#ifdef _WIN32
	/* (Direct3D 11's DXBC is the compiler's: its version and flags too) */
	if (bg_d3d11)
	{
		size_t used = strlen(versions);

		snprintf(versions + used, sizeof(versions) - used, " d3dcompiler %s flags %x", bg_d3d_compiler_identity,
			BG_D3DCOMPILE_FLAGS);
	}
#endif
	bg_jobs.versions = bg_hash(versions, strlen(versions), 14695981039346656037ULL);
	snprintf(bg_jobs.folder, sizeof(bg_jobs.folder), "%s/bgfx/%s", platform_folder(_port_folder_cache),
		bg_backend_folder());
	{
		char parent[1100];

		snprintf(parent, sizeof(parent), "%s/bgfx", platform_folder(_port_folder_cache));
		SDL_CreateDirectory(parent);
		if (!SDL_CreateDirectory(bg_jobs.folder))
			*bg_jobs.folder = 0;
	}
	if (*bg_jobs.folder)
		bg_cache_trim(bg_jobs.folder);
	for (index = 0; index < BG_COMPILER_THREADS; index++)
	{
		pthread_t thread;

		if (pthread_create(&thread, NULL, bg_compiler_thread, NULL) == 0)
		{
			pthread_detach(thread);
			bg_jobs.started = TRUE;
		}
	}
	if (bg_vulkan && bg_jobs.started && atexit(bg_pipeline_drain) == 0)
		bg_jobs.save_enabled = TRUE;
}

static struct bg_shader *bg_shader_failed(struct bg_shader *shader, const char *what, const char *why)
{
	platform_log("bgfx: the %s shader %016llx fails: %s", what, (unsigned long long)shader->hash, why);
	shader->failed = TRUE;
	return shader;
}

/* a shader made from its code (on this thread: bgfx's) */
static void bg_shader_finish(struct bg_shader *shader, char *msl, unsigned long size, const char *what)
{
	shader->shader = bg_vulkan || bg_d3d11 ? bgfx_create_shader(bgfx_copy(msl, (uint32_t)size)) :
		bg_container(msl, shader->fragment);
	if (!BGFX_HANDLE_IS_VALID(shader->shader))
		bg_shader_failed(shader, what, "bgfx refused it");
}

/* whether the shader is made, finishing it if its thread is done */
static BOOL bg_shader_ready(struct bg_shader *shader)
{
	char *msl, *error;
	unsigned long size;
	struct bg_shader_job *job;

	if (!shader || shader->failed)
		return FALSE;
	if (BGFX_HANDLE_IS_VALID(shader->shader))
		return TRUE;
	if (!shader->job)
		return FALSE;
	pthread_mutex_lock(&bg_jobs.lock);
	if (!shader->done)
	{
		bg_shader_hurry_locked(shader->job);
		pthread_mutex_unlock(&bg_jobs.lock);
		return FALSE;
	}
	msl = shader->code, shader->code = NULL;
	size = shader->code_size;
	error = shader->error, shader->error = NULL;
	job = shader->job, shader->job = NULL;
	pthread_mutex_unlock(&bg_jobs.lock);
	bg.account.translated++;
	if (msl)
		bg_shader_finish(shader, msl, size, job->what);
	else
		bg_shader_failed(shader, job->what, error ? error : "it does not compile");
	if (!msl && config_boolean("debug.gpu_stats"))
		platform_log("%s", job->source);
	free(msl);
	free(error);
	free(job->source);
	free(job);
	return !shader->failed;
}

static struct bg_shader *bg_shader_find(Uint64 hash)
{
	struct bg_shader *shader;

	for (shader = bg.shaders[hash % BG_SHADER_BUCKETS]; shader; shader = shader->next)
	{
		if (shader->hash == hash)
			return shader;
	}
	return NULL;
}

static struct bg_shader *bg_shader_add(Uint64 hash, BOOL fragment, unsigned long uniform_size)
{
	struct bg_shader *shader = calloc(1, sizeof(*shader));

	shader->hash = hash;
	shader->fragment = fragment;
	shader->uniform_size = uniform_size;
	shader->shader = (bgfx_shader_handle_t)BGFX_INVALID_HANDLE;
	shader->next = bg.shaders[hash % BG_SHADER_BUCKETS];
	bg.shaders[hash % BG_SHADER_BUCKETS] = shader;
	return shader;
}

/* a shader of the translators' GLSL: found, read from the cache folder, or
handed to a compiler thread (bg_shader_ready tells when it is made; wait
waits for it, for the renderer's own shaders) */
static struct bg_shader *bg_shader_get(const char *glsl, BOOL fragment, int flags, const char *what, BOOL wait)
{
	struct bg_shader *shader;
	char *source, *msl;
	unsigned long uniform_size = 0, size = 0;
	double start = stats_seconds();
	Uint64 hash;

	source = bg_vulkan_glsl(glsl, fragment, flags, &uniform_size);
	if (!source)
		return &bg_failed_shader;
	hash = bg_hash(source, strlen(source), fragment ? 14695981039346656037ULL : 1469598103934665603ULL);
	if ((shader = bg_shader_find(hash)) != NULL)
	{
		free(source);
		return shader;
	}
	shader = bg_shader_add(hash, fragment, uniform_size);
	if ((msl = bg_cache_read(hash, NULL, &size)) != NULL)
	{
		bg_shader_finish(shader, msl, size, what);
		free(msl);
		free(source);
		bg.account.loaded++;
		bg.account.load_seconds += stats_seconds() - start;
		return shader;
	}
	if (wait || !bg_jobs.started)
	{
		char *error = NULL;

		msl = bg_compile(source, fragment, what, &error, &size);
		if (msl)
		{
			bg_cache_write(hash, uniform_size, msl, size);
			bg_shader_finish(shader, msl, size, what);
		}
		else
		{
			bg_shader_failed(shader, what, error ? error : "it does not compile");
		}
		free(msl);
		free(error);
		free(source);
		bg.account.translated++;
		bg.account.translate_seconds += stats_seconds() - start;
		return shader;
	}
	{
		struct bg_shader_job *job = calloc(1, sizeof(*job));

		job->shader = shader;
		job->source = source;
		snprintf(job->what, sizeof(job->what), "%s", what);
		shader->job = job;
		pthread_mutex_lock(&bg_jobs.lock);
		bg_shader_link_locked(job, bg_jobs.last);
		pthread_cond_signal(&bg_jobs.wake);
		pthread_mutex_unlock(&bg_jobs.lock);
	}
	return shader;
}

static struct bg_shader *bg_vertex_shader_world(struct vertex_shader_object *program, BOOL immediate, BOOL lit, BOOL plasma, BOOL world)
{
	void **slot = world ? &program->bg_world_shader[(immediate ? 1 : 0) + (plasma ? 2 : 0)] :
		&program->bg_shader[(immediate ? 1 : 0) + (lit ? 2 : 0) + (plasma ? 4 : 0)];

	if (!*slot)
	{
		struct nv2a_vertex_lighting lighting = program->lighting;
		lighting.world_wanted = world;
		/* (packed normals are unpacked as they are staged: bg_vertex_element) */
		char *glsl = nv2a_vertex_shader_to_glsl(program->instructions, program->instruction_count, 0,
			lit ? &lighting : NULL, plasma);

		*slot = bg_shader_get(glsl, FALSE, 0, "vertex", FALSE);
		free(glsl);
	}
	return bg_shader_ready(*slot) ? *slot : NULL;
}

static struct bg_shader *bg_vertex_shader(struct vertex_shader_object *program, BOOL immediate, BOOL lit, BOOL plasma)
{
	return bg_vertex_shader_world(program, immediate, lit, plasma, FALSE);
}

static struct bg_shader *bg_fragment_shader(const struct nv2a_pixel_shader_key *key, int flags)
{
	/* This bucket is process-local. Use the GL word hash for the same
	 * padded key and keep the persistent shader hash unchanged. */
	unsigned long hash = hash_words(key, sizeof(*key)) ^ (unsigned long)flags;
	struct bg_fragment **bucket = &bg.fragments[hash % BG_SHADER_BUCKETS], *entry;
	char *glsl;

	for (entry = *bucket; entry; entry = entry->next)
	{
		if (entry->hash == hash && entry->flags == flags && !memcmp(&entry->key, key, sizeof(*key)))
			return bg_shader_ready(entry->shader) ? entry->shader : NULL;
	}
	glsl = nv2a_pixel_shader_to_glsl(key);
	entry = calloc(1, sizeof(*entry));
	entry->hash = hash;
	entry->key = *key;
	entry->flags = flags;
	entry->shader = bg_shader_get(glsl, TRUE, flags, "pixel", FALSE);
	free(glsl);
	entry->next = *bucket;
	*bucket = entry;
	return bg_shader_ready(entry->shader) ? entry->shader : NULL;
}

/* ---------- each map's programs, made at its loading screen */

static FILE *bg_pairs_open(const char *map, const char *mode)
{
	char path[1200];

	if (!*bg_jobs.folder || !*map)
		return NULL;
	snprintf(path, sizeof(path), "%s/map-%s.programs", bg_jobs.folder, map);
	return fopen(path, mode);
}

static BOOL bg_pair_known(Uint64 vertex, Uint64 fragment, BOOL add)
{
	unsigned long bucket = (unsigned long)((vertex * 31 + fragment) % BG_SHADER_BUCKETS);
	struct bg_pair *pair;

	for (pair = bg_jobs.pairs[bucket]; pair; pair = pair->next)
	{
		if (pair->vertex == vertex && pair->fragment == fragment)
			return TRUE;
	}
	if (add && (pair = calloc(1, sizeof(*pair))) != NULL)
	{
		pair->vertex = vertex;
		pair->fragment = fragment;
		pair->next = bg_jobs.pairs[bucket];
		bg_jobs.pairs[bucket] = pair;
	}
	return FALSE;
}

/* a program drawn with on the current map, listed for its next load */
static void bg_pair_record(Uint64 vertex, Uint64 fragment)
{
	Uint64 record[2];

	if (bg_pair_known(vertex, fragment, TRUE))
		return;
	if (!bg_jobs.pairs_file)
		bg_jobs.pairs_file = bg_pairs_open(bg_jobs.map, "ab");
	if (!bg_jobs.pairs_file)
		return;
	record[0] = vertex;
	record[1] = fragment;
	fwrite(record, sizeof(record), 1, bg_jobs.pairs_file);
	fflush(bg_jobs.pairs_file);
}

/* the map whose tags are loaded (cache_files.c, through d3d8_gl.c: on the
game's thread, which may not be bgfx's), its programs made at the next
frames (bg_warm) */
static void bg_map_loaded(const char *map)
{
	pthread_mutex_lock(&bg_jobs.lock);
	snprintf(bg_jobs.warm_map, sizeof(bg_jobs.warm_map), "%s", map ? map : "");
	bg_jobs.warm_pending = TRUE;
	pthread_mutex_unlock(&bg_jobs.lock);
}

static bgfx_program_handle_t bg_program_get(struct bg_shader *vertex, struct bg_shader *fragment);

/* a map has loaded since bgfx started (the main menu's ui.map is the first):
the Vulkan start note's frames are counted from it (bg_frame_out) */
#if defined(HALO_HALO2) && !defined(HALO_GLES) && defined(HALO_SHADER_PREP)
static BOOL bg_ark_warming;
#endif
static BOOL bg_map_seen;

/* the current map's listed programs, a few a frame (bg_present): their
shaders read from the cache folder (missing ones are left for the draws) */
static struct bg_shader *bg_shader_cached(Uint64 hash, BOOL fragment)
{
	struct bg_shader *shader;
	if ((shader = bg_shader_find(hash)) == NULL)
	{
		unsigned long uniform_size = 0, size = 0;
		char *msl = bg_cache_read(hash, &uniform_size, &size);

		if (msl)
		{
			shader = bg_shader_add(hash, fragment, uniform_size);
			bg_shader_finish(shader, msl, size, fragment ? "pixel" : "vertex");
			free(msl);
			bg.account.loaded++;
		}
	}
	return shader && shader->fragment == fragment ? shader : NULL;
}

static void bg_warm(void)
{
	unsigned long made = 0;

	if (bg_jobs.warm_pending)
	{
		char map[64];
		unsigned long bucket;
		FILE *file;

		pthread_mutex_lock(&bg_jobs.lock);
		snprintf(map, sizeof(map), "%s", bg_jobs.warm_map);
		bg_jobs.warm_pending = FALSE;
		pthread_mutex_unlock(&bg_jobs.lock);
		bg_map_seen = TRUE;
		/* the list of the map now loaded */
		if (bg_jobs.pairs_file)
			fclose(bg_jobs.pairs_file);
		bg_jobs.pairs_file = NULL;
		for (bucket = 0; bucket < BG_SHADER_BUCKETS; bucket++)
		{
			while (bg_jobs.pairs[bucket])
			{
				struct bg_pair *next = bg_jobs.pairs[bucket]->next;

				free(bg_jobs.pairs[bucket]);
				bg_jobs.pairs[bucket] = next;
			}
		}
		snprintf(bg_jobs.map, sizeof(bg_jobs.map), "%s", map);
		free(bg_jobs.warm_list);
		bg_jobs.warm_list = NULL;
		bg_jobs.warm_count = bg_jobs.warm_next = 0;
		if ((file = bg_pairs_open(map, "rb")) != NULL)
		{
			Uint64 record[2];
			unsigned long capacity = 0;

			while (fread(record, sizeof(record), 1, file) == 1)
			{
				if (bg_pair_known(record[0], record[1], TRUE))
					continue;
				if (bg_jobs.warm_count + 2 > capacity)
				{
					Uint64 *grown;

					capacity = capacity ? capacity * 2 : 512;
					if (!(grown = realloc(bg_jobs.warm_list, capacity * sizeof(Uint64))))
						break;
					bg_jobs.warm_list = grown;
				}
				bg_jobs.warm_list[bg_jobs.warm_count++] = record[0];
				bg_jobs.warm_list[bg_jobs.warm_count++] = record[1];
			}
			fclose(file);
			if (bg_jobs.warm_count)
				platform_log("bgfx: making %lu programs of %s", bg_jobs.warm_count / 2, map);
		}
	}
	while (bg_jobs.warm_next < bg_jobs.warm_count && made < BG_WARM_PER_FRAME)
	{
		struct bg_shader *pair[2];
		int which;

		for (which = 0; which < 2; which++)
		{
			Uint64 hash = bg_jobs.warm_list[bg_jobs.warm_next + which];

			pair[which] = bg_shader_cached(hash, which == 1);
		}
		if (pair[0] && pair[1] && BGFX_HANDLE_IS_VALID(pair[0]->shader) && BGFX_HANDLE_IS_VALID(pair[1]->shader))
			bg_program_get(pair[0], pair[1]);
		bg_jobs.warm_next += 2;
		made++;
	}
	if (bg_jobs.warm_next && bg_jobs.warm_next >= bg_jobs.warm_count)
	{
		free(bg_jobs.warm_list);
		bg_jobs.warm_list = NULL;
		bg_jobs.warm_count = bg_jobs.warm_next = 0;
	}
}

static struct bg_program *bg_program_entry(struct bg_shader *vertex, struct bg_shader *fragment);

static bgfx_program_handle_t bg_program_get(struct bg_shader *vertex, struct bg_shader *fragment)
{
	return bg_program_entry(vertex, fragment)->program;
}

static struct bg_program *bg_program_entry(struct bg_shader *vertex, struct bg_shader *fragment)
{
	unsigned long hash = (unsigned long)(((uintptr_t)vertex >> 4) ^ ((uintptr_t)fragment >> 2) * 31);
	struct bg_program **bucket = &bg.programs[hash % BG_SHADER_BUCKETS], *entry;

	for (entry = *bucket; entry; entry = entry->next)
	{
		if (entry->vertex == vertex && entry->fragment == fragment)
			return entry;
	}
	entry = calloc(1, sizeof(*entry));
	entry->vertex = vertex;
	entry->fragment = fragment;
	entry->program = bgfx_create_program(vertex->shader, fragment->shader, false);
	bg.account.programs++;
	entry->next = *bucket;
	*bucket = entry;
#if defined(HALO_HALO2) && !defined(HALO_GLES) && defined(HALO_SHADER_PREP)
	if (!bg_ark_warming)
#endif
		bg_pair_record(vertex->hash, fragment->hash);
	return entry;
}

/* Select both stages together. An enhanced compiler job or failed link
 * must never pair a lit vertex shader with an unlit pixel shader. */
static struct bg_program *bg_model_program(struct vertex_shader_object *program, BOOL immediate, unsigned int *plasma_mask,
	struct nv2a_pixel_shader_key *key, int flags, struct bg_shader **vertex, struct bg_shader **fragment)
{
	struct bg_program *entry;

	/* an OpenSauce map's model shader extensions (key->opensauce_model, set
	by bg_draw): lit for each pixel whatever display.per_pixel_lighting
	says, as OpenSauce draws them, by a program that hands on its normal and
	world position; else as the draw would be without them */

	if (key->opensauce_model && program->lighting.lights && !program->lighting_failed &&
		(program->lighting.lights == 2 || program->lighting.world_found))
	{
		key->per_pixel_lighting = (unsigned char)program->lighting.lights;
		key->plasma_model = *plasma_mask != 0;
		*vertex = bg_vertex_shader_world(program, immediate, TRUE, *plasma_mask != 0, TRUE);
		*fragment = bg_fragment_shader(key, flags);
		entry = *vertex && *fragment ? bg_program_entry(*vertex, *fragment) : NULL;
		if (entry && BGFX_HANDLE_IS_VALID(entry->program))
			return entry;
	}
	key->opensauce_model = 0;
	key->per_pixel_lighting = program->lighting.lights && !program->lighting_failed && per_pixel_lighting() ?
		(unsigned char)program->lighting.lights : 0;
	key->plasma_model = (unsigned char)(*plasma_mask && key->per_pixel_lighting);
	*vertex = bg_vertex_shader(program, immediate, key->per_pixel_lighting != 0, *plasma_mask != 0);
	*fragment = bg_fragment_shader(key, flags);
	entry = *vertex && *fragment ? bg_program_entry(*vertex, *fragment) : NULL;
	if ((!entry || !BGFX_HANDLE_IS_VALID(entry->program)) && *plasma_mask)
	{
		/* A pending/failed effect must not remove a native model, or pair
		 * an effect vertex shader with an ordinary pixel shader. */
		*plasma_mask = 0;
		key->plasma_model = 0;
		*vertex = bg_vertex_shader(program, immediate, key->per_pixel_lighting != 0, FALSE);
		*fragment = bg_fragment_shader(key, flags);
		entry = *vertex && *fragment ? bg_program_entry(*vertex, *fragment) : NULL;
	}
	if ((!entry || !BGFX_HANDLE_IS_VALID(entry->program)) && key->per_pixel_lighting)
	{
		key->per_pixel_lighting = 0;
		*vertex = bg_vertex_shader(program, immediate, FALSE, FALSE);
		*fragment = bg_fragment_shader(key, flags);
		entry = *vertex && *fragment ? bg_program_entry(*vertex, *fragment) : NULL;
	}
	return entry;
}

/* ---------- state (Xbox render states hold OpenGL's enumerants) */

/* GL_NEVER (0x200) to GL_ALWAYS (0x207) as bgfx's test (1 less ... 8 always) */
static unsigned bg_compare(DWORD function)
{
	static const unsigned char tests[8] = { 7, 1, 3, 2, 5, 6, 4, 8 };

	return function >= 0x200 && function <= 0x207 ? tests[function - 0x200] : 8;
}

static unsigned bg_stencil_operation(DWORD operation)
{
	switch (operation)
	{
	case 0x1e00: return 1; /* keep */
	case 0x1e01: return 2; /* replace */
	case 0x1e02: return 4; /* increment, clamped */
	case 0x1e03: return 6; /* decrement, clamped */
	case 0x150a: return 7; /* invert */
	case 0x8507: return 3; /* increment, wrapped */
	case 0x8508: return 5; /* decrement, wrapped */
	default: return 0;
	}
}

static uint64_t bg_blend_factor(DWORD factor)
{
	switch (factor)
	{
	case 0: return BGFX_STATE_BLEND_ZERO;
	case 1: return BGFX_STATE_BLEND_ONE;
	case 0x300: return BGFX_STATE_BLEND_SRC_COLOR;
	case 0x301: return BGFX_STATE_BLEND_INV_SRC_COLOR;
	case 0x302: return BGFX_STATE_BLEND_SRC_ALPHA;
	case 0x303: return BGFX_STATE_BLEND_INV_SRC_ALPHA;
	case 0x304: return BGFX_STATE_BLEND_DST_ALPHA;
	case 0x305: return BGFX_STATE_BLEND_INV_DST_ALPHA;
	case 0x306: return BGFX_STATE_BLEND_DST_COLOR;
	case 0x307: return BGFX_STATE_BLEND_INV_DST_COLOR;
	case 0x308: return BGFX_STATE_BLEND_SRC_ALPHA_SAT;
	/* (bg_blend_state supplies the appropriate color for each pass) */
	case 0x8001: case 0x8003: return BGFX_STATE_BLEND_FACTOR;
	case 0x8002: case 0x8004: return BGFX_STATE_BLEND_INV_FACTOR;
	default: return BGFX_STATE_BLEND_ONE;
	}
}

static uint64_t bg_blend_operation(DWORD operation)
{
	switch (operation)
	{
	case D3DBLENDOP_SUBTRACT: return BGFX_STATE_BLEND_EQUATION_SUB;
	case D3DBLENDOP_REVSUBTRACT:
	case D3DBLENDOP_REVSUBTRACTSIGNED: return BGFX_STATE_BLEND_EQUATION_REVSUB;
	case D3DBLENDOP_MIN: return BGFX_STATE_BLEND_EQUATION_MIN;
	case D3DBLENDOP_MAX: return BGFX_STATE_BLEND_EQUATION_MAX;
	default: return BGFX_STATE_BLEND_EQUATION_ADD;
	}
}

/* Adapted from ChupathingyCE 95f196e95c (Milenko). A weapon meter can
 * add source x brightness to destination x tint. bgfx has one constant
 * per draw, so scale the destination first in the same sequential view.
 * Keep the two actual states for Vulkan pipeline preparation. */
struct bg_meter_pass
{
	uint64_t state;
	uint32_t rgba;
};

static uint64_t bg_blend_state(uint64_t state, uint32_t *rgba, struct bg_meter_pass *meter)
{
	DWORD *rs = D3D__RenderState;
	DWORD src, dst;
	uint64_t source, destination, operation;
	BOOL src_alpha, dst_alpha;

	meter->state = 0;
	/* (D3DCOLOR's ARGB as bgfx's RGBA) */
	*rgba = (uint32_t)((rs[D3DRS_BLENDCOLOR] << 8) | (rs[D3DRS_BLENDCOLOR] >> 24));
	if (!rs[D3DRS_ALPHABLENDENABLE])
		return state;
	src = rs[D3DRS_SRCBLEND];
	dst = rs[D3DRS_DESTBLEND];
	source = bg_blend_factor(src);
	destination = bg_blend_factor(dst);
	operation = bg_blend_operation(rs[D3DRS_BLENDOP]);
	src_alpha = src == D3DBLEND_CONSTANTALPHA || src == D3DBLEND_INVCONSTANTALPHA;
	dst_alpha = dst == D3DBLEND_CONSTANTALPHA || dst == D3DBLEND_INVCONSTANTALPHA;
	if (src_alpha || dst_alpha)
	{
		DWORD other = src_alpha ? dst : src;
		uint32_t alpha = (rs[D3DRS_BLENDCOLOR] >> 24) * 0x01010101u;

		if (other != D3DBLEND_CONSTANTCOLOR && other != D3DBLEND_INVCONSTANTCOLOR)
			*rgba = alpha;
		else if (operation == BGFX_STATE_BLEND_EQUATION_ADD && !bg.test_active)
		{
			/* Leave depth writes to the final pass. */
			meter->state = (state & ~(uint64_t)BGFX_STATE_WRITE_Z) |
				BGFX_STATE_BLEND_FUNC(BGFX_STATE_BLEND_ZERO, destination);
			meter->rgba = dst_alpha ? alpha : *rgba;
			if (src_alpha) *rgba = alpha;
			return state | BGFX_STATE_BLEND_FUNC(source, BGFX_STATE_BLEND_ONE);
		}
	}
	return state | BGFX_STATE_BLEND_FUNC(source, destination) | BGFX_STATE_BLEND_EQUATION(operation);
}

#if defined(_WIN32) && defined(HALO_64BIT) && !defined(HALO_SERVER)
/* Native stencil bits 0 and 1 belong to the weapon and alpha-tested
 * decals. Bit 2 records visible foreground BSP diffuse samples. */
enum { bg_pathtrace_coverage_bit = 4 };
static BOOL bg_pathtrace_coverage_active;
static unsigned int bg_pathtrace_coverage_draws;
#endif

/* the draw's state from the render states (apply_raster_state's), and its
stencil (the back's read mask carries the write mask, bgfx's convention); the blend
constant in *rgba */
static uint64_t bg_state(BOOL has_depth, uint64_t topology, uint32_t *stencil, uint32_t *back_stencil,
	uint32_t *rgba, struct bg_meter_pass *meter)
{
	DWORD *rs = D3D__RenderState;
	DWORD write = rs[D3DRS_COLORWRITEENABLE];
	uint64_t state = topology;

	if (write & D3DCOLORWRITEENABLE_RED)
		state |= BGFX_STATE_WRITE_R;
	if (write & D3DCOLORWRITEENABLE_GREEN)
		state |= BGFX_STATE_WRITE_G;
	if (write & D3DCOLORWRITEENABLE_BLUE)
		state |= BGFX_STATE_WRITE_B;
	if (write & D3DCOLORWRITEENABLE_ALPHA)
		state |= BGFX_STATE_WRITE_A;
	if (has_depth && rs[D3DRS_ZENABLE])
	{
		state |= (uint64_t)bg_compare(rs[D3DRS_ZFUNC]) << BGFX_STATE_DEPTH_TEST_SHIFT;
		if (rs[D3DRS_ZWRITEENABLE])
			state |= BGFX_STATE_WRITE_Z;
	}
	*stencil = *back_stencil = BGFX_STENCIL_NONE;
	if (has_depth && bg.depth_stencil && rs[D3DRS_STENCILENABLE])
	{
		DWORD mask = rs[D3DRS_STENCILWRITEMASK] & 0xff;
		unsigned fail = bg_stencil_operation(rs[D3DRS_STENCILFAIL]);
		unsigned depth_fail = bg_stencil_operation(rs[D3DRS_STENCILZFAIL]);
		unsigned pass = bg_stencil_operation(rs[D3DRS_STENCILPASS]);

		/* (writing no bits: every operation keeps) */
		if (!mask)
			fail = depth_fail = pass = 1;
		*stencil = ((uint32_t)bg_compare(rs[D3DRS_STENCILFUNC]) << BGFX_STENCIL_TEST_SHIFT) |
			BGFX_STENCIL_FUNC_REF(rs[D3DRS_STENCILREF] & 0xff) | BGFX_STENCIL_FUNC_RMASK(rs[D3DRS_STENCILMASK] & 0xff) |
			((uint32_t)fail << BGFX_STENCIL_OP_FAIL_S_SHIFT) | ((uint32_t)depth_fail << BGFX_STENCIL_OP_FAIL_Z_SHIFT) |
			((uint32_t)pass << BGFX_STENCIL_OP_PASS_Z_SHIFT);
		if (mask && mask != 0xff)
			*back_stencil = BGFX_STENCIL_FUNC_RMASK(mask);
#if defined(_WIN32) && defined(HALO_64BIT) && !defined(HALO_SERVER)
		/* Only the primary BSP's diffuse pass enters this scope. Equal depth
		 * and native stencil rejection still decide which fragments pass. */
		if (bg_pathtrace_coverage_active && !mask && (state & BGFX_STATE_WRITE_RGB) &&
			rs[D3DRS_STENCILFUNC] == D3DCMP_EQUAL && !(rs[D3DRS_STENCILREF] & 0xff) &&
			!(rs[D3DRS_STENCILMASK] & bg_pathtrace_coverage_bit) &&
			rs[D3DRS_ZENABLE] && rs[D3DRS_ZFUNC] == D3DCMP_EQUAL && !rs[D3DRS_ZWRITEENABLE])
		{
			*stencil = (*stencil & ~BGFX_STENCIL_OP_PASS_Z_MASK) |
				BGFX_STENCIL_FUNC_REF(bg_pathtrace_coverage_bit) | BGFX_STENCIL_OP_PASS_Z_REPLACE;
			*back_stencil = BGFX_STENCIL_FUNC_RMASK(bg_pathtrace_coverage_bit);
			bg_pathtrace_coverage_draws++;
		}
#endif
	}
	/* the cull mode names the winding to discard (GL_CW, GL_CCW), in the
	target's rows from the top, as Metal's are */
	if (draw_cull_mode(rs[D3DRS_CULLMODE]) == 0x900)
		state |= BGFX_STATE_CULL_CW;
	else if (draw_cull_mode(rs[D3DRS_CULLMODE]) == 0x901)
		state |= BGFX_STATE_CULL_CCW;
	/* (Metal rasterizes a multisampled target's samples anyway; Direct3D 11
	and OpenGL only with it) */
	if (bg.target_samples > 1)
		state |= BGFX_STATE_MSAA;
	if (rs[D3DRS_FILLMODE] == D3DFILL_WIREFRAME)
		bg_log_once("wireframe");
	return bg_blend_state(state, rgba, meter);
}

/* ---------- views

bgfx draws a frame as views, in order: each has one frame buffer, rectangle
and clear. A view of its own starts at each change of target, at each clear
after draws, when the viewport moves (the hardware viewport must be
Direct3D's, since the vertex shaders compute their positions in it), and
after a draw of the renderer's own (bg_composite_copy). */

static void bg_view_set(bgfx_frame_buffer_handle_t framebuffer, const unsigned short rect[4], BOOL new_view)
{
	if (bg.view_used && (new_view || framebuffer.idx != bg.view_framebuffer.idx ||
		memcmp(rect, bg.view_rect, sizeof(bg.view_rect))))
	{
		if (bg.view + 2 < BG_MAXIMUM_VIEWS)
			bg.view++;
		else
			bg_log_once("more views than a frame has");
		bg.view_used = FALSE;
		bgfx_set_view_mode(bg.view, BGFX_VIEW_MODE_SEQUENTIAL);
		bgfx_set_view_clear(bg.view, BGFX_CLEAR_NONE, 0, 1.0f, 0);
	}
	bg.view_framebuffer = framebuffer;
	memcpy(bg.view_rect, rect, sizeof(bg.view_rect));
	bgfx_set_view_frame_buffer(bg.view, framebuffer);
	bgfx_set_view_rect(bg.view, rect[0], rect[1], rect[2], rect[3], 0.0f, 1.0f);
}

/* ---------- render targets (render_target_get's) */

/* display.anti_aliasing's multisampling, as the OpenGL path's (its
render_target_multisample): the samples a pixel of the screen's targets, or
0. Such a target's bgfx texture is made with that many samples: bgfx draws
into a multisampled texture of its own and resolves it into the target's
texture at the end of each view, so what samples or copies the target reads
the resolved pixels. Every target at the screen's size is multisampled, the
back buffer, its depth buffer and what is drawn with them (a frame
buffer's attachments have the same samples). A change of the setting
between frames makes new targets (bg_target_get's key), cleared once as
any new one. FXAA is a separate pre-HUD pass; SMAA and supersampling
remain OpenGL-only. */
#if defined(HALO_HALO2) && !defined(HALO_GLES)
static BOOL bg_h3_frame_float_on;
static BOOL bg_h3_quarter_fog;
static void bg_h3fo_make(void);
static void bg_h3f_programs_make(void);
static void bg_h3_frame_number(uint32_t frame_number);

static BOOL bg_title_float_target(void)
{
#ifdef HALO_OPENXR
	if (bg_openxr.current)
		return FALSE;
#endif
	return bg_h3_frame_float_on;
}
#endif
static int bg_screen_samples(bgfx_texture_format_t color_format)
{
	static int unsupported;
	const bgfx_caps_t *caps;
	int samples;

	if (anti_aliasing() != _anti_aliasing_msaa)
		return 0;
#if defined(HALO_HALO2) && !defined(HALO_GLES)
	/* (a Halo 3 level's frame pass reads the depth buffer, and only Metal
	resolves a multisampled one's samples: h3_frame_bgfx.inl) */
	if (bg_title_float_target())
	{
		static BOOL said;

		if (!said)
			platform_log("anti-aliasing: no multisampling on a Halo 3 level with this renderer: its frame pass reads the "
				"depth buffer, which bgfx cannot read multisampled here");
		said = TRUE;
		return 0;
	}
#endif
	samples = anti_aliasing_values[anti_aliasing_value].samples;
	caps = bgfx_get_caps();
	/* The eye/screen color, native BGRA8 intermediates and depth must all
	 * support this count, including devices with gaps in their sample masks. */
	for (; samples >= 2; samples /= 2)
	{
		uint32_t bit = samples >= 16 ? BGFX_CAPS_FORMAT_TEXTURE_FRAMEBUFFER_MSAA_X16 :
			samples >= 8 ? BGFX_CAPS_FORMAT_TEXTURE_FRAMEBUFFER_MSAA_X8 :
			samples >= 4 ? BGFX_CAPS_FORMAT_TEXTURE_FRAMEBUFFER_MSAA_X4 : BGFX_CAPS_FORMAT_TEXTURE_FRAMEBUFFER_MSAA_X2;

		if ((caps->formats[color_format] & bit) && (caps->formats[BGFX_TEXTURE_FORMAT_BGRA8] & bit) &&
			(caps->formats[bg.depth_format] & bit))
			break;
	}
	if (samples < 2)
	{
		if (!unsupported++)
			platform_log("anti-aliasing: bgfx's renderer has no multisampled targets, so none");
		return 0;
	}
	if (samples != anti_aliasing_values[anti_aliasing_value].samples && !unsupported++)
		platform_log("anti-aliasing: bgfx's renderer has %dx multisampling at most here", samples);
	return samples;
}

/* a target's texture flags; a multisampled depth buffer is write-only
(nothing samples it, and bgfx makes no frame buffer of one it would have to
resolve) */
static uint64_t bg_samples_flags(int samples, BOOL depth)
{
	uint64_t flags;

	switch (samples)
	{
	case 2: flags = BGFX_TEXTURE_RT_MSAA_X2; break;
	case 4: flags = BGFX_TEXTURE_RT_MSAA_X4; break;
	case 8: flags = BGFX_TEXTURE_RT_MSAA_X8; break;
	default: return BGFX_TEXTURE_RT;
	}
	return depth ? flags | BGFX_TEXTURE_RT_WRITE_ONLY : flags;
}

static struct bg_target **bg_target_bucket(DWORD data)
{
	return &bg.targets[((data >> 12) ^ (data >> 20)) % BG_TARGET_BUCKETS];
}

/* Both native screen targets and owned eye targets retire through the same
 * framebuffer cache. bgfx defers GPU destruction until queued draws finish. */
static void bg_target_framebuffers_release(bgfx_texture_handle_t texture)
{
	struct bg_framebuffer **link = &bg.framebuffers;
	while (*link)
	{
		struct bg_framebuffer *entry = *link;
		if (entry->color == texture.idx || entry->depth == texture.idx)
		{
			if (bg.view_framebuffer.idx == entry->handle.idx)
				bg.view_framebuffer = (bgfx_frame_buffer_handle_t)BGFX_INVALID_HANDLE;
			if (bg.framebuffer.idx == entry->handle.idx)
				bg.framebuffer = (bgfx_frame_buffer_handle_t)BGFX_INVALID_HANDLE;
			if (BGFX_HANDLE_IS_VALID(entry->handle)) bgfx_destroy_frame_buffer(entry->handle);
			*link = entry->next; free(entry);
		}
		else link = &entry->next;
	}
}

/* A format change is committed between frames, as on OpenGL. Only native
 * screen colour targets change; saved maps, depth and shadow targets do not. */
static void bg_hdr_targets_retire(void)
{
	unsigned long bucket;
	for (bucket = 0; bucket < BG_TARGET_BUCKETS; bucket++)
	{
		struct bg_target **link = &bg.targets[bucket];
		while (*link)
		{
			struct bg_target *entry = *link;
			if (entry->screen_buffer && !entry->depth)
			{
				if (bg.target_color == entry) bg.target_color = NULL;
				if (BGFX_HANDLE_IS_VALID(entry->texture))
				{
					bg_target_framebuffers_release(entry->texture);
					bgfx_destroy_texture(entry->texture);
				}
				*link = entry->next; free(entry);
			}
			else link = &entry->next;
		}
	}
}

#if defined(HALO_HALO2) && !defined(HALO_GLES)
#define bg_screen_float() (hdr.active || bg_title_float_target())
#else
#define bg_screen_float() (hdr.active)
#endif

/* the screen's multisampled depth buffer made readable, not write-only
(bg_samples_flags): OpenSauce's post-processing reads it for its G-buffer
(opensauce_postprocess_bgfx.inl), which asks for it on a map that draws
some and lets it go as the map unloads. bgfx resolves its samples to one
on every renderer: bgpp_depth_readable_ask */
static BOOL bg_depth_readable;

static struct bg_target *bg_target_get(const D3DSurface *surface)
{
	struct bg_target *entry;
	unsigned long width, height;
	float scale[2] = { 1.0f, 1.0f };
	BOOL depth, readable;
	BOOL screen_buffer = FALSE;
	int samples = 0;

	if (!surface || !surface->Data)
		return NULL;
	surface_dimensions(surface, &width, &height, &depth);
#ifdef HALO_OPENXR
	if (bg_openxr.current && !depth && surface->Data == device.back_buffer.Data)
		return bg_openxr.draw_target;
#endif
	/* the screen's targets are drawn at the screen's scale, the secondary
	target at the 3D view's pixels with its samples (it is drawn with the
	back buffer's depth buffer, and a frame buffer is one size:
	render_target_scale), and the shadow maps at display.shadow_resolution's */
	if (width == (unsigned long)halo_screen_width() && height == SCREEN_HEIGHT)
	{
		screen_buffer = TRUE;
		scale[0] = screen_scale[0];
		scale[1] = screen_scale[1];
		samples = bg_screen_samples(bg_screen_float() ? BGFX_TEXTURE_FORMAT_RGBA16F : BGFX_TEXTURE_FORMAT_BGRA8);
	}
	else if (!depth && width == SECONDARY_TARGET_WIDTH && height == SECONDARY_TARGET_HEIGHT)
	{
		screen_buffer = TRUE;
		render_target_scale(_render_target_secondary, scale);
		samples = bg_screen_samples(bg_screen_float() ? BGFX_TEXTURE_FORMAT_RGBA16F : BGFX_TEXTURE_FORMAT_BGRA8);
	}
	else if (!depth && surface_is_shadow_map(surface))
	{
		scale[0] = (float)halo_shadow_map_scale();
		scale[1] = scale[0];
	}
#ifdef HALO_OPENXR
	/* Screen-sized intermediates and depth use the acquired eye's actual
	   pixels; the game keeps its logical viewport and existing target code. */
	if (bg_openxr.current &&
		((width == (unsigned long)halo_screen_width() && height == SCREEN_HEIGHT) ||
		 (!depth && width == SECONDARY_TARGET_WIDTH && height == SECONDARY_TARGET_HEIGHT)))
	{
		scale[0] = (float)bg_openxr.current->target.pixel_width / width;
		scale[1] = (float)bg_openxr.current->target.pixel_height / height;
		samples = bg_openxr.draw_target ? bg_openxr.draw_target->samples : 0;
	}
#endif
	readable = depth && samples > 1 && bg_depth_readable;
	for (entry = *bg_target_bucket(surface->Data); entry; entry = entry->next)
	{
		/* (one bgfx would not make is kept, so it is asked for once, and is
		no target: what would draw into it is left out) */
		if (entry->data == surface->Data && entry->width == width && entry->height == height && entry->depth == depth &&
			entry->scale[0] == scale[0] && entry->scale[1] == scale[1] && entry->samples == samples && entry->readable == readable)
			return BGFX_HANDLE_IS_VALID(entry->texture) ? entry : NULL;
	}
	entry = calloc(1, sizeof(*entry));
	entry->data = surface->Data;
	entry->width = width;
	entry->readable = readable;
	entry->height = height;
	entry->depth = depth;
	entry->screen_buffer = screen_buffer;
	entry->format = depth ? bg.depth_format : screen_buffer && bg_screen_float() ? BGFX_TEXTURE_FORMAT_RGBA16F : BGFX_TEXTURE_FORMAT_BGRA8;
	entry->scale[0] = scale[0];
	entry->scale[1] = scale[1];
	entry->samples = samples;
	entry->pixel_width = (unsigned long)(width * scale[0] + 0.5f);
	entry->pixel_height = (unsigned long)(height * scale[1] + 0.5f);
	entry->texture = bgfx_create_texture_2d((uint16_t)entry->pixel_width, (uint16_t)entry->pixel_height, false, 1,
		entry->format,
		bg_samples_flags(samples, depth && !readable) | BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP, NULL, 0);
	if (!BGFX_HANDLE_IS_VALID(entry->texture) && entry->format == BGFX_TEXTURE_FORMAT_RGBA16F)
	{
		/* Keep this frame drawable in native SDR and disable HDR at the next
		 * frame boundary. The cached fallback prevents retries per draw. */
		bg.hdr_failed = TRUE;
		entry->format = BGFX_TEXTURE_FORMAT_BGRA8;
		entry->texture = bgfx_create_texture_2d((uint16_t)entry->pixel_width, (uint16_t)entry->pixel_height, false, 1,
			entry->format, bg_samples_flags(samples, FALSE) | BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP, NULL, 0);
		bg_log_once("HDR screen allocation failed; native SDR fallback is kept");
	}
	/* (cleared once: what a new target holds is undefined) */
	entry->fresh = TRUE;
	entry->next = *bg_target_bucket(entry->data);
	*bg_target_bucket(entry->data) = entry;
	if (!BGFX_HANDLE_IS_VALID(entry->texture))
	{
		platform_log("bgfx: a %lux%lu %s target (%d samples) cannot be made, so it is not drawn", entry->pixel_width,
			entry->pixel_height, depth ? "depth" : "color", samples);
		return NULL;
	}
	return entry;
}

/* the back buffer's size in the game's units and in pixels, for the menus'
pointer (ui_point_view_get); FALSE before there is one */
static BOOL bg_back_buffer_size(int *width, int *height, int *pixel_width, int *pixel_height)
{
	struct bg_target *back_buffer = bg.ready ? bg_target_get(&device.back_buffer) : NULL;

	if (!back_buffer)
		return FALSE;
	*width = (int)back_buffer->width;
	*height = (int)back_buffer->height;
	*pixel_width = (int)back_buffer->pixel_width;
	*pixel_height = (int)back_buffer->pixel_height;
	return TRUE;
}

/* the color target last drawn into at this address, or NULL */
#ifndef HALO_CONSOLE_NO_GPU_TRACE
static void bg_draw_list_frame(int phase)
{
	const bgfx_stats_t *stats;
	uint16_t index;

	if (phase == 0)
	{
		bgfx_set_debug(BGFX_DEBUG_PROFILER, (bgfx_frame_buffer_handle_t)BGFX_INVALID_HANDLE, 0);
		return;
	}
	if (phase == 1)
	{
		return;
	}
	stats = bgfx_get_stats();
	fprintf(draw_list.file, "# bgfx frame: %u draws, %u views, cpu %.3f ms, gpu %.3f ms\n", stats->numDraw,
		(unsigned)stats->numViews, stats->cpuTimerFreq ? (double)(stats->cpuTimeEnd - stats->cpuTimeBegin) * 1000.0 /
		(double)stats->cpuTimerFreq : 0.0, stats->gpuTimerFreq ? (double)(stats->gpuTimeEnd - stats->gpuTimeBegin) *
		1000.0 / (double)stats->gpuTimerFreq : 0.0);
	for (index = 0; index < stats->numViews; index++)
	{
		const bgfx_view_stats_t *view = &stats->viewStats[index];
		fprintf(draw_list.file, "# bgfx view %u %s: cpu %.3f ms", (unsigned)view->view,
			view->name, stats->cpuTimerFreq ?
			(double)(view->cpuTimeEnd - view->cpuTimeBegin) * 1000.0 / (double)stats->cpuTimerFreq : 0.0);
		if (view->gpuFrameNum && stats->gpuTimerFreq)
			fprintf(draw_list.file, ", gpu %.3f ms", (double)(view->gpuTimeEnd - view->gpuTimeBegin) * 1000.0 /
				(double)stats->gpuTimerFreq);
		fprintf(draw_list.file, "\n");
	}
	bgfx_set_debug(BGFX_DEBUG_NONE, (bgfx_frame_buffer_handle_t)BGFX_INVALID_HANDLE, 0);
}
#endif

static struct bg_target *bg_target_find(DWORD data)
{
	struct bg_target *entry, *best = NULL;

#ifdef HALO_OPENXR
	if (bg_openxr.current && data == bg_openxr.current->target.data)
		return bg_openxr.draw_target;
#endif
	for (entry = *bg_target_bucket(data); entry; entry = entry->next)
	{
		if (entry->data == data && !entry->depth && entry->last_rendered &&
			(!best || entry->last_rendered > best->last_rendered))
			best = entry;
	}
	return best;
}

static bgfx_frame_buffer_handle_t bg_framebuffer_get(struct bg_target *color, struct bg_target *depth)
{
	uint16_t color_index = color ? color->texture.idx : UINT16_MAX, depth_index = depth ? depth->texture.idx : UINT16_MAX;
	struct bg_framebuffer *entry;
	bgfx_texture_handle_t attachments[2];
	uint8_t count = 0;

	for (entry = bg.framebuffers; entry; entry = entry->next)
	{
		if (entry->color == color_index && entry->depth == depth_index)
			return entry->handle;
	}
	/* (bg_target_get gives only targets with a texture; one without is
	left out all the same, as bgfx reads its texture by the handle) */
	if (color && BGFX_HANDLE_IS_VALID(color->texture))
		attachments[count++] = color->texture;
	if (depth && BGFX_HANDLE_IS_VALID(depth->texture))
		attachments[count++] = depth->texture;
	if (!count)
		return (bgfx_frame_buffer_handle_t)BGFX_INVALID_HANDLE;
	entry = calloc(1, sizeof(*entry));
	entry->color = color_index;
	entry->depth = depth_index;
	entry->handle = bgfx_create_frame_buffer_from_handles(count, attachments, false);
	if (!BGFX_HANDLE_IS_VALID(entry->handle))
		bg_log_once("a frame buffer bgfx would not make");
	entry->next = bg.framebuffers;
	bg.framebuffers = entry;
	return entry->handle;
}

#ifdef HALO_OPENXR
static BOOL bg_composite_copy(bgfx_frame_buffer_handle_t framebuffer, unsigned long width, unsigned long height,
	bgfx_texture_handle_t source, const unsigned short *rect);

/* Retiring an owned eye texture also invalidates the cached framebuffers
 * that name it. bgfx defers their destruction until queued draws finish. */
static void bg_openxr_msaa_release(int eye)
{
	struct bg_target *target = &bg_openxr.msaa[eye];
	if (target->pixel_width && BGFX_HANDLE_IS_VALID(target->texture))
	{
		bg_target_framebuffers_release(target->texture);
		bgfx_destroy_texture(target->texture);
	}
	memset(target, 0, sizeof(*target));
	target->texture = (bgfx_texture_handle_t)BGFX_INVALID_HANDLE;
}

static struct bg_target *bg_openxr_msaa_target(struct bg_openxr_image *image, int eye)
{
	struct bg_target *target = &bg_openxr.msaa[eye];
	bgfx_texture_format_t format = hdr.active ? BGFX_TEXTURE_FORMAT_RGBA16F : image->target.format;
	int samples;

	if (bg_openxr.menu_requested)
		return &image->target;
	samples = bg_screen_samples(format);
	if ((!hdr.active && samples < 2) ||
		!BGFX_HANDLE_IS_VALID(bg.copy) || !BGFX_HANDLE_IS_VALID(bg.full_quad))
	{
		bg_openxr_msaa_release(eye);
		return &image->target;
	}
	if (target->samples != samples || target->pixel_width != image->target.pixel_width ||
		target->pixel_height != image->target.pixel_height || target->format != format)
	{
		bg_openxr_msaa_release(eye);
		*target = image->target; target->samples = samples;
		target->format = format;
		target->texture = bgfx_create_texture_2d((uint16_t)target->pixel_width, (uint16_t)target->pixel_height, false, 1,
			format, bg_samples_flags(samples, FALSE) | (format == BGFX_TEXTURE_FORMAT_RGBA16F ? 0 : BGFX_TEXTURE_SRGB) |
			BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP,
			NULL, 0);
		if (!BGFX_HANDLE_IS_VALID(target->texture))
		{
			if (hdr.active) bg.hdr_failed = TRUE;
			bg_log_once("headset MSAA target unavailable; native single-sample rendering is kept");
		}
	}
	if (!BGFX_HANDLE_IS_VALID(target->texture)) return &image->target;
	/* Logical viewport settings may change without a swapchain resize. */
	target->data = image->target.data; target->width = image->target.width; target->height = image->target.height;
	memcpy(target->scale, image->target.scale, sizeof(target->scale));
	return target;
}

int xgpu_openxr_frame_begin(struct vr_openxr_frame *frame, int cinematic)
{
	BOOL native_menu;

	if (!frame || !bg.ready || !bg_vulkan || bg_openxr.begun)
		return 0;
	if (!vr_openxr_frame_begin(frame))
		return 0;
	bg_openxr.begun = TRUE;
	bg_openxr.rendering_eye = -1;
	bg_openxr.rendered[0] = bg_openxr.rendered[1] = FALSE;
	bg_openxr.eye[0] = bg_openxr.eye[1] = NULL;
	bg_openxr.draw_target = NULL;
	bg_openxr.failed = FALSE;
	native_menu = platform_menus_active();
	bg_openxr.menu_requested = vr_openxr_menu_active(native_menu) || cinematic;
	bg_openxr.cinematic = cinematic;
	bg_openxr.menu_rendered = FALSE;
	bg_openxr.hud_transform = NULL;
	bg_openxr.scope_texture = (bgfx_texture_handle_t)BGFX_INVALID_HANDLE;
	bg_openxr.menu_aspect = 0.0f;
	/* Transient Guide overlays reuse both eye targets on dismissal.
	 * A real menu or disabling MSAA still retires unnecessary storage. */
	if ((native_menu && !cinematic) || (!hdr.active && anti_aliasing() != _anti_aliasing_msaa))
	{
		bg_openxr_msaa_release(0);
		bg_openxr_msaa_release(1);
	}
	/* As in HaloCE-VR (astromaddie), keep scripted camera motion on a
	   flat cinema screen. Menus and cinematics share the native quad. */
	if (bg_openxr.menu_requested)
		frame->should_render = FALSE;
	return 1;
}

int xgpu_openxr_eye_begin(int eye)
{
	struct vr_openxr_image image;
	struct bg_openxr_image *entry;
	unsigned long width, height;
	BOOL depth;
	unsigned short rect[4];
	bgfx_frame_buffer_handle_t framebuffer;

	if (!bg_openxr.begun || bg_openxr.current || eye < 0 || eye > 1 || bg_openxr.rendered[eye])
		return 0;
	if (bg.view + 3 >= BG_MAXIMUM_VIEWS)
		goto failed;
	if (!vr_openxr_eye_acquire(eye, &image))
		goto failed;
	if (!image.width || !image.height || image.width > UINT16_MAX || image.height > UINT16_MAX)
		goto failed;
	for (entry = bg_openxr.images; entry && entry->handle != image.handle; entry = entry->next)
		;
	if (!entry)
	{
		entry = calloc(1, sizeof(*entry));
		if (!entry)
			goto failed;
		entry->handle = image.handle;
		entry->bgra = image.bgra;
		entry->target.pixel_width = image.width;
		entry->target.pixel_height = image.height;
		entry->target.format = image.bgra ? BGFX_TEXTURE_FORMAT_BGRA8 : BGFX_TEXTURE_FORMAT_RGBA8;
		entry->target.texture = bgfx_create_texture_2d((uint16_t)image.width, (uint16_t)image.height, false, 1,
			image.bgra ? BGFX_TEXTURE_FORMAT_BGRA8 : BGFX_TEXTURE_FORMAT_RGBA8,
			BGFX_TEXTURE_RT | BGFX_TEXTURE_SRGB | BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP, NULL, image.handle);
		entry->next = bg_openxr.images;
		bg_openxr.images = entry;
	}
	if (!BGFX_HANDLE_IS_VALID(entry->target.texture))
		goto failed;
	if (entry->target.pixel_width != image.width || entry->target.pixel_height != image.height || entry->bgra != image.bgra)
		goto failed;
	surface_dimensions(&device.back_buffer, &width, &height, &depth);
	if (!width || !height)
		goto failed;
	entry->target.data = device.back_buffer.Data;
	entry->target.width = width;
	entry->target.height = height;
	entry->target.scale[0] = (float)image.width / width;
	entry->target.scale[1] = (float)image.height / height;
	bg_openxr.draw_target = bg_openxr_msaa_target(entry, eye);
	framebuffer = bg_framebuffer_get(bg_openxr.draw_target, NULL);
	if (!BGFX_HANDLE_IS_VALID(framebuffer) && bg_openxr.draw_target != &entry->target)
	{
		if (hdr.active) bg.hdr_failed = TRUE;
		struct bg_target rejected = *bg_openxr.draw_target;
		bg_openxr_msaa_release(eye);
		bg_openxr.msaa[eye] = rejected;
		bg_openxr.msaa[eye].texture = (bgfx_texture_handle_t)BGFX_INVALID_HANDLE;
		bg_openxr.draw_target = &entry->target;
		framebuffer = bg_framebuffer_get(bg_openxr.draw_target, NULL);
	}
	if (!BGFX_HANDLE_IS_VALID(framebuffer))
		goto failed;
	bg_openxr.eye[eye] = bg_openxr.current = entry;
	bg_openxr.rendering_eye = eye;
	/* Defined contents even if the game produces no geometry for this eye. */
	rect[0] = rect[1] = 0;
	rect[2] = (unsigned short)image.width;
	rect[3] = (unsigned short)image.height;
	bg_view_set(framebuffer, rect, TRUE);
	bgfx_set_view_clear(bg.view, BGFX_CLEAR_COLOR, 0x000000ff, 1.0f, 0);
	bgfx_touch(bg.view);
	bg.view_used = TRUE;
	return 1;
failed:
	bg_openxr.failed = TRUE;
	bg_openxr.draw_target = NULL;
	return 0;
}

/* Reuse the flat color target and the normal resolve shader. No readback,
 * extra swapchain, per-frame texture creation or cross-queue wait. */
void xgpu_openxr_scope_capture(void)
{
	struct bg_target *source;
	if (!bg_openxr.begun || bg_openxr.current || bg_openxr.menu_requested) return;
	source = bg_target_get(&device.back_buffer);
	if (source) bg_openxr.scope_texture = source->texture;
}

void xgpu_openxr_scope_draw(const float rect[4])
{
	struct bg_target *eye = bg_openxr.draw_target;
	bgfx_frame_buffer_handle_t framebuffer;
	if (!eye || !BGFX_HANDLE_IS_VALID(bg_openxr.scope_texture) ||
		eye->texture.idx == bg_openxr.scope_texture.idx) return;
	framebuffer = bg_framebuffer_get(eye, NULL);
	if (bg_composite_copy(framebuffer, eye->pixel_width, eye->pixel_height, bg_openxr.scope_texture, NULL))
	{
		/* The copy owns this view. Limit only its viewport to the inset. */
		bgfx_set_view_rect(bg.view, (uint16_t)(eye->pixel_width * rect[0]),
			(uint16_t)(eye->pixel_height * rect[1]), (uint16_t)(eye->pixel_width * rect[2]),
			(uint16_t)(eye->pixel_height * rect[3]), 0.f, 1.f);
	}
}

void xgpu_openxr_eye_end(void)
{
	if (!bg_openxr.current)
		return;
	if (bg_openxr.draw_target != &bg_openxr.current->target)
	{
		bgfx_frame_buffer_handle_t destination = bg_framebuffer_get(&bg_openxr.current->target, NULL);
		/* A new view resolves the multisampled source before it is read.
		 * The runtime image stays single-sample; the same queue owns both. */
		if (!BGFX_HANDLE_IS_VALID(destination) || !bg_composite_copy(destination,
			bg_openxr.current->target.pixel_width, bg_openxr.current->target.pixel_height,
			bg_openxr.draw_target->texture, NULL)) bg_openxr.failed = TRUE;
	}
	if (!bg_openxr.failed) bg_openxr.rendered[bg_openxr.rendering_eye] = TRUE;
	bg_openxr.current = NULL;
	bg_openxr.draw_target = NULL;
	bg_openxr.rendering_eye = -1;
}

/* bg_start chooses same-thread bgfx rendering before init. After bgfx_frame
   the Vulkan queue has received both eyes and their release-layout barriers.
   OpenXR uses that same queue; no CPU readback or per-eye device-idle wait. */
static void bg_openxr_frame_submitted(void)
{
	int submitted;
	enum vr_openxr_layer layer = _vr_layer_none;

	if (!bg_openxr.begun)
		return;
	submitted = bgfx_vk_openxr_finish_frame();
	vr_openxr_eye_release(0);
	vr_openxr_eye_release(1);
	if (submitted && !bg_openxr.failed)
	{
		if (bg_openxr.menu_rendered)
			layer = bg_openxr.cinematic ? _vr_layer_cinematic : _vr_layer_menu;
		else if (bg_openxr.rendered[0] && bg_openxr.rendered[1])
			layer = _vr_layer_stereo;
	}
	vr_openxr_frame_end(layer, bg_openxr.menu_aspect);
	bg_openxr.begun = FALSE;
	bg_openxr.current = NULL;
	bg_openxr.draw_target = NULL;
	bg_openxr.eye[0] = bg_openxr.eye[1] = NULL;
	bg_openxr.rendering_eye = -1;
	bg_openxr.menu_rendered = FALSE;
	bg_openxr.menu_requested = FALSE;
}
#endif

/* the targets' frame buffer bound (bind_targets'); FALSE if there is
nothing to draw into */
static BOOL bg_bind_targets(BOOL *has_depth)
{
	struct bg_target *color = bg_target_get(device.render_target);
	struct bg_target *depth = bg_target_get(device.depth_stencil);

	if (depth && !depth->depth)
		depth = NULL;
	if (color && depth && (color->pixel_width != depth->pixel_width || color->pixel_height != depth->pixel_height))
	{
		/* (bgfx's frame buffers are one size) */
		bg_log_once("a depth buffer of another size than its target");
		depth = NULL;
	}
	if (color && depth && color->samples != depth->samples)
	{
		/* (nor of other samples) */
		bg_log_once("a depth buffer of other samples than its target");
		depth = NULL;
	}
	if (!color && !depth)
		return FALSE;
	if (color)
	{
		color->last_rendered = device.frame + 1;
		color->written = ++bg.write_serial;
	}
	bg.target_color = color;
	bg.target_depth = depth;
	bg.target_scale[0] = color ? color->scale[0] : depth->scale[0];
	bg.target_scale[1] = color ? color->scale[1] : depth->scale[1];
	bg.target_width = color ? color->pixel_width : depth->pixel_width;
	bg.target_height = color ? color->pixel_height : depth->pixel_height;
	bg.target_samples = color ? color->samples : depth->samples;
	bg.framebuffer = bg_framebuffer_get(color, depth);
	/* (one bgfx would not make: nothing is drawn, rather than into the
	window) */
	if (!BGFX_HANDLE_IS_VALID(bg.framebuffer))
		return FALSE;
	if ((color && color->fresh) || (depth && depth->fresh))
	{
		unsigned short rect[4] = { 0, 0, (unsigned short)bg.target_width, (unsigned short)bg.target_height };
		uint16_t clear = (uint16_t)((color && color->fresh ? BGFX_CLEAR_COLOR : 0) |
			(depth && depth->fresh ? BGFX_CLEAR_DEPTH | (bg.depth_stencil ? BGFX_CLEAR_STENCIL : 0) : 0));

		bg_view_set(bg.framebuffer, rect, TRUE);
		bgfx_set_view_clear(bg.view, clear, 0x000000ff, 1.0f, 0);
		bgfx_touch(bg.view);
		bg.view_used = TRUE;
		if (color)
			color->fresh = FALSE;
		if (depth)
			depth->fresh = FALSE;
	}
	*has_depth = depth != NULL;
	return TRUE;
}

/* a rectangle of the bound targets' units in their pixels, clipped to them */
static BOOL bg_target_rect(float x, float y, float width, float height, unsigned short rect[4])
{
	long x0 = scaled_pixel(x, bg.target_scale[0]);
	long y0 = scaled_pixel(y, bg.target_scale[1]);
	long x1 = scaled_pixel(x + width, bg.target_scale[0]);
	long y1 = scaled_pixel(y + height, bg.target_scale[1]);

	x0 = x0 < 0 ? 0 : x0;
	y0 = y0 < 0 ? 0 : y0;
	x1 = x1 > (long)bg.target_width ? (long)bg.target_width : x1;
	y1 = y1 > (long)bg.target_height ? (long)bg.target_height : y1;
	if (x1 <= x0 || y1 <= y0)
		return FALSE;
	rect[0] = (unsigned short)x0;
	rect[1] = (unsigned short)y0;
	rect[2] = (unsigned short)(x1 - x0);
	rect[3] = (unsigned short)(y1 - y0);
	return TRUE;
}

/* the levels of a texture the game renders one at a time, in one mipmapped
texture (mip_composite_get's), a render target drawn into level by level
before the draw that samples it sets any state (bg_composite_fill). The
levels the game did not render come from the last one it did, each made in
a target of its own first; the OpenGL path has the driver make them. (A
bgfx blit into the texture is not used: on Metal, a draw in the same frame
sampled the texture as it was before the blit.) The target of the first
level alone when the texture cannot be made, or filling it failed. */
static struct bg_composite *bg_composite_find(const struct xgpu_texture_description *description, DWORD data,
	struct bg_target *first, struct bg_target *targets[BG_COMPOSITE_LEVELS], unsigned long *full,
	unsigned long *rendered)
{
	struct bg_composite *composite;
	unsigned long level, size;

	*full = 1;
	*rendered = 0;
	for (size = description->width > description->height ? description->width : description->height; size > 1; size >>= 1)
		(*full)++;
	if (*full > BG_COMPOSITE_LEVELS || description->levels < 2)
		return NULL;
	for (level = 0; level < *full && level < description->levels; level++)
	{
		unsigned long width = description->width >> level ? description->width >> level : 1;
		unsigned long height = description->height >> level ? description->height >> level : 1;

		targets[level] = level ? bg_target_find(data + xgpu_texture_level_offset(description, level)) : first;
		if (!targets[level] || targets[level]->width != width || targets[level]->height != height ||
			targets[level]->pixel_width != width || targets[level]->pixel_height != height)
			continue;
		*rendered |= 1UL << level;
	}
	if (!(*rendered & 1UL))
		return NULL;
	for (composite = bg.composites; composite; composite = composite->next)
	{
		if (composite->data == data && composite->width == description->width && composite->height == description->height)
			break;
	}
	if (!composite)
	{
		composite = calloc(1, sizeof(*composite));
		composite->data = data;
		composite->width = description->width;
		composite->height = description->height;
		composite->levels = *full;
		composite->texture = bgfx_create_texture_2d((uint16_t)description->width, (uint16_t)description->height, true, 1,
			BGFX_TEXTURE_FORMAT_BGRA8, BGFX_TEXTURE_RT | BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP, NULL, 0);
		for (level = 0; level < BG_COMPOSITE_LEVELS; level++)
		{
			composite->scratch[level] = (bgfx_texture_handle_t)BGFX_INVALID_HANDLE;
			composite->scratch_framebuffer[level] = (bgfx_frame_buffer_handle_t)BGFX_INVALID_HANDLE;
			composite->level_framebuffer[level] = (bgfx_frame_buffer_handle_t)BGFX_INVALID_HANDLE;
		}
		composite->next = bg.composites;
		bg.composites = composite;
	}
	/* (one bgfx would not make: the top level alone, as a target without
	its levels above) */
	return BGFX_HANDLE_IS_VALID(composite->texture) ? composite : NULL;
}

/* a texture drawn over a frame buffer of width by height (linear samples at
the pixels' centers: at half the source's size, the box filter), in a view
of its own, the draw's state untouched (nothing of it is set yet); FALSE if
bgfx has no room for it */
static BOOL bg_composite_copy(bgfx_frame_buffer_handle_t framebuffer, unsigned long width, unsigned long height,
	bgfx_texture_handle_t source, const unsigned short *rect)
{
	if (!BGFX_HANDLE_IS_VALID(bg.copy) || !BGFX_HANDLE_IS_VALID(bg.full_quad) || !BGFX_HANDLE_IS_VALID(framebuffer) ||
		!BGFX_HANDLE_IS_VALID(source))
		return FALSE;
	if (bg.view_used)
	{
		if (bg.view + 2 >= BG_MAXIMUM_VIEWS)
		{
			bg_log_once("more views than a frame has");
			return FALSE;
		}
		bg.view++;
		bg.view_used = FALSE;
	}
	bgfx_set_view_mode(bg.view, BGFX_VIEW_MODE_SEQUENTIAL);
	bgfx_set_view_clear(bg.view, BGFX_CLEAR_NONE, 0, 1.0f, 0);
	bgfx_set_view_frame_buffer(bg.view, framebuffer);
	bgfx_set_view_rect(bg.view, 0, 0, (uint16_t)width, (uint16_t)height, 0.0f, 1.0f);
	/* (the next draw's view is a new one: bg_view_set) */
	bg.view_framebuffer = framebuffer;
	if (rect) bgfx_set_scissor(rect[0], rect[1], rect[2], rect[3]);
	bgfx_set_vertex_buffer(0, bg.full_quad, 0, 4);
	bgfx_set_texture(0, bg.samplers[0], source, BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP);
	bgfx_set_state(BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A | BGFX_STATE_PT_TRISTRIP, 0);
	bgfx_submit(bg.view, bg.copy, 0, BGFX_DISCARD_ALL);
	bg.view_used = TRUE;
	return TRUE;
}

/* the frame buffer of one level of the composite, made the first time */
static bgfx_frame_buffer_handle_t bg_composite_level_framebuffer(struct bg_composite *composite, unsigned long level)
{
	if (!BGFX_HANDLE_IS_VALID(composite->level_framebuffer[level]))
	{
		bgfx_attachment_t attachment;

		bgfx_attachment_init(&attachment, composite->texture, BGFX_ACCESS_WRITE, 0, 1, (uint16_t)level, 0);
		composite->level_framebuffer[level] = bgfx_create_frame_buffer_from_attachment(1, &attachment, false);
	}
	return composite->level_framebuffer[level];
}

/* a level below the game's made of the one above it, in a target of its own
(the composite's own levels are not sampled while one of them is drawn) */
static bgfx_texture_handle_t bg_composite_scratch(struct bg_composite *composite, unsigned long level,
	bgfx_texture_handle_t above)
{
	unsigned long width = composite->width >> level ? composite->width >> level : 1;
	unsigned long height = composite->height >> level ? composite->height >> level : 1;

	if (!BGFX_HANDLE_IS_VALID(composite->scratch[level]))
	{
		composite->scratch[level] = bgfx_create_texture_2d((uint16_t)width, (uint16_t)height, false, 1,
			BGFX_TEXTURE_FORMAT_BGRA8, BGFX_TEXTURE_RT | BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP, NULL, 0);
		if (BGFX_HANDLE_IS_VALID(composite->scratch[level]))
			composite->scratch_framebuffer[level] = bgfx_create_frame_buffer_from_handles(1, &composite->scratch[level], false);
	}
	if (!bg_composite_copy(composite->scratch_framebuffer[level], width, height, above, NULL))
		return (bgfx_texture_handle_t)BGFX_INVALID_HANDLE;
	return composite->scratch[level];
}

/* the composite of a render target texture with levels brought up to date,
before a draw that samples it sets any state: the game's levels copied, the
rest drawn (bg_composite_downsample) and copied */
static void bg_composite_fill(const struct xgpu_texture_description *description, DWORD data, struct bg_target *first)
{
	struct bg_target *targets[BG_COMPOSITE_LEVELS];
	struct bg_composite *composite;
	unsigned long level, full, rendered;
	unsigned long dirty;

	composite = bg_composite_find(description, data, first, targets, &full, &rendered);
	if (!composite)
		return;
	dirty = composite->filled ? rendered ^ composite->rendered_mask : ~0UL;
	for (level = 0; level < full; level++)
	{
		unsigned long bit = 1UL << level;
		if (rendered & bit)
		{
			if (!(dirty & bit) && (composite->sources[level] != targets[level]->texture.idx ||
				composite->written[level] != targets[level]->written))
				dirty |= bit;
		}
		else if (dirty & (bit >> 1))
			dirty |= bit;
	}
	composite->filled_frame = bg.frame;
	if (!dirty)
		return;
	composite->filled = FALSE;
	composite->rendered_mask = rendered;
	for (level = 0; level < full; level++)
	{
		unsigned long width = composite->width >> level ? composite->width >> level : 1;
		unsigned long height = composite->height >> level ? composite->height >> level : 1;
		bgfx_texture_handle_t source;

		if (!(dirty & (1UL << level)))
			continue;
		if (rendered & (1UL << level))
		{
			composite->sources[level] = targets[level]->texture.idx;
			composite->written[level] = targets[level]->written;
			source = targets[level]->texture;
		}
		else
		{
			source = bg_composite_scratch(composite, level,
				(rendered & (1UL << (level - 1))) ? targets[level - 1]->texture : composite->scratch[level - 1]);
		}
		if (!bg_composite_copy(bg_composite_level_framebuffer(composite, level), width, height, source, NULL))
			return;
	}
	composite->filled = TRUE;
}

/* the stages' render target textures with levels, filled before the draw
(bg_bind_textures' conditions) */
static void bg_composites_prepare(void)
{
	int stage;

	for (stage = 0; stage < D3DTSS_MAXSTAGES; stage++)
	{
		D3DBaseTexture *texture = device.textures[stage];
		unsigned long mode = stage_texture_mode(stage);
		struct xgpu_texture_description description;
		struct bg_target *target;

		if (!texture || !texture->Data || mode == 0 || mode == 0x04 || mode == 0x05 || mode == 0x11)
			continue;
		xgpu_texture_describe(texture->Format, texture->Size, &description);
		if (description.linear || description.cube_map || description.levels < 2)
			continue;
		target = bg_target_find(texture->Data);
		if (target && target->width == description.width && target->height == description.height)
			bg_composite_fill(&description, texture->Data, target);
	}
}

static bgfx_texture_handle_t bg_composite_get(const struct xgpu_texture_description *description, DWORD data,
	struct bg_target *first, BOOL *mipmapped)
{
	struct bg_target *targets[BG_COMPOSITE_LEVELS];
	struct bg_composite *composite;
	unsigned long full, rendered;

	*mipmapped = FALSE;
	composite = bg_composite_find(description, data, first, targets, &full, &rendered);
	if (!composite || !composite->filled || composite->filled_frame != bg.frame)
		return first->texture;
	*mipmapped = TRUE;
	return composite->texture;
}

/* ---------- textures */

static unsigned long bg_palette_hash(const D3DCOLOR *palette)
{
	return palette ? (unsigned long)bg_hash(palette, 256 * sizeof(D3DCOLOR), 14695981039346656037ULL) | 1 : 0;
}

static unsigned long bg_level_dimension(unsigned long base, unsigned long level)
{
	unsigned long value = base >> level;

	return value ? value : 1;
}

/* a level of 32-bit texels box-filtered to half its size (or the source's
smaller dimension kept at 1) */
static void bg_downsample(const unsigned char *source, unsigned long width, unsigned long height, unsigned char *out)
{
	unsigned long out_width = width > 1 ? width / 2 : 1, out_height = height > 1 ? height / 2 : 1, x, y, channel;

	for (y = 0; y < out_height; y++)
	{
		for (x = 0; x < out_width; x++)
		{
			unsigned long x0 = x * 2 < width ? x * 2 : width - 1, x1 = x * 2 + 1 < width ? x * 2 + 1 : x0;
			unsigned long y0 = y * 2 < height ? y * 2 : height - 1, y1 = y * 2 + 1 < height ? y * 2 + 1 : y0;

			for (channel = 0; channel < 4; channel++)
				out[(y * out_width + x) * 4 + channel] = (unsigned char)((source[(y0 * width + x0) * 4 + channel] +
					source[(y0 * width + x1) * 4 + channel] + source[(y1 * width + x0) * 4 + channel] +
					source[(y1 * width + x1) * 4 + channel] + 2) / 4);
		}
	}
}

/* A DDS header lets bgfx allocate only the authored mip levels. Texels are
 * uploaded afterward and sampling stops at the last real level, as it does
 * in OpenGL. Copying an Xbox DXT texture's 4x4 mip into smaller levels can
 * leave only transparent corner texels when foliage is viewed at a distance. */
static bgfx_texture_handle_t bg_texture_levels_create(const struct xgpu_texture_description *description, int dxt,
	unsigned long levels)
{
	const bgfx_memory_t *memory = bgfx_alloc(128);
	uint32_t *header = (uint32_t *)memory->data;
	BOOL volume = description->depth > 1;

	memset(header, 0, 128);
	header[0] = 0x20534444; /* "DDS " */
	header[1] = 124;
	/* (caps, height, width, pixel format, level count, depth) */
	header[2] = 0x1 | 0x2 | 0x4 | 0x1000 | 0x20000 | (volume ? 0x800000 : 0);
	header[3] = (uint32_t)description->height;
	header[4] = (uint32_t)description->width;
	header[6] = volume ? (uint32_t)description->depth : 0;
	header[7] = (uint32_t)levels;
	header[19] = 32;
	if (dxt)
	{
		header[20] = 0x4; /* a four-character code */
		header[21] = dxt == 1 ? 0x31545844 : dxt == 3 ? 0x33545844 : 0x35545844; /* "DXT1", "DXT3", "DXT5" */
	}
	else
	{
		/* (A8R8G8B8: bgfx's BGRA8) */
		header[20] = 0x40 | 0x1;
		header[22] = 32;
		header[23] = 0x00ff0000;
		header[24] = 0x0000ff00;
		header[25] = 0x000000ff;
		header[26] = 0xff000000;
	}
	/* (a texture, with levels; a whole cube map, or a volume) */
	header[27] = 0x1000 | 0x400000 | 0x8;
	header[28] = description->cube_map ? 0x200 | 0xfc00 : volume ? 0x200000 : 0;
	/* (Direct3D 11: bgfx makes a texture given its pixels at the start
	D3D11_USAGE_IMMUTABLE unless it is a blit's destination, and the pixels
	set after, by bgfx_update_texture_*, never land: every mipmapped texture
	stayed the zeros here, and the world drew black but for its fog, #2205) */
	return bgfx_create_texture(memory, BGFX_TEXTURE_NONE | (bg_d3d11 ? BGFX_TEXTURE_BLIT_DST : 0) |
		(description->cube_map || volume ? 0 : BGFX_SAMPLER_NONE), 0, NULL);
}

static void bg_texture_upload(struct bg_texture *entry, const unsigned char *base, const D3DCOLOR *palette)
{
	struct xgpu_texture_description *description = &entry->description;
	int dxt = description->compressed && !description->pc_multipurpose
		? xgpu_texture_dxt(description) : 0;
	unsigned long levels = description->levels ? description->levels : 1, level, full = 1, size, face;
	BOOL volume = description->depth > 1;
	double upload_started;
	unsigned long uploaded_bytes = 0;

	if (description->compressed && !xgpu_texture_dxt(description))
	{
		bg_log_once("compressed textures other than DXT");
		entry->failed = TRUE;
		return;
	}
	/* Count CPU preparation and submission here. GPU execution is asynchronous. */
	upload_started = debug_settings.statistics ? stats_seconds() : 0.0;
	/* The ordinary bgfx allocation is sufficient for a complete mip chain. */
	size = description->width > description->height ? description->width : description->height;
	if (volume && description->depth > size)
		size = description->depth;
	for (; size > 1; size >>= 1)
		full++;
	if (levels > full)
		levels = full;
	if (!entry->created)
	{
		bgfx_texture_format_t format = dxt == 1 ? BGFX_TEXTURE_FORMAT_BC1 : dxt == 3 ? BGFX_TEXTURE_FORMAT_BC2 :
			dxt == 5 ? BGFX_TEXTURE_FORMAT_BC3 : BGFX_TEXTURE_FORMAT_BGRA8;

		if (levels > 1 && levels < full)
			entry->texture = bg_texture_levels_create(description, dxt, levels);
		else if (volume)
			entry->texture = bgfx_create_texture_3d((uint16_t)description->width, (uint16_t)description->height,
				(uint16_t)description->depth, levels > 1, format, BGFX_TEXTURE_NONE, NULL, 0);
		else if (description->cube_map)
			entry->texture = bgfx_create_texture_cube((uint16_t)description->width, levels > 1, 1, format,
				BGFX_TEXTURE_NONE, NULL, 0);
		else
			entry->texture = bgfx_create_texture_2d((uint16_t)description->width, (uint16_t)description->height,
				levels > 1, 1, format, BGFX_TEXTURE_NONE | BGFX_SAMPLER_NONE, NULL, 0);
		if (!BGFX_HANDLE_IS_VALID(entry->texture))
		{
			platform_log("bgfx: a %lux%lu texture cannot be made", description->width, description->height);
			entry->failed = TRUE;
			return;
		}
		entry->created = TRUE;
		entry->mipmapped = levels > 1;
	}
	for (face = 0; face < (description->cube_map ? 6UL : 1UL); face++)
	for (level = 0; level < levels; level++)
	{
		unsigned long width = bg_level_dimension(description->width, level);
		unsigned long height = bg_level_dimension(description->height, level);
		unsigned long depth = volume ? bg_level_dimension(description->depth, level) : 1;
		const unsigned char *source = base + face * xgpu_texture_face_size(description) +
			xgpu_texture_level_offset(description, level);
		const bgfx_memory_t *memory;

		/* (Halo PC's cube map: its levels one after another, each the six
		faces', the second and third swapped; xbox_textures.c's upload) */
		if (description->pc_layout && description->cube_map)
			source = base + xgpu_texture_level_offset(description, level) * 6 +
				(face == 1 ? 2 : face == 2 ? 1 : face) * xgpu_texture_level_bytes(description, level);

		if (dxt)
		{
			memory = bgfx_copy(source, (uint32_t)xgpu_texture_level_bytes(description, level));
		}
		else
		{
			memory = bgfx_alloc((uint32_t)(width * height * depth * 4));
			if (!xgpu_texture_decode_level(description, level, source,
				palette, (unsigned long *)memory->data))
				memset(memory->data, 0, width * height * depth * 4);
		}
		if (description->pc_multipurpose)
		{
			unsigned int* texels = (unsigned int*)memory->data;
			unsigned long index;

			for (index = 0; index < width * height * depth; index++)
			{
				unsigned int texel = texels[index];
				unsigned int alpha = texel >> 24;
				unsigned int red = (texel >> 16) & 0xff;
				unsigned int green = (texel >> 8) & 0xff;
				unsigned int blue = texel & 0xff;

				texels[index] = (red << 24) | (blue << 16) |
					(green << 8) | alpha;
			}
		}
		if (upload_started)
			uploaded_bytes += memory->size;
		if (volume)
			bgfx_update_texture_3d(entry->texture, (uint8_t)level, 0, 0, 0, (uint16_t)width, (uint16_t)height,
				(uint16_t)depth, memory);
		else if (description->cube_map)
			bgfx_update_texture_cube(entry->texture, 0, (uint8_t)face, (uint8_t)level, 0, 0, (uint16_t)width,
				(uint16_t)height, memory, UINT16_MAX);
		else
			bgfx_update_texture_2d(entry->texture, 0, (uint8_t)level, 0, 0, (uint16_t)width, (uint16_t)height, memory,
				UINT16_MAX);
	}
	if (upload_started)
	{
		stats_frame.texture_seconds += stats_seconds() - upload_started;
		xgpu_statistics_texture_upload(uploaded_bytes);
	}
}

/* ---------- MCC maps' textures (mcc_texture_bridge.c): their pixels are
immutable allocations outside the Xbox's memory, behind headers whose Data
names nothing, so they are found by the header itself and uploaded once (for
each palette a paletted one is drawn with) */

#if !defined(HALO_MCC) || HALO_MCC
#define BG_MCC_TEXTURE_BUCKETS 512

struct bg_mcc_texture
{
	struct bg_mcc_texture *next;
	const DWORD *resource;
	unsigned long palette_hash;
	struct bg_texture texture;
};

static struct bg_mcc_texture *bg_mcc_textures[BG_MCC_TEXTURE_BUCKETS];

static unsigned long bg_mcc_bucket(const DWORD *resource)
{
	return (unsigned long)((((uintptr_t)resource >> 4) * 2654435761UL) % BG_MCC_TEXTURE_BUCKETS);
}

/* an MCC header's texture, as bg_texture_get's (override: its high-res HUD
stand-in, or -1); -1 if resource is not an MCC texture's header */
static int bg_mcc_texture_get(const DWORD *resource, const D3DCOLOR *palette,
	struct xgpu_texture_description *description, bgfx_texture_handle_t *handle, BOOL *mipmapped, long *override)
{
	struct xgpu_texture_description source;
	const void *pixels;
	unsigned long bytes, hash;
	long hud_asset;
	struct bg_mcc_texture *entry;

	if (!xgpu_mcc_texture_source(resource, &source, &pixels, &bytes, &hud_asset))
		return -1;
	*description = source;
	*override = -1;
	if (hud_asset >= 0 && config_boolean("display.high_res_hud"))
	{
		unsigned long levels;

		if (hud_hires_override_texture(hud_asset, &levels))
		{
			*override = hud_asset;
			return TRUE;
		}
	}
	hash = source.format == 0x0b ? bg_palette_hash(palette) : 0;
	for (entry = bg_mcc_textures[bg_mcc_bucket(resource)]; entry; entry = entry->next)
	{
		if (entry->resource == resource && entry->palette_hash == hash)
			break;
	}
	if (!entry)
	{
		entry = calloc(1, sizeof(*entry));
		if (!entry)
		{
			xgpu_mcc_texture_failed(&source, "no memory for the bgfx renderer's copy");
			return FALSE;
		}
		entry->resource = resource;
		entry->palette_hash = hash;
		entry->texture.description = source;
		entry->texture.override = -1;
		entry->next = bg_mcc_textures[bg_mcc_bucket(resource)];
		bg_mcc_textures[bg_mcc_bucket(resource)] = entry;
		bg_texture_upload(&entry->texture, (const unsigned char *)pixels, palette);
		if (entry->texture.failed || !entry->texture.created)
		{
			entry->texture.failed = TRUE;
			xgpu_mcc_texture_failed(&source, "the bgfx renderer could not make it");
		}
	}
	if (entry->texture.failed)
		return FALSE;
	*handle = entry->texture.texture;
	*mipmapped = entry->texture.mipmapped;
	return TRUE;
}

/* an MCC header going with its map (xgpu_mcc_texture_unbind): its copies */
static void bg_mcc_texture_forget(const DWORD *resource)
{
	struct bg_mcc_texture **link = &bg_mcc_textures[bg_mcc_bucket(resource)];

	while (*link)
	{
		struct bg_mcc_texture *entry = *link;

		if (entry->resource != resource)
		{
			link = &entry->next;
			continue;
		}
		*link = entry->next;
		if (entry->texture.created && bg.ready)
			bgfx_destroy_texture(entry->texture.texture);
		free(entry);
	}
}

/* The loading budget is charged only for a new, usable entry. Reuse
 * draw-time conversion, mip selection and map-owned destruction. */
int xgpu_mcc_texture_prepare_bgfx(DWORD const *resource)
{
	struct bg_mcc_texture *entry;
	struct xgpu_texture_description description;
	bgfx_texture_handle_t handle;
	BOOL mipmapped;
	long override;

	if (!bg_active())
		return FALSE;
	for (entry = bg_mcc_textures[bg_mcc_bucket(resource)]; entry; entry = entry->next)
		if (entry->resource == resource)
			return FALSE;
	if (bg_mcc_texture_get(resource, NULL, &description, &handle, &mipmapped, &override) == TRUE && override < 0)
		return TRUE;
	/* Preparation is optional. A failed allocation must be retryable at draw. */
	bg_mcc_texture_forget(resource);
	return FALSE;
}
#else
#define bg_mcc_texture_get(a0, a1, a2, a3, a4, a5) ((void)sizeof(a0), (void)sizeof(a1), (void)sizeof(a2), (void)sizeof(a3), (void)sizeof(a4), (void)sizeof(a5), -1)
static void bg_mcc_texture_forget(const DWORD *resource)
{
	(void)resource;
}
#endif

/* a stage's texture (xgpu_texture_get's), uploaded again when its pages have
been written; FALSE if it cannot be drawn yet */
static BOOL bg_texture_get(const DWORD *resource, const D3DCOLOR *palette, struct xgpu_texture_description *description,
	bgfx_texture_handle_t *handle, BOOL *mipmapped, long *override)
{
	DWORD data = resource[1], format_word = resource[3], size_word = resource[4];
	BOOL palettized = ((format_word & D3DFORMAT_FORMAT_MASK) >> D3DFORMAT_FORMAT_SHIFT) == 0x0b;
	/* ChupathingyCE 9405047b47 (Milenko). The last palette stays bound
	   on the stage, but only P8 pixels depend on it. Match the MCC cache. */
	unsigned long hash = palettized ? bg_palette_hash(palette) : 0;
	unsigned long bucket = (unsigned long)(bg_hash(&data, sizeof(data), bg_hash(&format_word, sizeof(format_word),
		bg_hash(&size_word, sizeof(size_word), 14695981039346656037ULL))) % BG_TEXTURE_BUCKETS);
	struct bg_texture *entry;
	unsigned long generation, serial;
	BOOL refresh = FALSE;

	*override = -1;
	for (entry = bg.textures[bucket]; entry; entry = entry->next)
	{
		if (entry->data == data && entry->format_word == format_word && entry->size_word == size_word &&
			entry->palette_hash == hash &&
			entry->description.pc_multipurpose ==
			((resource[0] & D3DCOMMON_PORT_PC_MULTIPURPOSE) != 0))
			break;
	}
	if (!entry)
	{
		entry = calloc(1, sizeof(*entry));
		entry->data = data;
		entry->format_word = format_word;
		entry->size_word = size_word;
		entry->palette_hash = hash;
		entry->override = -1;
		xgpu_texture_describe(format_word, size_word, &entry->description);
		entry->description.pc_multipurpose =
			(resource[0] & D3DCOMMON_PORT_PC_MULTIPURPOSE) != 0;
#ifdef HALO_64BIT
		entry->address = (unsigned int)data | PLATFORM_CONTIGUOUS_BASE; /* an Xbox address */
#else
		entry->address = (unsigned long)PLATFORM_PHYSICAL_TO_VIRTUAL(data);
#endif
		entry->size = xgpu_texture_face_size(&entry->description) * (entry->description.cube_map ? 6 : 1);
		entry->next = bg.textures[bucket];
		bg.textures[bucket] = entry;
	}
	*description = entry->description;
	if (entry->failed || !entry->size)
		return FALSE;
	serial = memory_watch_serial();
	if (bg_page_watch_hit(&entry->watch, serial, bg.frame))
		generation = entry->watch.generation;
	else
	{
		generation = memory_watch_generation(entry->address, entry->size);
		refresh = bg_page_watch_store(&entry->watch, serial, bg.frame, generation);
	}
	if (refresh || !entry->generation || generation > entry->generation || entry->override_settings != hud_hires_settings())
	{
		entry->description.pc_layout = (resource[0] & D3DCOMMON_PORT_PC_LAYOUT) != 0;
		entry->description.pc_meter = (resource[0] & D3DCOMMON_PORT_PC_METER) != 0;
		entry->description.pc_multipurpose = (resource[0] & D3DCOMMON_PORT_PC_MULTIPURPOSE) != 0;
		memory_watch_protect(entry->address, entry->size);
		entry->generation = memory_watch_generation(entry->address, entry->size);
		if (!entry->generation)
			entry->generation = 1;
		/* (which bitmap is here may have changed with the pixels, and
		whether it has a high-res stand-in with the settings) */
		entry->override = -1;
		entry->override_settings = hud_hires_settings();
		if (!palettized && !entry->description.cube_map && entry->description.depth == 1)
		{
			unsigned long levels;

			entry->override = hud_hires_override_find(entry->address, entry->description.width,
				entry->description.height, entry->description.levels > 1 ?
				xgpu_texture_level_offset(&entry->description, 1) : xgpu_texture_face_size(&entry->description));
			if (entry->override >= 0 && !hud_hires_override_texture(entry->override, &levels))
				entry->override = -1;
		}
		if (entry->override < 0)
		{
			if (!platform_is_contiguous(xbox_pointer(entry->address)) ||
				!platform_is_contiguous(xbox_pointer(entry->address + entry->size - 1)))
				return FALSE;
			/* (drawn with already this frame: a new texture, so the draws
			before keep the old pixels, as they did on the Xbox) */
			if (entry->created && entry->used_frame == bg.frame)
			{
				bgfx_destroy_texture(entry->texture);
				entry->created = FALSE;
			}
			bg_texture_upload(entry, (const unsigned char *)xbox_pointer(entry->address), palette);
		}
		*description = entry->description;
	}
	*override = entry->override;
	if (entry->override >= 0)
		return TRUE;
	if (entry->failed || !entry->created)
		return FALSE;
	entry->used_frame = bg.frame;
	*handle = entry->texture;
	*mipmapped = entry->mipmapped;
	return TRUE;
}

/* The inherited model Light effects use the ordinary native texture cache:
 * no second visibility field, upload cache or collision query path. Their
 * extra bindings never replace the game's material texture stages 0..3. */
static BOOL bg_model_effects_supported(void)
{
	const bgfx_caps_t *caps = bgfx_get_caps();
	unsigned int i;
	uint32_t needed = BGFX_CAPS_FORMAT_TEXTURE_3D | BGFX_CAPS_FORMAT_TEXTURE_VERTEX;
	if (caps->limits.maxTextureSamplers < 8 || (caps->formats[BGFX_TEXTURE_FORMAT_BGRA8] & needed) != needed ||
		!BGFX_HANDLE_IS_VALID(bg.plasma_white)) return FALSE;
	for (i = 0; i < 2; i++)
		if (!BGFX_HANDLE_IS_VALID(bg.plasma_samplers[i])) return FALSE;
	for (i = 0; i < 4; i++)
		if (!BGFX_HANDLE_IS_VALID(bg.plasma_uniforms[i])) return FALSE;
	return TRUE;
}

static void bg_model_effects_start(void)
{
	static const char *const names[4] = {
		"plasma_model_slots_v4", "plasma_occ_enabled_v4", "plasma_occ_transform0", "plasma_occ_transform1" };
	const bgfx_caps_t *caps = bgfx_get_caps();
	unsigned int i, white = 0xffffffff;
	uint32_t needed = BGFX_CAPS_FORMAT_TEXTURE_3D | BGFX_CAPS_FORMAT_TEXTURE_VERTEX;
	bg.plasma_white = (bgfx_texture_handle_t)BGFX_INVALID_HANDLE;
	for (i = 0; i < 2; i++) bg.plasma_samplers[i] = (bgfx_uniform_handle_t)BGFX_INVALID_HANDLE;
	for (i = 0; i < 4; i++) bg.plasma_uniforms[i] = (bgfx_uniform_handle_t)BGFX_INVALID_HANDLE;
	if (caps->limits.maxTextureSamplers < 8 || (caps->formats[BGFX_TEXTURE_FORMAT_BGRA8] & needed) != needed)
	{
		bg_log_once("model Light effects need vertex volume textures and eight samplers; ordinary lighting is kept");
		return;
	}
	for (i = 0; i < 4; i++) bg.plasma_uniforms[i] = bgfx_create_uniform(names[i], BGFX_UNIFORM_TYPE_VEC4, 1);
	bg.plasma_samplers[0] = bgfx_create_uniform("plasma_occ_texture0", BGFX_UNIFORM_TYPE_SAMPLER, 1);
	bg.plasma_samplers[1] = bgfx_create_uniform("plasma_occ_texture1", BGFX_UNIFORM_TYPE_SAMPLER, 1);
	bg.plasma_white = bgfx_create_texture_3d(1, 1, 1, false, BGFX_TEXTURE_FORMAT_BGRA8, BGFX_TEXTURE_NONE,
		bgfx_copy(&white, sizeof(white)), 0);
	if (!bg_model_effects_supported())
	{
		/* Failed optional setup is tried only at renderer startup. */
		for (i = 0; i < 4; i++)
		{
			if (BGFX_HANDLE_IS_VALID(bg.plasma_uniforms[i])) bgfx_destroy_uniform(bg.plasma_uniforms[i]);
			bg.plasma_uniforms[i] = (bgfx_uniform_handle_t)BGFX_INVALID_HANDLE;
		}
		for (i = 0; i < 2; i++)
		{
			if (BGFX_HANDLE_IS_VALID(bg.plasma_samplers[i])) bgfx_destroy_uniform(bg.plasma_samplers[i]);
			bg.plasma_samplers[i] = (bgfx_uniform_handle_t)BGFX_INVALID_HANDLE;
		}
		if (BGFX_HANDLE_IS_VALID(bg.plasma_white)) bgfx_destroy_texture(bg.plasma_white);
		bg.plasma_white = (bgfx_texture_handle_t)BGFX_INVALID_HANDLE;
		bg_log_once("model Light effects unavailable; ordinary native lighting is kept");
	}
}

/* ---------- an OpenSauce map's model shader extensions

(opensauce_shader_extensions.h: the game hands the renderer a model shader's
parts, d3d8_gl.c's xgpu_opensauce_model, around its draw.) Their textures at
BG_OPENSAUCE_STAGE, their values in os_model (nv2a_psh.c): the parts' rows,
then the camera's position (c[-92]) and the reflection's tint across and
along the surface (c[-81], c[-80], as the model draw sets them). */

static struct
{
	bgfx_texture_handle_t handle[NUMBER_OF_OPENSAUCE_MODEL_TEXTURES];
	uint32_t flags[NUMBER_OF_OPENSAUCE_MODEL_TEXTURES];
} bg_opensauce_textures;

/* the draw's parts whose textures can be drawn (0 for none), their textures
found */
static unsigned char bg_opensauce_model_prepare(void)
{
	const struct opensauce_model_draw *draw = &xgpu_opensauce_model.draw;
	unsigned char features;
	int texture;

	if (!xgpu_opensauce_model.active || !draw->features)
		return 0;
	features = draw->features;
	for (texture = 0; texture < NUMBER_OF_OPENSAUCE_MODEL_TEXTURES; texture++)
	{
		const D3DBaseTexture *resource = draw->textures[texture];
		struct xgpu_texture_description description;
		bgfx_texture_handle_t handle = BGFX_INVALID_HANDLE;
		BOOL mipmapped = FALSE;
		long override = -1;
		const D3DCOLOR *palette;

		bg_opensauce_textures.handle[texture] = bg.blank;
		bg_opensauce_textures.flags[texture] = BGFX_SAMPLER_MIP_POINT;
		if (!resource || !resource->Data)
			continue;
		xgpu_texture_describe(resource->Format, resource->Size, &description);
		/* (a 2D texture without a palette, as every normal and specular
		color map is: anything else left out; but a base normal map may be a
		paletted bump map, a Stubbs model shader's, drawn with the palette
		the game gives every stage, its vectors' (rasterizer_xbox.c)) */
		palette = NULL;
		if (description.format == D3DFMT_P8 && texture == _opensauce_model_texture_base_normal &&
			device.palettes[0] && device.palettes[0]->Data)
		{
			palette = (const D3DCOLOR *)PLATFORM_PHYSICAL_TO_VIRTUAL(device.palettes[0]->Data);
		}
		if (description.cube_map || description.depth > 1 || (description.format == D3DFMT_P8 && !palette) ||
			!bg_texture_get((const DWORD *)resource, palette, &description, &handle, &mipmapped, &override) ||
			override >= 0 || !BGFX_HANDLE_IS_VALID(handle))
		{
			continue;
		}
		bg_opensauce_textures.handle[texture] = handle;
		bg_opensauce_textures.flags[texture] = (mipmapped ? 0 : BGFX_SAMPLER_MIP_POINT) |
			((bg.reset_flags & BGFX_RESET_MAXANISOTROPY) && mipmapped ?
				BGFX_SAMPLER_MIN_ANISOTROPIC | BGFX_SAMPLER_MAG_ANISOTROPIC : 0);
	}
	if (!BGFX_HANDLE_IS_VALID(bg_opensauce_textures.handle[_opensauce_model_texture_base_normal]) ||
		bg_opensauce_textures.handle[_opensauce_model_texture_base_normal].idx == bg.blank.idx)
	{
		features &= ~OPENSAUCE_MODEL_FLAG(_opensauce_model_normal_map_bit);
	}
	if (bg_opensauce_textures.handle[_opensauce_model_texture_detail_normal_1].idx == bg.blank.idx &&
		bg_opensauce_textures.handle[_opensauce_model_texture_detail_normal_2].idx == bg.blank.idx)
	{
		features &= ~OPENSAUCE_MODEL_FLAG(_opensauce_model_detail_normal_bit);
	}
	if (bg_opensauce_textures.handle[_opensauce_model_texture_specular_color].idx == bg.blank.idx)
		features &= ~OPENSAUCE_MODEL_FLAG(_opensauce_model_specular_map_bit);
	return features;
}

/* an environment shader's lightmap draw from a BSP's directional lightmaps
(xgpu_opensauce_lightmap: their three textures at BG_OPENSAUCE_STAGE, the
bump map's scale in os_model's first row): its key's bits, 0 for none */
static unsigned char bg_opensauce_lightmap_prepare(void)
{
	const struct opensauce_model_draw *draw = &xgpu_opensauce_lightmap.draw;
	int texture;

	if (!xgpu_opensauce_lightmap.active || xgpu_opensauce_model.active)
		return 0;
	for (texture = 0; texture < NUMBER_OF_OPENSAUCE_MODEL_TEXTURES; texture++)
	{
		const D3DBaseTexture *resource = draw->textures[texture];
		struct xgpu_texture_description description;
		bgfx_texture_handle_t handle = BGFX_INVALID_HANDLE;
		BOOL mipmapped = FALSE;
		long override = -1;

		bg_opensauce_textures.handle[texture] = bg.blank;
		bg_opensauce_textures.flags[texture] = BGFX_SAMPLER_MIP_POINT;
		if (texture == 3)
			continue;
		/* (the three, 2D, or none: the standard lightmap is drawn) */
		if (!resource || !resource->Data)
			return 0;
		xgpu_texture_describe(resource->Format, resource->Size, &description);
		if (description.cube_map || description.depth > 1 || description.format == D3DFMT_P8 ||
			!bg_texture_get((const DWORD *)resource, NULL, &description, &handle, &mipmapped, &override) ||
			override >= 0 || !BGFX_HANDLE_IS_VALID(handle))
		{
			return 0;
		}
		/* (clamped and filtered, as the game samples its lightmaps) */
		bg_opensauce_textures.handle[texture] = handle;
		bg_opensauce_textures.flags[texture] = BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP |
			(mipmapped ? 0 : BGFX_SAMPLER_MIP_POINT);
	}
	return draw->features;
}

/* the draw's values, and its textures set (after bg_apply_textures) */
static void bg_opensauce_model_update(void)
{
	const struct opensauce_model_draw *draw = xgpu_opensauce_model.active ? &xgpu_opensauce_model.draw :
		&xgpu_opensauce_lightmap.draw;
	int texture;

	memset(bg_opensauce_model, 0, sizeof(bg_opensauce_model));
	memcpy(bg_opensauce_model, draw->rows, sizeof(draw->rows));
	/* (a detail normal map that could not be drawn weighs nothing) */
	if (bg_opensauce_textures.handle[_opensauce_model_texture_detail_normal_1].idx == bg.blank.idx)
		bg_opensauce_model[_opensauce_model_row_detail][0] = 0.0f;
	if (bg_opensauce_textures.handle[_opensauce_model_texture_detail_normal_2].idx == bg.blank.idx)
		bg_opensauce_model[_opensauce_model_row_detail][1] = 0.0f;
	memcpy(bg_opensauce_model[NUMBER_OF_OPENSAUCE_MODEL_ROWS], device.constants[XGPU_VERTEX_CONSTANT_BIAS - 92],
		sizeof(bg_opensauce_model[0]));
	memcpy(bg_opensauce_model[NUMBER_OF_OPENSAUCE_MODEL_ROWS + 1], device.constants[XGPU_VERTEX_CONSTANT_BIAS - 81],
		2 * sizeof(bg_opensauce_model[0]));
	bgfx_set_uniform(bg.uniforms[BG_UNIFORM_OPENSAUCE_MODEL], &bg_opensauce_model[0][0], BG_OPENSAUCE_MODEL_ROWS);
	for (texture = 0; texture < NUMBER_OF_OPENSAUCE_MODEL_TEXTURES; texture++)
		bgfx_set_texture((uint8_t)(BG_OPENSAUCE_STAGE + texture), bg.opensauce_samplers[texture],
			bg_opensauce_textures.handle[texture], bg_opensauce_textures.flags[texture]);
}

static void bg_model_effects_bind(unsigned int mask)
{
	float slots[4] = { (mask & 1) ? 1.0f : 0.0f, (mask & 2) ? 1.0f : 0.0f, 0.0f, 0.0f };
	float enabled[4] = { 0.0f }, transform[2][4] = { { 0.0f } };
	int slot;
	for (slot = 0; slot < 2; slot++)
	{
		bgfx_texture_handle_t texture = bg.plasma_white, resolved;
		const DWORD *resource = mask & (1u << slot) ? plasma_occlusion_model_texture(slot, transform[slot]) : NULL;
		struct xgpu_texture_description description;
		BOOL mipmapped;
		long override;
		if (resource && bg_texture_get(resource, NULL, &description, &resolved, &mipmapped, &override) &&
			description.depth > 1 && !description.cube_map && BGFX_HANDLE_IS_VALID(resolved))
		{
			texture = resolved;
			enabled[slot] = 1.0f;
		}
		bgfx_set_texture((uint8_t)(6 + slot), bg.plasma_samplers[slot], texture,
			BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP | BGFX_SAMPLER_W_CLAMP);
	}
	bgfx_set_uniform(bg.plasma_uniforms[0], slots, 1);
	bgfx_set_uniform(bg.plasma_uniforms[1], enabled, 1);
	bgfx_set_uniform(bg.plasma_uniforms[2], transform[0], 1);
	bgfx_set_uniform(bg.plasma_uniforms[3], transform[1], 1);
}

/* flat: a 2D texture (not a cube or 3D one), the only kind given the
anisotropy display.anisotropic_filtering forces, on the same terms as the
OpenGL path's configure_sampler: mipmapped and filtered. bgfx's level is
16x (bg_reset_flags) whatever the setting's number. */
static uint32_t bg_sampler_flags(int stage, BOOL mipmapped, BOOL hires, BOOL flat)
{
	DWORD *state = D3D__TextureState[stage];
	uint32_t flags = 0;
	int axis;

	if (!hires)
	{
		if (state[D3DTSS_MINFILTER] == D3DTEXF_POINT)
			flags |= BGFX_SAMPLER_MIN_POINT;
		else if (state[D3DTSS_MINFILTER] == D3DTEXF_ANISOTROPIC && state[D3DTSS_MAXANISOTROPY] > 1)
			flags |= BGFX_SAMPLER_MIN_ANISOTROPIC;
		else if (flat && mipmapped && state[D3DTSS_MIPFILTER] != D3DTEXF_NONE && (bg.reset_flags & BGFX_RESET_MAXANISOTROPY))
		{
			/* (a point magnification keeps its own flag: the two together
			name no entry of bgfx's filter table) */
			flags |= BGFX_SAMPLER_MIN_ANISOTROPIC;
			if (state[D3DTSS_MAGFILTER] != D3DTEXF_POINT)
				flags |= BGFX_SAMPLER_MAG_ANISOTROPIC;
		}
		if (state[D3DTSS_MAGFILTER] == D3DTEXF_POINT)
			flags |= BGFX_SAMPLER_MAG_POINT;
	}
	if (!mipmapped || (!hires && state[D3DTSS_MIPFILTER] != D3DTEXF_LINEAR))
		flags |= BGFX_SAMPLER_MIP_POINT;
	for (axis = 0; axis < 3; axis++)
	{
		DWORD mode = state[axis == 0 ? D3DTSS_ADDRESSU : axis == 1 ? D3DTSS_ADDRESSV : D3DTSS_ADDRESSW];
		uint32_t address = mode == D3DTADDRESS_MIRROR ? BGFX_SAMPLER_U_MIRROR :
			mode == D3DTADDRESS_WRAP ? 0 : mode == D3DTADDRESS_BORDER ? BGFX_SAMPLER_U_BORDER : BGFX_SAMPLER_U_CLAMP;

		flags |= address << (axis * 2);
	}
	/* the border color: the nearest of the three Metal has (bg_init's
	palette colors 0 to 2 for the other renderers) */
	{
		DWORD border = state[D3DTSS_BORDERCOLOR];
		unsigned long luminance = ((border >> 16) & 0xff) + ((border >> 8) & 0xff) + (border & 0xff);

		flags |= BGFX_SAMPLER_BORDER_COLOR((border >> 24) < 0x80 ? 0 : luminance >= 3 * 0x80 ? 2 : 1);
	}
	return flags;
}

static bgfx_texture_handle_t bg_texture_named(unsigned int name)
{
	bgfx_texture_handle_t handle;

	handle.idx = (uint16_t)(name - 1);
	return handle;
}

/* the stages' textures, and the pixel shader key's part of them
(bind_textures'). They are set on the draw by bg_apply_textures, last thing
before its submit: bgfx keeps what is set only until the next submit, and
binding the targets (a fresh one's clear) or starting a view (its blits)
touches the view, a submit of its own, which dropped them. The draw then
went out with the samplers its shader reads unbound: nothing on NVIDIA,
whose unwritten descriptors read as empty, but a fault on AMD's and Mesa's
drivers, which read whatever the descriptor memory held */
static struct
{
	bgfx_texture_handle_t handle;
	uint32_t flags;
} bg_stage_textures[D3DTSS_MAXSTAGES];

#if defined(HALO_HALO2) && !defined(HALO_GLES)
/* Halo 3 mode's material passes (h3_materials_bgfx.inl): a stage's texture
drawn from the level's texture store, a pass's textures past the four stages
set on the draw, the vertex shader that hands on a model vertex's light
transfer, and whether a pass's own program may be set now */
static BOOL bg_h3m_stage_texture(int stage, const D3DBaseTexture *texture, bgfx_texture_handle_t *handle);
static void bg_h3m_apply_textures(void);
static struct bg_shader *bg_h3m_vertex_shader(struct vertex_shader_object *program, BOOL immediate);
static BOOL bg_h3m_vertex_extra;
static BOOL bg_h3m_fragment_allowed(void);
static void bg_h3m_install(void);
#endif

static void bg_apply_textures(void)
{
	int stage;

	for (stage = 0; stage < D3DTSS_MAXSTAGES; stage++)
		bgfx_set_texture((uint8_t)stage, bg.samplers[stage], bg_stage_textures[stage].handle, bg_stage_textures[stage].flags);
}

static void bg_bind_textures(struct nv2a_pixel_shader_key *key, float texture_scale[4][4])
{
	int stage;

	for (stage = 0; stage < D3DTSS_MAXSTAGES; stage++)
	{
		D3DBaseTexture *texture = device.textures[stage];
		unsigned long mode = stage_texture_mode(stage);
		struct xgpu_texture_description description;
		bgfx_texture_handle_t handle = bg.blank;
		struct bg_target *target;
		BOOL mipmapped = FALSE, hires = FALSE;

		texture_scale[stage][0] = texture_scale[stage][1] = 1.0f;
		texture_scale[stage][2] = texture_scale[stage][3] = 1.0f;
		if (!texture || !texture->Data || mode == 0 || mode == 0x04 || mode == 0x05 || mode == 0x11)
		{
			key->sampler_type[stage] = mode == 0x11 ? _xgpu_sampler_2d : _xgpu_sampler_none;
			bg_stage_textures[stage].handle = bg.blank;
			bg_stage_textures[stage].flags = UINT32_MAX;
			continue;
		}
		xgpu_texture_describe(texture->Format, texture->Size, &description);
		key->sampler_type[stage] = description.cube_map ? _xgpu_sampler_cube :
			description.depth > 1 ? _xgpu_sampler_3d : _xgpu_sampler_2d;
		if ((target = bg_target_find(texture->Data)) != NULL)
		{
			/* a render target, as it was last drawn */
			key->sampler_type[stage] = _xgpu_sampler_2d;
			handle = target->texture;
			if (description.linear)
			{
				texture_scale[stage][0] = 1.0f / (float)target->width;
				texture_scale[stage][1] = 1.0f / (float)target->height;
			}
			if (!description.linear && !description.cube_map && description.levels > 1 &&
				target->width == description.width && target->height == description.height)
				handle = bg_composite_get(&description, texture->Data, target, &mipmapped);
		}
		else
		{
			unsigned int name;
			unsigned long levels = 1;


#if defined(HALO_HALO2) && !defined(HALO_GLES)
			/* (a Halo 3 level's texture drawn from its texture store, at
			the size the disc stores: h3_materials_bgfx.inl) */
			if (bg_h3m_stage_texture(stage, texture, &handle))
			{
				key->sampler_type[stage] = _xgpu_sampler_2d;
				description.linear = FALSE;
				mipmapped = TRUE;
			}
			else
#endif
			/* (the high-res text's atlas for its placeholder bitmap, and a
			menu's art: text_hires.h, menu_files.h) */
			if ((name = text_hires_atlas_texture(texture->Data)) != 0)
			{
				handle = bg_texture_named(name);
			}
			else if ((name = menu_art_texture(texture->Data, &levels)) != 0)
			{
				handle = bg_texture_named(name);
				mipmapped = levels > 1;
				hires = TRUE;
			}
			else
			{
				const D3DCOLOR *palette = device.palettes[stage] && device.palettes[stage]->Data ?
					(const D3DCOLOR *)PLATFORM_PHYSICAL_TO_VIRTUAL(device.palettes[stage]->Data) : NULL;
				long override;
				int mcc = bg_mcc_texture_get((const DWORD *)texture, palette, &description, &handle, &mipmapped,
					&override);

				if (mcc >= 0)
				{
					/* (an MCC map's: its kind from its own description, and a
					converted meter's coverage, as d3d8_gl.c's bind_textures) */
					key->sampler_type[stage] = description.cube_map ? _xgpu_sampler_cube :
						description.depth > 1 ? _xgpu_sampler_3d : _xgpu_sampler_2d;
					hires = description.hires;
					if (stage == 0)
					{
						key->coverage_alpha = description.hires_coverage != FALSE;
						key->point_threshold = description.hires_point_threshold != FALSE;
					}
				}
				if (mcc == 0 || (mcc < 0 &&
					!bg_texture_get((const DWORD *)texture, palette, &description, &handle, &mipmapped, &override)))
					handle = description.cube_map ? bg.blank_cube : description.depth > 1 ? bg.blank_volume : bg.blank;
				else if (override >= 0)
				{
					/* (a high-res HUD texture in the bitmap's place: hud_hires.h) */
					name = hud_hires_override_texture(override, &levels);
					handle = name ? bg_texture_named(name) : bg.blank;
					mipmapped = levels > 1;
					hires = TRUE;
					if (stage == 0)
					{
						key->coverage_alpha = hud_hires_override_coverage(override) != 0;
						key->point_threshold = hud_hires_override_point_threshold(override) != 0;
					}
				}
			}
			if (description.linear)
			{
				texture_scale[stage][0] = 1.0f / (float)description.width;
				texture_scale[stage][1] = 1.0f / (float)description.height;
			}
		}
		bg_stage_textures[stage].handle = handle;
		bg_stage_textures[stage].flags = bg_sampler_flags(stage, mipmapped, hires,
			key->sampler_type[stage] == _xgpu_sampler_2d && description.format != D3DFMT_P8);
	}
}

/* ---------- textures the port's own modules make (xgpu.h) */

unsigned int xgpu_bgfx_texture_create(unsigned long width, unsigned long height, const unsigned char *rgba,
	BOOL mipmapped)
{
	bgfx_texture_handle_t handle;
	unsigned long level_width = width, level_height = height;
	unsigned char *level = NULL;
	int mip = 0;

	if (!bg.ready)
		return 0;
	handle = bgfx_create_texture_2d((uint16_t)width, (uint16_t)height, mipmapped != 0, 1, BGFX_TEXTURE_FORMAT_RGBA8,
		BGFX_TEXTURE_NONE, NULL, 0);
	if (!BGFX_HANDLE_IS_VALID(handle))
		return 0;
	if (!rgba)
		return (unsigned int)handle.idx + 1;
	bgfx_update_texture_2d(handle, 0, 0, 0, 0, (uint16_t)width, (uint16_t)height,
		bgfx_copy(rgba, (uint32_t)(width * height * 4)), UINT16_MAX);
	while (mipmapped && (level_width > 1 || level_height > 1))
	{
		unsigned long next_width = level_width > 1 ? level_width / 2 : 1;
		unsigned long next_height = level_height > 1 ? level_height / 2 : 1;
		unsigned char *next = malloc(next_width * next_height * 4);

		if (!next)
			break;
		bg_downsample(level ? level : rgba, level_width, level_height, next);
		free(level);
		level = next;
		level_width = next_width;
		level_height = next_height;
		bgfx_update_texture_2d(handle, 0, (uint8_t)++mip, 0, 0, (uint16_t)level_width, (uint16_t)level_height,
			bgfx_copy(level, (uint32_t)(level_width * level_height * 4)), UINT16_MAX);
	}
	free(level);
	return (unsigned int)handle.idx + 1;
}

void xgpu_bgfx_texture_rows(unsigned int name, unsigned long top, unsigned long width, unsigned long rows,
	const unsigned char *rgba)
{
	if (bg.ready && name && rows)
		bgfx_update_texture_2d(bg_texture_named(name), 0, 0, 0, (uint16_t)top, (uint16_t)width, (uint16_t)rows,
			bgfx_copy(rgba, (uint32_t)(width * rows * 4)), UINT16_MAX);
}

void xgpu_bgfx_texture_delete(unsigned int name)
{
	if (bg.ready && name)
		bgfx_destroy_texture(bg_texture_named(name));
}

/* ---------- the draw's uniforms (prepare_draw's) */

#ifdef HALO_OPENXR
void xgpu_openxr_hud_transform(const float *transform)
{
	bg_openxr.hud_transform = transform;
}
#endif

static void bg_uniforms_update(float texture_scale[4][4], BOOL lit)
{
	struct draw_uniforms *converted = &bg_uniforms;
	unsigned long index;
	int stage;

	memcpy(converted->viewport_scale, device.viewport_scale, sizeof(converted->viewport_scale));
	memcpy(converted->viewport_offset, device.viewport_offset, sizeof(converted->viewport_offset));
#ifdef HALO_OPENXR
	if (bg_openxr.current && bg_openxr.hud_transform)
	{
		const float *transform = bg_openxr.hud_transform;

		converted->viewport_scale[0] = transform[0];
		converted->viewport_scale[1] = transform[1];
		converted->viewport_offset[0] += transform[2];
		converted->viewport_offset[1] += transform[3];
	}
#endif
	memcpy(converted->texture_scale, texture_scale, sizeof(converted->texture_scale));
	converted->point_size = D3D__RenderState[D3DRS_POINTSIZE] ? dword_to_float(D3D__RenderState[D3DRS_POINTSIZE]) : 1.0f;
	for (stage = 0; stage < 8; stage++)
	{
		color_to_vec4(D3D__RenderState[D3DRS_PSCONSTANT0_0 + stage], converted->ps_c0[stage]);
		color_to_vec4(D3D__RenderState[D3DRS_PSCONSTANT1_0 + stage], converted->ps_c1[stage]);
	}
	color_to_vec4(D3D__RenderState[D3DRS_PSFINALCOMBINERCONSTANT0], converted->ps_final_c0);
	color_to_vec4(D3D__RenderState[D3DRS_PSFINALCOMBINERCONSTANT1], converted->ps_final_c1);
	color_to_vec4(D3D__RenderState[D3DRS_FOGCOLOR], converted->fog_color);
	converted->fog_parameters[0] = dword_to_float(D3D__RenderState[D3DRS_FOGSTART]);
	converted->fog_parameters[1] = dword_to_float(D3D__RenderState[D3DRS_FOGEND]);
	converted->fog_parameters[2] = dword_to_float(D3D__RenderState[D3DRS_FOGDENSITY]);
	converted->fog_parameters[3] = 0.0f;
#if defined(HALO_HALO2) && !defined(HALO_GLES)
	/* (a Halo 3 level's model drawn with its light at a quarter: bg_draw) */
	if (bg_h3_quarter_fog)
	{
		converted->fog_color[0] *= 0.25f;
		converted->fog_color[1] *= 0.25f;
		converted->fog_color[2] *= 0.25f;
	}
#endif
	converted->alpha_reference = (float)(D3D__RenderState[D3DRS_ALPHAREF] & 0xff);
	for (stage = 0; stage < D3DTSS_MAXSTAGES; stage++)
	{
		DWORD *state = D3D__TextureState[stage];

		converted->bump_matrix[stage][0] = dword_to_float(state[D3DTSS_BUMPENVMAT00]);
		converted->bump_matrix[stage][1] = dword_to_float(state[D3DTSS_BUMPENVMAT01]);
		converted->bump_matrix[stage][2] = dword_to_float(state[D3DTSS_BUMPENVMAT10]);
		converted->bump_matrix[stage][3] = dword_to_float(state[D3DTSS_BUMPENVMAT11]);
		converted->bump_luminance[stage][0] = dword_to_float(state[D3DTSS_BUMPENVLSCALE]);
		converted->bump_luminance[stage][1] = dword_to_float(state[D3DTSS_BUMPENVLOFFSET]);
		converted->bump_luminance[stage][2] = converted->bump_luminance[stage][3] = 0.0f;
		converted->texture_lod_bias[stage] = dword_to_float(state[D3DTSS_MIPMAPLODBIAS]);
	}
	converted->screen_offset = (float)UI_OFFSET;
	for (index = 0; lit && index < XGPU_MODEL_LIGHT_COUNT; index++)
		memcpy(bg_model_lights[index], device.constants[model_light_register((int)index)], sizeof(bg_model_lights[0]));
	bg_depth_range[0] = device.viewport.MinZ;
	bg_depth_range[1] = device.viewport.MaxZ - device.viewport.MinZ;
	bg_depth_range[2] = bg_depth_range[3] = 0.0f;
	/* (glPolygonOffset's units: the depth buffer's smallest step, 2^-24) */
	/* (the slope's factor scaled by the target's pixels a unit, as the
	OpenGL path's: apply_raster_state) */
	bg_depth_bias[0] = dword_to_float(D3D__RenderState[D3DRS_POLYGONOFFSETZSLOPESCALE]) *
		(bg.target_scale[0] > bg.target_scale[1] ? bg.target_scale[0] : bg.target_scale[1]);
	bg_depth_bias[1] = dword_to_float(D3D__RenderState[D3DRS_POLYGONOFFSETZOFFSET]) / 16777216.0f;
	bg_depth_bias[2] = bg_depth_bias[3] = 0.0f;
	for (index = 0; index < BG_UNIFORM_COUNT; index++)
	{
		if (index == BG_UNIFORM_OPENSAUCE_MODEL)
			continue;
		if (!lit && bg_uniform_sources[index].source == &bg_model_lights[0][0])
			continue;
		if (bg_uniform_sources[index].components == 1)
		{
			float value[4] = { *bg_uniform_sources[index].source, 0.0f, 0.0f, 0.0f };

			bgfx_set_uniform(bg.uniforms[index], value, 1);
		}
		else
		{
			bgfx_set_uniform(bg.uniforms[index], bg_uniform_sources[index].source, bg_uniform_sources[index].count);
		}
	}
}

/* ---------- vertices */

/* an element of a stream's vertex as four floats, missing components
(0, 0, 0, 1) as OpenGL's */
static void bg_vertex_element(const struct vertex_element *element, const unsigned char *source, float *out)
{
	unsigned long index;

	out[0] = out[1] = out[2] = 0.0f;
	out[3] = 1.0f;
	switch (element->type)
	{
	case D3DVSDT_FLOAT1: memcpy(out, source, sizeof(float)); return;
	case D3DVSDT_FLOAT2: memcpy(out, source, 2 * sizeof(float)); return;
	case D3DVSDT_FLOAT3: case D3DVSDT_FLOAT2H: memcpy(out, source, 3 * sizeof(float)); return;
	case D3DVSDT_FLOAT4: memcpy(out, source, 4 * sizeof(float)); return;
	case D3DVSDT_NORMPACKED3:
	{
		/* (nv2a_vsh.c's unpack_normpacked3) */
		unsigned int packed;
		int x, y, z;

		memcpy(&packed, source, 4);
		x = (int)(packed << 21) >> 21;
		y = (int)(packed << 10) >> 21;
		z = (int)packed >> 22;
		out[0] = (float)x / 1023.0f;
		out[1] = (float)y / 1023.0f;
		out[2] = (float)z / 511.0f;
		return;
	}
	case D3DVSDT_D3DCOLOR:
		out[0] = source[2] / 255.0f;
		out[1] = source[1] / 255.0f;
		out[2] = source[0] / 255.0f;
		out[3] = source[3] / 255.0f;
		return;
	case D3DVSDT_SHORT1: case D3DVSDT_SHORT2: case D3DVSDT_SHORT3: case D3DVSDT_SHORT4:
	case D3DVSDT_NORMSHORT1: case D3DVSDT_NORMSHORT2: case D3DVSDT_NORMSHORT3: case D3DVSDT_NORMSHORT4:
	{
		BOOL normalized = element->type == D3DVSDT_NORMSHORT1 || element->type == D3DVSDT_NORMSHORT2 ||
			element->type == D3DVSDT_NORMSHORT3 || element->type == D3DVSDT_NORMSHORT4;

		unsigned long count = element->bytes / 2;
		for (index = 0; index < count; index++)
		{
			short value;

			memcpy(&value, source + index * 2, 2);
			out[index] = normalized ? (value < -32767 ? -1.0f : value / 32767.0f) : (float)value;
		}
		return;
	}
	case D3DVSDT_PBYTE1: case D3DVSDT_PBYTE2: case D3DVSDT_PBYTE3: case D3DVSDT_PBYTE4:
		for (index = 0; index < element->bytes; index++)
			out[index] = source[index] / 255.0f;
		return;
	default:
		return;
	}
}

static uint64_t bg_topology(D3DPRIMITIVETYPE type)
{
	switch (type)
	{
	case D3DPT_POINTLIST: return BGFX_STATE_PT_POINTS;
	case D3DPT_LINELIST: return BGFX_STATE_PT_LINES;
	case D3DPT_LINELOOP:
	case D3DPT_LINESTRIP: return BGFX_STATE_PT_LINESTRIP;
	case D3DPT_TRIANGLESTRIP:
	case D3DPT_QUADSTRIP: return BGFX_STATE_PT_TRISTRIP;
	default: return 0;
	}
}

static unsigned long bg_index_count(D3DPRIMITIVETYPE type, unsigned long count)
{
	switch (type)
	{
	case D3DPT_QUADLIST: return count / 4 * 6;
	case D3DPT_TRIANGLEFAN:
	case D3DPT_POLYGON: return count >= 3 ? (count - 2) * 3 : 0;
	case D3DPT_LINELOOP: return count + 1;
	default: return count;
	}
}

static void bg_indices(D3DPRIMITIVETYPE type, const WORD *source, unsigned long count, unsigned long rebase, WORD *out)
{
	unsigned long index;

#define BG_INDEX(i) ((WORD)((source ? source[i] : (i)) - rebase))
	switch (type)
	{
	case D3DPT_QUADLIST:
		for (index = 0; index + 3 < count; index += 4)
		{
			*out++ = BG_INDEX(index);
			*out++ = BG_INDEX(index + 1);
			*out++ = BG_INDEX(index + 2);
			*out++ = BG_INDEX(index);
			*out++ = BG_INDEX(index + 2);
			*out++ = BG_INDEX(index + 3);
		}
		break;
	case D3DPT_TRIANGLEFAN:
	case D3DPT_POLYGON:
		for (index = 1; index + 1 < count; index++)
		{
			*out++ = BG_INDEX(0);
			*out++ = BG_INDEX(index);
			*out++ = BG_INDEX(index + 1);
		}
		break;
	default:
		for (index = 0; index < count; index++)
			*out++ = BG_INDEX(index);
		if (type == D3DPT_LINELOOP)
			*out++ = BG_INDEX(0);
		break;
	}
#undef BG_INDEX
}

/* ---------- vertices

Every draw's vertices are converted into one layout, all sixteen input
registers as floats. Most never change once loaded (the level, models), so
a range drawn from is converted once and kept in a vertex buffer, its pages
write-protected as cached textures' are (memory_watch.c): the game writing
one converts it again, and ranges it rewrites frame after frame stream
instead, as the OpenGL path's mirror does. */

struct bg_vertex_entry
{
	struct bg_vertex_entry *next;
	struct bg_vertex_entry *older, *newer;
	const struct vertex_shader_object *declaration;
	struct vertex_element elements[XGPU_VERTEX_ATTRIBUTE_COUNT];
	unsigned long element_count;
	/* each stream's first vertex (an Xbox address) and stride; 0 unused */
	unsigned long address[16], stride[16];
	unsigned long vertex_count;
	/* the current values standing for the registers the streams leave out */
	unsigned short provided;
	float attributes[XGPU_VERTEX_ATTRIBUTE_COUNT][4];
	bgfx_vertex_buffer_handle_t buffer;
	unsigned long generation;
	struct bg_page_watch watch;
	unsigned long used_frame, rewritten_frame, volatile_frame;
	unsigned char rewrites;
};

/* the declaration's registers that come from streams this draw */
static unsigned short bg_vertex_provided(const struct vertex_shader_object *declaration)
{
	unsigned short provided = 0;
	unsigned long index;

	for (index = 0; index < declaration->element_count; index++)
	{
		const struct vertex_element *element = &declaration->elements[index];

		if (device.streams[element->stream].data && element->type != D3DVSDT_NONE &&
			element->reg < XGPU_VERTEX_ATTRIBUTE_COUNT)
			provided |= (unsigned short)(1U << element->reg);
	}
	return provided;
}

static void bg_vertices_convert(unsigned char *data, const struct vertex_shader_object *declaration,
	unsigned long first, unsigned long vertex_count)
{
	/* Resolve the declaration once per range. The first valid stream for
	 * each register wins, and missing registers retain their draw values. */
	struct bg_vertex_input
	{
		const struct vertex_element *element;
		const unsigned char *base;
		unsigned long stride;
	} inputs[XGPU_VERTEX_ATTRIBUTE_COUNT];
	unsigned long vertex, index, count = 0;
	unsigned short provided = 0;

	for (index = 0; index < declaration->element_count; index++)
	{
		const struct vertex_element *element = &declaration->elements[index];
		struct bg_vertex_input *input;
		if (!device.streams[element->stream].data || element->type == D3DVSDT_NONE ||
			element->reg >= XGPU_VERTEX_ATTRIBUTE_COUNT || (provided & (1U << element->reg)))
			continue;
		provided |= (unsigned short)(1U << element->reg);
		input = &inputs[count++];
		input->element = element;
		input->stride = device.streams[element->stream].stride;
		input->base = (const unsigned char *)PLATFORM_PHYSICAL_TO_VIRTUAL(device.streams[element->stream].data) +
			first * input->stride + element->offset;
	}

	for (vertex = 0; vertex < vertex_count; vertex++)
	{
		float *out = (float *)(data + vertex * BG_VERTEX_BYTES);
		memcpy(out, device.attributes, BG_VERTEX_BYTES);
		for (index = 0; index < count; index++)
		{
			const struct bg_vertex_input *input = &inputs[index];
			bg_vertex_element(input->element, input->base + vertex * input->stride, out + input->element->reg * 4);
		}
	}
}

/* Vulkan static buffers each require a device allocation. bgfx already
 * suballocates dynamic buffers from shared device-local blocks, with
 * deferred release. Upload each kept range once and never overwrite it.
 * The cache lasts for one renderer and stores the selected handle's index. */
static bgfx_dynamic_vertex_buffer_handle_t bg_pooled_vertices(bgfx_vertex_buffer_handle_t buffer)
{
	bgfx_dynamic_vertex_buffer_handle_t handle = { buffer.idx };
	return handle;
}

static void bg_vertex_buffer_release(bgfx_vertex_buffer_handle_t buffer)
{
	if (bg_vulkan)
		bgfx_destroy_dynamic_vertex_buffer(bg_pooled_vertices(buffer));
	else
		bgfx_destroy_vertex_buffer(buffer);
}

/* AndrewGDX, ChupathingyCE 3348fee7aaf6778fe98f209bd5eaba3e66cb1d84
 * (#3065, carried in #4059), GPL-3.0-or-later. Only GPU residents
 * participate in the age list. Keep the range and rewrite history. */
static void bg_vertex_unlink(struct bg_vertex_entry *entry)
{
	if (entry->older)
		entry->older->newer = entry->newer;
	else
		bg.vertex_oldest = entry->newer;
	if (entry->newer)
		entry->newer->older = entry->older;
	else
		bg.vertex_newest = entry->older;
	entry->older = entry->newer = NULL;
}

static void bg_vertex_append(struct bg_vertex_entry *entry)
{
	entry->older = bg.vertex_newest;
	if (entry->older)
		entry->older->newer = entry;
	else
		bg.vertex_oldest = entry;
	bg.vertex_newest = entry;
}


static void bg_vertex_entry_release(struct bg_vertex_entry *entry)
{
	bgfx_vertex_buffer_handle_t none = BGFX_INVALID_HANDLE;

	bg_vertex_unlink(entry);
	bg_vertex_buffer_release(entry->buffer);
	entry->buffer = none;
	bg.vertex_cache_bytes -= entry->vertex_count * BG_VERTEX_BYTES;
	bg.vertex_kept--;
}

/* Preserve the half-handle reserve from ChupathingyCE 83a8c5e5f3.
 * Vulkan's pooled ranges also draw on the dynamic handle pool. */
static BOOL bg_vertex_cache_room(unsigned long vertex_count)
{
	unsigned long bytes;

	if (vertex_count > BG_VERTEX_CACHE_BUDGET / BG_VERTEX_BYTES)
		return FALSE;
	bytes = vertex_count * BG_VERTEX_BYTES;
	while (bytes > BG_VERTEX_CACHE_BUDGET - bg.vertex_cache_bytes ||
		bg.vertex_kept >= bgfx_get_caps()->limits.maxVertexBuffers / 2 ||
		(bg_vulkan && bg.vertex_kept >= bgfx_get_caps()->limits.maxDynamicVertexBuffers / 2))
	{
		struct bg_vertex_entry *oldest = bg.vertex_oldest;

		if (!oldest || bg.frame - oldest->used_frame <= 2 ||
			bg.vertex_evictions >= BG_VERTEX_EVICTIONS_PER_FRAME)
			return FALSE;
		bg_vertex_entry_release(oldest);
		bg.vertex_evictions++;
	}
	return TRUE;
}

static void bg_vertex_entry_free(struct bg_vertex_entry *entry)
{
	if (BGFX_HANDLE_IS_VALID(entry->buffer))
		bg_vertex_entry_release(entry);
	free(entry);
}

/* Drop unused ranges. Vulkan queues the corresponding allocations behind
 * a frame fence, so sweeping all buckets together batches driver frees
 * onto a later present. Spread the existing expiry over consecutive frames. */
static void bg_vertex_cache_trim(unsigned long first, unsigned long count)
{
	unsigned long bucket;

	for (bucket = first; bucket < first + count; bucket++)
	{
		struct bg_vertex_entry **link = &bg.vertex_buckets[bucket];

		while (*link)
		{
			struct bg_vertex_entry *entry = *link;

			if (bg.frame - entry->used_frame > BG_VERTEX_UNUSED_FRAMES)
			{
				*link = entry->next;
				bg_vertex_entry_free(entry);
			}
			else
			{
				link = &entry->next;
			}
		}
	}
}

/* All three NV2A operands share one input selector (nv2a_vsh.c, operand).
 * Include every selector even when the instruction only uses temporaries.
 * The program can differ from the stream declaration. */
static unsigned short bg_program_inputs(struct vertex_shader_object *program)
{
	unsigned long index;
	if (!program || !program->instructions || !program->instruction_count)
		return 0xffff;
	if (!program->bg_input_mask)
	{
		for (index = 0; index < program->instruction_count; index++)
			program->bg_input_mask |= (unsigned short)(1U << ((program->instructions[index * 4 + 1] >> 9) & 15));
	}
	return program->bg_input_mask;
}

/* the draw's vertices kept on the GPU, converted again if the game wrote
them; invalid when they are to stream (outside the contiguous window,
rewritten often, or no room) */
static bgfx_vertex_buffer_handle_t bg_vertex_cache_get(const struct vertex_shader_object *declaration, unsigned short inputs,
	unsigned long first, unsigned long vertex_count)
{
	bgfx_vertex_buffer_handle_t none = BGFX_INVALID_HANDLE;
	unsigned long address[16], stride[16], stream, index, hash, generation = 0, serial;
	BOOL refresh = FALSE;
	unsigned short provided = bg_vertex_provided(declaration);
	struct bg_vertex_entry *entry;
	const bgfx_memory_t *memory;

	memset(address, 0, sizeof(address));
	memset(stride, 0, sizeof(stride));
	for (index = 0; index < declaration->element_count; index++)
	{
		const struct vertex_element *element = &declaration->elements[index];
		unsigned long start;

		stream = element->stream;
		if (!device.streams[stream].data || element->type == D3DVSDT_NONE || address[stream])
			continue;
		stride[stream] = device.streams[stream].stride;
		address[stream] = (unsigned long)XBOX_ADDRESS(PLATFORM_PHYSICAL_TO_VIRTUAL(device.streams[stream].data)) +
			first * stride[stream];
		start = address[stream] - PLATFORM_CONTIGUOUS_BASE;
		if (address[stream] < PLATFORM_CONTIGUOUS_BASE ||
			start + (stride[stream] ? stride[stream] * vertex_count : 64) > PLATFORM_CONTIGUOUS_SIZE)
			return none;
	}
	hash = (unsigned long)(uintptr_t)declaration * 31 + vertex_count;
	for (stream = 0; stream < 16; stream++)
		hash = hash * 33 + address[stream];
	hash = (hash ^ (hash >> 13) ^ (hash >> 23)) % BG_VERTEX_BUCKETS;
	for (entry = bg.vertex_buckets[hash]; entry; entry = entry->next)
	{
		if (entry->declaration == declaration && entry->vertex_count == vertex_count &&
			entry->provided == provided && entry->element_count == declaration->element_count &&
			!memcmp(entry->address, address, sizeof(address)) && !memcmp(entry->stride, stride, sizeof(stride)) &&
			!memcmp(entry->elements, declaration->elements, declaration->element_count * sizeof(entry->elements[0])))
			break;
	}
	if (!entry)
	{
		entry = calloc(1, sizeof(*entry));
		if (!entry)
			return none;
		entry->declaration = declaration;
		memcpy(entry->elements, declaration->elements, sizeof(entry->elements));
		entry->element_count = declaration->element_count;
		memcpy(entry->address, address, sizeof(address));
		memcpy(entry->stride, stride, sizeof(stride));
		entry->vertex_count = vertex_count;
		entry->provided = provided;
		entry->buffer = none;
		entry->next = bg.vertex_buckets[hash];
		bg.vertex_buckets[hash] = entry;
	}
	if (entry->used_frame != bg.frame && BGFX_HANDLE_IS_VALID(entry->buffer))
	{
		bg_vertex_unlink(entry);
		bg_vertex_append(entry);
	}
	entry->used_frame = bg.frame;
	if (entry->volatile_frame && bg.frame - entry->volatile_frame < BG_VERTEX_VOLATILE_FRAMES)
		return none;
	serial = memory_watch_serial();
	if (bg_page_watch_hit(&entry->watch, serial, bg.frame))
		generation = entry->watch.generation;
	else
	{
		for (stream = 0; stream < 16; stream++)
		{
			if (address[stream])
			{
				unsigned long newest = memory_watch_generation(address[stream],
					stride[stream] ? stride[stream] * vertex_count : 64);

				if (newest > generation)
					generation = newest;
			}
		}
		refresh = bg_page_watch_store(&entry->watch, serial, bg.frame, generation);
	}
	/* (the registers the streams leave out are part of the vertices) */
	for (index = 0; index < XGPU_VERTEX_ATTRIBUTE_COUNT; index++)
	{
		if ((inputs & ~provided & (1U << index)) && memcmp(entry->attributes[index], device.attributes[index], 4 * sizeof(float)))
		{
			refresh = TRUE;
			break;
		}
	}
	if (BGFX_HANDLE_IS_VALID(entry->buffer) && generation <= entry->generation && !refresh)
		return entry->buffer;
	if (BGFX_HANDLE_IS_VALID(entry->buffer))
	{
		/* rewritten */
		if (bg.frame - entry->rewritten_frame <= BG_VERTEX_REWRITE_FRAMES)
			entry->rewrites++;
		else
			entry->rewrites = 1;
		entry->rewritten_frame = bg.frame;
		/* (earlier draws keep the old one until the frame is done) */
		bg_vertex_entry_release(entry);
		if (entry->rewrites >= BG_VERTEX_VOLATILE_REWRITES)
		{
			entry->volatile_frame = bg.frame;
			entry->rewrites = 0;
			return none;
		}
	}
	if (!bg_vertex_cache_room(vertex_count))
		return none;
	/* protect first, so a write racing with the conversion is noticed */
	generation = 0;
	for (stream = 0; stream < 16; stream++)
	{
		if (address[stream])
		{
			unsigned long size = stride[stream] ? stride[stream] * vertex_count : 64;
			unsigned long newest;

			memory_watch_protect(address[stream], size);
			newest = memory_watch_generation(address[stream], size);
			if (newest > generation)
				generation = newest;
		}
	}
	memory = bgfx_alloc((uint32_t)(vertex_count * BG_VERTEX_BYTES));
	{
		double start = stats_seconds();

		bg_vertices_convert(memory->data, declaration, first, vertex_count);
		bg.account.vertex_seconds += stats_seconds() - start;
	}
	if (bg_vulkan)
		entry->buffer.idx = bgfx_create_dynamic_vertex_buffer_mem(memory, &bg.layout, BGFX_BUFFER_NONE).idx;
	else
		entry->buffer = bgfx_create_vertex_buffer(memory, &bg.layout, BGFX_BUFFER_NONE);
	/* A later program may read a different subset of this same buffer. */
	memcpy(entry->attributes, device.attributes, sizeof(entry->attributes));
	entry->generation = generation;
	if (BGFX_HANDLE_IS_VALID(entry->buffer))
	{
		bg_vertex_append(entry);
		bg.vertex_kept++;
		bg.vertex_cache_bytes += vertex_count * BG_VERTEX_BYTES;
	}
	return entry->buffer;
}

/* ---------- drawing */

#ifdef HALO_SHADER_PREP
/* ChupathingyCE ded6318b1c/7137818148: submit the listed pipeline once
 * under the loading screen with its matching target class and vertex layout. */
#define BG_PIPELINE_VIEW 4000
#define BG_PIPELINE_SIZE 16

static BOOL bg_pipeline_prep_allowed(void)
{
	return bg_active() && bg_vulkan && !hdr.active
#ifdef HALO_OPENXR
		&& !vr_openxr_renderer_requested()
#endif
		;
}

static bgfx_frame_buffer_handle_t bg_pipeline_framebuffer(unsigned long target, int samples)
{
	static struct
	{
		bgfx_frame_buffer_handle_t handle;
		int samples;
		bgfx_texture_format_t depth_format;
		BOOL created;
	} framebuffers[16];
	unsigned int color = target & 3, depth = (target >> 4) & 3;
	unsigned int index = color * 4 + depth;
	bgfx_texture_handle_t attachments[2];
	uint8_t count = 0, i;

	if (framebuffers[index].created && framebuffers[index].samples == samples &&
		framebuffers[index].depth_format == bg.depth_format)
		return framebuffers[index].handle;
	if (framebuffers[index].created && BGFX_HANDLE_IS_VALID(framebuffers[index].handle))
		bgfx_destroy_frame_buffer(framebuffers[index].handle);
	framebuffers[index].created = TRUE;
	framebuffers[index].samples = samples;
	framebuffers[index].depth_format = bg.depth_format;
	framebuffers[index].handle = (bgfx_frame_buffer_handle_t)BGFX_INVALID_HANDLE;
	if (color)
		attachments[count++] = bgfx_create_texture_2d(BG_PIPELINE_SIZE, BG_PIPELINE_SIZE, false, 1,
			color == 3 ? BGFX_TEXTURE_FORMAT_RGBA16F : BGFX_TEXTURE_FORMAT_BGRA8, bg_samples_flags(samples, FALSE), NULL, 0);
	if (depth)
		attachments[count++] = bgfx_create_texture_2d(BG_PIPELINE_SIZE, BG_PIPELINE_SIZE, false, 1,
			bg.depth_format, bg_samples_flags(samples, TRUE), NULL, 0);
	if (BGFX_HANDLE_IS_VALID(attachments[0]) && (count == 1 || BGFX_HANDLE_IS_VALID(attachments[1])))
		framebuffers[index].handle = bgfx_create_frame_buffer_from_handles(count, attachments, true);
	if (!BGFX_HANDLE_IS_VALID(framebuffers[index].handle))
		for (i = 0; i < count; i++)
			if (BGFX_HANDLE_IS_VALID(attachments[i])) bgfx_destroy_texture(attachments[i]);
	return framebuffers[index].handle;
}

/* Positive on submit, zero if this frame has no room, negative if unsuitable. */
static int bg_pipeline_warm_stages(struct bg_shader *vertex, struct bg_shader *fragment,
	const unsigned char *types, int stages, BOOL plasma, uint64_t state, uint64_t stencil, unsigned long target)
{
	const uint64_t allowed = BGFX_STATE_WRITE_MASK | BGFX_STATE_DEPTH_TEST_MASK | BGFX_STATE_BLEND_MASK |
		BGFX_STATE_BLEND_EQUATION_MASK | BGFX_STATE_CULL_MASK | BGFX_STATE_FRONT_CCW |
		BGFX_STATE_PT_MASK | BGFX_STATE_MSAA;
	unsigned int color = target & 0xf, depth = (target >> 4) & 0xf;
	unsigned long uniforms = ((vertex->uniform_size + 255) & ~255UL) + ((fragment->uniform_size + 255) & ~255UL);
	bgfx_program_handle_t program;
	bgfx_frame_buffer_handle_t framebuffer;
	bgfx_transient_vertex_buffer_t vertices;
	bgfx_view_id_t view;
	int samples, stage;

	if (color > 3 || depth > 2 || (!color && !depth) || target > 0xff ||
		(state & ~allowed) ||
		(plasma && !bg_model_effects_supported()))
		return -1;
	/* A failed volume or cube allocation must never substitute a 2D view. */
	for (stage = 0; stage < stages; stage++)
		if ((types[stage] == _xgpu_sampler_cube && !BGFX_HANDLE_IS_VALID(bg.blank_cube)) ||
			(types[stage] == _xgpu_sampler_3d && !BGFX_HANDLE_IS_VALID(bg.blank_volume)))
			return -1;
	if (color == 3 && !bg_screen_float())
		return -1;
	samples = color >= 2 || depth == 2 ? bg_screen_samples(
		color == 3 ? BGFX_TEXTURE_FORMAT_RGBA16F : BGFX_TEXTURE_FORMAT_BGRA8) : 0;
	if (color && depth && (color >= 2) != (depth == 2) && samples > 1)
		return -1;
	if (bg.uniform_bytes + uniforms > BG_UNIFORM_BUDGET / 2 ||
		bgfx_get_avail_transient_vertex_buffer(3 + BG_OVERLAY_RESERVE_VERTICES, &bg.layout) < 3 + BG_OVERLAY_RESERVE_VERTICES)
		return 0;
	program = bg_program_get(vertex, fragment);
	framebuffer = bg_pipeline_framebuffer(target, samples);
	if (!BGFX_HANDLE_IS_VALID(program) || !BGFX_HANDLE_IS_VALID(framebuffer))
		return -1;
	bg.uniform_bytes += uniforms;
	view = (bgfx_view_id_t)(BG_PIPELINE_VIEW + color * 4 + depth);
	bgfx_set_view_frame_buffer(view, framebuffer);
	bgfx_set_view_rect(view, 0, 0, BG_PIPELINE_SIZE, BG_PIPELINE_SIZE, 0.0f, 1.0f);
	bgfx_set_view_clear(view, BGFX_CLEAR_NONE, 0, 1.0f, 0);
	bgfx_alloc_transient_vertex_buffer(&vertices, 3, &bg.layout);
	memset(vertices.data, 0, 3 * BG_VERTEX_BYTES);
	bgfx_set_transient_vertex_buffer(0, &vertices, 0, 3);
	for (stage = 0; stage < stages; stage++)
	{
		bgfx_texture_handle_t blank = types[stage] == _xgpu_sampler_cube ? bg.blank_cube :
			types[stage] == _xgpu_sampler_3d ? bg.blank_volume : bg.blank;
		bgfx_uniform_handle_t sampler =
#if defined(HALO_HALO2) && !defined(HALO_GLES)
			stage >= 4 ? bg.material_samplers[stage - 4] :
#endif
			bg.samplers[stage];
		if (!BGFX_HANDLE_IS_VALID(sampler))
		{
			bgfx_discard(BGFX_DISCARD_ALL);
			return -1;
		}
		bgfx_set_texture((uint8_t)stage, sampler, blank, UINT32_MAX);
	}
	/* ChupathingyCE b33fd7970b (Milenko): warm with real volume views.
	 * A zero mask uses our white volumes without querying the previous map. */
	if (plasma)
		bg_model_effects_bind(0);
	bgfx_set_state((state & ~BGFX_STATE_MSAA) | (samples > 1 ? BGFX_STATE_MSAA : 0), 0);
	bgfx_set_stencil((uint32_t)stencil, (uint32_t)(stencil >> 32));
	bgfx_submit(view, program, 0, BGFX_DISCARD_ALL);
	bg.pipeline_warm_frame = bg.frame;
	bg.pipeline_warm_count++;
	bg.pipeline_warm_views |= (uint16_t)(1u << (view - BG_PIPELINE_VIEW));
	return 1;
}
static int bg_pipeline_warm(struct bg_shader *vertex, struct bg_shader *fragment,
	const struct nv2a_pixel_shader_key *key, const struct xgpu_pipeline_key *pipeline)
{
	unsigned char types[D3DTSS_MAXSTAGES];
	int stage;

	for (stage = 0; stage < D3DTSS_MAXSTAGES; stage++)
		types[stage] = (unsigned char)key->sampler_type[stage];
	return bg_pipeline_warm_stages(vertex, fragment, types, D3DTSS_MAXSTAGES,
		(pipeline->program.flags & _xgpu_key_plasma_bit) != 0, pipeline->state, pipeline->stencil, pipeline->target);
}


static void bg_pipeline_note(struct bg_program *entry, struct vertex_shader_object *program, BOOL immediate, BOOL plasma,
	BOOL depth_bias, unsigned long packed_mask, const struct nv2a_pixel_shader_key *key,
	uint64_t state, uint32_t stencil, uint32_t back_stencil)
{
	unsigned long target = (bg.target_color ? bg.target_color->screen_buffer ? 2 : 1 : 0) |
		(unsigned long)(bg.target_depth ? bg.target_depth->screen_buffer ? 2 : 1 : 0) << 4;
	uint64_t both = (stencil & ~BGFX_STENCIL_FUNC_REF_MASK) | (uint64_t)back_stencil << 32;
	uint64_t seen;
	unsigned int i;

	if (state & BGFX_STATE_BLEND_INDEPENDENT) return;
	state &= ~BGFX_STATE_MSAA;
	seen = ((state * 1099511628211ULL ^ both) * 1099511628211ULL) ^ target;
	if (entry->pipeline_map != shader_prep_serial)
	{
		entry->pipeline_map = shader_prep_serial;
		entry->recent_pipeline_count = entry->recent_pipeline_next = 0;
	}
	for (i = 0; i < entry->recent_pipeline_count; i++)
		if (entry->recent_pipelines[i] == seen) return;
	entry->recent_pipelines[entry->recent_pipeline_next] = seen;
	entry->recent_pipeline_next = (entry->recent_pipeline_next + 1) % 8;
	if (entry->recent_pipeline_count < 8) entry->recent_pipeline_count++;
	prep_note_pipeline(program, immediate, key->per_pixel_lighting != 0, plasma, depth_bias, packed_mask, key,
		state, both, target);
}

/* ChupathingyCE ded6318b1c and 7137818148: use the hidden draw budget for
 * distinct pipelines. All these draws bind one stream with bg.layout.
 * A framebuffer handle conservatively identifies the render pass. */
#define BG_ENUMERATE_PIPELINES 8192
struct bg_enumerate_pipeline
{
	uint64_t state;
	uint32_t stencil, back_stencil, rgba;
	uint16_t program, framebuffer;
	BOOL occupied;
};

static struct bg_enumerate_pipeline *bg_enumerate_slot(const struct bg_enumerate_pipeline *key)
{
	static struct bg_enumerate_pipeline *slots;
	static unsigned long frame = ~0UL;
	uint64_t hash = key->state;
	unsigned long index, probes;

	if (!slots && !(slots = calloc(BG_ENUMERATE_PIPELINES, sizeof(*slots))))
		return NULL;
	if (frame != bg.frame)
	{
		frame = bg.frame;
		memset(slots, 0, BG_ENUMERATE_PIPELINES * sizeof(*slots));
	}
	hash = (hash ^ ((uint64_t)key->program << 16 | key->framebuffer)) * 1099511628211ULL;
	hash = (hash ^ ((uint64_t)key->back_stencil << 32 | key->stencil)) * 1099511628211ULL;
	hash = (hash ^ key->rgba) * 1099511628211ULL;
	index = (unsigned long)(hash >> 17) % BG_ENUMERATE_PIPELINES;
	for (probes = 0; probes < 16; probes++)
	{
		struct bg_enumerate_pipeline *slot = &slots[index];
		if (!slot->occupied || (slot->state == key->state && slot->stencil == key->stencil &&
			slot->back_stencil == key->back_stencil && slot->rgba == key->rgba &&
			slot->program == key->program && slot->framebuffer == key->framebuffer))
			return slot;
		index = (index + 1) % BG_ENUMERATE_PIPELINES;
	}
	return NULL;
}

/* whether a draw of the pass through every shader leaves the frame that is
shown half of the uniform space and of the transient buffers there were
when the pass started */
static BOOL bg_enumerate_room(unsigned long uniform_bytes, unsigned long vertices, unsigned long indices)
{
	static unsigned long frame = ~0UL;
	static uint32_t vertices_at_start, indices_at_start;

	if (frame != bg.frame)
	{
		frame = bg.frame;
		vertices_at_start = bgfx_get_avail_transient_vertex_buffer(0x7fffffffU, &bg.layout);
		indices_at_start = bgfx_get_avail_transient_index_buffer(0x7fffffffU, false);
	}
	if (bg.uniform_bytes + uniform_bytes > BG_UNIFORM_BUDGET / 2)
		return FALSE;
	if (vertices && bgfx_get_avail_transient_vertex_buffer(0x7fffffffU, &bg.layout) < vertices + vertices_at_start / 2)
		return FALSE;
	if (indices && bgfx_get_avail_transient_index_buffer(0x7fffffffU, false) < indices + indices_at_start / 2)
		return FALSE;
	return TRUE;
}
#endif

/* ChupathingyCE 9924845f87 grows transient storage on demand. Our pinned
 * bgfx has fixed transient buffers. Batch overflow into reusable dynamic
 * pages so hundreds of small draws don't each need a resource handle.
 * Only allocate on pressure, up to 128 MiB of vertices and 8 MiB of indices. */
struct bg_geometry_page
{
	unsigned char *data;
	uint32_t used, idle;
	union
	{
		bgfx_dynamic_vertex_buffer_handle_t vertices;
		bgfx_dynamic_index_buffer_handle_t indices;
	} buffer;
};

#define BG_VERTEX_PAGES 32
#define BG_INDEX_PAGES 16
static struct bg_geometry_page bg_pages[BG_VERTEX_PAGES + BG_INDEX_PAGES];

static struct bg_geometry_page *bg_geometry_reserve(BOOL indices, uint32_t count)
{
#if defined(HALO_64BIT) && !defined(HALO_ANDROID) && !defined(HALO_IOS) && !defined(__EMSCRIPTEN__)
	uint32_t capacity = indices ? 262144 : 16384;
	int i, end = indices ? BG_VERTEX_PAGES + BG_INDEX_PAGES : BG_VERTEX_PAGES;

	for (i = indices ? BG_VERTEX_PAGES : 0; i < end; i++)
	{
		struct bg_geometry_page *page = &bg_pages[i];
		if (count > capacity - page->used)
			continue;
		if (!page->data)
		{
			page->data = malloc(capacity * (indices ? sizeof(WORD) : BG_VERTEX_BYTES));
			if (!page->data)
				return NULL;
			if (indices)
				page->buffer.indices = bgfx_create_dynamic_index_buffer(capacity, BGFX_BUFFER_NONE);
			else
				page->buffer.vertices = bgfx_create_dynamic_vertex_buffer(capacity, &bg.layout, BGFX_BUFFER_NONE);
			if (!(indices ? BGFX_HANDLE_IS_VALID(page->buffer.indices) : BGFX_HANDLE_IS_VALID(page->buffer.vertices)))
			{
				free(page->data);
				page->data = NULL;
				return NULL;
			}
		}
		return page;
	}
#endif
	return NULL;
}

/* bgfx processes updates before the frame's draws. Copy just the used
 * range once per page, leaving the next frame free to reuse CPU storage. */
static void bg_geometry_flush(void)
{
	int i;
	for (i = 0; i < BG_VERTEX_PAGES + BG_INDEX_PAGES; i++)
	{
		struct bg_geometry_page *page = &bg_pages[i];
		if (!page->data)
			continue;
		if (page->used)
		{
			if (i < BG_VERTEX_PAGES)
				bgfx_update_dynamic_vertex_buffer(page->buffer.vertices, 0, bgfx_copy(page->data, page->used * BG_VERTEX_BYTES));
			else
				bgfx_update_dynamic_index_buffer(page->buffer.indices, 0, bgfx_copy(page->data, page->used * sizeof(WORD)));
			page->used = page->idle = 0;
		}
		else if (++page->idle >= 120)
		{
			if (i < BG_VERTEX_PAGES)
				bgfx_destroy_dynamic_vertex_buffer(page->buffer.vertices);
			else
				bgfx_destroy_dynamic_index_buffer(page->buffer.indices);
			free(page->data);
			memset(page, 0, sizeof(*page));
		}
	}
}

#if defined(HALO_HALO2) && !defined(HALO_GLES)
/* ---------- Halo 2 mode's own passes (d3d8_gl.c's halo2_custom_fragment and
halo2_custom_pair, for bgfx)

Halo 2's passes the engine has no combiner program for - the models' per-pixel
relief and specular (h2_materials_render.c: the first-person guns' highlights
and reflections), their plasma glows and the plasma passes (h2_bugfix1.c: the
energy sword's blade) - hand the device GLSL of their own, written for
OpenGL's translated programs: a fragment program alone (the draw's
translated vertex program kept: its varyings xD0..xT3 and xFog, the
samplers tex0..tex3, texture_scale) or a vertex and fragment pair (the
vertex program reading the registers v0..v15, a packed normal as a uint,
and the vertex constants c[192]); their values in h2u. Under bgfx they were
never set (329495655), and those draws came out as the stand-ins' parts
draw: the SMG's dark base map alone, no blade. Here the same GLSL goes
through bg_vulkan_glsl as the translators' does; the pair's packed normals
read as the floats bg_vertex_element stages them as. Halo 3 mode's material
passes go the same way, with their textures past the four stages
(h3_materials_bgfx.inl). The main menu's lobby characters'
(h3_menu_characters.c) program reads the four alone and goes without them. */

#define BG_H2_UNIFORMS 56

extern void (*halo_custom_fragment_program)(const char *source, const float *uniforms, int vec4_count);
extern void (*h2_materials_custom_program)(const char *vertex_source, const char *fragment_source,
	const float *uniforms, int vec4_count);
unsigned char halo3_mode_active(void);
unsigned char h3_menu_character_program(const char *source);

static struct
{
	/* (a fragment program alone: h2u[0] the viewport, filled at the draw) */
	const char *fragment_source;
	float fragment_uniforms[BG_H2_UNIFORMS][4];
	int fragment_count;
	/* (a pair: h2u as the caller has them) */
	const char *pair_vertex_source, *pair_fragment_source;
	const float *pair_uniforms;
	int pair_count;
	/* the shaders made of each source, by its address and flags */
	struct
	{
		const char *source;
		int flags;
		struct bg_shader *shader;
	} made[64];
	int made_count;
} bg_h2;

/* a pair's vertex program as bgfx stages the registers: four floats each,
a packed normal already unpacked */
static char *bg_h2_vertex_staged(const char *source)
{
	struct xgpu_text text = { 0 };
	int index;

	xgpu_text_append(&text, "%s", source);
	for (index = 0; index < XGPU_VERTEX_ATTRIBUTE_COUNT; index++)
	{
		char from[64], to[64];

		snprintf(from, sizeof(from), "layout(location = %d) in uint v%d_packed;", index, index);
		snprintf(to, sizeof(to), "layout(location = %d) in vec4 v%d_in;", index, index);
		if (strstr(text.buffer, from))
		{
			char *at = strstr(text.buffer, from);
			struct xgpu_text out = { 0 };

			xgpu_text_append(&out, "%.*s%s%s", (int)(at - text.buffer), text.buffer, to, at + strlen(from));
			free(text.buffer);
			text = out;
			snprintf(from, sizeof(from), "unpack_normpacked3(v%d_packed)", index);
			snprintf(to, sizeof(to), "v%d_in.xyz", index);
			while ((at = strstr(text.buffer, from)) != NULL)
			{
				struct xgpu_text again = { 0 };

				xgpu_text_append(&again, "%.*s%s%s", (int)(at - text.buffer), text.buffer, to, at + strlen(from));
				free(text.buffer);
				text = again;
			}
		}
	}
	/* (the unpacking function itself, no longer called) */
	{
		char *at = strstr(text.buffer, "vec3 unpack_normpacked3(uint p)");

		if (at)
		{
			char *end = strstr(at, "\n}\n");
			struct xgpu_text out = { 0 };

			if (end)
			{
				xgpu_text_append(&out, "%.*s%s", (int)(at - text.buffer), text.buffer, end + 3);
				free(text.buffer);
				text = out;
			}
		}
	}
	return text.buffer;
}

/* a pass's fragment program as bgfx makes it: H2_PASS_HELD defined, each
pass's output held in 0..1 as Halo 2's combiners hold it
(h2_materials_render.c's model pass; OpenGL's is made without it) */
static char *bg_h2_fragment_held(const char *source)
{
	static const char version[] = "#version 450 core\n";
	struct xgpu_text text = { 0 };

	if (!strncmp(source, version, sizeof(version) - 1))
		xgpu_text_append(&text, "%s#define H2_PASS_HELD 1\n%s", version, source + sizeof(version) - 1);
	else
		xgpu_text_append(&text, "%s", source);
	return text.buffer;
}

#if defined(HALO_HALO2) && !defined(HALO_GLES) && defined(HALO_SHADER_PREP)
static uint32_t bg_h2_sampler_types(const char *source)
{
	uint32_t types = 0;
	const char *at = source;

	while ((at = strstr(at, "uniform sampler")) != NULL)
	{
		const char *kind = at + 15;
		int stage, type = !strncmp(kind, "Cube", 4) ? _xgpu_sampler_cube : !strncmp(kind, "3D", 2) ? _xgpu_sampler_3d :
			!strncmp(kind, "2D", 2) ? _xgpu_sampler_2d : _xgpu_sampler_none;

		at = kind;
		while (*at && *at != ' ' && *at != ';' && *at != '\n')
			at++;
		while (*at == ' ')
			at++;
		if (type != _xgpu_sampler_none && !strncmp(at, "tex", 3) && sscanf(at + 3, "%d", &stage) == 1 && stage >= 0 &&
			stage < BG_STAGES)
		{
			types &= ~(3U << (stage * 2));
			types |= (uint32_t)type << (stage * 2);
		}
	}
	return types;
}

#endif
static struct bg_shader *bg_h2_shader(const char *source, BOOL fragment, int flags)
{
	struct bg_shader *shader;
	int index;

	for (index = 0; index < bg_h2.made_count; index++)
	{
		if (bg_h2.made[index].source == source && bg_h2.made[index].flags == flags)
			return bg_h2.made[index].shader;
	}
	if (fragment)
	{
		char *held = bg_h2_fragment_held(source);

		shader = held ? bg_shader_get(held, TRUE, flags, "Halo 2 pass fragment", FALSE) : &bg_failed_shader;
		free(held);
	}
	else
	{
		char *staged = bg_h2_vertex_staged(source);

		shader = staged ? bg_shader_get(staged, FALSE, 0, "Halo 2 pass vertex", FALSE) : &bg_failed_shader;
		free(staged);
	}
#if defined(HALO_HALO2) && !defined(HALO_GLES) && defined(HALO_SHADER_PREP)
	if (shader && !shader->failed)
		shader->sampler_types = bg_h2_sampler_types(source);
#endif
	if (bg_h2.made_count < (int)(sizeof(bg_h2.made) / sizeof(bg_h2.made[0])))
	{
		bg_h2.made[bg_h2.made_count].source = source;
		bg_h2.made[bg_h2.made_count].flags = flags;
		bg_h2.made[bg_h2.made_count++].shader = shader;
	}
	return shader;
}

static void bg_h2_fragment_set(const char *source, const float *uniforms, int vec4_count)
{
	/* (the lobby characters' materials are made for their program wherever this pointer is set -
	h3_level.c, menu_pixel_light -: without it their undyed maps were drawn by the parts' own
	combiners, white armour patched in the bump and change colour maps' purple and cyan) */
	if (source && halo3_mode_active() && !h3_menu_character_program(source) && !bg_h3m_fragment_allowed())
		source = NULL;
	bg_h2.fragment_source = source;
	if (vec4_count > BG_H2_UNIFORMS - 1)
		vec4_count = BG_H2_UNIFORMS - 1;
	bg_h2.fragment_count = source ? vec4_count + 1 : 0;
	if (source && uniforms && vec4_count > 0)
		memcpy(&bg_h2.fragment_uniforms[1][0], uniforms, sizeof(float) * 4 * (size_t)vec4_count);
}

static void bg_h2_pair_set(const char *vertex_source, const char *fragment_source, const float *uniforms, int vec4_count)
{
	if (!vertex_source || !fragment_source || halo3_mode_active())
	{
		bg_h2.pair_vertex_source = bg_h2.pair_fragment_source = NULL;
		bg_h2.pair_uniforms = NULL;
		bg_h2.pair_count = 0;
		return;
	}
	bg_h2.pair_vertex_source = vertex_source;
	bg_h2.pair_fragment_source = fragment_source;
	bg_h2.pair_uniforms = uniforms;
	bg_h2.pair_count = vec4_count > BG_H2_UNIFORMS ? BG_H2_UNIFORMS : vec4_count;
}

static void bg_h2_occlusion(float z_near, float z_far, float strength);
/* display.lighting "max": the sun's shadow map */
extern int nv2a_world_output;
#define BG_SUN_UNIFORM_DEPTH_RANGE 16
#include "h2_sun_shadows_bgfx.inl"

static void bg_h2_install(void)
{
	extern int halo_custom_fragment_bgfx;

	extern void (*halo_occlusion_pass)(float z_near, float z_far, float strength);

	halo_custom_fragment_program = bg_h2_fragment_set;
	halo_custom_fragment_bgfx = 1;
	halo_occlusion_pass = bg_h2_occlusion;
	h2_materials_custom_program = bg_h2_pair_set;
	bg_sun_install();
}

/* the draw's program when a pass of Halo 2's is set (*taken TRUE; NULL: not
made yet, the draw left out), else NULL with *taken FALSE */
static struct bg_program *bg_h2_program(struct vertex_shader_object *program, BOOL immediate, int flags, BOOL *taken,
	struct bg_shader **vs, struct bg_shader **fs)
{
	struct bg_shader *vertex, *fragment;
	struct bg_program *entry;

	*taken = FALSE;
	if (bg_h2.pair_vertex_source)
	{
		vertex = bg_h2_shader(bg_h2.pair_vertex_source, FALSE, 0);
		fragment = bg_h2_shader(bg_h2.pair_fragment_source, TRUE, flags);
	}
	else if (bg_h2.fragment_source)
	{
		vertex = bg_h3m_vertex_extra ? bg_h3m_vertex_shader(program, immediate) :
			bg_vertex_shader(program, immediate, FALSE, FALSE);
		fragment = bg_h2_shader(bg_h2.fragment_source, TRUE, flags);
	}
	else
		return NULL;
	*taken = TRUE;
	*vs = vertex;
	*fs = fragment;
	/* bg_shader_ready already raises pending jobs in Forerunner's queue. */
	if (!bg_shader_ready(vertex) || !bg_shader_ready(fragment))
		return NULL;
	entry = bg_program_entry(vertex, fragment);
	if (!BGFX_HANDLE_IS_VALID(entry->program))
		return NULL;
	return entry;
}

/* its values, set for the draw */
static void bg_h2_uniforms_set(void)
{
	if (bg_h2.pair_vertex_source)
	{
		if (bg_h2.pair_uniforms && bg_h2.pair_count > 0)
			bgfx_set_uniform(bg.h2u, bg_h2.pair_uniforms, (uint16_t)bg_h2.pair_count);
		return;
	}
	if (!bg_h2.fragment_source)
		return;
	bg_h2.fragment_uniforms[0][0] = (float)scaled_pixel((float)device.viewport.X, bg.target_scale[0]);
	bg_h2.fragment_uniforms[0][1] = (float)scaled_pixel((float)device.viewport.Y, bg.target_scale[1]);
	bg_h2.fragment_uniforms[0][2] = (float)scaled_pixel((float)(device.viewport.X + device.viewport.Width), bg.target_scale[0]) -
		bg_h2.fragment_uniforms[0][0];
	bg_h2.fragment_uniforms[0][3] = (float)scaled_pixel((float)(device.viewport.Y + device.viewport.Height), bg.target_scale[1]) -
		bg_h2.fragment_uniforms[0][1];
	bgfx_set_uniform(bg.h2u, &bg_h2.fragment_uniforms[0][0], (uint16_t)bg_h2.fragment_count);
}

#endif

#if defined(HALO_HALO2) && !defined(HALO_GLES) && defined(HALO_SHADER_PREP)
/* Adapted from Milenko, ChupathingyCE e6cc0d8e1b0ccd67c3da399556dec422a2ca4cd2.
   Use the existing Vulkan cache budget, offscreen targets and OpenXR exclusion. */
/* ---------- a Halo 2 or 3 level's passes' pipelines, made at its loading screen

A pass's draws (bg_h2_program) go through GLSL of Halo 2's or 3's own, which
the shader prep's lists (by the game's vertex program and pixel key,
d3d8_shader_prep.inl) cannot name: their programs were listed by the
shaders' hashes (map-<name>.programs, bg_warm), but their pipelines were made
by the level's first frames, every launch (Construct's first frame made 113
on an M4, 286 ms). Each level's are listed in the cache folder too
(map-<name>.passes: the two shaders by the hashes the folder keeps them by,
the draw's state, its targets' kinds and the samplers' types), and from the
level's next load on they are made while its loading screen is up
(halo_gpu_level_loading, from halo2_mode.c as its load begins), each by a
draw of nothing into a small frame buffer of its own
(bg_pipeline_warm_stages), as the shader prep's are. What the screen has not
made when it goes is left to the draws, as before: none of it is done in
play, and the game's state is never touched. */

unsigned char h2_loading_active(void);
unsigned char h3_loading_active(void);

/* the most made a frame of the loading screen */
#define BG_H2_PIPELINES_A_FRAME 96
static double prep_ark_loading_budget(void);

struct bg_h2_pipeline_record
{
	Uint64 vertex, fragment;
	uint64_t state, stencil;
	uint32_t target, sampler_types;
};

struct bg_h2_seen
{
	struct bg_h2_seen *next;
	Uint64 hash;
};

static struct
{
	/* the level now loaded (its name as its file's, lower case), its list's
	file, and the records it has */
	char map[64];
	FILE *file;
	struct bg_h2_seen *seen[BG_SHADER_BUCKETS];
	/* the level whose load began (the game's thread, under bg_jobs.lock) */
	char loading_map[64];
	BOOL loading_pending;
	/* its records to make at the loading screen, which are done, how many
	were made, and when it began */
	struct bg_h2_pipeline_record *records;
	unsigned char *done;
	unsigned long count, done_count, made, listed, cursor;
	double started;
} bg_h2p;

/* a level's name as the lists have it: its file's, without a folder or an
extension, in lower case */
static void bg_h2p_name(char *out, size_t size, const char *name)
{
	const char *start = name ? name : "", *at;
	size_t length = 0;

	for (at = start; *at; at++)
	{
		if (*at == '\\' || *at == '/')
			start = at + 1;
	}
	for (at = start; *at && *at != '.' && length + 1 < size; at++)
		out[length++] = *at >= 'A' && *at <= 'Z' ? (char)(*at - 'A' + 'a') : *at;
	out[length] = 0;
}

static FILE *bg_h2p_open(const char *map, const char *mode)
{
	char path[1200];

	if (!*bg_jobs.folder || !*map)
		return NULL;
	snprintf(path, sizeof(path), "%s/map-%s.passes", bg_jobs.folder, map);
	return fopen(path, mode);
}

/* whether the level's list has the record (adding it) */
static BOOL bg_h2p_known(const struct bg_h2_pipeline_record *record)
{
	Uint64 hash = bg_hash(record, sizeof(*record), 14695981039346656037ULL);
	struct bg_h2_seen **bucket = &bg_h2p.seen[hash % BG_SHADER_BUCKETS], *entry;

	for (entry = *bucket; entry; entry = entry->next)
	{
		if (entry->hash == hash)
			return TRUE;
	}
	if ((entry = calloc(1, sizeof(*entry))) != NULL)
	{
		entry->hash = hash;
		entry->next = *bucket;
		*bucket = entry;
	}
	return FALSE;
}

/* (on the game's thread) a level's load begins: its
list read at the next frame, on bgfx's */
static void bg_h2p_level_loading(const char *name)
{
	pthread_mutex_lock(&bg_jobs.lock);
	bg_h2p_name(bg_h2p.loading_map, sizeof(bg_h2p.loading_map), name);
	if (strchr(bg_h2p.loading_map, ':'))
		bg_h2p.loading_map[0] = 0;
	bg_h2p.loading_pending = TRUE;
	pthread_mutex_unlock(&bg_jobs.lock);
}

static void bg_h2p_records_free(void)
{
	free(bg_h2p.records);
	free(bg_h2p.done);
	bg_h2p.records = NULL;
	bg_h2p.done = NULL;
	bg_h2p.count = bg_h2p.done_count = bg_h2p.made = bg_h2p.cursor = 0;
}

/* the level's list: the one its draws add to, and what its loading screen makes */
static void bg_h2p_begin(const char *map)
{
	struct bg_h2_pipeline_record record;
	unsigned long bucket, capacity = 0;
	FILE *file;

	bg_h2p_records_free();
	bg_h2p.listed = 0;
	if (bg_h2p.file)
		fclose(bg_h2p.file);
	bg_h2p.file = NULL;
	for (bucket = 0; bucket < BG_SHADER_BUCKETS; bucket++)
	{
		while (bg_h2p.seen[bucket])
		{
			struct bg_h2_seen *next = bg_h2p.seen[bucket]->next;

			free(bg_h2p.seen[bucket]);
			bg_h2p.seen[bucket] = next;
		}
	}
	snprintf(bg_h2p.map, sizeof(bg_h2p.map), "%s", map);
	if ((file = bg_h2p_open(map, "rb")) == NULL)
		return;
	while (bg_h2p.listed < BG_ENUMERATE_PIPELINES && fread(&record, sizeof(record), 1, file) == 1)
	{
		bg_h2p.listed++;
		if (bg_h2p_known(&record))
			continue;
		if (bg_h2p.count == capacity)
		{
			struct bg_h2_pipeline_record *grown;

			capacity = capacity ? capacity * 2 : 256;
			if (!(grown = realloc(bg_h2p.records, capacity * sizeof(*grown))))
				break;
			bg_h2p.records = grown;
		}
		bg_h2p.records[bg_h2p.count++] = record;
	}
	fclose(file);
	bg_h2p.done = bg_h2p.count ? calloc(bg_h2p.count, 1) : NULL;
	if (!bg_h2p.done)
		bg_h2p_records_free();
	bg_h2p.started = stats_seconds();
	if (bg_h2p.count)
		platform_log("pipelines: %s: making %lu of its passes' at the loading screen", map, bg_h2p.count);
}

/* a draw of a pass's program (bg_draw): its pipeline into the level's list,
the first time the level draws it */
static void bg_h2_pipeline_note(const struct bg_program *entry, uint64_t state, uint32_t stencil, uint32_t back_stencil)
{
	struct bg_h2_pipeline_record record;

	if (!*bg_h2p.map || !*bg_jobs.folder || (state & BGFX_STATE_BLEND_INDEPENDENT) ||
		(bg.target_color && bg.target_color->format != BGFX_TEXTURE_FORMAT_BGRA8 &&
		 !(bg.target_color->screen_buffer && bg.target_color->format == BGFX_TEXTURE_FORMAT_RGBA16F)))
		return;
	memset(&record, 0, sizeof(record));
	record.vertex = entry->vertex->hash;
	record.fragment = entry->fragment->hash;
	/* (multisampling follows the target where the list is read) */
	record.state = state & ~BGFX_STATE_MSAA;
	record.stencil = stencil | (uint64_t)back_stencil << 32;
	record.target = (bg.target_color ? bg.target_color->format == BGFX_TEXTURE_FORMAT_RGBA16F ? 3 :
		bg.target_color->screen_buffer ? 2 : 1 : 0) |
		(uint32_t)(bg.target_depth ? bg.target_depth->screen_buffer ? 2 : 1 : 0) << 4;
	record.sampler_types = entry->vertex->sampler_types | entry->fragment->sampler_types;
	if (bg_h2p.listed >= BG_ENUMERATE_PIPELINES || bg_h2p_known(&record))
		return;
	if (!bg_h2p.file)
		bg_h2p.file = bg_h2p_open(bg_h2p.map, "ab");
	if (bg_h2p.file && fwrite(&record, sizeof(record), 1, bg_h2p.file) == 1)
	{
		bg_h2p.listed++;
		fflush(bg_h2p.file);
	}
}

static void bg_h2p_end(const char *why)
{
	platform_log("pipelines: %s: %lu of %lu of its passes' made at the loading screen, in %.1f s%s", bg_h2p.map,
		bg_h2p.made, bg_h2p.count, stats_seconds() - bg_h2p.started, why);
	bg_h2p_records_free();
}

/* each frame (bg_warm): a level whose load began, and its loading screen's
pipelines, as far as the frame's room goes */
static void bg_h2_pipelines_frame(void)
{
	unsigned long remaining, attempted = 0;
	double budget, deadline;
	char map[64];
	BOOL pending;

	if (!*bg_jobs.folder || !bg_pipeline_prep_allowed())
		return;
	pthread_mutex_lock(&bg_jobs.lock);
	pending = bg_h2p.loading_pending;
	if (pending)
	{
		snprintf(map, sizeof(map), "%s", bg_h2p.loading_map);
		bg_h2p.loading_pending = FALSE;
	}
	pthread_mutex_unlock(&bg_jobs.lock);
	if (pending)
	{
		/* Never read a pass list during play if a load finished between presents. */
		bg_h2p_begin(h2_loading_active() || h3_loading_active() ? map : "");
	}
	if (!bg_h2p.count)
		return;
	/* (only while the screen is up: in play the draws make their own) */
	if (!h2_loading_active() && !h3_loading_active())
	{
		bg_h2p_end("; the rest at their draws");
		return;
	}
	budget = prep_ark_loading_budget();
	deadline = stats_seconds() + budget;
	remaining = bg_h2p.count;
	while (remaining-- && attempted < BG_H2_PIPELINES_A_FRAME)
	{
		unsigned long index = bg_h2p.cursor;
		const struct bg_h2_pipeline_record *record = &bg_h2p.records[index];
		struct bg_shader *vertex, *fragment;
		unsigned char types[BG_STAGES];
		int stage, warmed;

		if (stats_seconds() >= deadline ||
			(bg.pipeline_warm_count && (bg.pipeline_warm_cost > 0.0 ?
			 (bg.pipeline_warm_count + 1) * bg.pipeline_warm_cost > budget : bg.pipeline_warm_count >= 6)))
			break;
		if (++bg_h2p.cursor == bg_h2p.count)
			bg_h2p.cursor = 0;
		if (bg_h2p.done[index])
			continue;
		attempted++;
		vertex = bg_shader_cached(record->vertex, FALSE);
		fragment = bg_shader_cached(record->fragment, TRUE);
		/* (not in the cache folder, or failed: its draws make it, as before) */
		if (!vertex || !fragment || vertex->failed || fragment->failed)
		{
			bg_h2p.done[index] = 1;
			bg_h2p.done_count++;
			continue;
		}
		/* (still on a compiler thread: a later frame's) */
		if (!bg_shader_ready(vertex) || !bg_shader_ready(fragment))
		{
			if (vertex->failed || fragment->failed)
			{
				bg_h2p.done[index] = 1;
				bg_h2p.done_count++;
			}
			continue;
		}
		for (stage = 0; stage < BG_STAGES; stage++)
			types[stage] = (unsigned char)((record->sampler_types >> (stage * 2)) & 3);
		bg_ark_warming = TRUE;
		warmed = bg_pipeline_warm_stages(vertex, fragment, types, BG_STAGES, FALSE, record->state, record->stencil,
			record->target);
		bg_ark_warming = FALSE;
		/* (no room left this frame) */
		if (!warmed)
			break;
		if (warmed > 0)
			bg_h2p.made++;
		bg_h2p.done[index] = 1;
		bg_h2p.done_count++;
	}
	if (bg_h2p.done_count >= bg_h2p.count)
		bg_h2p_end("");
}
#endif

static void bg_draw(D3DPRIMITIVETYPE type, BOOL immediate, unsigned long first, unsigned long vertex_count,
	const WORD *indices, unsigned long index_count, unsigned long rebase)
{
	struct vertex_shader_object *program = current_program();
	struct vertex_shader_object *declaration = device.vertex_shader;
	struct nv2a_pixel_shader_key key;
	struct bg_shader *vertex_shader, *fragment_shader;
	bgfx_program_handle_t handle;
	bgfx_transient_vertex_buffer_t vertices;
	bgfx_transient_index_buffer_t generated_indices;
	bgfx_vertex_buffer_handle_t cached = BGFX_INVALID_HANDLE;
	struct bg_geometry_page *vertex_page = NULL, *index_page = NULL;
	bgfx_vertex_buffer_handle_t spill_vertices = BGFX_INVALID_HANDLE;
	bgfx_index_buffer_handle_t spill_indices = BGFX_INVALID_HANDLE;
	float texture_scale[4][4];
	unsigned short rect[4];
	unsigned long generated, uniform_bytes, vertices_needed, indices_needed;
	uint32_t stencil, back_stencil, rgba;
#if defined(HALO_HALO2) && !defined(HALO_GLES)
#ifdef HALO_SHADER_PREP
	struct bg_program *ark_program = NULL;
#endif
	BOOL h2_pass = FALSE;
#endif
	struct bg_meter_pass meter;
	uint64_t state;
	unsigned int plasma_mask;
	BOOL has_depth, native, vertex_short, index_short;
	int stage;
#ifdef HALO_SHADER_PREP
	BOOL enumerate_pipeline;
	struct bg_program *drawn_program = NULL;
	struct bg_enumerate_pipeline precache_key, *precache_slot = NULL;
#endif

	if (!vertex_count || !program || !declaration || !program->instructions)
		return;
	if (vertex_count > 0xffff)
	{
		draw_list_skip("vertex limit");
		bg.skipped++;
		return;
	}
	/* (the mipmapped copies of the render targets it samples, made before
	any of its state is set: they draw) */
	bg_composites_prepare();

	/* the pixel shader's key (prepare_draw's), the textures first: their
	sampler types are part of it (bgfx keeps what is set until the submit) */
	memset(&key, 0, sizeof(key));
	memcpy(key.combiner_state, D3D__RenderState, sizeof(key.combiner_state));
	memset(&key.combiner_state[D3DRS_PSCONSTANT0_0], 0, 16 * sizeof(DWORD));
	key.combiner_state[D3DRS_PSFINALCOMBINERCONSTANT0] = 0;
	key.combiner_state[D3DRS_PSFINALCOMBINERCONSTANT1] = 0;
	pixel_key_clear_unused_stages(&key);
	key.texture_modes = D3D__RenderState[D3DRS_PSTEXTUREMODES];
	key.mcc_bump_attenuation = mcc_environment_shader_active();
#if defined(_WIN32) && defined(HALO_64BIT) && !defined(HALO_SERVER)
	key.armor_wear = halo_traced_armor;
#endif
	bg_bind_textures(&key, texture_scale);
	if (!bg_bind_targets(&has_depth) ||
		!bg_target_rect((float)device.viewport.X, (float)device.viewport.Y, (float)device.viewport.Width,
			(float)device.viewport.Height, rect))
	{
		bgfx_discard(BGFX_DISCARD_ALL);
		draw_list_skip("target or viewport");
		bg.skipped++;
		return;
	}
	for (stage = 0; stage < D3DTSS_MAXSTAGES; stage++)
	{
		key.alpha_kill[stage] = D3D__TextureState[stage][D3DTSS_ALPHAKILL] == D3DTALPHAKILL_ENABLE;
		key.color_sign[stage] = (unsigned char)((D3D__TextureState[stage][D3DTSS_COLORSIGN] >> 28) & 0xf);
	}
	/* (only with the meter's blend: hud_hires.h, nv2a_pixel_shader_key) */
	key.coverage_alpha = key.coverage_alpha && D3D__RenderState[D3DRS_ALPHABLENDENABLE] &&
		D3D__RenderState[D3DRS_SRCBLEND] == D3DBLEND_CONSTANTCOLOR &&
		D3D__RenderState[D3DRS_DESTBLEND] == D3DBLEND_SRCALPHA;
	key.point_threshold = key.point_threshold && key.coverage_alpha;
	key.alpha_test_function = D3D__RenderState[D3DRS_ALPHATESTENABLE] ? D3D__RenderState[D3DRS_ALPHAFUNC] : 0;
	/* (multisampled: the alpha test covers samples, as the OpenGL path's) */
	if (bg.target_samples > 1 && key.alpha_test_function && !D3D__RenderState[D3DRS_ALPHABLENDENABLE])
		key.alpha_test_samples = (unsigned char)bg.target_samples;
	key.fog_enable = D3D__RenderState[D3DRS_FOGENABLE] != 0;
	key.fog_table_mode = (unsigned char)D3D__RenderState[D3DRS_FOGTABLEMODE];
	key.hdr = hdr_draw_tag();
#if defined(HALO_HALO2) && !defined(HALO_GLES)
	/* (a Halo 3 level's model draw with its light at a quarter: its colour
	times 4, nv2a_psh.c, and its fog colour at a quarter - opaque, or
	blended over by its alpha; as the OpenGL path's prepare_draw) */
	{
		extern int halo_h3_model_scale_draw;

		bg_h3_quarter_fog = FALSE;
		if (halo_h3_model_scale_draw && key.hdr == _xgpu_hdr_tag_none && (!D3D__RenderState[D3DRS_ALPHABLENDENABLE] ||
			(D3D__RenderState[D3DRS_SRCBLEND] == D3DBLEND_SRCALPHA && D3D__RenderState[D3DRS_DESTBLEND] == D3DBLEND_INVSRCALPHA)))
		{
			key.hdr = NUMBER_OF_XGPU_HDR_TAGS;
			bg_h3_quarter_fog = TRUE;
		}
		if (halo_h3_sky_layer && key.hdr == _xgpu_hdr_tag_none)
			key.hdr = (unsigned char)H3_SKY_LAYER_DRAW_TAG();
	}
#endif

	{
		struct bg_program *entry;
		plasma_mask = program->plasma_model && !program->plasma_lighting_failed && bg_model_effects_supported() ?
			plasma_model_lighting_mask() : 0;
	/* (an OpenSauce map's model shader extensions: bg_draw_program; its
	directional lightmaps) */
	key.opensauce_model = bg_opensauce_model_prepare();
	key.opensauce_lightmap = key.opensauce_model ? 0 : bg_opensauce_lightmap_prepare();
		bg.selecting_draw = TRUE;
#if defined(HALO_HALO2) && !defined(HALO_GLES)
		entry = bg_h2_program(program, immediate,
			has_depth && D3D__RenderState[D3DRS_SOLIDOFFSETENABLE] ? _bg_shader_depth_bias : 0,
			&h2_pass, &vertex_shader, &fragment_shader);
		if (h2_pass)
		{
			plasma_mask = 0;
#ifdef HALO_SHADER_PREP
			ark_program = entry;
#endif
			key.per_pixel_lighting = key.plasma_model = 0;
				key.opensauce_model = key.opensauce_lightmap = 0;
		}
		else
#endif
		entry = bg_model_program(program, immediate, &plasma_mask, &key,
			has_depth && D3D__RenderState[D3DRS_SOLIDOFFSETENABLE] ? _bg_shader_depth_bias : 0,
			&vertex_shader, &fragment_shader);
		bg.selecting_draw = FALSE;

		handle = entry ? entry->program : (bgfx_program_handle_t)BGFX_INVALID_HANDLE;
#ifdef HALO_SHADER_PREP
#if defined(HALO_HALO2) && !defined(HALO_GLES)
		/* A custom pair cannot be replayed as the translated Classic pixel key. */
		if (!h2_pass)
#endif
			drawn_program = entry;
		if (drawn_program && entry->noted != shader_prep_serial)
		{
			prep_note(&entry->noted, program, immediate, key.per_pixel_lighting != 0, plasma_mask != 0,
				has_depth && D3D__RenderState[D3DRS_SOLIDOFFSETENABLE], declaration->packed_mask, &key);
		}
#endif
	}
	native = !indices && type != D3DPT_QUADLIST && type != D3DPT_TRIANGLEFAN && type != D3DPT_POLYGON &&
		type != D3DPT_LINELOOP;
	generated = native ? 0 : bg_index_count(type, indices ? index_count : vertex_count);
	/* (Metal copies both shaders' uniform blocks for each draw, into a frame's
	space that is not to be overrun) */
	uniform_bytes = vertex_shader && fragment_shader ?
		((vertex_shader->uniform_size + 255) & ~255UL) + ((fragment_shader->uniform_size + 255) & ~255UL) : 0;
	if (bg.uniform_bytes + uniform_bytes > BG_UNIFORM_BUDGET)
		bg_log_once("more draws than a frame's uniform space holds");
#ifdef HALO_SHADER_PREP
	enumerate_pipeline = bg_vulkan && BGFX_HANDLE_IS_VALID(handle) &&
		render_enumerate_active() && !bg.test_active;
	if (enumerate_pipeline)
	{
		state = bg_state(has_depth, bg_topology(type), &stencil, &back_stencil, &rgba, &meter);
		precache_key.state = state;
		precache_key.stencil = stencil;
		precache_key.back_stencil = back_stencil;
		/* A split meter and a single additive draw can share the final state. */
		precache_key.rgba = (state & BGFX_STATE_BLEND_INDEPENDENT) ? rgba :
			(uint32_t)(meter.state & BGFX_STATE_BLEND_MASK);
		precache_key.program = handle.idx;
		precache_key.framebuffer = bg.framebuffer.idx;
		precache_key.occupied = TRUE;
		precache_slot = bg_enumerate_slot(&precache_key);
		if (precache_slot && precache_slot->occupied)
		{
			bgfx_discard(BGFX_DISCARD_ALL);
			bg.enumerate_repeated++;
			return;
		}
	}
#endif
	if (!immediate && BGFX_HANDLE_IS_VALID(handle))
		cached = bg_vertex_cache_get(declaration, bg_program_inputs(program), first, vertex_count);
#ifdef HALO_SHADER_PREP
	/* (a map's first frame drawn first through every shader, unseen, leaves
	half of the frame's uniform space and transient buffers to the frame that
	is shown: past it, its draws are left out) */
	if (BGFX_HANDLE_IS_VALID(handle) && render_enumerate_active() &&
		!bg_enumerate_room(uniform_bytes, BGFX_HANDLE_IS_VALID(cached) ? 0 : vertex_count, generated))
	{
		bgfx_discard(BGFX_DISCARD_ALL);
		draw_list_skip("enumeration budget");
		bg.skipped++;
		if (enumerate_pipeline) bg.enumerate_no_room++;
		return;
	}
#endif
	if (!BGFX_HANDLE_IS_VALID(handle) || (!native && !generated) ||
		bg.uniform_bytes + uniform_bytes > BG_UNIFORM_BUDGET)
	{
		bgfx_discard(BGFX_DISCARD_ALL);
		draw_list_skip("uniform budget");
		bg.skipped++;
		return;
	}

	vertices_needed = vertex_count + BG_OVERLAY_RESERVE_VERTICES;
	indices_needed = generated;
	if (!interface_geometry_active)
	{
		vertices_needed += BG_HUD_RESERVE_VERTICES;
		indices_needed += BG_HUD_RESERVE_INDICES;
	}
	vertex_short = !BGFX_HANDLE_IS_VALID(cached) &&
		bgfx_get_avail_transient_vertex_buffer((uint32_t)vertices_needed, &bg.layout) < vertices_needed;
	index_short = generated && bgfx_get_avail_transient_index_buffer((uint32_t)indices_needed, false) < indices_needed;
	if (vertex_short || index_short)
	{
		if (vertex_short)
			vertex_page = bg_geometry_reserve(FALSE, vertex_count);
		if (index_short)
			index_page = bg_geometry_reserve(TRUE, generated);
		if ((!vertex_short || vertex_page) && (!index_short || index_page))
		{
			bg.stat_spilled++;
			vertex_short = index_short = FALSE;
		}
		else
		{
			/* Fall back as a pair. No page offsets have been consumed. */
			vertex_page = index_page = NULL;
		}
	}
	if (vertex_short || index_short)
	{
		static BOOL spill_logged, spill_drop_logged;
		unsigned long vertex_bytes = vertex_short ? vertex_count * BG_VERTEX_BYTES : 0;
		uint64_t index_bytes = index_short ? (uint64_t)generated * sizeof(WORD) : 0;
		BOOL starved = bg.geometry_spill_draws >= BG_GEOMETRY_SPILL_DRAWS ||
			vertex_bytes > BG_GEOMETRY_SPILL_BYTES - bg.geometry_spill_bytes ||
			index_bytes > BG_GEOMETRY_SPILL_BYTES - bg.geometry_spill_bytes - vertex_bytes;

		/* ChupathingyCE bfc29c0661: recover the draw using only the missing
		 * buffer. bgfx retires it after the submitted frame consumes it. */
		if (!starved)
		{
			bg.geometry_spill_draws++;
			bg.geometry_spill_bytes += vertex_bytes + (unsigned long)index_bytes;
			if (vertex_short)
			{
				const bgfx_memory_t *memory = bgfx_alloc((uint32_t)vertex_bytes);

				if (immediate)
					memcpy(memory->data, device.immediate_vertices, vertex_bytes);
				else
					bg_vertices_convert(memory->data, declaration, first, vertex_count);
				spill_vertices = bgfx_create_vertex_buffer(memory, &bg.layout, BGFX_BUFFER_NONE);
				starved = !BGFX_HANDLE_IS_VALID(spill_vertices);
			}
			if (!starved && index_short)
			{
				const bgfx_memory_t *memory = bgfx_alloc((uint32_t)index_bytes);

				bg_indices(type, indices, indices ? index_count : vertex_count, rebase, (WORD *)memory->data);
				spill_indices = bgfx_create_index_buffer(memory, BGFX_BUFFER_NONE);
				starved = !BGFX_HANDLE_IS_VALID(spill_indices);
			}
		}
		if (starved)
		{
			if (!spill_drop_logged)
				platform_log("bgfx: geometry overflow budget or buffer limit reached; remaining draws may be skipped "
					"(vertices %lu indices %lu short %d/%d, static %lu bytes in %lu draws, cached %lu of %u handles)",
					vertex_count, generated, (int)vertex_short, (int)index_short, bg.geometry_spill_bytes,
					bg.geometry_spill_draws, bg.vertex_kept, bgfx_get_caps()->limits.maxVertexBuffers);
			spill_drop_logged = TRUE;
			if (BGFX_HANDLE_IS_VALID(spill_vertices))
				bgfx_destroy_vertex_buffer(spill_vertices);
			bgfx_discard(BGFX_DISCARD_ALL);
			bg.stat_starved++;
			if (interface_geometry_active)
				bg.stat_interface_starved++;
			draw_list_skip("geometry budget");
			bg.skipped++;
			return;
		}
		if (!spill_logged)
			platform_log("bgfx: transient geometry full; using bounded overflow buffers");
		spill_logged = TRUE;
		bg.stat_spilled++;
	}
	bg.uniform_bytes += uniform_bytes;

	/* the vertices: every input register, from the declaration's elements or
	the current values the declaration leaves out (immediate vertices are
	all sixteen registers already) */
	if (BGFX_HANDLE_IS_VALID(cached))
	{
		if (bg_vulkan)
			bgfx_set_dynamic_vertex_buffer(0, bg_pooled_vertices(cached), 0, (uint32_t)vertex_count);
		else
			bgfx_set_vertex_buffer(0, cached, 0, (uint32_t)vertex_count);
		bg.stat_cached_vertices += vertex_count;
	}
	else if (vertex_page)
	{
		unsigned char *data = vertex_page->data + vertex_page->used * BG_VERTEX_BYTES;
		if (immediate)
			memcpy(data, device.immediate_vertices, vertex_count * BG_VERTEX_BYTES);
		else
			bg_vertices_convert(data, declaration, first, vertex_count);
		bgfx_set_dynamic_vertex_buffer(0, vertex_page->buffer.vertices, vertex_page->used, vertex_count);
		vertex_page->used += vertex_count;
		bg.stat_streamed_vertices += vertex_count;
	}
	else if (BGFX_HANDLE_IS_VALID(spill_vertices))
	{
		bgfx_set_vertex_buffer(0, spill_vertices, 0, (uint32_t)vertex_count);
		bg.stat_streamed_vertices += vertex_count;
	}
	else
	{
		bgfx_alloc_transient_vertex_buffer(&vertices, (uint32_t)vertex_count, &bg.layout);
		if (immediate)
			memcpy(vertices.data, device.immediate_vertices, vertex_count * BG_VERTEX_BYTES);
		else
			bg_vertices_convert(vertices.data, declaration, first, vertex_count);
		bgfx_set_transient_vertex_buffer(0, &vertices, 0, (uint32_t)vertex_count);
		bg.stat_streamed_vertices += vertex_count;
	}
	if (index_page)
	{
		bg_indices(type, indices, indices ? index_count : vertex_count, rebase, (WORD *)index_page->data + index_page->used);
		bgfx_set_dynamic_index_buffer(index_page->buffer.indices, index_page->used, generated);
		index_page->used += generated;
	}
	else if (BGFX_HANDLE_IS_VALID(spill_indices))
		bgfx_set_index_buffer(spill_indices, 0, (uint32_t)generated);
	else if (generated)
	{
		bgfx_alloc_transient_index_buffer(&generated_indices, (uint32_t)generated, false);
		bg_indices(type, indices, indices ? index_count : vertex_count, rebase, (WORD *)generated_indices.data);
		bgfx_set_transient_index_buffer(&generated_indices, 0, (uint32_t)generated);
	}

#if defined(HALO_HALO2) && !defined(HALO_GLES)
	bg_h3_quarter_fog = bg_h3_quarter_fog && !h2_pass;
#endif
	bg_uniforms_update(texture_scale, key.per_pixel_lighting != 0);
#ifdef HALO_SHADER_PREP
	if (!enumerate_pipeline)
#endif
		state = bg_state(has_depth, bg_topology(type), &stencil, &back_stencil, &rgba, &meter);
	bgfx_set_state(state, rgba);
	bgfx_set_stencil(stencil, back_stencil);
	bg_view_set(bg.framebuffer, rect, FALSE);
	/* (after the view is set: its blits touch it, which drops what is set) */
	bg_apply_textures();
#if defined(HALO_HALO2) && !defined(HALO_GLES)
	bg_h2_uniforms_set();
	if (h2_pass)
		bg_h3m_apply_textures();
	else if (key.hdr > NUMBER_OF_XGPU_HDR_TAGS)
	{
		/* (a Halo 3 sky's layer: its values, the viewport the draw's - as the OpenGL path's h3_sky_layer_uniforms) */
		halo_h3_sky_values[0][0] = (float)scaled_pixel((float)device.viewport.X, bg.target_scale[0]);
		halo_h3_sky_values[0][1] = (float)scaled_pixel((float)device.viewport.Y, bg.target_scale[1]);
		halo_h3_sky_values[0][2] = (float)scaled_pixel((float)(device.viewport.X + device.viewport.Width), bg.target_scale[0]) -
			halo_h3_sky_values[0][0];
		halo_h3_sky_values[0][3] = (float)scaled_pixel((float)(device.viewport.Y + device.viewport.Height), bg.target_scale[1]) -
			halo_h3_sky_values[0][1];
		bgfx_set_uniform(bg.h2u, &halo_h3_sky_values[0][0], H3_SKY_LAYER_VALUES);
	}
#endif
	if (plasma_mask) bg_model_effects_bind(plasma_mask);
	if (key.opensauce_model || key.opensauce_lightmap)
		bg_opensauce_model_update();
	if (bg.test_active)
	{
		/* (inside a visibility test: a query of its own, summed at the end) */
		bgfx_occlusion_query_handle_t query = bg.queries[bg.query_next++ % BG_QUERY_COUNT];

		bg.test_count++;
		bgfx_submit_occlusion_query(bg.view, handle, query, 0, BGFX_DISCARD_ALL);
	}
	else
	{
#if defined(HALO_HALO2) && !defined(HALO_GLES)
		/* (display.lighting "max": into the sun's shadow map first, if it casts; and
		after it, the sun's shadow over it, if it takes one) */
		BOOL sun_shade = FALSE;

		if (!meter.state)
		{
			bg_sun_cast(program, immediate, bg_topology(type), state, rgba, stencil, back_stencil);
			sun_shade = !(has_depth && D3D__RenderState[D3DRS_SOLIDOFFSETENABLE]) && bg_sun_receives(state);
		}
#endif
		if (meter.state)
		{
			bgfx_set_state(meter.state, meter.rgba);
			bgfx_submit(bg.view, handle, 0, BGFX_DISCARD_NONE);
			bgfx_set_state(state, rgba);
		}
#if defined(HALO_HALO2) && !defined(HALO_GLES)
		if (sun_shade)
		{
			bgfx_submit(bg.view, handle, 0, BGFX_DISCARD_NONE);
			bg_sun_shade(program, immediate, bg_topology(type), stencil, back_stencil);
		}
		else
#endif
			bgfx_submit(bg.view, handle, 0, BGFX_DISCARD_ALL);
		if (key.armor_wear)
		{
			static BOOL reported;
			if (!reported)
				platform_log("OpenRemix preview: armor wear model submitted");
			reported = TRUE;
		}
	}
	if (BGFX_HANDLE_IS_VALID(spill_vertices))
		bgfx_destroy_vertex_buffer(spill_vertices);
	if (BGFX_HANDLE_IS_VALID(spill_indices))
		bgfx_destroy_index_buffer(spill_indices);
#ifdef HALO_SHADER_PREP
#if defined(HALO_HALO2) && !defined(HALO_GLES) && defined(HALO_SHADER_PREP)
	if (ark_program && !bg.test_active && bg_pipeline_prep_allowed())
	{
		if (meter.state)
			bg_h2_pipeline_note(ark_program, meter.state, stencil, back_stencil);
		bg_h2_pipeline_note(ark_program, state, stencil, back_stencil);
	}
#endif
	if (drawn_program && bg_pipeline_prep_allowed() && !bg.test_active)
	{
		if (meter.state)
			bg_pipeline_note(drawn_program, program, immediate, plasma_mask != 0,
				has_depth && D3D__RenderState[D3DRS_SOLIDOFFSETENABLE], declaration->packed_mask,
				&key, meter.state, stencil, back_stencil);
		bg_pipeline_note(drawn_program, program, immediate, plasma_mask != 0,
			has_depth && D3D__RenderState[D3DRS_SOLIDOFFSETENABLE], declaration->packed_mask,
			&key, state, stencil, back_stencil);
	}
	if (enumerate_pipeline)
	{
		/* A draw that failed the room check leaves an equivalent draw eligible. */
		if (precache_slot) *precache_slot = precache_key;
		bg.enumerate_submitted++;
	}
#endif
	bg.view_used = TRUE;
	bg.drawn++;
}

static void bg_draw_vertices(D3DPRIMITIVETYPE type, unsigned long start, unsigned long count)
{
	bg_draw(type, FALSE, start, count, NULL, 0, 0);
}

static void bg_draw_indexed(D3DPRIMITIVETYPE type, unsigned long count, const WORD *indices)
{
	unsigned long minimum = 0xffff, maximum = 0, index;

	if (!count || !indices)
		return;
	for (index = 0; index < count; index++)
	{
		if (indices[index] < minimum)
			minimum = indices[index];
		if (indices[index] > maximum)
			maximum = indices[index];
	}
	/* (the vertices from the base vertex on: index i is vertex base + i;
	the indices are drawn made relative to the first vertex staged) */
	bg_draw(type, FALSE, device.base_vertex_index + minimum, maximum - minimum + 1, indices, count, minimum);
}

static void bg_draw_immediate(D3DPRIMITIVETYPE type, unsigned long count)
{
	bg_draw(type, TRUE, 0, count, NULL, 0, 0);
}

/* a quad's four vertices, a triangle strip from (x0, y0) to (-x0, -y0) in
clip space, its texture coordinates 0 to 1 */
static void bg_quad_corners(unsigned char *vertices, float x0, float y0)
{
	int corner;

	memset(vertices, 0, 4 * BG_VERTEX_BYTES);
	for (corner = 0; corner < 4; corner++)
	{
		float *out = (float *)(vertices + corner * BG_VERTEX_BYTES);

		out[0] = corner & 1 ? -x0 : x0;
		out[1] = corner & 2 ? -y0 : y0;
		out[4] = corner & 1 ? 1.0f : 0.0f;
		out[5] = corner & 2 ? 1.0f : 0.0f;
	}
}

/* Milenko, ChupathingyCE #4152, GPL-3.0-or-later (present_gamma_power).
 * This fork also uses the blit shader for loading, OpenRemix and VR.
 * The desktop window is the only target that receives the correction. */
static void bg_output_gamma_set(BOOL window)
{
	float power[4] = { 1.0f, 0.0f, 0.0f, 0.0f };

	if (window)
		power[0] = present_gamma_power();
	if (BGFX_HANDLE_IS_VALID(bg.output_gamma))
		bgfx_set_uniform(bg.output_gamma, power, 1);
}

/* Submit the CPU loading image to the same back buffer as the menus. */
static void bg_draw_loading_picture(const unsigned char *rgba, long width, long height)
{
	struct bg_target *target = bg_target_get(&device.back_buffer);
	bgfx_frame_buffer_handle_t framebuffer;
	bgfx_transient_vertex_buffer_t vertices;
	unsigned short rect[4];
	float fit_x = -1.0f, fit_y = 1.0f;

	if (!target || !target->pixel_width || !target->pixel_height ||
		!BGFX_HANDLE_IS_VALID(bg.blit) || width > UINT16_MAX / 4 || height > UINT16_MAX ||
		bgfx_get_avail_transient_vertex_buffer(4, &bg.layout) < 4)
		return;
	framebuffer = bg_framebuffer_get(target, NULL);
	if (!BGFX_HANDLE_IS_VALID(framebuffer))
		return;
	if (bg.loading_width != width || bg.loading_height != height)
	{
		if (BGFX_HANDLE_IS_VALID(bg.loading_picture))
			bgfx_destroy_texture(bg.loading_picture);
		bg.loading_picture = bgfx_create_texture_2d((uint16_t)width, (uint16_t)height, false, 1,
			BGFX_TEXTURE_FORMAT_RGBA8, BGFX_TEXTURE_NONE, NULL, 0);
		bg.loading_width = width;
		bg.loading_height = height;
	}
	if (!BGFX_HANDLE_IS_VALID(bg.loading_picture))
		return;
	bgfx_update_texture_2d(bg.loading_picture, 0, 0, 0, 0, (uint16_t)width, (uint16_t)height,
		bgfx_copy(rgba, (uint32_t)((size_t)width * height * 4)), (uint16_t)(width * 4));
	if (!loading_widescreen_active())
	{
		float aspect = ((float)width * target->pixel_height) / ((float)height * target->pixel_width);

		if (aspect < 1.0f)
			fit_x = -aspect;
		else
			fit_y = 1.0f / aspect;
	}
	bgfx_alloc_transient_vertex_buffer(&vertices, 4, &bg.layout);
	bg_quad_corners(vertices.data, fit_x, fit_y);
	rect[0] = rect[1] = 0;
	rect[2] = (unsigned short)target->pixel_width;
	rect[3] = (unsigned short)target->pixel_height;
	bg_view_set(framebuffer, rect, TRUE);
	bgfx_set_view_clear(bg.view, BGFX_CLEAR_COLOR, 0x000000ff, 1.0f, 0);
	bgfx_set_transient_vertex_buffer(0, &vertices, 0, 4);
	bgfx_set_texture(0, bg.samplers[0], bg.loading_picture, BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP);
	bgfx_set_state(BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A | BGFX_STATE_PT_TRISTRIP, 0);
	bg_output_gamma_set(FALSE);
	bgfx_submit(bg.view, bg.blit, 0, BGFX_DISCARD_ALL);
	bg.view_used = TRUE;
	target->fresh = FALSE;
	target->written = ++bg.write_serial;
	target->last_rendered = device.frame + 1;
}

/* a clear of some of the color channels (the Xbox's D3DCLEAR_TARGET_R, _G,
_B, _A: the fog screen clears only alpha, leaving the picture under the
fog), which bgfx's view clear can't mask: a quad over the view that writes
only those channels, the blit's program sampling white times the blend
factor, the clear's color */
static void bg_clear_channels(DWORD channels, D3DCOLOR color)
{
	uint64_t state = BGFX_STATE_PT_TRISTRIP | BGFX_STATE_BLEND_FUNC(BGFX_STATE_BLEND_FACTOR, BGFX_STATE_BLEND_ZERO);

	if (!BGFX_HANDLE_IS_VALID(bg.blit) || !BGFX_HANDLE_IS_VALID(bg.full_quad))
		return;
	state |= channels & D3DCLEAR_TARGET_R ? BGFX_STATE_WRITE_R : 0;
	state |= channels & D3DCLEAR_TARGET_G ? BGFX_STATE_WRITE_G : 0;
	state |= channels & D3DCLEAR_TARGET_B ? BGFX_STATE_WRITE_B : 0;
	state |= channels & D3DCLEAR_TARGET_A ? BGFX_STATE_WRITE_A : 0;
	bgfx_set_vertex_buffer(0, bg.full_quad, 0, 4);
	bgfx_set_texture(0, bg.samplers[0], bg.white, BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP);
	bgfx_set_state(state, (uint32_t)((color << 8) | (color >> 24)));
	bg_output_gamma_set(FALSE);
	bgfx_submit(bg.view, bg.blit, 0, BGFX_DISCARD_ALL);
}

static void bg_clear(DWORD count, const D3DRECT *rectangles, DWORD flags, D3DCOLOR color, float z, DWORD stencil)
{
	unsigned short rect[4];
	uint16_t clear = 0;
	DWORD channels = flags & D3DCLEAR_TARGET;
	BOOL has_depth, done;

	if (!bg_bind_targets(&has_depth))
		return;
	if (channels == D3DCLEAR_TARGET)
		clear |= BGFX_CLEAR_COLOR;
	else if (!channels || !bg.target_color)
		channels = 0;
	if (has_depth && (flags & D3DCLEAR_ZBUFFER))
		clear |= BGFX_CLEAR_DEPTH;
	if (has_depth && (flags & D3DCLEAR_STENCIL))
		clear |= BGFX_CLEAR_STENCIL;
	if (!clear && !channels)
		return;
	/* the viewport's, or each rectangle's: a view of its own, which clears
	as it starts */
	for (done = FALSE; !done; )
	{
		BOOL drawn;

		if (count && rectangles)
		{
			drawn = bg_target_rect((float)rectangles->x1, (float)rectangles->y1, (float)(rectangles->x2 - rectangles->x1),
				(float)(rectangles->y2 - rectangles->y1), rect);
			rectangles++;
			done = --count == 0;
		}
		else
		{
			drawn = bg_target_rect((float)device.viewport.X, (float)device.viewport.Y, (float)device.viewport.Width,
				(float)device.viewport.Height, rect);
			done = TRUE;
		}
		if (!drawn)
			continue;
		bg_view_set(bg.framebuffer, rect, TRUE);
		bgfx_set_view_clear(bg.view, clear, (uint32_t)((color << 8) | (color >> 24)), z, (uint8_t)stencil);
		bgfx_touch(bg.view);
		if (channels && channels != D3DCLEAR_TARGET)
			bg_clear_channels(channels, color);
		bg.view_used = TRUE;
	}
}

/* ---------- visibility tests (lens flares, The Library's lights)

Each draw inside a test is submitted with an occlusion query of its own,
which counts its samples (Metal's counting mode); a test's
count is its draws', once bgfx has them all, a frame or two later. Until then
the slot's earlier count stands, as the OpenGL path's does: the game spins on
a result it is told is incomplete. */

static void bg_visibility_begin(void)
{
	if (bg.test_active)
		return;
	bg.test_active = TRUE;
	bg.test_first = bg.query_next;
	bg.test_count = 0;
}

/* number: the test's (D3DDevice_EndVisibilityTest); FALSE when no test
was running */
static BOOL bg_visibility_end(DWORD index, unsigned long number)
{
	unsigned char count;

	if (!bg.test_active)
		return FALSE;
	bg.test_active = FALSE;
	index %= VISIBILITY_TEST_SLOTS;
	count = bg.tests[index].pending_count;
	if (count == BG_TESTS_PENDING)
	{
		/* (the oldest goes) */
		memmove(&bg.tests[index].pending[0], &bg.tests[index].pending[1],
			(BG_TESTS_PENDING - 1) * sizeof(bg.tests[index].pending[0]));
		count--;
	}
	bg.tests[index].pending[count].first = bg.test_first;
	bg.tests[index].pending[count].count = bg.test_count < BG_QUERY_COUNT ? bg.test_count : BG_QUERY_COUNT;
	bg.tests[index].pending[count].frame = bg.frame;
	bg.tests[index].pending[count].number = number;
	/* (the count in the game's pixels: lens flares divide it by their area;
	a multisampled target's queries count its samples) */
	bg.tests[index].pending[count].area = bg.target_scale[0] * bg.target_scale[1] *
		(float)(bg.target_samples > 1 ? bg.target_samples : 1);
	bg.tests[index].pending_count = (unsigned char)(count + 1);
	bg.stat_tests++;
	return TRUE;
}

/* the slot's latest count known: its newest test whose queries have their
results (bgfx's results are a query's latest, this test's once the GPU has
finished its frame, which bgfx reads that many frames later); until then,
the slot's earlier count. number: the test the count is of (0: none yet) */
static UINT bg_visibility_result(DWORD index, unsigned long *number)
{
	int test, done = -1;
	unsigned long query;

	index %= VISIBILITY_TEST_SLOTS;
	*number = bg.tests[index].known_number;
	for (test = 0; test < bg.tests[index].pending_count; test++)
	{
		/* (not one whose queries the ring has given to later tests since:
		their results are those tests') */
		if (bg.query_next - bg.tests[index].pending[test].first > BG_QUERY_COUNT)
			continue;
		if (bg.frame >= bg.tests[index].pending[test].frame + BG_QUERY_LATENCY)
			done = test;
	}
	if (done < 0)
	{
		if (bg.tests[index].pending_count)
			bg.stat_waited++;
		return bg.tests[index].known;
	}
	{
		long long samples = 0;
		BOOL complete = TRUE;

		for (query = 0; query < bg.tests[index].pending[done].count; query++)
		{
			int32_t result = 0;

			if (bgfx_get_result(bg.queries[(bg.tests[index].pending[done].first + query) % BG_QUERY_COUNT], &result) ==
				BGFX_OCCLUSION_QUERY_RESULT_NORESULT)
				complete = FALSE;
			samples += result > 0 ? result : 0;
		}
		if (complete)
		{
			float area = bg.tests[index].pending[done].area;

			bg.tests[index].known = area > 1.0f ? (UINT)(samples / area + 0.5f) : (UINT)samples;
			bg.tests[index].known_number = bg.tests[index].pending[done].number;
			*number = bg.tests[index].known_number;
			if (bg.tests[index].known)
				bg.stat_seen++;
		}
	}
	/* (it and the older ones are done with) */
	memmove(&bg.tests[index].pending[0], &bg.tests[index].pending[done + 1],
		(size_t)(bg.tests[index].pending_count - done - 1) * sizeof(bg.tests[index].pending[0]));
	bg.tests[index].pending_count = (unsigned char)(bg.tests[index].pending_count - done - 1);
	return bg.tests[index].known;
}

/* ---------- targets and presentation */

static const char bg_blit_vertex_source[] =
	"layout(location = 0) in vec4 a_position;\n"
	"layout(location = 1) in vec4 a_normal;\n"
	"out vec4 xT0;\n"
	"void main()\n"
	"{\n"
	"\txT0 = a_normal;\n"
	"\tgl_Position = vec4(a_position.xy, 0.0, 1.0);\n"
	"}\n";

static const char bg_blit_fragment_source[] =
	"in vec4 xT0;\n"
	"uniform vec4 output_gamma;\n"
	"uniform sampler2D tex0;\n"
	"layout(location = 0) out vec4 fragment_color;\n"
	"void main()\n"
	"{\n"
	"\tvec3 color = texture(tex0, xT0.xy).rgb;\n"
	"\tif (output_gamma.x != 1.0)\n"
	"\t\tcolor = pow(max(color, vec3(0.0)), vec3(output_gamma.x));\n"
	"\tfragment_color = vec4(color, 1.0);\n"
	"}\n";

/* (a level of a texture made of the one above it, every channel: the water's
ripple maps keep their fade in alpha) */
static const char bg_copy_fragment_source[] =
	"in vec4 xT0;\n"
	"uniform sampler2D tex0;\n"
	"layout(location = 0) out vec4 fragment_color;\n"
	"void main()\n"
	"{\n"
	"\tfragment_color = texture(tex0, xT0.xy);\n"
	"}\n";

static void bg_post_release(void)
{
	if (BGFX_HANDLE_IS_VALID(bg.post_framebuffer)) bgfx_destroy_frame_buffer(bg.post_framebuffer);
	if (BGFX_HANDLE_IS_VALID(bg.post_texture)) bgfx_destroy_texture(bg.post_texture);
	bg.post_framebuffer = (bgfx_frame_buffer_handle_t)BGFX_INVALID_HANDLE;
	bg.post_texture = (bgfx_texture_handle_t)BGFX_INVALID_HANDLE;
	bg.post_width = bg.post_height = 0;
}

static BOOL bg_fxaa_rectangle(const struct bg_target *target, short x0, short y0, short x1, short y1,
	unsigned short rect[4], float metrics[4], float bounds[4])
{
	long corners[4];
	int axis;
	if (!target->pixel_width || !target->pixel_height || target->pixel_width > UINT16_MAX ||
		target->pixel_height > UINT16_MAX || !(target->scale[0] > 0.0f && target->scale[0] <= UINT16_MAX) ||
		!(target->scale[1] > 0.0f && target->scale[1] <= UINT16_MAX)) return FALSE;
	corners[0] = scaled_pixel(x0, target->scale[0]); corners[1] = scaled_pixel(y0, target->scale[1]);
	corners[2] = scaled_pixel(x1, target->scale[0]); corners[3] = scaled_pixel(y1, target->scale[1]);
	for (axis = 0; axis < 2; axis++)
	{
		long size = (long)(axis ? target->pixel_height : target->pixel_width);
		if (corners[axis] < 0) corners[axis] = 0;
		else if (corners[axis] > size) corners[axis] = size;
		if (corners[axis + 2] < 0) corners[axis + 2] = 0;
		else if (corners[axis + 2] > size) corners[axis + 2] = size;
		if (corners[axis + 2] <= corners[axis]) return FALSE;
		rect[axis] = (unsigned short)corners[axis];
		rect[axis + 2] = (unsigned short)(corners[axis + 2] - corners[axis]);
		metrics[axis] = 1.0f / (float)size; metrics[axis + 2] = (float)size;
		bounds[axis] = ((float)corners[axis] + 0.5f) / (float)size;
		bounds[axis + 2] = ((float)corners[axis + 2] - 0.5f) / (float)size;
	}
	return TRUE;
}

static void bg_screen_anti_alias(short x0, short y0, short x1, short y1)
{
	struct bg_target *target;
	struct bg_shader *vertex, *fragment;
	bgfx_program_handle_t program;
	bgfx_frame_buffer_handle_t destination;
	unsigned short rect[4], viewport[4];
	float metrics[4], bounds[4];
	int mode = anti_aliasing();

	if (!bg.ready) return;
	if (mode != _anti_aliasing_fxaa)
	{
		bg_post_release();
		return;
	}
	target = bg_target_get(&device.back_buffer);
	if (!target || !bg_fxaa_rectangle(target, x0, y0, x1, y1, rect, metrics, bounds)) return;
	if (bg.view + 5 >= BG_MAXIMUM_VIEWS || !BGFX_HANDLE_IS_VALID(bg.full_quad) ||
		!BGFX_HANDLE_IS_VALID(bg.fxaa_metrics) || !BGFX_HANDLE_IS_VALID(bg.fxaa_bounds) ||
		!BGFX_HANDLE_IS_VALID(bg.fxaa_sampler))
	{
		bg_log_once("FXAA view/uniform resources unavailable; the native picture is kept");
		return;
	}
	/* The existing compiler queue/cache owns these. Until ready (or if
	 * rejected), leave the original picture intact, without waiting. */
	if (!bg.fxaa_vertex) bg.fxaa_vertex = bg_shader_get(bg_blit_vertex_source, FALSE, 0, "FXAA vertex", FALSE);
	if (!bg.fxaa_fragment) bg.fxaa_fragment = bg_shader_get(xgpu_post_fxaa_glsl(), TRUE, 0, "FXAA pixel", FALSE);
	vertex = bg.fxaa_vertex; fragment = bg.fxaa_fragment;
	if (!bg_shader_ready(vertex) || !bg_shader_ready(fragment)) return;
	program = bg_program_get(vertex, fragment);
	if (!BGFX_HANDLE_IS_VALID(program)) return;
	destination = bg_framebuffer_get(target, NULL);
	if (!BGFX_HANDLE_IS_VALID(destination)) return;
	if (bg.post_width != target->pixel_width || bg.post_height != target->pixel_height)
	{
		bg_post_release();
		bg.post_width = target->pixel_width; bg.post_height = target->pixel_height;
		bg.post_texture = bgfx_create_texture_2d((uint16_t)bg.post_width, (uint16_t)bg.post_height, false, 1,
			BGFX_TEXTURE_FORMAT_BGRA8, BGFX_TEXTURE_RT | BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP, NULL, 0);
		if (BGFX_HANDLE_IS_VALID(bg.post_texture))
			bg.post_framebuffer = bgfx_create_frame_buffer_from_handles(1, &bg.post_texture, false);
		if (!BGFX_HANDLE_IS_VALID(bg.post_framebuffer) && BGFX_HANDLE_IS_VALID(bg.post_texture))
		{
			bgfx_destroy_texture(bg.post_texture);
			bg.post_texture = (bgfx_texture_handle_t)BGFX_INVALID_HANDLE;
		}
	}
	if (!bg_composite_copy(bg.post_framebuffer, bg.post_width, bg.post_height, target->texture, rect)) return;
	viewport[0] = viewport[1] = 0;
	viewport[2] = (unsigned short)target->pixel_width; viewport[3] = (unsigned short)target->pixel_height;
	bg_view_set(destination, viewport, TRUE);
	bgfx_set_scissor(rect[0], rect[1], rect[2], rect[3]);
	bgfx_set_uniform(bg.fxaa_metrics, metrics, 1); bgfx_set_uniform(bg.fxaa_bounds, bounds, 1);
	bgfx_set_vertex_buffer(0, bg.full_quad, 0, 4);
	bgfx_set_texture(0, bg.fxaa_sampler, bg.post_texture, BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP);
	/* Native destination alpha has game-owned values. Match the GL pass:
	 * write RGB only; discarded non-edge pixels keep the native picture. */
	bgfx_set_state(BGFX_STATE_WRITE_RGB | BGFX_STATE_PT_TRISTRIP, 0);
	bgfx_submit(bg.view, program, 0, BGFX_DISCARD_ALL);
	bg.view_used = TRUE;
	target->written = ++bg.write_serial;
}

#if defined(_WIN32) && defined(HALO_64BIT) && !defined(HALO_SERVER)
#include "../game/pathtrace_preview.h"
#include "../../windows/include/pathtrace_provider.h"

/* Sit at native far depth. The Vulkan depth test can keep native sky
 * pixels where the game's world left the depth buffer at its clear value. */
static const char bg_pathtrace_vertex_source[] =
	"layout(location = 0) in vec4 a_position;\n"
	"layout(location = 1) in vec4 a_normal;\n"
	"out vec4 xT0;\n"
	"void main()\n"
	"{\n"
	"\txT0 = a_normal;\n"
	"\tgl_Position = vec4(a_position.xy, 1.0, 1.0);\n"
	"}\n";

enum bg_world_tracing_mode { bg_trace_off, bg_trace_ray, bg_trace_path };

static struct
{
	struct win32_shared_frame imported;
	bgfx_texture_handle_t texture;
	struct bg_shader *vertex, *fragment;
	bgfx_program_handle_t program;
	BOOL texture_pending, creating, disabled, shown;
	enum bg_world_tracing_mode mode;
	const char *upscaling;
	unsigned int width, height;
} bg_pathtrace = { .texture = BGFX_INVALID_HANDLE };

static struct
{
	unsigned int width, height;
	int indirect, temporal;
	long samples, hitch_threshold;
	const char *upscaling; /* One of the fixed literals selected below. */
	struct win32_shared_frame_description description;
} bg_trace_options;

static int bg_trace_open(const char *path)
{
	return pathtrace_provider_open(path, bg_trace_options.width, bg_trace_options.height,
		bg_trace_options.indirect, bg_trace_options.upscaling, bg_trace_options.samples,
		bg_trace_options.hitch_threshold, bg_trace_options.temporal, &bg_trace_options.description);
}

static void bg_trace_close(void)
{
	pathtrace_provider_close_handles(&bg_trace_options.description);
	pathtrace_provider_close();
}

/* Keep expensive provider device creation off the first playable frames.
 * No BSP pointers, renderer resources or config strings escape to the worker. */
static struct
{
	SDL_Thread *thread;
	SDL_AtomicInt finished;
	char path[1024];
} bg_trace_start;

static int SDLCALL bg_trace_worker(void *unused)
{
	int result;
	(void)unused;
	result = bg_trace_open(bg_trace_start.path);
	SDL_SetAtomicInt(&bg_trace_start.finished, 1);
	return result;
}

static int bg_trace_join(void)
{
	int result = 0;
	if (bg_trace_start.thread)
	{
		SDL_WaitThread(bg_trace_start.thread, &result);
		bg_trace_start.thread = NULL;
	}
	return result;
}

static void bg_trace_drain(void)
{
	if (bg_trace_start.thread)
	{
		bg_trace_join();
		bg_trace_close();
	}
}

/* Return pending until the worker has relinquished the provider. */
enum bg_trace_state { bg_trace_pending, bg_trace_ready, bg_trace_failed };
static enum bg_trace_state bg_trace_startup(const char *path, BOOL debug_provider)
{
	static BOOL registered;
	if (bg_trace_start.thread)
	{
		if (!SDL_GetAtomicInt(&bg_trace_start.finished))
			return bg_trace_pending;
		return bg_trace_join() ? bg_trace_ready : bg_trace_failed;
	}
	/* Leave external diagnostic providers on their original thread. */
	if (!debug_provider)
	{
		if (!registered)
			registered = atexit(bg_trace_drain) == 0;
		if (registered)
		{
			SDL_strlcpy(bg_trace_start.path, path, sizeof(bg_trace_start.path));
			SDL_SetAtomicInt(&bg_trace_start.finished, 0);
			bg_trace_start.thread = SDL_CreateThread(bg_trace_worker, "OpenRemix startup", NULL);
			if (bg_trace_start.thread)
				return bg_trace_pending;
		}
	}
	return bg_trace_open(path) ? bg_trace_ready : bg_trace_failed;
}

static void bg_pathtrace_release(void)
{
	bg_trace_join();
	if (bg_pathtrace.imported.device)
	{
		bgfx_vk_shared_frame_finish();
		win32_shared_frame_destroy(&bg_pathtrace.imported);
	}
	bg_trace_close();
	if (BGFX_HANDLE_IS_VALID(bg_pathtrace.texture))
		bgfx_destroy_texture(bg_pathtrace.texture);
	bg_pathtrace.texture = (bgfx_texture_handle_t)BGFX_INVALID_HANDLE;
	bg_pathtrace.texture_pending = bg_pathtrace.creating = bg_pathtrace.shown = FALSE;
}

static int bg_pathtrace_prepare(const struct structure_bsp *structure, short bsp, short sky,
	const struct render_frustum *frustum, short x0, short y0, short x1, short y1)
{
	const char *setting = config_string("display.world_tracing");
	const char *path = config_string("debug.pathtrace_provider");
	BOOL debug_provider = path && *path;
	enum bg_world_tracing_mode mode = !strcmp(setting, "ray") ? bg_trace_ray :
		!strcmp(setting, "path") || debug_provider ? bg_trace_path : bg_trace_off;
	const char *fsr = config_string(debug_provider ? "debug.pathtrace_fsr" : "display.tracing_upscaling");
	const char *upscaling = !strcmp(fsr, "quality") ? "quality" : !strcmp(fsr, "balanced") ? "balanced" :
		!strcmp(fsr, "performance") ? "performance" : "off";
	char packaged_provider[1024];
	struct bg_target *target;
	int frame;

#ifdef HALO_SHADER_PREP
	/* The hidden shader passes can render several views before bgfx submits a frame. */
	if (render_enumerate_active())
		return FALSE;
#endif
	if (bg_pathtrace.mode != mode || !bg_pathtrace.upscaling || strcmp(bg_pathtrace.upscaling, upscaling))
	{
		bg_pathtrace_release();
		bg_pathtrace.mode = mode;
		bg_pathtrace.upscaling = upscaling;
		bg_pathtrace.disabled = FALSE;
	}
	if (mode == bg_trace_off || bg_pathtrace.disabled || !bg_active() || !bg.depth_stencil ||
		bgfx_get_renderer_type() != BGFX_RENDERER_TYPE_VULKAN)
		return FALSE;
	if (!debug_provider)
	{
		const char *base = SDL_GetBasePath();
		int length;

		/* The AMD setup used excessive memory before producing its first frame.
		 * Keep the user-facing preview on the verified vendor for now. */
		if (bgfx_get_caps()->vendorId != 0x10de)
			goto failed;
		if (!base)
			goto failed;
		length = snprintf(packaged_provider, sizeof(packaged_provider), "%sremix.dll", base);
		if (length < 0 || (size_t)length >= sizeof(packaged_provider))
			goto failed;
		path = packaged_provider;
	}
#ifdef HALO_OPENXR
	if (vr_openxr_running())
		return FALSE;
#endif
	target = bg_target_get(&device.back_buffer);
	if (!target || x0 != 0 || y0 != 0 || x1 != target->width || y1 != target->height ||
		!target->pixel_width || !target->pixel_height || target->pixel_width > 3840 || target->pixel_height > 2160 ||
		bg.view + 3 >= BG_MAXIMUM_VIEWS || !BGFX_HANDLE_IS_VALID(bg.full_quad))
		return FALSE;
	if (!bg_pathtrace.vertex)
		bg_pathtrace.vertex = bg_shader_get(bg_pathtrace_vertex_source, FALSE, 0, "traced world vertex", FALSE);
	if (!bg_pathtrace.fragment)
		bg_pathtrace.fragment = bg_shader_get(bg_blit_fragment_source, TRUE, 0, "traced world color", FALSE);
	if (!bg_shader_ready(bg_pathtrace.vertex) || !bg_shader_ready(bg_pathtrace.fragment))
		return FALSE;
	bg_pathtrace.program = bg_program_get(bg_pathtrace.vertex, bg_pathtrace.fragment);
	if (!BGFX_HANDLE_IS_VALID(bg_pathtrace.program))
		return FALSE;

	if (bg_pathtrace.width != target->pixel_width || bg_pathtrace.height != target->pixel_height ||
		!BGFX_HANDLE_IS_VALID(bg_pathtrace.texture))
	{
		bg_pathtrace_release();
		platform_log("OpenRemix preview: preparing a %lux%lu Vulkan view",
			target->pixel_width, target->pixel_height);
		bg_pathtrace.width = target->pixel_width;
		bg_pathtrace.height = target->pixel_height;
		bg_pathtrace.texture = bgfx_create_texture_2d((uint16_t)target->pixel_width, (uint16_t)target->pixel_height,
			false, 1, BGFX_TEXTURE_FORMAT_RGBA8, BGFX_TEXTURE_BLIT_DST, NULL, 0);
		if (!BGFX_HANDLE_IS_VALID(bg_pathtrace.texture))
			goto failed;
		bg_pathtrace.texture_pending = bg_pathtrace.creating = TRUE;
	}
	/* A bgfx handle can exist before its queued Vulkan texture is created. */
	if (bg_pathtrace.texture_pending)
		return FALSE;
	if (bg_pathtrace.creating)
	{
		VkResult imported;
		enum bg_trace_state startup;
		if (!bg_trace_start.thread)
		{
			bg_trace_options.width = bg_pathtrace.width;
			bg_trace_options.height = bg_pathtrace.height;
			bg_trace_options.indirect = mode == bg_trace_path;
			bg_trace_options.upscaling = upscaling;
			bg_trace_options.samples = config_integer("debug.pathtrace_samples");
			bg_trace_options.hitch_threshold = config_integer("debug.frame_hitches");
			bg_trace_options.temporal = config_boolean("debug.pathtrace_temporal");
		}
		startup = bg_trace_startup(path, debug_provider);
		if (startup == bg_trace_pending)
			return FALSE;
		if (startup == bg_trace_failed)
			goto failed;
		imported = bgfx_vk_shared_frame_import(&bg_pathtrace.imported, &bg_trace_options.description);
		pathtrace_provider_close_handles(&bg_trace_options.description);
		if (imported != VK_SUCCESS)
		{
			platform_log("OpenRemix preview: provider or shared-frame import unavailable (%d)", (int)imported);
			goto failed;
		}
		bg_pathtrace.creating = FALSE;
		platform_log("OpenRemix preview: the Vulkan renderer imported the shared frame (%s)",
			mode == bg_trace_path ? "path tracing" : "direct ray tracing");
	}
	bg_pathtrace_coverage_draws = 0;
	frame = pathtrace_provider_draw(structure, bsp, sky, frustum);
	if (frame == pathtrace_provider_no_sky)
		return FALSE;
	if (frame == pathtrace_provider_error ||
		!bgfx_vk_shared_frame_copy(&bg_pathtrace.imported, bg_pathtrace.texture.idx) ||
		frame == pathtrace_provider_unavailable)
		goto failed;
	return frame == pathtrace_provider_traced;

failed:
	bg_pathtrace_release();
	bg_pathtrace.disabled = TRUE;
	platform_log("OpenRemix preview: continuing with the native raster view");
	return FALSE;
}

static int bg_pathtrace_composite(void)
{
	struct bg_target *target = bg_target_get(&device.back_buffer);
	struct bg_target *depth = bg_target_get(device.depth_stencil);
	bgfx_frame_buffer_handle_t framebuffer;
	unsigned short viewport[4];

	if (!bg_pathtrace_coverage_draws || !target ||
		target->pixel_width != bg_pathtrace.width || target->pixel_height != bg_pathtrace.height ||
		!depth || !depth->depth || depth->pixel_width != target->pixel_width ||
		depth->pixel_height != target->pixel_height || depth->samples != target->samples ||
		bg_target_get(device.render_target) != target || bg.view + 3 >= BG_MAXIMUM_VIEWS)
		return FALSE;
	framebuffer = bg_framebuffer_get(target, depth);
	if (!BGFX_HANDLE_IS_VALID(framebuffer))
		return FALSE;

	viewport[0] = viewport[1] = 0;
	viewport[2] = (unsigned short)target->pixel_width;
	viewport[3] = (unsigned short)target->pixel_height;
	bg_view_set(framebuffer, viewport, TRUE);
	bgfx_set_vertex_buffer(0, bg.full_quad, 0, 4);
	bgfx_set_texture(0, bg.samplers[0], bg_pathtrace.texture, BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP);
	/* Replace only fragments owned by the traced foreground BSP, with the
	 * native first-person stencil still eligible to protect its pixels. */
	bgfx_set_stencil(BGFX_STENCIL_TEST_EQUAL | BGFX_STENCIL_FUNC_REF(bg_pathtrace_coverage_bit) |
		BGFX_STENCIL_FUNC_RMASK(bg_pathtrace_coverage_bit | 1) |
		BGFX_STENCIL_OP_FAIL_S_KEEP | BGFX_STENCIL_OP_FAIL_Z_KEEP | BGFX_STENCIL_OP_PASS_Z_KEEP,
		BGFX_STENCIL_NONE);
	bgfx_set_state(BGFX_STATE_WRITE_RGB | BGFX_STATE_DEPTH_TEST_GREATER | BGFX_STATE_PT_TRISTRIP, 0);
	bg_output_gamma_set(FALSE);
	bgfx_submit(bg.view, bg_pathtrace.program, 0, BGFX_DISCARD_ALL);
	bg.view_used = TRUE;
	target->written = ++bg.write_serial;

	pathtrace_provider_report_composite(bg_pathtrace.width, bg_pathtrace.height, bg_pathtrace_coverage_draws);
	if (!bg_pathtrace.shown)
	{
		bg_pathtrace.shown = TRUE;
		if (*config_string("debug.screenshot_directory"))
			halo_test_screenshot();
	}
	return TRUE;
}
#endif

/* display.crt_filter: a CRT look over the final picture (scanlines,
curvature, phosphor mask, vignette, bloom, flicker, color bleed), off by
default. The CRT filter is from Theseus by Milenko (fs_crt.sc, with its
"Classic" preset), turned into the translators' GLSL dialect. */
static const char bg_crt_fragment_source[] =
	"in vec4 xT0;\n"
	"uniform vec4 output_gamma;\n"
	"uniform sampler2D tex0;\n"
	/* x scanlines, y curvature, z phosphor mask, w vignette */
	"uniform vec4 crt_parameters1;\n"
	/* x bloom, y flicker, z color bleed, w brightness */
	"uniform vec4 crt_parameters2;\n"
	/* x time, yz the picture's size in pixels */
	"uniform vec4 crt_parameters3;\n"
	"layout(location = 0) out vec4 fragment_color;\n"
	"vec2 distort(vec2 uv, float k)\n"
	"{\n"
	"\tvec2 cc = uv - 0.5;\n"
	"\treturn uv + cc * dot(cc, cc) * k;\n"
	"}\n"
	"void main()\n"
	"{\n"
	"\tvec2 uv = xT0.xy;\n"
	"\tvec2 resolution = crt_parameters3.yz;\n"
	"\tvec3 color;\n"
	"\tif (crt_parameters1.y > 0.0)\n"
	"\t{\n"
	"\t\tuv = distort(uv, crt_parameters1.y * 0.3);\n"
	"\t\tif (uv.x < 0.0 || uv.x > 1.0 || uv.y < 0.0 || uv.y > 1.0)\n"
	"\t\t{\n"
	"\t\t\tfragment_color = vec4(0.0, 0.0, 0.0, 1.0);\n"
	"\t\t\treturn;\n"
	"\t\t}\n"
	"\t}\n"
	"\tif (crt_parameters2.z > 0.0)\n"
	"\t{\n"
	"\t\tfloat offset = crt_parameters2.z / resolution.x;\n"
	"\t\tcolor.r = texture(tex0, vec2(uv.x + offset, uv.y)).r;\n"
	"\t\tcolor.g = texture(tex0, uv).g;\n"
	"\t\tcolor.b = texture(tex0, vec2(uv.x - offset, uv.y)).b;\n"
	"\t}\n"
	"\telse\n"
	"\t\tcolor = texture(tex0, uv).rgb;\n"
	"\tif (crt_parameters2.x > 0.0)\n"
	"\t{\n"
	"\t\tfloat ps = 1.5 / resolution.x;\n"
	"\t\tfloat pt = 1.5 / resolution.y;\n"
	"\t\tvec3 bloom = (texture(tex0, uv + vec2(-ps, -pt)).rgb + texture(tex0, uv + vec2(ps, -pt)).rgb +\n"
	"\t\t\ttexture(tex0, uv + vec2(-ps, pt)).rgb + texture(tex0, uv + vec2(ps, pt)).rgb) * 0.25;\n"
	"\t\tcolor = mix(color, max(color, bloom), crt_parameters2.x);\n"
	"\t}\n"
	"\tif (crt_parameters1.x > 0.0)\n"
	"\t{\n"
	"\t\tfloat scanline = pow(sin(uv.y * resolution.y * 3.14159) * 0.5 + 0.5, 1.5);\n"
	"\t\tcolor *= mix(1.0, scanline, crt_parameters1.x * 0.5);\n"
	"\t}\n"
	"\tif (crt_parameters1.z > 0.0)\n"
	"\t{\n"
	"\t\tint px = int(gl_FragCoord.x) - 3 * (int(gl_FragCoord.x) / 3);\n"
	"\t\tfloat dim = 1.0 - crt_parameters1.z * 0.5;\n"
	"\t\tcolor *= px == 0 ? vec3(1.0, dim, dim) : px == 1 ? vec3(dim, 1.0, dim) : vec3(dim, dim, 1.0);\n"
	"\t}\n"
	"\tif (crt_parameters2.y > 0.0)\n"
	"\t\tcolor *= 1.0 - crt_parameters2.y * 0.03 * sin(crt_parameters3.x * 15.0);\n"
	"\tif (crt_parameters1.w > 0.0)\n"
	"\t{\n"
	"\t\tvec2 vig = uv * (1.0 - uv);\n"
	"\t\tcolor *= pow(vig.x * vig.y * 16.0, crt_parameters1.w * 0.3);\n"
	"\t}\n"
	"\tcolor *= crt_parameters2.w;\n"
	"\tif (output_gamma.x != 1.0)\n"
	"\t\tcolor = pow(max(color, vec3(0.0)), vec3(output_gamma.x));\n"
	"\tfragment_color = vec4(color, 1.0);\n"
	"}\n";

/* bgfx's reset flags: vertical sync, and the most anisotropy (16x) when
display.anisotropic_filtering forces it (bg_sampler_flags; bgfx's samplers
have either that or none) */
/* tools/bgfx-patches/0007-vulkan-present-modes-chosen.patch */
extern int bgfx_vsync_relaxed;

static unsigned long bg_reset_flags(void)
{
	int present = platform_present_mode();
	unsigned long flags = present != PLATFORM_PRESENT_IMMEDIATE ? BGFX_RESET_VSYNC : BGFX_RESET_NONE;

#ifdef HALO_OPENXR
	/* xrWaitFrame owns pacing while the headset session is running. */
	if (vr_openxr_running())
		flags &= ~BGFX_RESET_VSYNC;
#endif
	bgfx_vsync_relaxed = bg_vulkan && (flags & BGFX_RESET_VSYNC) && present == PLATFORM_PRESENT_ADAPTIVE;
	if (renderer_anisotropy_request() >= 2)
		flags |= BGFX_RESET_MAXANISOTROPY;
	return flags;
}

static void bg_steady_reset(void);

static void bg_window_update(void)
{
	int width = 0, height = 0;
	int previous_relaxed = bgfx_vsync_relaxed;
	unsigned long flags = bg_reset_flags();

	SDL_GetWindowSizeInPixels(bg.window, &width, &height);
	if (width == bg.window_width && height == bg.window_height && flags == bg.reset_flags &&
		previous_relaxed == bgfx_vsync_relaxed)
		return;
	bg.window_width = width;
	bg.window_height = height;
	bg.reset_flags = flags;
	{
		/* (the window's swap chain: its new size; its format and flags as
		they are) */
		bgfx_swap_chain_t swap_chain = { 0 };

		swap_chain.width = (uint32_t)width;
		swap_chain.height = (uint32_t)height;
		swap_chain.formatColor = BGFX_TEXTURE_FORMAT_COUNT;
		swap_chain.formatDepthStencil = BGFX_TEXTURE_FORMAT_COUNT;
		swap_chain.depth = (bgfx_texture_handle_t)BGFX_INVALID_HANDLE;
		bgfx_reset((uint32_t)flags, &swap_chain);
		bg_steady_reset();
	}
}

/* the back buffer into the window, letterboxed to its shape: the rectangle
it fills */
static BOOL bg_blit_to(unsigned short view, int letterbox[4], struct bg_target *back_buffer,
	bgfx_frame_buffer_handle_t framebuffer, unsigned long pixel_width, unsigned long pixel_height)
{
	unsigned long width = (unsigned long)bg.window_width, height;
	float x0, y0;

	bgfx_set_view_mode(view, BGFX_VIEW_MODE_SEQUENTIAL);
	bgfx_set_view_frame_buffer(view, framebuffer);
	bgfx_set_view_rect(view, 0, 0, (uint16_t)pixel_width, (uint16_t)pixel_height, 0.0f, 1.0f);
	bgfx_set_view_clear(view, BGFX_CLEAR_COLOR, 0x000000ff, 1.0f, 0);
	bgfx_touch(view);
	if (!back_buffer || !BGFX_HANDLE_IS_VALID(bg.blit) || !BGFX_HANDLE_IS_VALID(bg.present_quad))
		return FALSE;
	height = (unsigned long)((unsigned long long)bg.window_width * back_buffer->pixel_height / back_buffer->pixel_width);
	if (height > (unsigned long)bg.window_height)
	{
		height = (unsigned long)bg.window_height;
		width = (unsigned long)((unsigned long long)bg.window_height * back_buffer->pixel_width / back_buffer->pixel_height);
	}
	letterbox[0] = (int)(bg.window_width - (int)width) / 2;
	letterbox[1] = (int)(bg.window_height - (int)height) / 2;
	letterbox[2] = (int)width;
	letterbox[3] = (int)height;
	x0 = -(float)width / bg.window_width;
	y0 = (float)height / bg.window_height;
	if (x0 != bg.present_quad_corner[0] || y0 != bg.present_quad_corner[1])
	{
		unsigned char corners[4 * BG_VERTEX_BYTES];

		bg_quad_corners(corners, x0, y0);
		bgfx_update_dynamic_vertex_buffer(bg.present_quad, 0, bgfx_copy(corners, sizeof(corners)));
		bg.present_quad_corner[0] = x0;
		bg.present_quad_corner[1] = y0;
	}
	bg_output_gamma_set(!BGFX_HANDLE_IS_VALID(framebuffer));
	bgfx_set_dynamic_vertex_buffer(0, bg.present_quad, 0, 4);
	bgfx_set_texture(0, bg.samplers[0], back_buffer->texture, BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP);
	bgfx_set_state(BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A | BGFX_STATE_PT_TRISTRIP, 0);
	if (config_boolean("display.crt_filter") && BGFX_HANDLE_IS_VALID(bg.crt))
	{
		/* (Theseus's "Classic" preset) */
		float parameters[3][4] =
		{
			{ 0.5f, 0.4f, 0.3f, 0.3f },
			{ 0.15f, 0.2f, 1.0f, 1.05f },
			{ (float)SDL_GetTicks() / 1000.0f, (float)width, (float)height, 0.0f },
		};
		int index;

		for (index = 0; index < 3; index++)
			bgfx_set_uniform(bg.crt_parameters[index], parameters[index], 1);
		bgfx_submit(view, bg.crt, 0, BGFX_DISCARD_ALL);
		return TRUE;
	}
	bgfx_submit(view, bg.blit, 0, BGFX_DISCARD_ALL);
	return TRUE;
}

/* Return FALSE only when the owner opted out of duplicating a complete
   headset frame. Leave menus, desktop fallback and eye submission alone. */
static BOOL bg_blit(unsigned short view, int letterbox[4])
{
	struct bg_target *back_buffer = NULL;

#ifdef HALO_OPENXR
	if (bg_openxr.begun)
	{
		const char *mirror = config_string("vr.mirror_eye");
		int eye = !strcmp(mirror, "left") ? 0 : 1;
		if (!bg_openxr.failed && bg_openxr.rendered[0] && bg_openxr.rendered[1] &&
			bg_openxr.eye[0] && bg_openxr.eye[1] && !strcmp(mirror, "off"))
			return FALSE;
		if (bg_openxr.rendered[eye] && bg_openxr.eye[eye])
			back_buffer = &bg_openxr.eye[eye]->target;
	}
#endif
	if (!back_buffer)
		back_buffer = bg_target_get(&device.back_buffer);
	bg_blit_to(view, letterbox, back_buffer, (bgfx_frame_buffer_handle_t)BGFX_INVALID_HANDLE,
		(unsigned long)bg.window_width, (unsigned long)bg.window_height);
	return TRUE;
}

#ifdef HALO_OPENXR
static BOOL bg_openxr_menu_begin(int letterbox[4])
{
	struct bg_target *source, *target;
	bgfx_frame_buffer_handle_t framebuffer;

	if (!bg_openxr.begun || !bg_openxr.menu_requested || bg_openxr.failed ||
		bg_openxr.rendered[0] || bg_openxr.rendered[1] || bg.window_width <= 0 || bg.window_height <= 0 ||
		bg.view + 3 >= BG_MAXIMUM_VIEWS ||
		!BGFX_HANDLE_IS_VALID(bg.blit) || !BGFX_HANDLE_IS_VALID(bg.full_quad))
		return FALSE;
	/* Keep the native source before the acquired eye overrides back-buffer
	   lookup. The overlay consumes its batch once, on this same canvas. */
	source = bg_target_get(&device.back_buffer);
	if (!source || !xgpu_openxr_eye_begin(0))
		return FALSE;
	target = &bg_openxr.current->target;
	framebuffer = bg_framebuffer_get(target, NULL);
	xgpu_openxr_eye_end();
	bg.present_view = (unsigned short)(bg.view + 1);
	if (!bg_blit_to(bg.present_view, letterbox, source, framebuffer, target->pixel_width, target->pixel_height))
	{
		bg_openxr.failed = TRUE;
		return FALSE;
	}
	bg_openxr.menu_aspect = (float)bg.window_width / bg.window_height;
	bg_openxr.menu_rendered = TRUE;
	return TRUE;
}

static void bg_openxr_menu_mirror(void)
{
	unsigned short view = (unsigned short)(bg.present_view + 1);

	/* The static full quad avoids overwriting the menu blit's dynamic
	   letterbox vertices, and preserves desktop pointer coordinates. */
	bgfx_set_view_mode(view, BGFX_VIEW_MODE_SEQUENTIAL);
	bgfx_set_view_frame_buffer(view, (bgfx_frame_buffer_handle_t)BGFX_INVALID_HANDLE);
	bgfx_set_view_rect(view, 0, 0, (uint16_t)bg.window_width, (uint16_t)bg.window_height, 0.0f, 1.0f);
	bgfx_set_view_clear(view, BGFX_CLEAR_COLOR, 0x000000ff, 1.0f, 0);
	bgfx_set_vertex_buffer(0, bg.full_quad, 0, 4);
	bgfx_set_texture(0, bg.samplers[0], bg_openxr.eye[0]->target.texture,
		BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP);
	bgfx_set_state(BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A | BGFX_STATE_PT_TRISTRIP, 0);
	/* The eye canvas remains neutral. Brightness belongs to the monitor. */
	bg_output_gamma_set(TRUE);
	bgfx_submit(view, bg.blit, 0, BGFX_DISCARD_ALL);
}
#endif

/* ---------- the overlay (ui_overlay.c), over the picture at the window's
resolution: its vertices and atlas as ui_overlay.c makes them, its shaders
in the translators' dialect (in window pixels from the top, as Metal's
fragment coordinates are) */

/* (its inputs at locations 0 to 4, with no gap: bgfx's Vulkan renderer takes
an unused location in the container's list (bg_vulkan_container's 0xffff)
for instance data, and gives each such one a stand-in input after the
layout's own, at locations 5 on, which landed on the texture coordinates'
10 and 11 when they were there: every shape and glyph lost its texture
coordinates, and the setup screen on bgfx showed only its shapes' left
edges. The texture coordinates are bgfx's tangent and bitangent slots, as
xgpu_bgfx_overlay_draw's layout gives them) */
static const char bg_overlay_vertex_source[] =
	"layout(location = 0) in vec2 a_position;\n"
	"layout(location = 2) in vec2 a_tangent;\n"
	"layout(location = 1) in vec4 a_normal;\n"
	"layout(location = 3) in vec2 a_bitangent;\n"
	"layout(location = 4) in vec4 a_color0;\n"
	"uniform vec2 scale;\n"
	"out vec4 xT0;\n"
	"out vec4 xT1;\n"
	"out vec4 xT2;\n"
	"out vec4 xD0;\n"
	"void main()\n"
	"{\n"
	"\txT0 = vec4(a_tangent, 0.0, 0.0);\n"
	"\txT1 = a_normal;\n"
	"\txT2 = vec4(a_bitangent, 0.0, 0.0);\n"
	"\txD0 = a_color0;\n"
	"\tgl_Position = vec4(a_position * scale - vec2(1.0, -1.0), 0.0, 1.0);\n"
	"}\n";

static const char bg_overlay_fragment_source[] =
	"in vec4 xT0;\n"
	"in vec4 xT1;\n"
	"in vec4 xT2;\n"
	"in vec4 xD0;\n"
	"uniform sampler2D atlas;\n"
	"uniform sampler2DArray icons;\n"
	"uniform sampler2D picture;\n"
	"uniform sampler2D plasma;\n"
	"uniform sampler2D medals;\n"
	"uniform vec4 plasma_shift;\n"
	"uniform vec4 plasma_thread;\n"
	"uniform vec4 cutouts[4];\n"
	"uniform vec4 cellwall_parameters[3];\n"
	"layout(location = 0) out vec4 fragment_color;\n"
	UI_OVERLAY_CELLWALL_GLSL
	"void main()\n"
	"{\n"
	"\tfloat alpha;\n"
	"\tvec2 p = gl_FragCoord.xy;\n"
	"\tfor (int i = 0; i < 4; i++)\n"
	"\t\tif (p.x >= cutouts[i].x && p.y >= cutouts[i].y && p.x < cutouts[i].z && p.y < cutouts[i].w)\n"
	"\t\t\tdiscard;\n"
	/* (the cellwall: ui_overlay.c's) */
	"\tif (xT2.x < -5.5)\n"
	"\t{\n"
	"\t\tfragment_color = cellwall(xT0.xy, cellwall_parameters[0], cellwall_parameters[1], cellwall_parameters[2],\n"
	"\t\t\txD0);\n"
	"\t\treturn;\n"
	"\t}\n"
	/* (a medal: ui_overlay.c's) */
	"\tif (xT2.x < -4.5)\n"
	"\t{\n"
	"\t\tvec4 texel = texture(medals, xT0.xy);\n"
	"\t\tfragment_color = vec4(texel.rgb / max(texel.a, 0.001), texel.a) * xD0;\n"
	"\t\treturn;\n"
	"\t}\n"
	/* (the plasma: ui_overlay.c's) */
	"\tif (xT2.x < -3.5)\n"
	"\t{\n"
	"\t\tvec2 q = abs(xT1.xy) - xT1.zw + vec2(xT2.y);\n"
	"\t\tfloat d = length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - xT2.y;\n"
	"\t\tvec4 t0 = texture(plasma, xT0.xy);\n"
	"\t\tvec4 t1 = texture(plasma, xT0.xy * plasma_shift.z + plasma_shift.xy);\n"
	"\t\tfloat a0 = t0.a * dot(t0.rgb, vec3(0.3333));\n"
	"\t\tfloat a1 = t1.a * dot(t1.rgb, vec3(0.3333));\n"
	"\t\tfloat thread = pow(clamp(1.0 - abs(a0 - a1) * 3.0, 0.0, 1.0), 8.0);\n"
	"\t\tvec3 color = xD0.rgb * (0.8 + 0.6 * a0 * a1) + plasma_thread.rgb * thread * 0.18;\n"
	"\t\tfragment_color = vec4(color, xD0.a * clamp(0.5 - d, 0.0, 1.0) * (0.92 + 0.08 * thread));\n"
	"\t\treturn;\n"
	"\t}\n"
	"\tif (xT2.x < -2.5)\n"
	"\t{\n"
	"\t\tfragment_color = texture(picture, xT0.xy) * xD0;\n"
	"\t\treturn;\n"
	"\t}\n"
	"\tif (xT2.x < -1.5)\n"
	"\t{\n"
	"\t\tvec4 texel = texture(icons, vec3(xT0.xy, xT1.x));\n"
	"\t\tfragment_color = vec4(texel.rgb / max(texel.a, 0.001), texel.a) * xD0;\n"
	"\t\treturn;\n"
	"\t}\n"
	"\tif (xT0.x >= 0.0)\n"
	"\t\talpha = texture(atlas, xT0.xy).r;\n"
	"\telse\n"
	"\t{\n"
	"\t\tvec2 q = abs(xT1.xy) - xT1.zw + vec2(xT2.x);\n"
	"\t\tfloat d = length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - xT2.x;\n"
	"\t\talpha = clamp(0.5 - d, 0.0, 1.0);\n"
	"\t\tif (xT2.y > 0.0)\n"
	"\t\t\talpha *= clamp(d + xT2.y + 0.5, 0.0, 1.0);\n"
	"\t}\n"
	"\tfragment_color = vec4(xD0.rgb, xD0.a * alpha);\n"
	"}\n";

/* the overlay's textures and program let go (what bg_overlay_prepare made
before one of them failed, #1081: nothing of a half-made overlay is kept or
bound) */
static void bg_overlay_release(void)
{
	bgfx_texture_handle_t *textures[5] = { &bg.overlay_atlas, &bg.overlay_icons, &bg.overlay_picture,
		&bg.overlay_plasma, &bg.overlay_medals };
	int index;

	for (index = 0; index < 5; index++)
	{
		if (BGFX_HANDLE_IS_VALID(*textures[index]))
			bgfx_destroy_texture(*textures[index]);
		*textures[index] = (bgfx_texture_handle_t)BGFX_INVALID_HANDLE;
	}
	if (BGFX_HANDLE_IS_VALID(bg.overlay))
		bgfx_destroy_program(bg.overlay);
	bg.overlay = (bgfx_program_handle_t)BGFX_INVALID_HANDLE;
	bg.overlay_medals_ready = FALSE;
}

/* a texture of the overlay's replaced by a new one: the old one stays,
and is still what the overlay binds, when the new one cannot be made
(#1081: never an invalid handle bound) */
static BOOL bg_overlay_replace(bgfx_texture_handle_t *texture, bgfx_texture_handle_t replacement)
{
	if (!BGFX_HANDLE_IS_VALID(replacement))
		return FALSE;
	if (BGFX_HANDLE_IS_VALID(*texture))
		bgfx_destroy_texture(*texture);
	*texture = replacement;
	return TRUE;
}

static BOOL bg_overlay_prepare(int atlas_size, const unsigned char *icons, int icon_size, int icon_count)
{
	struct bg_shader *vertex, *fragment;
	static const char *const samplers[5] = { "atlas", "icons", "picture", "plasma", "medals" };
	int index;

	if (BGFX_HANDLE_IS_VALID(bg.overlay) || bg.overlay_failed)
		return !bg.overlay_failed;
	bg.overlay_failed = TRUE;
	bg.overlay_atlas = bg.overlay_icons = bg.overlay_picture = bg.overlay_plasma = bg.overlay_medals =
		(bgfx_texture_handle_t)BGFX_INVALID_HANDLE;
	/* (its uniforms before its shaders, which Vulkan's finds them by) */
	bg.overlay_uniforms[0] = bgfx_create_uniform("scale_v4", BGFX_UNIFORM_TYPE_VEC4, 1);
	bg.overlay_uniforms[1] = bgfx_create_uniform("cutouts", BGFX_UNIFORM_TYPE_VEC4, 4);
	bg.overlay_uniforms[2] = bgfx_create_uniform("plasma_shift", BGFX_UNIFORM_TYPE_VEC4, 1);
	bg.overlay_uniforms[3] = bgfx_create_uniform("plasma_thread", BGFX_UNIFORM_TYPE_VEC4, 1);
	bg.overlay_uniforms[4] = bgfx_create_uniform("cellwall_parameters", BGFX_UNIFORM_TYPE_VEC4, 3);
	for (index = 0; index < 5; index++)
		bg.overlay_samplers[index] = bgfx_create_uniform(samplers[index], BGFX_UNIFORM_TYPE_SAMPLER, 1);
	vertex = bg_shader_get(bg_overlay_vertex_source, FALSE, 0, "overlay vertex", TRUE);
	fragment = bg_shader_get(bg_overlay_fragment_source, TRUE, 0, "overlay pixel", TRUE);
	if (vertex->failed || fragment->failed)
		return FALSE;
	bg.overlay = bgfx_create_program(vertex->shader, fragment->shader, false);
	bgfx_vertex_layout_begin(&bg.overlay_layout, BGFX_RENDERER_TYPE_NOOP);
	bgfx_vertex_layout_add(&bg.overlay_layout, BGFX_ATTRIB_POSITION, 2, BGFX_ATTRIB_TYPE_FLOAT, false, false);
	/* (the texture coordinates in the tangent and bitangent slots: locations
	2 and 3, bg_overlay_vertex_source) */
	bgfx_vertex_layout_add(&bg.overlay_layout, BGFX_ATTRIB_TANGENT, 2, BGFX_ATTRIB_TYPE_FLOAT, false, false);
	bgfx_vertex_layout_add(&bg.overlay_layout, BGFX_ATTRIB_NORMAL, 4, BGFX_ATTRIB_TYPE_FLOAT, false, false);
	bgfx_vertex_layout_add(&bg.overlay_layout, BGFX_ATTRIB_BITANGENT, 2, BGFX_ATTRIB_TYPE_FLOAT, false, false);
	bgfx_vertex_layout_add(&bg.overlay_layout, BGFX_ATTRIB_COLOR0, 4, BGFX_ATTRIB_TYPE_UINT8, true, false);
	bgfx_vertex_layout_end(&bg.overlay_layout);
	bg.overlay_atlas = bgfx_create_texture_2d((uint16_t)atlas_size, (uint16_t)atlas_size, false, 1,
		BGFX_TEXTURE_FORMAT_R8, BGFX_TEXTURE_NONE, NULL, 0);
	/* (the icons, a layer each, premultiplied, with smaller levels for
	small prompts) */
	bg.overlay_icons = bgfx_create_texture_2d((uint16_t)icon_size, (uint16_t)icon_size, true, (uint16_t)icon_count,
		BGFX_TEXTURE_FORMAT_RGBA8, BGFX_TEXTURE_NONE, NULL, 0);
	if (!BGFX_HANDLE_IS_VALID(bg.overlay) || !BGFX_HANDLE_IS_VALID(bg.overlay_atlas) ||
		!BGFX_HANDLE_IS_VALID(bg.overlay_icons))
	{
		platform_log("bgfx: the overlay's textures cannot be made, so it is not drawn");
		bg_overlay_release();
		return FALSE;
	}
	for (index = 0; index < icon_count && icons; index++)
	{
		unsigned long width = (unsigned long)icon_size, height = (unsigned long)icon_size;
		unsigned char *level = malloc(width * height * 4);
		int mip = 0;

		if (!level)
			break;
		memcpy(level, icons + (size_t)index * icon_size * icon_size * 4, width * height * 4);
		for (;;)
		{
			unsigned char *next;

			bgfx_update_texture_2d(bg.overlay_icons, (uint16_t)index, (uint8_t)mip, 0, 0, (uint16_t)width,
				(uint16_t)height, bgfx_copy(level, (uint32_t)(width * height * 4)), UINT16_MAX);
			if (width == 1 && height == 1)
				break;
			next = malloc((width > 1 ? width / 2 : 1) * (height > 1 ? height / 2 : 1) * 4);
			if (!next)
				break;
			bg_downsample(level, width, height, next);
			free(level);
			level = next;
			width = width > 1 ? width / 2 : 1;
			height = height > 1 ? height / 2 : 1;
			mip++;
		}
		free(level);
	}
	{
		static const unsigned char zero[4] = { 0, 0, 0, 0 };

		bg.overlay_picture = bgfx_create_texture_2d(1, 1, false, 1, BGFX_TEXTURE_FORMAT_RGBA8, BGFX_TEXTURE_NONE,
			bgfx_copy(zero, 4), 0);
		bg.overlay_plasma = bgfx_create_texture_2d(1, 1, false, 1, BGFX_TEXTURE_FORMAT_RGBA8, BGFX_TEXTURE_NONE,
			bgfx_copy(zero, 4), 0);
		bg.overlay_medals = bgfx_create_texture_2d(1, 1, false, 1, BGFX_TEXTURE_FORMAT_RGBA8, BGFX_TEXTURE_NONE,
			bgfx_copy(zero, 4), 0);
		/* (every texture the overlay binds, or none of it: the stand-ins too) */
		if (!BGFX_HANDLE_IS_VALID(bg.overlay_picture) || !BGFX_HANDLE_IS_VALID(bg.overlay_plasma) ||
			!BGFX_HANDLE_IS_VALID(bg.overlay_medals))
		{
			platform_log("bgfx: the overlay's textures cannot be made, so it is not drawn");
			bg_overlay_release();
			return FALSE;
		}
	}
	bg.overlay_failed = FALSE;
	return TRUE;
}

int xgpu_bgfx_overlay_draw(const void *vertices, int count, int vertex_bytes, const unsigned char *atlas, int atlas_size,
	int dirty_top, int dirty_bottom, const unsigned char *icons, int icon_size, int icon_count,
	const unsigned char *picture, int picture_width, int picture_height, int picture_serial,
	const unsigned char *plasma, int plasma_width, int plasma_height, int plasma_serial, const float plasma_shift[8],
	const float cellwall[12], const unsigned char *medals, int medals_width, int medals_height, int medals_serial,
	const float cutouts[4][4], int window_width, int window_height)
{
	bgfx_transient_vertex_buffer_t buffer;
	float scale[4];
#ifdef HALO_OPENXR
	float menu_cutouts[4][4];
	int index;
#endif

	if (!bg.ready || !count || !atlas || !bg_overlay_prepare(atlas_size, icons, icon_size, icon_count) ||
		vertex_bytes != (int)bg.overlay_layout.stride ||
		bgfx_get_avail_transient_vertex_buffer((uint32_t)count, &bg.overlay_layout) < (uint32_t)count)
		return bg.overlay_medals_ready && bg.overlay_medals_serial == medals_serial;
	if (dirty_bottom > dirty_top)
		bgfx_update_texture_2d(bg.overlay_atlas, 0, 0, 0, (uint16_t)dirty_top, (uint16_t)atlas_size,
			(uint16_t)(dirty_bottom - dirty_top),
			bgfx_copy(atlas + (size_t)dirty_top * atlas_size, (uint32_t)((dirty_bottom - dirty_top) * atlas_size)),
			UINT16_MAX);
	if (picture && picture_serial != bg.overlay_picture_serial)
	{
		bg_overlay_replace(&bg.overlay_picture, bgfx_create_texture_2d((uint16_t)picture_width,
			(uint16_t)picture_height, false, 1, BGFX_TEXTURE_FORMAT_RGBA8, BGFX_TEXTURE_NONE,
			bgfx_copy(picture, (uint32_t)(picture_width * picture_height * 4)), 0));
		bg.overlay_picture_serial = picture_serial;
	}
	/* (the plasma's noise map, while a plasma is drawn: the Guide's) */
	if (plasma && plasma_serial != bg.overlay_plasma_serial)
	{
		bg_overlay_replace(&bg.overlay_plasma, bgfx_create_texture_2d((uint16_t)plasma_width,
			(uint16_t)plasma_height, false, 1, BGFX_TEXTURE_FORMAT_RGBA8, BGFX_TEXTURE_NONE,
			bgfx_copy(plasma, (uint32_t)(plasma_width * plasma_height * 4)), 0));
		bg.overlay_plasma_serial = plasma_serial;
	}
	/* (the medals' atlas, once a medal is drawn, and again when the mods'
	icons in it change: with smaller levels, as the icons have) */
	if (medals && (!bg.overlay_medals_ready || bg.overlay_medals_serial != medals_serial) && medals_width > 0 &&
		medals_height > 0)
	{
		unsigned long width = (unsigned long)medals_width, height = (unsigned long)medals_height;
		unsigned char *level = malloc(width * height * 4);
		int mip = 0;

		/* Keep the current handle and let the overlay retry its new serial
		if either the scratch allocation or texture creation fails. */
		if (level && !bg_overlay_replace(&bg.overlay_medals, bgfx_create_texture_2d((uint16_t)medals_width,
			(uint16_t)medals_height, true, 1, BGFX_TEXTURE_FORMAT_RGBA8, BGFX_TEXTURE_NONE, NULL, 0)))
		{
			platform_log("bgfx: could not replace the medals' atlas");
			free(level);
			level = NULL;
		}
		if (level)
		{
			memcpy(level, medals, width * height * 4);
			bg.overlay_medals_ready = TRUE;
			bg.overlay_medals_serial = medals_serial;
		}
		while (level)
		{
			bgfx_update_texture_2d(bg.overlay_medals, 0, (uint8_t)mip, 0, 0, (uint16_t)width, (uint16_t)height,
				bgfx_copy(level, (uint32_t)(width * height * 4)), UINT16_MAX);
			if (width == 1 && height == 1)
				break;
			/* bgfx_copy owns the submitted bytes. The next level's output
			never passes the source pixels read by bg_downsample. */
			bg_downsample(level, width, height, level);
			width = width > 1 ? width / 2 : 1;
			height = height > 1 ? height / 2 : 1;
			mip++;
		}
		free(level);
	}
	bgfx_alloc_transient_vertex_buffer(&buffer, (uint32_t)count, &bg.overlay_layout);
	memcpy(buffer.data, vertices, (size_t)count * (size_t)vertex_bytes);
	scale[0] = 2.0f / (float)window_width;
	scale[1] = -2.0f / (float)window_height;
	scale[2] = scale[3] = 0.0f;
	bgfx_set_uniform(bg.overlay_uniforms[0], scale, 1);
#ifdef HALO_OPENXR
	if (bg_openxr.menu_rendered)
	{
		/* Vertices and mouse layout remain desktop pixels. Fragment cutouts
		   use the acquired image's physical pixels instead. */
		float sx = (float)bg_openxr.eye[0]->target.pixel_width / window_width;
		float sy = (float)bg_openxr.eye[0]->target.pixel_height / window_height;

		for (index = 0; index < 4; index++)
		{
			menu_cutouts[index][0] = cutouts[index][0] * sx;
			menu_cutouts[index][1] = cutouts[index][1] * sy;
			menu_cutouts[index][2] = cutouts[index][2] * sx;
			menu_cutouts[index][3] = cutouts[index][3] * sy;
		}
		cutouts = menu_cutouts;
	}
#endif
	bgfx_set_uniform(bg.overlay_uniforms[1], cutouts, 4);
	bgfx_set_uniform(bg.overlay_uniforms[2], plasma_shift, 1);
	bgfx_set_uniform(bg.overlay_uniforms[3], plasma_shift + 4, 1);
	bgfx_set_uniform(bg.overlay_uniforms[4], cellwall, 3);
	bgfx_set_texture(0, bg.overlay_samplers[0], bg.overlay_atlas, BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP);
	bgfx_set_texture(1, bg.overlay_samplers[1], bg.overlay_icons, BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP);
	bgfx_set_texture(2, bg.overlay_samplers[2], bg.overlay_picture, BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP);
	bgfx_set_texture(3, bg.overlay_samplers[3], bg.overlay_plasma, BGFX_SAMPLER_NONE);
	bgfx_set_texture(4, bg.overlay_samplers[4], bg.overlay_medals, BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP);
	bgfx_set_transient_vertex_buffer(0, &buffer, 0, (uint32_t)count);
	bgfx_set_state(BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A | BGFX_STATE_BLEND_FUNC_SEPARATE(BGFX_STATE_BLEND_SRC_ALPHA,
		BGFX_STATE_BLEND_INV_SRC_ALPHA, BGFX_STATE_BLEND_ONE, BGFX_STATE_BLEND_INV_SRC_ALPHA), 0);
	bgfx_submit(bg.present_view, bg.overlay, 0, BGFX_DISCARD_ALL);
	return bg.overlay_medals_ready && bg.overlay_medals_serial == medals_serial;
}

static void bg_callback_screen_shot(bgfx_callback_interface_t *self, const char *path, uint32_t width,
	uint32_t height, uint32_t pitch, bgfx_texture_format_t format, const void *data, uint32_t size, bool flip);

/* ---------- a Vulkan start that did not get going

bgfx's Vulkan is started with a note in the save root
(bgfx-vulkan.starting) that the game's first frames out after its first map
loads remove (bg_frame_out): the main menu's, or the map's a command line
starts on. The setup screen's frames never count, so a start that closes
loading that first map still leaves it. A note still there at the next start
says the last one closed, crashed or hung before them: a driver that refused a pipeline, a GPU fault, a swap chain
that never presented (game issue #1046, AMD's drivers and RADV). That start
draws with OpenGL, and the player is asked whether to stay on OpenGL for
good (platform_offer_opengl): display.renderer changes only on a yes, and a
no asks again the next time Vulkan does not get going.
HALO_BGFX_START_NOTE=off leaves the note out (a test of the renderer that
quits early). */
#include <limits.h>
#define BG_START_FRAMES 60
#define BG_START_SECONDS 5.0
static BOOL bg_start_noted;

const char *platform_save_root(void);
void platform_offer_opengl(void);

static BOOL bg_start_note_wanted(void)
{
	const char *setting = getenv("HALO_BGFX_START_NOTE");

	return !(setting && strcmp(setting, "off") == 0);
}

static void bg_start_note_path(char *path, size_t size)
{
	snprintf(path, size, "%s/bgfx-vulkan.starting", platform_save_root());
}

/* whether the last Vulkan start left its note (which is taken away: the
next start tries Vulkan again if the player asks for it) */
static BOOL bg_last_start_failed(void)
{
	char path[1024];
	FILE *file;

	bg_start_note_path(path, sizeof(path));
	if ((file = fopen(path, "rb")) == NULL)
		return FALSE;
	fclose(file);
	remove(path);
	return TRUE;
}

static void bg_start_note(void)
{
	char path[1024];
	FILE *file;

	bg_start_note_path(path, sizeof(path));
	if ((file = fopen(path, "wb")) != NULL)
	{
		fputs("bgfx's Vulkan renderer is starting; the game's first frames remove this file.\n"
			"Found at a start, it means the last start closed before them, and that start draws with OpenGL.\n", file);
		bg_start_noted = fclose(file) == 0;
	}
}

/* a steady stretch: frames in a row since a swap chain was last made, and
when the stretch began. Steady takes BG_START_FRAMES of them over at least
BG_START_SECONDS, so that a loop coming back every second or two never
counts as steady (bg_steady). Two stretches: the game since
its first map loaded, and the setup
screen's while its window is shown (xgpu_bgfx_launcher_frame) */
struct bg_steady_stretch
{
	unsigned long frames;
	double since;
};

static struct bg_steady_stretch bg_steady_map, bg_steady_setup;

static double bg_seconds_now(void)
{
	return (double)SDL_GetTicks() / 1000.0;
}

static void bg_steady_frame(struct bg_steady_stretch *stretch)
{
	if (!stretch->frames)
		stretch->since = bg_seconds_now();
	if (stretch->frames < ULONG_MAX)
		stretch->frames++;
}

static BOOL bg_steady(const struct bg_steady_stretch *stretch)
{
	return stretch->frames >= BG_START_FRAMES && bg_seconds_now() - stretch->since >= BG_START_SECONDS;
}

static void bg_steady_reset(void)
{
	bg_steady_map.frames = bg_steady_setup.frames = 0;
}

void xgpu_bgfx_start_note_clear(void)
{
	char path[1024];

	if (!bg_start_noted || !bg_start_note_wanted())
		return;
	bg_start_note_path(path, sizeof(path));
	if (remove(path) == 0)
		bg_start_noted = FALSE;
}

static void bg_frame_out(void)
{
	if (!bg_start_noted || !bg_map_seen)
		return;
	bg_steady_frame(&bg_steady_map);
	if (bg_steady(&bg_steady_map))
		xgpu_bgfx_start_note_clear();
}

/* ChupathingyCE #2323: closing an unused or blank setup window is
   insufficient evidence of a successful Vulkan start. */
void xgpu_bgfx_setup_closing(int used)
{
	if (used && bg_steady(&bg_steady_setup))
		xgpu_bgfx_start_note_clear();
}

/* the setup launcher's frame (launcher.c), before the game draws: bgfx
started (once; the device's start then finds it so), the window cleared to
color (0xRRGGBBAA) and the overlay's quads over it, in the picture's place
(x and y its lower left corner, as OpenGL's), and the window saved to
screenshot (a .bmp's path, or NULL). FALSE if bgfx does not start */
BOOL xgpu_bgfx_launcher_frame(unsigned int color, int x, int y, int width, int height, const char *screenshot)
{
	if (!bg.ready && !bg_initialize())
		return FALSE;
	bg_window_update();
	/* (counted while the window is shown: frames a hidden, minimized or
	covered window takes were never seen) */
	if (SDL_GetWindowFlags(bg.window) & (SDL_WINDOW_HIDDEN | SDL_WINDOW_MINIMIZED | SDL_WINDOW_OCCLUDED))
		bg_steady_setup.frames = 0;
	else
		bg_steady_frame(&bg_steady_setup);
	bgfx_set_view_frame_buffer(0, (bgfx_frame_buffer_handle_t)BGFX_INVALID_HANDLE);
	bgfx_set_view_rect(0, 0, 0, (uint16_t)bg.window_width, (uint16_t)bg.window_height, 0.0f, 1.0f);
	bgfx_set_view_clear(0, BGFX_CLEAR_COLOR, color, 1.0f, 0);
	bgfx_touch(0);
	bg.present_view = 0;
#ifdef HALO_GAME_BROWSER
	ui_overlay_present(x, y, width, height, bg.window_width, bg.window_height);
#endif
	if (screenshot && *screenshot)
		bgfx_request_screen_shot((bgfx_frame_buffer_handle_t)BGFX_INVALID_HANDLE, screenshot);
	bgfx_frame(BGFX_FRAME_NONE);
	/* (the game's first frame starts its views as bg_present leaves them) */
	bgfx_set_view_clear(0, BGFX_CLEAR_NONE, 0, 1.0f, 0);
	return TRUE;
}

#ifdef __APPLE__
/* Metal's compiles (the bgfx patch, tools/bgfx-patches) */
struct bgfx_mtl_stats_t
{
	uint32_t libraries, pipelines;
	double library_seconds, pipeline_seconds;
};
extern struct bgfx_mtl_stats_t bgfx_mtl_stats;
#endif

/* the GPU bgfx draws with, as its renderer names it (the bgfx patch,
tools/bgfx-patches) */
extern char bgfx_gpu_name[256];
/* whether bgfx's Vulkan renderer times each frame on the GPU (the bgfx patch
0004): only for debug.gpu_stats, which logs it. NVIDIA's driver crashed in
the frame's first timestamp on Windows (game issue #939), and nothing else
reads it */
extern int bgfx_vk_gpu_timer;
#ifndef __APPLE__
extern int bgfx_vk_host_timing;
static double bg_present_log_seconds;
#endif

/* this frame's shader and vertex work, for debug.gpu_stats's slow frames
(D3DDevice_Present, after the frame); the next frame's starts */
static void bg_frame_account(char *text, size_t size)
{
	snprintf(text, size, "; bgfx: %lu shaders translated %.1f ms, %lu from disk %.1f ms, %lu programs, "
		"Metal %u libraries %.1f ms, %u pipelines %.1f ms; vertices converted %.1f ms",
		bg.account.translated, bg.account.translate_seconds * 1000.0, bg.account.loaded,
		bg.account.load_seconds * 1000.0, bg.account.programs, bg.account.libraries,
		bg.account.library_seconds * 1000.0, bg.account.pipelines, bg.account.pipeline_seconds * 1000.0,
		bg.account.vertex_seconds * 1000.0);
	memset(&bg.account, 0, sizeof(bg.account));
}

/* with vsync off, whether this frame goes to the window. On Metal a
window's picture waits for the display (Metal hands out the next one only
once the display has taken one, about 3 behind), so frames faster than the
display draw the game but go to the window only as often as the display
shows them, leaving the game to run faster as the OpenGL path does. Vulkan
(when a non-blocking present mode is available) and Direct3D 11
show a frame without waiting, so there every frame goes to the window, as
OpenGL's do: held to the display's rate, a frame that came a little early
was left out, and a frame limit at the refresh rate (display.max_fps 144 at
144 Hz) showed a frame twice a few times a second. A swap chain that waits
all the same (neither mode: bgfx falls back to the display's pace) is
noticed by its presents (bg_window_presented) and paced as Metal's.

Only presents that wait for the display count: each held half a frame of
the display or more and came a display's frame after the one before (within
a tenth), 30 in a row. A loading screen's frames, or a busy GPU's, take long
too but come at no such beat: once they made every later frame wait for the
display, on a computer whose window never did (#1367's log: V-Sync off,
no frame limit, and bgfx at the display's rate where OpenGL ran free). A
paced window is looked at again when a setting changes and every
BG_WINDOW_RECHECK seconds, but on the Mac, whose Metal always waits. */
static double bg_window_next, bg_window_last_end;
static BOOL bg_window_paced
#ifdef __APPLE__
	= TRUE
#endif
	;
/* presents in a row that waited for the display (bg_window_presented) */
static int bg_window_waits;
#define BG_WINDOW_WAITS_TO_PACE 30
#ifndef __APPLE__
#define BG_WINDOW_RECHECK 30.0
/* when the window was paced, and config_changes() then */
static double bg_window_paced_at;
static unsigned long bg_window_paced_changes;
#endif

/* the display's frame interval, in seconds: the refresh rate every
renderer's pacing reads (sdl_platform.c's, read again after a display
event or a second), so that a window moved to another display or a new
display mode is paced to it */
static double bg_display_interval(void)
{
	float refresh = platform_refresh_rate();

	return refresh > 0.0f ? 1.0 / refresh : 1.0 / 60.0;
}

static BOOL bg_window_due(void)
{
	double now, next = bg_window_next, interval;

	if (bg.reset_flags & BGFX_RESET_VSYNC)
		return TRUE;
	interval = bg_display_interval();
	if (!bg_window_paced)
		return TRUE;
	now = stats_seconds();
#ifndef __APPLE__
	if (config_changes() != bg_window_paced_changes || now - bg_window_paced_at >= BG_WINDOW_RECHECK)
	{
		/* (every frame to the window again, until its presents say) */
		bg_window_paced = FALSE;
		bg_window_waits = 0;
		bg_window_last_end = 0.0;
		return TRUE;
	}
#endif
	/* (a frame a little early goes too, rather than one left out and the one
	before shown twice: with display.max_fps at the refresh rate, 60 at 60
	Hz, the Mac's Metal showed 56 a second; its present waits the rest) */
	if (now < next - interval * 0.25)
		return FALSE;
	/* (a frame more than an interval late starts the count again) */
	bg_window_next = now - next > interval ? now + interval : next + interval;
	return TRUE;
}

/* after a frame went to the window: when it waited for the display, the
next goes an interval after the display took one (the display's own
timing, which the count above drifts from); unpaced, a swap chain whose
presents keep waiting for the display, at its beat, is paced from then on */
static void bg_window_presented(double start, double end)
{
	double interval, since;

	if (bg.reset_flags & BGFX_RESET_VSYNC)
		return;
	interval = bg_display_interval();
	since = bg_window_last_end > 0.0 ? end - bg_window_last_end : 0.0;
	bg_window_last_end = end;
	if (!bg_window_paced)
	{
		BOOL waited = end - start > interval * 0.5 && since > interval * 0.9 && since < interval * 1.1;

		bg_window_waits = waited ? bg_window_waits + 1 : 0;
		if (bg_window_waits >= BG_WINDOW_WAITS_TO_PACE)
		{
			platform_log("bgfx: the window waits for the display with V-Sync off (%d presents in a row, each "
				"%.1f ms apart at %.2f Hz), so frames go to it at the display's rate", bg_window_waits,
				since * 1000.0, 1.0 / interval);
			bg_window_paced = TRUE;
			bg_window_next = end + interval;
#ifndef __APPLE__
			bg_window_paced_at = end;
			bg_window_paced_changes = config_changes();
#endif
		}
		return;
	}
	if (end - start > interval * 0.25)
		bg_window_next = end + interval;
}

/* whether the window can't be seen (bg_present's pacing): SDL's flags, and
on macOS the window's occlusion as bgfx's Metal reads it, which SDL does
not always report */
/* (a renderer measurement: debug.frame_times is set, so a covered window's
frames are not paced to the display, as the OpenGL path's are not) */
static BOOL bg_measuring(void)
{
	static int measuring = -1;

	if (measuring < 0)
		measuring = *config_string("debug.frame_times") != 0 || *config_string("debug.frame_log") != 0;
	return measuring != 0;
}

static BOOL bg_window_hidden(void)
{
#ifdef __APPLE__
	int macos_window_occluded(void *window);

	if (macos_window_occluded(SDL_GetPointerProperty(SDL_GetWindowProperties(bg.window),
		SDL_PROP_WINDOW_COCOA_WINDOW_POINTER, NULL)))
		return TRUE;
#endif
	return (SDL_GetWindowFlags(bg.window) & (SDL_WINDOW_OCCLUDED | SDL_WINDOW_MINIMIZED | SDL_WINDOW_HIDDEN)) != 0;
}

#ifdef HALO_CAPTURE
/* (the path bgfx is asked for a player's screenshot by, which its callback
knows as no file's) */
static const char bg_shot_path[] = "capture:screenshot";

/* a player's screenshot: the window as this frame shows it, the overlay's
screens, DELTA and the toasts on the picture, asked of bgfx (letterbox: the
picture's part of the window, from its top left, never empty: bg_present
keeps the ask until a frame has one) */
static void bg_shot_start(const int letterbox[4])
{
	memcpy(bg.shot_crop, letterbox, sizeof(bg.shot_crop));
	bgfx_request_screen_shot((bgfx_frame_buffer_handle_t)BGFX_INVALID_HANDLE, bg_shot_path);
	bg.shot_pending = TRUE;
	bg.shot_frames = 0;
}

/* bgfx's screenshot of the window (bg_callback_screen_shot, as bgfx_frame
draws): the picture's part copied out, its rows from the top */
static void bg_shot_taken(uint32_t width, uint32_t height, uint32_t pitch, bgfx_texture_format_t format,
	const void *data, bool flip)
{
	long x = bg.shot_crop[0], y = bg.shot_crop[1], crop_width = bg.shot_crop[2], crop_height = bg.shot_crop[3];
	long row;
	unsigned char *pixels;

	if (!bg.shot_pending || bg.shot_pixels)
		return;
	if (format != BGFX_TEXTURE_FORMAT_BGRA8 && format != BGFX_TEXTURE_FORMAT_RGBA8)
	{
		platform_log("screenshot: the window's format (%d) is not one a screenshot can be made of", (int)format);
		return;
	}
	/* (the window may have changed size since the ask) */
	if (x < 0 || y < 0 || x + crop_width > (long)width || y + crop_height > (long)height)
	{
		x = y = 0;
		crop_width = (long)width;
		crop_height = (long)height;
	}
	pixels = malloc((size_t)crop_width * (size_t)crop_height * 4);
	if (!pixels)
		return;
	for (row = 0; row < crop_height; row++)
	{
		long source = flip ? (long)height - 1 - (y + row) : y + row;

		memcpy(pixels + row * crop_width * 4, (const unsigned char *)data + source * (long)pitch + x * 4,
			(size_t)crop_width * 4);
	}
	bg.shot_pixels = pixels;
	bg.shot_width = crop_width;
	bg.shot_height = crop_height;
	bg.shot_bgra = format == BGFX_TEXTURE_FORMAT_BGRA8;
}

#endif
#ifdef HALO_CAPTURE
/* a clip's frame, when one is due and a buffer is free (0 free, 1 being
read, 2 lent) */
static void bg_clip_start(void)
{
	struct bg_target *back_buffer = bg_target_get(&device.back_buffer);
	long width, height;
	double time;
	int index;

	for (index = 0; index < 3; index++)
	{
		if (bg.clip[index].state == 2 && __atomic_load_n(&bg.clip[index].released, __ATOMIC_ACQUIRE))
			bg.clip[index].state = 0;
	}
	if (!back_buffer || !capture_clip_frame_due((long)back_buffer->pixel_width, (long)back_buffer->pixel_height,
		&width, &height, &time))
	{
		return;
	}
	for (index = 0; index < 3 && bg.clip[index].state; index++)
		;
	if (index == 3)
		return;
	if (!BGFX_HANDLE_IS_VALID(bg.clip[index].texture) || bg.clip[index].width != back_buffer->pixel_width ||
		bg.clip[index].height != back_buffer->pixel_height)
	{
		if (BGFX_HANDLE_IS_VALID(bg.clip[index].texture))
			bgfx_destroy_texture(bg.clip[index].texture);
		bg.clip[index].width = back_buffer->pixel_width;
		bg.clip[index].height = back_buffer->pixel_height;
		bg.clip[index].texture = bgfx_create_texture_2d((uint16_t)bg.clip[index].width,
			(uint16_t)bg.clip[index].height, false, 1, BGFX_TEXTURE_FORMAT_BGRA8,
			BGFX_TEXTURE_BLIT_DST | BGFX_TEXTURE_READ_BACK, NULL, 0);
		free(bg.clip[index].pixels);
		bg.clip[index].pixels = malloc(bg.clip[index].width * bg.clip[index].height * 4);
	}
	if (!bg.clip[index].pixels || !BGFX_HANDLE_IS_VALID(bg.clip[index].texture))
		return;
	bg_blit_2d(bg.present_view, bg.clip[index].texture, 0, back_buffer->texture, (uint16_t)bg.clip[index].width,
		(uint16_t)bg.clip[index].height);
	bg.clip[index].ready = bg_read_texture(bg.clip[index].texture, bg.clip[index].pixels);
	bg.clip[index].time = time;
	bg.clip[index].state = 1;
}

/* the frames bgfx has filled, oldest first, lent to the encoder */
static void bg_clip_finish(uint32_t frame_number)
{
	for (;;)
	{
		int index, oldest = -1;

		for (index = 0; index < 3; index++)
		{
			if (bg.clip[index].state == 1 && (oldest < 0 || bg.clip[index].time < bg.clip[oldest].time))
				oldest = index;
		}
		if (oldest < 0 || frame_number < bg.clip[oldest].ready)
			return;
		bg.clip[oldest].state = capture_clip_frame_lend(bg.clip[oldest].pixels, (long)bg.clip[oldest].width,
			(long)bg.clip[oldest].height, (long)bg.clip[oldest].width * 4, TRUE, bg.clip[oldest].time,
			&bg.clip[oldest].released) ? 2 : 0;
	}
}

#endif

#ifdef _WIN64
#include "h2_view.inl"
#endif

static BOOL bg_capture_frame(struct bg_target *back_buffer)
{
	bgfx_texture_handle_t source = back_buffer->texture;
	bgfx_frame_buffer_handle_t conversion = BGFX_INVALID_HANDLE;
	if (bg.capture_pending || bg.view + 1 >= BG_MAXIMUM_VIEWS || !back_buffer->pixel_width || !back_buffer->pixel_height ||
		back_buffer->pixel_width > UINT16_MAX || back_buffer->pixel_height > UINT16_MAX ||
		back_buffer->pixel_height > UINT32_MAX / (4 * back_buffer->pixel_width))
		return FALSE;

	if (!bg.capture_pixels || !BGFX_HANDLE_IS_VALID(bg.capture) || bg.capture_width != back_buffer->pixel_width ||
		bg.capture_height != back_buffer->pixel_height)
	{
		if (BGFX_HANDLE_IS_VALID(bg.capture))
			bgfx_destroy_texture(bg.capture);
		bg.capture_width = back_buffer->pixel_width;
		bg.capture_height = back_buffer->pixel_height;
		bg.capture = bgfx_create_texture_2d((uint16_t)bg.capture_width, (uint16_t)bg.capture_height, false, 1,
			BGFX_TEXTURE_FORMAT_BGRA8, BGFX_TEXTURE_BLIT_DST | BGFX_TEXTURE_READ_BACK, NULL, 0);
		free(bg.capture_pixels);
		bg.capture_pixels = malloc(bg.capture_width * bg.capture_height * 4);
	}
	if (!bg.capture_pixels || !BGFX_HANDLE_IS_VALID(bg.capture))
		return FALSE;
	/* The pinned backend cannot blit a floating-point scene straight
	   into a BGRA8 readback. Resolve it with the existing copy pass. */
	if (back_buffer->format != BGFX_TEXTURE_FORMAT_BGRA8)
	{
		if (bg.view + 3 >= BG_MAXIMUM_VIEWS)
			return FALSE;
		source = bgfx_create_texture_2d((uint16_t)bg.capture_width, (uint16_t)bg.capture_height, false, 1,
			BGFX_TEXTURE_FORMAT_BGRA8, BGFX_TEXTURE_RT, NULL, 0);
		if (!BGFX_HANDLE_IS_VALID(source))
			return FALSE;
		conversion = bgfx_create_frame_buffer_from_handles(1, &source, false);
		if (!bg_composite_copy(conversion, bg.capture_width, bg.capture_height, back_buffer->texture, NULL))
		{
			if (BGFX_HANDLE_IS_VALID(conversion))
				bgfx_destroy_frame_buffer(conversion);
			bgfx_destroy_texture(source);
			return FALSE;
		}
	}
	bg_blit_2d((bgfx_view_id_t)(bg.view + 1), bg.capture, 0, source, (uint16_t)bg.capture_width, (uint16_t)bg.capture_height);
	bg.capture_ready = bg_read_texture(bg.capture, bg.capture_pixels);
	if (BGFX_HANDLE_IS_VALID(conversion))
	{
		bgfx_destroy_frame_buffer(conversion);
		bgfx_destroy_texture(source);
	}
	if (bg.capture_ready == UINT32_MAX)
		return FALSE;
	bg.capture_pending = TRUE;
	return TRUE;
}

static void bg_present(void)
{
	double frame_start, frame_end;
#ifndef __APPLE__
	double present_entry = bgfx_vk_host_timing && bg_vulkan ? stats_seconds() : 0.0;
	double swap_start, swap_end;
#endif
	uint32_t frame_number;
	BOOL window;
	int letterbox[4] = { 0, 0, 0, 0 };
#ifdef HALO_OPENXR
	struct vr_openxr_frame idle_frame;
	BOOL menu;

	/* Pump session events for callers outside the stereo game renderer too. */
	if (!bg_openxr.begun)
		xgpu_openxr_frame_begin(&idle_frame, FALSE);
#endif
#ifdef HALO_SHADER_PREP
	if (bg.pipeline_warm_views && bg.pipeline_warm_frame != bg.frame)
	{
		unsigned int i;
		for (i = 0; i < 16; i++)
			if (bg.pipeline_warm_views & (1u << i)) bgfx_reset_view((bgfx_view_id_t)(BG_PIPELINE_VIEW + i));
		bg.pipeline_warm_views = 0;
	}
#endif

	bg_warm();
#if defined(HALO_HALO2) && !defined(HALO_GLES) && defined(HALO_SHADER_PREP)
	bg_h2_pipelines_frame();
#endif
#ifdef _WIN64
	bg_h2_view();
#endif
	if (periodic_screenshot_due())
	{
		char path[512];

		/* the game's frame, as the OpenGL path's (frameNNNNN.bmp: copied from
		the back buffer and read back once the GPU has it), or with
		debug.screenshot_window the window as shown (windowNNNNN.bmp) */
		struct bg_target *back_buffer = bg_target_get(&device.back_buffer);

		if (config_boolean("debug.screenshot_window") || !back_buffer || bg.capture_pending)
		{
			snprintf(path, sizeof(path), "%s/window%05lu.bmp", config_string("debug.screenshot_directory"), device.frame);
			bgfx_request_screen_shot((bgfx_frame_buffer_handle_t)BGFX_INVALID_HANDLE, path);
		}
		else if (bg_capture_frame(back_buffer))
		{
			snprintf(bg.capture_path, sizeof(bg.capture_path), "%s/frame%05lu.bmp",
				config_string("debug.screenshot_directory"), device.frame);
		}
	}
#if defined(HALO_HALO2) && !defined(HALO_GLES)
	/* One in-memory still for the returning Halo 3 front end. A pending
	   screenshot owns the buffer until the GPU finishes its readback. */
	{
		int h3_front_frame_wanted(void);
		if (!bg.capture_pending && h3_front_frame_wanted())
		{
			struct bg_target *target = bg_target_get(&device.back_buffer);
			if (target && bg_capture_frame(target))
				bg.capture_for_menu = TRUE;
		}
	}
#endif
	bg.present_view = (unsigned short)(bg.view + 1);
	window = bg_window_due();
#ifdef HALO_OPENXR
	menu = bg_openxr_menu_begin(letterbox);
	if (window && !menu)
		window = bg_blit(bg.present_view, letterbox);
#else
	if (window)
		bg_blit(bg.present_view, letterbox);
#endif
#ifdef HALO_GAME_BROWSER
	if (window
#ifdef HALO_OPENXR
		|| menu
#endif
		)
	{
		/* the overlay's screens, over the picture at the window's resolution
		(ui_overlay.c; its y from the window's bottom, as OpenGL's) */
		ui_overlay_present(letterbox[0], bg.window_height - (letterbox[1] + letterbox[3]), letterbox[2], letterbox[3],
			bg.window_width, bg.window_height);
	}
#endif
#ifdef HALO_OPENXR
	if (menu && window)
		bg_openxr_menu_mirror();
#endif
	/* (debug.test_input's shot too, as the window: xinput_sdl.c) */
	if (test_screenshot_requested && *config_string("debug.screenshot_directory"))
	{
		char path[512];

		test_screenshot_requested = FALSE;
		snprintf(path, sizeof(path), "%s/window%05lu.bmp", config_string("debug.screenshot_directory"), device.frame);
		bgfx_request_screen_shot((bgfx_frame_buffer_handle_t)BGFX_INVALID_HANDLE, path);
	}
#ifdef HALO_CAPTURE
	/* (a player's screenshot: the window as shown, so only a frame that
	goes to it with a picture, which bg_blit leaves out of a minimized
	window's; the ask waits for one that does) */
	if (window && letterbox[2] > 0 && letterbox[3] > 0 && !bg.shot_pending && capture_screenshot_take())
		bg_shot_start(letterbox);
	bg_clip_start();
#endif
	frame_start = stats_seconds();
	{
#ifdef __APPLE__
		struct bgfx_mtl_stats_t before = bgfx_mtl_stats;
#endif

		bg_geometry_flush();
		frame_number = bgfx_frame(BGFX_FRAME_NONE);
#if defined(HALO_HALO2) && !defined(HALO_GLES)
		bg_h3_frame_number(frame_number);
#endif
#if defined(_WIN32) && defined(HALO_64BIT) && !defined(HALO_SERVER)
		bg_pathtrace.texture_pending = FALSE;
#endif
#ifdef HALO_OPENXR
		bg_openxr_frame_submitted();
#endif
		bg_frame_out();
#ifdef __APPLE__
		bg.account.libraries += bgfx_mtl_stats.libraries - before.libraries;
		bg.account.pipelines += bgfx_mtl_stats.pipelines - before.pipelines;
		bg.account.library_seconds += bgfx_mtl_stats.library_seconds - before.library_seconds;
		bg.account.pipeline_seconds += bgfx_mtl_stats.pipeline_seconds - before.pipeline_seconds;
#endif
	}
	frame_end = stats_seconds();
#ifdef HALO_SHADER_PREP
	/* Vulkan builds these pipelines at submit, after prep_pipelines_frame
	 * has returned. Reuse the frame timer rather than timing each draw. */
	if (bg.pipeline_warm_count)
	{
		double cost = (frame_end - frame_start) / bg.pipeline_warm_count;
		bg.pipeline_warm_cost = bg.pipeline_warm_cost > 0.0 ? (bg.pipeline_warm_cost + cost) * 0.5 : cost;
		bg.pipeline_warm_count = 0;
	}
#endif
	bg.stat_frame_wait += frame_end - frame_start;
	if (window)
		bg_window_presented(frame_start, frame_end);
	/* (a covered or minimized window: bgfx shows nothing then, so nothing
	waits for the display, and the game would run as fast as it can; the
	frames are paced to the display's rate here instead) */
	if (
#ifdef HALO_OPENXR
		!vr_openxr_running() &&
#endif
		bg_window_hidden() && !bg_measuring())
	{
		static double hidden_next;
		double interval = bg_display_interval(), now = stats_seconds();

		if (hidden_next > now && hidden_next - now <= interval)
			SDL_DelayNS((Uint64)((hidden_next - now) * 1e9));
		hidden_next = (hidden_next > now ? hidden_next : now) + interval;
	}
	if (frame_number >= bg.capture_ready && bg.capture_pending)
	{
#if defined(HALO_HALO2) && !defined(HALO_GLES)
		if (bg.capture_for_menu)
		{
			void h3_front_frame_taken(unsigned char const *, long, long, int);
			h3_front_frame_taken(bg.capture_pixels, (long)bg.capture_width, (long)bg.capture_height, TRUE);
			bg.capture_for_menu = FALSE;
			free(bg.capture_pixels);
			bg.capture_pixels = NULL;
			bgfx_destroy_texture(bg.capture);
			bg.capture = (bgfx_texture_handle_t)BGFX_INVALID_HANDLE;
		}
		else
#endif
		{
			bg_callback_screen_shot(NULL, bg.capture_path, (uint32_t)bg.capture_width, (uint32_t)bg.capture_height,
				(uint32_t)(bg.capture_width * 4), BGFX_TEXTURE_FORMAT_BGRA8, bg.capture_pixels,
				(uint32_t)(bg.capture_width * bg.capture_height * 4), false);
		}
		bg.capture_pending = FALSE;
	}
#ifdef HALO_CAPTURE
	if (bg.shot_pending && bg.shot_pixels)
	{
		/* (the pixels are capture.c's now: the next gets new ones) */
		capture_screenshot_submit(bg.shot_pixels, bg.shot_width, bg.shot_height, bg.shot_width * 4, bg.shot_bgra,
			FALSE);
		bg.shot_pixels = NULL;
		bg.shot_pending = FALSE;
	}
	else if (bg.shot_pending && ++bg.shot_frames > 8)
	{
		/* (bgfx draws as each frame is submitted, so it comes with the
		frame; a window it could not read never does) */
		platform_log("screenshot: the renderer gave no picture");
		capture_notice("Screenshot not saved", "The renderer gave no picture");
		bg.shot_pending = FALSE;
	}
	bg_clip_finish(frame_number);
#endif
	if (debug_settings.statistics && device.frame % 60 == 0)
	{
		const bgfx_stats_t *stats = bgfx_get_stats();
		double gpu = stats->gpuTimerFreq ? (double)(stats->gpuTimeEnd - stats->gpuTimeBegin) * 1000.0 /
			(double)stats->gpuTimerFreq : 0.0;
		double cpu = stats->cpuTimerFreq ? (double)stats->cpuTimeFrame * 1000.0 / (double)stats->cpuTimerFreq : 0.0;

		platform_log("bgfx frame %lu: %lu draws, %lu skipped (%lu for transient room), %u views, %lu KB uniforms; "
			"GPU %.2f ms, frame %.2f ms; %lu visibility tests, %lu seen, %lu waited; in bgfx_frame %.2f ms; vertices %lu cached, %lu streamed, "
			"cache %lu MB; geometry overflow %lu recovered, %lu dropped (%lu interface)", device.frame, bg.drawn / 60, bg.skipped / 60, bg.stat_starved / 60,
			(unsigned)bg.present_view + 1, bg.uniform_bytes / 1024, gpu, cpu, bg.stat_tests / 60, bg.stat_seen / 60,
			bg.stat_waited / 60, bg.stat_frame_wait * 1000.0 / 60.0, bg.stat_cached_vertices / 60,
			bg.stat_streamed_vertices / 60, bg.vertex_cache_bytes >> 20, bg.stat_spilled, bg.stat_starved,
			bg.stat_interface_starved);
		bg.stat_spilled = bg.stat_interface_starved = 0;
		bg.stat_frame_wait = 0.0;
		bg.stat_cached_vertices = bg.stat_streamed_vertices = 0;
		bg.drawn = bg.skipped = bg.stat_starved = bg.stat_tests = bg.stat_seen = bg.stat_waited = 0;
	}
#ifdef HALO_SHADER_PREP
	if (bg.enumerate_submitted || bg.enumerate_repeated || bg.enumerate_no_room)
	{
		platform_log("bgfx: Vulkan shader preparation submitted %lu draws, skipped %lu repeated states and %lu for room",
			bg.enumerate_submitted, bg.enumerate_repeated, bg.enumerate_no_room);
		bg.enumerate_submitted = bg.enumerate_repeated = bg.enumerate_no_room = 0;
	}
#endif
#ifndef __APPLE__
	swap_start = present_entry > 0.0 ? stats_seconds() : 0.0;
#endif
	platform_video_swap();
#ifndef __APPLE__
	swap_end = present_entry > 0.0 ? stats_seconds() : 0.0;
#endif
	bg_window_update();
	if (bg_vulkan)
	{
		const unsigned long buckets = BG_VERTEX_BUCKETS / BG_VERTEX_VULKAN_TRIM_FRAMES;
		bg_vertex_cache_trim((bg.frame % BG_VERTEX_VULKAN_TRIM_FRAMES) * buckets, buckets);
	}
	else if (bg.frame % 60 == 0)
	{
		bg_vertex_cache_trim(0, BG_VERTEX_BUCKETS);
	}
#ifndef __APPLE__
	if (present_entry > 0.0)
	{
		double finish = stats_seconds();
		if (finish - present_entry > bg_present_log_seconds)
			platform_log("Vulkan present phases: %.1f ms, preparation %.1f, bgfx %.1f, swap and pacing %.1f, finish %.1f",
				(finish - present_entry) * 1000.0, (frame_start - present_entry) * 1000.0,
				(frame_end - frame_start) * 1000.0, (swap_end - swap_start) * 1000.0,
				(finish - swap_end) * 1000.0);
	}
#endif
	/* the next frame's */
	bg.frame++;
	bg.vertex_evictions = 0;
	bg.uniform_bytes = 0;
	bg.geometry_spill_bytes = 0;
	bg.geometry_spill_draws = 0;
	bg.view = 0;
	bg.view_used = FALSE;
	bgfx_set_view_mode(0, BGFX_VIEW_MODE_SEQUENTIAL);
	bgfx_set_view_clear(0, BGFX_CLEAR_NONE, 0, 1.0f, 0);
#if defined(HALO_HALO2) && !defined(HALO_GLES)
	bg_sun_frame_end();
#endif
}

/* ---------- bgfx's callbacks: its errors to the log, screenshots as BMP */

static void bg_callback_fatal(bgfx_callback_interface_t *self, const char *file, uint16_t line, bgfx_fatal_t code,
	const char *text)
{
	(void)self;
	platform_log("bgfx: fatal %d at %s:%u: %s", (int)code, file, (unsigned)line, text);
	if (code != BGFX_FATAL_DEBUG_CHECK)
		abort();
}

static void bg_callback_trace(bgfx_callback_interface_t *self, const char *file, uint16_t line, const char *format,
	va_list arguments)
{
	(void)self;
	(void)file;
	(void)line;
#ifndef __APPLE__
	if (bgfx_vk_host_timing && !strncmp(format, "Vulkan host: ", 13))
	{
		char text[192];
		vsnprintf(text, sizeof(text), format, arguments);
		platform_log("%s", text);
	}
#else
	(void)format;
	(void)arguments;
#endif
}

static void bg_callback_profiler_begin(bgfx_callback_interface_t *self, const char *name, uint32_t abgr,
	const char *file, uint16_t line)
{
	(void)self, (void)name, (void)abgr, (void)file, (void)line;
}

static void bg_callback_profiler_end(bgfx_callback_interface_t *self)
{
	(void)self;
}

/* bgfx's own cache: Vulkan's pipelines (each draw state's, made the first
time it is drawn, a hitch of tens of milliseconds on some drivers), kept
beside the shaders as <hash>.pipeline so that the next run makes them from
what the driver made the last time. The driver checks the data is its own
(the device's and the driver's versions are in it) and makes the pipeline
from scratch when it is not. */

/* ChupathingyCE ac4efa420f skips writing a cache blob the driver returned
 * unchanged. The pinned bgfx reads and writes one pipeline at a time on
 * the render thread, so only the most recent successful read is needed. */
static struct
{
	uint64_t id;
	uint32_t size;
	uint32_t capacity;
	unsigned char *bytes;
} bg_pipeline_read;

static void bg_pipeline_path(char *path, size_t size, uint64_t id)
{
	snprintf(path, size, "%s/%016llx.pipeline", bg_jobs.folder, (unsigned long long)id);
}

static uint32_t bg_callback_cache_read_size(bgfx_callback_interface_t *self, uint64_t id)
{
	char path[1100];
	SDL_PathInfo info;

	(void)self;
	bg_pipeline_read.size = 0;
	if (!*bg_jobs.folder)
		return 0;
	bg_pipeline_path(path, sizeof(path), id);
	return SDL_GetPathInfo(path, &info) && info.type == SDL_PATHTYPE_FILE && info.size < (64U << 20) ?
		(uint32_t)info.size : 0;
}

static bool bg_callback_cache_read(bgfx_callback_interface_t *self, uint64_t id, void *data, uint32_t size)
{
	char path[1100];
	FILE *file;
	bool read;

	(void)self;
	if (!*bg_jobs.folder)
		return false;
	bg_pipeline_path(path, sizeof(path), id);
	if (!(file = fopen(path, "rb")))
		return false;
	read = fread(data, 1, size, file) == size;
	fclose(file);
	/* Compare exact driver bytes without hashing a multi-MiB blob twice.
	 * Retain one reusable render-thread snapshot. Allocation failure only
	 * disables the redundant-write optimization for this pipeline. */
	bg_pipeline_read.size = 0;
	if (read && size && size < BG_SHADER_CACHE_MAXIMUM)
	{
		if (size > bg_pipeline_read.capacity)
		{
			unsigned char *bytes = realloc(bg_pipeline_read.bytes, size);
			if (!bytes)
				return read;
			bg_pipeline_read.bytes = bytes;
			bg_pipeline_read.capacity = size;
		}
		memcpy(bg_pipeline_read.bytes, data, size);
		bg_pipeline_read.id = id;
		bg_pipeline_read.size = size;
	}
	return read;
}

static void bg_callback_cache_write(bgfx_callback_interface_t *self, uint64_t id, const void *data, uint32_t size)
{
	struct bg_pipeline_save *save;
	BOOL unchanged = size && bg_pipeline_read.size == size && bg_pipeline_read.id == id &&
		!memcmp(bg_pipeline_read.bytes, data, size);

	(void)self;
	bg_pipeline_read.size = 0;
	if (!*bg_jobs.folder || !size || unchanged)
		return;
	/* Bound pending copies by the existing on-disk cache budget. On
	 * pressure drain before a synchronous write, never reorder ids. */
	if (bg_vulkan && bg_jobs.started)
	{
		pthread_mutex_lock(&bg_jobs.lock);
		if (bg_jobs.save_enabled && size < BG_SHADER_CACHE_MAXIMUM - sizeof(*save) &&
			bg_jobs.save_bytes <= BG_SHADER_CACHE_MAXIMUM - sizeof(*save) - size &&
			(save = malloc(sizeof(*save) + size)) != NULL)
		{
			save->id = id;
			save->size = size;
			save->next = NULL;
			memcpy(save->data, data, size);
			if (bg_jobs.last_save)
				bg_jobs.last_save->next = save;
			else
				bg_jobs.saves = save;
			bg_jobs.last_save = save;
			bg_jobs.save_bytes += sizeof(*save) + size;
			pthread_cond_signal(&bg_jobs.wake);
			pthread_mutex_unlock(&bg_jobs.lock);
			return;
		}
		while (bg_jobs.save_bytes)
			pthread_cond_wait(&bg_jobs.finished, &bg_jobs.lock);
		pthread_mutex_unlock(&bg_jobs.lock);
	}
	bg_pipeline_store(id, data, size);
}

static void bg_pipeline_store(uint64_t id, const void *data, uint32_t size)
{
	char path[1100], temporary[1120];
	FILE *file;
	bg_pipeline_path(path, sizeof(path), id);
	snprintf(temporary, sizeof(temporary), "%s.tmp", path);
	if (!(file = fopen(temporary, "wb")))
		return;
	{
		BOOL written = fwrite(data, 1, size, file) == size;

		if (fclose(file) != 0 || !written || !SDL_RenamePath(temporary, path))
			remove(temporary);
	}
}

static void bg_callback_screen_shot(bgfx_callback_interface_t *self, const char *path, uint32_t width,
	uint32_t height, uint32_t pitch, bgfx_texture_format_t format, const void *data, uint32_t size, bool flip)
{
	unsigned char header[54] = { 'B', 'M' };
	unsigned long image_size = (unsigned long)width * height * 4, row, column;
	FILE *file;

	(void)self, (void)format, (void)size;
#ifdef HALO_CAPTURE
	if (path && !strcmp(path, bg_shot_path))
	{
		bg_shot_taken(width, height, pitch, format, data, flip);
		return;
	}
#endif
	file = fopen(path, "wb");
	if (!file)
		return;
	*(unsigned int *)(header + 2) = (unsigned int)(54 + image_size);
	*(unsigned int *)(header + 10) = 54;
	*(unsigned int *)(header + 14) = 40;
	*(int *)(header + 18) = (int)width;
	*(int *)(header + 22) = flip ? (int)height : -(int)height;
	*(unsigned short *)(header + 26) = 1;
	*(unsigned short *)(header + 28) = 32;
	*(unsigned int *)(header + 34) = (unsigned int)image_size;
	fwrite(header, 1, sizeof(header), file);
	for (row = 0; row < height; row++)
	{
		unsigned char line[4 * 8192];
		const unsigned char *source = (const unsigned char *)data + row * pitch;

		for (column = 0; column < width && column < 8192; column++)
		{
			line[column * 4] = source[column * 4];
			line[column * 4 + 1] = source[column * 4 + 1];
			line[column * 4 + 2] = source[column * 4 + 2];
			line[column * 4 + 3] = 0xff;
		}
		fwrite(line, 4, width, file);
	}
	fclose(file);
	platform_log("bgfx: screenshot %s", path);
}

static void bg_callback_capture_begin(bgfx_callback_interface_t *self, uint32_t width, uint32_t height,
	uint32_t pitch, bgfx_texture_format_t format, bool flip)
{
	(void)self, (void)width, (void)height, (void)pitch, (void)format, (void)flip;
}

static void bg_callback_capture_end(bgfx_callback_interface_t *self)
{
	(void)self;
}

static void bg_callback_capture_frame(bgfx_callback_interface_t *self, const void *data, uint32_t size)
{
	(void)self, (void)data, (void)size;
}

static const bgfx_callback_vtbl_t bg_callback_table =
{
	bg_callback_fatal, bg_callback_trace, bg_callback_profiler_begin, bg_callback_profiler_begin,
	bg_callback_profiler_end, bg_callback_cache_read_size, bg_callback_cache_read, bg_callback_cache_write,
	bg_callback_screen_shot, bg_callback_capture_begin, bg_callback_capture_end, bg_callback_capture_frame,
};
static bgfx_callback_interface_t bg_callback = { &bg_callback_table };

/* ---------- start-up */

/* the renderer=... name of what draws (d3d8_gl.c's device creation) */
static const char *bg_renderer_name(void)
{
	switch (bgfx_get_renderer_type())
	{
	case BGFX_RENDERER_TYPE_METAL: return "bgfx-metal";
	case BGFX_RENDERER_TYPE_VULKAN: return "bgfx-vulkan";
	case BGFX_RENDERER_TYPE_DIRECT3D11: return "bgfx-d3d11";
	case BGFX_RENDERER_TYPE_DIRECT3D12: return "bgfx-d3d12";
	default: return "bgfx";
	}
}

#ifndef __APPLE__
static struct
{
	/* the driver Vulkan names for the GPU it chose, and that GPU's most
	anisotropy (maxSamplerAnisotropy; 0 where it has no samplerAnisotropy,
	and bgfx then leaves it out of its samplers), where known
	(bgfx_vulkan_check.inl) */
	char driver[200];
	BOOL anisotropy_known;
	float anisotropy;
} bg_telemetry;
#include "bgfx_vulkan_check.inl"
#endif

/* bgfx started on the renderer of type, in the window (width by height
pixels): whether it did */
/* the depth buffers' formats, best first: the game's stencil needs D24S8
(bgfx makes it D32_SFLOAT_S8_UINT on a Vulkan device without
D24_UNORM_S8_UINT, AMD's: tools/bgfx-patches/0004), and the others draw
without one (the stencil's tests are left out, bg_state) */
static const struct
{
	bgfx_texture_format_t format;
	const char *name;
	BOOL stencil;
} bg_depth_formats[] = {
	{ BGFX_TEXTURE_FORMAT_D24S8, "D24S8", TRUE },
	{ BGFX_TEXTURE_FORMAT_D32F, "D32F", FALSE },
	{ BGFX_TEXTURE_FORMAT_D24, "D24", FALSE },
	{ BGFX_TEXTURE_FORMAT_D32, "D32", FALSE },
	{ BGFX_TEXTURE_FORMAT_D24F, "D24F", FALSE },
	{ BGFX_TEXTURE_FORMAT_D16, "D16", FALSE },
};

/* whether bgfx's renderer draws into a texture of the format: its caps, less
those HALO_BGFX_UNSUPPORTED names (a test's, "D24S8,D32F" say, to try the
fallbacks on a GPU that has them) */
static BOOL bg_format_drawable(const bgfx_caps_t *caps, bgfx_texture_format_t format, const char *name)
{
	const char *unsupported = getenv("HALO_BGFX_UNSUPPORTED");

	if (unsupported && *unsupported)
	{
		size_t length = strlen(name);
		const char *at;

		for (at = unsupported; (at = strstr(at, name)) != NULL; at += length)
		{
			if ((at == unsupported || at[-1] == ',') && (at[length] == ',' || at[length] == '\0'))
				return FALSE;
		}
	}
	return (caps->formats[format] & BGFX_CAPS_FORMAT_TEXTURE_FRAMEBUFFER) != 0;
}

/* the targets' formats from the renderer's caps (bg.depth_format); FALSE
when it draws into none of them, which leaves the game to OpenGL */
static BOOL bg_formats_choose(void)
{
	const bgfx_caps_t *caps = bgfx_get_caps();
	size_t index;

	if (!bg_format_drawable(caps, BGFX_TEXTURE_FORMAT_BGRA8, "BGRA8"))
	{
		platform_log("bgfx: %s draws into no BGRA8 targets, so OpenGL", bgfx_get_renderer_name(bgfx_get_renderer_type()));
		return FALSE;
	}
#if defined(HALO_HALO2) && !defined(HALO_GLES)
	bg.wide_targets = bg_format_drawable(caps, BGFX_TEXTURE_FORMAT_RGBA16F, "RGBA16F");
#endif
	for (index = 0; index < sizeof(bg_depth_formats) / sizeof(bg_depth_formats[0]); index++)
	{
		if (!bg_format_drawable(caps, bg_depth_formats[index].format, bg_depth_formats[index].name))
			continue;
		bg.depth_format = bg_depth_formats[index].format;
		bg.depth_stencil = bg_depth_formats[index].stencil;
		if (index)
			platform_log("bgfx: depth buffers are %s here (no D24S8)%s", bg_depth_formats[index].name,
				bg.depth_stencil ? "" : ", without a stencil");
		return TRUE;
	}
	platform_log("bgfx: %s draws into no depth buffer format, so OpenGL",
		bgfx_get_renderer_name(bgfx_get_renderer_type()));
	return FALSE;
}

static BOOL bg_start(bgfx_renderer_type_t type, int width, int height)
{
	bgfx_init_t init;

	/* (drawn on this thread: bgfx renders as each frame is submitted) */
	bgfx_render_frame(-1);
	bgfx_init_ctor(&init);
	init.type = type;
	{
		SDL_PropertiesID properties = SDL_GetWindowProperties(bg.window);

#if defined(__APPLE__)
		init.swapChain.nwh = SDL_GetPointerProperty(properties, SDL_PROP_WINDOW_COCOA_WINDOW_POINTER, NULL);
#elif defined(_WIN32)
		init.swapChain.nwh = SDL_GetPointerProperty(properties, SDL_PROP_WINDOW_WIN32_HWND_POINTER, NULL);
#else
		if (SDL_strcmp(SDL_GetCurrentVideoDriver(), "wayland") == 0)
		{
			init.platformData.type = BGFX_NATIVE_WINDOW_HANDLE_TYPE_WAYLAND;
			init.swapChain.ndt = SDL_GetPointerProperty(properties, SDL_PROP_WINDOW_WAYLAND_DISPLAY_POINTER, NULL);
			init.swapChain.nwh = SDL_GetPointerProperty(properties, SDL_PROP_WINDOW_WAYLAND_SURFACE_POINTER, NULL);
		}
		else
		{
			init.swapChain.ndt = SDL_GetPointerProperty(properties, SDL_PROP_WINDOW_X11_DISPLAY_POINTER, NULL);
			init.swapChain.nwh = (void *)(uintptr_t)SDL_GetNumberProperty(properties,
				SDL_PROP_WINDOW_X11_WINDOW_NUMBER, 0);
		}
#endif
	}
	bg_vulkan = type == BGFX_RENDERER_TYPE_VULKAN;
	bg_d3d11 = type == BGFX_RENDERER_TYPE_DIRECT3D11;
	if (bg_vulkan)
	{
		long frame_limit = config_integer("display.frames_in_flight");

		/* bgfx clamps this request to its available command slots. */
		init.swapChain.maxFrameLatency = (uint8_t)SDL_clamp(frame_limit, 0, UINT8_MAX);
	}
	init.swapChain.width = (uint32_t)width;
	init.swapChain.height = (uint32_t)height;
	init.reset = (uint32_t)bg_reset_flags();
	/* (only the renderer asked for: the shaders here are only its) */
	init.fallback = false;
	init.limits.maxTransientVbSize = 64u << 20;
	init.limits.maxTransientIbSize = 8u << 20;
#if defined(_WIN32) && defined(HALO_64BIT)
	if (init.type == BGFX_RENDERER_TYPE_VULKAN)
	{
		/* Dense MCC regional maps can exhaust the default frame allocation
		 * before the world passes and HUD have all submitted their draws. */
		init.limits.maxTransientVbSize = 96u << 20;
		init.limits.maxTransientIbSize = 12u << 20;
	}
#endif
	/* ChupathingyCE's geometry pressure control for local native tests. */
	{
		const char *setting = getenv("HALO_BGFX_TRANSIENT_MB");
		int megabytes = setting ? atoi(setting) : 0;

		if (megabytes >= 2 && megabytes < 64)
		{
			init.limits.maxTransientVbSize = (uint32_t)megabytes << 20;
			init.limits.maxTransientIbSize = (uint32_t)megabytes << 17;
			platform_log("bgfx: transient test budget %d MiB vertices, %d KiB indices", megabytes, megabytes << 7);
		}
	}
	init.callback = &bg_callback;
	if (!init.swapChain.nwh)
	{
		platform_log("bgfx: the window has no handle for %s", bgfx_get_renderer_name(init.type));
		return FALSE;
	}
#ifndef __APPLE__
	/* (a computer without a working Vulkan, or with a driver the blocklist
	names, draws with OpenGL: bgfx_vulkan_check.inl) */
	if (bg_vulkan && !bg_vulkan_check(&init.vendorId, &init.deviceId))
		return FALSE;
	if (bg_vulkan && bg_start_note_wanted())
	{
		if (bg_last_start_failed())
		{
			platform_log("bgfx: the last Vulkan start closed before its first map drew %d frames, so OpenGL for this "
				"start", BG_START_FRAMES);
			platform_offer_opengl();
			return FALSE;
		}
		bg_start_note();
	}
#endif
#ifdef _WIN32
	/* (Direct3D 11's shaders are compiled at run time, by Windows' own
	compiler) */
	if (bg_d3d11 && !bg_dxbc_available())
		return FALSE;
#endif
	bgfx_vk_gpu_timer = config_boolean("debug.gpu_stats");
#ifndef __APPLE__
	bg_present_log_seconds = config_integer("debug.frame_hitches") / 1000.0;
	bgfx_vk_host_timing = bg_present_log_seconds > 0.0;
	if (bgfx_vk_gpu_timer && bg_present_log_seconds > 0.020)
		bg_present_log_seconds = 0.020;
#endif
	if (!bgfx_init(&init))
	{
		platform_log("bgfx: %s does not start", bgfx_get_renderer_name(init.type));
		return FALSE;
	}
	/* (bgfx tries its other renderers when the one asked for fails: the
	shaders here are only the one's) */
	if (bgfx_get_renderer_type() != init.type)
	{
		platform_log("bgfx: %s does not start (bgfx offered %s)", bgfx_get_renderer_name(init.type),
			bgfx_get_renderer_name(bgfx_get_renderer_type()));
		bgfx_shutdown();
		return FALSE;
	}
	/* (Direct3D 11 falls back to Windows' software renderer, WARP, on a GPU
	it can't use, a feature level 10 laptop say: OpenGL is faster there.
	bgfx names it by Microsoft's IDs, 1414 and 008c, or the software
	rasterizer's) */
	if (bg_d3d11 && (bgfx_get_caps()->vendorId == BGFX_PCI_ID_SOFTWARE_RASTERIZER ||
		(bgfx_get_caps()->vendorId == 0x1414 && bgfx_get_caps()->deviceId == 0x008c) ||
		strstr(bgfx_gpu_name, "Basic Render Driver")))
	{
		platform_log("bgfx: Direct3D 11 would draw in software (%s), so OpenGL",
			*bgfx_gpu_name ? bgfx_gpu_name : "WARP");
		bgfx_shutdown();
		return FALSE;
	}
	if (!bg_formats_choose())
	{
		bgfx_shutdown();
		return FALSE;
	}
	return TRUE;
}

static BOOL bg_window_rect(const struct bg_target *back_buffer, short x0, short y0, short x1, short y1,
	unsigned short rect[4])
{
	long px0, py0, px1, py1;

	px0 = scaled_pixel((float)x0, back_buffer->scale[0]);
	py0 = scaled_pixel((float)y0, back_buffer->scale[1]);
	px1 = scaled_pixel((float)x1, back_buffer->scale[0]);
	py1 = scaled_pixel((float)y1, back_buffer->scale[1]);
	px0 = px0 < 0 ? 0 : px0;
	py0 = py0 < 0 ? 0 : py0;
	px1 = px1 > (long)back_buffer->pixel_width ? (long)back_buffer->pixel_width : px1;
	py1 = py1 > (long)back_buffer->pixel_height ? (long)back_buffer->pixel_height : py1;
	if (px1 <= px0 || py1 <= py0)
		return FALSE;
	rect[0] = (unsigned short)px0;
	rect[1] = (unsigned short)py0;
	rect[2] = (unsigned short)(px1 - px0);
	rect[3] = (unsigned short)(py1 - py0);
	return TRUE;
}


static bgfx_texture_format_t bg_target_format(const struct bg_target *target)
{
	return target->format;
}

/* ---------- display.glow's bloom (game issue #2036)

modern_lighting.c's bloom for OpenGL (halo_ml_bloom), drawn by bgfx: the
light past display.glow_threshold of a window's 3D view taken into a texture
of half the back buffer's size, halved six more times, added back up level
by level, and added to the view, scaled by display.glow_intensity
(halo_ml_glow_parameters). Before display.hdr's tone mapping (bg_tone_map),
or over the 8-bit view without it, as OpenGL draws it. The shaders are
modern_lighting.c's bloom_*_source, in bgfx's names (tex0, tex1, xT0,
fragment_color); every pass finds its texels from gl_FragCoord in its
target's own pixels, as the tone mapping does, so that each backend's
targets read the same way round. Not here: "shafts", the sky's light
streaked toward the sun (it needs OpenGL's copy of the depth buffer): bgfx
draws "shafts" as "on". */

static const char bg_glow_bright_fragment_source[] =
	"in vec4 xT0;\n"
	"uniform sampler2D tex0;\n"
	"uniform vec4 glow;\n"
	"layout(location = 0) out vec4 fragment_color;\n"
	"vec3 past_white(vec2 uv)\n"
	"{\n"
	"\tvec3 c = pow(max(textureLod(tex0, uv, 0.0).rgb, vec3(0.0)), vec3(2.2));\n"
	"\tfloat l = max(c.r, max(c.g, c.b));\n"
	"\tfloat knee = clamp(l - glow.x + glow.y, 0.0, 2.0 * glow.y);\n"
	"\tknee = knee * knee / (4.0 * glow.y + 1e-4);\n"
	"\treturn c * max(knee, l - glow.x) / max(l, 1e-4);\n"
	"}\n"
	"void main()\n"
	"{\n"
	"\tvec2 texel = 1.0 / vec2(textureSize(tex0, 0));\n"
	"\tvec2 uv = (floor(gl_FragCoord.xy) * 2.0 + 1.0) * texel;\n"
	"\tfragment_color = vec4((past_white(uv + texel * vec2(-0.5, -0.5)) + past_white(uv + texel * vec2(0.5, -0.5)) +\n"
	"\t\tpast_white(uv + texel * vec2(-0.5, 0.5)) + past_white(uv + texel * vec2(0.5, 0.5))) * 0.25, 1.0);\n"
	"}\n";

static const char bg_glow_down_fragment_source[] =
	"in vec4 xT0;\n"
	"uniform sampler2D tex0;\n"
	"layout(location = 0) out vec4 fragment_color;\n"
	"void main()\n"
	"{\n"
	"\tvec2 texel = 1.0 / vec2(textureSize(tex0, 0));\n"
	"\tvec2 uv = (floor(gl_FragCoord.xy) * 2.0 + 1.0) * texel;\n"
	"\tvec3 c = textureLod(tex0, uv, 0.0).rgb * 0.5;\n"
	"\tc += (textureLod(tex0, uv + texel * vec2(-1.0, -1.0), 0.0).rgb + textureLod(tex0, uv + texel * vec2(1.0, -1.0), 0.0).rgb +\n"
	"\t\ttextureLod(tex0, uv + texel * vec2(-1.0, 1.0), 0.0).rgb + textureLod(tex0, uv + texel * vec2(1.0, 1.0), 0.0).rgb) * 0.125;\n"
	"\tfragment_color = vec4(c, 1.0);\n"
	"}\n";

static const char bg_glow_up_fragment_source[] =
	"in vec4 xT0;\n"
	"uniform sampler2D tex0;\n"
	"layout(location = 0) out vec4 fragment_color;\n"
	"void main()\n"
	"{\n"
	"\tvec2 texel = 1.0 / vec2(textureSize(tex0, 0));\n"
	"\tvec2 uv = (gl_FragCoord.xy * 0.5) * texel;\n"
	"\tvec3 c = textureLod(tex0, uv, 0.0).rgb * 4.0;\n"
	"\tc += (textureLod(tex0, uv + texel * vec2(-1.0, 0.0), 0.0).rgb + textureLod(tex0, uv + texel * vec2(1.0, 0.0), 0.0).rgb +\n"
	"\t\ttextureLod(tex0, uv + texel * vec2(0.0, -1.0), 0.0).rgb + textureLod(tex0, uv + texel * vec2(0.0, 1.0), 0.0).rgb) * 2.0;\n"
	"\tc += textureLod(tex0, uv + texel * vec2(-1.0, -1.0), 0.0).rgb + textureLod(tex0, uv + texel * vec2(1.0, -1.0), 0.0).rgb +\n"
	"\t\ttextureLod(tex0, uv + texel * vec2(-1.0, 1.0), 0.0).rgb + textureLod(tex0, uv + texel * vec2(1.0, 1.0), 0.0).rgb;\n"
	"\tfragment_color = vec4(c / 16.0, 1.0);\n"
	"}\n";

/* (alpha kept: the game keeps values of its own in destination alpha) */
static const char bg_glow_combine_fragment_source[] =
	"in vec4 xT0;\n"
	"uniform sampler2D tex0;\n"
	"uniform sampler2D tex1;\n"
	"uniform vec4 glow;\n"
	"layout(location = 0) out vec4 fragment_color;\n"
	"void main()\n"
	"{\n"
	"\tvec4 color = texelFetch(tex0, ivec2(gl_FragCoord.xy), 0);\n"
	"\tvec3 c = pow(max(color.rgb, vec3(0.0)), vec3(2.2));\n"
	"\tvec2 uv = gl_FragCoord.xy / vec2(textureSize(tex0, 0));\n"
	"\tc += textureLod(tex1, uv, 0.0).rgb * glow.z;\n"
	"\tfragment_color = vec4(pow(c, vec3(1.0 / 2.2)), color.a);\n"
	"}\n";

/* a level's size, from the back buffer's */
static void bg_glow_level_size(unsigned long width, unsigned long height, int level, uint16_t size[2])
{
	unsigned long level_width = width >> (level + 1), level_height = height >> (level + 1);

	size[0] = (uint16_t)(level_width > 1 ? level_width : 1);
	size[1] = (uint16_t)(level_height > 1 ? level_height : 1);
}

/* frees the bloom's textures and framebuffers */
static void bg_glow_textures_free(void)
{
	int level;

	if (BGFX_HANDLE_IS_VALID(bg.glow_copy))
		bgfx_destroy_texture(bg.glow_copy);
	bg.glow_copy = (bgfx_texture_handle_t)BGFX_INVALID_HANDLE;
	for (level = 0; level < BG_GLOW_LEVELS; level++)
	{
		if (BGFX_HANDLE_IS_VALID(bg.glow_framebuffers[level]))
			bgfx_destroy_frame_buffer(bg.glow_framebuffers[level]);
		if (BGFX_HANDLE_IS_VALID(bg.glow_levels[level]))
			bgfx_destroy_texture(bg.glow_levels[level]);
		bg.glow_framebuffers[level] = (bgfx_frame_buffer_handle_t)BGFX_INVALID_HANDLE;
		bg.glow_levels[level] = (bgfx_texture_handle_t)BGFX_INVALID_HANDLE;
	}
}

/* the textures the bloom draws in, for a back buffer of this size and
format (its copy: bgfx's blit copies between one format only); FALSE if
they cannot be made. Any one missing frees them all, so no pass draws into
an invalid handle (an invalid framebuffer is the back buffer to bgfx), and
they are tried again only when the back buffer's size or format changes */
static BOOL bg_glow_textures(unsigned long width, unsigned long height, bgfx_texture_format_t format)
{
	int level;
	BOOL same;

	same = bg.glow_width == width && bg.glow_height == height && bg.glow_format == format;
	if (same && BGFX_HANDLE_IS_VALID(bg.glow_copy))
		return TRUE;
	if (same && bg.glow_failed)
		return FALSE;
	bg_glow_textures_free();
	bg.glow_width = width;
	bg.glow_height = height;
	bg.glow_format = format;
	bg.glow_failed = FALSE;
	bg.glow_copy = bgfx_create_texture_2d((uint16_t)width, (uint16_t)height, false, 1, format,
		BGFX_TEXTURE_BLIT_DST | BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP, NULL, 0);
	for (level = 0; BGFX_HANDLE_IS_VALID(bg.glow_copy) && level < BG_GLOW_LEVELS; level++)
	{
		uint16_t size[2];

		bg_glow_level_size(width, height, level, size);
		bg.glow_levels[level] = bgfx_create_texture_2d(size[0], size[1], false, 1, BGFX_TEXTURE_FORMAT_RGBA16F,
			BGFX_TEXTURE_RT | BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP, NULL, 0);
		if (BGFX_HANDLE_IS_VALID(bg.glow_levels[level]))
			bg.glow_framebuffers[level] = bgfx_create_frame_buffer_from_handles(1, &bg.glow_levels[level], false);
		if (!BGFX_HANDLE_IS_VALID(bg.glow_framebuffers[level]))
			break;
	}
	if (level < BG_GLOW_LEVELS)
	{
		bg_glow_textures_free();
		bg.glow_failed = TRUE;
		bg_log_once("display.glow's textures could not be made, no glow at this size");
		return FALSE;
	}
	return TRUE;
}

/* a view of its own for one of the bloom's passes, into framebuffer over
rect (x, y, width, height) */
static void bg_glow_view(bgfx_frame_buffer_handle_t framebuffer, uint16_t x, uint16_t y, uint16_t width,
	uint16_t height)
{
	bg.view++;
	bgfx_set_view_mode(bg.view, BGFX_VIEW_MODE_SEQUENTIAL);
	bgfx_set_view_clear(bg.view, BGFX_CLEAR_NONE, 0, 1.0f, 0);
	bgfx_set_view_frame_buffer(bg.view, framebuffer);
	bgfx_set_view_rect(bg.view, x, y, width, height, 0.0f, 1.0f);
	bg.view_framebuffer = framebuffer;
	bg.view_rect[0] = x;
	bg.view_rect[1] = y;
	bg.view_rect[2] = width;
	bg.view_rect[3] = height;
}

/* display.glow's bloom over a window's 3D view (the game's x0, y0 to x1, y1
on the screen), as halo_ml_bloom draws it: the back buffer copied (bgfx
reads no target a draw goes into), the light past the threshold of all of
it into the first level, the levels halved and added back up, and the sum
added to the window's rectangle, each pass in a view of its own; the next
draw's view is a new one (bg_view_set) */
static void bg_glow(short x0, short y0, short x1, short y1)
{
	struct bg_target *back_buffer = bg_target_get(&device.back_buffer);
	bgfx_frame_buffer_handle_t framebuffer;
	uint64_t sampler = BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP;
	unsigned short rect[4];
	uint16_t size[2];
	float glow[4], threshold, knee, intensity;
	int level, index;

	if (!back_buffer || !BGFX_HANDLE_IS_VALID(bg.full_quad) || !BGFX_HANDLE_IS_VALID(bg.glow) ||
		!bg_window_rect(back_buffer, x0, y0, x1, y1, rect))
	{
		return;
	}
	for (index = 0; index < 4; index++)
	{
		if (!BGFX_HANDLE_IS_VALID(bg.glow_programs[index]))
			return;
	}
	framebuffer = bg_framebuffer_get(back_buffer, NULL);
	if (!BGFX_HANDLE_IS_VALID(framebuffer) ||
		!bg_glow_textures(back_buffer->pixel_width, back_buffer->pixel_height, bg_target_format(back_buffer)))
	{
		return;
	}
	/* (the copy's view, a pass's for each level down and up, the combine's;
	and the view after them that the next draw takes) */
	if (bg.view + 2 * BG_GLOW_LEVELS + 2 >= BG_MAXIMUM_VIEWS)
	{
		bg_log_once("more views than a frame has");
		return;
	}
	halo_ml_glow_parameters(&threshold, &knee, &intensity);
	if (bg.view_used)
	{
		bg.view++;
		bg.view_used = FALSE;
	}
	/* the copy, in a view before the passes': bgfx blits as a view starts */
	bgfx_set_view_mode(bg.view, BGFX_VIEW_MODE_SEQUENTIAL);
	bgfx_set_view_clear(bg.view, BGFX_CLEAR_NONE, 0, 1.0f, 0);
	bg_blit_2d(bg.view, bg.glow_copy, 0, back_buffer->texture, (uint16_t)bg.glow_width, (uint16_t)bg.glow_height);

	/* the light past the threshold, halved */
	bg_glow_level_size(bg.glow_width, bg.glow_height, 0, size);
	bg_glow_view(bg.glow_framebuffers[0], 0, 0, size[0], size[1]);
	glow[0] = threshold;
	glow[1] = knee;
	glow[2] = glow[3] = 0.0f;
	bgfx_set_uniform(bg.glow, glow, 1);
	bgfx_set_vertex_buffer(0, bg.full_quad, 0, 4);
	bgfx_set_texture(0, bg.samplers[0], bg.glow_copy, sampler);
	bgfx_set_state(BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A | BGFX_STATE_PT_TRISTRIP, 0);
	bgfx_submit(bg.view, bg.glow_programs[0], 0, BGFX_DISCARD_ALL);

	/* halved again, level by level */
	for (level = 1; level < BG_GLOW_LEVELS; level++)
	{
		bg_glow_level_size(bg.glow_width, bg.glow_height, level, size);
		bg_glow_view(bg.glow_framebuffers[level], 0, 0, size[0], size[1]);
		bgfx_set_vertex_buffer(0, bg.full_quad, 0, 4);
		bgfx_set_texture(0, bg.samplers[0], bg.glow_levels[level - 1], sampler);
		bgfx_set_state(BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A | BGFX_STATE_PT_TRISTRIP, 0);
		bgfx_submit(bg.view, bg.glow_programs[1], 0, BGFX_DISCARD_ALL);
	}
	/* and added back up: each level gets the one below it */
	for (level = BG_GLOW_LEVELS - 1; level > 0; level--)
	{
		bg_glow_level_size(bg.glow_width, bg.glow_height, level - 1, size);
		bg_glow_view(bg.glow_framebuffers[level - 1], 0, 0, size[0], size[1]);
		bgfx_set_vertex_buffer(0, bg.full_quad, 0, 4);
		bgfx_set_texture(0, bg.samplers[0], bg.glow_levels[level], sampler);
		bgfx_set_state(BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A | BGFX_STATE_PT_TRISTRIP | BGFX_STATE_BLEND_ADD, 0);
		bgfx_submit(bg.view, bg.glow_programs[2], 0, BGFX_DISCARD_ALL);
	}

	/* the sum into the window's rectangle (the levels summed: each
	level's share of the intensity) */
	bg_glow_view(framebuffer, rect[0], rect[1], rect[2], rect[3]);
	glow[0] = glow[1] = glow[3] = 0.0f;
	glow[2] = intensity / (float)(BG_GLOW_LEVELS - 2);
	bgfx_set_uniform(bg.glow, glow, 1);
	bgfx_set_vertex_buffer(0, bg.full_quad, 0, 4);
	bgfx_set_texture(0, bg.samplers[0], bg.glow_copy, sampler);
	bgfx_set_texture(1, bg.samplers[1], bg.glow_levels[0], sampler);
	bgfx_set_state(BGFX_STATE_WRITE_RGB | BGFX_STATE_PT_TRISTRIP, 0);
	bgfx_submit(bg.view, bg.glow_programs[3], 0, BGFX_DISCARD_ALL);
	bg.view_used = TRUE;
}

#if defined(HALO_HALO2) && !defined(HALO_GLES)
/* a half float's value */
static float bg_half(uint16_t half)
{
	int exponent = (half >> 10) & 0x1f, mantissa = half & 0x3ff;
	float value = exponent == 0 ? ldexpf((float)mantissa, -24) : exponent == 31 ? (mantissa ? NAN : INFINITY) :
		ldexpf((float)(mantissa | 0x400), exponent - 25);

	return (half & 0x8000) ? -value : value;
}

/* a view of its own for one of the bloom's passes, into framebuffer over
rect (x, y, width, height) */
/* ---------- Halo 2's bloom (h2_bloom.c's halo_bloom_pass)

The OpenGL path's bloom_pass (d3d8_gl.c), drawn by bgfx: a Halo 2 level's
frame after the 3D and before the interface - the frame at 480 lines (at
its aspect), its bright part at a quarter of that (the mean of each four by
four, past the threshold, times four), blurred four times back and
forth with taps that widen by a quarter each pass, and laid over the frame
with Halo 2's screen blend (one minus the frame's color, plus one), twice
the brightness. Without it a Halo 2 level on bgfx had no bloom at all. The
shaders take their texels from xT0, as the copy's do; h2_bloom is the
taps' step (x, y) and the value (z): the threshold, the blur's weight or
the brightness */

static const char bg_h2_bloom_threshold_fragment_source[] =
	"in vec4 xT0;\n"
	"uniform sampler2D tex0;\n"
	"uniform vec4 h2_bloom;\n"
	"layout(location = 0) out vec4 fragment_color;\n"
	"void main()\n"
	"{\n"
	"\tvec2 uv = xT0.xy;\n"
	"\tvec3 sum = textureLod(tex0, uv + h2_bloom.xy, 0.0).rgb;\n"
	"\tsum += textureLod(tex0, uv + h2_bloom.xy * vec2(-1.0, 1.0), 0.0).rgb;\n"
	"\tsum += textureLod(tex0, uv + h2_bloom.xy * vec2(1.0, -1.0), 0.0).rgb;\n"
	"\tsum += textureLod(tex0, uv - h2_bloom.xy, 0.0).rgb;\n"
	"\tfragment_color = vec4(clamp((sum * 0.25 - vec3(h2_bloom.z)) * 4.0, 0.0, 1.0), 0.0);\n"
	"}\n";

static const char bg_h2_bloom_blur_fragment_source[] =
	"in vec4 xT0;\n"
	"uniform sampler2D tex0;\n"
	"uniform vec4 h2_bloom;\n"
	"layout(location = 0) out vec4 fragment_color;\n"
	"void main()\n"
	"{\n"
	"\tvec2 uv = xT0.xy;\n"
	"\tvec3 sum = textureLod(tex0, uv + h2_bloom.xy, 0.0).rgb;\n"
	"\tsum += textureLod(tex0, uv + h2_bloom.xy * vec2(-1.0, 1.0), 0.0).rgb;\n"
	"\tsum += textureLod(tex0, uv + h2_bloom.xy * vec2(1.0, -1.0), 0.0).rgb;\n"
	"\tsum += textureLod(tex0, uv - h2_bloom.xy, 0.0).rgb;\n"
	"\tfragment_color = vec4(sum * h2_bloom.z, 0.0);\n"
	"}\n";

static const char bg_h2_bloom_composite_fragment_source[] =
	"in vec4 xT0;\n"
	"uniform sampler2D tex0;\n"
	"uniform vec4 h2_bloom;\n"
	"layout(location = 0) out vec4 fragment_color;\n"
	"void main()\n"
	"{\n"
	"\tfragment_color = vec4(2.0 * h2_bloom.z * textureLod(tex0, xT0.xy, 0.0).rgb, 0.0);\n"
	"}\n";

static void bg_h2_bloom_textures_free(void)
{
	int index;

	if (BGFX_HANDLE_IS_VALID(bg.h2_bloom_copy))
		bgfx_destroy_texture(bg.h2_bloom_copy);
	bg.h2_bloom_copy = (bgfx_texture_handle_t)BGFX_INVALID_HANDLE;
	for (index = 0; index < 4; index++)
	{
		if (BGFX_HANDLE_IS_VALID(bg.h2_bloom_framebuffers[index]))
			bgfx_destroy_frame_buffer(bg.h2_bloom_framebuffers[index]);
		if (BGFX_HANDLE_IS_VALID(bg.h2_bloom_textures[index]))
			bgfx_destroy_texture(bg.h2_bloom_textures[index]);
		bg.h2_bloom_framebuffers[index] = (bgfx_frame_buffer_handle_t)BGFX_INVALID_HANDLE;
		bg.h2_bloom_textures[index] = (bgfx_texture_handle_t)BGFX_INVALID_HANDLE;
	}
}

/* the bloom's textures for a back buffer of this size and format, its
targets width x height (480) and their halves and quarters; FALSE if they
cannot be made (tried again when the size or format changes) */
static BOOL bg_h2_bloom_textures(unsigned long frame_width, unsigned long frame_height, bgfx_texture_format_t format,
	unsigned long width, unsigned long height)
{
	int index;
	BOOL same = bg.h2_bloom_width == frame_width && bg.h2_bloom_height == frame_height &&
		bg.h2_bloom_format == format;

	if (same && BGFX_HANDLE_IS_VALID(bg.h2_bloom_copy))
		return TRUE;
	if (same && bg.h2_bloom_failed)
		return FALSE;
	bg_h2_bloom_textures_free();
	bg.h2_bloom_width = frame_width;
	bg.h2_bloom_height = frame_height;
	bg.h2_bloom_format = format;
	bg.h2_bloom_failed = FALSE;
	bg.h2_bloom_copy = bgfx_create_texture_2d((uint16_t)frame_width, (uint16_t)frame_height, false, 1, format,
		BGFX_TEXTURE_BLIT_DST | BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP, NULL, 0);
	for (index = 0; BGFX_HANDLE_IS_VALID(bg.h2_bloom_copy) && index < 4; index++)
	{
		int shift = index == 0 ? 0 : index == 1 ? 1 : 2;
		unsigned long w = width >> shift, h = height >> shift;

		bg.h2_bloom_textures[index] = bgfx_create_texture_2d((uint16_t)(w > 1 ? w : 1), (uint16_t)(h > 1 ? h : 1), false, 1,
			BGFX_TEXTURE_FORMAT_BGRA8, BGFX_TEXTURE_RT | BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP, NULL, 0);
		if (BGFX_HANDLE_IS_VALID(bg.h2_bloom_textures[index]))
			bg.h2_bloom_framebuffers[index] = bgfx_create_frame_buffer_from_handles(1, &bg.h2_bloom_textures[index], false);
		if (!BGFX_HANDLE_IS_VALID(bg.h2_bloom_framebuffers[index]))
			break;
	}
	if (!BGFX_HANDLE_IS_VALID(bg.h2_bloom_copy) || index < 4)
	{
		bg_h2_bloom_textures_free();
		bg.h2_bloom_failed = TRUE;
		bg_log_once("Halo 2's bloom: its textures could not be made, no bloom at this size");
		return FALSE;
	}
	return TRUE;
}

/* one of the bloom's passes, in a view of its own: program into
framebuffer (width x height) from source, the taps' step and the value */
static void bg_h2_bloom_draw(int program, bgfx_frame_buffer_handle_t framebuffer, uint16_t width, uint16_t height,
	bgfx_texture_handle_t source, float step_x, float step_y, float value, uint64_t state)
{
	float uniform[4];

	bg_glow_view(framebuffer, 0, 0, width, height);
	uniform[0] = step_x;
	uniform[1] = step_y;
	uniform[2] = value;
	uniform[3] = 0.0f;
	bgfx_set_uniform(bg.h2_bloom, uniform, 1);
	bgfx_set_vertex_buffer(0, bg.full_quad, 0, 4);
	bgfx_set_texture(0, bg.samplers[0], source, BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP);
	bgfx_set_state(state | BGFX_STATE_PT_TRISTRIP, 0);
	bgfx_submit(bg.view, bg.h2_bloom_programs[program], 0, BGFX_DISCARD_ALL);
}

/* Halo 2's bloom over the frame (d3d8_gl.c's bloom_pass, its numbers):
a negative brightness draws the bloom alone, HALO_H2_BLOOM=2's debug view */
static void bg_h2_bloom(float threshold, float brightness)
{
	/* (h2_bloom.c: LIGHTING "max"'s wider blur, more passes) */
	extern float halo_bloom_spread;
	const float blur_amount = 3.992f * (halo_bloom_spread > 1.0f ? (halo_bloom_spread < 3.0f ? halo_bloom_spread : 3.0f) : 1.0f);
	static const float box_factor = 0.25f;
	struct bg_target *back_buffer;
	bgfx_frame_buffer_handle_t framebuffer;
	unsigned long frame_width, frame_height, width, height, small_width, small_height;
	int source, destination, pass, index;
	float step = 1.0f;

	if (!device.render_target || device.render_target->Data != device.back_buffer.Data)
		return;
	back_buffer = bg_target_get(&device.back_buffer);
	if (!back_buffer || !BGFX_HANDLE_IS_VALID(bg.full_quad) || !BGFX_HANDLE_IS_VALID(bg.h2_bloom))
		return;
	for (index = 0; index < 3; index++)
	{
		if (!BGFX_HANDLE_IS_VALID(bg.h2_bloom_programs[index]))
			return;
	}
	frame_width = back_buffer->pixel_width;
	frame_height = back_buffer->pixel_height;
	if (!frame_width || !frame_height)
		return;
	height = 480;
	width = ((unsigned long)(480.0f * (float)frame_width / (float)frame_height + 0.5f) + 3) & ~3ul;
	framebuffer = bg_framebuffer_get(back_buffer, NULL);
	if (!BGFX_HANDLE_IS_VALID(framebuffer) || !bg_h2_bloom_textures(frame_width, frame_height, back_buffer->format, width, height))
		return;
	/* (the copy's view, the 480 lines', the threshold's, the blurs and the
	composite; and the next draw's) */
	if (bg.view + 6 + (int)blur_amount >= BG_MAXIMUM_VIEWS)
	{
		bg_log_once("more views than a frame has");
		return;
	}
	small_width = width >> 2, small_height = height >> 2;
	if (bg.view_used)
	{
		bg.view++;
		bg.view_used = FALSE;
	}
	bgfx_set_view_mode(bg.view, BGFX_VIEW_MODE_SEQUENTIAL);
	bgfx_set_view_clear(bg.view, BGFX_CLEAR_NONE, 0, 1.0f, 0);
	bg_blit_2d(bg.view, bg.h2_bloom_copy, 0, back_buffer->texture, (uint16_t)frame_width, (uint16_t)frame_height);
	/* (the frame at 480 lines, as the Xbox drew it: four taps' mean, a
	quarter of a target's texel out) */
	bg_h2_bloom_draw(1, bg.h2_bloom_framebuffers[0], (uint16_t)width, (uint16_t)height, bg.h2_bloom_copy,
		0.25f / (float)width, 0.25f / (float)height, 0.25f, BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A);
	/* (its bright part at a quarter of that: render_filter_bloom's 160 x 120
	from 640 x 480 - four taps a texel of the 480 lines out, each between four
	texels, so the mean of the four by four the small texel covers, and only
	then past the threshold, times four. Past the threshold first, a sign's
	lit letters bloomed each by itself where the Xbox's block mean was under it) */
	bg_h2_bloom_draw(0, bg.h2_bloom_framebuffers[2], (uint16_t)small_width, (uint16_t)small_height, bg.h2_bloom_textures[0],
		1.0f / (float)width, 1.0f / (float)height, threshold, BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A);
	/* (the blur, back and forth) */
	source = 2, destination = 3;
	for (pass = 0; (float)pass < blur_amount; pass++)
	{
		int swap = source;

		bg_h2_bloom_draw(1, bg.h2_bloom_framebuffers[destination], (uint16_t)small_width, (uint16_t)small_height,
			bg.h2_bloom_textures[source], 0.5f * step / (float)small_width, 0.5f * step / (float)small_height, 0.25f,
			BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A);
		source = destination, destination = swap;
		step *= 1.0f + box_factor;
	}
	/* (over the frame, color only - the game keeps values of its own in
	destination alpha - with Halo 2's screen blend) */
	bg_h2_bloom_draw(2, framebuffer, (uint16_t)frame_width, (uint16_t)frame_height, bg.h2_bloom_textures[source],
		0.0f, 0.0f, brightness > 0.0f ? brightness : -brightness,
		BGFX_STATE_WRITE_RGB | (brightness > 0.0f ?
			BGFX_STATE_BLEND_FUNC(BGFX_STATE_BLEND_INV_DST_COLOR, BGFX_STATE_BLEND_ONE) : 0));
	bg.view_used = TRUE;
}

/* Halo 2's menus' blur of the frame so far (d3d8_gl.c's menu_blur_pass, its
numbers), with the bloom's textures and programs: the frame at 480 lines
(four corner taps' mean), stretched to half and a quarter, blurred `passes`
times with the bloom's widening taps, and stretched back over the whole
frame in its place, color only. Without it the screen under an Xbox dialog
stayed sharp on bgfx, and read through the dialog */
static void bg_h2_menu_blur(float passes)
{
	struct bg_target *back_buffer;
	bgfx_frame_buffer_handle_t framebuffer;
	unsigned long frame_width, frame_height, width, height, half_width, half_height, small_width, small_height;
	int source, destination, pass, index;
	float step = 1.0f;

	if (!device.render_target || device.render_target->Data != device.back_buffer.Data)
		return;
	back_buffer = bg_target_get(&device.back_buffer);
	if (!back_buffer || !BGFX_HANDLE_IS_VALID(bg.full_quad) || !BGFX_HANDLE_IS_VALID(bg.h2_bloom))
		return;
	for (index = 1; index < 3; index++)
	{
		if (!BGFX_HANDLE_IS_VALID(bg.h2_bloom_programs[index]))
			return;
	}
	frame_width = back_buffer->pixel_width;
	frame_height = back_buffer->pixel_height;
	if (!frame_width || !frame_height)
		return;
	height = 480;
	width = ((unsigned long)(480.0f * (float)frame_width / (float)frame_height + 0.5f) + 3) & ~3ul;
	framebuffer = bg_framebuffer_get(back_buffer, NULL);
	if (!BGFX_HANDLE_IS_VALID(framebuffer) || !bg_h2_bloom_textures(frame_width, frame_height, back_buffer->format, width, height))
		return;
	/* (the copy's view, the frame at 480 lines, two stretches, the blurs
	and the composite; and the next draw's) */
	if (passes > 16.0f)
		passes = 16.0f;
	if (bg.view + 7 + (int)passes >= BG_MAXIMUM_VIEWS)
	{
		bg_log_once("more views than a frame has");
		return;
	}
	half_width = width >> 1, half_height = height >> 1;
	small_width = width >> 2, small_height = height >> 2;
	if (bg.view_used)
	{
		bg.view++;
		bg.view_used = FALSE;
	}
	bgfx_set_view_mode(bg.view, BGFX_VIEW_MODE_SEQUENTIAL);
	bgfx_set_view_clear(bg.view, BGFX_CLEAR_NONE, 0, 1.0f, 0);
	bg_blit_2d(bg.view, bg.h2_bloom_copy, 0, back_buffer->texture, (uint16_t)frame_width, (uint16_t)frame_height);
	bg_h2_bloom_draw(1, bg.h2_bloom_framebuffers[0], (uint16_t)width, (uint16_t)height, bg.h2_bloom_copy,
		0.5f / (float)width, 0.5f / (float)height, 0.25f, BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A);
	bg_h2_bloom_draw(1, bg.h2_bloom_framebuffers[1], (uint16_t)half_width, (uint16_t)half_height, bg.h2_bloom_textures[0],
		0.0f, 0.0f, 0.25f, BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A);
	bg_h2_bloom_draw(1, bg.h2_bloom_framebuffers[2], (uint16_t)small_width, (uint16_t)small_height, bg.h2_bloom_textures[1],
		0.0f, 0.0f, 0.25f, BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A);
	source = 2, destination = 3;
	for (pass = 0; (float)pass < passes; pass++)
	{
		int swap = source;

		bg_h2_bloom_draw(1, bg.h2_bloom_framebuffers[destination], (uint16_t)small_width, (uint16_t)small_height,
			bg.h2_bloom_textures[source], 0.5f * step / (float)small_width, 0.5f * step / (float)small_height, 0.25f,
			BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A);
		source = destination, destination = swap;
		step *= 1.25f;
	}
	/* (in the frame's place: its color replaced, its alpha kept) */
	bg_h2_bloom_draw(2, framebuffer, (uint16_t)frame_width, (uint16_t)frame_height, bg.h2_bloom_textures[source],
		0.0f, 0.0f, 0.5f, BGFX_STATE_WRITE_RGB);
	bg.view_used = TRUE;
}

/* ---------- LIGHTING "max"'s corners' shade on a Halo 2 level
(h2_bloom.c's halo_occlusion_pass)

A shade from the depth buffer alone, laid over the frame before the bloom:
twelve taps on a spiral around each pixel, a world radius wide (its size on
the screen by the pixel's distance), each tap nearer than the pixel by more
than a little and less than the radius shading it. A tap much nearer (the
first-person weapon, a pillar in front) shades nothing, so nothing gets a
halo. Multiplied into the colour; the sky (depth 1) is left. The depth
buffer is made readable for it as for OpenSauce's post-processing
(bg_depth_readable), from the next frame on. h2_bloom: z near, z far, the
strength and the radius's pixels at a distance of one */

static const char bg_h2_occlusion_fragment_source[] =
	"in vec4 xT0;\n"
	"uniform sampler2D tex0;\n"
	"uniform vec4 h2_bloom;\n"
	"layout(location = 0) out vec4 fragment_color;\n"
	"float linear_depth(float d)\n"
	"{\n"
	"\treturn h2_bloom.x * h2_bloom.y / max(h2_bloom.y - d * (h2_bloom.y - h2_bloom.x), 1e-6);\n"
	"}\n"
	"void main()\n"
	"{\n"
	"\tvec2 texel = 1.0 / vec2(textureSize(tex0, 0));\n"
	"\tfloat d = textureLod(tex0, xT0.xy, 0.0).r;\n"
	"\tif (d >= 0.99999) { fragment_color = vec4(1.0); return; }\n"
	"\tfloat z = linear_depth(d);\n"
	"\tfloat radius = 0.25;\n"
	"\tfloat pixels = clamp(h2_bloom.w * radius / z, 3.0, 64.0);\n"
	"\tfloat spin = fract(sin(dot(floor(gl_FragCoord.xy), vec2(12.9898, 78.233))) * 43758.5453) * 6.2831853;\n"
	"\tfloat shade = 0.0;\n"
	"\tfor (int i = 0; i < 12; i++)\n"
	"\t{\n"
	"\t\tfloat t = (float(i) + 0.5) / 12.0;\n"
	"\t\tfloat a = spin + float(i) * 2.3999632;\n"
	"\t\tvec2 at = xT0.xy + vec2(cos(a), sin(a)) * (pixels * sqrt(t)) * texel;\n"
	"\t\tfloat nearer = z - linear_depth(textureLod(tex0, at, 0.0).r);\n"
	"\t\tshade += smoothstep(0.02 * radius, 0.3 * radius, nearer) * (1.0 - smoothstep(radius, 2.0 * radius, nearer));\n"
	"\t}\n"
	"\tshade = clamp(shade / 12.0, 0.0, 1.0);\n"
	"\tfragment_color = vec4(vec3(1.0 - h2_bloom.z * shade * shade * (3.0 - 2.0 * shade)), 1.0);\n"
	"}\n";

static void bg_h2_occlusion(float z_near, float z_far, float strength)
{
	struct bg_target *back_buffer, *depth;
	bgfx_frame_buffer_handle_t framebuffer;
	float uniform[4];

	if (!device.render_target || device.render_target->Data != device.back_buffer.Data)
		return;
	back_buffer = bg_target_get(&device.back_buffer);
	depth = bg_target_get(&device.depth_buffer);
	if (!back_buffer || !depth || !depth->depth || !BGFX_HANDLE_IS_VALID(bg.full_quad) || !BGFX_HANDLE_IS_VALID(bg.h2_bloom) ||
		!BGFX_HANDLE_IS_VALID(bg.h2_occlusion_program) || z_far <= z_near || z_near <= 0.0f)
	{
		return;
	}
	/* Forerunner multisampled depth is write-only. */
	if (depth->samples > 1)
	{
		bg_log_once("Halo 2 occlusion needs readable depth. Keeping the selected multisampling.");
		return;
	}
	if (depth->pixel_width != back_buffer->pixel_width || depth->pixel_height != back_buffer->pixel_height)
		return;
	framebuffer = bg_framebuffer_get(back_buffer, NULL);
	if (!BGFX_HANDLE_IS_VALID(framebuffer) || bg.view + 2 >= BG_MAXIMUM_VIEWS)
		return;
	if (bg.view_used)
	{
		bg.view++;
		bg.view_used = FALSE;
	}
	bg_glow_view(framebuffer, 0, 0, (uint16_t)back_buffer->pixel_width, (uint16_t)back_buffer->pixel_height);
	uniform[0] = z_near;
	uniform[1] = z_far;
	uniform[2] = strength > 1.0f ? 1.0f : strength;
	/* (the radius's pixels at a distance of one: about 0.7 of the height, a vertical field of view near 70 degrees) */
	uniform[3] = 0.7f * (float)back_buffer->pixel_height;
	bgfx_set_uniform(bg.h2_bloom, uniform, 1);
	bgfx_set_vertex_buffer(0, bg.full_quad, 0, 4);
	bgfx_set_texture(0, bg.samplers[0], depth->texture, BGFX_SAMPLER_POINT | BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP);
	bgfx_set_state(BGFX_STATE_WRITE_RGB | BGFX_STATE_PT_TRISTRIP |
		BGFX_STATE_BLEND_FUNC(BGFX_STATE_BLEND_ZERO, BGFX_STATE_BLEND_SRC_COLOR), 0);
	bgfx_submit(bg.view, bg.h2_occlusion_program, 0, BGFX_DISCARD_ALL);
	bg.view_used = TRUE;
}
#endif

static BOOL bg_initialize(void)
{
	unsigned long index;
	int width = 0, height = 0;
	static const unsigned int black = 0xff000000;

	/* (started already: the setup launcher draws with it before the
	device starts, xgpu_bgfx_launcher_frame) */
	if (bg.ready)
		return TRUE;

	bg.window = platform_sdl_window();
	bg.view = 0;
	bg.blit = (bgfx_program_handle_t)BGFX_INVALID_HANDLE;
	bg.copy = (bgfx_program_handle_t)BGFX_INVALID_HANDLE;
	bg.crt = (bgfx_program_handle_t)BGFX_INVALID_HANDLE;
	bg.post_texture = (bgfx_texture_handle_t)BGFX_INVALID_HANDLE;
	bg.post_framebuffer = (bgfx_frame_buffer_handle_t)BGFX_INVALID_HANDLE;
	bg.present_quad = (bgfx_dynamic_vertex_buffer_handle_t)BGFX_INVALID_HANDLE;
	bg.full_quad = (bgfx_vertex_buffer_handle_t)BGFX_INVALID_HANDLE;
	bg.overlay = (bgfx_program_handle_t)BGFX_INVALID_HANDLE;
	bg.capture = (bgfx_texture_handle_t)BGFX_INVALID_HANDLE;
#ifdef HALO_CAPTURE
	for (index = 0; index < 3; index++)
		bg.clip[index].texture = (bgfx_texture_handle_t)BGFX_INVALID_HANDLE;
#endif
	bg.framebuffer = (bgfx_frame_buffer_handle_t)BGFX_INVALID_HANDLE;
	bg.view_framebuffer = (bgfx_frame_buffer_handle_t)BGFX_INVALID_HANDLE;
	bg.loading_picture = (bgfx_texture_handle_t)BGFX_INVALID_HANDLE;
	bg.loading_width = bg.loading_height = 0;
	bg.frame = 1;
	SDL_GetWindowSizeInPixels(bg.window, &width, &height);

	{
		/* the renderer: Metal on macOS, Vulkan elsewhere; Direct3D 11 on
		Windows only with display.renderer = "d3d11", which is for testing.
		One that does not start leaves the game to OpenGL
		(platform_video_reopen_for_gl), with a fresh window */
		bgfx_renderer_type_t type;

#if defined(__APPLE__)
		type = BGFX_RENDERER_TYPE_METAL;
#elif defined(_WIN32)
#ifdef HALO_OPENXR
		/* Both headset families use one Vulkan/OpenXR device. Flat-screen
		   renderer selection is unchanged when VR is off. */
		type = vr_openxr_renderer_requested() ? BGFX_RENDERER_TYPE_VULKAN :
			strcmp(config_string("display.renderer"), "d3d11") == 0 ? BGFX_RENDERER_TYPE_DIRECT3D11 :
			BGFX_RENDERER_TYPE_VULKAN;
#else
		type = strcmp(config_string("display.renderer"), "d3d11") == 0 ? BGFX_RENDERER_TYPE_DIRECT3D11 :
			BGFX_RENDERER_TYPE_VULKAN;
#endif
#else
		type = BGFX_RENDERER_TYPE_VULKAN;
#endif
		if (!bg_start(type, width, height))
			return FALSE;
	}
	bg.window_width = width;
	bg.window_height = height;
	bg.reset_flags = bg_reset_flags();
	/* the border colors (bg_sampler_flags) */
	{
		static const float colors[3][4] = { { 0, 0, 0, 0 }, { 0, 0, 0, 1 }, { 1, 1, 1, 1 } };
		int color;

		for (color = 0; color < 3; color++)
			bgfx_set_palette_color(color, colors[color]);
	}
	{
		const bgfx_caps_t *caps = bgfx_get_caps();

		platform_log("bgfx: %s on %s (vendor %04x, device %04x), window %dx%d",
			bgfx_get_renderer_name(bgfx_get_renderer_type()), *bgfx_gpu_name ? bgfx_gpu_name : "an unnamed GPU",
			(unsigned)caps->vendorId, (unsigned)caps->deviceId, width, height);
	}

	glslang_initialize_process();
	bg_cache_start();
	{
		extern void (*cache_file_map_loaded_hook)(char const *map_name);

#if defined(HALO_HALO2) && !defined(HALO_GLES) && defined(HALO_SHADER_PREP)
		extern void (*halo_gpu_level_loading)(const char *name);
		halo_gpu_level_loading = bg_h2p_level_loading;
#endif
		cache_file_map_loaded_hook = bg_map_loaded;
	}

	bgfx_vertex_layout_begin(&bg.layout, BGFX_RENDERER_TYPE_NOOP);
	for (index = 0; index < XGPU_VERTEX_ATTRIBUTE_COUNT; index++)
		bgfx_vertex_layout_add(&bg.layout, (bgfx_attrib_t)index, 4, BGFX_ATTRIB_TYPE_FLOAT, false, false);
	bgfx_vertex_layout_end(&bg.layout);
	{
		unsigned char corners[4 * BG_VERTEX_BYTES];

		bg_quad_corners(corners, -1.0f, 1.0f);
		bg.full_quad = bgfx_create_vertex_buffer(bgfx_copy(corners, sizeof(corners)), &bg.layout, BGFX_BUFFER_NONE);
		bg.present_quad = bgfx_create_dynamic_vertex_buffer(4, &bg.layout, BGFX_BUFFER_NONE);
		/* (none written yet: bg_blit writes the first) */
		bg.present_quad_corner[0] = bg.present_quad_corner[1] = 0.0f;
	}
	for (index = 0; index < BG_UNIFORM_COUNT; index++)
		bg.uniforms[index] = bgfx_create_uniform(bg_uniform_sources[index].name, BGFX_UNIFORM_TYPE_VEC4,
			bg_uniform_sources[index].components == 1 ? 1 : bg_uniform_sources[index].count);
	for (index = 0; index < 4; index++)
	{
		char name[8];

		snprintf(name, sizeof(name), "tex%lu", index);
		bg.samplers[index] = bgfx_create_uniform(name, BGFX_UNIFORM_TYPE_SAMPLER, 1);
	}
	for (index = 0; index < NUMBER_OF_OPENSAUCE_MODEL_TEXTURES; index++)
	{
		char name[8];

		snprintf(name, sizeof(name), "os_tex%lu", index);
		bg.opensauce_samplers[index] = bgfx_create_uniform(name, BGFX_UNIFORM_TYPE_SAMPLER, 1);
	}
	for (index = 0; index < BG_QUERY_COUNT; index++)
		bg.queries[index] = bgfx_create_occlusion_query();
	bg_model_effects_start();
	/* what a stage without a texture samples: black, as OpenGL's unit
	without one */
	bg.blank = bgfx_create_texture_2d(1, 1, false, 1, BGFX_TEXTURE_FORMAT_BGRA8, BGFX_TEXTURE_NONE,
		bgfx_copy(&black, 4), 0);
	{
		static const unsigned int white = 0xffffffff;

		bg.white = bgfx_create_texture_2d(1, 1, false, 1, BGFX_TEXTURE_FORMAT_BGRA8, BGFX_TEXTURE_NONE,
			bgfx_copy(&white, 4), 0);
	}
	{
		unsigned int faces[6] = { black, black, black, black, black, black };

		bg.blank_cube = bgfx_create_texture_cube(1, false, 1, BGFX_TEXTURE_FORMAT_BGRA8, BGFX_TEXTURE_NONE,
			bgfx_copy(faces, sizeof(faces)), 0);
		bg.blank_volume = bgfx_create_texture_3d(1, 1, 1, false, BGFX_TEXTURE_FORMAT_BGRA8, BGFX_TEXTURE_NONE,
			bgfx_copy(&black, 4), 0);
	}
	{
		struct bg_shader *vertex = bg_shader_get(bg_blit_vertex_source, FALSE, 0, "blit vertex", TRUE);
		struct bg_shader *fragment = bg_shader_get(bg_blit_fragment_source, TRUE, 0, "blit pixel", TRUE);

		if (!vertex->failed && !fragment->failed)
			bg.blit = bgfx_create_program(vertex->shader, fragment->shader, false);
	bg.glow = (bgfx_uniform_handle_t)BGFX_INVALID_HANDLE;
	bg.glow_copy = (bgfx_texture_handle_t)BGFX_INVALID_HANDLE;
	bg.glow_failed = FALSE;
	for (index = 0; index < 4; index++)
		bg.glow_programs[index] = (bgfx_program_handle_t)BGFX_INVALID_HANDLE;
	for (index = 0; index < BG_GLOW_LEVELS; index++)
	{
		bg.glow_levels[index] = (bgfx_texture_handle_t)BGFX_INVALID_HANDLE;
		bg.glow_framebuffers[index] = (bgfx_frame_buffer_handle_t)BGFX_INVALID_HANDLE;
	}
		bg.glow = bgfx_create_uniform("glow", BGFX_UNIFORM_TYPE_VEC4, 1);
		/* display.glow's (bg_glow) */
		{
			static const char *const glow_sources[4] =
			{
				bg_glow_bright_fragment_source, bg_glow_down_fragment_source, bg_glow_up_fragment_source,
				bg_glow_combine_fragment_source
			};
			static const char *const glow_names[4] =
			{
				"glow threshold pixel", "glow down pixel", "glow up pixel", "glow combine pixel"
			};
			int glow_index;

			for (glow_index = 0; glow_index < 4; glow_index++)
			{
				fragment = bg_shader_get(glow_sources[glow_index], TRUE, 0, glow_names[glow_index], TRUE);
				if (!vertex->failed && !fragment->failed)
					bg.glow_programs[glow_index] = bgfx_create_program(vertex->shader, fragment->shader, false);
			}
		}
#if defined(HALO_HALO2) && !defined(HALO_GLES)
	bg.h2_bloom = (bgfx_uniform_handle_t)BGFX_INVALID_HANDLE;
	bg.h2_bloom_copy = (bgfx_texture_handle_t)BGFX_INVALID_HANDLE;
	bg.h2_bloom_failed = FALSE;
	bg.h2_bloom_width = bg.h2_bloom_height = 0;
	for (index = 0; index < 3; index++)
		bg.h2_bloom_programs[index] = (bgfx_program_handle_t)BGFX_INVALID_HANDLE;
	bg.h2_occlusion_program = (bgfx_program_handle_t)BGFX_INVALID_HANDLE;
	for (index = 0; index < 4; index++)
	{
		bg.h2_bloom_textures[index] = (bgfx_texture_handle_t)BGFX_INVALID_HANDLE;
		bg.h2_bloom_framebuffers[index] = (bgfx_frame_buffer_handle_t)BGFX_INVALID_HANDLE;
	}
		/* (and Halo 2's bloom's, bg_h2_bloom) */
		bg.h2_bloom = bgfx_create_uniform("h2_bloom", BGFX_UNIFORM_TYPE_VEC4, 1);
		/* Halo 2's bloom's (bg_h2_bloom) */
		{
			static const char *const h2_bloom_sources[3] =
			{
				bg_h2_bloom_threshold_fragment_source, bg_h2_bloom_blur_fragment_source,
				bg_h2_bloom_composite_fragment_source
			};
			static const char *const h2_bloom_names[3] =
			{
				"Halo 2 bloom threshold pixel", "Halo 2 bloom blur pixel", "Halo 2 bloom composite pixel"
			};
			int h2_bloom_index;

			for (h2_bloom_index = 0; h2_bloom_index < 3; h2_bloom_index++)
			{
				fragment = bg_shader_get(h2_bloom_sources[h2_bloom_index], TRUE, 0, h2_bloom_names[h2_bloom_index], TRUE);
				if (!vertex->failed && !fragment->failed)
					bg.h2_bloom_programs[h2_bloom_index] = bgfx_create_program(vertex->shader, fragment->shader, false);
			}
		}
		fragment = bg_shader_get(bg_h2_occlusion_fragment_source, TRUE, 0, "Halo 2 corners' shade pixel", TRUE);
		if (!vertex->failed && !fragment->failed)
			bg.h2_occlusion_program = bgfx_create_program(vertex->shader, fragment->shader, false);
#endif
		fragment = bg_shader_get(bg_copy_fragment_source, TRUE, 0, "copy pixel", TRUE);
		if (!vertex->failed && !fragment->failed)
			bg.copy = bgfx_create_program(vertex->shader, fragment->shader, false);
		bg.output_gamma = bgfx_create_uniform("output_gamma", BGFX_UNIFORM_TYPE_VEC4, 1);
		bg.fxaa_metrics = bgfx_create_uniform("metrics", BGFX_UNIFORM_TYPE_VEC4, 1);
		bg.fxaa_bounds = bgfx_create_uniform("bounds", BGFX_UNIFORM_TYPE_VEC4, 1);
		bg.fxaa_sampler = bgfx_create_uniform("color_texture", BGFX_UNIFORM_TYPE_SAMPLER, 1);
		for (index = 0; index < 3; index++)
		{
			char name[24];

			snprintf(name, sizeof(name), "crt_parameters%lu", index + 1);
			bg.crt_parameters[index] = bgfx_create_uniform(name, BGFX_UNIFORM_TYPE_VEC4, 1);
		}
		fragment = bg_shader_get(bg_crt_fragment_source, TRUE, 0, "CRT filter pixel", TRUE);
		if (!vertex->failed && !fragment->failed)
			bg.crt = bgfx_create_program(vertex->shader, fragment->shader, false);
	}

	/* (gl_initialize's: the guest memory writes that make textures stale,
	the attributes' w, and the debug settings) */
	for (index = 0; index < XGPU_VERTEX_ATTRIBUTE_COUNT; index++)
		device.attributes[index][3] = 1.0f;
	memory_watch_initialize();
	debug_settings.statistics = config_boolean("debug.gpu_stats");
	halo_screen_width();
#if defined(HALO_HALO2) && !defined(HALO_GLES)
	bg.h2u = bgfx_create_uniform("h2u", BGFX_UNIFORM_TYPE_VEC4, BG_H2_UNIFORMS);
	for (index = 0; index < BG_STAGES - 4; index++)
	{
		char name[8];

		snprintf(name, sizeof(name), "tex%lu", index + 4);
		bg.material_samplers[index] = bgfx_create_uniform(name, BGFX_UNIFORM_TYPE_SAMPLER, 1);
	}
	bg_h2_install();
	if (bg.wide_targets)
		bg_h3f_programs_make();
	bg_h3fo_make();
	bg_h3m_install();
#endif
	bg.ready = TRUE;
	bgfx_set_view_mode(0, BGFX_VIEW_MODE_SEQUENTIAL);
	return TRUE;
}

#if defined(HALO_HALO2) && !defined(HALO_GLES)
#include "h3_frame_bgfx.inl"
#include "h3_foliage_bgfx.inl"
/* its material passes, its water */
#include "h3_materials_bgfx.inl"
/* Forerunner's existing decoder also handles compressed DXT levels. */
#define bg_texture_decode xgpu_texture_decode_level
#include "h3_water_bgfx.inl"
#undef bg_texture_decode
#endif
