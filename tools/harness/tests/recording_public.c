/*
RECORDING_PUBLIC.C (test)

The real filter of a recording's public copy (port/linux/game/network_recording.c,
public_records): what anyone may see of a game. A player's hardware id and
address never reach it, nor a hit's fair play verdict or the host's refused
moves; the rest is kept as it is. test_recording_public.py takes the record
types (records.inc) and the code (under_test.inc).
*/

#include "harness.h"

#include <stdio.h>
#include <errno.h>
#include <string.h>

#define csmemcpy(destination, source, size) memcpy((destination), (source), (size))
#define csmemset(destination, value, size) memset((destination), (value), (size))

#include "records.inc"
#include "../../../port/linux/include/hrec_audio.h"
#include <stdint.h>
#include <math.h>
struct recording_camera_sample { boolean cut, gap; short bsp; unsigned long tick, elapsed; byte *actors; unsigned long actor_bytes; byte *loose; unsigned long loose_bytes; byte *projectiles; unsigned long projectile_bytes; short *audio; unsigned audio_frames; };
static struct {
    struct recording_camera_sample samples[2020];
    long models[2], actor_frames, audio_packets;
    boolean cut;
    short rate, speed;
    boolean recovered;
    long count;
    boolean playing, loose_track, projectile_track;
    double frame;
} review;
#define RECORDING_BUFFER_BYTES 128
#define PUBLIC_MAXIMUM_BLOCKS 2
#define PUBLIC_MAXIMUM_BYTES 64
#define TICKS_PER_SECOND 30
#define csmemmove memmove
static int game_time_get(void);
static long config_integer(const char *key) { (void)key; return 30; }
static int writes;
static struct { int started, failed, own, client, noted, continuation, solo, solo_bsp; long last_tick, flushed_time;
    struct {long time;unsigned long length;byte *data;} pending[PUBLIC_MAXIMUM_BLOCKS];
    short pending_first,pending_count;unsigned long pending_bytes;
    unsigned long private_bytes, private_frames; FILE *public_file, *file; char name[128]; byte buffer[RECORDING_BUFFER_BYTES]; unsigned long length; } recording;
static unsigned long flushed;
static void recording_flush(void) { flushed = recording.length; recording.length = 0; }
static int flush_failed, closes, stopped, errors;
#define RECORDING_MAXIMUM_FILES 16
static int collisions, attempts, deleted, denied;
static FILE *fake_open(const char *mode)
{
    ++attempts;
    if (strcmp(mode, "wbx") || denied) { errno = EACCES; return NULL; }
    if (attempts <= collisions) { errno = EEXIST; return NULL; }
    return stdout;
}
#define DeleteFileA(path) (++deleted)
static void public_status_write(boolean live) { if (!live) stopped++; }
#define RECORDING_VERSION 2
#define fopen(path,mode) ((void)(path), fake_open(mode))
#define fwrite(data,bytes,count,file) ((void)(data), (void)(bytes), ++writes, (count))
#define fflush(file) (flush_failed ? EOF : 0)
#define ferror(file) 0
#define fclose(file) (++closes, 0)
#define error(level,message) (++errors)
#define event_gzip(data,length,out) NULL
#define event_log_free(data) ((void)0)
#include "under_test.inc"
#undef fopen
#undef fwrite
#undef fflush
#undef ferror
#undef fclose
#undef error

static byte in[1024];
static byte out[1024];
static unsigned long in_length;

/* a record: its type, its size, then the bytes */
static byte *record(byte type, unsigned long size)
{
	byte *at = in + in_length;

	at[0] = type;
	at[1] = (byte)size;
	at[2] = (byte)(size >> 8);
	at[3] = 0;
	at[4] = 0;
	in_length += 5 + size;
	return at + 5;
}

static byte *text(byte *at, char const *value)
{
	size_t length = strlen(value);

	*at++ = (byte)length;
	memcpy(at, value, length);
	return at + length;
}

/* a player record: tick, player 3, team 1, then the three texts */
static void player(char const *name, char const *hardware_id, char const *address)
{
	byte *at = record(_record_player, 4 + 1 + 1 + 1 + strlen(name) + 1 + strlen(hardware_id) + 1 + strlen(address));

	memset(at, 0, 4);
	at[4] = 3;
	at[5] = 1;
	at = text(at + 6, name);
	at = text(at, hardware_id);
	text(at, address);
}

/* whether the bytes are anywhere in the output */
static boolean found(byte const *bytes, unsigned long size, unsigned long length)
{
	unsigned long index;

	for (index = 0; index + size <= length; index++)
	{
		if (!memcmp(out + index, bytes, size))
			return TRUE;
	}
	return FALSE;
}

