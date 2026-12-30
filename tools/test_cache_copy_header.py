"""A map is copied to one of the cache slots (z:\\cache00N.map) before it is
played, and the copy writes the map's header last. A copy stopped before that
(cache_files_precache_map_end, when another map is asked for) left the slot
with the header of the map it held before, over that map's data partly
overwritten. The slot was then found for the old map again
(cached_map_file_read_header, cached_map_files_find_map) and its load failed:
"the cache file ... is damaged: its tag header's signature is wrong".

cache_files_precache_map_begin now clears the slot's header on its drive
before the copy starts (cached_map_file_write_blank_header), so a stopped
copy leaves a slot that holds no map. A slot whose header can't be written is
closed and takes no copy (cached_map_files_find_free_map passes it over).

The functions are taken from source/cache/cache_files_windows.c and compiled
with stand-ins over a disc of six slots in memory."""
import re
import shutil
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parent.parent
CACHE = (ROOT / "source" / "cache" / "cache_files_windows.c").read_text(encoding="utf-8")

FUNCTIONS = (
    "cached_map_file_get",
    "cached_map_file_invalidate",
    "cached_map_files_find_map",
    "cached_map_block_on_async_request",
    "cached_map_file_read_header",
    "cached_map_files_find_free_map",
    "cache_files_precache_map_begin",
    "cache_files_precache_map_end",
    "cache_files_open_cache_files",
)
# (new with the fix: a tree without it builds the test without it, and fails)
OPTIONAL = ("cached_map_file_write_blank_header",)


def function(source, name):
    match = re.search(r"^(?:static )?[a-z][^;\n]*\b" + name + r"\((?:[^;{]*?)\)\s*\n\{", source, re.M | re.S)
    if not match:
        return None
    return source[match.start():source.index("\n}\n", match.end()) + 3]


def publication_code():
    worker = (ROOT / "source/cache/cache_files_decompress_windows.c").read_text(encoding="utf-8")
    return "\n".join(function(worker, name) for name in (
        "cache_copy_payload_size", "cache_copy_FileIOCompletionRoutine", "cache_copy_publish_header", "cache_copy_get_status"))


