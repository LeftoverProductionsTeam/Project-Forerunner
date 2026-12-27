"""Source checks for the bgfx renderer's Vulkan start on AMD GPUs and RADV
(game issue #1046), beside tools/test_bgfx_formats.py's depth formats.

Three things the Khronos validation layer found on Mesa's lavapipe, each
undefined on AMD's drivers where NVIDIA's shrug them off, and the fallback
for what is still unknown:

- a draw's textures were set before the targets were bound, and binding a
  fresh target (its clear) or a view's blits touched the view, a submit
  that dropped them: the draw went out with its samplers unbound
  (bg_apply_textures sets them last, after the view);
- the shader containers marked an input location the shader does not read
  with 0xffff, which bgfx's Vulkan renderer reads as instance data and
  gives a fallback input at a location another attribute has
  (0xfffe now, and tools/bgfx-patches/0005 leaves it out);
- bgfx told a swap chain it may switch between two present modes without
  asking the surface whether they are compatible, which Mesa's Wayland WSI
  says they are not (tools/bgfx-patches/0006);
- a Vulkan start leaves a note in the save root that the game's first
  frames after its first map loads remove (never the setup screen's); a note found at the next start means the last one closed before
  them, and that start draws with OpenGL and asks whether to stay there; the
  setting changes only on a yes.
"""
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SOURCE = ROOT / "port" / "linux" / "src" / "d3d8_bgfx.inl"
PATCHES = ROOT / "tools" / "bgfx-patches"


def read(path):
	return path.read_text(encoding="utf-8")


def function_body(source, signature):
	start = source.rindex(signature)
	body = source.index("\n{", start)
	return source[body:source.index("\n}\n", body)]


def test_textures_set_after_the_view():
	source = read(SOURCE)
	bind = function_body(source, "static void bg_bind_textures(")
	# (recorded, not set: the submit sets them)
	assert "bgfx_set_texture(" not in bind
	assert "bg_stage_textures[stage].handle = bg.blank;" in bind
	apply = function_body(source, "static void bg_apply_textures(")
	assert "bgfx_set_texture((uint8_t)stage, bg.samplers[stage], bg_stage_textures[stage].handle" in apply
	draw = function_body(source, "static void bg_draw(")
	assert draw.index("bg_bind_textures(&key, texture_scale);") < draw.index("bg_bind_targets(&has_depth)")
	view = draw.index("bg_view_set(bg.framebuffer, rect, FALSE);")
	textures = draw.index("bg_apply_textures();")
	assert view < textures < draw.index("bgfx_submit(bg.view, handle")
	assert textures < draw.index("bgfx_submit_occlusion_query(bg.view, handle")


def test_unread_input_locations_are_not_instance_data():
	container = function_body(read(SOURCE), "static char *bg_vulkan_container(")
	assert "used[index] ? bg_attribute_ids[index] : 0xfffe" in container
	assert ": 0xffff" not in container
	patch = read(PATCHES / "0005-vulkan-attribute-gaps.patch")
	assert "+++ b/src/renderer_vk.cpp" in patch
	added = [line[1:] for line in patch.splitlines() if line.startswith("+") and not line.startswith("+++")]
	assert any("else if (UINT16_MAX == id)" in line for line in added)


def test_present_modes_checked_for_compatibility():
	patch = read(PATCHES / "0006-vulkan-present-modes-compatible.patch")
	assert "+++ b/src/renderer_vk.cpp" in patch
	added = "\n".join(line[1:] for line in patch.splitlines() if line.startswith("+") and not line.startswith("+++"))
	assert "VK_STRUCTURE_TYPE_SURFACE_PRESENT_MODE_COMPATIBILITY_EXT" in added
	assert "vkGetPhysicalDeviceSurfaceCapabilities2KHR" in added
	assert "!presentModesCompatible(physicalDevice, m_surface, m_sci.presentMode" in added
	assert "s_renderVK->m_swapchainMaintenance1Supported = false;" in added


def test_patches_apply_in_order():
	names = sorted(path.name for path in PATCHES.glob("*.patch"))
	assert names.index("0005-vulkan-attribute-gaps.patch") < names.index("0006-vulkan-present-modes-compatible.patch")


