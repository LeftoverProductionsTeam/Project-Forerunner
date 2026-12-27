"""Source checks for the bgfx renderer's present (#1047).

bg_blit cleared the window to black, then drew the picture with four of the
frame's transient vertices. A busy view could use those up first, and the
present then showed only its clear: the whole window, HUD included, went
black for as long as that view lasted. The present's quad and the channel
clear's are vertex buffers of their own now, made once, so a frame that runs
out of transient room loses some of its draws but still shows its picture,
and the draws it loses are counted (debug.gpu_stats) and logged once.
"""
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SOURCE = ROOT / "port" / "linux" / "src" / "d3d8_bgfx.inl"


def read():
	return SOURCE.read_text(encoding="utf-8")


def function_body(source, signature):
	start = source.rindex(signature)
	body = source.index("\n{", start)
	return source[body:source.index("\n}\n", body)]


def test_desktop_gamma_reaches_only_the_final_picture():
	source = read()
	blit = function_body(source, "static BOOL bg_blit_to(")
	assert blit.index("bg_output_gamma_set(!BGFX_HANDLE_IS_VALID(framebuffer))") < blit.index("bgfx_submit(view, bg.crt")
	mirror = function_body(source, "static void bg_openxr_menu_mirror(")
	assert mirror.index("bg_output_gamma_set(TRUE)") < mirror.index("bgfx_submit(view, bg.blit,")
	# The shared shader also draws internal targets and the traced world.
	for draw in ("bg.blit", "bg_pathtrace.program"):
		lines = source.splitlines()
		submits = [i for i, p in enumerate(lines) if "bgfx_submit(bg.view, " + draw + "," in p]
		assert submits and all(lines[i - 1].strip() == "bg_output_gamma_set(FALSE);" for i in submits)
	assert source.count("pow(max(color, vec3(0.0)), vec3(output_gamma.x))") == 2


def test_present_needs_no_transient_vertices():
	source = read()
	present = function_body(source, "static BOOL bg_blit(")
	assert "bg_blit_to(" in present
	assert "transient" not in present
	blit = function_body(source, "static BOOL bg_blit_to(")
	assert "transient" not in blit
	assert "bgfx_set_dynamic_vertex_buffer(0, bg.present_quad, 0, 4);" in blit
	# (its corners written again only when the letterbox changes)
	assert "bgfx_update_dynamic_vertex_buffer(bg.present_quad" in blit


def test_channel_clear_needs_no_transient_vertices():
	clear = function_body(read(), "static void bg_clear_channels(")
	assert "transient" not in clear
	assert "bgfx_set_vertex_buffer(0, bg.full_quad, 0, 4);" in clear


def test_quads_made_at_start():
	start = function_body(read(), "static BOOL bg_initialize(")
	layout = start.index("bgfx_vertex_layout_end(&bg.layout);")
	assert start.index("bg.full_quad = bgfx_create_vertex_buffer(") > layout
	assert start.index("bg.present_quad = bgfx_create_dynamic_vertex_buffer(4, &bg.layout") > layout


def test_starved_draws_counted():
	source = read()
	draw = function_body(source, "static void bg_draw(")
	assert "bg.stat_starved++;" in draw
	assert "bg.stat_starved / 60" in function_body(source, "static void bg_present(")


def test_overlay_room_left_by_the_scene():
	source = read()
	assert "#define BG_OVERLAY_RESERVE_VERTICES" in source
	draw = function_body(source, "static void bg_draw(")
	assert "vertex_count + BG_OVERLAY_RESERVE_VERTICES" in draw
	guard = draw.index("if (!interface_geometry_active)")
	assert guard < draw.index("vertices_needed += BG_HUD_RESERVE_VERTICES;")
	assert guard < draw.index("indices_needed += BG_HUD_RESERVE_INDICES;")
	assert "bg.stat_interface_starved++;" in draw