HARNESS = r"""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef _WIN32
#include <strings.h>
#define _stricmp strcasecmp
#define _WIN32 1
#endif
#include <stdarg.h>
typedef int boolean;
#define TRUE 1
#define FALSE 0
#define NONE -1
#define HALO_64BIT 1
#define match_assert(file, line, x) ((void)0)
#define match_vassert(file, line, x, message) ((void)0)
#define csprintf(buffer, ...) (snprintf(buffer, sizeof(buffer), __VA_ARGS__), buffer)
static char temporary[256];
enum { _error_silent };
static void error(int kind, char const *format, ...) { (void)kind; (void)format; }
static void platform_log(char const *format, ...) { (void)format; }

typedef void *HANDLE;
#define INVALID_HANDLE_VALUE ((HANDLE)(long)-1)
typedef struct { unsigned long low, high; } FILETIME;
typedef struct { unsigned long Internal, Offset, OffsetHigh; HANDLE hEvent; } OVERLAPPED;
typedef void (*LPOVERLAPPED_COMPLETION_ROUTINE)(void);
#define WAIT_IO_COMPLETION 0xC0
static unsigned long SleepEx(unsigned long ms, boolean alertable) { (void)ms; (void)alertable; return 0; }
static unsigned long last_error;
static unsigned long GetLastError(void) { return last_error; }
static long CompareFileTime(FILETIME const *a, FILETIME const *b)
{
	return a->low < b->low ? -1 : a->low > b->low ? 1 : 0;
}
enum { _scenario_type_solo, _scenario_type_multiplayer, _scenario_type_main_menu };

#define HEADER_SIGNATURE 0x68656164
struct cache_file_header
{
	unsigned long head;
	long file_length;
	short scenario_type;
	char name[32];
	unsigned long checksum;
	char pad[2048 - 48];
};
struct cached_map_file
{
	HANDLE file;
	FILETIME last_modification_date;
	struct cache_file_header header;
};
enum { NUMBER_OF_CACHED_MAP_FILES = 6 };
struct cache_file_runtime_globals
{
	short open_map_file_index;
	boolean copy_in_progress;
	short copying_to_map_file_index;
	char copying_to_map_file_name[64];
	struct cached_map_file cached_map_files[NUMBER_OF_CACHED_MAP_FILES];
};
static struct cache_file_runtime_globals cache_file_globals;

/* ---------- the disc: six slots in memory */

enum { SLOT_BYTES = 8192 };
struct slot
{
	unsigned char bytes[SLOT_BYTES];
	unsigned long length;
	boolean stat_fail, resize_fail;
	boolean writes_fail;
	boolean closed;
};
static struct slot slots[NUMBER_OF_CACHED_MAP_FILES];
#define CACHE_FILE_TRACE(...) ((void)0)
#define ERROR_ALREADY_EXISTS 183
#define FILE_BEGIN 0
#define INVALID_SET_FILE_POINTER (~0UL)
#define INVALID_FILE_SIZE (~0UL)
#define CreateFileA(path,...) open_slot(path)
static HANDLE open_slot(const char *path) {
	int i = atoi(path + strlen("z:\\cache"));
	last_error = slots[i].length ? ERROR_ALREADY_EXISTS : 0;
	return &slots[i];
}
static unsigned long GetFileSize(HANDLE f, void *unused) {
	last_error = 0;
	return ((struct slot *)f)->stat_fail ? INVALID_FILE_SIZE : ((struct slot *)f)->length;
}
static unsigned long SetFilePointer(HANDLE f, long size, void *unused, int origin) {
	return size == SLOT_BYTES ? size : INVALID_SET_FILE_POINTER;
}
static boolean SetEndOfFile(HANDLE f) {
	struct slot *s = f;
	if (s->resize_fail) return FALSE;
	s->length = SLOT_BYTES;
	return TRUE;
}
static void cached_map_files_delete(short i) {
	while (++i < NUMBER_OF_CACHED_MAP_FILES) slots[i].length = 0;
}


static boolean CloseHandle(HANDLE file) { ((struct slot *)file)->closed = TRUE; return TRUE; }
static void GetFileTime(HANDLE file, FILETIME *date, void *a, void *b) { (void)file; (void)date; (void)a; (void)b; }
static void cache_file_blocking_io_completion_routine(void) {}

/* a request completes at once: TRUE, or 2 (failed) as the port's completion says */
static boolean cached_map_issue_async_read(HANDLE file, OVERLAPPED *overlapped, void *buffer, long size,
	long offset, volatile boolean *completion_flag, LPOVERLAPPED_COMPLETION_ROUTINE routine)
{
	(void)overlapped; (void)routine;
	memcpy(buffer, ((struct slot *)file)->bytes + offset, size);
	*completion_flag = TRUE;
	return TRUE;
}
static int header_writes;
static boolean cached_map_issue_async_write(HANDLE file, OVERLAPPED *overlapped, void *buffer, long size,
	long offset, volatile boolean *completion_flag, LPOVERLAPPED_COMPLETION_ROUTINE routine)
{
	struct slot *slot = file;

	(void)overlapped; (void)routine;
	if (slot->closed)
		return FALSE;
	if (offset == 0)
		header_writes++;
	if (slot->writes_fail)
	{
		*completion_flag = 2;
		return TRUE;
	}
	memcpy(slot->bytes + offset, buffer, size);
	*completion_flag = TRUE;
	return TRUE;
}

static boolean cache_file_header_verify(struct cache_file_header const *header, char const *path, boolean quiet)
{
	(void)path; (void)quiet;
	return header->head == HEADER_SIGNATURE && header->name[0];
}
static void cached_map_file_get_path(short index, char *path) { sprintf(path, "z:\\cache%03d.map", index); }
static void cached_map_file_set_modification_date(short index) { (void)index; }
static void cached_map_file_name_family(short index, char const *name) { (void)index; (void)name; }
static long cached_map_file_get_size(short index) { (void)index; return SLOT_BYTES; }
static HANDLE cached_map_file_get_handle(short index);

/* ---------- the rest of the game */

static char const *tag_name_strip_path(char const *name)
{
	char const *last = strrchr(name, '\\');

	return last ? last + 1 : name;
}
static char const *mcc_level_name(char const *name) { (void)name; return NULL; }
static boolean mcc_cache_require(char const *name, int flags) { (void)name; (void)flags; return FALSE; }
static boolean mcc_cache_available(char const *name) { (void)name; return FALSE; }
static void map_family_parse(char const *name, char *file, int size) { snprintf(file, size, "%s", name); }
static int damaged_errors, map_errors;
static void display_error_damaged_media(void) { damaged_errors++; }
static void cache_files_display_map_error(char const *name) { (void)name; map_errors++; }
static boolean mcc_share_game_downloading(const char *name) { (void)name; return FALSE; }
static boolean platform_offer_missing_map(const char *name) { (void)name; return FALSE; }
static char copy_buffer[64];
static void *texture_cache_steal_memory(long size) { (void)size; return copy_buffer; }
static void texture_cache_return_memory(void) {}
static long cache_copy_buffer_size(boolean copy_map) { (void)copy_map; return sizeof(copy_buffer); }
static HANDLE copying_to;
static void cache_copy_begin(void *buffer, long size, HANDLE file, long file_size, char const *path)
{
	(void)buffer; (void)size; (void)file_size; (void)path;
	copying_to = file;
}
static void cache_copy_end(void) { copying_to = NULL; }
static void cache_file_get_map_path(char const *name, char *path) { sprintf(path, "d:\\maps\\%s.map", name); }

/* the maps on the DVD */
static boolean cache_file_read_header_from_dvd(char const *name, struct cache_file_header *header)
{
	static char const *const maps[] = { "bloodgulch", "chillout", "dangercanyon", "putput" };
	int index;

	for (index = 0; index < 4; index++)
	{
		if (!_stricmp(name, maps[index]))
		{
			memset(header, 0, sizeof(*header));
			header->checksum = 42;
			header->head = HEADER_SIGNATURE;
			header->file_length = 4096;
			header->scenario_type = _scenario_type_multiplayer;
			snprintf(header->name, sizeof(header->name), "%s", maps[index]);
			return TRUE;
		}
	}
	return FALSE;
}

/* (prototypes, as the file has them) */
static struct cached_map_file *cached_map_file_get(short map_file_index);
static void cached_map_file_invalidate(short map_file_index);
static short cached_map_files_find_map(const char *map_name);
static void cached_map_file_read_header(short map_file_index);
static short cached_map_files_find_free_map(long file_length, short scenario_type);
static boolean cached_map_file_write_blank_header(short map_file_index);
boolean cache_files_precache_map_loaded(const char *map_name)
{
	return cached_map_files_find_map(tag_name_strip_path(map_name)) != NONE;
}

/* Final payload I/O completes inside the drain, after the last block was queued. */
#define CALLBACK
#define BIT_VECTOR_SET_FLAG(v,i,b) ((v)[0] = (b) ? (v)[0] | (1L<<(i)) : (v)[0] & ~(1L<<(i)))
#define BIT_VECTOR_SIZE_IN_LONGS(n) 1
#define any_bit_vector_flag_set(v,n) ((v)[0]!=0)
#define QueryPerformanceCounter(p) ((void)0)
#define ResetEvent(p) ((void)0)
#define SetEvent(p) ((void)0)
typedef long LARGE_INTEGER;
typedef float real;
enum { FILE_BLOCK_SIZE=0x20000, NUMBER_OF_READ_BUFFERS=8, NUMBER_OF_WRITE_BUFFERS=1, _read_buffer_base=0, _raw_read_offset=8,
       _write_buffer_base=9, _raw_write_offset=10, NUMBER_OF_OVERLAPPED_STRUCTURES=11,
       _copy_write_failed_bit=0, _copy_read_failed_bit=1, ALL_COPY_FAILURE_FLAGS=7 };
static struct simple_decompressor_definition {
    long overlapped_in_use_flags[1], overlapped_completed_flags[1];
    OVERLAPPED overlapped[11];
    long flags, async_write_bytes_left, async_read_bytes_left, read_file_size;
    real read_progress;
    int blocking, copy_thread, progress_update_event;
    struct { long size; } header;
} worker, *global_self=&worker;
static int stopped, published, failure, transferred;
static void cache_copy_set_flag(int bit) { worker.flags |= 1<<bit; }
static int cache_copy_stop_requested(void) { return stopped; }
static void cache_copy_wait_for_async_io(struct simple_decompressor_definition *self);
static void cache_copy_issue_write_raw(struct simple_decompressor_definition *self, void *header, long size, long offset) {
    published++;
}
enum { _copy_bad_file_bit=2, _cache_copy_bad_file_failure=0, _cache_copy_read_failure,
       _cache_copy_write_failure, _cache_copy_in_progress, _cache_copy_finished };
#define TEST_FLAG(flags,bit) ((flags)&(1L<<(bit)))
static int signaled;
static void Sleep(int ms) { worker.flags=1; signaled=1; }
static int WaitForSingleObject(int event,int ms) { return 1; }
static int cache_copy_compressed_file_complete(void) { return signaled; }
static unsigned long cache_copy_get_flags(void) { return worker.flags; }
@PUBLICATION@
static void cache_copy_wait_for_async_io(struct simple_decompressor_definition *self) {
    cache_copy_FileIOCompletionRoutine(failure, transferred, &self->overlapped[_write_buffer_base]);
}

@FUNCTIONS@

static HANDLE cached_map_file_get_handle(short index) { return cached_map_file_get(index)->file; }

/* ---------- the cases */

/* a slot holding a map, on the drive and in memory, copied on day `day` */
static void slot_holds(short index, char const *name, unsigned long day)
{
	struct cached_map_file *map_file = cached_map_file_get(index);
	struct cache_file_header header;

	cache_file_read_header_from_dvd(name, &header);
	memset(slots[index].bytes, 'A' + index, SLOT_BYTES);
	memcpy(slots[index].bytes, &header, sizeof(header));
	slots[index].length = SLOT_BYTES;
	map_file->header = header;
	map_file->last_modification_date.low = day;
}

/* the copy, as far as it got: the map's data, and its header last when it finished */
static void copy_writes(char const *name, boolean finished)
{
	struct slot *slot = copying_to;
	struct cache_file_header header;

	memset(slot->bytes + sizeof(header), 'z', SLOT_BYTES / 2);
	if (finished)
	{
		cache_file_read_header_from_dvd(name, &header);
		memcpy(slot->bytes, &header, sizeof(header));
	}
}

static void disc_reset(void)
{
	short index;

	memset(slots, 0, sizeof(slots));
	memset(&cache_file_globals, 0, sizeof(cache_file_globals));
	cache_file_globals.open_map_file_index = NONE;
	cache_file_globals.copying_to_map_file_index = NONE;
	for (index = 0; index < NUMBER_OF_CACHED_MAP_FILES; index++)
	{
		cache_file_globals.cached_map_files[index].file = &slots[index];
		cache_file_globals.cached_map_files[index].last_modification_date.low = 100 + index;
	}
	header_writes = damaged_errors = map_errors = 0;
	copying_to = NULL;
}

#define CHECK(x) do { if (!(x)) { printf("line %d: %s\n", __LINE__, #x); return 1; } } while (0)

/* a copy stopped before its header: the slot holds no map, the old one isn't found in it */
static int stopped_copy(void)
{
	disc_reset();
	slot_holds(3, "bloodgulch", 1);
	CHECK(cached_map_files_find_map("bloodgulch") == 3);
	CHECK(cache_files_precache_map_begin("levels\\test\\chillout\\chillout", TRUE));
	CHECK(copying_to == &slots[3]);
	copy_writes("chillout", FALSE);
	cache_files_precache_map_end();
	/* (before the fix: found in slot 3, over chillout's data, and its load was damaged) */
	CHECK(cached_map_files_find_map("bloodgulch") == NONE);
	CHECK(cached_map_files_find_map("chillout") == NONE);
	CHECK(!cache_files_precache_map_loaded("levels\\test\\bloodgulch\\bloodgulch"));
	/* and on the drive too, for the next run */
	CHECK(((struct cache_file_header *)slots[3].bytes)->head != HEADER_SIGNATURE);
	return 0;
}

/* a copy that finishes: the slot holds the new map, as before */
static int finished_copy(void)
{
	disc_reset();
	slot_holds(3, "bloodgulch", 1);
	CHECK(cache_files_precache_map_begin("levels\\test\\chillout\\chillout", TRUE));
	copy_writes("chillout", TRUE);
	cache_files_precache_map_end();
	CHECK(cached_map_files_find_map("chillout") == 3);
	CHECK(cached_map_files_find_map("bloodgulch") == NONE);
	return 0;
}

/* a slot whose header can't be written: no copy into it, it's closed, and the next map takes another */
static int header_write_fails(void)
{
	disc_reset();
	slot_holds(3, "bloodgulch", 1);
	slot_holds(4, "dangercanyon", 2);
	slots[3].writes_fail = TRUE;
	CHECK(!cache_files_precache_map_begin("levels\\test\\chillout\\chillout", TRUE));
	CHECK(copying_to == NULL);
	CHECK(!cache_file_globals.copy_in_progress);
	CHECK(damaged_errors == 1);
	CHECK(slots[3].closed);
	CHECK(cached_map_files_find_map("bloodgulch") == NONE);
	CHECK(cache_files_precache_map_begin("levels\\test\\chillout\\chillout", TRUE));
	CHECK(copying_to == &slots[4]);
	return 0;
}

/* a map already in its slot: nothing written */
static int already_cached(void)
{
	disc_reset();
	slot_holds(3, "bloodgulch", 1);
	CHECK(cache_files_precache_map_begin("levels\\test\\bloodgulch\\bloodgulch", TRUE));
	CHECK(header_writes == 0);
	CHECK(copying_to == NULL);
	CHECK(cached_map_files_find_map("bloodgulch") == 3);
	return 0;
}

enum { _cached_map_file_in_progress, _cached_map_file_success, _cached_map_file_failed };
static struct { int queue_map; char queued_map_name[64]; } main_globals;
static int queue_status;
static boolean cache_files_precache_in_progress(void) { return cache_file_globals.copy_in_progress; }
static short cache_files_precache_map_status(real *progress) { return queue_status; }
""" + function(CACHE, "cache_files_precache_map_abandon") + function(
    (ROOT / "source/main/main.c").read_text(encoding="utf-8"), "main_queue_map_private") + r"""
static int queued_map(void)
{
    disc_reset();
    CHECK(cache_files_precache_map_begin("chillout",TRUE));
    main_globals.queue_map=1;
    strcpy(main_globals.queued_map_name,"bloodgulch");
    queue_status=_cached_map_file_in_progress;
    main_queue_map_private();
    CHECK(main_globals.queue_map && header_writes==1);
    queue_status=_cached_map_file_failed;
    main_queue_map_private();
    CHECK(!main_globals.queue_map && cache_files_precache_in_progress());
    CHECK(!strcmp(cache_file_globals.copying_to_map_file_name,"bloodgulch"));
    CHECK(header_writes==2);
    return 0;
}

static int completion_order(void)
{
    real progress=0;
    disc_reset();
    memset(&worker,0,sizeof(worker));
    stopped=0;
    worker.header.size=4096;
    worker.copy_thread=1;
    worker.flags=1;
    signaled=0;
    CHECK(cache_copy_get_status(&progress)==_cache_copy_in_progress);
    worker.flags=0;
    worker.blocking=1;
    CHECK(cache_copy_get_status(&progress)==_cache_copy_write_failure);
    worker.blocking=0;
    worker.flags=0;
    CHECK(cache_copy_get_status(&progress)==_cache_copy_finished);
    stopped=1;
    CHECK(cache_copy_get_status(&progress)==_cache_copy_bad_file_failure);
    stopped=0;
    worker.header.size=0;
    CHECK(cache_copy_get_status(&progress)==_cache_copy_bad_file_failure);
    CHECK(progress==0);
    CHECK(cache_files_precache_map_begin("chillout",TRUE));
    cached_map_file_invalidate(cache_file_globals.copying_to_map_file_index);
    cache_files_precache_map_end();
    CHECK(!cache_file_globals.copy_in_progress && cached_map_files_find_map("chillout")==NONE);
    return 0;
}

static int final_write(void)
{
    for (int mode=0;mode<5;mode++) {
        memset(&worker,0,sizeof(worker));
        worker.async_write_bytes_left=4096;
        BIT_VECTOR_SET_FLAG(worker.overlapped_in_use_flags,_write_buffer_base,TRUE);
        stopped=mode==3; failure=mode==1; transferred=mode==2 ? 2048 : 4096;
        if(mode==4) worker.flags=2;
        published=0;
        cache_copy_publish_header(&worker);
        CHECK(!worker.overlapped_in_use_flags[0]);
        CHECK(published==(mode==0));
        if (mode==1 || mode==2) CHECK(worker.flags==1);
        if (failure) CHECK(!worker.overlapped_completed_flags[0]);
    }
    for (int count=16; count<=18; ++count) {
        memset(&worker,0,sizeof(worker));
        worker.header.size=500000;
        worker.read_file_size=2048+FILE_BLOCK_SIZE+17;
        worker.async_read_bytes_left=17;
        worker.overlapped[0].Offset=2048+FILE_BLOCK_SIZE;
        BIT_VECTOR_SET_FLAG(worker.overlapped_in_use_flags,0,TRUE);
        cache_copy_FileIOCompletionRoutine(0,count,&worker.overlapped[0]);
        CHECK(!worker.overlapped_in_use_flags[0]);
        CHECK(worker.flags==(count==17 ? 0 : 2));
        CHECK(worker.overlapped_completed_flags[0]==(count==17));
        CHECK(worker.async_read_bytes_left==(count==17 ? 0 : 17));
    }
    for (int i=_raw_read_offset; i<=_raw_write_offset; i+=2) {
        memset(&worker,0,sizeof(worker));
        BIT_VECTOR_SET_FLAG(worker.overlapped_in_use_flags,i,TRUE);
        cache_copy_FileIOCompletionRoutine(0,sizeof(worker.header)-1,&worker.overlapped[i]);
        CHECK(worker.flags==(i==_raw_read_offset ? 2 : 1));
        CHECK(!worker.overlapped_in_use_flags[0] && !worker.overlapped_completed_flags[0]);
    }
    return 0;
}

static int deferred_slots(void)
{
	disc_reset();
	cache_files_open_cache_files();
	for (int i=0; i<6; i++) CHECK(!slots[i].length);
	CHECK(header_writes == 0);
	slots[3].resize_fail = TRUE;
	CHECK(!cache_files_precache_map_begin("chillout", TRUE));
	CHECK(slots[3].closed && !copying_to && !header_writes);
	CHECK(cache_files_precache_map_begin("chillout", TRUE));
	CHECK(copying_to == &slots[4] && slots[4].length == SLOT_BYTES);
	copy_writes("chillout", TRUE);
	cache_files_precache_map_end();
	/* Empty slots before slot 4 must not discard the warm copy. */
	slots[3].closed = FALSE;
	cache_files_open_cache_files();
	CHECK(cached_map_files_find_map("chillout") == 4);
	CHECK(header_writes == 1);
	slots[4].stat_fail = TRUE;
	cache_files_open_cache_files();
	CHECK(slots[4].closed && cached_map_files_find_map("chillout") == NONE);
	CHECK(header_writes == 1 && slots[4].length == SLOT_BYTES);
	for (int i=0; i<6; i++) if (i!=4) CHECK(!slots[i].length);
	return 0;
}

int main(int argc, char **argv)
{
	static struct { char const *name; int (*run)(void); } const cases[] = {
		{ "stopped_copy", stopped_copy },
		{ "finished_copy", finished_copy },
		{ "header_write_fails", header_write_fails },
		{ "already_cached", already_cached },
		{ "deferred_slots", deferred_slots },
		{ "final_write", final_write },
		{ "completion_order", completion_order },
		{ "queued_map", queued_map },
	};
	unsigned index;

	for (index = 0; index < sizeof(cases) / sizeof(cases[0]); index++)
	{
		if (argc > 1 && strcmp(argv[1], cases[index].name))
			continue;
		if (cases[index].run())
		{
			printf("%s failed\n", cases[index].name);
			return 1;
		}
	}
	printf("ok\n");
	return 0;
}
"""


