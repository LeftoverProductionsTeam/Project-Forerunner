/* Private OpenRemix direct SDK preview. Build with the pinned OpenRemix headers. */
#if defined(_WIN32) && defined(HALO_64BIT) && !defined(HALO_SERVER)
#include "cseries.h"
#ifdef HALO_OPENREMIX_SDK
#include <stdint.h>
#include "pathtrace_provider.h"
#include "pathtrace_scene.h"
#ifdef HALO_BGFX
#include "mcc_texture_cache.h"
#include "../src/mcc_texture_bridge.h"
#endif
#include "bitmaps/bitmap_group.h"
#include "bitmaps/bitmap_group_lookup.h"
#include "bitmaps/bitmaps_sampling.h"
#include "bitmaps/bitmaps.h"
#include "cache/cache_files.h"
#include "cache/texture_cache.h"
#include "game/game.h"
#include "game/game_globals.h"
#include "game/players.h"
#include "camera/director.h"
#include "objects/object_lights.h"
#include "physics/collisions.h"
#include "rasterizer/rasterizer.h"
#include "rasterizer/rasterizer_lights.h"
#include "rasterizer/rasterizer_swizzle.h"
#include "render/render.h"
#include "render/render_cameras.h"
#include "render/render_sky_lighting.h"
#include "scenario/scenario.h"
#include "shaders/shader_definitions.h"
#include "shaders/shaders.h"
#include "structures/structure_bsp_definitions.h"

#define REMIX_WINAPI_NO_INCLUDE
#define REMIX_WINAPI_NO_LIBRARY_LOADER
#include <remix/remix_editor_ext.h>
#include <remix/remix_native_ext.h>
#include <remix/remix_reconstruction_ext.h>

/* Forerunner patch 0014 extends the 0013 SDK without changing its tables.
 * The provider capability bit, never the header alone, enables the chain. */
#if defined(REMIXAPI_STRUCT_TYPE_MATERIAL_SPECULAR_MASK_REPEAT_EXT) && !defined(REMIXAPI_STRUCT_TYPE_MATERIAL_SPECULAR_TINT_EXT)
#define REMIXAPI_BACKEND_SPECULAR_TINT_BIT_EXT 0x100000u
#define REMIXAPI_STRUCT_TYPE_MATERIAL_SPECULAR_TINT_EXT ((remixapi_StructType)0x7fff1044)
typedef struct remixapi_MaterialSpecularTintEXT {
  remixapi_StructType sType;
  const void *pNext;
  float perpendicular[3];
  float parallel[3];
} remixapi_MaterialSpecularTintEXT;
#endif
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

/* Use real Win32 symbols for the opaque external GPU handles. */
#undef CloseHandle
#undef GetLastError
__declspec(dllimport) int __stdcall CloseHandle(void *);
__declspec(dllimport) unsigned long __stdcall GetLastError(void);
__declspec(dllimport) remixapi_HMODULE __stdcall LoadLibraryExA(const char *, void *, unsigned long);
__declspec(dllimport) remixapi_loader_PROC __stdcall GetProcAddress(remixapi_HMODULE, const char *);
__declspec(dllimport) int __stdcall FreeLibrary(remixapi_HMODULE);
__declspec(dllimport) unsigned long __stdcall GetFullPathNameA(const char *, unsigned long, char *, char **);

extern const char *config_string(const char *name);
extern int config_boolean(const char *name);
extern long config_integer(const char *name);
extern void platform_log(const char *format, ...);

enum
{
	maximum_preview_material_sections = 1024,
	maximum_preview_auxiliary_bitmaps = 128,
	maximum_preview_texture_side = 1024,
	maximum_preview_texture_bytes = 32 * 1024 * 1024,
	preview_texture_layer_reserve = 2 * 1024 * 1024,
	maximum_preview_local_lights = MAXIMUM_LIGHTS_PER_WINDOW,
	maximum_preview_fixture_triangles = 512
};

#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_DETAIL_EXT
enum preview_bitmap_role
{
	_preview_baked_chart,
	_preview_color_detail,
	_preview_normal,
	_preview_specular_mask
};

struct preview_detail_bitmap
{
	struct bitmap_data *bitmap;
	enum preview_bitmap_role role;
	remixapi_TextureHandle handle;
	uint64_t hash;
};
#endif

struct preview_texture_layers
{
	struct bitmap_data *detail[3];
	struct bitmap_data *bump;
};

struct preview_texture
{
	long group, detail_shader;
	short page;
	int generate_base_mips, alpha_tested;
	unsigned int width, height;
	struct shader_environment_detail detail;
	struct preview_texture_layers layers;
#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_DETAIL_EXT
	short detail_bitmap[3];
	short bump_bitmap;
	float detail_repeat[3][2];
#endif
	struct bitmap_data *bitmap;
	const struct preview_texture *shared_base;
	const void *mcc_resource;
	unsigned int mip, maximum_mip;
	short native_level;
	remixapi_TextureHandle handle;
	remixapi_MaterialHandle material[2];
	float roughness, metallic;
	int terrain;
	uint64_t hash;
};

typedef remixapi_ErrorCode (REMIXAPI_PTR *reconstruction_diagnostics_fn)(remixapi_ReconstructionDiagnosticsEXT *);

static struct
{
	remixapi_HMODULE module;
	remixapi_Interface api;
	PFN_remixapi_GetBackendCapabilitiesEXT capabilities;
	reconstruction_diagnostics_fn reconstruction;
	PFN_remixapi_GetDenoisingStatisticsEXT temporal_statistics;
	unsigned int temporal_readback_frames;
#ifdef REMIXAPI_EDITOR_SHARED_FRAME_WIN32_QUEUED
	PFN_remixapi_GetFramePerformanceEXT frame_performance;
	long hitch_threshold_ms;
#endif
	int fsr_reported;
	int unavailable_reported;
	remixapi_MaterialHandle material;
	remixapi_LightHandle sunlight, ambient;
	struct preview_local_light
	{
		remixapi_LightHandle handle;
		remixapi_LightInfoSphereEXT sphere;
		remixapi_Float3D radiance;
		long source;
	} local_lights[maximum_preview_local_lights];
	unsigned int local_light_count;
#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_DETAIL_EXT
	struct preview_detail_bitmap detail_bitmaps[maximum_preview_auxiliary_bitmaps];
	unsigned int detail_bitmap_count;
#endif
#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_BAKED_IRRADIANCE_EXT
	struct
	{
		long shader;
		short chart, diffuse;
		remixapi_MaterialHandle handle;
	} baked_materials[maximum_preview_material_sections];
	unsigned int baked_material_count;
#endif
	unsigned int baked_sections, fixture_sections, fixture_triangles, generated_base_mips;
	float fixture_weight;
	int baked_supported, baked_scene, zombie_outdoors, indirect_light;
	int denoiser_supported, default_samples;
#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_NORMAL_REPEAT_EXT
	int bump_supported;
	int layer_gloss_supported;
	int specular_mask_supported;
	unsigned int bump_textures, specular_mask_textures;
#endif
	int specular_tint_supported, composite_reported;
	unsigned int tinted_materials;
	char samples_setting[8];
	remixapi_MeshHandle mesh;
	int bsp_double_sided;
#ifdef REMIXAPI_SCENE_INSTANCE_TRANSFORM_EXT
	PFN_remixapi_AddSceneInstancesEXT add_scene_instances;
	PFN_remixapi_DrawSceneInstancesEXT draw_scene_instances;
	PFN_remixapi_RemoveSceneInstancesEXT remove_scene_instances;
	uint64_t scene_instance;
#endif
	struct preview_texture textures[maximum_preview_material_sections];
	struct
	{
		long shader;
		const struct preview_texture *texture;
		int alpha_tested;
		remixapi_MaterialHandle handle;
	} emitters[maximum_preview_material_sections];
	unsigned int texture_count, texture_bytes, mipmapped_textures, texture_levels, emitter_count, layered_textures, masked_materials;
	const struct structure_bsp *structure;
	char map[128];
	short bsp, sky;
	long lightmap_group, lightmap_count;
	uintptr_t lightmap_table;
	struct render_sky_outdoor_lighting sky_lighting;
	long last_tick;
	unsigned long long mesh_generation, history_generation;
	unsigned long camera_epoch;
	int started, submitted, warming_reported, sky_available, scene_unlit, native_only;
	int history_pending;
} preview;

typedef int (REMIXAPI_CALL *win32_configure_frame)(remixapi_EditorSharedFrameWin32 *);

static int status(remixapi_ErrorCode result, const char *action)
{
	if (result != REMIXAPI_ERROR_CODE_SUCCESS)
		platform_log("OpenRemix preview: %s failed (%d)", action, (int)result);
	return result == REMIXAPI_ERROR_CODE_SUCCESS;
}

static int query_pathtrace_backend(remixapi_BackendCapabilitiesEXT *capabilities)
{
	capabilities->structSize = sizeof(*capabilities);
	if (!status(preview.capabilities(capabilities), "query active backend"))
		return FALSE;
	if (capabilities->unavailableReason[0] && !preview.unavailable_reported)
	{
		preview.unavailable_reported = TRUE;
		platform_log("OpenRemix preview: path tracing status: %.255s", capabilities->unavailableReason);
	}
	if (capabilities->supportedBackends & (1u << REMIXAPI_RENDER_BACKEND_PATHTRACE_EXT))
		return TRUE;
	platform_log("OpenRemix preview: the provider GPU does not support path tracing");
	return FALSE;
}

static int present_world_frame(void)
{
	if (!status(preview.api.Present(NULL), "render shared frame"))
		return FALSE;
#ifdef REMIXAPI_EDITOR_SHARED_FRAME_WIN32_QUEUED
	if (preview.frame_performance && preview.hitch_threshold_ms > 0)
	{
		remixapi_FramePerformanceEXT stats = {0};
		stats.structSize = sizeof(stats);
		if (preview.frame_performance(&stats) == REMIXAPI_ERROR_CODE_SUCCESS &&
			stats.presentMilliseconds >= preview.hitch_threshold_ms)
		{
			platform_log("OpenRemix preview: slow frame in %s BSP %d %.1f ms (scene %.1f, record %.1f, fence %.1f)",
				preview.map, preview.bsp, stats.presentMilliseconds, stats.sceneMilliseconds,
				stats.recordMilliseconds, stats.fenceMilliseconds);
		}
	}
#endif
	return TRUE;
}

static void report_reconstruction(void)
{
	remixapi_ReconstructionDiagnosticsEXT diagnostics = {0};
	int report;

	if (!preview.reconstruction)
		return;
	diagnostics.structSize = sizeof(diagnostics);
	if (preview.reconstruction(&diagnostics) != REMIXAPI_ERROR_CODE_SUCCESS || diagnostics.version != 1)
		return;
	if (diagnostics.activeBackend == 1 && diagnostics.evaluatedFrames)
		report = 1;
	else if (diagnostics.requestedMode == 2 && diagnostics.fallbackReason[0])
		report = -1;
	else
		return;
	if (report == preview.fsr_reported)
		return;
	preview.fsr_reported = report;
	if (report > 0)
	{
		platform_log("OpenRemix preview: FSR 3.1 active at %ux%u -> %ux%u",
			diagnostics.renderWidth, diagnostics.renderHeight, diagnostics.displayWidth, diagnostics.displayHeight);
	}
	else
		platform_log("OpenRemix preview: FSR 3.1 fallback to native: %.255s", diagnostics.fallbackReason);
}

static void report_temporal_filtering(void)
{
	remixapi_DenoisingStatisticsEXT stats = {0};

	if (!preview.temporal_statistics || ++preview.temporal_readback_frames != 16)
		return;
	stats.structSize = sizeof(stats);
	if (preview.temporal_statistics(&stats) == REMIXAPI_ERROR_CODE_SUCCESS)
		platform_log("OpenRemix preview: temporal filtering requested %u, active %u, history %llu frames, resets %llu, NRD active %u",
			stats.requestedTaa, stats.activeTaa, (unsigned long long)stats.historyFrames,
			(unsigned long long)stats.historyResets, stats.activeDenoiser);
}

void pathtrace_provider_close_handles(struct win32_shared_frame_description *description)
{
	if (description->memory_handle) CloseHandle(description->memory_handle);
	if (description->ready_handle) CloseHandle(description->ready_handle);
	if (description->released_handle) CloseHandle(description->released_handle);
	description->memory_handle = NULL;
	description->ready_handle = NULL;
	description->released_handle = NULL;
}