/* Exercise the native block reader with deterministic short reads. Keep
 * decoding, map identity, end markers and regional accounting separate. */
#define MAXIMUM_STRUCTURE_BSPS_PER_SCENARIO 16
#define MAP_SHARE_HASH_BYTES 32
#define REVIEW_MAX_BLOCK_BYTES 1024
#define REVIEW_MAX_FILE_BYTES 4096
#define MIN(a,b) ((a)<(b)?(a):(b))
enum { _scenario_type_solo=1 };
struct scenario { struct { int count; } structure_bsp_references; int type; };
static struct scenario scene;
static struct scenario *global_scenario_try_and_get(void) { return &scene; }
static boolean scenario_uses_regional_gameplay(struct scenario const *s) { return !s->type && s->structure_bsp_references.count != 0; }
static boolean review_camera_record(byte const *data, unsigned long size)
{
	if (size != 44) return FALSE;
	review.samples[review.count].bsp = NONE;
	review.samples[review.count++].tick = data[0];
	return TRUE;
}
#define review_inflate(...) FALSE
#define review_model_tag(record,length) ((void)0)
#define RECORDING_BLOCK_BYTES 1024
#define RECORDING_MAXIMUM_TAGS 2
#define MAXIMUM_NODES_PER_MODEL 64
#define _object_type_weapon 2
#define _object_type_projectile 5
#define VALID_INDEX(i,n) ((i)>=0 && (i)<(n))
#define valid_real_point3d(p) (isfinite((p)->x) && isfinite((p)->y) && isfinite((p)->z))
#define valid_real(x) isfinite(x)
static struct { struct { long count; } nodes; } model = {{1}};
#define model_definition_get(index) (&model)
static size_t limit, cursor;
static int io_error;
static size_t film_read(byte *dst, size_t bytes)
{
	size_t amount = MIN(bytes, limit - cursor);
	memcpy(dst, out + cursor, amount);
	cursor += amount;
	return amount;
}
#define fread(dst,width,count,file) film_read(dst, count)
#define feof(file) (cursor == limit)
#define ferror(file) io_error
#define error(level,fmt,problem,count) ((void)(problem))
#define MAX_PATH 128
#define RECORDING_FOLDER "d:\\recordings"
#define FILE_ATTRIBUTE_DIRECTORY 16
#define csstrcasecmp strcmp
typedef struct { unsigned dwFileAttributes, nFileSizeLow, nFileSizeHigh; char cFileName[MAX_PATH]; } WIN32_FIND_DATAA;
typedef int HANDLE;
#define INVALID_HANDLE_VALUE (-1)
static int entry, closes_find, library_size, reverse_library;
static boolean FindNextFileA(HANDLE exports, WIN32_FIND_DATAA *data)
{
    if (library_size) {
        if (++entry > library_size) return FALSE;
        memset(data, 0, sizeof(*data));
        data->nFileSizeLow = 128;
        snprintf(data->cFileName, MAX_PATH, "%02d.hrec", reverse_library ? library_size + 1 - entry : entry);
        return TRUE;
    }
    if (++entry > (exports ? 2 : 12)) return FALSE;
    memset(data, 0, sizeof(*data));
    data->nFileSizeLow = 128;
    snprintf(data->cFileName, MAX_PATH, "%02d.hrec", exports ? entry + 3 : entry);
    if (!exports && entry == 11) strcpy(data->cFileName, "..\\outside.hrec");
    if (!exports && entry == 12) data->dwFileAttributes = FILE_ATTRIBUTE_DIRECTORY;
    return TRUE;
}
static HANDLE FindFirstFileA(char const *pattern, WIN32_FIND_DATAA *data)
{
    int exports = !strcmp(pattern, RECORDING_FOLDER "\\exports\\*.hrec");
    if (!exports && strcmp(pattern, RECORDING_FOLDER "\\*.hrec")) return INVALID_HANDLE_VALUE;
    entry = 0;
    FindNextFileA(exports, data);
    return exports;
}
static void CloseHandle(HANDLE ignored) { (void)ignored; ++closes_find; }
static int campaign_clock, campaign_region, campaign_network, campaign_own, campaign_view, campaign_free;
static int starts, ends;
#define RECORDING_BLOCK_TICKS 300
#define REVIEW_MAX_FRAMES 216000
#define RECORDING_MAXIMUM_OBJECTS 8
#define RECORDING_OBJECT_BYTES 32
#define RECORDING_TAG_NAME_SIZE 96
static int config_boolean(char const *key) {return !strcmp(key,"network.record_my_games")?campaign_own:campaign_view;}
static int global_structure_bsp_index_get(void) {return campaign_region;}
static int game_time_get(void) {return campaign_clock;}
static int game_in_progress(void) {return 1;}
static int network_game_is_active(void) {return campaign_network;}
static int director_machinima_active(int i) {return !i && campaign_free;}
static char const *main_get_map_name(void) {return "levels\\a30\\a30";}
static void recording_note_where(void) {}
static void recording_start(char const *map)
{
 CHECK(recording.own && (map ? recording.solo && !strcmp(map,main_get_map_name()) : !recording.solo),"wrong private film identity");
 recording.private_bytes=recording.private_frames=recording.length=0;
 recording.noted=recording.continuation=FALSE;
 recording.started=TRUE;recording.file=stdout;recording.last_tick=campaign_clock;starts++;
}
static void recording_end(void)
{
 recording.started=recording.solo=recording.own=recording.client=FALSE;recording.file=NULL;ends++;
}
#ifndef NUMBEROF
#define NUMBEROF(a) (sizeof(a)/sizeof((a)[0]))
#endif
static void take_update(void) {}
static real const review_speeds[] = { 0.25f, 0.5f, 1.f, 2.f, 4.f };
#ifndef PIN
#define PIN(v,lo,hi) ((v)<(lo)?(lo):((v)>(hi)?(hi):(v)))
#endif
#include "review.inc"
#undef fread
#undef feof
#undef ferror
#undef error