def test_a_start_that_did_not_get_going_goes_to_opengl():
	source = read(SOURCE)
	start = function_body(source, "static BOOL bg_start(")
	check = start.index("if (bg_last_start_failed())")
	# (before bgfx starts, after the driver check: a blocklisted driver never
	# leaves a note)
	assert start.index("bg_vulkan_check(&init.vendorId") < check < start.index("bgfx_init(&init)")
	after = start[check:check + 600]
	assert "platform_offer_opengl();" in after
	assert "return FALSE;" in after
	# (the start itself never writes the setting: only the player's yes does)
	assert "config_write(" not in start
	assert start.index("bg_start_note();") > check
	assert "bg_vulkan && bg_start_note_wanted()" in start
	failed = function_body(source, "static BOOL bg_last_start_failed(")
	assert "remove(path);" in failed
	out = function_body(source, "static void bg_frame_out(")
	assert "++frames == BG_START_FRAMES" in out and "remove(path);" in out
	# (only the game's frames after its first map count: a start that closes
	# loading that map, past the setup screen, still leaves the note)
	assert "!bg_map_seen" in out
	assert "bg_map_seen = TRUE;" in function_body(source, "static void bg_warm(")
	present = function_body(source, "static void bg_present(")
	assert present.index("bg_warm();") < present.index("bgfx_frame(BGFX_FRAME_NONE);") < present.index("bg_frame_out();")
	launcher = function_body(source, "BOOL xgpu_bgfx_launcher_frame(")
	assert "bg_frame_out();" not in launcher
	assert 'getenv("HALO_BGFX_START_NOTE")' in function_body(source, "static BOOL bg_start_note_wanted(")


def test_opengl_for_good_only_on_a_yes():
	platform = read(ROOT / "port" / "linux" / "src" / "sdl_platform.c")
	offer = function_body(platform, "static void platform_opengl_offer(")
	assert '"Switch to OpenGL"' in offer and '"Not now"' in offer
	assert "SDL_ShowMessageBox(&question, &answer)" in offer
	# (a run nobody can answer is never asked and keeps the setting)
	quiet = offer.index("platform_run_is_quiet()")
	assert quiet < offer.index("SDL_ShowMessageBox(") and quiet < offer.index("config_write(")
	# (the setting is written on a yes and nowhere else)
	assert offer.count("config_write(") == 1
	yes = offer.index("if (answer == 1)")
	assert yes < offer.index('config_write("display.renderer", "gl");') < offer.index("else", yes)
	# (asked from the event loop, once the window is up)
	assert "platform_show_pending_message();\n\tplatform_opengl_offer();" in platform
	assert "void platform_offer_opengl(void);" in read(ROOT / "port" / "linux" / "src" / "sdl_platform.h")


def test_sdl_log_in_debug_txt():
	platform = read(ROOT / "port" / "linux" / "src" / "sdl_platform.c")
	initialize = function_body(platform, "BOOL platform_sdl_initialize(")
	assert "SDL_SetLogOutputFunction(platform_sdl_log, NULL);" in initialize
	assert "SDL_SetLogPriority(SDL_LOG_CATEGORY_VIDEO, SDL_LOG_PRIORITY_INFO);" in initialize
	assert 'platform_log("video: SDL %d.%d.%d, %s driver, %s window"' in platform

def test_pipeline_cache_retains_driver_bytes_and_serializes_publication():
	source = read(SOURCE)
	reader = function_body(source, "static bool bg_callback_cache_read(")
	writer = function_body(source, "static void bg_callback_cache_write(")
	worker = function_body(source, "static void *bg_compiler_thread(")
	assert "memcpy(bg_pipeline_read.bytes, data, size)" in reader
	assert "bg_pipeline_read.size == size && bg_pipeline_read.id == id" in writer
	assert "!memcmp(bg_pipeline_read.bytes, data, size)" in writer
	assert "bg_jobs.save_bytes <= BG_SHADER_CACHE_MAXIMUM - sizeof(*save) - size" in writer
	assert writer.index("memcpy(save->data, data, size)") < writer.index("bg_jobs.last_save = save")
	assert writer.index("while (bg_jobs.save_bytes)") < writer.index("bg_pipeline_store(")
	assert "while (!bg_jobs.first && (!bg_jobs.saves || bg_jobs.saving))" in worker
	assert worker.index("pthread_mutex_unlock(") < worker.index("bg_pipeline_store(") < worker.index("free(save)")
	assert "atexit(bg_pipeline_drain)" in source