static void retire_bsp(void)
{
	unsigned int i;

#ifdef REMIXAPI_SCENE_INSTANCE_TRANSFORM_EXT
	if (preview.scene_instance)
	{
		status(preview.remove_scene_instances(&preview.scene_instance, 1), "remove resident BSP placement");
		preview.scene_instance = 0;
	}
#endif
	if (preview.mesh)
		preview.api.DestroyMesh(preview.mesh);
	preview.mesh = NULL;
	for (i = 0; i < preview.emitter_count; i++)
		if (preview.emitters[i].handle) preview.api.DestroyMaterial(preview.emitters[i].handle);
	for (i = 0; i < preview.texture_count; i++)
	{
		struct preview_texture *texture = &preview.textures[i];
		if (texture->material[0]) preview.api.DestroyMaterial(texture->material[0]);
		if (texture->material[1]) preview.api.DestroyMaterial(texture->material[1]);
	}
	for (i = 0; i < preview.local_light_count; ++i)
		if (preview.local_lights[i].handle) preview.api.DestroyLight(preview.local_lights[i].handle);
	preview.local_light_count = 0;
#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_BAKED_IRRADIANCE_EXT
	for (i = 0; i < preview.baked_material_count; ++i)
		if (preview.baked_materials[i].handle) preview.api.DestroyMaterial(preview.baked_materials[i].handle);
	preview.baked_material_count = 0;
#endif
	for (i = 0; i < preview.texture_count; ++i)
	{
		const struct preview_texture *texture = &preview.textures[i];
		if (texture->handle && !texture->shared_base) preview.api.DestroyTexture(texture->handle);
	}
	preview.baked_sections = 0;
	preview.fixture_sections = 0;
	preview.generated_base_mips = 0;
	preview.fixture_triangles = 0;
#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_NORMAL_REPEAT_EXT
	preview.bump_textures = preview.specular_mask_textures = 0;
#endif
	preview.fixture_weight = 0.0f;
#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_DETAIL_EXT
	for (i = 0; i < preview.detail_bitmap_count; ++i)
		preview.api.DestroyTexture(preview.detail_bitmaps[i].handle);
	preview.detail_bitmap_count = 0;
#endif
	preview.texture_count = preview.texture_bytes = preview.mipmapped_textures = preview.texture_levels = preview.emitter_count = 0;
	preview.layered_textures = preview.masked_materials = preview.tinted_materials = 0;
	preview.composite_reported = FALSE;
}

void pathtrace_provider_invalidate_scene(void)
{
	preview.structure = NULL;
}

void pathtrace_provider_close(void)
{
	if (preview.started)
	{
		retire_bsp();
		if (preview.sunlight) preview.api.DestroyLight(preview.sunlight);
		if (preview.ambient) preview.api.DestroyLight(preview.ambient);
		if (preview.material) preview.api.DestroyMaterial(preview.material);
		preview.api.Shutdown();
	}
	if (preview.module)
		FreeLibrary(preview.module);
	memset(&preview, 0, sizeof(preview));
}

int pathtrace_provider_open(const char *path, unsigned int width, unsigned int height,
	int indirect_light, const char *fsr, long samples, long hitch_threshold, int temporal,
	struct win32_shared_frame_description *description)
{
	remixapi_InitializeLibraryInfo library = {0};
	remixapi_EditorStartupEXT editor = {0};
	remixapi_StartupInfo startup = {0};
	remixapi_EditorSharedFrameWin32 frame = {0};
	remixapi_BackendCapabilitiesEXT capabilities = {0};
	remixapi_MaterialInfoOpaqueEXT opaque = {0};
	remixapi_MaterialInfo material = {0};
	PFN_remixapi_InitializeLibrary initialize;
	PFN_remixapi_GetDenoisingCapabilitiesEXT get_denoising_capabilities;
	win32_configure_frame configure;
	char full_path[1024];
	int want_fsr = !strcmp(fsr, "quality") || !strcmp(fsr, "balanced") || !strcmp(fsr, "performance");
	unsigned long length = GetFullPathNameA(path, sizeof(full_path), full_path, NULL);

	if (!length || length >= sizeof(full_path))
		return FALSE;
	preview.module = LoadLibraryExA(full_path, NULL,
		REMIX_WINAPI_LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | REMIX_WINAPI_LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
	if (!preview.module)
	{
		platform_log("OpenRemix preview: provider library could not load (%lu)", GetLastError());
		return FALSE;
	}
	initialize = (PFN_remixapi_InitializeLibrary)GetProcAddress(preview.module, "remixapi_InitializeLibrary");
	configure = (win32_configure_frame)GetProcAddress(preview.module, "remixapi_EditorConfigureSharedFrameWin32");
	preview.capabilities = (PFN_remixapi_GetBackendCapabilitiesEXT)GetProcAddress(preview.module, "remixapi_GetBackendCapabilitiesEXT");
	if (!initialize || !configure || !preview.capabilities)
		return FALSE;

	library.sType = REMIXAPI_STRUCT_TYPE_INITIALIZE_LIBRARY_INFO;
	library.version = REMIXAPI_VERSION_MAKE(REMIXAPI_VERSION_MAJOR, REMIXAPI_VERSION_MINOR, REMIXAPI_VERSION_PATCH);
	if (!status(initialize(&library, &preview.api), "initialize") ||
		!preview.api.Startup || !preview.api.Shutdown || !preview.api.SetConfigVariable ||
		!preview.api.CreateMaterial || !preview.api.DestroyMaterial ||
		!preview.api.CreateTexture || !preview.api.DestroyTexture ||
		!preview.api.CreateLight || !preview.api.DrawLightInstance || !preview.api.DestroyLight ||
		!preview.api.CreateMeshBatched || !preview.api.DrawInstance || !preview.api.DestroyMesh ||
		!preview.api.SetupCamera || !preview.api.Present)
		return FALSE;
	editor.sType = REMIXAPI_STRUCT_TYPE_EDITOR_STARTUP_EXT;
	editor.version = 1;
	editor.headless = editor.disableProfiles = editor.disableMods = 1;
	startup.sType = REMIXAPI_STRUCT_TYPE_STARTUP_INFO;
	startup.pNext = &editor;
	platform_log("OpenRemix preview: starting the direct provider");
	if (!status(preview.api.Startup(&startup), "start"))
		return FALSE;
	preview.started = TRUE;
#ifdef REMIXAPI_EDITOR_SHARED_FRAME_WIN32_QUEUED
	preview.hitch_threshold_ms = hitch_threshold;
	if (preview.hitch_threshold_ms > 0)
		preview.frame_performance = (PFN_remixapi_GetFramePerformanceEXT)GetProcAddress(preview.module,
			"remixapi_GetFramePerformanceEXT");
#endif
	if (!query_pathtrace_backend(&capabilities))
		return FALSE;
#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_BAKED_IRRADIANCE_EXT
	preview.baked_supported = (capabilities.supportedBackends & REMIXAPI_BACKEND_BAKED_IRRADIANCE_BIT_EXT) != 0;
#ifdef REMIXAPI_BACKEND_LAYER_GLOSS_BIT_EXT
	preview.layer_gloss_supported = (capabilities.supportedBackends & REMIXAPI_BACKEND_LAYER_GLOSS_BIT_EXT) != 0;
#endif
#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_NORMAL_REPEAT_EXT
	preview.bump_supported = (capabilities.supportedBackends & REMIXAPI_BACKEND_REPEATED_NORMAL_BIT_EXT) != 0;
#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_SPECULAR_MASK_REPEAT_EXT
	preview.specular_mask_supported = (capabilities.supportedBackends & REMIXAPI_BACKEND_SPECULAR_MASK_BIT_EXT) != 0;
#endif
#endif
#endif
#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_SPECULAR_TINT_EXT
	preview.specular_tint_supported = (capabilities.supportedBackends & REMIXAPI_BACKEND_SPECULAR_TINT_BIT_EXT) != 0;
#endif
	preview.temporal_statistics = (PFN_remixapi_GetDenoisingStatisticsEXT)GetProcAddress(preview.module,
		"remixapi_GetDenoisingStatisticsEXT");
#ifdef REMIXAPI_SCENE_INSTANCE_TRANSFORM_EXT
	preview.add_scene_instances = (PFN_remixapi_AddSceneInstancesEXT)GetProcAddress(preview.module,
		"remixapi_AddSceneInstancesEXT");
	preview.draw_scene_instances = (PFN_remixapi_DrawSceneInstancesEXT)GetProcAddress(preview.module,
		"remixapi_DrawSceneInstancesEXT");
	preview.remove_scene_instances = (PFN_remixapi_RemoveSceneInstancesEXT)GetProcAddress(preview.module,
		"remixapi_RemoveSceneInstancesEXT");
#endif
	if (want_fsr)
	{
		preview.reconstruction = (reconstruction_diagnostics_fn)GetProcAddress(preview.module,
			"remixapi_GetReconstructionDiagnosticsEXT");
		if (!preview.reconstruction)
		{
			platform_log("OpenRemix preview: FSR 3.1 diagnostics unavailable, using native resolution");
			want_fsr = FALSE;
		}
	}
	else if (strcmp(fsr, "off"))
		platform_log("OpenRemix preview: invalid FSR 3.1 setting, using native resolution");
	if (want_fsr && !status(preview.api.SetConfigVariable("rtx.native.pathtrace.fsrQuality", fsr), "set FSR 3.1 quality"))
	{
		preview.reconstruction = NULL;
		want_fsr = FALSE;
	}
	/* Give the traced diffuse bounce a readable amount of fill while retaining
	 * the same exposure, sky and direct lights in both tracing modes. */
	if (indirect_light)
		status(preview.api.SetConfigVariable("rtx.native.pathtrace.diffuseBounceGain", "1.85"), "set diffuse bounce gain");
	preview.indirect_light = indirect_light;
	preview.default_samples = samples == 0;
	/* FSR traces fewer input pixels. Spend part of that saving on variance
	 * reduction while preserving explicit diagnostic sample counts. */
	samples = samples == 0 ? (want_fsr && indirect_light ? 4 : 2) : PIN(samples, 1, 16);
	snprintf(preview.samples_setting, sizeof(preview.samples_setting), "%ld", samples);
	/* Zero indirect bounces keeps the primary and direct-light shadow rays.
	 * Two indirect bounces keep traced color transfer with a bounded cost. */
	if (!status(preview.api.SetConfigVariable("rtx.native.backend", "pathtrace"), "select traced rendering") ||
		/* A skylit BSP can also contain rooms with small, nearby fixtures.
		 * Sample their solid angle without adding shadow rays. */
		!status(preview.api.SetConfigVariable("rtx.native.pathtrace.emissiveSolidAngleSampling", "1"),
			"sample nearby area lights") ||
		!status(preview.api.SetConfigVariable("rtx.native.pathtrace.localDirectClamp", "4.0"), "limit direct light outliers") ||
		!status(preview.api.SetConfigVariable("rtx.native.pathtrace.indirectClamp", "1.5"), "limit bounce light outliers") ||
		!status(preview.api.SetConfigVariable("rtx.native.pathtrace.bounces", indirect_light ? "2" : "0"),
			"set indirect lighting depth") ||
		!status(preview.api.SetConfigVariable("rtx.native.pathtrace.primaryVisibility", "ray"), "trace primary visibility") ||
		!status(preview.api.SetConfigVariable("rtx.native.pathtrace.autoExposure", "0"), "fix exposure") ||
		!status(preview.api.SetConfigVariable("rtx.native.pathtrace.exposure", "0.86"), "set exposure") ||
		!status(preview.api.SetConfigVariable("rtx.native.pathtrace.bloom", "0"), "disable provider bloom") ||
		!status(preview.api.SetConfigVariable("rtx.native.pathtrace.samples", preview.samples_setting), "set samples per pixel") ||
		!status(preview.api.SetConfigVariable("rtx.native.pathtrace.upscaler", want_fsr ? "fsr31" : "off"),
			"select reconstruction mode") ||
		!status(preview.api.SetConfigVariable("rtx.native.pathtrace.taa",
			temporal ? "1" : "0"), "set native temporal filtering") ||
		!status(preview.api.SetConfigVariable("rtx.native.pathtrace.denoiser", "off"), "disable high-cost denoising"))
		return FALSE;

	opaque.sType = REMIXAPI_STRUCT_TYPE_MATERIAL_INFO_OPAQUE_EXT;
	opaque.albedoConstant = (remixapi_Float3D){0.7f, 0.65f, 0.56f};
	opaque.opacityConstant = 1.0f;
	opaque.roughnessConstant = 0.85f;
	opaque.alphaTestType = 7;
	material.sType = REMIXAPI_STRUCT_TYPE_MATERIAL_INFO;
	material.pNext = &opaque;
	material.hash = 0x201;
	if (!status(preview.api.CreateMaterial(&material, &preview.material), "create preview material"))
		return FALSE;

	frame.version = 1;
	frame.width = width;
	frame.height = height;
	platform_log("OpenRemix preview: exporting %ux%u at %ld samples per pixel per frame (%s)",
		width, height, samples, want_fsr ? fsr : "native resolution");
#ifdef REMIXAPI_EDITOR_SHARED_FRAME_WIN32_QUEUED
	{
		int configured;
		frame.version = REMIXAPI_EDITOR_SHARED_FRAME_WIN32_QUEUED;
		configured = configure(&frame);
		if (configured == -1)
		{
			frame.version = 1;
			configured = configure(&frame);
		}
		if (configured)
			return FALSE;
		if (frame.version == REMIXAPI_EDITOR_SHARED_FRAME_WIN32_QUEUED)
			platform_log("OpenRemix preview: shared frame uses queued GPU handoff");
	}
#else
	if (configure(&frame))
		return FALSE;
#endif
	get_denoising_capabilities = (PFN_remixapi_GetDenoisingCapabilitiesEXT)GetProcAddress(preview.module,
		"remixapi_GetDenoisingCapabilitiesEXT");
	if (get_denoising_capabilities && temporal)
	{
		remixapi_DenoisingCapabilitiesEXT denoising = {0};
		denoising.structSize = sizeof(denoising);
		preview.denoiser_supported = get_denoising_capabilities(&denoising) == REMIXAPI_ERROR_CODE_SUCCESS &&
			denoising.reblurShSupported;
	}
	description->width = frame.width;
	description->height = frame.height;
	description->memory_type = frame.memory_type;
	description->allocation_size = frame.allocation_size;
	memcpy(description->device_uuid, frame.device_uuid, sizeof(description->device_uuid));
	description->memory_handle = frame.memory_handle;
	description->ready_handle = frame.ready_handle;
	description->released_handle = frame.released_handle;
	return frame.width == width && frame.height == height &&
		frame.memory_handle && frame.ready_handle && frame.released_handle;
}

/* Borrow native BSP pointers only for this synchronous upload. Keep the
 * validated section and texture selection together until geometry submission. */
struct preview_section
{
	struct pathtrace_material material;
	unsigned int diffuse;
};

struct preview_mesh
{
	struct preview_section sections[maximum_preview_material_sections];
	unsigned int planned;
	int scene_emits;
	remixapi_MeshInfoSurfaceTriangles surfaces[maximum_preview_material_sections];
	unsigned int count, textured;
	int bsp_double_sided;
};

static unsigned int texture_level_texels(const struct preview_texture *texture, unsigned int mip)
{
	return MAX(texture->width >> mip, 1) * MAX(texture->height >> mip, 1);
}

static unsigned int texture_size(const struct preview_texture *texture)
{
	unsigned int mip, texels = 0;

	for (mip = texture->mip; mip <= texture->maximum_mip; ++mip)
		texels += texture_level_texels(texture, mip);
	return texels * sizeof(pixel32);
}

static int material_has_tint(const struct shader *shader, real_rgb_color colors[2])
{
	boolean extra_shiny;
	int i;

	if (!preview.specular_tint_supported ||
		shader_environment_specular_strength(shader, &extra_shiny, colors) <= 0.0f)
		return FALSE;
	for (i = 0; i < 2; ++i)
		if (colors[i].red != 1.0f || colors[i].green != 1.0f || colors[i].blue != 1.0f)
			return TRUE;
	return FALSE;
}

static long detail_shader(const struct pathtrace_material *material, struct shader_environment_detail *detail)
{
	const struct shader *shader = shader_definition_get(material->shader);
	real_rgb_color colors[2];
	/* Different colors can share the same bitmap, peak and roughness. */
	if (!shader_environment_get_detail(shader, detail) && !material_has_tint(shader, colors))
		return NONE;
	/* OpenRemix's detail combiner keeps the base texel's alpha. The same
	 * authored color layers can therefore be used on cutout materials. */
	return material->shader;
}

/* Halo 1 authors a reflection tint/falloff and a physical surface type.
 * OpenRemix traces a GGX lobe, using the original diffuse map for metal color.
 * Keep the shiny dielectric case distinct from actual metal surfaces. */
static int dry_terrain(const struct pathtrace_material *material)
{
	short type = shader_definition_get(material->shader)->base.physics.material_type;
	return !material->alpha_tested && (type == _material_dirt || type == _material_sand || type == _material_stone);
}

static void native_material_finish(const struct pathtrace_material *material, float *roughness, float *metallic)
{
	const struct shader *shader = shader_definition_get(material->shader);
	float reflection = shader_environment_reflection_strength(shader);
	short type = shader->base.physics.material_type;
	int metal = type == _material_hollow_metal || type == _material_thin_metal || type == _material_thick_metal;

	boolean extra_shiny;
	float highlight = shader_environment_specular_strength(shader, &extra_shiny, NULL);

	/* Keep dry aggregate broad and preserve the base/detail masks. */
	*metallic = metal ? 0.55f * reflection : 0.0f;
	if (dry_terrain(material))
		*roughness = 0.85f - 0.19f * reflection;
	else if (highlight > 0.0f)
	{
		/* OpenH1 LT2 GGX conversion, erin.cena and Paul Hontz (see
		 * THIRD_PARTY_NOTICES.md). No cube map is required for a highlight.
		 * The provider has scalar metalness, not a separate RGB F0. */
		float alpha2 = extra_shiny ? 2.0f / 130.0f : 2.0f / 34.0f;
		*roughness = sqrtf(sqrtf(alpha2));
		if (reflection == 0.0f)
		{
			*roughness = 0.85f + (*roughness - 0.85f) * highlight;
			*metallic = metal ? 0.55f * highlight : 0.0f;
		}
	}
	else
		*roughness = 0.85f - (metal ? 0.57f : 0.47f) * reflection;
}

static struct bitmap_data *layer_bitmap(long group_index, short permutation)
{
	const struct bitmap_group *group;