static void actor_poses(void)
{
	byte pose[66] = { 7,0,0,0, 1,0, 42,0,0,0, 0,0, 1,0 };
	real radius = .4f;
	memcpy(pose + 26, &radius, 4);
	pose[62] = 255; pose[63] = 127; /* identity quaternion */
	pose[65] = 16; /* unit scale */
	CHECK(!review_pose_record(pose, sizeof(pose), _record_actors), "orphan actor track");
	review.count = 1;
	review.samples[0].tick = 7;
	CHECK(!review_pose_record(pose, sizeof(pose)-1, _record_actors), "partial pose");
	pose[10] = 2;
	CHECK(!review_pose_record(pose, sizeof(pose), _record_actors), "model tag outside table");
	pose[10] = 0;
	review.models[0] = NONE;
	CHECK(!review_pose_record(pose, sizeof(pose), _record_actors), "missing model");
	review.models[0] = 1;
	pose[12] = 2;
	CHECK(!review_pose_record(pose, sizeof(pose), _record_actors), "wrong skeleton");
	pose[12] = 1;
	pose[63] = 0;
	CHECK(!review_pose_record(pose, sizeof(pose), _record_actors), "invalid rotation");
	pose[63] = 127;
	CHECK(review_pose_record(pose, sizeof(pose), _record_actors), "valid snapshot lost");
	CHECK(!review_pose_record(pose, sizeof(pose), _record_actors), "duplicate snapshot");
	CHECK(!network_recording_review_has_loose_weapons(), "old film masked ground weapons");
	CHECK(!review_pose_record(pose, sizeof(pose), _record_loose_weapons), "ground track accepted a biped");
	pose[13] = _object_type_weapon;
	pose[6] = 43;
	CHECK(review_pose_record(pose, sizeof(pose), _record_loose_weapons), "dropped weapon lost");
	CHECK(!review_pose_record(pose, sizeof(pose), _record_loose_weapons), "duplicate ground track");
	CHECK(!memcmp(review.samples[0].loose, pose, sizeof(pose)), "dropped pose changed");
	review.count = 2; review.frame = 1; review.samples[1].tick = 9;
	CHECK(network_recording_review_has_loose_weapons(), "live floor leaked between samples");
	CHECK(review_actor_sample() == 0, "snapshot lost between samples");
	review.samples[1].cut = TRUE;
	CHECK(review_actor_sample() == NONE, "actor carried across cut");
	CHECK(network_recording_review_has_actors(), "live actors exposed across cut");
	CHECK(network_recording_review_has_loose_weapons(), "live weapons exposed across cut");
	review.samples[1].cut = FALSE; review.samples[1].tick = 11;
	CHECK(review_actor_sample() == NONE, "expired snapshot reused");
	CHECK(network_recording_review_has_loose_weapons(), "live weapons exposed after pose expired");
	CHECK(!network_recording_review_has_projectiles(), "old film masked live projectiles");
	pose[0] = 11;
	CHECK(!review_pose_record(pose, sizeof(pose), _record_projectiles), "weapon admitted as projectile");
	pose[13] = _object_type_projectile;
	CHECK(review_pose_record(pose, sizeof(pose), _record_projectiles), "flight between actor samples lost");
	CHECK(!memcmp(review.samples[1].projectiles, pose, sizeof(pose)), "projectile changed");
	CHECK(network_recording_review_has_projectiles(), "paused projectile leaked");
	CHECK(!review_pose_record(pose, sizeof(pose), _record_projectiles), "duplicate projectile track");
	CHECK(!review_pose_record(pose, sizeof(pose), _record_actors), "projectile admitted as unit");
	pose[4] = 0;
	CHECK(!review_pose_record(pose, 6, _record_loose_weapons), "orphan weapon track");
	CHECK(review_pose_record(pose, 6, _record_actors), "empty scene lost");
	CHECK(review_pose_record(pose, 6, _record_loose_weapons) && network_recording_review_has_loose_weapons(),
	      "last pickup exposed live weapons");
	for (int i = 0; i < 2; ++i) {
		free(review.samples[i].actors);
		free(review.samples[i].loose);
		free(review.samples[i].projectiles);
	}
}