def test_weapon_meter_blends_use_their_own_constants(tmp_path):
	from harness import function, structure
	from test_hud_button_style import run_c

	source = read()
	draw = function_body(source, "static void bg_draw(")
	start = draw.index("if (meter.state)")
	submit = draw[start:draw.index("if (key.armor_wear)", start)]
	assert draw.index("bg_apply_textures();") < draw.index("bgfx_submit_occlusion_query(") < start
	assert "BGFX_VIEW_MODE_SEQUENTIAL" in function_body(source, "static void bg_view_set(")
	assert "&key, meter.state, stencil, back_stencil" in draw
	assert "&key, state, stencil, back_stencil" in draw
	blend = '\n'.join(function(source, name) for name in ('bg_blend_factor', 'bg_blend_operation', 'bg_blend_state'))
	run_c(tmp_path, r'''
#include <assert.h>
#include <stdint.h>
typedef uint32_t DWORD;
typedef int BOOL;
enum { D3DRS_ALPHABLENDENABLE, D3DRS_SRCBLEND, D3DRS_DESTBLEND, D3DRS_BLENDOP, D3DRS_BLENDCOLOR };
enum { D3DBLEND_CONSTANTCOLOR=0x8001, D3DBLEND_INVCONSTANTCOLOR, D3DBLEND_CONSTANTALPHA, D3DBLEND_INVCONSTANTALPHA };
enum { D3DBLENDOP_ADD, D3DBLENDOP_SUBTRACT, D3DBLENDOP_REVSUBTRACT, D3DBLENDOP_REVSUBTRACTSIGNED,
	D3DBLENDOP_MIN, D3DBLENDOP_MAX };
enum { BGFX_STATE_BLEND_ZERO=1, BGFX_STATE_BLEND_ONE, BGFX_STATE_BLEND_SRC_COLOR, BGFX_STATE_BLEND_INV_SRC_COLOR,
	BGFX_STATE_BLEND_SRC_ALPHA, BGFX_STATE_BLEND_INV_SRC_ALPHA, BGFX_STATE_BLEND_DST_ALPHA,
	BGFX_STATE_BLEND_INV_DST_ALPHA, BGFX_STATE_BLEND_DST_COLOR, BGFX_STATE_BLEND_INV_DST_COLOR,
	BGFX_STATE_BLEND_SRC_ALPHA_SAT, BGFX_STATE_BLEND_FACTOR, BGFX_STATE_BLEND_INV_FACTOR };
enum { BGFX_STATE_BLEND_EQUATION_ADD, BGFX_STATE_BLEND_EQUATION_SUB, BGFX_STATE_BLEND_EQUATION_REVSUB,
	BGFX_STATE_BLEND_EQUATION_MIN, BGFX_STATE_BLEND_EQUATION_MAX };
#define BGFX_STATE_WRITE_Z (1ULL << 38)
#define BGFX_STATE_BLEND_FUNC(src,dst) (((uint64_t)(src) << 12) | ((uint64_t)(dst) << 16))
#define BGFX_STATE_BLEND_EQUATION(op) ((uint64_t)(op) << 28)
enum { BGFX_DISCARD_NONE=0, BGFX_DISCARD_ALL=255 };
static DWORD D3D__RenderState[] = {1,0,0,D3DBLENDOP_ADD,0x80402010};
static struct { int view, test_active; } bg = {7,0};
''' + structure(source, 'bg_meter_pass') + '\n' + blend + r'''
static struct bg_meter_pass passes[2];
static int count, discard[2];
static void bgfx_set_state(uint64_t state, uint32_t rgba)
{
	assert(count < 2);
	passes[count].state = state;
	passes[count].rgba = rgba;
}
static void bgfx_submit(int view, int program, int depth, int flags)
{
	assert(view == 7 && program == 42 && !depth && count < 2);
	discard[count++] = flags;
}
static void draw(uint64_t base, DWORD src, DWORD dst)
{
	struct bg_meter_pass meter;
	uint32_t rgba;
	uint64_t state;
	int handle = 42;
	count = 0;
	D3D__RenderState[D3DRS_SRCBLEND] = src;
	D3D__RenderState[D3DRS_DESTBLEND] = dst;
	state = bg_blend_state(base, &rgba, &meter);
	bgfx_set_state(state, rgba);
	''' + submit + r'''
	assert(discard[count - 1] == BGFX_DISCARD_ALL);
}
int main(void)
{
	const uint64_t base = (1ULL << 49) | 0x37;
	const uint32_t tint = 0x40201080, alpha = 0x80808080;
	const int factor = BGFX_STATE_BLEND_FACTOR, inverse = BGFX_STATE_BLEND_INV_FACTOR;

	draw(base | BGFX_STATE_WRITE_Z, D3DBLEND_CONSTANTALPHA, D3DBLEND_CONSTANTCOLOR);
	assert(count == 2 && discard[0] == BGFX_DISCARD_NONE);
	assert(passes[0].rgba == tint && passes[0].state == (base | BGFX_STATE_BLEND_FUNC(BGFX_STATE_BLEND_ZERO, factor)));
	assert(passes[1].rgba == alpha && passes[1].state == (base | BGFX_STATE_WRITE_Z | BGFX_STATE_BLEND_FUNC(factor, BGFX_STATE_BLEND_ONE)));
	draw(base, D3DBLEND_INVCONSTANTCOLOR, D3DBLEND_INVCONSTANTALPHA);
	assert(count == 2 && passes[0].rgba == alpha && passes[1].rgba == tint);
	assert(passes[0].state == (base | BGFX_STATE_BLEND_FUNC(BGFX_STATE_BLEND_ZERO, inverse)));
	assert(passes[1].state == (base | BGFX_STATE_BLEND_FUNC(inverse, BGFX_STATE_BLEND_ONE)));

	draw(base, D3DBLEND_CONSTANTALPHA, 1);
	assert(count == 1 && passes[0].rgba == alpha);
	draw(base, D3DBLEND_INVCONSTANTALPHA, D3DBLEND_CONSTANTALPHA);
	assert(count == 1 && passes[0].rgba == alpha && passes[0].state == (base | BGFX_STATE_BLEND_FUNC(inverse, factor)));
	draw(base, D3DBLEND_CONSTANTCOLOR, 0x302);
	assert(count == 1 && passes[0].rgba == tint && passes[0].state == (base | BGFX_STATE_BLEND_FUNC(factor, BGFX_STATE_BLEND_SRC_ALPHA)));
	draw(base, 0x302, 0x303);
	assert(count == 1 && passes[0].state == (base | BGFX_STATE_BLEND_FUNC(BGFX_STATE_BLEND_SRC_ALPHA, BGFX_STATE_BLEND_INV_SRC_ALPHA)));
	bg.test_active = 1;
	draw(base, D3DBLEND_CONSTANTALPHA, D3DBLEND_CONSTANTCOLOR);
	assert(count == 1);
	bg.test_active = 0;
	D3D__RenderState[D3DRS_BLENDOP] = D3DBLENDOP_SUBTRACT;
	draw(base, D3DBLEND_CONSTANTALPHA, D3DBLEND_CONSTANTCOLOR);
	assert(count == 1 && passes[0].state == (base | BGFX_STATE_BLEND_FUNC(factor, factor) | BGFX_STATE_BLEND_EQUATION(BGFX_STATE_BLEND_EQUATION_SUB)));
	D3D__RenderState[D3DRS_BLENDOP] = D3DBLENDOP_ADD;
	D3D__RenderState[D3DRS_ALPHABLENDENABLE] = 0;
	draw(base, D3DBLEND_CONSTANTALPHA, D3DBLEND_CONSTANTCOLOR);
	assert(count == 1 && passes[0].state == base);
	return 0;
}
''')