def test_pending_draw_shaders_precede_background_in_request_order(tmp_path):
	"""Drive the real queue and readiness check at worker handoff boundaries."""
	from harness import function, structure
	from test_hud_button_style import run_c

	source = read(SOURCE)
	draw = function(source, "bg_draw")
	assert draw.index("bg.selecting_draw = TRUE;") < draw.index("bg_model_program(") < draw.index("bg.selecting_draw = FALSE;")
	assert "bg_shader_link_locked(job, bg_jobs.last);" in function(source, "bg_shader_get")
	worker = function(source, "bg_compiler_thread")
	take = worker.index("job = bg_jobs.first;")
	assert take < worker.index("bg_shader_unlink_locked(job);") < worker.index("pthread_mutex_unlock(", take)
	helpers = "\n".join(function(source, name) for name in (
		"bg_shader_link_locked", "bg_shader_unlink_locked", "bg_shader_hurry_locked", "bg_shader_ready"))
	run_c(tmp_path, r'''
#include <assert.h>
#include <stdlib.h>
#define TRUE 1
#define FALSE 0
#define HALO_SHADER_PREP 1
typedef int BOOL;
typedef unsigned long long Uint64;
typedef int bgfx_shader_handle_t;
#define BGFX_HANDLE_IS_VALID(h) ((h) != 0)
''' + structure(source, "bg_shader") + "\n" + structure(source, "bg_shader_job") + r'''
static struct { int lock; struct bg_shader_job *first, *last, *hurried_last; } bg_jobs;
static struct { int selecting_draw, test_active; struct {int translated;} account; } bg;
static int hidden;
static int render_enumerate_active(void) { return hidden; }
static void pthread_mutex_lock(int *lock) { assert(!*lock); *lock = 1; }
static void pthread_mutex_unlock(int *lock) { assert(*lock); *lock = 0; }
#define bg_shader_finish(...) abort()
#define bg_shader_failed(...) abort()
#define config_boolean(key) 0
#define platform_log(...) abort()
''' + helpers + r'''
static struct bg_shader shaders[6];
static struct bg_shader_job jobs[6];
static void enqueue(int i)
{
    shaders[i].job = &jobs[i];
    jobs[i].shader = &shaders[i];
    bg_shader_link_locked(&jobs[i], bg_jobs.last);
}
static void check(const char *order, int priority)
{
    struct bg_shader_job *p = bg_jobs.first, *prev = NULL, *last_priority = NULL;
    int i;
    assert(!bg_jobs.lock);
    for (i = 0; order[i]; ++i) {
        assert(p == &jobs[order[i]-'A'] && p->queued && p->previous == prev);
        assert(p->hurried == (i < priority));
        if (i < priority) last_priority = p;
        prev = p;
        p = p->next;
    }
    assert(!p && bg_jobs.last == prev && bg_jobs.hurried_last == last_priority);
}
static void take(void)
{
    struct bg_shader_job *job = bg_jobs.first;
    bg_shader_unlink_locked(job);
    assert(!job->next && !job->previous && !job->queued);
    /* A second draw while the worker compiles must not enqueue the job again. */
    assert(!bg_shader_ready(job->shader));
}
int main(void)
{
    int i;
    for (i = 0; i < 4; ++i) enqueue(i);
    assert(!bg_shader_ready(&shaders[3])); /* loading-screen key collection */
    bg.selecting_draw = 1;
    hidden = 1;
    assert(!bg_shader_ready(&shaders[3]));
    hidden = 0;
    bg.test_active = 1;
    assert(!bg_shader_ready(&shaders[3]));
    bg.test_active = 0;
    check("ABCD", 0);
    assert(!bg_shader_ready(&shaders[3])); /* tail to head */
    check("DABC", 1);
    assert(!bg_shader_ready(&shaders[1])); /* interior after first draw */
    assert(!bg_shader_ready(&shaders[3])); /* repeat */
    check("DBAC", 2);
    enqueue(4);
    assert(!bg_shader_ready(&shaders[0])); /* already at boundary */
    check("DBACE", 3);
    take(); take();
    check("ACE", 1);
    take();
    check("CE", 0);
    take(); /* already running, never promoted */
    check("E", 0);
    assert(!bg_shader_ready(&shaders[4]));
    check("E", 1);
    take();
    check("", 0);
    enqueue(5);
    check("F", 0);
    take();
    check("", 0);
    return 0;
}
''')