static boolean open_take(size_t bytes, boolean recovered)
{
	unsigned long budget = sizeof(out);
	byte hash[MAP_SHARE_HASH_BYTES] = {0};
	memset(&review, 0, sizeof(review));
	cursor = 0;
	limit = bytes;
	byte scratch[2 * REVIEW_MAX_BLOCK_BYTES];
	if (!review_read(NULL, 1, "a", hash, &budget, scratch, scratch + REVIEW_MAX_BLOCK_BYTES)) return FALSE;
	CHECK(review.count == 1 && review.recovered == recovered, "wrong camera recovery state");
	return TRUE;
}

static void camera_recovery(void)
{
	byte *map, *tail;
	size_t prefix, n;
	memcpy(out, "HREC\2\0\0\0", 8);
	record(_record_game, 6)[4] = 30;
	map = record(_record_map, 3 + MAP_SHARE_HASH_BYTES);
	map[0] = map[1] = 1;
	map[2] = 'a';
	record(_record_camera, 44)[0] = 7;
	out[8] = 'R';
	out[9] = out[13] = (byte)in_length;
	memcpy(out + 17, in, in_length);
	prefix = 17 + in_length;
	tail = out + prefix;
	tail[0] = 'R';
	tail[1] = tail[5] = 9;
	tail[9] = _record_end;
	tail[10] = 4;
	tail[14] = 7;
	CHECK(!open_take(prefix - 1, TRUE), "partial first block");
	for (n = 0; n < 18; ++n)
		CHECK(open_take(prefix + n, TRUE), "interrupted end at %u", (unsigned)n);
	CHECK(open_take(prefix + 18, FALSE), "complete film");
	CHECK(!open_take(prefix + 19, FALSE), "bytes after end");
	tail[14] = 6;
	CHECK(!open_take(prefix + 18, TRUE), "bad end tick");
	tail[0] = 'G';
	CHECK(!open_take(prefix + 18, TRUE), "bad compression");
	tail[0] = 'X';
	CHECK(!open_take(prefix + 1, TRUE), "unknown block");
	io_error = 1;
	CHECK(!open_take(prefix, TRUE), "I/O failure");
	io_error = 0;
	scene.type = _scenario_type_solo;
	scene.structure_bsp_references.count = 2;
	CHECK(open_take(prefix, TRUE), "legacy unmarked camera track rejected");
	map = record(_record_camera_bsp, 6);
	map[0] = 7;
	map[4] = 1;
	out[9] = out[13] = (byte)in_length;
	memcpy(out + 17, in, in_length);
	campaign_region = 0;
	CHECK(!open_take(17 + in_length, TRUE), "wrong campaign BSP accepted");
	campaign_region = 1;
	CHECK(open_take(17 + in_length, TRUE), "matching campaign BSP rejected");
	scene.structure_bsp_references.count = 2;
	CHECK(!open_take(prefix, TRUE), "missing regional identity");
	scene.structure_bsp_references.count = 0;
	out[17 + (map - in) + 3] = 1;
	CHECK(!open_take(prefix, TRUE), "wrong map hash");
}