def test_vertex_conversion_preserves_stream_and_constant_values(tmp_path):
	import re
	from harness import function
	from test_hud_button_style import run_c

	source = read()
	element = function(source, 'bg_vertex_element')
	types = sorted(set(re.findall(r'D3DVSDT_\w+', element)))
	run_c(tmp_path, r'''
#include <assert.h>
#include <string.h>
#define XGPU_VERTEX_ATTRIBUTE_COUNT 16
#define BG_VERTEX_BYTES 256
#define PLATFORM_PHYSICAL_TO_VIRTUAL(x) (x)
typedef int BOOL;
struct vertex_element { unsigned char reg, stream, type, bytes; unsigned short offset; };
struct vertex_shader_object { struct vertex_element elements[16]; unsigned long element_count; };
static struct { struct { void *data; unsigned long stride; } streams[16]; float attributes[16][4]; } device;
enum { D3DVSDT_NONE, ''' + ', '.join(types) + ' };\n' + element + '\n' + function(source, 'bg_vertices_convert') + r'''
int main(void)
{
	float vertices[3][5] = {{0}, {1,2,3,4,5}, {6,7,8,9,10}};
	float output[2][16][4], expected[2][16][4];
	struct vertex_shader_object d = {{
		{0,0,D3DVSDT_FLOAT3,12,0}, {9,0,D3DVSDT_FLOAT2,8,12},
		{0,0,D3DVSDT_FLOAT1,4,4}, {5,1,D3DVSDT_FLOAT4,16,0},
		{7,2,D3DVSDT_FLOAT1,4,0}, {8,0,D3DVSDT_NONE,0,0}
	}, 6};
	int i;
	device.streams[0].data = vertices;
	device.streams[0].stride = sizeof(vertices[0]);
	device.streams[1].data = vertices[1];
	memset(device.attributes, 0x3f, sizeof(device.attributes));
	for (i = 0; i < 2; ++i)
	{
		memcpy(expected[i], device.attributes, BG_VERTEX_BYTES);
		memcpy(expected[i][0], vertices[i+1], 12);
		expected[i][0][3] = 1;
		memcpy(expected[i][9], vertices[i+1]+3, 8);
		expected[i][9][2] = 0;
		expected[i][9][3] = 1;
		memcpy(expected[i][5], vertices[1], 16);
	}
	bg_vertices_convert((unsigned char *)output, &d, 1, 2);
	assert(!memcmp(expected, output, sizeof(output)));
	return 0;
}
''')