def test_disk_cache_trim_protects_shader_warmup(tmp_path):
	"""Exercise production eviction against an unsorted directory, without touching a real cache."""
	from test_hud_button_style import run_c

	source = read(SOURCE)
	start = source.index("struct bg_disk_entry\n{")
	trim = source[start:source.index("static void bg_cache_start(void)", start)]
	run_c(tmp_path, r'''
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BG_SHADER_CACHE_MAXIMUM 64
typedef unsigned long long Uint64;
enum { SDL_PATHTYPE_FILE = 1, SDL_PATHTYPE_DIRECTORY };
typedef struct { int type; Uint64 modify_time, size; } SDL_PathInfo;
struct file { char *name; SDL_PathInfo info; };
static struct { char map[64]; } bg_jobs;
static struct file *files;
static char *names[16];
static int count, failed, attempts[16], attempted, released;

static char **SDL_GlobDirectory(const char *folder, const char *pattern, int flags, int *length)
{
	int i;
	assert(!strcmp(folder, "cache") && !strcmp(pattern, "*") && flags == 0);
	for (i = 0; i < count; ++i) names[i] = files[i].name;
	names[count] = NULL;
	*length = count;
	return names;
}
static void SDL_free(void *p) { assert(p == names); ++released; }
static int lookup(const char *path)
{
	int i;
	assert(!strncmp(path, "cache/", 6));
	for (i = 0; i < count; ++i)
		if (!strcmp(path + 6, files[i].name)) return i;
	abort();
}
static int SDL_GetPathInfo(const char *path, SDL_PathInfo *info)
{
	*info = files[lookup(path)].info;
	return 1;
}
static int mock_remove(const char *path)
{
	int i = lookup(path);
	assert(attempted < count);
	attempts[attempted++] = i;
	return i == failed ? -1 : 0;
}
#define remove mock_remove
''' + trim + r'''
static void run(struct file *directory, int length, int fail)
{
	files = directory;
	count = length;
	failed = fail;
	attempted = released = 0;
	bg_cache_trim("cache");
	assert(released == 1);
}
int main(void)
{
	struct file mixed[] = {
		{"ffab0123456789ab.shader",   {SDL_PATHTYPE_FILE, 1, 4}},
		{"map-bloodgulch.programs",   {SDL_PATHTYPE_FILE, 2, 8}},
		{"0000000000000003.pipeline", {SDL_PATHTYPE_FILE, 9, 52}},
		{"0000000000000002.pipeline", {SDL_PATHTYPE_FILE, 7, 7}},
		{"0000000000000001.pipeline", {SDL_PATHTYPE_FILE, 6, 11}},
		{"notes.txt",                 {SDL_PATHTYPE_FILE, 0, 200}},
		{"0123456789abcdef.pipeline", {SDL_PATHTYPE_DIRECTORY, 0, 200}},
		{"0123456789abcdef.shader.tmp", {SDL_PATHTYPE_FILE, 0, 200}}
	};
	struct file shaders[] = {
		{"bbbbbbbbbbbbbbbb.shader", {SDL_PATHTYPE_FILE, 3, 40}},
		{"1111111111111111.shader", {SDL_PATHTYPE_FILE, 1, 10}},
		{"aaaaaaaaaaaaaaaa.shader", {SDL_PATHTYPE_FILE, 2, 24}}
	};
	assert(bg_disk_priority("map-bigass.v3.programs") == 2);
	assert(bg_disk_priority("map-child/file.programs") < 0);
	assert(bg_disk_priority("map-.programs") < 0);
	assert(bg_disk_priority("0123456789abcdef.shader.11.tmp") < 0);
	assert(bg_disk_priority("zzzzzzzzzzzzzzzz.pipeline") < 0);
	run(mixed, 3, -1); /* Exactly 64. */
	assert(!attempted);
	run(mixed, 8, -1); /* 82 owned bytes. Two older pipelines cover the excess. */
	assert(attempted == 2 && attempts[0] == 4 && attempts[1] == 3);
	run(mixed, 8, 4); /* The locked 11 bytes still count after the second attempt. */
	assert(attempted == 3 && attempts[0] == 4 && attempts[1] == 3 && attempts[2] == 2);
	run(shaders, 3, -1);
	assert(attempted == 1 && attempts[0] == 1);
	return 0;
}
''')