@pytest.fixture(scope="module")
def harness(tmp_path_factory):
    cc = shutil.which("clang") or shutil.which("cc") or shutil.which("gcc")
    if not cc:
        pytest.skip("no C compiler")
    bodies = []
    for name in FUNCTIONS:
        body = function(CACHE, name)
        assert body, name
        bodies.append(body)
    for name in OPTIONAL:
        body = function(CACHE, name)
        bodies.append(body or "static boolean %s(short index) { (void)index; return TRUE; }\n" % name)
    folder = tmp_path_factory.mktemp("cache_copy_header")
    source = folder / "cache_copy_header.c"
    text = HARNESS.replace("@PUBLICATION@", publication_code()).replace("@FUNCTIONS@", "\n".join(bodies))
    source.write_text(text, encoding="utf-8")
    binary = folder / "cache_copy_header"
    subprocess.run([cc, "-std=c99", "-O1", "-Wno-unused-function", "-o", str(binary), str(source)], check=True)
    return binary


@pytest.mark.parametrize("case", ["stopped_copy", "finished_copy", "header_write_fails", "already_cached", "deferred_slots", "final_write", "completion_order", "queued_map"])
def test_cache_copy_header(harness, case):
    result = subprocess.run([str(harness), case], capture_output=True, text=True)
    assert result.returncode == 0 and result.stdout.strip() == "ok", result.stdout