int main(int argc, char **argv)
{
	char const *case_name = argc > 1 ? argv[1] : "";
	if (!strcmp(case_name, "network-segments"))
	{
		recording.started=recording.client=recording.noted=TRUE;
		recording.file=stdout;
		recording.private_frames=REVIEW_MAX_FRAMES;
		recording_continue_private_game();
		CHECK(!starts && !ends, "split an administrator archive");
		recording.own=TRUE;
		recording_continue_private_game();
		CHECK(starts==1 && ends==1 && recording.client && recording.own &&
			recording.noted && recording.continuation, "lost private client state");
		recording_continue_private_game();
		CHECK(starts==1 && !recording.private_frames, "immediate second rollover");
		recording.client=FALSE;
		recording.private_bytes=REVIEW_MAX_FILE_BYTES-800;
		recording.length=100;
		recording_continue_private_game();
		CHECK(starts==2 && ends==2 && !recording.client && recording.own &&
			!recording.private_bytes && !recording.length, "host exceeded decoded budget");
		return 0;
	}
	if (!strcmp(case_name, "solo-campaign"))
    {
        scene.type=_scenario_type_solo;scene.structure_bsp_references.count=2;
        campaign_view=1;recording_solo_frame();
        campaign_own=1;campaign_network=1;recording_solo_frame();
        campaign_network=0;campaign_view=0;recording_solo_frame();
        CHECK(!starts,"recorded without private camera consent or during networking");
        campaign_free=1;campaign_clock=90;recording_solo_frame();
        campaign_clock=165;recording_solo_frame();recording_solo_frame();
        CHECK(starts==1 && recording.last_tick==165,"render rate advanced campaign clock");
        campaign_region=1;recording_solo_frame();
        CHECK(starts==2 && ends==1 && recording.solo_bsp==1,"merged campaign regions");
        campaign_clock=11;recording_solo_frame();
        CHECK(starts==3 && ends==2 && recording.last_tick==11,"checkpoint rewind lost recording");
        recording.private_bytes=REVIEW_MAX_FILE_BYTES-RECORDING_BUFFER_BYTES;recording_solo_frame();
        CHECK(starts==4 && ends==3 && !recording.private_bytes,"oversize film unrecoverable");
        campaign_free=0;campaign_view=1;recording_solo_frame();
        CHECK(starts==4 && ends==3,"player view failed");
        campaign_own=0;recording_solo_frame();network_recording_solo_end();
        CHECK(ends==4 && !recording.file,"disabled campaign recording stayed open");
        return 0;
    }
    if (!strcmp(case_name, "regional-camera"))
	{
		recording.file = stdout;
		recording.length = RECORDING_BUFFER_BYTES - 59;
		CHECK(recording_camera_begin(TRUE, 0) && flushed == RECORDING_BUFFER_BYTES - 59,
			"regional camera split from its BSP at block boundary");
		CHECK(recording_begin(_record_camera_bsp, 6) && recording.length == 60, "incomplete pair");
		flushed = 0;
		recording.length = RECORDING_BUFFER_BYTES - 60;
		CHECK(recording_camera_begin(TRUE, 1) && recording_begin(_record_camera_bsp, 6) &&
			!flushed && recording.length == RECORDING_BUFFER_BYTES, "exact fit flushed early");
		recording.length = RECORDING_BUFFER_BYTES - 49;
		CHECK(recording_camera_begin(TRUE, NONE) && !flushed, "single BSP camera reserved regional bytes");
		return 0;
	}
	if (!strcmp(case_name, "game-audio"))
	{
		byte packet[] = { 5,0,0,0, 0,64,0,192 };
		CHECK(!review_audio_record(packet, 8), "no preceding camera");
		review.count = 1;
		CHECK(!review_audio_record(packet, 8), "wrong camera tick");
		review.samples[0].tick = 5;
		CHECK(!review_audio_record(packet, 7), "partial stereo pair");
		CHECK(!review_audio_record(packet, 8 + 4 * HREC_AUDIO_CAPACITY), "oversized audio");
		CHECK(review_audio_record(packet, 8), "valid audio");
		CHECK(!review_audio_record(packet, 8), "duplicate audio");
		CHECK(review.samples[0].audio_frames == 1 && review.samples[0].audio[0] == 16384 &&
			review.samples[0].audio[1] == -16384, "wrong channels");
		free(review.samples[0].audio);
		return 0;
	}
	if (!strcmp(case_name, "camera-timing"))
	{
		review.count = 5;
		review.samples[0].tick = 10;
		review.samples[1].tick = 11;
		review.samples[2].tick = 15;
		review.samples[2].gap = TRUE;
		review.samples[3].tick = 3015;
		review.samples[3].cut = TRUE;
		review.samples[4].tick = 3016;
		review.samples[1].elapsed = 1;
		review.samples[2].elapsed = 5;
		review.samples[3].elapsed = 6;
		review.samples[4].elapsed = 7;
		CHECK(review_seek_time(0) == 0 && review_seek_time(7) == 4, "timeline endpoints");
		CHECK(review_seek_time(2) == 1 && review_seek_time(3) == 2, "nearest recorded tick");
		network_recording_review_cut(1);
		CHECK(review.frame == 3, "gap treated as an edit");
		network_recording_review_cut(-1);
		CHECK(review.frame == 0, "backward gap treated as an edit");
		review_advance(2.0);
		CHECK(review_elapsed() == 2.0, "elapsed ticks lost");
		CHECK(review.frame == 1.25, "missed renders shortened time");
		review_advance(2.0);
		CHECK(review.frame == 1.75, "lost fractional time");
		review_advance(2.5);
		CHECK(review.frame == 3.5, "camera stop retained dead time");
		review_advance(8.0);
		CHECK(review.frame == 4.0, "ran past end");
		review.playing = TRUE;
		review.frame = 1.75;
		network_recording_review_update(0, FALSE, -1, 0, 0);
		CHECK(!review.playing && review.frame == 1, "previous skipped the start of the gap");
		network_recording_review_update(0, FALSE, -1, 0, 0);
		CHECK(review.frame == 0, "previous stayed on an exact frame");
		review.frame = 3.5;
		network_recording_review_update(0, FALSE, -1, 0, 0);
		CHECK(review.frame == 3, "stepping crossed the cut");
		network_recording_review_update(0, FALSE, 1, 0, 0);
		CHECK(review.frame == 4, "next did not advance");
		return 0;
	}
	if (!strcmp(case_name, "film-window"))
	{
		char names[RECORDING_MAXIMUM_FILES + 1][MAX_PATH];
		library_size = 64;
		recording.file = stdout;
		strcpy(recording.name, RECORDING_FOLDER "\\64.hrec");
		for (reverse_library = 0; reverse_library <= 1; ++reverse_library)
			for (int direction = -1; direction <= 1; ++direction)
			{
				char const *prefix = direction > 0 ? "exports\\" : "";
				int count = review_collect(names, prefix, direction, "32.hrec");
				CHECK(count == RECORDING_MAXIMUM_FILES, "directory order hid eligible recordings");
				qsort(names, count, sizeof(*names), review_order);
				for (int i = 0; i < count; ++i)
				{
					char expected[MAX_PATH];
					int first = direction < 0 ? 16 : direction > 0 ? 32 : 48;
					snprintf(expected, sizeof(expected), "%s%02d.hrec", prefix, first + i);
					CHECK(!strcmp(names[i], expected), "direction %d got %s instead of %s", direction, names[i], expected);
				}
			}
		CHECK(closes_find == 6, "leaked directory handle");
		return 0;
	}
	if (!strcmp(case_name, "film-library"))
	{
		char names[32][MAX_PATH];
		int count;
		recording.file = stdout;
		strcpy(recording.name, RECORDING_FOLDER "\\10.hrec");
		count = review_collect(names, "", 0, "");
		CHECK(count == 9, "older recordings hidden or live recording included");
		count += review_collect(names + count, "exports\\", 0, "");
		CHECK(count == 11 && closes_find == 2, "missing exports or leaked search");
		qsort(names, count, sizeof(*names), review_order);
		CHECK(!strcmp(names[0], "01.hrec") && !strcmp(names[4], "exports\\04.hrec") &&
			!strcmp(names[10], "09.hrec"), "film ordering");
		CHECK(review_collect(names, "", -1, "exports\\04.hrec") == 4, "older private films");
		CHECK(review_collect(names, "exports\\", 1, "exports\\04.hrec") == 1 &&
			!strcmp(names[0], "exports\\05.hrec"), "newer takes");
		return 0;
	}
	if (!strcmp(case_name, "actor-poses")) { actor_poses(); return 0; }
	if (!strcmp(case_name, "camera-recovery")) { camera_recovery(); return 0; }
	if (!strcmp(case_name, "session-collision"))
	{
		char path[64] = "same";
		collisions = 2;
		if (!recording_create_session(path, sizeof(path)) || strcmp(path, "same_0002.hrec") ||
			attempts != 3 || deleted) return 1;
		strcpy(path, "denied");
		denied = 1;
		if (recording_create_session(path, sizeof(path)) || attempts != 4 || deleted) return 1;
		return 0;
	}
	if (!strncmp(case_name, "delay-", 6))
	{
		byte disposable[128];
		/* Keep only the hit. Private camera bytes must not consume delay storage. */
		memset(record(_record_camera,44), 0, 44);
		memset(record(_record_hit,27), 1, 27);
		recording.public_file = stdout;
		recording.file = stderr;
		campaign_clock = 1;
		public_add(memcpy(disposable, in, in_length), in_length);
		CHECK(recording.pending_count == 1 && recording.pending_bytes == 32, "wrong charge");
		campaign_clock = 900;
		public_add(memcpy(disposable, in, in_length), in_length);
		public_write_due(FALSE);
		CHECK(!writes && recording.pending_count == 2, "full ring published early");
		if (!strcmp(case_name, "delay-full"))
		{
			public_add(memcpy(disposable, in, in_length), in_length);
			CHECK(!writes && stopped == 1 && errors == 1, "delay overrun");
		}
		else if (!strcmp(case_name, "delay-bytes"))
		{
			campaign_clock = 901;
			public_write_due(FALSE);
			CHECK(writes && recording.pending_bytes == 32, "oldest block not due");
			writes = 0;
			in_length = 0; memset(record(_record_chat, 28), 0, 28);
			public_add(memcpy(disposable, in, in_length), in_length);
			CHECK(!writes && stopped == 1 && errors == 1, "byte budget overrun");
		}
		else if (!strcmp(case_name, "delay-write-failure"))
		{
			flush_failed = 1;
			campaign_clock = 901;
			public_write_due(FALSE);
			CHECK(errors == 1 && stopped == 1, "failed stream left open");
		}
		else
		{
			campaign_clock = 901;
			public_add(memcpy(disposable, in, in_length), in_length);
			CHECK(writes && recording.pending_count == 2 && !errors, "failed ring wrap");
			public_write_due(TRUE);
			public_finish();
			CHECK(!errors && stopped == 1, "final drain failed");
		}
		CHECK(!recording.pending_bytes && !recording.pending_count && !recording.public_file &&
			recording.file == stderr && closes == 1, "leak or private stream closed");
		return 0;
	}
	if (!strcmp(case_name, "flush-failure"))
	{
		flush_failed = 1;
		if (recording_open_file("header") || closes != 1 || deleted != 1) return 1;
		flush_failed = 0;
		recording.public_file = recording_open_file("delayed");
		public_write(in, 1);
		if (!recording.public_file || errors || stopped) return 1;
		flush_failed = 1;
		public_write(in, 1);
		if (recording.public_file || errors != 1 || stopped != 1) return 1;
		public_finish();
		return closes == 2 && stopped == 1 ? 0 : 1;
	}
	boolean live = TRUE;
	unsigned long length;

	/* a player's name kept, their hardware id and address gone */
	/* Regional MegaWorld camera take, 2020 poses and a BSP change at sample 1430. */
	if (!strcmp(case_name, "camera-cuts"))
	{
		review.count = 2020;
		review.samples[1430].cut = TRUE;
		review.playing = TRUE;
		review.frame = 1429.75;
		network_recording_review_cut(1);
		CHECK(!review.playing && review.frame == 1430, "skipped regional cut");
		network_recording_review_cut(1);
		CHECK(review.frame == 2019, "past last frame");
		network_recording_review_cut(-1);
		CHECK(review.frame == 1430, "backward cut");
		network_recording_review_cut(-1);
		CHECK(review.frame == 0, "past first frame");
		return 0;
	}
	if (!strcmp(case_name, "in-place-filter"))
	{
		byte *bad;
		unsigned long compact;
		player("Alpha", "id", "ip");
		player("Bravo", "private_id", "203.0.113.9");
		memset(record(_record_camera, 44), 0x55, 44);
		bad = record(_record_player, 8);
		memset(bad, 0, 8); bad[6] = 1;
		memset(record(_record_hit, 27), 0x63, 27);
		length = public_records(in, in_length, out, &live);
		CHECK(live && length == 19 + 19 + 32, "invalid record retained");
		compact = public_records(in, in_length, in, &live);
		CHECK(live && compact == length && !memcmp(in, out, length), "overlap changed filtered records");
		CHECK(in[19] == _record_player && in[38] == _record_hit && !in[length - 1], "ordering or verdict");
		CHECK(!found((byte const *)"private_id", 10, length), "private field leaked");
		return 0;
	}
	if (!strcmp(case_name, "no-private-data"))
	{
		player("Chief", "0123456789abcdef0123456789abcdef", "203.0.113.7");
		length = public_records(in, in_length, out, &live);
		CHECK(!found((byte const *)"0123456789abcdef", 16, length), "the hardware id is in the public copy");
		CHECK(!found((byte const *)"203.0.113.7", 11, length), "the address is in the public copy");
		CHECK(found((byte const *)"\5Chief", 6, length), "the player's name is not kept");
		/* (type, size 14: tick 4, player, team, name 6, two empty texts) */
		CHECK(length == 5 + 4 + 1 + 1 + 6 + 2, "the player record is %lu bytes", length);
		CHECK(out[1] == 14 && out[5 + 5] == 1 && out[5 + 4] == 3, "the record's size, player or team is wrong");
		CHECK(out[length - 1] == 0 && out[length - 2] == 0, "the two texts after the name are not empty");
		CHECK(!live, "a player joining is not the game being played");
		return 0;
	}
	/* a hit's verdict, degrees and distance zeroed; where it hit kept */
	if (!strcmp(case_name, "hit-without-verdict"))
	{
		byte *at = record(_record_hit, 27);

		memset(at, 0x11, 18);
		memset(at + 18, 0x7f, 9);
		length = public_records(in, in_length, out, &live);
		CHECK(length == 5 + 27, "the hit record is %lu bytes", length);
		CHECK(out[5 + 17] == 0x11, "where the hit was is not kept");
		for (in_length = 18; in_length < 27; in_length++)
			CHECK(out[5 + in_length] == 0, "byte %lu of the hit (its verdict, aim or distance) is kept", in_length);
		CHECK(live, "a hit is the game being played");
		return 0;
	}
	/* the host's refused moves left out, the records around them kept */
	if (!strcmp(case_name, "no-moves"))
	{
		byte *at = record(_record_kill, 7);

		memset(at, 0x22, 7);
		at = record(_record_move, 10);
		memset(at, 0x33, 10);
		at = record(_record_end, 4);
		memset(at, 0x44, 4);
		length = public_records(in, in_length, out, &live);
		CHECK(length == 5 + 7 + 5 + 4, "%lu bytes, not the kill and the end", length);
		CHECK(out[0] == _record_kill && out[12] == _record_end, "the records kept are not the kill and the end");
		CHECK(!found((byte const *)"\x33\x33\x33\x33", 4, length), "the refused move is in the public copy");
		return 0;
	}
	/* Personal camera samples and shot boundaries never become public. */
	if (!strcmp(case_name, "no-camera-track"))
	{
		memset(record(_record_camera, 44), 0x31, 44);
		memset(record(_record_camera_bsp, 6), 0x34, 6);
		memset(record(_record_actors, 24), 0x36, 24);
		memset(record(_record_loose_weapons, 24), 0x38, 24);
		memset(record(_record_projectiles, 24), 0x39, 24);
		memset(record(_record_game_audio, 8), 0x37, 8);
		memset(record(_record_camera, 4), 0x32, 4);
		length = public_records(in, in_length, out, &live);
		CHECK(length == 0 && !live, "private camera data made this a public block");

		memset(record(_record_frame, 5), 0x33, 5);
		length = public_records(in, in_length, out, &live);
		CHECK(length == 10 && out[0] == _record_frame && live, "the ordinary frame around the private camera was lost");
		return 0;
	}
	/* a record that runs past the block ends the reading, nothing after it */
	if (!strcmp(case_name, "truncated"))
	{
		byte *at = record(_record_frame, 8);

		memset(at, 0x55, 8);
		at = record(_record_tag, 200);
		in_length -= 150;
		length = public_records(in, in_length, out, &live);
		CHECK(length == 5 + 8, "%lu bytes from a block whose last record is cut short", length);
		return 0;
	}
	/* (version 2) a moderator's action and an anti-cheat's flag left out; a
	kill event and a pose kept, and both are the game being played */
	if (!strcmp(case_name, "no-moderation-events"))
	{
		byte *at = record(_record_event, 57);

		memset(at, 0x66, 57);
		at[4] = RECORDING_EVENT_FLAG;
		at = record(_record_event, 57);
		memset(at, 0x77, 57);
		at[4] = RECORDING_EVENT_MODERATION;
		at = record(_record_event, 57);
		memset(at, 0x88, 57);
		at[4] = 0;
		at = record(_record_pose, 5);
		memset(at, 0x99, 5);
		length = public_records(in, in_length, out, &live);
		CHECK(length == 5 + 57 + 5 + 5, "%lu bytes, not the kill event and the pose", length);
		CHECK(out[0] == _record_event && out[5 + 4] == 0, "the event kept is not the kill");
		CHECK(!found((byte const *)"\x66\x66\x66\x66", 4, length), "the anti-cheat's flag is in the public copy");
		CHECK(!found((byte const *)"\x77\x77\x77\x77", 4, length), "the moderator's action is in the public copy");
		CHECK(live, "a kill event and a pose are the game being played");
		return 0;
	}
	/* a team's chat line left out, a line to everyone kept */
	if (!strcmp(case_name, "no-team-chat"))
	{
		byte *at = record(_record_chat, 12);

		memset(at, 0xaa, 12);
		at[5] = RECORDING_CHAT_SCOPE_TEAM;
		at = record(_record_chat, 12);
		memset(at, 0xbb, 12);
		at[5] = 0;
		length = public_records(in, in_length, out, &live);
		CHECK(length == 5 + 12, "%lu bytes, not the line to everyone", length);
		CHECK(!found((byte const *)"\xaa\xaa\xaa\xaa", 4, length), "the team's line is in the public copy");
		CHECK(found((byte const *)"\xbb\xbb\xbb\xbb", 4, length), "the line to everyone is not kept");
		return 0;
	}
	fprintf(stderr, "unknown case %s\n", case_name);
	return 2;
}