def test_vulkan_small_texture_retirement(tmp_path):
	"""Run the applied allocator with a fake driver and out-of-order retirements."""
	import shutil
	import subprocess
	import pytest

	tree = ROOT / "build/bgfx/bgfx"
	compiler = shutil.which("clang++")
	if not compiler or not (tree / "src/renderer_vk.cpp").exists():
		pytest.skip("Requires clang++ and the patched bgfx checkout")
	cpp = read(tree / "src/renderer_vk.cpp")
	header = read(tree / "src/renderer_vk.h")
	allocation = header[header.index("struct DeviceMemoryAllocationVK"):header.index("struct MemoryLruVK")]
	start = cpp.index("DeviceMemoryAllocationVK m_imagePage;")
	allocate = cpp[start:cpp.index("#endif", start)]
	start = cpp.index("if (NULL != alloc.imageRefs)")
	retire = cpp[start:cpp.index("#endif", start)]
	code = r"""
#define VK_NO_PROTOTYPES
#define BX_PLATFORM_WINDOWS 1
#include <vulkan_core.h>
#include <stdlib.h>
#include <assert.h>
void *g_allocator;
int pages, allocations, returns;
bool refuse, prefer;
bool recycled[133];
VkMemoryRequirements request = {65536, 65536, 1};
namespace bx {
	uint32_t alignUp(uint32_t a, uint32_t n) { return (a+n-1)&~(n-1); }
	void *alloc(void*, int bytes) { ++pages; return calloc(1, bytes); }
	void free(void*, void *p) { --pages; ::free(p); }
}
static auto vkGetImageMemoryRequirements2 = +[](VkDevice, const VkImageMemoryRequirementsInfo2*, VkMemoryRequirements2 *r) {
	r->memoryRequirements = request;
	((VkMemoryDedicatedRequirements*)r->pNext)->prefersDedicatedAllocation = prefer;
};
static void vkGetImageMemoryRequirements(VkDevice, VkImage, VkMemoryRequirements *r) { *r = request; }
""" + allocation + """
struct Render {
	VkDevice m_device = nullptr;
	VkResult allocateMemory(VkMemoryRequirements *r, VkMemoryPropertyFlags, DeviceMemoryAllocationVK *out, bool) {
		if (refuse && r->size >= 1048576) return VK_ERROR_OUT_OF_DEVICE_MEMORY;
		out->mem = (VkDeviceMemory)(uintptr_t)++allocations;
		out->size = (uint32_t)r->size;
		out->memoryTypeIndex = r->memoryTypeBits == 1 ? 0 : 1;
		return VK_SUCCESS;
	}
""" + allocate + """
	void release(DeviceMemoryAllocationVK alloc) {
		auto s_renderVK = this;
		do {
""" + retire + """
			assert(!alloc.imageRefs && !alloc.offset);
			assert(!recycled[(uintptr_t)alloc.mem]);
			recycled[(uintptr_t)alloc.mem] = true;
			++returns;
		} while (false);
	}
};
int main() {
	Render r;
	VkImageCreateInfo image = {};
	VkMemoryRequirements info = {};
	image.imageType = VK_IMAGE_TYPE_2D;
	image.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
	image.samples = VK_SAMPLE_COUNT_1_BIT;
	image.arrayLayers = 1;
	// A medium texture can consume existing room, without opening a
	// page itself. An oversized miss must leave that tail available.
	DeviceMemoryAllocationVK tail[4];
	r.m_imageBurst = 4;
	assert(VK_SUCCESS == r.allocateSampledImage(nullptr, image, info, &tail[0]));
	request.size = 524288;
	assert(VK_SUCCESS == r.allocateSampledImage(nullptr, image, info, &tail[1]));
	assert(tail[1].mem == tail[0].mem && tail[1].offset == 65536);
	assert(VK_SUCCESS == r.allocateSampledImage(nullptr, image, info, &tail[2]));
	assert(!tail[2].imageRefs && tail[2].mem != tail[1].mem);
	request.size = 458752;
	assert(VK_SUCCESS == r.allocateSampledImage(nullptr, image, info, &tail[3]));
	assert(tail[3].mem == tail[0].mem && tail[3].offset == 589824);
	assert(allocations == 2);
	for (int i = 0; i < 4; ++i) r.release(tail[i]);
	assert(returns == 2 && !pages && !r.m_imagePage.imageRefs);
	r.m_imageBurst = 0;
	request.size = 65536;
	DeviceMemoryAllocationVK a[128];
	for (int i = 0; i < 128; ++i) {
		if (i == 66) request.memoryTypeBits = 2;
		if (i == 82) request.alignment = 131072;
		prefer = i == 91;
		refuse = i >= 95;
		if (i == 111) vkGetImageMemoryRequirements2 = nullptr;
		assert(VK_SUCCESS == r.allocateSampledImage(nullptr, image, info, &a[i]));
		assert(a[i].offset % request.alignment == 0 && a[i].offset + request.size <= a[i].size);
		if (i < 4 || i == 91 || i >= 111) assert(!a[i].imageRefs);
		if (i == 4) assert(a[i].imageRefs);
		if (i == 66) assert(a[i].mem != a[i-1].mem);
		for (int j = 0; j < i; ++j)
			assert(a[i].mem != a[j].mem || a[i].offset >= a[j].offset + request.size);
	}
	for (int i = 127; i >= 0; i -= 2) r.release(a[i]);
	assert(pages > 0);
	for (int i = 0; i < 128; i += 2) r.release(a[i]);
	assert(allocations == returns && pages == 0 && !r.m_imagePage.imageRefs);
}
"""
	source = tmp_path / "retirement.cpp"
	binary = tmp_path / "retirement.exe"
	source.write_text(code)
	subprocess.run([compiler, "-std=c++17", "-I" + str(tree / "3rdparty/khronos/vulkan-local"),
		str(source), "-o", str(binary)], check=True, timeout=30)
	subprocess.run([str(binary)], check=True, timeout=10)