def test_repeated_binds_skip_only_unchanged_page_scans(tmp_path):
	from harness import function, structure
	from test_hud_button_style import run_c

	source = read()
	texture = function(source, 'bg_texture_get')
	vertex = function(source, 'bg_vertex_cache_get')
	for body, keys in ((texture, ('entry->data == data', 'entry->palette_hash == hash')),
	                   (vertex, ('!memcmp(entry->address, address', '!memcmp(entry->stride, stride',
	                             '!memcmp(entry->elements, declaration->elements'))):
		for key in keys:
			assert body.index(key) < body.index('bg_page_watch_hit(')
		assert body.index('bg_page_watch_store(') < body.index('memory_watch_protect(') < body.rindex('memory_watch_generation(')
	texture_scan = texture[texture.index('serial = memory_watch_serial();'):texture.index('if (refresh ||')]
	vertex_scan = vertex[vertex.index('serial = memory_watch_serial();'):vertex.index('/* (the registers')]
	guards = '\n'.join((structure(source, 'bg_page_watch'), function(source, 'bg_page_watch_hit'),
	                    function(source, 'bg_page_watch_store')))
	run_c(tmp_path, r'''
#include <assert.h>
#define BOOL int
''' + guards + r'''
struct item { struct bg_page_watch watch; unsigned long address, size; };
static struct { unsigned long frame; } bg;
static unsigned long stamp = 1, gen[8], scans, pages;
static unsigned long memory_watch_serial(void) { return stamp; }
static unsigned long memory_watch_generation(unsigned long address, unsigned long size)
{
	unsigned long page, newest = 0;
	++scans;
	for (page = address / 4096; page <= (address + size - 1) / 4096; ++page) {
		++pages;
		if (gen[page] > newest) newest = gen[page];
	}
	return newest;
}
static unsigned long texture_bind(struct item *entry, int *forced)
{
	unsigned long generation, serial;
	BOOL refresh = 0;
''' + texture_scan + r'''
	*forced = refresh;
	return generation;
}
static unsigned long vertex_bind(struct item *entry, int *forced)
{
	unsigned long address[16] = {4096, 6 * 4096}, stride[16] = {16, 0};
	unsigned long vertex_count = 512, stream, serial, generation = 0;
	BOOL refresh = 0;
''' + vertex_scan + r'''
	*forced = refresh;
	return generation;
}
int main(void)
{
	struct item texture = {{0}, 4096, 4 * 4096}, vertex = {0}, replacement = {{0}, 5 * 4096, 4096};
	unsigned long before;
	int forced, i;
	for (i = 0; i < 100; ++i) {
		assert(texture_bind(&texture, &forced) == 0);
		assert(vertex_bind(&vertex, &forced) == 0);
	}
	/* 100 binds, each formerly scanning 4 + 2 + 1 pages in three ranges. */
	assert(scans == 3 && pages == 7);
	gen[2] = ++stamp; /* aliased texture and vertex pages */
	assert(texture_bind(&texture, &forced) == 2);
	assert(vertex_bind(&vertex, &forced) == 2);
	gen[6] = ++stamp; /* zero-stride second stream */
	assert(vertex_bind(&vertex, &forced) == 3);
	assert(texture_bind(&texture, &forced) == 2 && !forced);
	before = scans;
	assert(texture_bind(&replacement, &forced) == 0 && forced && scans == before + 1);
	gen[2] = stamp; /* delayed page publication */
	++bg.frame;
	assert(texture_bind(&texture, &forced) == 3);
	gen[1] = stamp = ~0UL;
	assert(texture_bind(&texture, &forced) == ~0UL);
	gen[2] = stamp = 0;
	before = scans;
	assert(texture_bind(&texture, &forced) == ~0UL && forced);
	assert(texture_bind(&texture, &forced) == ~0UL && forced && scans == before + 2);
	gen[2] = ++stamp;
	assert(texture_bind(&texture, &forced) == ~0UL && forced);
	assert(vertex_bind(&vertex, &forced) == ~0UL && forced);
	return 0;
}
''')