def test_server_ce_revision_verdict(tmp_path):
    from test_hud_button_style import run_c

    run_c(tmp_path, r'''
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef int boolean;
typedef unsigned long FILETIME;
typedef int HANDLE;
#define TRUE 1
#define FALSE 0
#define INVALID_FILE_SIZE (~0UL)
#define INVALID_HANDLE_VALUE (-1)
#define _stricmp strcmp
struct cache_file_header {long file_length,version,tag_data_offset,tag_data_size;unsigned long checksum;};
static struct {HANDLE file;struct cache_file_header header;} ce_map_file={7,{0,7,0,0,0}};
static char ce_refused_path[256],ce_refused_text[512],ce_refused_map_message[320],ce_refused_map_name[64];
static unsigned long ce_refused_revision,ce_refused_map_size,ce_refused_map_checksum;
static FILETIME ce_refused_written;
int platform_ce_tag_cache_ready=1;
#define map_family_find_version map_family_probe_version
#define map_family_find_mcc(...) 0
#define map_family_resources_ready(...) 1
#define map_family_kind(f) "CE"
#define MAP_REASON_MCC_UNSUPPORTED "wrong format"
#define ce_map_refusal_message() "invalid tags"
#define error(...) ((void)0)
#define console_warning(...) ((void)0)
static unsigned long ce_open_revision=10,host_revision=11,stamp=1;
static long ce_map_cache_version=7;
static char ce_map_name[64]="arena@ce";
static int probes,checks,bad,readable=1,available=1,opened=1,stamped=1;
static const char *selected="arena.map";
#define ce_map_name_is(n) 1
#define map_family_game_version(n) host_revision
#define map_family_parse(n,f,z) (strcpy(f,"arena"),1)
#define map_family_probe_version(f,n,r,p,z) (assert((f)==1 && (r)==host_revision && !strcmp(n,"arena")),++probes,strcpy(p,selected),available)
#define CreateFileA(p,a,s,b,c,d,e) (opened ? 4 : -1)
#define GetFileSize(f,p) 4096UL
#define ReadFile(f,h,z,n,o) ((h)->version=609,(h)->checksum=99,*(n)=(z),readable)
#define GetFileTime(f,a,b,t) (*(t)=stamp,stamped)
#define CompareFileTime(a,b) (*(a)!=*(b))
#define CloseHandle(f) assert((f)==4 || (f)==7)
#define cache_file_header_verify(h,p,b) 1
#define map_family_cache_version(f) 609
#define ce_map_check(...) (++checks,!bad)
#define ce_map_refusal() "invalid tags"
#define ce_map_refused_verify(n,p,c,v,z) strcpy(v,"test")
''' + function(CACHE, "ce_map_open") + "\n" + function(CACHE, "cache_files_ce_map_check") + r'''
int main(void) {
 char text[512];
 #define check() cache_files_ce_map_check(ce_map_name,text,sizeof(text))
 assert(!check() && !check() && checks==1);
 host_revision=12;bad=1;
 assert(check() && strstr(text,"invalid tags") && checks==2);
 assert(check() && checks==2);
 selected="sibling.map";bad=0;
 assert(!check() && checks==3);
 stamp++;bad=1;
 assert(check() && checks==4);
 stamp++;readable=0;
 assert(check() && checks==4);
 readable=1;bad=0;
 assert(!check() && checks==5);
 stamped=0;
 assert(!check() && !check() && checks==7);
 available=0;
 assert(check() && strstr(text,"unavailable"));
 available=1;opened=0;
 assert(check() && strstr(text,"cannot be opened"));
 host_revision=10;probes=0;
 assert(!check() && !probes && ce_map_file.file==7 && ce_map_cache_version==7);
 host_revision=12;opened=1;stamped=1;bad=1;checks=0;
 assert(!ce_map_open("arena@ce") && !ce_map_open("arena@ce") && checks==1);
 assert(ce_map_file.file==7 && ce_map_cache_version==7);
 selected="repair.map";
 assert(!ce_map_open("arena@ce") && checks==2);
 stamp++;bad=0;
 assert(ce_map_open("arena@ce") && checks==3 && ce_open_revision==12);
 assert(ce_map_file.file==4 && ce_map_cache_version==609);
 return 0;
}
''')