def test_vulkan_memory_pressure(tmp_path):
	"""Exercise the applied memory type search and retry with deterministic driver failures."""
	import shutil
	import subprocess
	import pytest

	tree = ROOT / "build/bgfx/bgfx"
	compiler = shutil.which("clang++")
	if not compiler or not (tree / "src/renderer_vk.cpp").exists():
		pytest.skip("Requires clang++ and the patched bgfx checkout")
	cpp = read(tree / "src/renderer_vk.cpp")
	header = read(tree / "src/renderer_vk.h")
	allocation = header[header.index("struct DeviceMemoryAllocationVK"):header.index("struct MemoryLruVK")]
	start = cpp.index("int32_t selectMemoryType(")
	methods = cpp[start:cpp.index("#if BX_PLATFORM_WINDOWS", cpp.index("return result;", start))]
	code = r"""
#define VK_NO_PROTOTYPES
#define BX_PLATFORM_WINDOWS 1
#include <vulkan_core.h>
#include <assert.h>
#include <stdio.h>
#define BX_UNUSED(x) (void)x
#define BX_TRACE(...)
#define BGFX_PROFILER_SCOPE(...)
struct ProfileResource {ProfileResource(int, uint64_t) {} };
enum { ResourceMemory, ResourceMemoryLru, ResourceVkAllocate };
namespace bx { template<typename T> T narrowCast(uint64_t size) { return T(size); } }
""" + allocation + r"""
struct Driver {
	VkPhysicalDeviceMemoryProperties m_memoryProperties = {};
	uint64_t m_heapAllocated[2] = {};
	int m_device = 0, m_allocatorCb = 0, calls = 0;
	VkResult failure = VK_ERROR_OUT_OF_DEVICE_MEMORY;
	bool allowAfterEviction = false;
	struct Cache {
		uint64_t totalSizeCached = 65536;
		int type = 1, evictions = 0;
		bool find(uint32_t size, int candidate, DeviceMemoryAllocationVK* out) {
			if (type != candidate || size != totalSizeCached) return false;
			out->mem = (VkDeviceMemory)1;
			out->memoryTypeIndex = type;
			out->size = size;
			totalSizeCached = 0;
			return true;
		}
		void evictAll() { ++evictions; totalSizeCached = 0; }
	} m_memoryLru;
	VkResult vkAllocateMemory(int, VkMemoryAllocateInfo* info, int, VkDeviceMemory* out) {
		++calls;
		if (!allowAfterEviction || !m_memoryLru.evictions) return failure;
		*out = (VkDeviceMemory)2;
		return VK_SUCCESS;
	}
	Driver() {
		m_memoryProperties.memoryTypeCount = 2;
		for (int i=0; i<2; i++) m_memoryProperties.memoryTypes[i] = {VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, (uint32_t)i};
	}
""" + methods + r"""
};
int main() {
	VkMemoryRequirements req = {65536, 256, 3};
	DeviceMemoryAllocationVK mem;
	Driver secondary;
	auto rc = secondary.allocateMemory(&req, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, &mem, false);
	fprintf(stderr, "secondary result=%d calls=%d\n", rc, secondary.calls);
	if (rc != VK_SUCCESS || mem.memoryTypeIndex != 1 || secondary.calls != 1) return 1;
	assert(!secondary.m_heapAllocated[1] && !secondary.m_memoryLru.evictions);
	Driver exact;
	exact.m_memoryLru.type = 0;
	assert(exact.allocateMemory(&req, 1, &mem, false) == VK_SUCCESS && !exact.calls);
	Driver retry;
	req.memoryTypeBits = 1;
	retry.allowAfterEviction = true;
	assert(retry.allocateMemory(&req, 1, &mem, false) == VK_SUCCESS);
	assert(retry.calls == 2 && retry.m_memoryLru.evictions == 1 && mem.memoryTypeIndex == 0);
	assert(retry.m_heapAllocated[0] == req.size);
	Driver exhausted;
	assert(exhausted.allocateMemory(&req, 1, &mem, false) == VK_ERROR_OUT_OF_DEVICE_MEMORY);
	assert(exhausted.calls == 2 && exhausted.m_memoryLru.evictions == 1 && !mem.mem);
	Driver lost;
	lost.failure = VK_ERROR_DEVICE_LOST;
	assert(lost.allocateMemory(&req, 1, &mem, false) == VK_ERROR_DEVICE_LOST);
	assert(lost.calls == 1 && !lost.m_memoryLru.evictions);
	Driver empty;
	empty.m_memoryLru.totalSizeCached = 0;
	assert(empty.allocateMemory(&req, 1, &mem, false) == VK_ERROR_OUT_OF_DEVICE_MEMORY);
	assert(empty.calls == 1 && !empty.m_memoryLru.evictions);
}
"""
	source = tmp_path / "pressure.cpp"
	binary = tmp_path / "pressure.exe"
	source.write_text(code)
	subprocess.run([compiler, "-std=c++17", "-I" + str(tree / "3rdparty/khronos/vulkan-local"),
		str(source), "-o", str(binary)], check=True, timeout=30)
	subprocess.run([str(binary)], check=True, timeout=10)