def test_vertex_cache_checks_only_selected_constant_inputs(tmp_path):
	from harness import function
	from test_hud_button_style import run_c

	source = read()
	cache = function(source, 'bg_vertex_cache_get')
	check = cache[cache.index('/* (the registers'):cache.index('if (BGFX_HANDLE_IS_VALID(entry->buffer) && generation')]
	run_c(tmp_path, r'''
#include <assert.h>
#include <string.h>
#define XGPU_VERTEX_ATTRIBUTE_COUNT 16
struct vertex_shader_object {
	unsigned long *instructions, instruction_count;
	unsigned short bg_input_mask;
};
struct state { float attributes[16][4]; };
static struct state device, snapshot;
''' + function(source, 'bg_program_inputs') + r'''
static int changed(unsigned short inputs, unsigned short provided)
{
	struct state *entry = &snapshot;
	unsigned long index;
	int refresh = 0;
	enum {TRUE=1};
''' + check + r'''
	return refresh;
}
int main(void)
{
	unsigned long code[8] = {0, 1 << 9, 0, 0, 0, 15 << 9, 0, 0};
	struct vertex_shader_object first = {code, 1, 0}, both = {code, 2, 0};
	assert(bg_program_inputs(NULL) == 0xffff);
	assert(bg_program_inputs(&both) == 0x8002);
	device.attributes[15][3] = 1;
	assert(!changed(bg_program_inputs(&first), 0));
	assert(changed(bg_program_inputs(&both), 0));
	assert(!changed(bg_program_inputs(&both), 0x8000));
	device.attributes[1][0] = 1;
	assert(changed(bg_program_inputs(&first), 0));
	return 0;
}
''')