	if (group_index == NONE)
		return NULL;
	group = bitmap_group_get(group_index);
	if (!group || group->bitmaps.count <= 0)
		return NULL;
	return bitmap_group_try_and_get_bitmap(group_index, MAX(0, permutation) % group->bitmaps.count);
}

static unsigned int find_texture(const struct pathtrace_material *material,
	struct preview_texture_layers *resolved_layers)
{
	struct shader_environment_detail detail = {0};
	struct preview_texture_layers layers = {0};
	long shader = detail_shader(material, &detail);
	int terrain = dry_terrain(material);
	float roughness, metallic;
	unsigned int i;

	/* The legacy renderer wraps the original BSP permutation separately
	 * for each texture group, including normals and layered color. */
	if (shader != NONE)
	{
		for (i = 0; i < NUMBEROF(layers.detail); ++i)
			layers.detail[i] = layer_bitmap(detail.groups[i], material->permutation);
		layers.bump = layer_bitmap(detail.bump_group, material->permutation);
	}
	if (resolved_layers)
		*resolved_layers = layers;
	native_material_finish(material, &roughness, &metallic);
	for (i = 0; i < preview.texture_count; i++)
	{
		const struct preview_texture *texture = &preview.textures[i];

		if (texture->group == material->diffuse_group && texture->page == material->diffuse_bitmap &&
			texture->detail_shader == shader && texture->detail.gloss_mode == detail.gloss_mode &&
			texture->roughness == roughness && texture->metallic == metallic && texture->terrain == terrain &&
			texture->layers.bump == layers.bump &&
			!memcmp(texture->layers.detail, layers.detail, sizeof(layers.detail)))
			break;
	}
	return i;
}

static const struct shader_radiosity_properties *emissive_radiosity(const struct pathtrace_material *material)
{
	const struct shader *shader = shader_definition_get(material->shader);
	const struct shader_radiosity_properties *radiosity = &shader->base.radiosity;
	const real_rgb_color *color = &radiosity->color_of_emitted_light;

	if (!isfinite(radiosity->power) || radiosity->power <= 0.0f ||
		!isfinite(color->red) || !isfinite(color->green) || !isfinite(color->blue) ||
		color->red < 0.0f || color->green < 0.0f || color->blue < 0.0f ||
		MAX(color->red, MAX(color->green, color->blue)) <= 0.0f)
		return NULL;
	return radiosity;
}

static float fixture_emission_intensity(const struct shader_radiosity_properties *radiosity)
{
	const real_rgb_color *color = &radiosity->color_of_emitted_light;
	float intensity = radiosity->power;

	if (preview.baked_scene)
	{
		/* Halo's radiosity power already contributed to the indoor lighting.
		 * Keep the live contribution without washing out the fixture's artwork. */
		float peak = MAX(color->red, MAX(color->green, color->blue));
		intensity = MIN(intensity * preview.fixture_weight, 0.45f / peak);
	}
	return intensity;
}

static unsigned int base_bitmap_upload_size(const struct preview_texture *texture)
{
	if (texture->maximum_mip || MAX(texture->width, texture->height) <= 1)
		return texture_size(texture);
	/* The base upload generates the missing lower levels. Budget those too. */
	unsigned int levels = 0, mip = 0;
	for (;; ++mip)
	{
		levels += texture_level_texels(texture, mip);
		if ((MAX(texture->width, texture->height) >> mip) <= 1)
			break;
	}
	return levels * sizeof(pixel32);
}

/* Native bitmaps can carry their own smaller images too. Keep a view
 * of the largest level that fits, without modifying the shared bitmap.
 * Baked charts never go through this selection. */
static unsigned int select_native_level(struct preview_texture *texture, unsigned int budget, int generate_mips)
{
	struct bitmap_data *bitmap = texture->bitmap;

	/* CE offsets index authored levels, while the provider sees the
	 * selected image as level zero. Rebudget the full generated chain
	 * after each selection. Compressed dimensions round to whole blocks. */
	for (;;)
	{
		if (texture->width <= maximum_preview_texture_side && texture->height <= maximum_preview_texture_side)
		{
			unsigned int bytes = generate_mips ? base_bitmap_upload_size(texture) : texture_size(texture);
			if (bytes <= budget)
				return bytes;
		}
		if (texture->native_level >= rasterizer_xbox_bitmap_get_max_mipmap_count(bitmap))
			return 0;
		++texture->native_level;
		texture->width = bitmap_mipmap_get_width(bitmap, texture->native_level);
		texture->height = bitmap_mipmap_get_height(bitmap, texture->native_level);
	}
}

static int plan_texture(void *context, const struct pathtrace_material *material)
{
	struct bitmap_data *bitmap;
	struct preview_texture_layers layers;
	struct preview_texture *texture;
	unsigned int i, base;

	struct preview_mesh *mesh = context;
	struct preview_section *section;

	if (!material->opaque)
		return TRUE;
	if (mesh->planned == NUMBEROF(mesh->sections))
		return FALSE;
	section = &mesh->sections[mesh->planned++];
	section->material = *material;
	section->diffuse = NUMBEROF(preview.textures);
	if ((!mesh->scene_emits || preview.baked_scene) && emissive_radiosity(material))
	{
		mesh->scene_emits = TRUE;
#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_BAKED_IRRADIANCE_EXT
		if (preview.baked_scene)
		{
			++preview.fixture_sections;
			preview.fixture_triangles += material->surface_count;
		}
#endif
	}
	if (material->diffuse_group == NONE || material->diffuse_bitmap == NONE)
		return TRUE;
	i = find_texture(material, &layers);
	if (i != preview.texture_count)
	{
		section->diffuse = i;
		return TRUE;
	}
	if (i == NUMBEROF(preview.textures))
		return TRUE;
	bitmap = bitmap_group_try_and_get_bitmap(material->diffuse_group, material->diffuse_bitmap);
	if (!bitmap || bitmap->width <= 0 || bitmap->height <= 0)
		return TRUE;

	texture = &preview.textures[i];
	memset(texture, 0, sizeof(*texture));
	texture->bitmap = bitmap;
	texture->terrain = dry_terrain(material);
	texture->width = bitmap->width;
	texture->height = bitmap->height;
	texture->detail_shader = detail_shader(material, &texture->detail);
	texture->layers = layers;
	texture->alpha_tested = material->alpha_tested;
	native_material_finish(material, &texture->roughness, &texture->metallic);
#ifdef HALO_BGFX
	texture->mcc_resource = mcc_texture_cache_get(bitmap, TRUE);
	if (texture->mcc_resource)
		texture->maximum_mip = rasterizer_xbox_bitmap_get_max_mipmap_count(bitmap);
#endif
	if (!texture->mcc_resource && (texture->width > maximum_preview_texture_side ||
		texture->height > maximum_preview_texture_side))
	{
		if (!select_native_level(texture, maximum_preview_texture_bytes, FALSE))
			return TRUE;
	}
	while (texture->mip < texture->maximum_mip &&
		(bitmap->width >> texture->mip > maximum_preview_texture_side ||
		bitmap->height >> texture->mip > maximum_preview_texture_side))
		++texture->mip;
	if (texture->width >> texture->mip > maximum_preview_texture_side ||
		texture->height >> texture->mip > maximum_preview_texture_side)
		return TRUE;

	texture->group = material->diffuse_group;
	texture->page = material->diffuse_bitmap;
	texture->hash = 0x100000000ULL + (preview.mesh_generation << 16) + i;
	/* A material variant can change its finish, layers or surface coverage
	 * without changing the authored base image. The first variant owns it. */
	for (base = 0; base < i; ++base)
	{
		const struct preview_texture *owner = &preview.textures[base];
		if (owner->bitmap == bitmap && owner->terrain == texture->terrain)
		{
			texture->shared_base = owner;
			texture->hash = owner->hash;
			break;
		}
	}
	section->diffuse = i;
	++preview.texture_count;
	return TRUE;
}

static int read_texture_pixels(const struct preview_texture *texture, pixel32 *pixels)
{
	struct bitmap_data *bitmap = texture->bitmap;
	struct bitmap_data view;
	short y;

#ifdef HALO_BGFX
	if (texture->mcc_resource)
	{
		unsigned int mip;

		for (mip = texture->mip; mip <= texture->maximum_mip; ++mip)
		{
			unsigned int width = MAX(bitmap->width >> mip, 1);
			unsigned int height = MAX(bitmap->height >> mip, 1);

			if (!mcc_texture_bridge_decode_mip(texture->mcc_resource, mip, width, height, pixels))
				return FALSE;
			pixels += width * height;
		}
		return TRUE;
	}
#endif

	if (!texture_cache_bitmap_load(bitmap))
		return FALSE;
	if (texture->native_level)
	{
		short level;
		long offset = 0;

		if (!bitmap->base_address || texture->native_level > bitmap->mipmap_count)
			return FALSE;
		for (level = 0; level <= texture->native_level; ++level)
		{
			long size = bitmap_mipmap_get_pixel_data_size(bitmap, level);
			if (size <= 0 || bitmap->pixels_size < offset || size > bitmap->pixels_size - offset)
				return FALSE;
			if (level < texture->native_level)
				offset += size;
		}
		view = *bitmap;
		view.base_address = xbox_address((byte *)xbox_pointer(bitmap->base_address) + offset);
		view.width = (short)texture->width;
		view.height = (short)texture->height;
		view.mipmap_count = 0;
		view.pixels_size -= offset;
		bitmap = &view;
	}
	for (y = 0; y < bitmap->height; y++)
		if (!bitmap_2d_read_color_row(bitmap, y, pixels + y * bitmap->width))
			return FALSE;
	return TRUE;
}


/* Bring out the map's own grain, without adding screen noise. Work only on
 * decoded staging pixels, before mip generation. Keep specular alpha exact.
 * Limit the local contrast lift so hard seams do not develop bright halos. */
static void terrain_relief(pixel32 *pixels, unsigned int width, unsigned int height, unsigned int levels)
{
	unsigned int x, y;
	unsigned char *rows;
	if (width < 4 || height < 4) return;
	/* Retain only the three unmodified source rows needed by the filter.
	 * MCC uploads consecutive authored mips, native CE supplies one image. */
	rows = malloc(3 * width);
	if (!rows) return;
	while (levels && width >= 4 && height >= 4)
	{
		for (y = 0; y < height; ++y)
		{
			unsigned char *below = rows + (y % 3) * width;
			unsigned char *center = rows + ((y + 2) % 3) * width;
			unsigned char *above = rows + ((y + 1) % 3) * width;
			for (x = 0; x < width; ++x)
			{
				unsigned int p = pixels[y * width + x];
				below[x] = ((p & 255) + 2 * ((p >> 8) & 255) + ((p >> 16) & 255)) >> 2;
			}
			if (y < 2) continue;
			for (x = 1; x + 1 < width; ++x)
			{
				unsigned int i = (y - 1) * width + x, p = pixels[i];
				int relief = 4 * center[x] - center[x-1] - center[x+1] - above[x] - below[x];
				int delta = PIN(relief / 10, -9, 7);
				int b = (p & 255) + delta, g = ((p >> 8) & 255) + delta, r = ((p >> 16) & 255) + delta;
				pixels[i] = (p & 0xff000000u) | (PIN(r, 0, 255) << 16) | (PIN(g, 0, 255) << 8) | PIN(b, 0, 255);
			}
		}
		pixels += width * height;
		width >>= 1;
		height >>= 1;
		--levels;
	}
	free(rows);
}

static void upload_texture(struct preview_texture *texture)
{
	remixapi_TextureInfo info = {0};
	unsigned int width, height, bytes = texture_size(texture);
	unsigned int resident_bytes = texture->generate_base_mips ? base_bitmap_upload_size(texture) : bytes;
	remixapi_TextureInfoGenerateMipsEXT mips = {0};
	pixel32 *pixels;
	if (texture->shared_base)
	{
		texture->handle = texture->shared_base->handle;
		return;
	}
	if (preview.texture_bytes > maximum_preview_texture_bytes)
		return;
	if (resident_bytes > maximum_preview_texture_bytes - preview.texture_bytes)
	{
		/* The normal planner already trimmed MCC chains. Try the next
		 * authored CE image only if this base would otherwise be lost. */
		if (texture->mcc_resource)
			return;
		resident_bytes = select_native_level(texture, maximum_preview_texture_bytes - preview.texture_bytes,
			texture->generate_base_mips);
		if (!resident_bytes)
			return;
		bytes = texture_size(texture);
	}
	width = MAX(texture->width >> texture->mip, 1);
	height = MAX(texture->height >> texture->mip, 1);
	pixels = malloc(bytes);
	if (!pixels)
		return;
	if (read_texture_pixels(texture, pixels))
	{
		if (texture->terrain)
			terrain_relief(pixels, width, height, texture->maximum_mip - texture->mip + 1);
		info.sType = REMIXAPI_STRUCT_TYPE_TEXTURE_INFO;
		info.hash = texture->hash;
		info.width = width;
		info.height = height;
		info.depth = 1;
		info.mipLevels = texture->maximum_mip - texture->mip + 1;
		info.format = REMIXAPI_FORMAT_B8G8R8A8_SRGB;
		if (resident_bytes != bytes)
		{
			mips.sType = REMIXAPI_STRUCT_TYPE_TEXTURE_GENERATE_MIPS_EXT;
			mips.generate = 1;
			info.pNext = &mips;
		}
		info.data = pixels;
		info.dataSize = bytes;
		if (status(preview.api.CreateTexture(&info, &texture->handle), "upload base bitmap"))
		{
			preview.texture_bytes += resident_bytes;
			preview.texture_levels += texture->maximum_mip - texture->mip + 1;
			if (mips.generate)
				++preview.generated_base_mips;
			preview.mipmapped_textures += texture->mip != 0 || texture->native_level != 0;
		}
	}
	free(pixels);
}

#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_DETAIL_EXT
/* Paul Hontz, OpenH1/goath1 e2414b3175, pbr_decode_dx_normal_tbn.
 * Decode around byte 128 without exaggerating authored slopes. The provider
 * owns tangent handedness and expects ordinary unsigned normalized RGB. */
static void prepare_environment_bump(pixel32 *pixels, unsigned int count)
{
	unsigned int i;

	for (i = 0; i < count; ++i)
	{
		pixel32 p = pixels[i];
		float x = ((p >> 16) & 255) - 128.0f;
		float y = ((p >> 8) & 255) - 128.0f;
		float z = (p & 255) - 128.0f;
		float length;

		z = MAX(z, 0.001f * 127.0f);
		length = sqrtf(x*x + y*y + z*z);
		pixels[i] = (p & 0xff000000u) |
			((pixel32)((x / length + 1.0f) * 127.5f + 0.5f) << 16) |
			((pixel32)((y / length + 1.0f) * 127.5f + 0.5f) << 8) |
			(pixel32)((z / length + 1.0f) * 127.5f + 0.5f);
	}
}

/* The same native page can serve multiple purposes. Irradiance is
 * scaled by the fixture mix, detail uses generated mips and normals
 * get tangent-space normalization. Only identical transformations may share. */
static unsigned int find_data_bitmap(const struct bitmap_data *bitmap, enum preview_bitmap_role role)
{
	unsigned int i;
	for (i = 0; i < preview.detail_bitmap_count; ++i)
		if (preview.detail_bitmaps[i].bitmap == bitmap && preview.detail_bitmaps[i].role == role)
			break;
	return i;
}

static unsigned int plan_data_bitmap(struct preview_texture *source, int baked, unsigned int budget)
{
	unsigned int bytes, maximum_source_mip = 0;
	if (!baked && !source->mcc_resource)
		return select_native_level(source, budget, TRUE);
	if (!baked)
		maximum_source_mip = rasterizer_xbox_bitmap_get_max_mipmap_count(source->bitmap);
	/* Baked charts must keep their original texel grid. */
	while (!baked && MAX(source->width, source->height) >> source->maximum_mip > 1)
		++source->maximum_mip;
	maximum_source_mip = MIN(maximum_source_mip, source->maximum_mip);
	/* Dense BSPs can still retain detail and relief from a smaller authored mip
	 * when the full-resolution layer would exceed the texture budget. */
	for (;; ++source->mip)
	{
		bytes = texture_size(source);
		if ((MAX(source->width, source->height) >> source->mip) <= maximum_preview_texture_side &&
			bytes <= budget)
			break;
		if (source->mip == maximum_source_mip)
			return 0;
	}
	source->maximum_mip = source->mip;
	return bytes;
}

static short upload_data_bitmap(struct bitmap_data *bitmap, enum preview_bitmap_role role,
	unsigned int budget)
{
	int generate_mips = role != _preview_baked_chart;
	int normal_map = role == _preview_normal;
	struct preview_texture source = {0};
	remixapi_TextureInfo info = {0};
	remixapi_TextureInfoGenerateMipsEXT mips = {0};
	struct preview_detail_bitmap *detail_bitmap;
	unsigned int i, bytes;
	pixel32 *pixels;
	int uploaded;

	i = find_data_bitmap(bitmap, role);
	if (i < preview.detail_bitmap_count)
		return (short)i;
	if (i == NUMBEROF(preview.detail_bitmaps) || preview.texture_bytes > budget)
		return NONE;
	source.bitmap = bitmap;
	source.width = bitmap->width;
	source.height = bitmap->height;
#ifdef HALO_BGFX
	source.mcc_resource = mcc_texture_cache_get(bitmap, TRUE);
#endif
	bytes = plan_data_bitmap(&source, !generate_mips, budget - preview.texture_bytes);
	if (!bytes)
		return NONE;
	pixels = malloc(texture_size(&source));
	if (!pixels)
		return NONE;
	detail_bitmap = &preview.detail_bitmaps[i];
	detail_bitmap->hash = 0x400000000ULL + (preview.mesh_generation << 16) + i;
	info.sType = REMIXAPI_STRUCT_TYPE_TEXTURE_INFO;
	info.hash = detail_bitmap->hash;
	info.width = MAX(source.width >> source.mip, 1);
	info.height = MAX(source.height >> source.mip, 1);
	info.depth = 1;
	info.mipLevels = 1;
	info.format = REMIXAPI_FORMAT_B8G8R8A8_UNORM;
	info.data = pixels;
	info.dataSize = texture_size(&source);
	mips.sType = REMIXAPI_STRUCT_TYPE_TEXTURE_GENERATE_MIPS_EXT;
	mips.generate = 1;
	info.pNext = generate_mips ? &mips : NULL;
	uploaded = read_texture_pixels(&source, pixels);
	if (uploaded)
	{
		if (normal_map)
			prepare_environment_bump(pixels, info.dataSize / sizeof(*pixels));
		uploaded = status(preview.api.CreateTexture(&info, &detail_bitmap->handle), "upload native material bitmap");
	}
	free(pixels);
	if (!uploaded)
		return NONE;
	detail_bitmap->bitmap = bitmap;
	detail_bitmap->role = role;
	preview.texture_bytes += bytes;
	++preview.detail_bitmap_count;
	return (short)i;
}

#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_BAKED_IRRADIANCE_EXT
static struct bitmap_data *baked_chart(const struct pathtrace_material *material)
{
	struct bitmap_data *bitmap;
	if (!material->lightmap_vertices || material->lightmap_group == NONE || material->lightmap_bitmap == NONE)
		return NULL;
	bitmap = bitmap_group_try_and_get_bitmap(material->lightmap_group, material->lightmap_bitmap);
	if (!bitmap || bitmap->width <= 0 || bitmap->width > maximum_preview_texture_side ||
		bitmap->height <= 0 || bitmap->height > maximum_preview_texture_side)
		return NULL;
	return bitmap;
}

/* A missing upload is not a white base. Only genuinely untextured
 * opaque surfaces can use a chart without an albedo image. */
static int can_bind_chart(const struct preview_section *section)
{
	return section->diffuse < preview.texture_count ||
		(section->material.diffuse_group == NONE && !section->material.alpha_tested);
}

/* A BSP can mix charted materials and deliberate no-lightmap sections.
 * Never substitute the sky for one missing page of an authored set. */
static int needs_chart(const struct pathtrace_material *material)
{
	return material->lightmap_group != NONE && material->lightmap_bitmap != NONE;
}

static int plan_baked_chart(const struct preview_section *section)
{
	struct bitmap_data *bitmap;

	if (!needs_chart(&section->material))
		return TRUE;
	if (!can_bind_chart(section))
		return FALSE;
	bitmap = baked_chart(&section->material);
	return bitmap && upload_data_bitmap(bitmap, _preview_baked_chart, maximum_preview_texture_bytes) != NONE;
}

#endif

static void upload_texture_details(struct preview_texture *texture)
{
	const struct shader_environment_detail *detail = &texture->detail;
	unsigned int i;
	int layered = FALSE;

	for (i = 0; i < NUMBEROF(texture->detail_bitmap); ++i)
	{
		struct bitmap_data *bitmap = texture->layers.detail[i];
		float u = detail->scales[i], v = u;

		texture->detail_bitmap[i] = NONE;
		if (!texture->handle || !isfinite(u) || u <= 0.0f)
			continue;
		if (!bitmap || bitmap->width <= 0 || bitmap->height <= 0)
			continue;
		if (detail->rescale)
		{
			/* Native detail repeats use authored sizes, independent of upload mip. */
			u *= (float)texture->bitmap->width / bitmap->width;
			v *= (float)texture->bitmap->height / bitmap->height;
		}
		if (u < 0.0001f || v < 0.0001f || u > 1024.0f || v > 1024.0f)
			continue;
		texture->detail_repeat[i][0] = u;
		texture->detail_repeat[i][1] = v;
		texture->detail_bitmap[i] = upload_data_bitmap(bitmap, _preview_color_detail, maximum_preview_texture_bytes);
		layered |= texture->detail_bitmap[i] != NONE;
	}
	preview.layered_textures += layered;
}

#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_NORMAL_REPEAT_EXT
static void upload_texture_bump(struct preview_texture *texture, unsigned int budget)
{
	const struct shader_environment_detail *detail = &texture->detail;
	struct bitmap_data *bitmap = texture->layers.bump;
	float u = detail->bump_repeat.i, v = detail->bump_repeat.j;

	texture->bump_bitmap = NONE;
	if (!preview.bump_supported || !texture->handle || !isfinite(u) || !isfinite(v) ||
		u < 0.0001f || v < 0.0001f || u > 1024.0f || v > 1024.0f)
		return;
	if (!bitmap || bitmap->width <= 0 || bitmap->height <= 0)
		return;
	if (detail->bump_is_specular_mask)
	{
#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_SPECULAR_MASK_REPEAT_EXT
		if (preview.specular_mask_supported)
		{
			texture->bump_bitmap = upload_data_bitmap(bitmap, _preview_specular_mask, budget);
			preview.specular_mask_textures += texture->bump_bitmap != NONE;
		}
#endif
		return;
	}
	texture->bump_bitmap = upload_data_bitmap(bitmap, _preview_normal, budget);
	preview.bump_textures += texture->bump_bitmap != NONE;
}

static void bind_texture_bump(const struct preview_texture *texture,
	remixapi_MaterialInfo *info, remixapi_MaterialInfoOpaqueEXT *opaque,
	remixapi_MaterialNormalRepeatEXT *normal, wchar_t path[24])
{
	if (!preview.bump_supported || !texture || !texture->handle || texture->bump_bitmap == NONE)
		return;
	if (texture->detail.bump_is_specular_mask)
	{
#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_SPECULAR_MASK_REPEAT_EXT
		if (!preview.specular_mask_supported)
			return;
		normal->sType = REMIXAPI_STRUCT_TYPE_MATERIAL_SPECULAR_MASK_REPEAT_EXT;
#else
		return;
#endif
	}
	else
		normal->sType = REMIXAPI_STRUCT_TYPE_MATERIAL_NORMAL_REPEAT_EXT;
	_snwprintf(path, 24, L"0x%016llx",
		(unsigned long long)preview.detail_bitmaps[texture->bump_bitmap].hash);
	info->normalTexture = path;
	normal->repeat[0] = texture->detail.bump_repeat.i;
	normal->repeat[1] = texture->detail.bump_repeat.j;
	normal->pNext = opaque->pNext;
	opaque->pNext = normal;
}
#endif

#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_PBR_REMAP_EXT
/* Use the already resident RGBA texture. The native renderer packs detail
 * repeats and PBR maps into the same slots, so keep detail materials intact.
 * Alpha-tested surfaces need their original coverage channel. */
static void bind_base_specular(const struct preview_texture *texture,
	remixapi_MaterialInfoOpaqueEXT *opaque, remixapi_MaterialPbrRemapEXT *remap, remixapi_Path base)
{
	if ((texture->detail.gloss_mode != 1 && texture->detail.gloss_mode != 3) || !base || opaque->alphaTestType != 7 ||
		opaque->roughnessConstant >= .85f || opaque->pNext) return;
	remap->sType = REMIXAPI_STRUCT_TYPE_MATERIAL_PBR_REMAP_EXT;
	remap->roughness.channel = 3;
	remap->roughness.exponent = 1.f;
	remap->roughness.bias = .85f;
	remap->roughness.scale = opaque->roughnessConstant - .85f;
	opaque->roughnessTexture = base;
	if (opaque->metallicConstant > 0.f)
	{
		remap->metallic.channel = 3;
		remap->metallic.exponent = 1.f;
		remap->metallic.scale = opaque->metallicConstant;
		opaque->metallicTexture = base;
	}
	opaque->pNext = remap;
}
#endif

static void bind_texture_details(const struct preview_texture *texture,
	remixapi_MaterialInfoOpaqueEXT *opaque, remixapi_MaterialDetailEXT *detail, wchar_t paths[3][24])
{
	unsigned int i;
	if (!texture || !texture->handle)
		return;
	detail->sType = REMIXAPI_STRUCT_TYPE_MATERIAL_DETAIL_EXT;
	detail->flags = (texture->detail.function & 3) | ((texture->detail.micro_function & 3) << 2) |
		(texture->detail.blended ? 16 : 0);
	for (i = 0; i < NUMBEROF(texture->detail_bitmap); ++i)
	{
		short bitmap = texture->detail_bitmap[i];
		if (bitmap == NONE)
			continue;
		_snwprintf(paths[i], NUMBEROF(paths[i]), L"0x%016llx",
			(unsigned long long)preview.detail_bitmaps[bitmap].hash);
		detail->textures[i] = paths[i];
		detail->repeat[i][0] = texture->detail_repeat[i][0];
		detail->repeat[i][1] = texture->detail_repeat[i][1];
		opaque->pNext = detail;
	}
	if (preview.layer_gloss_supported && opaque->pNext == detail && opaque->roughnessConstant < .85f)
	{
		unsigned int mode = texture->detail.gloss_mode;
		/* Mode 2 keeps detail and micro gloss without multiplying by
		 * coverage. Mode 3 excludes primary and secondary gloss, so
		 * never reinterpret those layers on a cutout. */
		if (opaque->alphaTestType != 7)
			mode = mode == 1 || mode == 2 ? 2 : 0;
		detail->flags |= mode << 5;
	}
}
#define MASK_BOUND(opaque, detail) ((opaque).roughnessTexture != NULL || ((detail).flags & 96u) != 0)
#else
#define MASK_BOUND(opaque, detail) ((opaque).roughnessTexture != NULL)
#endif

/* Reduce the largest base levels first, irrespective of cache family.
 * Visit equal-size owners together so a large BSP need not be scanned
 * once per image. The layer reserve is soft when no smaller mip exists. */
static uint64_t fit_base_images(uint64_t total, unsigned int budget)
{
	while (total > budget)
	{
		unsigned int i, largest = 0;
		uint64_t before = total;
		for (i = 0; i < preview.texture_count; ++i)
		{
			const struct preview_texture *t = &preview.textures[i];
			if (t->shared_base || (t->mcc_resource ? t->mip >= t->maximum_mip :
				t->native_level >= rasterizer_xbox_bitmap_get_max_mipmap_count(t->bitmap)))
				continue;
			unsigned int texels = texture_level_texels(t, t->mip);
			if (texels > largest)
				largest = texels;
		}
		if (largest <= 1)
			break;
		for (i = 0; i < preview.texture_count && total > budget; ++i)
		{
			struct preview_texture *t = &preview.textures[i];
			if (t->shared_base || texture_level_texels(t, t->mip) != largest)
				continue;
			if (t->mcc_resource)
			{
				if (t->mip < t->maximum_mip)
				{
					++t->mip;
					total -= largest * sizeof(pixel32);
				}
			}
			else
			{
				unsigned int size = texture_size(t);
				unsigned int smaller = select_native_level(t, size - 1, FALSE);
				if (smaller)
					total -= size - smaller;
			}
		}
		if (before == total)
			break;
	}
	return total;
}

static int upload_planned_textures(void)
{
	unsigned int i, base_budget = maximum_preview_texture_bytes;
	uint64_t total = preview.texture_bytes;
#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_DETAIL_EXT
	int has_detail = FALSE, has_bumps = FALSE;
#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_NORMAL_REPEAT_EXT
	unsigned int bump_budget;
#endif
#endif

	for (i = 0; i < preview.texture_count; i++)
	{
		const struct preview_texture *texture = &preview.textures[i];
		if (!texture->shared_base)
			total += texture_size(texture);
#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_DETAIL_EXT
		has_detail |= texture->layers.detail[0] || texture->layers.detail[1] || texture->layers.detail[2];
#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_NORMAL_REPEAT_EXT
		has_bumps |= preview.bump_supported && texture->layers.bump &&
			(!texture->detail.bump_is_specular_mask || preview.specular_mask_supported);
#endif
#endif
	}
#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_DETAIL_EXT
	/* Leave room for authored layers on crowded BSPs, under the same total
	 * budget. Small scenes keep the top level of every base image. */
	if (has_detail || has_bumps)
		base_budget -= preview_texture_layer_reserve;
#endif
	total = fit_base_images(total, base_budget);
	if (total > maximum_preview_texture_bytes)
	{
		platform_log("OpenRemix preview: %s BSP %d needs %llu bytes for charts and minimum base images (budget %u); keeping native rendering",
			preview.map, preview.bsp, (unsigned long long)total, (unsigned int)maximum_preview_texture_bytes);
		return FALSE;
	}
	/* Reserve every planned base image before spending the remainder on
	 * generated mips. Never trade a material's base texture for more mips. */
	for (i = 0; i < preview.texture_count; ++i)
	{
		struct preview_texture *texture = &preview.textures[i];
		unsigned int extra = base_bitmap_upload_size(texture) - texture_size(texture);
		if (!texture->shared_base && extra && total <= base_budget &&
			extra <= base_budget - total)
		{
			texture->generate_base_mips = TRUE;
			total += extra;
		}
	}
	for (i = 0; i < preview.texture_count; ++i)
	{
		upload_texture(&preview.textures[i]);
		if (!preview.textures[i].handle)
		{
			platform_log("OpenRemix preview: %s BSP %d base image %u unavailable; keeping native rendering",
				preview.map, preview.bsp, i);
			return FALSE;
		}
	}
#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_DETAIL_EXT
#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_NORMAL_REPEAT_EXT
	/* Let authored normals have first choice, while leaving a share of
	 * the reserve for detail color when the BSP uses both. */
	bump_budget = maximum_preview_texture_bytes;
	if (has_detail && preview.texture_bytes > maximum_preview_texture_bytes - 2 * preview_texture_layer_reserve)
		bump_budget -= preview_texture_layer_reserve / 4;
	for (i = 0; i < preview.texture_count; ++i)
		upload_texture_bump(&preview.textures[i], bump_budget);
#endif
	for (i = 0; i < preview.texture_count; ++i)
		upload_texture_details(&preview.textures[i]);
#endif
	return TRUE;
}

static void set_environment_sampler(remixapi_MaterialInfo *info)
{
	/* SDK sampler values used by the upstream material helper: linear and
	 * repeat. Halo's native environment base pass also repeats its UVs. */
	info->filterMode = 1;
	info->wrapModeU = info->wrapModeV = 1;
}

/* Keep the chain alive until CreateMaterial returns. This also covers
 * emitters and chart receivers, whose other extensions must stay intact. */
static remixapi_ErrorCode create_surface_material(const struct pathtrace_material *material,
	remixapi_MaterialInfo *info, remixapi_MaterialInfoOpaqueEXT *opaque, remixapi_MaterialHandle *handle)
{
#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_SPECULAR_TINT_EXT
	real_rgb_color colors[2];
	if (material_has_tint(shader_definition_get(material->shader), colors))
	{
		remixapi_MaterialSpecularTintEXT tint = {0};
		remixapi_ErrorCode result;
		tint.sType = REMIXAPI_STRUCT_TYPE_MATERIAL_SPECULAR_TINT_EXT;
		tint.pNext = opaque->pNext;
		tint.perpendicular[0] = colors[0].red;
		tint.perpendicular[1] = colors[0].green;
		tint.perpendicular[2] = colors[0].blue;
		tint.parallel[0] = colors[1].red;
		tint.parallel[1] = colors[1].green;
		tint.parallel[2] = colors[1].blue;
		opaque->pNext = &tint;
		result = preview.api.CreateMaterial(info, handle);
		opaque->pNext = tint.pNext;
		if (result == REMIXAPI_ERROR_CODE_SUCCESS)
			++preview.tinted_materials;
		return result;
	}
#endif
	return preview.api.CreateMaterial(info, handle);
}

static remixapi_MaterialHandle emissive_material(const struct pathtrace_material *material,
	const struct preview_texture *texture)
{
	const struct shader_radiosity_properties *radiosity = emissive_radiosity(material);
	const real_rgb_color *color;
	remixapi_MaterialInfo info = {0};
	remixapi_MaterialInfoOpaqueEXT opaque = {0};
#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_DETAIL_EXT
	remixapi_MaterialDetailEXT detail = {0};
#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_PBR_REMAP_EXT
	remixapi_MaterialPbrRemapEXT remap = {0};
#endif
	wchar_t paths[3][24];
#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_NORMAL_REPEAT_EXT
	remixapi_MaterialNormalRepeatEXT normal = {0};
	wchar_t bump_path[24];
#endif
#endif
	wchar_t uri[24];
	unsigned int i;

	if (!radiosity || (preview.baked_scene && preview.fixture_weight <= 0.0f))
		return NULL;
	color = &radiosity->color_of_emitted_light;
	if (texture && !texture->handle)
		texture = NULL;

	/* The resolved texture includes the authored detail and normal pages.
	 * An identical base page can still have a different material finish. */
	for (i = 0; i < preview.emitter_count; i++)
		if (preview.emitters[i].shader == material->shader && preview.emitters[i].texture == texture &&
			preview.emitters[i].alpha_tested == material->alpha_tested)
			return preview.emitters[i].handle;
	if (i == maximum_preview_material_sections)
		return NULL;

	opaque.sType = REMIXAPI_STRUCT_TYPE_MATERIAL_INFO_OPAQUE_EXT;
	opaque.albedoConstant = (remixapi_Float3D){1.0f, 1.0f, 1.0f};
	opaque.opacityConstant = 1.0f;
	native_material_finish(material, &opaque.roughnessConstant, &opaque.metallicConstant);
	opaque.alphaTestType = material->alpha_tested ? 4 : 7;
	opaque.alphaReferenceValue = 0x7f;
	info.emissiveIntensity = fixture_emission_intensity(radiosity);
	info.emissiveColorConstant = (remixapi_Float3D){color->red, color->green, color->blue};
	info.sType = REMIXAPI_STRUCT_TYPE_MATERIAL_INFO;
	info.pNext = &opaque;
	info.hash = 0x300000000ULL + (preview.mesh_generation << 16) + i;
	set_environment_sampler(&info);
	if (texture)
	{
		_snwprintf(uri, NUMBEROF(uri), L"0x%016llx", (unsigned long long)texture->hash);
		info.albedoTexture = uri;
#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_DETAIL_EXT
		bind_texture_details(texture, &opaque, &detail, paths);
#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_PBR_REMAP_EXT
		bind_base_specular(texture, &opaque, &remap, uri);
#endif
#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_NORMAL_REPEAT_EXT
		bind_texture_bump(texture, &info, &opaque, &normal, bump_path);
#endif
#endif
	}
	preview.emitters[i].handle = NULL;
	if (!status(create_surface_material(material, &info, &opaque, &preview.emitters[i].handle), "bind BSP radiosity material"))
		return NULL;
	preview.masked_materials += MASK_BOUND(opaque, detail);
	preview.emitters[i].shader = material->shader;
	preview.emitters[i].texture = texture;
	preview.emitters[i].alpha_tested = material->alpha_tested;
	preview.emitter_count++;
	return preview.emitters[i].handle;
}

#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_BAKED_IRRADIANCE_EXT
static remixapi_MaterialHandle baked_surface_material(const struct pathtrace_material *material, unsigned int diffuse)
{
	struct bitmap_data *bitmap = baked_chart(material);
	struct preview_texture *texture = diffuse < preview.texture_count ? &preview.textures[diffuse] : NULL;
	remixapi_MaterialInfo info = {0};
	remixapi_MaterialInfoOpaqueEXT opaque = {0};
	remixapi_MaterialDetailEXT detail = {0};
#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_PBR_REMAP_EXT
	remixapi_MaterialPbrRemapEXT remap = {0};
#endif
	remixapi_MaterialBakedIrradianceEXT baked = {0};
	wchar_t uri[24], baked_uri[24], paths[3][24];
#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_NORMAL_REPEAT_EXT
	remixapi_MaterialNormalRepeatEXT normal = {0};
	wchar_t bump_path[24];
#endif
	unsigned int chart, i;

	if (!bitmap || (texture && !texture->handle))
		return NULL;
	chart = find_data_bitmap(bitmap, _preview_baked_chart);
	if (chart == preview.detail_bitmap_count)
		return NULL;
	for (i = 0; i < preview.baked_material_count; ++i)
		if (preview.baked_materials[i].shader == material->shader &&
			preview.baked_materials[i].chart == chart && preview.baked_materials[i].diffuse == diffuse)
			return preview.baked_materials[i].handle;
	if (i == NUMBEROF(preview.baked_materials))
		return NULL;
	_snwprintf(baked_uri, NUMBEROF(baked_uri), L"0x%016llx",
		(unsigned long long)preview.detail_bitmaps[chart].hash);
	opaque.sType = REMIXAPI_STRUCT_TYPE_MATERIAL_INFO_OPAQUE_EXT;
	opaque.albedoConstant = (remixapi_Float3D){1.0f, 1.0f, 1.0f};
	opaque.opacityConstant = 1.0f;
	opaque.alphaTestType = material->alpha_tested ? 4 : 7;
	opaque.alphaReferenceValue = 0x7f;
	if (!texture)
		native_material_finish(material, &opaque.roughnessConstant, &opaque.metallicConstant);
	else
	{
		opaque.roughnessConstant = texture->roughness;
		opaque.metallicConstant = texture->metallic;
		_snwprintf(uri, NUMBEROF(uri), L"0x%016llx", (unsigned long long)texture->hash);
		info.albedoTexture = uri;
		bind_texture_details(texture, &opaque, &detail, paths);
#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_PBR_REMAP_EXT
		bind_base_specular(texture, &opaque, &remap, uri);
#endif
#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_NORMAL_REPEAT_EXT
		bind_texture_bump(texture, &info, &opaque, &normal, bump_path);
#endif
	}
	baked.sType = REMIXAPI_STRUCT_TYPE_MATERIAL_BAKED_IRRADIANCE_EXT;
	baked.texture = baked_uri;
	baked.pNext = opaque.pNext;
	opaque.pNext = &baked;
	info.sType = REMIXAPI_STRUCT_TYPE_MATERIAL_INFO;
	info.pNext = &opaque;
	info.hash = 0x600000000ULL + (preview.mesh_generation << 16) + i;
	if (preview.fixture_weight > 0.0f)
	{
		const struct shader_radiosity_properties *radiosity = emissive_radiosity(material);
		if (radiosity)
		{
			const real_rgb_color *color = &radiosity->color_of_emitted_light;
			info.emissiveIntensity = fixture_emission_intensity(radiosity);
			info.emissiveColorConstant = (remixapi_Float3D){color->red, color->green, color->blue};
		}
	}
	set_environment_sampler(&info);
	preview.baked_materials[i].handle = NULL;
	if (status(create_surface_material(material, &info, &opaque, &preview.baked_materials[i].handle), "bind native lightmap"))
		preview.masked_materials += MASK_BOUND(opaque, detail);
	preview.baked_materials[i].shader = material->shader;
	preview.baked_materials[i].chart = (short)chart;
	preview.baked_materials[i].diffuse = (short)diffuse;
	++preview.baked_material_count;
	return preview.baked_materials[i].handle;
}

static uint32_t pack_baked_texcoord(const float uv[2])
{
	uint32_t u = (uint32_t)(PIN(uv[0], 0.0f, 1.0f) * 65535.0f + 0.5f);
	uint32_t v = (uint32_t)(PIN(uv[1], 0.0f, 1.0f) * 65535.0f + 0.5f);
	return ((u & 255) << 16) | ((u >> 8) << 8) | (v & 255) | ((v >> 8) << 24);
}
#endif

static remixapi_MaterialHandle surface_material(const struct pathtrace_material *material, unsigned int i, int *textured)
{
	remixapi_MaterialInfo info = {0};
	remixapi_MaterialInfoOpaqueEXT opaque = {0};
	struct preview_texture *texture;
	remixapi_MaterialHandle emitter;
	int alpha = material->alpha_tested != 0;
#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_DETAIL_EXT
	remixapi_MaterialDetailEXT detail = {0};
#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_PBR_REMAP_EXT
	remixapi_MaterialPbrRemapEXT remap = {0};
#endif
	wchar_t paths[3][24];
#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_NORMAL_REPEAT_EXT
	remixapi_MaterialNormalRepeatEXT normal = {0};
	wchar_t bump_path[24];
#endif
#endif
	wchar_t uri[24];

	if (i >= preview.texture_count)
	{
		emitter = emissive_material(material, NULL);
		return emitter ? emitter : preview.material;
	}
	texture = &preview.textures[i];
	emitter = emissive_material(material, texture);
	if (emitter)
	{
		*textured = texture->handle != NULL;
		return emitter;
	}
	if (!texture->handle)
		return preview.material;
	if (!texture->material[alpha])
	{
		_snwprintf(uri, NUMBEROF(uri), L"0x%016llx", (unsigned long long)texture->hash);
		opaque.sType = REMIXAPI_STRUCT_TYPE_MATERIAL_INFO_OPAQUE_EXT;
		opaque.albedoConstant = (remixapi_Float3D){1.0f, 1.0f, 1.0f};
		opaque.opacityConstant = 1.0f;
		opaque.roughnessConstant = texture->roughness;
		opaque.metallicConstant = texture->metallic;
		opaque.alphaTestType = alpha ? 4 : 7; /* VK_COMPARE_OP_GREATER / ALWAYS */
		opaque.alphaReferenceValue = 0x7f;
		info.sType = REMIXAPI_STRUCT_TYPE_MATERIAL_INFO;
		info.pNext = &opaque;
		info.hash = 0x200000000ULL + (preview.mesh_generation << 16) + i * 2 + alpha;
		set_environment_sampler(&info);
		info.albedoTexture = uri;
#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_DETAIL_EXT
		bind_texture_details(texture, &opaque, &detail, paths);
#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_PBR_REMAP_EXT
		bind_base_specular(texture, &opaque, &remap, uri);
#endif
#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_NORMAL_REPEAT_EXT
		bind_texture_bump(texture, &info, &opaque, &normal, bump_path);
#endif
#endif
		if (status(create_surface_material(material, &info, &opaque, &texture->material[alpha]), "bind base bitmap"))
			preview.masked_materials += MASK_BOUND(opaque, detail);
	}
	*textured = texture->material[alpha] != NULL;
	return texture->material[alpha] ? texture->material[alpha] : preview.material;
}

static int upload_surface(struct preview_mesh *mesh, const struct preview_section *section)
{
	const struct pathtrace_material *material = &section->material;
	remixapi_MeshInfoSurfaceTriangles *surface;
	remixapi_HardcodedVertex *vertices;
	uint32_t *indices;
	long i;
	int textured = FALSE;
#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_BAKED_IRRADIANCE_EXT
	int has_baked = FALSE;
#endif

	/* GOAT H1's traced materials honor authored sidedness (8176e6a05).
	 * Opaque shader_environment BSP draws use native back-face culling.
	 * The provider's flag is per instance, so keep mixed BSPs conservative. */
	if (tag_get_group_tag(material->shader) != 'senv')
		mesh->bsp_double_sided = TRUE;

	vertices = malloc(material->vertex_count * sizeof(*vertices));
	indices = malloc(material->surface_count * 3 * sizeof(*indices));
	if (!vertices || !indices)
	{
		free(vertices);
		free(indices);
		return FALSE;
	}
	memset(vertices, 0, material->vertex_count * sizeof(*vertices));
	surface = &mesh->surfaces[mesh->count++];
	surface->vertices_values = vertices;
	surface->vertices_count = material->vertex_count;
	surface->indices_values = indices;
	surface->indices_count = material->surface_count * 3;
#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_BAKED_IRRADIANCE_EXT
	if (preview.baked_scene && needs_chart(material))
	{
		surface->material = baked_surface_material(material, section->diffuse);
		if (!surface->material)
			return FALSE;
	}
	if (surface->material)
	{
		++preview.baked_sections;
		has_baked = TRUE;
		textured = section->diffuse < preview.texture_count && preview.textures[section->diffuse].handle;
	}
	else
#endif
		surface->material = surface_material(material, section->diffuse, &textured);
	/* A missing base or cutout mask must not become a white opaque surface. */
	if (!textured && (material->diffuse_group != NONE || material->alpha_tested))
		return FALSE;
	mesh->textured += textured;
	for (i = 0; i < material->vertex_count; i++)
	{
		struct pathtrace_vertex vertex;

		pathtrace_scene_read_vertex(material, i, &vertex);
		vertices[i].position[0] = vertex.position[0];
		vertices[i].position[1] = vertex.position[2];
		vertices[i].position[2] = vertex.position[1];
		vertices[i].normal[0] = vertex.normal[0];
		vertices[i].normal[1] = vertex.normal[2];
		vertices[i].normal[2] = vertex.normal[1];
		memcpy(vertices[i].texcoord, vertex.texcoord, sizeof(vertex.texcoord));
		vertices[i].color = 0xffffffff;
#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_BAKED_IRRADIANCE_EXT
		/* Only materials with a chart interpret the vertex color as UVs. */
		if (has_baked)
			vertices[i].color = pack_baked_texcoord(vertex.lightmap_texcoord);
#endif
	}
	/* Swapping Halo's Y/Z reflects the basis, so the winding also flips. */
	for (i = 0; i < material->surface_count; i++)
	{
		const word *triangle = material->surfaces[i].vertex_indices;

		indices[i * 3] = triangle[0];
		indices[i * 3 + 1] = triangle[2];
		indices[i * 3 + 2] = triangle[1];
	}
	return TRUE;
}

static remixapi_InstanceInfo bsp_placement(remixapi_MeshHandle mesh)
{
	remixapi_InstanceInfo instance = {0};
	instance.sType = REMIXAPI_STRUCT_TYPE_INSTANCE_INFO;
	instance.mesh = mesh;
	instance.doubleSided = preview.bsp_double_sided;
	instance.transform.matrix[0][0] = instance.transform.matrix[1][1] = instance.transform.matrix[2][2] = 1.0f;
	return instance;
}

static int draw_bsp(void)
{
#ifdef REMIXAPI_SCENE_INSTANCE_TRANSFORM_EXT
	if (preview.scene_instance)
		return status(preview.draw_scene_instances(NULL), "draw resident BSP placement");
#endif
	remixapi_InstanceInfo instance = bsp_placement(preview.mesh);
	return status(preview.api.DrawInstance(&instance), "submit live BSP");
}

static int upload_bsp(const struct structure_bsp *structure)
{
	struct preview_mesh *upload = malloc(sizeof(*upload));
	remixapi_MeshInfo geometry = {0};
	remixapi_MeshHandle mesh = NULL;
	unsigned int i;

	if (!upload)
		return FALSE;
	/* cseries wraps malloc/free as a pair, but does not wrap calloc. */
	memset(upload, 0, sizeof(*upload));
	++preview.mesh_generation;
	if (!pathtrace_scene_visit(structure, plan_texture, upload))
	{
		free(upload);
		return FALSE;
	}
#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_BAKED_IRRADIANCE_EXT
	if (preview.baked_scene)
	{
		/* Defer GPU work until the entire native index stream is validated. */
		for (i = 0; i < upload->planned; ++i)
		{
			if (!plan_baked_chart(&upload->sections[i]))
			{
				platform_log("OpenRemix preview: %s BSP %d section %u lightmap page %d unavailable; keeping native rendering",
					preview.map, preview.bsp, i, upload->sections[i].material.lightmap_bitmap);
				free(upload);
				retire_bsp();
				preview.native_only = TRUE;
				return TRUE;
			}
		}
		/* Leave authored texels intact. Bound the live triangle-light set. */
		if (preview.fixture_triangles && preview.fixture_triangles <= maximum_preview_fixture_triangles)
			preview.fixture_weight = 0.16f;
		platform_log("OpenRemix preview: map %s BSP %d, authored fixture sections %u, triangles %u, live weight %.2f",
			preview.map, preview.bsp, preview.fixture_sections, preview.fixture_triangles, preview.fixture_weight);
	}
#endif
	preview.scene_unlit = !preview.sky_available && !upload->scene_emits && !preview.local_light_count && !preview.baked_scene;
	if (preview.scene_unlit)
	{
		preview.texture_count = 0;
		preview.layered_textures = preview.masked_materials = preview.tinted_materials = 0;
#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_NORMAL_REPEAT_EXT
		preview.bump_textures = preview.specular_mask_textures = 0;
#endif
		free(upload);
		platform_log("OpenRemix preview: map %s BSP %d, keeping native baked lighting (no traceable lights)",
			preview.map, preview.bsp);
		return TRUE;
	}
	if (!upload_planned_textures())
	{
		free(upload);
		retire_bsp();
		preview.native_only = TRUE;
		return TRUE;
	}
	for (i = 0; i < upload->planned; ++i)
		if (!upload_surface(upload, &upload->sections[i]))
			break;
	if (i != upload->planned)
	{
		platform_log("OpenRemix preview: %s BSP %d section %u could not be uploaded; keeping native rendering",
			preview.map, preview.bsp, i);
		preview.native_only = TRUE;
	}
	else if (upload->count)
	{
		geometry.sType = REMIXAPI_STRUCT_TYPE_MESH_INFO;
		geometry.hash = 0x10000 + preview.mesh_generation;
		geometry.surfaces_count = upload->count;
		geometry.surfaces_values = upload->surfaces;
		status(preview.api.CreateMeshBatched(&geometry, &mesh), "upload live BSP");
	}
	for (i = 0; i < upload->count; i++)
	{
		free((void *)upload->surfaces[i].vertices_values);
		free((void *)upload->surfaces[i].indices_values);
	}
	if (preview.native_only)
	{
		free(upload);
		retire_bsp();
		return TRUE;
	}
	if (mesh)
		platform_log("OpenRemix preview: uploaded the resident BSP (%u/%u textured sections, %u texture bytes, %u coarser textures, %u uploaded mip levels, %u generated base mip chains, %u layered textures, %u radiosity materials)",
			upload->textured, upload->count, preview.texture_bytes, preview.mipmapped_textures, preview.texture_levels, preview.generated_base_mips, preview.layered_textures, preview.emitter_count);
#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_NORMAL_REPEAT_EXT
	if (mesh)
	{
		unsigned int masks = 0;
		for (i = 0; i < preview.texture_count; ++i)
			masks += preview.textures[i].detail.bump_is_specular_mask != 0;
		platform_log("OpenRemix preview: native environment bump maps on %u material textures", preview.bump_textures);
		if (masks)
			platform_log("OpenRemix preview: native RGB reflection masks %u/%u uploaded for %s BSP %d (%s)",
				preview.specular_mask_textures, masks, preview.map, preview.bsp,
				preview.specular_mask_supported ? "repeated mask" : "provider lacks RGB masks, using gloss only");
	}
#endif
	if (mesh)
	{
		unsigned int polished = 0, metals = 0, shared_base = 0, terrain = 0;
		platform_log("OpenRemix preview: native specular tints on %u materials for %s BSP %d (%s)",
			preview.tinted_materials, preview.map, preview.bsp,
			preview.specular_tint_supported ? "view dependent" : "provider lacks tint binding, scalar finish only");
		platform_log("OpenRemix preview: authored reflection masks on %u materials", preview.masked_materials);
		if (preview.layered_textures && !preview.layer_gloss_supported)
			platform_log("OpenRemix preview: layer gloss unavailable. Detail colors retained. Restore the matching OpenRemix provider for authored gloss.");
#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_DETAIL_EXT
		unsigned int cutout_layers = 0;
#endif
		for (i = 0; i < preview.texture_count; ++i)
		{
			polished += preview.textures[i].handle && preview.textures[i].roughness < 0.85f;
			metals += preview.textures[i].handle && preview.textures[i].metallic > 0.0f;
			terrain += preview.textures[i].handle && preview.textures[i].terrain;
			shared_base += preview.textures[i].handle && preview.textures[i].shared_base;
#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_DETAIL_EXT
			if (preview.textures[i].handle && preview.textures[i].alpha_tested &&
				(preview.textures[i].detail_bitmap[0] != NONE || preview.textures[i].detail_bitmap[1] != NONE ||
				preview.textures[i].detail_bitmap[2] != NONE))
				++cutout_layers;
#endif
		}
#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_DETAIL_EXT
		if (cutout_layers)
			platform_log("OpenRemix preview: authored color detail on %u cutout material textures", cutout_layers);
#endif
		if (terrain)
			platform_log("OpenRemix preview: dry terrain relief on %u textures", terrain);
		if (shared_base)
			platform_log("OpenRemix preview: reused base bitmaps across %u material variants", shared_base);
		platform_log("OpenRemix preview: authored reflection finish on %u textures (%u metallic)", polished, metals);
	}
	if (mesh && preview.baked_scene)
		platform_log("OpenRemix preview: native irradiance in %u of %u opaque BSP sections (%s)",
			preview.baked_sections, upload->count, upload->bsp_double_sided ? "mixed sidedness" : "front faces");
	preview.bsp_double_sided = upload->bsp_double_sided;
	free(upload);
	preview.mesh = mesh;
#ifdef REMIXAPI_SCENE_INSTANCE_TRANSFORM_EXT
	if (mesh && preview.add_scene_instances && preview.draw_scene_instances && preview.remove_scene_instances)
	{
		remixapi_InstanceInfo instance = bsp_placement(mesh);
		uint64_t placement = 0;
		if (status(preview.add_scene_instances(&instance, 1, &placement), "register resident BSP placement"))
		{
			preview.scene_instance = placement;
			platform_log("OpenRemix preview: retained BSP placement for %s:%d", preview.map, preview.bsp);
		}
	}
#endif
	return mesh != NULL;
}

/* The baked chart already pays for daylight. Leave room for the traced
 * sun and sky at a white diffuse surface (sun / pi + dome) before the
 * provider's tone mapper. Use one factor for RGB and no frame history.
 * Never let an extreme modded sky take more than a stop from the chart. */
static float traced_sky_exposure(const struct render_sky_outdoor_lighting *sky, int baked)
{
	const float base = 0.86f;
	if (baked)
	{
		const real_rgb_color *sun = &sky->sunlight_radiance;
		const real_rgb_color *dome = &sky->ambient_radiance;
		float red = sun->red / 3.14159265f + dome->red;
		float green = sun->green / 3.14159265f + dome->green;
		float blue = sun->blue / 3.14159265f + dome->blue;
		return base / (1.0f + MIN(1.0f, MAX(red, MAX(green, blue))));
	}
	return base;
}

/* The provider's direct API takes one sun and one dome per frame. Explicit
 * zero-radiance entries prevent a prior BSP's lighting carrying forward. */
static int upload_sky(short sky, int available, const struct render_sky_outdoor_lighting *lighting)
{
	struct render_sky_outdoor_lighting native = *lighting;
	remixapi_LightInfo light = {0};
	remixapi_LightInfoDistantEXT distant = {0};
	remixapi_LightInfoDomeEXT dome = {0};
	char exposure[24];

	if (preview.sunlight) preview.api.DestroyLight(preview.sunlight);
	if (preview.ambient) preview.api.DestroyLight(preview.ambient);
	preview.sunlight = preview.ambient = NULL;
	preview.sky = sky;
	preview.sky_available = available;
	if (preview.sky_available && preview.baked_scene)
	{
		/* The original lightmap already contains the full sky contribution.
		 * Keep a smaller traced sky for directional response and reflections. */
		native.sunlight_radiance.red *= 0.30f;
		native.sunlight_radiance.green *= 0.30f;
		native.sunlight_radiance.blue *= 0.30f;
		native.ambient_radiance.red *= 0.30f;
		native.ambient_radiance.green *= 0.30f;
		native.ambient_radiance.blue *= 0.30f;
	}
	snprintf(exposure, sizeof(exposure), "%.6f", traced_sky_exposure(&native,
		preview.sky_available && preview.baked_scene));
	if (!status(preview.api.SetConfigVariable("rtx.native.pathtrace.exposure", exposure), "set BSP exposure"))
		return FALSE;

	light.sType = REMIXAPI_STRUCT_TYPE_LIGHT_INFO;
	distant.sType = REMIXAPI_STRUCT_TYPE_LIGHT_INFO_DISTANT_EXT;
	distant.direction = (remixapi_Float3D){native.sunlight_direction.i, native.sunlight_direction.k,
		native.sunlight_direction.j};
	if (distant.direction.x == 0.0f && distant.direction.y == 0.0f && distant.direction.z == 0.0f)
		distant.direction.y = -1.0f;
	/* The provider samples a cone about this axis. Cap it at a hemisphere
	 * to keep even an over-broad authored source a valid direction. */
	distant.angularDiameterDegrees = MIN(native.sunlight_diameter * 57.2957795f, 179.0f);
	light.pNext = &distant;
	light.hash = 0x203;
	light.radiance = (remixapi_Float3D){native.sunlight_radiance.red, native.sunlight_radiance.green,
		native.sunlight_radiance.blue};
	if (!status(preview.api.CreateLight(&light, &preview.sunlight), "upload native sky sun"))
		return FALSE;

	dome.sType = REMIXAPI_STRUCT_TYPE_LIGHT_INFO_DOME_EXT;
	dome.transform.matrix[0][0] = dome.transform.matrix[1][1] = dome.transform.matrix[2][2] = 1.0f;
	light.pNext = &dome;
	light.hash = 0x204;
	light.radiance = (remixapi_Float3D){native.ambient_radiance.red, native.ambient_radiance.green, native.ambient_radiance.blue};
	if (!status(preview.api.CreateLight(&light, &preview.ambient), "upload native ambient sky"))
		return FALSE;
	platform_log("OpenRemix preview: sky %d sun dir (%.3f %.3f %.3f), radiance (%.3f %.3f %.3f), diameter %.2f deg; ambient (%.3f %.3f %.3f), exposure %s",
		sky, distant.direction.x, distant.direction.y, distant.direction.z,
		native.sunlight_radiance.red, native.sunlight_radiance.green, native.sunlight_radiance.blue,
		distant.angularDiameterDegrees, light.radiance.x, light.radiance.y, light.radiance.z, exposure);
	return TRUE;
}

/* Adapt GoatH1 c59aecdfd2: cast the traced flashlight from beside and above
 * the eye, retracted short of an obstruction. Keep the beam on the aim ray. */
static void traced_flashlight_pose(long unit_index, real influence,
	real_point3d *position, real_vector3d *forward)
{
	const struct render_camera *camera = &render.camera;
	const unsigned long collision_flags = FLAG(_collision_test_front_facing_surfaces_bit) |
		FLAG(_collision_test_back_facing_surfaces_bit) | FLAG(_collision_test_structure_bit) |
		FLAG(_collision_test_objects_bit) | _collision_test_objects_sight_blocking_flags;
	const real wall_margin = 0.02f;
	real_vector3d left, from_eye, aim_ray;
	real_point3d target;
	struct collision_result collision;
	real side, above, lamp_fraction = 1.0f, aim_fraction = 1.0f;

	cross_product3d(&camera->up, &camera->forward, &left);
	vector_from_points3d(&camera->position, position, &from_eye);
	side = dot_product3d(&left, &from_eye);
	side = side < 0.0f ? MIN(side, -0.2f) : MAX(side, 0.2f);
	above = MAX(dot_product3d(&camera->up, &from_eye), 0.24f);
	from_eye = (real_vector3d){side * left.i + above * camera->up.i,
		side * left.j + above * camera->up.j, side * left.k + above * camera->up.k};

	if (collision_test_vector(collision_flags, &camera->position, &from_eye, unit_index, &collision))
		lamp_fraction = PIN(collision.t - wall_margin / magnitude3d(&from_eye), 0.0f, 1.0f);
	point_from_line3d(&camera->position, &from_eye, lamp_fraction, position);

	scale_vector3d(&camera->forward, influence, &aim_ray);
	if (collision_test_vector(collision_flags, &camera->position, &aim_ray, unit_index, &collision))
		aim_fraction = PIN(collision.t, 0.0f, 1.0f);
	point_from_line3d(&camera->position, &aim_ray, aim_fraction, &target);
	vector_from_points3d(position, &target, forward);
	if (dot_product3d(forward, &camera->forward) <= 0.0f || normalize3d(forward) == 0.0f)
		*forward = camera->forward;
}

/* The native renderer has already selected and interpolated these lights for
 * this window. Submit just their world emitters, excluding biped-only copies. */
static void prepare_local_lights(void)
{
	struct preview_local_light active[maximum_preview_local_lights];
	unsigned int count = 0, slot;
	long first_person_unit = NONE;
	long i;

	if (render.local_player_index != NONE && !render.camera.mirrored &&
		director_get_perspective(render.local_player_index) == _director_perspective_first_person)
		first_person_unit = player_control_get_unit_index(render.local_player_index);

	for (i = 0; i < rasterizer_lights.light_count && count < NUMBEROF(active); ++i)
	{
		const struct rasterizer_light_submit_parameters *native = &rasterizer_lights.lights[i];
		struct preview_local_light *entry = &active[count];
		remixapi_LightInfo light = {0};
		real_point3d position = native->position;
		real_vector3d forward = native->forward;
		float cutoff, softness, influence, strength;

		if (native->source_index == NONE || native->radius <= 0.0f ||
			MAX(native->color.red, MAX(native->color.green, native->color.blue)) <= 0.0f)
			continue;
		memset(entry, 0, sizeof(*entry));
		entry->source = native->source_index;
		entry->sphere.sType = REMIXAPI_STRUCT_TYPE_LIGHT_INFO_SPHERE_EXT;
		/* Halo defines an influence radius. The provider needs a physical
		 * emitter radius and radiance for inverse-square falloff. */
		influence = MIN(native->radius, 12.0f);
		entry->sphere.radius = PIN(influence * 0.08f, 0.025f, 0.35f);
		strength = influence / entry->sphere.radius;
		strength *= strength * 0.025f;
		entry->radiance = (remixapi_Float3D){native->color.red * strength,
			native->color.green * strength, native->color.blue * strength};
		if (point_light_get_cone(native->definition, &cutoff, &softness))
		{
			if (first_person_unit != NONE && point_light_is_unit_flashlight(native->source_index, first_person_unit))
				traced_flashlight_pose(first_person_unit, influence, &position, &forward);
			entry->sphere.shaping_hasvalue = TRUE;
			entry->sphere.shaping_value.direction = (remixapi_Float3D){forward.i, forward.k, forward.j};
			entry->sphere.shaping_value.coneAngleDegrees = cutoff * 57.2957795f;
			entry->sphere.shaping_value.coneSoftness = softness;
		}
		entry->sphere.position = (remixapi_Float3D){position.x, position.z, position.y};

		for (slot = 0; slot < preview.local_light_count; ++slot)
		{
			struct preview_local_light *previous = &preview.local_lights[slot];
			if (previous->source != entry->source)
				continue;
			if (!memcmp(&previous->sphere, &entry->sphere, sizeof(entry->sphere)) &&
				!memcmp(&previous->radiance, &entry->radiance, sizeof(entry->radiance)))
				entry->handle = previous->handle;
			break;
		}
		if (!entry->handle)
		{
			light.sType = REMIXAPI_STRUCT_TYPE_LIGHT_INFO;
			light.pNext = &entry->sphere;
			light.hash = 0x500000000ULL + (uint32_t)entry->source;
			light.radiance = entry->radiance;
			if (!status(preview.api.CreateLight(&light, &entry->handle), "upload native local light"))
				continue;
		}
		/* Transfer ownership only when the same handle survives this update.
		 * A new handle for a moving light leaves its predecessor to retire below. */
		if (slot < preview.local_light_count && preview.local_lights[slot].handle == entry->handle)
			preview.local_lights[slot].handle = NULL;
		++count;
	}
	for (slot = 0; slot < preview.local_light_count; ++slot)
		if (preview.local_lights[slot].handle) preview.api.DestroyLight(preview.local_lights[slot].handle);
	if (count && !preview.local_light_count)
		platform_log("OpenRemix preview: native local lights active (%u), first at (%.2f %.2f %.2f), cone %.1f deg",
			count, active[0].sphere.position.x, active[0].sphere.position.z,
			active[0].sphere.position.y, active[0].sphere.shaping_value.coneAngleDegrees);
	memcpy(preview.local_lights, active, count * sizeof(*active));
	preview.local_light_count = count;
}

/* No instances may be queued for a frame that falls back before Present. */
static int submit_local_lights(void)
{
	unsigned int slot;

	for (slot = 0; slot < preview.local_light_count; ++slot)
		if (!status(preview.api.DrawLightInstance(preview.local_lights[slot].handle), "submit native local light"))
			return FALSE;
	return TRUE;
}

static int bsp_has_baked_lighting(const struct structure_bsp *structure)
{
	return structure->lightmap_group.index != NONE && structure->lightmaps.count > 0;
}

int pathtrace_provider_draw(const struct structure_bsp *structure, short bsp, short sky, const struct render_frustum *frustum)
{
	const char *map = cache_file_loaded_map_name();
	const char *scenario_name = global_scenario_index != NONE ? tag_get_name(global_scenario_index) : NULL;
	long tick = game_time_get();
	remixapi_CameraInfo camera_info = {0};
	remixapi_CameraTemporalEXT temporal = {0};
	remixapi_BackendCapabilitiesEXT capabilities = {0};
	struct render_sky_outdoor_lighting outdoor;
	int new_scene, new_sky, rewound, column, row, use_baked, outdoor_lighting, zombie_outdoors, denoise;
	const char *scene_samples;
	unsigned long camera_epoch = director_render_camera_epoch();

	if (!structure || !map || !*map || !strcmp(map, "ui") || strlen(map) >= sizeof(preview.map))
		return pathtrace_provider_error;
	outdoor_lighting = render_sky_get_outdoor_lighting(sky, &outdoor);
	/* A staged or renamed MCC cache reports its filename as the loaded map
	 * name. Its scenario tag still identifies the original lighting. */
	zombie_outdoors = outdoor_lighting &&
		((scenario_name && !csstrcasecmp(tag_name_strip_path(scenario_name), "fonzie's zombie apocalypse")) ||
		 !csstrcasecmp(map, "fonzie's zombie apocalypse") ||
		 !csstrcasecmp(map, "zombie_apocalypse_restored"));
	/* A sky does not imply an unbaked world. Use native BSP bindings for
	 * both trace modes, regardless of cache name, mode or bake tool. */
	use_baked = bsp_has_baked_lighting(structure);
	if (use_baked && !preview.baked_supported)
	{
		preview.history_pending = TRUE;
		return pathtrace_provider_no_sky;
	}
	denoise = zombie_outdoors && preview.denoiser_supported;
	scene_samples = preview.samples_setting;
	if (preview.default_samples && (use_baked || denoise))
		scene_samples = zombie_outdoors ? "2" : "1";
	if ((preview.baked_scene != use_baked || preview.zombie_outdoors != zombie_outdoors) &&
		(!status(preview.api.SetConfigVariable("rtx.native.pathtrace.denoiser",
			denoise ? "reblur-sh" : "off"),
			"set scene lighting denoiser") ||
		!status(preview.api.SetConfigVariable("rtx.native.pathtrace.samples",
			scene_samples), "set scene sample budget") ||
		!status(preview.api.SetConfigVariable("rtx.native.pathtrace.bounces",
			preview.indirect_light ? (use_baked ? "1" : "2") : "0"), "set scene bounce budget") ||
		!status(preview.api.SetConfigVariable("rtx.native.pathtrace.diffuseBounceGain",
			use_baked || zombie_outdoors || !preview.indirect_light ? "1.0" : "1.85"), "set scene bounce gain") ||
		!status(preview.api.SetConfigVariable("rtx.native.pathtrace.localSamples",
			use_baked ? "2" : "1"), "set local light sample budget") ||
		!status(preview.api.SetConfigVariable("rtx.native.pathtrace.localDirectClamp",
			use_baked ? "0.45" : "4.0"), "bound direct light outliers") ||
		!status(preview.api.SetConfigVariable("rtx.native.pathtrace.indirectClamp",
			use_baked && preview.indirect_light ? "0.15" : "1.5"), "bound indirect light outliers")))
		return pathtrace_provider_error;
	preview.zombie_outdoors = zombie_outdoors;
	rewound = tick < preview.last_tick;
	new_scene = preview.structure != structure || preview.bsp != bsp || preview.baked_scene != use_baked ||
		(use_baked && (preview.lightmap_group != structure->lightmap_group.index ||
			preview.lightmap_count != structure->lightmaps.count ||
			preview.lightmap_table != (uintptr_t)structure->lightmaps.address)) ||
		strcmp(map, preview.map);
	if (new_scene)
	{
		retire_bsp();
		preview.native_only = FALSE;
		preview.scene_unlit = FALSE;
		preview.baked_scene = use_baked;
		preview.fsr_reported = 0;
		preview.structure = structure;
		if (use_baked)
		{
			preview.lightmap_group = structure->lightmap_group.index;
			preview.lightmap_count = structure->lightmaps.count;
			preview.lightmap_table = (uintptr_t)structure->lightmaps.address;
		}
		preview.bsp = bsp;
		strcpy(preview.map, map);
		platform_log("OpenRemix preview: %s BSP %d uses %d indirect bounces at %s samples per pixel",
			map, bsp, preview.indirect_light ? (use_baked ? 1 : 2) : 0, scene_samples);
	}
	if (preview.native_only)
	{
		preview.history_pending = TRUE;
		return pathtrace_provider_no_sky;
	}
	preview.last_tick = tick;
	/* Live edits can retain the sky index. Compare the zero-initialized
	 * native sample before the baked-light attenuation in upload_sky. */
	new_sky = new_scene || sky != preview.sky || outdoor_lighting != preview.sky_available ||
		memcmp(&outdoor, &preview.sky_lighting, sizeof(outdoor));
	if (new_sky)
	{
		if (!upload_sky(sky, outdoor_lighting, &outdoor))
			return pathtrace_provider_error;
		preview.sky_lighting = outdoor;
	}
	prepare_local_lights();
	if (!preview.mesh && (!preview.scene_unlit || preview.sky_available || preview.local_light_count) && !upload_bsp(structure))
		return pathtrace_provider_error;
	if (preview.native_only || (!preview.sky_available && !preview.emitter_count && !preview.local_light_count && !preview.baked_sections) ||
		(preview.baked_scene && !preview.baked_sections))
	{
		preview.history_pending = TRUE;
		return pathtrace_provider_no_sky;
	}

	temporal.sType = REMIXAPI_STRUCT_TYPE_CAMERA_TEMPORAL_EXT;
	temporal.worldEpoch = preview.mesh_generation;
	/* Native-only frames advance the world without advancing the provider.
	 * Discard stale history once, even if the same camera and BSP return. */
	if (preview.history_pending || new_sky || rewound || preview.camera_epoch != camera_epoch)
	{
		preview.history_pending = FALSE;
		preview.camera_epoch = camera_epoch;
		++preview.history_generation;
		preview.temporal_readback_frames = 0;
		platform_log("OpenRemix preview: map %s BSP %d sky %d, world epoch %llu, history epoch %llu",
			map, bsp, sky, preview.mesh_generation, preview.history_generation);
	}
	temporal.historyResetEpoch = preview.history_generation;
	camera_info.sType = REMIXAPI_STRUCT_TYPE_CAMERA_INFO;
	camera_info.pNext = &temporal;
	/* Use the exact raster projection, including any view offsets. OpenRemix's
	 * world Y/Z are swapped and its view depth is positive in front. */
	for (column = 0; column < 4; ++column)
	{
		static const int halo_world_column[4] = {0, 2, 1, 3};
		for (row = 0; row < 4; ++row)
		{
			camera_info.view[column][row] = row == 3 ? (column == 3 ? 1.0f : 0.0f) :
				frustum->world_to_view.n[halo_world_column[column]][row] * (row == 2 ? -1.0f : 1.0f);
			camera_info.projection[column][row] =
				frustum->projection_matrix[column][row] * (column == 2 ? -1.0f : 1.0f);
		}
	}
	if (!status(preview.api.SetupCamera(&camera_info), "update live camera") ||
		!submit_local_lights() ||
		!draw_bsp() ||
		!status(preview.api.DrawLightInstance(preview.sunlight), "submit native sky sun") ||
		!status(preview.api.DrawLightInstance(preview.ambient), "submit native ambient sky") ||
		!present_world_frame())
		return pathtrace_provider_error;
	if (!preview.submitted)
	{
		preview.submitted = TRUE;
		platform_log("OpenRemix preview: submitted the first live camera");
	}
	if (!query_pathtrace_backend(&capabilities))
		return pathtrace_provider_unavailable;
	if (capabilities.activeBackend != REMIXAPI_RENDER_BACKEND_PATHTRACE_EXT)
	{
		if (!preview.warming_reported)
		{
			preview.warming_reported = TRUE;
			platform_log("OpenRemix preview: keeping the native view while traced pipelines prepare");
		}
		return pathtrace_provider_warming_up;
	}
	report_reconstruction();
	report_temporal_filtering();
	return pathtrace_provider_traced;
}
#else
struct render_frustum;
struct structure_bsp;
struct win32_shared_frame_description;

int pathtrace_provider_open(const char *path, unsigned int width, unsigned int height,
	int indirect_light, const char *fsr, long samples, long hitch_threshold, int temporal,
	struct win32_shared_frame_description *description)
{
	(void)path; (void)width; (void)height; (void)indirect_light; (void)fsr; (void)description;
	(void)samples; (void)hitch_threshold; (void)temporal;
	return 0;
}

int pathtrace_provider_draw(const struct structure_bsp *structure, short bsp, short sky, const struct render_frustum *frustum)
{
	(void)structure; (void)bsp; (void)sky; (void)frustum;
	return -1;
}

void pathtrace_provider_close_handles(struct win32_shared_frame_description *description)
{
	(void)description;
}

void pathtrace_provider_invalidate_scene(void)
{
}

void pathtrace_provider_close(void)
{
}
#endif

/* Only a submitted composite proves coverage. A new resident BSP can
 * reuse the same shared frame and render target as the previous one. */
void pathtrace_provider_report_composite(unsigned int width, unsigned int height, unsigned int draws)
{
#ifdef HALO_OPENREMIX_SDK
	if (!preview.composite_reported && preview.mesh && width && height && draws)
	{
		platform_log("OpenRemix preview: live BSP composited before the HUD at %ux%u (%u BSP coverage draws)",
			width, height, draws);
		preview.composite_reported = TRUE;
	}
#else
	(void)width; (void)height; (void)draws;
#endif
}

/* Discovery must not initialize Vulkan or load a provider DLL. */
int pathtrace_provider_has_layer_gloss_binding(void)
{
#if defined(HALO_OPENREMIX_SDK) && defined(REMIXAPI_STRUCT_TYPE_MATERIAL_DETAIL_EXT) && defined(REMIXAPI_BACKEND_LAYER_GLOSS_BIT_EXT)
	return 1;
#else
	return 0;
#endif
}

int pathtrace_provider_has_tint_binding(void)
{
#if defined(HALO_OPENREMIX_SDK) && defined(REMIXAPI_STRUCT_TYPE_MATERIAL_SPECULAR_TINT_EXT)
	return 1;
#else
	return 0;
#endif
}

int pathtrace_provider_has_mask_binding(void)
{
#if defined(HALO_OPENREMIX_SDK) && defined(REMIXAPI_STRUCT_TYPE_MATERIAL_SPECULAR_MASK_REPEAT_EXT)
	return 1;
#else
	return 0;
#endif
}
#endif