def test_cold_vertex_pressure_reuses_only_idle_ranges(tmp_path):
	from harness import function
	from test_hud_button_style import run_c

	source = read()
	cache = function(source, 'bg_vertex_cache_get')
	assert "bg.vertex_evictions = 0;" in source
	touch = cache[cache.index("if (entry->used_frame != bg.frame"):cache.index("if (entry->volatile_frame")]
	helpers = "\n".join(function(source, name) for name in
	                   ("bg_vertex_unlink", "bg_vertex_append", "bg_vertex_entry_release", "bg_vertex_cache_room"))
	run_c(tmp_path, r'''
#include <assert.h>
#include <stddef.h>
#define BOOL int
enum { FALSE, TRUE, BG_VERTEX_BYTES=256, BG_VERTEX_CACHE_BUDGET=256*100,
       BG_VERTEX_EVICTIONS_PER_FRAME=64 };
typedef struct { unsigned short idx; } bgfx_vertex_buffer_handle_t;
#define BGFX_INVALID_HANDLE {65535}
#define BGFX_HANDLE_IS_VALID(b) ((b).idx != 65535)
struct bg_vertex_entry {
	struct bg_vertex_entry *older, *newer;
	bgfx_vertex_buffer_handle_t buffer;
	unsigned long vertex_count, used_frame;
};
static struct {
	struct bg_vertex_entry *vertex_oldest, *vertex_newest;
	unsigned long vertex_cache_bytes, vertex_kept, vertex_evictions, frame;
} bg;
static struct { struct { unsigned maxVertexBuffers, maxDynamicVertexBuffers; } limits; } caps={{200,4}};
#define bgfx_get_caps() (&caps)
static int bg_vulkan, retired[100];
static void bg_vertex_buffer_release(bgfx_vertex_buffer_handle_t h)
{
	assert(h.idx < 100 && !retired[h.idx]++);
}
''' + helpers + r'''
static void touch(struct bg_vertex_entry *entry)
{
	''' + touch + r'''
}
int main(void)
{
	struct bg_vertex_entry ranges[100]={0};
	unsigned i;
	for (i=0; i<100; i++)
	{
		ranges[i].buffer.idx = i;
		ranges[i].vertex_count=1;
		bg_vertex_append(ranges+i);
		bg.vertex_kept++;
		bg.vertex_cache_bytes += BG_VERTEX_BYTES;
	}
	bg.frame=2;
	assert(!bg_vertex_cache_room(1) && !bg.vertex_evictions);
	touch(ranges);
	touch(ranges);
	assert(bg.vertex_newest==ranges && bg.vertex_oldest==ranges+1);
	bg.frame++;
	assert(!bg_vertex_cache_room(~0UL) && !bg.vertex_evictions);
	assert(bg_vertex_cache_room(1) && retired[1] && !BGFX_HANDLE_IS_VALID(ranges[1].buffer));
	assert(bg.vertex_kept==99 && bg.vertex_cache_bytes==99*BG_VERTEX_BYTES);
	assert(!bg_vertex_cache_room(80) && bg.vertex_evictions==64 && bg.vertex_kept==36);
	assert(!retired[0] && !retired[65]);
	bg.frame++;
	bg.vertex_evictions=0;
	bg_vulkan=1;
	assert(bg_vertex_cache_room(1) && bg.vertex_kept==1 && !retired[0]);
	assert(bg.vertex_oldest==ranges && bg.vertex_newest==ranges);
	assert(!bg_vertex_cache_room(100) && !retired[0]);
	bg.frame++;
	assert(bg_vertex_cache_room(100) && retired[0] && !bg.vertex_kept);
	assert(!bg.vertex_cache_bytes && !bg.vertex_newest && !bg.vertex_oldest);
	return 0;
}
''')


def test_vertex_cache_leaves_handles_for_streaming():
	source = read()
	cache = function_body(source, "static bgfx_vertex_buffer_handle_t bg_vertex_cache_get(")
	for create in ("bgfx_create_dynamic_vertex_buffer_mem(", "bgfx_create_vertex_buffer("):
		assert cache.index("bg_vertex_cache_room(") < cache.index(create) < cache.index("bg.vertex_kept++;")
	for drop in (cache, function_body(source, "static void bg_vertex_entry_free(")):
		assert "bg_vertex_entry_release(entry)" in drop
	retire = function_body(source, "static void bg_vertex_entry_release(")
	assert retire.index("bg_vertex_buffer_release(") < retire.index("bg.vertex_kept--;")
	release = function_body(source, "static void bg_vertex_buffer_release(")
	assert "bgfx_destroy_dynamic_vertex_buffer(bg_pooled_vertices(buffer))" in release
	assert "bgfx_destroy_vertex_buffer(buffer)" in release
	assert "bgfx_set_dynamic_vertex_buffer(0, bg_pooled_vertices(cached)" in source


def test_geometry_pages_batch_before_frame_and_retire_when_idle():
	source = read()
	draw = function_body(source, "static void bg_draw(")
	assert draw.index("bg_geometry_reserve(FALSE, vertex_count)") < draw.index("bgfx_create_vertex_buffer(")
	assert draw.index("bg_geometry_reserve(TRUE, generated)") < draw.index("bgfx_create_index_buffer(")
	assert draw.index("bgfx_set_dynamic_vertex_buffer(") < draw.index("vertex_page->used += vertex_count;")
	assert draw.index("bgfx_set_dynamic_index_buffer(") < draw.index("index_page->used += generated;")
	flush = function_body(source, "static void bg_geometry_flush(")
	for stream in ("vertex", "index"):
		assert flush.index(f"bgfx_update_dynamic_{stream}_buffer(") < flush.index("page->used = page->idle = 0;")
		assert flush.index("++page->idle") < flush.index(f"bgfx_destroy_dynamic_{stream}_buffer(")
	present = function_body(source, "static void bg_present(")
	assert present.index("bg_geometry_flush();") < present.index("frame_number = bgfx_frame(")


def test_geometry_overflow_is_bounded_and_retired_after_submission():
	draw = function_body(read(), "static void bg_draw(")
	short = draw.index("if (vertex_short || index_short)")
	limit = draw.index("BG_GEOMETRY_SPILL_DRAWS", short)
	create_vertices = draw.index("spill_vertices = bgfx_create_vertex_buffer(", limit)
	create_indices = draw.index("spill_indices = bgfx_create_index_buffer(", limit)
	assert "BG_GEOMETRY_SPILL_BYTES" in draw[limit:create_vertices]
	assert create_vertices < create_indices
	failed = draw.index("if (starved)", create_indices)
	assert draw.index("bgfx_destroy_vertex_buffer(spill_vertices)", failed) < draw.index("return;", failed)
	submit = draw.index("bgfx_submit(bg.view, handle", failed)
	assert draw.index("bgfx_destroy_vertex_buffer(spill_vertices)", submit) > submit
	assert draw.index("bgfx_destroy_index_buffer(spill_indices)", submit) > submit
	present = function_body(read(), "static void bg_present(")
	assert "bg.geometry_spill_bytes = 0;" in present
	assert "bg.geometry_spill_draws = 0;" in present
