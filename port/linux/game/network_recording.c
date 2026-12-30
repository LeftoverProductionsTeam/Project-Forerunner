/*
NETWORK_RECORDING.C

Port (this fork): the host's recordings of its games (network_recording.h),
for its admins to watch again, through any player's eyes, in a browser
(port/web/assets/replay/index.html), when someone is reported as a cheat.

With network.record_games on, a host (a dedicated server, or a player's
game) writes each game to recordings\<date>_<time>_<map>.hrec in its data
folder: the map's walls (its structure's collision surfaces, as the fair
play checks meet them), each player's name, team, address and hardware id
as they join, and every tick each living player's position, eye height,
aim, crouch, triggers, zoom, health, weapon and vehicle; each bullet's hit
on a player with the fair play checks' verdict (network_fairplay.c), and
each kill. The oldest recordings go once the folder holds more than
network.recordings_megabytes. A recording is about 40 megabytes an hour of
a full game. Keep the folder private: it holds players' addresses.

With network.record_my_games on, a player's own game records the network
games it plays, as a client too (network_recording_client_tick), to the same
folder: the game as that machine saw it (a client hears of the others as the
host sends them: those far from its players, or out of their sight, every
second to sixth tick, NETCODE.md's "The players each client needs", its
game moving them between from their last input; so they are less exact
than in a host's recording, and so are the objects that move far off),
each kill as its copy of the game counts it (the host's
killer, no headshot; network_recording_kill_seen) and the chat lines it
heard, but no one's hardware id or address, no hits (only the host checks
them) and no public copy. A host with network.record_games on writes its
admins' recording instead, as above. In the browser the folder is the
browser's own storage on the player's device (OPFS's recordings,
web_platform.c), never sent to the site's server: the replay viewer lists
them, and it and the page's Game settings download them.

The file (little-endian): "HREC", a version (2; 1 before records 10 to 16
and 'G' blocks, 4 bytes), then blocks: a kind, the records' size and the
block's size (4 bytes each), and the block: 'G' the records as a gzip
member (event_gzip.c's, which a browser's DecompressionStream "gzip"
opens), 'R' the records as they are (a block gzip would not shrink), 'B'
the records compressed with zlib (the first recordings', "deflate"). A
record is its type (1 byte), its size (4 bytes) and that many bytes; one of
a type a reader does not know it skips:

  1 game:     unix time (4), ticks a second (2), the server's name, the
              map, the game type (each a byte's length, then that text)
  2 walls:    vertex count (4), the vertices (3 floats each), polygon count
              (4), then each polygon's flags (1: two-sided 1, invisible 2,
              climbable 4, breakable 8), vertex count (1) and vertices (4 each)
  3 player:   tick (4), player (1), team (1), name, hardware id, address
  4 frame:    tick (4), count (1), then each living player's: player (1),
              flags (1: crouching 1, primary trigger 2, secondary trigger
              4, zoomed 8, riding 16, guessed 32: a client's own
              recording, where the host had not told it where this other
              player was since the frame before, so that the game had
              carried them on as they went: the replay viewer draws them
              between the frames the host's word came in; world 64: a
              rider's position is the world's, since 2026-11-12: before
              it, a rider's was its seat's in its vehicle's space, which
              the viewer places on the vehicle's track), position (3
              floats: their feet),
              eye height (2, millimetres), aim (yaw, pitch: 2 each,
              radians times 10000), health and shields (1 each, of 255;
              shields to 2.0), weapon and vehicle (2 each: a tag's number,
              0xFFFF for none)
  5 tag:      number (2), its name
  6 hit:      tick (4), shooter (1), target (1), where (3 floats), verdict
              (1: network_recording.h), degrees off aim, distance (floats)
  7 kill:     tick (4), killer (1), killed (1), headshot (1)
  8 end:      tick (4)
  9 move:     tick (4), player (1), why (1: too far from where the host had
              them 1, too fast 2, too high 3, hovering 4), how much (a float)
 10 objects:  tick (4), whole (1: 1 every object, every 5 seconds; 0 those
              that moved or are new), count (2), then each: object (4, its
              datum index), type (1: objects.h's, a non-player biped 0, a vehicle 1, a weapon 2,
              equipment 3, garbage 4, a projectile 5, a machine 7), tag (2),
              position (3 floats), forward and up (3 each, 2 bytes: times
              32767), flags (1: at rest 1, dead biped 2); a whole pass of more than 2048
              objects is several records; every 2 ticks: vehicles, items
              no one holds, projectiles and grenades, doors, elevators and
              non-player bipeds, including their corpses. Object transforms
              are world-space, including attached units and projectiles.
 11 gone:     tick (4), count (2), then each object (4) gone since
 12 pose:     tick (4), count (1), then each living player's: player (1),
              body facing (2, radians times 10000), velocity (3, 2 bytes
              each: world units a tick times 1000), animation state (1:
              units.h's _unit_state_*), action (1), flags (1: flashlight 1,
              camouflaged 2, melee 4, throwing a grenade 8, reloading 16),
              animation graph (2, a tag's number), animation and its frame
              (2 each), camouflage (1, of 255), frag and plasma grenades (1
              each), the weapon's rounds loaded and total (2 each), the other
              weapon (2, a tag's number), seat (1, 255 none)
 13 event:    tick (4), kind (1: event_log.h's EVENT_LOG_*: a kill 0, a medal
              1, an objective 2, a pickup 3, a ride 4, a spawn 5, a
              moderator's action 9, an anti-cheat's flag 10), player and other
              (1 each, 255 none), tags (3, 2 each: a tag's number), values
              (4, 4 each), bits (4), position and other position (3 floats
              each), as Delta Stats' recorder notes them (game_events.c; only
              while it records, network.report_events)
 14 score:    tick (4), score to win (4), team scores (2, 4 each), count (1),
              then each player's: player (1), team (1), kills, deaths,
              assists, suicides and betrayals (2 each); every second
 15 chat:     tick (4), kind and scope (1 each, delta_wire.h's), speaker (1:
              the game's player list's index, 255 the server or the game),
              the speaker's name, text
 16 map:      family (1: halo_map_families.h's), file (its name, without
              .map), hash (32 bytes, zeros if unknown). MCC family 5 uses
              exact cache SHA-256. Earlier families retain the sharing hash.
 17 marks:    the map's netgame flags, once: count (2), then each one's kind
              (1: scenario_definitions.h's, a CTF flag's stand 0, a CTF
              vehicle 1, an oddball's ball spawn 2, a race track's point 3,
              a race vehicle 4, a vegas bank 5, a teleporter's entrance 6
              and exit 7, a hill's corner 8), number (2: its team, or which
              hill, race point or teleporter it is), position (3 floats),
              facing (a float, radians)
 18 hill:     King of the Hill's hill: tick (4), state (1: game_engine_king.h's
              king_hill_state, no one on it 0, one player 1, red 2, blue 3,
              contested 4), holder (1: free for all, the player on it; 255
              none), corner count (1), the corners (3 floats each); at the
              start, when it moves or changes hands, and every 5 seconds
 19 local:    tick (4), player (1), client (1: 1 the machine was a client, 0
              the host): a player of the machine that recorded the game (a
              player's own recording's player, whom the viewer follows
              first), once each; a client's recording has the players far
              from its own less exactly than a host's

 20 camera:   private local camera: tick (4), position, forward and up
              (3 floats each), vertical field of view in radians (float).
              A tick alone ends the shot.
 21 camera BSP: private regional view: tick (4), structure BSP index (2).
                Follows the camera sample it describes.
 22 actors:   optional private world-space model poses at a camera tick.
              See SPARK_INTEGRATION_CONTRACT.md for the node layout.
 23 audio:    optional private game mix.
 24 loose:    private dropped and unowned weapons in the same layout as 22.
 25 projectile: private modeled projectiles, layout 22, on camera ticks.

A block goes to the file every 10 seconds, or sooner when 192 kilobytes of
records have come: a host that stops loses no more than that.

With network.record_public on too, each block also goes to the game's
public copy, recordings\public\<the same name>, for anyone to watch, live
or again (public_records): a player record without its hardware id and
address (both empty), a hit without its verdict, degrees off aim and
distance (zeros), and no move records, nor events of a moderator's action
or an anti-cheat's flag, nor team chat; the format is the same, so any
reader opens both.
A block that shows the game being played (any record but the game's, its
map's, its walls, its marks and its tags) is held back network.record_public_delay seconds before
it is written, so that no one watching can tell its players where the
others are; the rest of the game is written when it ends.
recordings\public\live.json says which copy is being written: {"live":
true or false, "file", "server", "map", "game_type", "started" (unix
time), "delay" (seconds), "ticks_per_second"}. When the game list takes the
game's carnage report, <name>.json beside the copy gives its address:
{"report": "<network.browser_url>/games/<id>"}.
*/

#include "cseries.h"
#include "cseries/cseries_windows.h"
#include "cseries/errors.h"
#if defined(HALO_GAME_BROWSER) && !defined(HALO_WEB) && !defined(HALO_SERVER)
#include "camera/director.h"
#include "main/main.h"
#include "camera/observer.h"
#include "render/render_cameras.h"
#include "models/model_definitions.h"
#include "objects/object_definitions.h"
#include "tag_files/tag_groups.h"
#include "../../third_party/zlib/zlib_prefixed.h"
#if defined(HALO_GAME_BROWSER) && !defined(HALO_WEB) && !defined(HALO_SERVER)
#include "../src/ui_overlay.h"
#endif
#endif
#include "game/game.h"
#include "game/game_engine.h"
#include "game/players.h"
#include "items/weapons.h"
#include "memory/data.h"
#include "networking/network_game_globals.h"
#include "networking/network_game_manager.h"
#include "networking/network_server_manager.h"
#include "objects/objects.h"
#include "physics/collision_bsp_definitions.h"
#include "scenario/scenario.h"
#include "scenario/scenario_definitions.h"
#include "tag_files/tag_files.h"
#include "units/units.h"
#include "network_distributed.h"
#include "network_recording.h"
#include "hrec_audio.h"
#if defined(_WIN32) && defined(HALO_GAME_BROWSER) && !defined(HALO_WEB) && !defined(HALO_SERVER)
#define HREC_DESKTOP_SOUND
#endif
#if defined(HALO_GAME_BROWSER) && !defined(HALO_CONSOLE_NO_DELTA_PROFILE)
#include "halo_profile_screen.h" /* profile_names_local_game_name: port/linux/game/profile_names.c */
#endif
#include "map_share.h"
#include "halo_map_families.h"
#include "mcc_cache.h"
#include "mcc_package.h"
#include "../src/map_file_hash.h"
#ifdef HALO_PORT_CHAT
#include "chat.h"
#endif

#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* network_server_manager_internal.h's (as game_events.c has it) */
struct network_game *network_game_server_get_game(struct network_game_server *server);
/* the platform layer's (port_config.h, p2p.h) */
int config_boolean(const char *name);
long config_integer(const char *name);
void p2p_hardware_id_sanitize(char *destination, int size, const char *source);
/* game_engine_king.c's: the hill as it stands */
long game_engine_king_hill(real_point3d *points, long *state, long *controller);
/* (event_log.h's: a gzip member, the C library's malloc; freed by
event_log_free, as this unit's free is the game's allocator's) */
unsigned char *event_gzip(unsigned char const *data, size_t length, size_t *compressed_length);
void event_log_free(char *json);

/* ---------- constants */

#define RECORDING_FOLDER "d:\\recordings"
#define RECORDING_VERSION 2
#define RECORDING_MAP_FAMILY_MCC 5 /* HREC value, outside the legacy map-family enum */

enum
{
	_record_game = 1,
	_record_walls,
	_record_player,
	_record_frame,
	_record_tag,
	_record_hit,
	_record_kill,
	_record_end,
	_record_move,
	_record_objects,
	_record_gone,
	_record_pose,
	_record_event,
	_record_score,
	_record_chat,
	_record_map,
	_record_marks,
	_record_hill,
	_record_local,
	_record_camera,
	_record_camera_bsp,
	_record_actors,
	_record_game_audio,
	_record_loose_weapons,
	_record_projectiles,
};

/* event_log.h's EVENT_LOG_* the public copy leaves out: a moderator's
action and an anti-cheat's flag */
enum
{
	RECORDING_EVENT_MODERATION = 9,
	RECORDING_EVENT_FLAG = 10,
	/* a chat line's scope the public copy leaves out (delta_wire.h's
	_delta_chat_scope_team) */
	RECORDING_CHAT_SCOPE_TEAM = 1,
};

enum
{
	/* records gathered before a block is written, and how long at most */
	RECORDING_BLOCK_BYTES = 192 * 1024,
	RECORDING_BUFFER_BYTES = 256 * 1024,
	REVIEW_MAX_FRAMES = 216000,
	REVIEW_MAX_FILE_BYTES = 128 * 1024 * 1024,
	RECORDING_BLOCK_TICKS = 10 * TICKS_PER_SECOND,
	/* the tags numbered, at most, and their names' length */
	RECORDING_MAXIMUM_TAGS = 512,
	RECORDING_TAG_NAME_SIZE = 96,
	/* the objects followed (by absolute index; one past it is not
	recorded), how often (ticks), and how often every one of them is */
	RECORDING_MAXIMUM_OBJECTS = MAXIMUM_OBJECTS_PER_MAP,
	/* the objects one record holds, at most (a record is within a block) */
	RECORDING_OBJECTS_PER_RECORD = 2048,
	RECORDING_OBJECT_TICKS = 2,
	RECORDING_WHOLE_OBJECT_TICKS = 5 * TICKS_PER_SECOND,
	RECORDING_OBJECT_BYTES = 4 + 1 + 2 + 12 + 6 + 6 + 1,
	RECORDING_POSE_BYTES = 1 + 2 + 6 + 1 + 1 + 1 + 2 + 2 + 2 + 1 + 1 + 1 + 2 + 2 + 2 + 1,
	RECORDING_SCORE_TICKS = TICKS_PER_SECOND,
	/* the hill, at least this often, and its corners at most */
	RECORDING_HILL_TICKS = 5 * TICKS_PER_SECOND,
	RECORDING_HILL_POINTS = 12,
	/* the map's netgame flags, at most */
	RECORDING_MAXIMUM_MARKS = 1024,
	/* the walls' vertices and polygons, at most */
	RECORDING_MAXIMUM_WALL_BYTES = 8 * 1024 * 1024,
	/* the files a folder is pruned of, at most at once */
	RECORDING_MAXIMUM_FILES = 1024,
	/* the public copy's blocks held back (network.record_public_delay), at
	most, and their bytes. Never shorten the host delay to make room. */
	PUBLIC_MAXIMUM_BLOCKS = 512,
	PUBLIC_MAXIMUM_BYTES = 16 * 1024 * 1024,
};

#define RECORDING_NO_TAG 0xFFFF

/* ---------- globals */

static struct
{
	FILE *file;
	boolean started;
	boolean failed;
	/* a player's own recording (network.record_my_games: no addresses, no
	public copy), and one a client makes */
	boolean own;
	boolean client;
	boolean solo;
	boolean continuation;
	short solo_bsp;
	unsigned long private_bytes, private_frames;
	long camera_tick, actor_tick;
	short actor_bsp;
	boolean camera_open;
	/* the file's name, and whether the player was told where to watch it */
	char name[MAX_PATH];
	boolean noted;
	/* the local players told (record 19), by slot: their DATUM_INDEX_NEW */
	long locals[MAXIMUM_TRACKED_PLAYERS];
	long started_time;
	long flushed_time;
	unsigned long length;
	byte buffer[RECORDING_BUFFER_BYTES];
	/* the tags numbered so far, by their names */
	char tags[RECORDING_MAXIMUM_TAGS][RECORDING_TAG_NAME_SIZE];
	short tag_count;
	/* the tag indices numbered so far, and their numbers */
	long tag_indices[RECORDING_MAXIMUM_TAGS];
	unsigned long tag_numbers[RECORDING_MAXIMUM_TAGS];
	short tag_index_count;
	/* the objects written: each one's datum index (NONE: none) and what was
	written of it, by absolute index; when they and every one were last
	written, and the scores */
	struct
	{
		long object_index;
		real_point3d position;
		short forward[3];
		short up[3];
		byte flags;
		boolean seen;
	} objects[RECORDING_MAXIMUM_OBJECTS];
	long objects_time;
	long whole_objects_time;
	long score_time;
	/* the hill (King of the Hill) last written: when, its state, its
	holder's slot (255 none), its corner count and first corner */
	long hill_time;
	long hill_state;
	long hill_holder;
	long hill_point_count;
	real_point3d hill_first;
	/* the player each slot had when last told (DATUM_INDEX_NEW), NONE, and
	their team then (a team change tells them again) */
	long players[MAXIMUM_TRACKED_PLAYERS];
	short player_teams[MAXIMUM_TRACKED_PLAYERS];
	/* the game's last tick recorded (the end's: the game's time is reset by
	then) */
	long last_tick;
	/* the public copy (network.record_public): its file, its name in the
	public folder (kept after it ends, for its carnage report), what its
	game is, and its blocks held back until they are old enough */
	FILE *public_file;
	char public_name[MAX_PATH];
	char public_server[64];
	char public_map[64];
	char public_game_type[64];
	unsigned long public_started;
	struct
	{
		long time;
		unsigned long length;
		byte *data;
	} pending[PUBLIC_MAXIMUM_BLOCKS];
	short pending_first;
	short pending_count;
	unsigned long pending_bytes;
} recording;

/* ---------- private code */

static FILE *recording_open_file(char const *path)
{
	byte header[8] = { 'H', 'R', 'E', 'C', RECORDING_VERSION, 0, 0, 0 };
	FILE *file = fopen(path, "wbx");
	if (file && (fwrite(header, sizeof(header), 1, file) != 1 || fflush(file) || ferror(file)))
	{
		fclose(file);
		DeleteFileA(path);
		errno = EIO;
		return NULL;
	}
	return file;
}

/* Restarts and clients sharing a profile can start on the same map in
 * the same second. Reserve the name in the filesystem before publishing it. */
static FILE *recording_create_session(char *path, size_t capacity)
{
	size_t stem = strlen(path);
	int suffix;
	if (capacity < stem + sizeof("_0000.hrec"))
		return NULL;
	for (suffix = 0; suffix < RECORDING_MAXIMUM_FILES; suffix++)
	{
		FILE *file;
		if (suffix)
			snprintf(path + stem, capacity - stem, "_%04d.hrec", suffix);
		else
			strcpy(path + stem, ".hrec");
		errno = 0;
		file = recording_open_file(path);
		if (file || errno != EEXIST)
			return file;
	}
	return NULL;
}

/* records written as a block; the recording ended if they cannot be */
/* records written to a file as a block: a gzip member ('G', event_gzip.c's
deflate: the game's own zlib, 1.1.3, compresses nothing right in the
64-bit builds' sources, the dedicated servers', and crashed them), or as
they are ('R') when that would not shrink them; FALSE if it cannot be */
static boolean block_write(
	FILE *file,
	byte const *records,
	unsigned long length)
{
	byte header[9];
	size_t packed_length = 0;
	unsigned char *packed = event_gzip(records, length, &packed_length);
	byte const *block = records;
	unsigned long block_length = length;
	boolean written;

	header[0] = 'R';
	if (packed && packed_length < length)
	{
		header[0] = 'G';
		block = packed;
		block_length = (unsigned long)packed_length;
	}
	header[1] = (byte)length;
	header[2] = (byte)(length >> 8);
	header[3] = (byte)(length >> 16);
	header[4] = (byte)(length >> 24);
	header[5] = (byte)block_length;
	header[6] = (byte)(block_length >> 8);
	header[7] = (byte)(block_length >> 16);
	header[8] = (byte)(block_length >> 24);
	written = fwrite(header, sizeof(header), 1, file) == 1 && fwrite(block, block_length, 1, file) == 1;
	if (packed)
		event_log_free((char *)packed);
	/* Buffered writes can succeed and still fail on the flush. */
	return written && fflush(file) == 0 && !ferror(file);
}

static void public_finish(void);

static void recording_write_block(
	byte const *records,
	unsigned long length)
{
	if (!recording.file || !length)
		return;
	/* The reader budgets decoded bytes, including the separate walls
	 * block. Count raw payload plus framing even when compression wins. */
	if (recording.own) recording.private_bytes += length + 9;
	if (!block_write(recording.file, records, length))
	{
		error(_error_log, "recording: could not write to the recording (a full disk?); it ends");
		fclose(recording.file);
		recording.file = NULL;
		recording.failed = TRUE;
		public_finish();
#ifdef HREC_DESKTOP_SOUND
		hrec_audio_capture(FALSE);
#endif
	}
}

/* ---------- the public copy (network.record_public) */

/* the records as anyone may see them, written to out (as large as the
records: nothing grows): a player's hardware id and address left out, a
hit's fair play verdict, how far off aim and how far it went zeroed, and
the moves the host refused left out, the events of a moderator's action
or an anti-cheat's flag, and team chat; *live is set when a record shows the game
as it is played (any but the game's, its map's, its walls, its tags and its
players) */
static unsigned long public_records(
	byte const *records,
	unsigned long length,
	byte *out,
	boolean *live)
{
	unsigned long read = 0;
	unsigned long written = 0;

	*live = FALSE;
	while (read + 5 <= length)
	{
		byte type = records[read];
		unsigned long size = (unsigned long)records[read + 1] | ((unsigned long)records[read + 2] << 8) |
			((unsigned long)records[read + 3] << 16) | ((unsigned long)records[read + 4] << 24);
		byte const *payload = records + read + 5;

		if (size > length - read - 5)
			break;
		read += 5 + size;
		if (type == _record_camera || type == _record_camera_bsp || type == _record_actors ||
			type == _record_game_audio || type == _record_loose_weapons || type == _record_projectiles)
			continue;
		if (type != _record_game && type != _record_walls && type != _record_tag && type != _record_player &&
			type != _record_map && type != _record_marks)
		{
			*live = TRUE;
		}
		if (type == _record_move)
			continue;
		/* (an event: tick 4, then its kind) */
		if (type == _record_event && size >= 5 &&
			(payload[4] == RECORDING_EVENT_MODERATION || payload[4] == RECORDING_EVENT_FLAG))
		{
			continue;
		}
		/* (a chat line: tick 4, kind 1, then its scope; a team's own lines are
		that team's, not for the other to read) */
		if (type == _record_chat && size >= 6 && payload[5] == RECORDING_CHAT_SCOPE_TEAM)
			continue;
		if (type == _record_player)
		{
			unsigned long kept;
			/* Leave room for both empty private fields. A malformed name
			 * must never expand into the next in-place record. */
			if (size < 9 || 9UL + payload[6] > size)
				continue;
			kept = 6 + 1 + payload[6];

			out[written] = type;
			out[written + 1] = (byte)(kept + 2);
			out[written + 2] = (byte)((kept + 2) >> 8);
			out[written + 3] = 0;
			out[written + 4] = 0;
			csmemmove(out + written + 5, payload, kept);
			out[written + 5 + kept] = 0;
			out[written + 5 + kept + 1] = 0;
			written += 5 + kept + 2;
			continue;
		}
		csmemmove(out + written, records + read - 5 - size, 5 + size);
		/* (a hit: tick 4, shooter 1, target 1, where 12, then the verdict 1,
		degrees off aim 4 and distance 4, zeroed) */
		if (type == _record_hit && size >= 27)
			csmemset(out + written + 5 + 18, 0, 9);
		written += 5 + size;
	}
	return written;
}

/* a block of the public copy written; the copy ends if it cannot be */
static void public_status_write(boolean live);

/* A delayed write may already have closed the stream during final drain. */
static void public_finish(void)
{
	if (!recording.public_file) return;
	if (fclose(recording.public_file) != 0)
		error(_error_log, "recording: could not finish the public copy");
	recording.public_file = NULL;
	while (recording.pending_count)
	{
		free(recording.pending[recording.pending_first].data);
		recording.pending[recording.pending_first].data = NULL;
		recording.pending_first = (short)((recording.pending_first + 1) % PUBLIC_MAXIMUM_BLOCKS);
		recording.pending_count--;
	}
	recording.pending_bytes = 0;
	public_status_write(FALSE);
}

static void public_write(
	byte const *records,
	unsigned long length)
{
	if (!recording.public_file || !length)
		return;
	if (!block_write(recording.public_file, records, length))
	{
		error(_error_log, "recording: could not write to the public copy (a full disk?); it ends");
		public_finish();
	}
}

/* the held back blocks written: those old enough, or all of them */
static void public_write_due(
	boolean all)
{
	long long delay = (long long)config_integer("network.record_public_delay") * TICKS_PER_SECOND;
	long now = game_time_get();

	while (recording.pending_count)
	{
		short first = recording.pending_first;

		byte *data = recording.pending[first].data;
		unsigned long length = recording.pending[first].length;
		if (!all && (long long)now - recording.pending[first].time < delay)
			break;
		/* Detach before writing. A failed write closes and frees the queue. */
		recording.pending_bytes -= length;
		recording.pending[first].data = NULL;
		recording.pending_first = (short)((first + 1) % PUBLIC_MAXIMUM_BLOCKS);
		recording.pending_count--;
		public_write(data, length);
		free(data);
	}
}

/* a block's records added to the public copy: at once if they show nothing
of the game being played (the map's walls, a game's start) and nothing is
held back before them, else held back network.record_public_delay seconds,
so that no one can watch a game being played to tell its players where the
others are */
static void public_add(
	byte *records,
	unsigned long length)
{
	byte *copy;
	boolean live;
	unsigned long kept;
	short last;

	if (!recording.public_file || !length)
		return;
	/* Both callers have already written the private block. Filter its
	 * disposable buffer in place and retain exactly the bytes charged. */
	kept = public_records(records, length, records, &live);
	if (!kept)
		return;
	if (recording.pending_count)
		public_write_due(FALSE);
	if (!recording.public_file)
		return;
	if (!live && !recording.pending_count)
	{
		public_write(records, kept);
		return;
	}
	if (recording.pending_count >= PUBLIC_MAXIMUM_BLOCKS ||
		kept > PUBLIC_MAXIMUM_BYTES - recording.pending_bytes || !(copy = malloc(kept)))
	{
		error(_error_log, "recording: spectator delay buffer unavailable, stopping the public copy to preserve the delay");
		public_finish();
		return;
	}
	csmemcpy(copy, records, kept);
	last = (short)((recording.pending_first + recording.pending_count) % PUBLIC_MAXIMUM_BLOCKS);
	recording.pending[last].time = game_time_get();
	recording.pending[last].length = kept;
	recording.pending[last].data = copy;
	recording.pending_count++;
	recording.pending_bytes += kept;
}

/* text for a JSON string: quotes, backslashes and controls left out */
static void public_json_text(
	char *out,
	size_t size,
	char const *text)
{
	size_t used = 0;

	for (; *text && used + 1 < size; text++)
	{
		if (*text != '"' && *text != '\\' && (unsigned char)*text >= 0x20)
			out[used++] = *text;
	}
	out[used] = 0;
}

/* the public folder's live.json, which a page showing the game live reads:
whether a game is being recorded now, its file, and what it is */
static void public_status_write(
	boolean live)
{
	char server[64], map[64], game_type[64], name[MAX_PATH];
	FILE *file;

	if (!recording.public_name[0])
		return;
	public_json_text(server, sizeof(server), recording.public_server);
	public_json_text(map, sizeof(map), recording.public_map);
	public_json_text(game_type, sizeof(game_type), recording.public_game_type);
	public_json_text(name, sizeof(name), recording.public_name);
	file = fopen(RECORDING_FOLDER "\\public\\live.json.new", "wb");
	if (!file)
		return;
	fprintf(file, "{\"live\": %s, \"file\": \"%s\", \"server\": \"%s\", \"map\": \"%s\", \"game_type\": \"%s\", "
		"\"started\": %lu, \"delay\": %ld, \"ticks_per_second\": %d}\n",
		live ? "true" : "false", name, server, map, game_type, recording.public_started,
		config_integer("network.record_public_delay"), TICKS_PER_SECOND);
	fclose(file);
	/* (MoveFileA replaces nothing) */
	DeleteFileA(RECORDING_FOLDER "\\public\\live.json");
	MoveFileA(RECORDING_FOLDER "\\public\\live.json.new", RECORDING_FOLDER "\\public\\live.json");
}

/* the records so far written as a block */
static void recording_flush(
	void)
{
	recording.flushed_time = game_time_get();
	recording_write_block(recording.buffer, recording.length);
	public_add(recording.buffer, recording.length);
	recording.length = 0;
}

/* room for a record of the size, the block written first if it must be:
the record's start, NULL for none (too large, or no recording) */
static byte *recording_begin(
	byte type,
	unsigned long size)
{
	byte *record;

	if (!recording.file || size + 5 > RECORDING_BUFFER_BYTES)
		return NULL;
	if (recording.length + size + 5 > RECORDING_BUFFER_BYTES)
		recording_flush();
	if (!recording.file)
		return NULL;
	record = recording.buffer + recording.length;
	record[0] = type;
	record[1] = (byte)size;
	record[2] = (byte)(size >> 8);
	record[3] = (byte)(size >> 16);
	record[4] = (byte)(size >> 24);
	recording.length += size + 5;
	return record + 5;
}

static byte *put_u8(byte *at, unsigned long value)
{
	at[0] = (byte)value;
	return at + 1;
}

static byte *put_u16(byte *at, unsigned long value)
{
	at[0] = (byte)value;
	at[1] = (byte)(value >> 8);
	return at + 2;
}

static byte *put_u32(byte *at, unsigned long value)
{
	at[0] = (byte)value;
	at[1] = (byte)(value >> 8);
	at[2] = (byte)(value >> 16);
	at[3] = (byte)(value >> 24);
	return at + 4;
}

static byte *put_real(byte *at, real value)
{
	unsigned long bits;

	csmemcpy(&bits, &value, sizeof(bits));
	return put_u32(at, bits);
}

/* a text: its length (at most 255) and its bytes */
static byte *put_text(byte *at, char const *text)
{
	size_t length = text ? strlen(text) : 0;

	if (length > 255)
		length = 255;
	at = put_u8(at, (unsigned long)length);
	if (length)
		csmemcpy(at, text, length);
	return at + length;
}

/* the size a text takes */
static unsigned long text_size(char const *text)
{
	size_t length = text ? strlen(text) : 0;

	return 1 + (unsigned long)(length > 255 ? 255 : length);
}

/* a tag's number in the recording by its name (told the first time),
RECORDING_NO_TAG for none. (Never while a record is being written: the tag
record would land inside it) */
static unsigned long recording_tag_named(
	char const *name)
{
	byte *at;
	short index;

	if (!name || !name[0])
		return RECORDING_NO_TAG;
	for (index = 0; index < recording.tag_count; index++)
	{
		if (!strncmp(recording.tags[index], name, RECORDING_TAG_NAME_SIZE - 1))
			return (unsigned long)index;
	}
	if (recording.tag_count >= RECORDING_MAXIMUM_TAGS)
		return RECORDING_NO_TAG;
	at = recording_begin(_record_tag, 2 + text_size(name));
	if (!at)
		return RECORDING_NO_TAG;
	index = recording.tag_count++;
	snprintf(recording.tags[index], sizeof(recording.tags[index]), "%s", name);
	at = put_u16(at, (unsigned long)index);
	put_text(at, name);
	return (unsigned long)index;
}

/* the tag's number in the recording, RECORDING_NO_TAG for none (each tag
index's kept: several are asked for each player every tick) */
static unsigned long recording_tag(
	long tag_index)
{
	short index;
	unsigned long number;

	if (tag_index == NONE)
		return RECORDING_NO_TAG;
	for (index = 0; index < recording.tag_index_count; index++)
	{
		if (recording.tag_indices[index] == tag_index)
			return recording.tag_numbers[index];
	}
	number = recording_tag_named(tag_get_name(tag_index));
	if (number != RECORDING_NO_TAG && recording.tag_index_count < RECORDING_MAXIMUM_TAGS)
	{
		recording.tag_indices[recording.tag_index_count] = tag_index;
		recording.tag_numbers[recording.tag_index_count] = number;
		recording.tag_index_count++;
	}
	return number;
}

/* the oldest recordings deleted while the folder holds more than its
megabytes (the names begin with their time: the oldest sorts first) */
static void recording_prune(
	char const *folder,
	char const *setting)
{
	static char names[RECORDING_MAXIMUM_FILES][MAX_PATH];
	static unsigned long sizes[RECORDING_MAXIMUM_FILES];
	WIN32_FIND_DATAA data;
	HANDLE find;
	long count = 0;
	long index;
	double total = 0.0;
	double limit = (double)config_integer(setting) * 1024.0 * 1024.0;
	char pattern[MAX_PATH];

	if (!(limit > 0.0))
		return;
	snprintf(pattern, sizeof(pattern), "%s\\*.hrec", folder);
	find = FindFirstFileA(pattern, &data);
	if (find == INVALID_HANDLE_VALUE)
		return;
	do
	{
		if (count < RECORDING_MAXIMUM_FILES)
		{
			snprintf(names[count], sizeof(names[count]), "%s", data.cFileName);
			sizes[count] = data.nFileSizeLow;
			total += (double)data.nFileSizeLow;
			count++;
		}
	}
	while (FindNextFileA(find, &data));
	CloseHandle(find);
	while (total > limit && count > 1)
	{
		long oldest = 0;
		char path[MAX_PATH + 32];

		for (index = 1; index < count; index++)
		{
			if (strcmp(names[index], names[oldest]) < 0)
				oldest = index;
		}
		snprintf(path, sizeof(path), "%s\\%s", folder, names[oldest]);
		if (!DeleteFileA(path))
			break;
		error(_error_silent, "recording: %s deleted (the folder is over %s)", names[oldest], setting);
		/* Only public recordings own an adjacent report link. */
		if (!strcmp(folder, RECORDING_FOLDER "\\public") && strlen(path) > 5)
		{
			strcpy(path + strlen(path) - 5, ".json");
			DeleteFileA(path);
		}
		total -= (double)sizes[oldest];
		names[oldest][0] = '\x7f';
		names[oldest][1] = 0;
		count--;
		/* (the deleted one's place: the last's) */
		if (oldest != count)
		{
			csmemcpy(names[oldest], names[count], sizeof(names[oldest]));
			sizes[oldest] = sizes[count];
		}
	}
}

/* the map's walls: its structure's collision surfaces, each a polygon */
static void recording_walls(
	void)
{
	struct collision_bsp *bsp = global_collision_bsp_get();
	unsigned long size;
	long polygon_count = 0;
	long index;
	byte *walls;
	byte *at;

	if (!bsp)
		return;
	/* (the size: the vertices, then each surface's edges counted round it) */
	size = 4 + 12 * (unsigned long)bsp->vertices.count + 4;
	for (index = 0; index < bsp->surfaces.count; index++)
	{
		struct collision_surface *surface = TAG_BLOCK_GET_ELEMENT(&bsp->surfaces, index, struct collision_surface);
		long edge_index = surface->first_edge_index;
		long corners = 0;

		do
		{
			struct collision_edge *edge;

			if (edge_index < 0 || edge_index >= bsp->edges.count)
				break;
			edge = TAG_BLOCK_GET_ELEMENT(&bsp->edges, edge_index, struct collision_edge);
			edge_index = edge->surface_indices[0] == index ? edge->edge_indices[0] : edge->edge_indices[1];
			corners++;
		}
		while (edge_index != surface->first_edge_index && corners < 255);
		if (corners >= 3 && corners < 255)
		{
			size += 2 + 4 * (unsigned long)corners;
			polygon_count++;
		}
	}
	if (size > RECORDING_MAXIMUM_WALL_BYTES)
	{
		error(_error_log, "recording: the map's walls (%lu bytes) are too large to record", size);
		return;
	}
	/* (the walls a block of their own, after the records before them) */
	walls = (byte *)malloc(size + 5);
	if (!walls)
		return;
	recording_flush();
	at = put_u8(walls, _record_walls);
	at = put_u32(at, size);
	at = put_u32(at, (unsigned long)bsp->vertices.count);
	for (index = 0; index < bsp->vertices.count; index++)
	{
		struct collision_vertex *vertex = TAG_BLOCK_GET_ELEMENT(&bsp->vertices, index, struct collision_vertex);

		at = put_real(at, vertex->point.x);
		at = put_real(at, vertex->point.y);
		at = put_real(at, vertex->point.z);
	}
	at = put_u32(at, (unsigned long)polygon_count);
	for (index = 0; index < bsp->surfaces.count; index++)
	{
		struct collision_surface *surface = TAG_BLOCK_GET_ELEMENT(&bsp->surfaces, index, struct collision_surface);
		long corner_vertices[255];
		long edge_index = surface->first_edge_index;
		long corners = 0;
		long corner;

		do
		{
			struct collision_edge *edge;

			if (edge_index < 0 || edge_index >= bsp->edges.count)
				break;
			edge = TAG_BLOCK_GET_ELEMENT(&bsp->edges, edge_index, struct collision_edge);
			if (edge->surface_indices[0] == index)
			{
				corner_vertices[corners] = edge->vertex_indices[0];
				edge_index = edge->edge_indices[0];
			}
			else
			{
				corner_vertices[corners] = edge->vertex_indices[1];
				edge_index = edge->edge_indices[1];
			}
			corners++;
		}
		while (edge_index != surface->first_edge_index && corners < 255);
		if (corners < 3 || corners >= 255)
			continue;
		at = put_u8(at, surface->flags);
		at = put_u8(at, (unsigned long)corners);
		for (corner = 0; corner < corners; corner++)
			at = put_u32(at, (unsigned long)corner_vertices[corner]);
	}
	recording_write_block(walls, size + 5);
	/* (the public copy's too: the walls show no one where anyone is) */
	public_add(walls, size + 5);
	free(walls);
}

/* Use the loaded MCC scenario's local identity. Some compatible network
   protocols announce only its basename, which otherwise looks like Xbox. */
static short recording_map_identity(char const *name, char file[MAX_PATH], byte hash[MAP_SHARE_HASH_BYTES])
{
	char path[MAX_PATH];
	short family;

	file[0] = 0;
	csmemset(hash, 0, MAP_SHARE_HASH_BYTES);
	if (mcc_cache_tags_loaded() && global_scenario_index != NONE)
	{
		char const *local = tag_get_name(global_scenario_index);
		char const *leaf = local ? strrchr(local, '\\') : NULL;
		byte archive_hash[MAP_SHARE_HASH_BYTES];

		if (!leaf || !mcc_package_map_path(local, path))
			return NONE;
		snprintf(file, MAX_PATH, "%s", leaf + 1);
		if (!mcc_cache_recording_hash(hash) && !map_file_hash_both(path, archive_hash, hash))
			csmemset(hash, 0, MAP_SHARE_HASH_BYTES);
		return RECORDING_MAP_FAMILY_MCC;
	}
	else
	{
		family = name && *name ? map_family_parse(name, file, MAX_PATH) : NONE;
		if (family == NONE || !file[0])
			return family;
		/* The stock cache loader resolves Xbox-format maps and pack
		 * aliases separately from the PC/CE custom-map catalog. */
		if (map_family_is_xbox_format(family))
		{
			char const *leaf = tag_name_strip_path(name);
			if (strpbrk(leaf, "/\\:") || !map_family_xbox_path(leaf, path, sizeof(path)))
				return family;
		}
		else if (!map_family_find(family, file, path, sizeof(path)))
			return family;
	}
	if (!map_share_map_hash(path, hash))
		csmemset(hash, 0, MAP_SHARE_HASH_BYTES);
	return family;
}

/* The replay's exact locally loaded map, kept alongside the shot data. */
static void recording_map(
	char const *map)
{
	char file[MAX_PATH];
	byte hash[MAP_SHARE_HASH_BYTES];
	short family = recording_map_identity(map, file, hash);
	byte *at;

	if (family == NONE || !file[0])
		return;
	at = recording_begin(_record_map, 1 + text_size(file) + MAP_SHARE_HASH_BYTES);
	if (!at)
		return;
	at = put_u8(at, (unsigned long)family);
	at = put_text(at, file);
	csmemcpy(at, hash, MAP_SHARE_HASH_BYTES);
}

/* the map's netgame flags: where the flags stand, the ball spawns, the
hills' corners, the race's points and the teleporters (scenario's) */
static void recording_marks(
	void)
{
	struct scenario *scenario = global_scenario_get();
	long count;
	long index;
	byte *at;

	if (!scenario)
		return;
	count = PIN(scenario->netgame_flags.count, 0, RECORDING_MAXIMUM_MARKS);
	if (!count)
		return;
	at = recording_begin(_record_marks, 2 + 19 * (unsigned long)count);
	if (!at)
		return;
	at = put_u16(at, (unsigned long)count);
	for (index = 0; index < count; index++)
	{
		struct scenario_netgame_flag *flag =
			TAG_BLOCK_GET_ELEMENT(&scenario->netgame_flags, index, struct scenario_netgame_flag);

		at = put_u8(at, (unsigned long)(flag->type & 0xFF));
		at = put_u16(at, (unsigned long)(unsigned short)flag->team_index);
		at = put_real(at, flag->position.x);
		at = put_real(at, flag->position.y);
		at = put_real(at, flag->position.z);
		at = put_real(at, flag->facing);
	}
}

/* King of the Hill's hill, when it moved, changed hands or was last written
RECORDING_HILL_TICKS ago */
static void recording_hill(
	void)
{
	struct game_variant *variant = game_engine_get_variant();
	real_point3d points[RECORDING_HILL_POINTS];
	long state = 0;
	long controller = NONE;
	long holder;
	long count;
	long now = game_time_get();
	long index;
	byte *at;

	if (!variant || variant->game_engine_index != game_engine_king)
		return;
	count = game_engine_king_hill(points, &state, &controller);
	holder = controller != NONE ? DATUM_INDEX_TO_ABSOLUTE_INDEX(controller) : 255;
	if (holder < 0 || holder > 254)
		holder = 255;
	if (recording.hill_time != NONE && now - recording.hill_time < RECORDING_HILL_TICKS &&
		state == recording.hill_state && holder == recording.hill_holder && count == recording.hill_point_count &&
		(!count || (points[0].x == recording.hill_first.x && points[0].y == recording.hill_first.y &&
		points[0].z == recording.hill_first.z)))
	{
		return;
	}
	recording.hill_time = now;
	recording.hill_state = state;
	recording.hill_holder = holder;
	recording.hill_point_count = count;
	if (count)
		recording.hill_first = points[0];
	at = recording_begin(_record_hill, 4 + 1 + 1 + 1 + 12 * (unsigned long)count);
	if (!at)
		return;
	at = put_u32(at, (unsigned long)now);
	at = put_u8(at, (unsigned long)(state & 0xFF));
	at = put_u8(at, (unsigned long)holder);
	at = put_u8(at, (unsigned long)count);
	for (index = 0; index < count; index++)
	{
		at = put_real(at, points[index].x);
		at = put_real(at, points[index].y);
		at = put_real(at, points[index].z);
	}
}

/* a unit vector as 3 shorts (times 32767) */
static void vector_quantize(
	real_vector3d const *vector,
	short *out)
{
	out[0] = (short)PIN(vector->i * 32767.0f, -32767.0f, 32767.0f);
	out[1] = (short)PIN(vector->j * 32767.0f, -32767.0f, 32767.0f);
	out[2] = (short)PIN(vector->k * 32767.0f, -32767.0f, 32767.0f);
}

/* whether an object is one the recording follows: non-player bipeds,
vehicles, unheld items, projectiles, doors and elevators. Player units already
have their own frame/pose records; do not draw them twice. */
static boolean recording_object_followed(
	struct object_datum const *object)
{
	switch (object->object.type)
	{
		case _object_type_biped:
			return ((struct unit_datum const *)object)->unit.player_index == NONE;
		case _object_type_vehicle:
		case _object_type_projectile:
		case _object_type_machine:
			return TRUE;
		case _object_type_weapon:
		case _object_type_equipment:
		case _object_type_garbage:
			return object->object.parent_object_index == NONE;
		default:
			return FALSE;
	}
}

/* the objects that moved or are new since they were last written (all of
them every RECORDING_WHOLE_OBJECT_TICKS), and those gone */
static void recording_objects(
	void)
{
	struct object_iterator iterator;
	struct object_datum *object;
	long now = game_time_get();
	boolean whole = recording.whole_objects_time == NONE || now - recording.whole_objects_time >= RECORDING_WHOLE_OBJECT_TICKS;
	static long written[RECORDING_MAXIMUM_OBJECTS];
	static long gone[RECORDING_MAXIMUM_OBJECTS];
	long written_count = 0;
	long gone_count = 0;
	long index, first;
	byte *at;

	if (whole)
		recording.whole_objects_time = now;
	for (index = 0; index < RECORDING_MAXIMUM_OBJECTS; index++)
		recording.objects[index].seen = FALSE;
	/* (which to write, their tags numbered first: a tag record must not land
	inside the objects') */
	object_iterator_new(&iterator, _object_mask_all, 0);
	while ((object = object_iterator_next(&iterator)) != NULL)
	{
		long absolute_index = DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.index);
		short forward[3], up[3];
		real_vector3d moved;
		real_vector3d world_forward, world_up;
		real_point3d position;
		byte flags;

		if (absolute_index < 0 || absolute_index >= RECORDING_MAXIMUM_OBJECTS || !recording_object_followed(object))
			continue;
		recording.objects[absolute_index].seen = TRUE;
		/* Attached transforms are parent-local in object_datum. Record the
		   same world space as players, including AI riding moving vehicles. */
		object_get_origin(iterator.index, &position);
		object_get_orientation(iterator.index, &world_forward, &world_up);
		vector_quantize(&world_forward, forward);
		vector_quantize(&world_up, up);
		flags = magnitude_squared3d(&object->object.translational_velocity) < 0.000001f ? 1 : 0;
		if (object->object.type == _object_type_biped && TEST_FLAG(object->object.damage_flags, _object_dead_bit))
			flags |= 2;
		vector_from_points3d(&recording.objects[absolute_index].position, &position, &moved);
		if (!whole && recording.objects[absolute_index].object_index == iterator.index &&
			flags == recording.objects[absolute_index].flags &&
			magnitude_squared3d(&moved) < 0.0001f &&
			!csmemcmp(forward, recording.objects[absolute_index].forward, sizeof(forward)) &&
			!csmemcmp(up, recording.objects[absolute_index].up, sizeof(up)))
		{
			continue;
		}
		recording_tag(object->definition_index);
		written[written_count++] = absolute_index;
		/* (another object at the place of one written: that one is gone) */
		if (recording.objects[absolute_index].object_index != NONE &&
			recording.objects[absolute_index].object_index != iterator.index)
		{
			gone[gone_count++] = recording.objects[absolute_index].object_index;
		}
		recording.objects[absolute_index].object_index = iterator.index;
		recording.objects[absolute_index].position = position;
		recording.objects[absolute_index].flags = flags;
		csmemcpy(recording.objects[absolute_index].forward, forward, sizeof(forward));
		csmemcpy(recording.objects[absolute_index].up, up, sizeof(up));
	}
	for (index = 0; index < RECORDING_MAXIMUM_OBJECTS; index++)
	{
		if (recording.objects[index].object_index != NONE && !recording.objects[index].seen)
		{
			gone[gone_count++] = recording.objects[index].object_index;
			recording.objects[index].object_index = NONE;
		}
	}
	if (gone_count && (at = recording_begin(_record_gone, 4 + 2 + 4 * (unsigned long)gone_count)) != NULL)
	{
		at = put_u32(at, (unsigned long)now);
		at = put_u16(at, (unsigned long)gone_count);
		for (index = 0; index < gone_count; index++)
			at = put_u32(at, (unsigned long)gone[index]);
	}
	if (!written_count && !whole)
		return;
	/* (a record of at most RECORDING_OBJECTS_PER_RECORD of them at a time:
	a map's every object would be more than a block) */
	for (first = 0; first < written_count || (first == 0 && whole); first += RECORDING_OBJECTS_PER_RECORD)
	{
		long count = MIN(written_count - first, RECORDING_OBJECTS_PER_RECORD);

		at = recording_begin(_record_objects, 4 + 1 + 2 + RECORDING_OBJECT_BYTES * (unsigned long)count);
		if (!at)
			return;
		at = put_u32(at, (unsigned long)now);
		at = put_u8(at, whole ? 1 : 0);
		at = put_u16(at, (unsigned long)count);
		for (index = first; index < first + count; index++)
		{
			long absolute_index = written[index];
			long object_index = recording.objects[absolute_index].object_index;
			struct object_datum *datum = object_get(object_index);
			short const *forward = recording.objects[absolute_index].forward;
			short const *up = recording.objects[absolute_index].up;

			at = put_u32(at, (unsigned long)object_index);
			at = put_u8(at, (unsigned long)datum->object.type);
			at = put_u16(at, recording_tag(datum->definition_index));
			at = put_real(at, recording.objects[absolute_index].position.x);
			at = put_real(at, recording.objects[absolute_index].position.y);
			at = put_real(at, recording.objects[absolute_index].position.z);
			at = put_u16(at, (unsigned long)(unsigned short)forward[0]);
			at = put_u16(at, (unsigned long)(unsigned short)forward[1]);
			at = put_u16(at, (unsigned long)(unsigned short)forward[2]);
			at = put_u16(at, (unsigned long)(unsigned short)up[0]);
			at = put_u16(at, (unsigned long)(unsigned short)up[1]);
			at = put_u16(at, (unsigned long)(unsigned short)up[2]);
			at = put_u8(at, recording.objects[absolute_index].flags);
		}
		if (!written_count)
			break;
	}
}

/* a unit's weapon in a slot (NONE: none) */
static long unit_weapon(
	struct unit_datum const *unit,
	short slot)
{
	return slot >= 0 && slot < MAXIMUM_WEAPONS_PER_UNIT ? unit->unit.weapon_object_indices[slot] : NONE;
}

/* the weapon a unit holds other than its current one (NONE: none) */
static long unit_other_weapon(
	struct unit_datum const *unit)
{
	short slot;

	for (slot = 0; slot < MAXIMUM_WEAPONS_PER_UNIT; slot++)
	{
		if (slot != unit->unit.current_weapon_index && unit->unit.weapon_object_indices[slot] != NONE)
			return unit->unit.weapon_object_indices[slot];
	}
	return NONE;
}

/* each living player's pose: how they stand and move, what they do and carry */
static void recording_pose(
	short const *player_indices,
	struct unit_datum *const *units,
	short count)
{
	short index;
	byte *at;

	/* (the tags first) */
	for (index = 0; index < count; index++)
	{
		long other = unit_other_weapon(units[index]);

		recording_tag(units[index]->object.animation.animation_graph_index);
		recording_tag(other != NONE ? object_get(other)->definition_index : NONE);
	}
	at = recording_begin(_record_pose, 4 + 1 + RECORDING_POSE_BYTES * (unsigned long)count);
	if (!at)
		return;
	at = put_u32(at, (unsigned long)game_time_get());
	at = put_u8(at, (unsigned long)count);
	for (index = 0; index < count; index++)
	{
		struct unit_datum const *unit = units[index];
		long weapon_index = unit_weapon(unit, unit->unit.current_weapon_index);
		long other = unit_other_weapon(unit);
		real_vector3d const *velocity = &unit->object.translational_velocity;
		real facing = (real)atan2(unit->object.forward.j, unit->object.forward.i);
		unsigned long rounds_loaded = 0, rounds_total = 0;
		byte flags = 0;

		if (weapon_index != NONE)
		{
			struct weapon_datum *weapon = weapon_get(weapon_index);

			rounds_loaded = (unsigned long)(unsigned short)MAX(weapon->weapon.magazines[0].rounds_loaded, 0);
			rounds_total = (unsigned long)(unsigned short)MAX(weapon->weapon.magazines[0].rounds_total, 0);
		}
		if (TEST_FLAG(unit->unit.flags, _unit_integrated_light_on_bit))
			flags |= 1;
		if (unit->unit.active_camouflage > 0.05f)
			flags |= 2;
		if (unit->unit.melee_attack_state > 0)
			flags |= 4;
		if (unit->unit.grenade_throw_state > 0)
			flags |= 8;
		if (TEST_FLAG(unit->unit.control_flags, _unit_control_weapon_reload_bit))
			flags |= 16;
		at = put_u8(at, (unsigned long)player_indices[index]);
		at = put_u16(at, (unsigned long)(unsigned short)(short)(facing * 10000.0f));
		at = put_u16(at, (unsigned long)(unsigned short)(short)PIN(velocity->i * 1000.0f, -32767.0f, 32767.0f));
		at = put_u16(at, (unsigned long)(unsigned short)(short)PIN(velocity->j * 1000.0f, -32767.0f, 32767.0f));
		at = put_u16(at, (unsigned long)(unsigned short)(short)PIN(velocity->k * 1000.0f, -32767.0f, 32767.0f));
		at = put_u8(at, (unsigned long)(byte)unit->unit.animation.state);
		at = put_u8(at, (unsigned long)(byte)unit->unit.animation.action);
		at = put_u8(at, flags);
		at = put_u16(at, recording_tag(unit->object.animation.animation_graph_index));
		at = put_u16(at, (unsigned long)(unsigned short)unit->object.animation.state.index);
		at = put_u16(at, (unsigned long)(unsigned short)unit->object.animation.state.frame_index);
		at = put_u8(at, (unsigned long)PIN(unit->unit.active_camouflage * 255.0f, 0.0f, 255.0f));
		at = put_u8(at, (unsigned long)(byte)MAX(unit->unit.grenade_counts[0], 0));
		at = put_u8(at, NUMBER_OF_UNIT_GRENADE_TYPES > 1 ? (unsigned long)(byte)MAX(unit->unit.grenade_counts[1], 0) : 0);
		at = put_u16(at, rounds_loaded);
		at = put_u16(at, rounds_total);
		at = put_u16(at, recording_tag(other != NONE ? object_get(other)->definition_index : NONE));
		at = put_u8(at, unit->object.parent_object_index != NONE && unit->unit.parent_seat_index >= 0 ?
			(unsigned long)(byte)unit->unit.parent_seat_index : 255);
	}
}

/* the teams' scores and each player's tally, every second */
static void recording_score(
	void)
{
	struct game_variant *variant = game_engine_get_variant();
	short slots[MAXIMUM_TRACKED_PLAYERS];
	short count = 0;
	short player_index;
	byte *at;

	for (player_index = 0; player_index < MAXIMUM_TRACKED_PLAYERS; player_index++)
	{
		if (distributed_player(player_index))
			slots[count++] = player_index;
	}
	at = recording_begin(_record_score, 4 + 4 + 8 + 1 + 12 * (unsigned long)count);
	if (!at)
		return;
	at = put_u32(at, (unsigned long)game_time_get());
	at = put_u32(at, variant ? (unsigned long)variant->universal_variant.score_to_win : 0);
	at = put_u32(at, (unsigned long)game_engine_get_team_score(0));
	at = put_u32(at, (unsigned long)game_engine_get_team_score(1));
	at = put_u8(at, (unsigned long)count);
	for (player_index = 0; player_index < count; player_index++)
	{
		struct player_datum *player = distributed_player(slots[player_index]);

		at = put_u8(at, (unsigned long)slots[player_index]);
		at = put_u8(at, (unsigned long)(player->team_index & 0xFF));
		at = put_u16(at, (unsigned long)(unsigned short)player->statistics.kills[0]);
		at = put_u16(at, (unsigned long)(unsigned short)player->statistics.deaths);
		at = put_u16(at, (unsigned long)(unsigned short)player->statistics.assists[0]);
		at = put_u16(at, (unsigned long)(unsigned short)player->statistics.suicides);
		at = put_u16(at, (unsigned long)(unsigned short)player->statistics.friendly_fire_kills);
	}
}

/* the recording's file opened, its game and walls written */
static void recording_start(
	char const *solo_map)
{
	struct network_game *network_game = solo_map ? NULL : network_game_get_game();
	struct game_variant *variant = solo_map ? NULL : game_engine_get_variant();
	char map[64] = "";
	char server_name[64] = "";
	char game_type[64] = "";
	char file_name[MAX_PATH];
	char when[32] = "";
	char const *base;
	time_t now = time(NULL);
	struct tm *local = localtime(&now);
	unsigned long size;
	byte *at;
	short character;

	recording.started = TRUE;
	recording.continuation = FALSE;
	recording.private_bytes = recording.private_frames = 0;
	recording.started_time = game_time_get();
	recording.last_tick = game_time_get();
	recording.camera_tick = recording.actor_tick = NONE;
	recording.camera_open = FALSE;
	recording.flushed_time = game_time_get();
	recording.length = 0;
	recording.tag_count = 0;
	recording.tag_index_count = 0;
	for (character = 0; character < MAXIMUM_TRACKED_PLAYERS; character++)
	{
		recording.players[character] = NONE;
		recording.locals[character] = NONE;
	}
	{
		long object;

		for (object = 0; object < RECORDING_MAXIMUM_OBJECTS; object++)
			recording.objects[object].object_index = NONE;
	}
	/* (every object, and the scores, at the first tick) */
	recording.objects_time = NONE;
	recording.whole_objects_time = NONE;
	recording.score_time = NONE;
	recording.hill_time = NONE;
	if (solo_map)
	{
		snprintf(map, sizeof(map), "%s", tag_name_strip_path(solo_map));
		snprintf(game_type, sizeof(game_type), "Campaign");
	}
	else if (network_game)
	{
		snprintf(map, sizeof(map), "%s", network_game->map.name);
		for (character = 0; character < 16 && network_game->name[character] && character < (short)sizeof(server_name) - 1;
			character++)
		{
			server_name[character] = player_name_character_ascii(network_game->name[character]);
		}
		server_name[character] = 0;
	}
	if (variant)
	{
		for (character = 0; character < 12 && variant->human_readable_game_description[character] &&
			character < (short)sizeof(game_type) - 1; character++)
		{
			game_type[character] = player_name_character_ascii(variant->human_readable_game_description[character]);
		}
		game_type[character] = 0;
		/* (a built-in variant has no name of its own: its game type's, as
		game_events.c has it) */
		if (!game_type[0])
		{
			static char const *const engines[] = { "", "CTF", "Slayer", "Oddball", "King of the Hill", "Race" };
			long engine = variant->game_engine_index;

			snprintf(game_type, sizeof(game_type), "%s%s", variant->universal_variant.teams && engine == 2 ? "Team " : "",
				engine >= 0 && engine < (long)NUMBEROF(engines) ? engines[engine] : "");
		}
	}
	CreateDirectoryA(RECORDING_FOLDER, NULL);
	recording_prune(RECORDING_FOLDER, "network.recordings_megabytes");
	if (local)
		strftime(when, sizeof(when), "%Y-%m-%d_%H-%M-%S", local);
	/* (the map's own name, its folders gone, kept to letters, digits, -, _) */
	base = strrchr(map, '\\');
	base = base ? base + 1 : map;
	snprintf(file_name, sizeof(file_name), RECORDING_FOLDER "\\%s_", when);
	for (character = 0; base[character] && character < 40; character++)
	{
		char c = base[character];
		size_t length = strlen(file_name);

		file_name[length] = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
			c == '-' || c == '_' ? c : '-';
		file_name[length + 1] = 0;
	}
	recording.noted = FALSE;
	recording.file = recording_create_session(file_name, sizeof(file_name));
	snprintf(recording.name, sizeof(recording.name), "%s", file_name);
	if (!recording.file)
	{
		error(_error_log, "recording: could not make %s", file_name);
		recording.failed = TRUE;
		return;
	}
	error(_error_silent, "recording: %s", file_name);
	/* (the public copy, network.record_public: the same name in the public
	folder, its game told in live.json; a host's admins' recording's alone) */
	recording.public_file = NULL;
	recording.public_name[0] = 0;
	if (!recording.own && config_boolean("network.record_public"))
	{
		char public_path[MAX_PATH + 16];
		char const *name = strrchr(file_name, '\\') + 1;

		CreateDirectoryA(RECORDING_FOLDER "\\public", NULL);
		recording_prune(RECORDING_FOLDER "\\public", "network.record_public_megabytes");
		snprintf(public_path, sizeof(public_path), RECORDING_FOLDER "\\public\\%s", name);
		recording.public_file = recording_open_file(public_path);
		if (recording.public_file)
		{
			snprintf(recording.public_name, sizeof(recording.public_name), "%s", name);
			snprintf(recording.public_server, sizeof(recording.public_server), "%s", server_name);
			snprintf(recording.public_map, sizeof(recording.public_map), "%s", base);
			snprintf(recording.public_game_type, sizeof(recording.public_game_type), "%s", game_type);
			recording.public_started = (unsigned long)now;
			public_status_write(TRUE);
		}
		else
			error(_error_log, "recording: could not make the public copy %s", public_path);
	}
	size = 4 + 2 + text_size(server_name) + text_size(map) + text_size(game_type);
	at = recording_begin(_record_game, size);
	if (at)
	{
		at = put_u32(at, (unsigned long)now);
		at = put_u16(at, TICKS_PER_SECOND);
		at = put_text(at, server_name);
		at = put_text(at, map);
		put_text(at, game_type);
	}
	recording_map(solo_map ? solo_map : map);
	if (!solo_map)
	{
		recording_walls();
		recording_marks();
	}
}

/* a player's own recording: where to watch it, in the chat, once it has run
a few seconds (a client's game begins anew once or twice as it loads, each
time a recording) */
static void recording_note_where(
	void)
{
	if (!recording.own || recording.noted || !recording.file ||
		game_time_get() - recording.started_time < 3 * TICKS_PER_SECOND)
	{
		return;
	}
	recording.noted = TRUE;
#ifdef HALO_PORT_CHAT
#ifdef HALO_BROWSER
	chat_note("Recording this game (RECORD MY GAMES): watch it at halo.fractumseraph.net/watch/, or download it "
		"from the page's Game settings.");
#else
	chat_note(config_boolean("network.record_player_view") ?
		"Recording your view. For Camera Review, open the same map in Solo and press Alt+P." :
		"Saving this game in the recordings folder. Enable Player View in Network Setup for camera playback.");
#endif
#endif
}

/* the recording ended: its end written, the file closed */
static void recording_end(
	void)
{
	byte *at;
#ifdef HREC_DESKTOP_SOUND
	hrec_audio_capture(FALSE);
#endif

	if (recording.file)
	{
		/* The match is over. Make room before the end marker can flush
		 * another block into a full delay queue. */
		if (recording.public_file)
			public_write_due(TRUE);
		at = recording_begin(_record_end, 4);
		if (at)
			put_u32(at, (unsigned long)recording.last_tick);
		recording_flush();
		if (recording.file)
			fclose(recording.file);
		/* (a player's own that ended within its first second: a client's
		game beginning anew as it loads, not a game to watch) */
		if (recording.file && recording.own && !recording.continuation &&
			recording.last_tick - recording.started_time < TICKS_PER_SECOND)
		{
			DeleteFileA(recording.name);
			error(_error_silent, "recording: %s ended at once; not kept", recording.name);
		}
	}
	/* (the public copy whole: the game is over, nothing held back is a
	help to its players any more) */
	if (recording.public_file)
	{
		public_write_due(TRUE);
		public_finish();
	}
	recording.file = NULL;
	recording.started = FALSE;
	recording.failed = FALSE;
	recording.own = FALSE;
	recording.client = FALSE;
	recording.solo = FALSE;
	recording.length = 0;
}

/* a player's name, address and hardware id, when their slot has someone new */
static void recording_note_player(
	short player_index,
	struct player_datum *player)
{
	long player_id = DATUM_INDEX_NEW(player_index, player->identifier);
	long machine_index;
	char name[24];
	char hardware_id[40] = "";
	char address[32] = "";
	short character;
	byte *at;

	/* (a player of this machine's, once: whom the viewer follows first) */
	if (player->local_player_index != NONE && recording.locals[player_index] != player_id &&
		(at = recording_begin(_record_local, 4 + 1 + 1)) != NULL)
	{
		recording.locals[player_index] = player_id;
		at = put_u32(at, (unsigned long)game_time_get());
		at = put_u8(at, (unsigned long)player_index);
		put_u8(at, recording.client ? 1 : 0);
	}
	if (recording.players[player_index] == player_id && recording.player_teams[player_index] == player->team_index)
		return;
	recording.players[player_index] = player_id;
	recording.player_teams[player_index] = (short)player->team_index;
	for (character = 0; character < (short)NUMBEROF(player->name) && player->name[character] &&
		character < (short)sizeof(name) - 1; character++)
	{
		name[character] = player_name_character_ascii(player->name[character]);
	}
	name[character] = 0;
#if defined(HALO_GAME_BROWSER) && !defined(HALO_CONSOLE_NO_DELTA_PROFILE)
	/* (this machine's player whose Halo profile is linked to a Delta profile
	plays under its handle, cut to a Halo name's 11 letters: the recording
	keeps the handle whole, the one the cut name begins) */
	if (player->local_player_index != NONE)
	{
		wchar_t whole[24];

		if (profile_names_local_game_name(player->local_player_index, whole, (long)NUMBEROF(whole)))
		{
			short length;

			for (length = 0; length < character && whole[length] == (wchar_t)(unsigned char)name[length]; length++)
				;
			if (length == character)
			{
				for (length = 0; whole[length] && length < (short)sizeof(name) - 1; length++)
					name[length] = player_name_character_ascii(whole[length]);
				name[length] = 0;
			}
		}
	}
#endif
	/* (the host's admins' recording alone: a player's own keeps no one's) */
	machine_index = recording.own ? NONE : distributed_player_machine(player_index);
	if (machine_index != NONE)
	{
		char const *id = network_game_server_machine_hardware_id(machine_index);

		if (id)
			p2p_hardware_id_sanitize(hardware_id, 33, id);
		distributed_machine_address_text(machine_index, address, sizeof(address));
	}
	at = recording_begin(_record_player, 4 + 1 + 1 + text_size(name) + text_size(hardware_id) + text_size(address));
	if (!at)
		return;
	at = put_u32(at, (unsigned long)game_time_get());
	at = put_u8(at, (unsigned long)player_index);
	at = put_u8(at, (unsigned long)(player->team_index & 0xFF));
	at = put_text(at, name);
	at = put_text(at, hardware_id);
	put_text(at, address);
}

/* ---------- public code */

void network_recording_new_game(
	void)
{
	recording_end();
}

/* Reserve a camera/audio block and the closing block, plus a complete
 * object refresh and tag dictionary for a network tick. Split only on
 * tick boundaries, so the new film starts with fresh player and tag IDs. */
static boolean recording_segment_full(void)
{
	unsigned long reserve = 2 * RECORDING_BUFFER_BYTES;
	if (!recording.solo)
		reserve += RECORDING_MAXIMUM_OBJECTS * (RECORDING_OBJECT_BYTES + 4UL) +
			RECORDING_MAXIMUM_TAGS * (RECORDING_TAG_NAME_SIZE + 8UL);
	return recording.private_frames >= REVIEW_MAX_FRAMES ||
		recording.private_bytes + recording.length + reserve >= REVIEW_MAX_FILE_BYTES;
}

static void recording_continue_private_game(void)
{
	boolean client = recording.client;
	boolean noted = recording.noted;

	if (!recording.own || recording.solo || !recording.file || !recording_segment_full())
		return;
	recording_end();
	recording.own = TRUE;
	recording.client = client;
	recording_start(NULL);
	recording.noted = noted;
	recording.continuation = TRUE;
}

/* each tick of a network game, the host's (host TRUE) or a client's: the
recording started if it is wanted (a host's admins' recording,
network.record_games, before a player's own, network.record_my_games), and
the tick written */
static void recording_tick(
	boolean host)
{
	struct
	{
		short player_index;
		struct unit_datum *unit;
	} living[MAXIMUM_TRACKED_PLAYERS];
	short living_count = 0;
	short player_index;
	short index;
	byte *at;

	if (recording.failed)
		return;
	if (!recording.started)
	{
		boolean admins = host && config_boolean("network.record_games");

		if (!admins && !config_boolean("network.record_my_games"))
			return;
		if (!game_in_progress() || !global_collision_bsp_get())
			return;
		recording.own = !admins;
		recording.client = !host;
		recording_start(NULL);
	}
	/* (its setting turned off: the recording waits, as it was, for the next
	game; a host's turns to a client's never within one) */
	else if (recording.own ? !config_boolean("network.record_my_games") : !config_boolean("network.record_games"))
		return;
	if (recording.client == host)
		return;
	recording_continue_private_game();
	if (!recording.file)
		return;
	recording.last_tick = game_time_get();
	recording_note_where();
	for (player_index = 0; player_index < MAXIMUM_TRACKED_PLAYERS; player_index++)
	{
		struct player_datum *player = distributed_player(player_index);
		long unit_index;

		if (!player)
			continue;
		recording_note_player(player_index, player);
		unit_index = distributed_living_unit(player);
		if (unit_index == NONE)
			continue;
		living[living_count].player_index = player_index;
		living[living_count].unit = unit_get(unit_index);
		living_count++;
	}
	/* (the tags first: a frame refers to them) */
	for (index = 0; index < living_count; index++)
	{
		struct unit_datum *unit = living[index].unit;
		long weapon_index = unit->unit.current_weapon_index != NONE ?
			unit->unit.weapon_object_indices[unit->unit.current_weapon_index] : NONE;

		recording_tag(weapon_index != NONE ? object_get(weapon_index)->definition_index : NONE);
		recording_tag(unit->object.parent_object_index != NONE ?
			object_get(unit->object.parent_object_index)->definition_index : NONE);
	}
	at = recording_begin(_record_frame, 4 + 1 + 26 * (unsigned long)living_count);
	if (at)
	{
		at = put_u32(at, (unsigned long)game_time_get());
		at = put_u8(at, (unsigned long)living_count);
		for (index = 0; index < living_count; index++)
		{
			struct unit_datum *unit = living[index].unit;
			long unit_index = distributed_living_unit(distributed_player(living[index].player_index));
			long weapon_index = unit->unit.current_weapon_index != NONE ?
				unit->unit.weapon_object_indices[unit->unit.current_weapon_index] : NONE;
			real_point3d eye;
			real_point3d origin;
			real_vector3d aim = unit->unit.aiming_vector;
			byte flags = 0;
			real yaw, pitch, height;

			unit_get_camera_position(unit_index, &eye);
			/* (where the unit is in the world: a rider's own position is its
			seat's, in its vehicle's node's space) */
			object_get_origin(unit_index, &origin);
			normalize3d(&aim);
			yaw = (real)atan2(aim.j, aim.i);
			pitch = (real)asin(PIN(aim.k, -1.0f, 1.0f));
			height = (eye.z - origin.z) * 1000.0f;
			if (TEST_FLAG(unit->unit.control_flags, _unit_control_crouch_modifier_bit))
				flags |= 1;
			if (TEST_FLAG(unit->unit.control_flags, _unit_control_weapon_primary_trigger_bit))
				flags |= 2;
			if (TEST_FLAG(unit->unit.control_flags, _unit_control_weapon_secondary_trigger_bit))
				flags |= 4;
			/* (NONE unzoomed: a char, which is unsigned on ARM) */
			if ((signed char)unit->unit.current_zoom_level >= 0)
				flags |= 8;
			if (unit->object.parent_object_index != NONE)
				flags |= 16 | 64;
			/* (a client: another player the host sent nothing new of
			since the last frame, sent less often the further they are
			from this machine's players; a rider goes with its vehicle's
			word, which the host sends as an object's) */
			if (recording.client && unit->object.parent_object_index == NONE &&
				distributed_player(living[index].player_index)->local_player_index == NONE &&
				!network_distributed_unit_heard(living[index].player_index))
			{
				flags |= 32;
			}
			at = put_u8(at, (unsigned long)living[index].player_index);
			at = put_u8(at, flags);
			at = put_real(at, origin.x);
			at = put_real(at, origin.y);
			at = put_real(at, origin.z);
			at = put_u16(at, (unsigned long)(short)PIN(height, -32000.0f, 32000.0f));
			at = put_u16(at, (unsigned long)(short)(yaw * 10000.0f));
			at = put_u16(at, (unsigned long)(short)(pitch * 10000.0f));
			at = put_u8(at, (unsigned long)PIN(unit->object.body_vitality * 255.0f, 0.0f, 255.0f));
			at = put_u8(at, (unsigned long)PIN(unit->object.shield_vitality * 127.5f, 0.0f, 255.0f));
			at = put_u16(at, recording_tag(weapon_index != NONE ? object_get(weapon_index)->definition_index : NONE));
			at = put_u16(at, recording_tag(unit->object.parent_object_index != NONE ?
				object_get(unit->object.parent_object_index)->definition_index : NONE));
		}
	}
	/* (how each living player stands, moves and what they carry; the
	objects every few ticks; the scores every second) */
	{
		short pose_players[MAXIMUM_TRACKED_PLAYERS];
		struct unit_datum *pose_units[MAXIMUM_TRACKED_PLAYERS];
		long now = game_time_get();

		for (index = 0; index < living_count; index++)
		{
			pose_players[index] = living[index].player_index;
			pose_units[index] = living[index].unit;
		}
		recording_pose(pose_players, pose_units, living_count);
		if (recording.objects_time == NONE || now - recording.objects_time >= RECORDING_OBJECT_TICKS)
		{
			recording.objects_time = now;
			recording_objects();
		}
		if (recording.score_time == NONE || now - recording.score_time >= RECORDING_SCORE_TICKS)
		{
			recording.score_time = now;
			recording_score();
		}
		recording_hill();
	}
	if (recording.length >= RECORDING_BLOCK_BYTES || game_time_get() - recording.flushed_time >= RECORDING_BLOCK_TICKS)
		recording_flush();
	/* (the public copy's held back blocks, once old enough) */
	public_write_due(FALSE);
}

#if defined(HALO_GAME_BROWSER) && !defined(HALO_WEB) && !defined(HALO_SERVER)
enum
{
	REVIEW_MAX_BLOCK_BYTES = RECORDING_MAXIMUM_WALL_BYTES + 5
};


/* Optional private snapshots on the camera clock. Keep node transforms in
 * world space even for passengers and attached weapons. Each pose is an
 * independent seek point, never a command applied to the simulation. */
enum { ACTOR_HEADER_BYTES = 44, ACTOR_NODE_BYTES = 16, ACTOR_INTERVAL = 3 };

static unsigned short actor_u16(byte const *p)
{
	return (unsigned short)(p[0] | (p[1] << 8));
}

static byte *actor_signed(byte *at, real value)
{
	return put_u16(at, (unsigned short)(short)(value + (value < 0 ? -.5f : .5f)));
}

static unsigned long recording_pose_track(short bsp, real_point3d const *eye, byte track, unsigned long capacity)
{
	static byte snapshot[RECORDING_BLOCK_BYTES];
	struct object_iterator iterator;
	struct object_datum *object;
	byte *at = snapshot + 6;
	unsigned long count = 0;
	byte *record;

	object_iterator_new(&iterator, track == _record_projectiles ? _object_mask_projectile :
		track == _record_loose_weapons ? _object_mask_weapon :
		(_object_mask_biped | _object_mask_vehicle | _object_mask_weapon), 0);
	while ((object = object_iterator_next(&iterator)) != NULL)
	{
		long model;
		unsigned long tag;
		short n, i;
		real_matrix4x3 const *nodes;
		real_point3d const *center = &object->object.bounding_sphere_center;
		real radius = object->object.bounding_sphere_radius;
		byte *start = at;
		if (TEST_FLAG(object->object.flags, _object_invisible_bit) ||
			(object->object.type == _object_type_weapon &&
			 ((object->object.parent_object_index == NONE) != (track == _record_loose_weapons) ||
			  game_engine_bomb_hides_weapon(object->definition_index))) ||
			(bsp != NONE && object_get_regional_bsp(iterator.index) != bsp) ||
			!valid_real_point3d(center) || !valid_real(radius) || radius <= 0.f)
			continue;
		/* The detached view can be inside its own body. Cull the weapon
		 * with that body, just as the live Machinima view does. */
		if (track == _record_actors && object->object.type == _object_type_weapon)
		{
			struct object_datum *owner = object_try_and_get_and_verify_type(
				object->object.parent_object_index, _object_mask_unit);
			if (!owner || TEST_FLAG(owner->object.flags, _object_invisible_bit) ||
				distance_squared3d(eye, &owner->object.bounding_sphere_center) <=
					owner->object.bounding_sphere_radius * owner->object.bounding_sphere_radius)
				continue;
		}
		model = object_definition_get(object->definition_index)->object.model.index;
		if (model == NONE) continue;
		n = (short)model_definition_get(model)->nodes.count;
		if (n <= 0 || n > MAXIMUM_NODES_PER_MODEL || object->object.node_matrices.size < n * sizeof(*nodes))
			continue;
		if (at - snapshot + ACTOR_HEADER_BYTES + n * ACTOR_NODE_BYTES > capacity)
			return 0; /* No partial scene. */
		nodes = object_get_node_matrices(iterator.index);
		if (!nodes) continue;
		tag = recording_tag(model);
		if (tag == RECORDING_NO_TAG) return 0;
		at = put_u32(at, (unsigned long)iterator.index);
		at = put_u16(at, tag);
		at = put_u8(at, n);
		at = put_u8(at, object->object.type);
		at = put_real(at, center->x);
		at = put_real(at, center->y);
		at = put_real(at, center->z);
		at = put_real(at, radius);
		csmemcpy(at, object->object.region_permutations, MAXIMUM_REGIONS_PER_OBJECT);
		at += MAXIMUM_REGIONS_PER_OBJECT;
		for (i = 0; i < NUMBER_OF_OBJECT_CHANGE_COLORS; ++i)
		{
			real_rgb_color const *color = &object->object.outgoing_change_colors[i];
			short channel;
			for (channel = 0; channel < 3; ++channel)
				at = put_u8(at, (byte)(PIN(color->n[channel], 0.f, 1.f) * 255.f + .5f));
		}
		for (i = 0; i < n; ++i)
		{
			real_quaternion q;
			real_vector3d delta;
			if (!valid_real_matrix4x3(&nodes[i]) || nodes[i].scale <= 0.f || nodes[i].scale >= 16.f)
				break;
			vector_from_points3d(center, &nodes[i].position, &delta);
			if (fabs(delta.i) >= 15.999f || fabs(delta.j) >= 15.999f || fabs(delta.k) >= 15.999f)
				break;
			matrix4x3_rotation_to_quaternion(&nodes[i], &q);
			quaternion_normalize(&q);
			at = actor_signed(at, delta.i * 2048.f);
			at = actor_signed(at, delta.j * 2048.f);
			at = actor_signed(at, delta.k * 2048.f);
			at = actor_signed(at, q.v.i * 32767.f);
			at = actor_signed(at, q.v.j * 32767.f);
			at = actor_signed(at, q.v.k * 32767.f);
			at = actor_signed(at, q.w * 32767.f);
			at = put_u16(at, (unsigned short)MAX(1.f, nodes[i].scale * 4096.f));
		}
		if (i == n) ++count;
		else at = start;
	}
	put_u16(put_u32(snapshot, recording.camera_tick), count);
	record = recording_begin(track, (unsigned long)(at - snapshot));
	if (!record) return 0;
	csmemcpy(record, snapshot, at - snapshot);
	return (unsigned long)(at - snapshot);
}

static void recording_actor_frame(short bsp, real_point3d const *eye)
{
	unsigned long used = 0;
	if (!config_boolean("network.record_actor_poses")) return;
	if (recording.actor_tick == NONE || recording.camera_tick - recording.actor_tick >= ACTOR_INTERVAL ||
		bsp != recording.actor_bsp)
	{
		recording.actor_tick = recording.camera_tick;
		recording.actor_bsp = bsp;
		used = recording_pose_track(bsp, eye, _record_actors, RECORDING_BLOCK_BYTES);
		if (used && used + 6 <= RECORDING_BLOCK_BYTES)
			used += recording_pose_track(bsp, eye, _record_loose_weapons, RECORDING_BLOCK_BYTES - used);
	}
	/* Fast projectiles can be born and hit between two actor poses.
	 * Empty snapshots end flight without consulting the paused simulation. */
	if (used + 6 <= RECORDING_BLOCK_BYTES)
		recording_pose_track(bsp, eye, _record_projectiles, RECORDING_BLOCK_BYTES - used);
}

struct recording_camera_sample
{
	byte *actors;
	unsigned long actor_bytes;
	byte *loose;
	unsigned long loose_bytes;
	byte *projectiles;
	unsigned long projectile_bytes;
	short *audio;
	unsigned audio_frames;
	unsigned long tick;
	real_point3d position;
	real_vector3d forward;
	real_vector3d up;
	real fov;
	short bsp;
	unsigned long elapsed;
	boolean cut, gap;
};

static boolean camera_cut(struct recording_camera_sample const *last,
	struct recording_camera_sample const *sample)
{
	return distance_squared3d(&last->position, &sample->position) > 4.f ||
		dot_product3d(&last->forward, &sample->forward) < 0.f ||
		dot_product3d(&last->up, &sample->up) < 0.f;
}

struct recording_camera_review
{
	struct recording_camera_sample *samples;
	long count, capacity, actor_frames, audio_packets;
	long models[RECORDING_MAXIMUM_TAGS];
	short rate, speed;
	boolean playing, cut, recovered, loose_track, projectile_track;
	double frame;
	char filename[MAX_PATH];
	char map[MAX_PATH];
	short family;
	byte hash[MAP_SHARE_HASH_BYTES];
};

static struct recording_camera_review review;
static real const review_speeds[] = { 0.25f, 0.5f, 1.f, 2.f, 4.f };

static unsigned long recording_read_u32(byte const *at)
{
	return at[0] | (unsigned long)at[1] << 8 | (unsigned long)at[2] << 16 | (unsigned long)at[3] << 24;
}

static real recording_read_real(byte const *at)
{
	union { uint32_t bits; real value; } converted;
	converted.bits = (uint32_t)recording_read_u32(at);
	return converted.value;
}

static boolean review_camera_record(byte const *record, unsigned long size)
{
	struct recording_camera_sample sample;
	long capacity;
	void *grown;

	if (size == 4)
	{
		review.cut = TRUE;
		return TRUE;
	}
	if (size != 44 || review.count >= REVIEW_MAX_FRAMES)
		return FALSE;
	sample.tick = recording_read_u32(record);
	sample.position.x = recording_read_real(record + 4);
	sample.position.y = recording_read_real(record + 8);
	sample.position.z = recording_read_real(record + 12);
	sample.forward.i = recording_read_real(record + 16);
	sample.forward.j = recording_read_real(record + 20);
	sample.forward.k = recording_read_real(record + 24);
	sample.up.i = recording_read_real(record + 28);
	sample.up.j = recording_read_real(record + 32);
	sample.up.k = recording_read_real(record + 36);
	sample.fov = recording_read_real(record + 40);
	sample.actors = NULL;
	sample.actor_bytes = 0;
	sample.loose = NULL;
	sample.loose_bytes = 0;
	sample.projectiles = NULL;
	sample.projectile_bytes = 0;
	sample.audio = NULL;
	sample.audio_frames = 0;
	sample.bsp = NONE;
	if (!valid_real_point3d(&sample.position) ||
		!valid_real_vector3d_axes2(&sample.forward, &sample.up) ||
		!valid_real(sample.fov) || sample.fov <= 0.f || sample.fov >= _pi)
		return FALSE;
	sample.cut = review.cut;
	sample.gap = FALSE;
	sample.elapsed = 0;
	if (review.count)
	{
		struct recording_camera_sample const *last = &review.samples[review.count - 1];

		if (sample.tick <= last->tick)
			return FALSE;
		/* Missed renders inhibit interpolation, but are not editorial cuts. */
		sample.elapsed = last->elapsed + (review.cut ? 1 : sample.tick - last->tick);
		sample.gap = sample.tick - last->tick > 1;
		sample.cut |= camera_cut(last, &sample);
	}
	if (review.count == review.capacity)
	{
		capacity = MIN(REVIEW_MAX_FRAMES, MAX(512, review.capacity * 2));
		grown = review.samples ? realloc(review.samples, capacity * sizeof(sample)) :
			malloc(capacity * sizeof(sample));
		if (!grown)
			return FALSE;
		review.samples = grown;
		review.capacity = capacity;
	}
	review.samples[review.count++] = sample;
	review.cut = FALSE;
	return TRUE;
}

static boolean review_camera_bsp_record(byte const *record, unsigned long size, short bsp_count)
{
	struct recording_camera_sample *sample;
	short bsp;

	if (size != 6 || !review.count || review.cut)
		return FALSE;
	sample = &review.samples[review.count - 1];
	bsp = (short)(record[4] | record[5] << 8);
	if (sample->tick != recording_read_u32(record) || sample->bsp != NONE || !VALID_INDEX(bsp, bsp_count))
		return FALSE;
	sample->bsp = bsp;
	if (review.count > 1 && (sample - 1)->bsp != bsp)
		sample->cut = TRUE;
	return TRUE;
}


static real_point3d actor_center(byte const *actor)
{
	real_point3d center = { recording_read_real(actor + 8), recording_read_real(actor + 12),
		recording_read_real(actor + 16) };
	return center;
}

static void review_model_tag(byte const *record, unsigned long size)
{
	char name[256];
	unsigned short tag;
	if (size < 4 || size != 3UL + record[2] || memchr(record + 3, 0, record[2])) return;
	tag = actor_u16(record);
	if (tag >= RECORDING_MAXIMUM_TAGS || review.models[tag] != NONE) return;
	csmemcpy(name, record + 3, record[2]);
	name[record[2]] = 0;
	review.models[tag] = tag_loaded(MODELS_GROUP_TAG, name);
}

static boolean review_pose_record(byte const *record, unsigned long size, byte track)
{
	struct recording_camera_sample *sample;
	unsigned long offset = 6;
	unsigned short count, i;
	if (!review.count || review.cut || size < 6 || size > RECORDING_BLOCK_BYTES) return FALSE;
	sample = &review.samples[review.count - 1];
	if (recording_read_u32(record) != sample->tick) return FALSE;
	if (size > RECORDING_BLOCK_BYTES - sample->actor_bytes - sample->loose_bytes - sample->projectile_bytes)
		return FALSE;
	if (track == _record_projectiles ? sample->projectiles != NULL :
		track == _record_loose_weapons ? (!sample->actors || sample->loose) : sample->actors != NULL)
		return FALSE;
	count = actor_u16(record + 4);
	for (i = 0; i < count; ++i)
	{
		byte const *actor = record + offset;
		unsigned short tag, node;
		real_point3d center;
		real radius;
		if (size - offset < ACTOR_HEADER_BYTES) return FALSE;
		tag = actor_u16(actor + 4);
		center = actor_center(actor);
		radius = recording_read_real(actor + 20);
		if (!valid_real_point3d(&center) || !valid_real(radius) || radius <= 0.f ||
			(track == _record_projectiles ? actor[7] != _object_type_projectile :
			 track == _record_loose_weapons ? actor[7] != _object_type_weapon : actor[7] > _object_type_weapon) ||
			!actor[6] || actor[6] > MAXIMUM_NODES_PER_MODEL ||
			tag >= RECORDING_MAXIMUM_TAGS || review.models[tag] == NONE ||
			model_definition_get(review.models[tag])->nodes.count != actor[6])
			return FALSE;
		offset += ACTOR_HEADER_BYTES + actor[6] * ACTOR_NODE_BYTES;
		if (offset > size) return FALSE;
		for (node = 0; node < actor[6]; ++node)
		{
			byte const *p = actor + ACTOR_HEADER_BYTES + node * ACTOR_NODE_BYTES;
			real norm = 0;
			short j;
			for (j = 6; j < 14; j += 2)
			{
				real v = (short)actor_u16(p + j) / 32767.f;
				norm += v * v;
			}
			if (norm < .99f || norm > 1.01f || !actor_u16(p + 14)) return FALSE;
		}
	}
	if (offset != size) return FALSE;
	byte *copy = malloc(size);
	if (!copy) return FALSE;
	csmemcpy(copy, record, size);
	if (track == _record_projectiles)
	{
		sample->projectiles = copy;
		sample->projectile_bytes = size;
		review.projectile_track = TRUE;
	}
	else if (track == _record_loose_weapons)
	{
		sample->loose = copy;
		sample->loose_bytes = size;
		review.loose_track = TRUE;
	}
	else
	{
		sample->actors = copy;
		sample->actor_bytes = size;
		review.actor_frames++;
	}
	return TRUE;
}

/* Each packet ends at the preceding camera sample. Short packets are
 * right-aligned, so a stopped device or long stall cannot stretch sound. */
static boolean review_audio_record(byte const *record, unsigned long size)
{
	struct recording_camera_sample *sample;
	if (!review.count || review.cut || size < 8 || size > 4 + 4 * HREC_AUDIO_CAPACITY || size % 4)
		return FALSE;
	sample = &review.samples[review.count - 1];
	if (sample->audio || recording_read_u32(record) != sample->tick) return FALSE;
	sample->audio = malloc(size - 4);
	if (!sample->audio) return FALSE;
	csmemcpy(sample->audio, record + 4, size - 4);
	sample->audio_frames = (size - 4) / 4;
	++review.audio_packets;
	return TRUE;
}

static void review_free(struct recording_camera_review *film)
{
	long i;
	for (i = 0; i < film->count; ++i)
	{
		if (film->samples[i].projectiles) free(film->samples[i].projectiles);
		if (film->samples[i].loose) free(film->samples[i].loose);
		if (film->samples[i].actors) free(film->samples[i].actors);
		if (film->samples[i].audio) free(film->samples[i].audio);
	}
	if (film->samples) free(film->samples);
}

static boolean review_inflate(byte *packed, unsigned long bytes, byte *unpacked, unsigned long size, byte kind)
{
	z_stream stream;
	boolean ok;

	csmemset(&stream, 0, sizeof(stream));
	stream.next_in = packed;
	stream.avail_in = (uInt)bytes;
	stream.next_out = unpacked;
	stream.avail_out = (uInt)size;
	if (inflateInit2(&stream, MAX_WBITS + (kind == 'G' ? 16 : 0)) != Z_OK)
		return FALSE;
	ok = inflate(&stream, Z_FINISH) == Z_STREAM_END && stream.total_in == bytes && stream.total_out == size;
	inflateEnd(&stream);
	return ok;
}

static boolean review_read(FILE *file, short family, char const *map, byte const *hash, unsigned long *budget,
	byte *packed, byte *unpacked)
{
	struct scenario const *scenario = global_scenario_try_and_get();
	boolean regional = scenario && scenario_uses_regional_gameplay(scenario);
	boolean campaign = scenario && scenario->type == _scenario_type_solo;
	short bsp_count = regional || campaign ?
		MIN(scenario->structure_bsp_references.count, MAXIMUM_STRUCTURE_BSPS_PER_SCENARIO) : 0;
	byte header[9];
	unsigned long packed_total = 0;
	long regional_samples = 0;
	boolean map_matches = FALSE, ended = FALSE, ok = FALSE;
	char const *problem = "film header";
	size_t read;

	if (fread(header, 1, 8, file) != 8 || memcmp(header, "HREC", 4) ||
		recording_read_u32(header + 4) != RECORDING_VERSION)
		return FALSE;
	while ((read = fread(header, 1, sizeof(header), file)) != 0)
	{
		unsigned long size, bytes, offset;
		byte *records;

		problem = "film block header";
		if (ended || (header[0] != 'R' && header[0] != 'G' && header[0] != 'B'))
			goto finish;
		/* The writer flushes independent blocks. An interrupted final write
		 * may leave just the start of a header or a partial payload. Never
		 * decode that block or salvage a complete but invalid block. */
		if (read != sizeof(header))
			break;
		size = recording_read_u32(header + 1);
		bytes = recording_read_u32(header + 5);
		if (!size || !bytes || size > REVIEW_MAX_BLOCK_BYTES || bytes > REVIEW_MAX_BLOCK_BYTES ||
			bytes > REVIEW_MAX_FILE_BYTES - packed_total || size > *budget ||
			(header[0] == 'R' && size != bytes))
			goto finish;
		if (fread(packed, 1, bytes, file) != bytes)
			break;
		packed_total += bytes;
		*budget -= size;
		records = packed;
		if (header[0] != 'R')
		{
			problem = "film compression";
			if (!review_inflate(packed, bytes, unpacked, size, header[0]))
				goto finish;
			records = unpacked;
		}
		for (offset = 0; offset < size;)
		{
			byte const *record = records + offset;
			unsigned long length;
			byte type;

			problem = "film record framing";
			if (size - offset < 5 || ended)
				goto finish;
			type = record[0];
			length = recording_read_u32(record + 1);
			record += 5;
			offset += 5;
			if (length > size - offset)
				goto finish;
			offset += length;
			if (type == _record_game)
			{
				problem = "film timing";
				if (length < 6 || review.rate)
					goto finish;
				review.rate = (short)(record[4] | record[5] << 8);
				if (review.rate < 1 || review.rate > 240)
					goto finish;
			}
			else if (type == _record_map)
			{
				problem = "film map identity";
				if (map_matches || length < 2 + MAP_SHARE_HASH_BYTES || record[0] != family ||
					length != 2UL + record[1] + MAP_SHARE_HASH_BYTES ||
					strlen(map) != record[1] || memcmp(map, record + 2, record[1]) ||
					memcmp(hash, record + 2 + record[1], MAP_SHARE_HASH_BYTES))
					goto finish;
				map_matches = TRUE;
			}
			else if (type == _record_tag)
				review_model_tag(record, length);
			else if (type == _record_game_audio)
			{
				problem = "film game audio";
				if (!map_matches || !review_audio_record(record, length))
					goto finish;
			}
			else if (type == _record_actors || type == _record_loose_weapons || type == _record_projectiles)
			{
				problem = "film actor poses";
				if (!map_matches || !review_pose_record(record, length, type))
					goto finish;
			}
			else if (type == _record_camera)
			{
				problem = "film camera sample";
				if (!map_matches || !review_camera_record(record, length))
					goto finish;
			}
			else if (type == _record_camera_bsp)
			{
				problem = "film camera BSP";
				if (!map_matches || !review_camera_bsp_record(record, length, bsp_count))
					goto finish;
				/* Solo missions cannot preview a different region without
				 * changing the live simulation. Only open a matching take. */
				if (campaign && review.samples[review.count - 1].bsp != global_structure_bsp_index_get())
					goto finish;
				regional_samples++;
			}
			else if (type == _record_end)
			{
				problem = "film end record";
				if (length != 4 || !review.count ||
					recording_read_u32(record) < review.samples[review.count - 1].tick)
					goto finish;
				ended = TRUE;
			}
		}
	}
	problem = "incomplete film";
	ok = feof(file) && !ferror(file) && map_matches && review.rate && review.count &&
		((!regional && !regional_samples) || regional_samples == review.count);
	review.recovered = ok && !ended;
finish:
	if (!ok)
		error(_error_silent, "camera review: %s rejected after %ld samples", problem, review.count);
	return ok;
}

static double review_elapsed(void);

#ifdef HREC_DESKTOP_SOUND
static unsigned long long sound_next;
static long sound_index;
static boolean sound_playing;

static void review_sound_reset(void)
{
	sound_playing = FALSE;
	hrec_audio_review(review.audio_packets != 0, 0.f);
}

/* Keep only a short lead in the mixer. File reads, seeks and lifetime
 * management stay on the game thread, including when changing films. */
static void review_sound_update(boolean changed)
{
	unsigned long long now, until;
	real speed;
	if (!review.audio_packets) return;
	if (!review.playing)
	{
		if (sound_playing) review_sound_reset();
		return;
	}
	speed = review_speeds[review.speed];
	now = (unsigned long long)(review_elapsed() * HREC_AUDIO_RATE / review.rate);
	until = now + (unsigned)(speed * HREC_AUDIO_RATE / 20);
	if (!sound_playing || changed || now > sound_next || sound_next > until)
	{
		hrec_audio_review(TRUE, speed);
		sound_playing = TRUE;
		sound_next = now;
		sound_index = (long)review.frame + 1;
	}
	while (sound_next < until && sound_index < review.count)
	{
		struct recording_camera_sample const *s = &review.samples[sound_index];
		unsigned long long end = (unsigned long long)s->elapsed * HREC_AUDIO_RATE / review.rate;
		unsigned long long pending, frames;
		if (end <= sound_next) { ++sound_index; continue; }
		pending = end - sound_next;
		frames = MIN(pending, until - sound_next);
		if (pending > s->audio_frames)
		{
			frames = MIN(frames, pending - s->audio_frames);
			hrec_audio_queue(NULL, (unsigned)frames);
		}
		else
			hrec_audio_queue(s->audio + 2 * (s->audio_frames - (unsigned)pending), (unsigned)frames);
		sound_next += frames;
	}
}
#endif

/* Build a portable take from decoded camera data. Never copy the match
 * stream, which includes addresses, player metadata, chat and moderation. */
#define TAKE_FOLDER RECORDING_FOLDER "\\exports"
static struct
{
	FILE *file;
	char pending[MAX_PATH], path[MAX_PATH], status[64];
	long frame;
	byte *block;
	unsigned long used;
} take;

static void take_finish(char const *message)
{
	if (take.file)
	{
		fclose(take.file);
		take.file = NULL;
		DeleteFileA(take.pending);
	}
	/* Director reset also closes review before the first export. Halo's
	 * tracked allocator requires an allocated pointer, even on shutdown. */
	if (take.block) free(take.block);
	take.block = NULL;
	snprintf(take.status, sizeof(take.status), "%s", message);
	if (*message) error(_error_silent, "camera review: %s", message);
}

static byte *take_record(byte type, unsigned long size)
{
	byte *at = take.block + take.used;
	take.used += 5 + size;
	return put_u32(put_u8(at, type), size);
}

static void take_start(void)
{
	unsigned long i;
	byte *at;
	time_t now = time(NULL);
	struct tm *local = localtime(&now);
	char name[40];
	if (take.file || !review.count) return;
	if (!local || !strftime(name, sizeof(name), "%Y-%m-%d_%H-%M-%S", local))
	{
		take_finish("Export failed. Check system time.");
		return;
	}
	CreateDirectoryA(TAKE_FOLDER, NULL);
	snprintf(take.path, sizeof(take.path), TAKE_FOLDER "\\%s.hrec", name);
	snprintf(take.pending, sizeof(take.pending), TAKE_FOLDER "\\%s.partial", name);
	if (GetFileAttributesA(take.path) != (DWORD)-1 || GetFileAttributesA(take.pending) != (DWORD)-1)
	{
		take_finish("Name in use. Retry in a second.");
		return;
	}
	take.block = malloc(RECORDING_BUFFER_BYTES);
	if (!take.block || !(take.file = recording_open_file(take.pending)))
	{
		take_finish("Export failed. Check free space.");
		return;
	}
	take.frame = take.used = 0;
	at = take_record(_record_game, 6 + 1 + text_size(review.map) + 1);
	at = put_u16(put_u32(at, (unsigned long)now), review.rate);
	put_text(put_text(put_text(at, ""), review.map), "");
	at = take_record(_record_map, 1 + text_size(review.map) + sizeof(review.hash));
	at = put_text(put_u8(at, review.family), review.map);
	csmemcpy(at, review.hash, sizeof(review.hash));
	/* At most 512 canonical tag names of at most 255 bytes. */
	for (i = 0; i < RECORDING_MAXIMUM_TAGS; ++i)
		if (review.models[i] != NONE)
		{
			char const *model = tag_get_name(review.models[i]);
			at = take_record(_record_tag, 2 + text_size(model));
			put_text(put_u16(at, i), model);
		}
	take.status[0] = 0;
}

/* At most one native block per update. Publish only a closed complete
 * file. Closing the review while exporting discards the partial file. */
static void take_update(void)
{
	long start = take.frame;
	if (!take.file) return;
	while (take.frame < review.count && take.frame - start < 512)
	{
		struct recording_camera_sample const *s = review.samples + take.frame;
		unsigned long required = 109 + s->actor_bytes + s->loose_bytes + s->projectile_bytes + 4 * s->audio_frames;
		byte *at;
		short j;
		if (required > RECORDING_BUFFER_BYTES)
		{
			take_finish("Export failed. Frame too large.");
			return;
		}
		if (take.used + required > RECORDING_BUFFER_BYTES) break;
		if (take.frame && s->elapsed - s[-1].elapsed < s->tick - s[-1].tick)
			put_u32(take_record(_record_camera, 4), s[-1].tick + 1);
		at = put_u32(take_record(_record_camera, 44), s->tick);
		for (j = 0; j < 3; ++j) at = put_real(at, s->position.n[j]);
		for (j = 0; j < 3; ++j) at = put_real(at, s->forward.n[j]);
		for (j = 0; j < 3; ++j) at = put_real(at, s->up.n[j]);
		put_real(at, s->fov);
		if (s->bsp != NONE)
			put_u16(put_u32(take_record(_record_camera_bsp, 6), s->tick), s->bsp);
		if (s->actors)
			csmemcpy(take_record(_record_actors, s->actor_bytes), s->actors, s->actor_bytes);
		if (s->loose)
			csmemcpy(take_record(_record_loose_weapons, s->loose_bytes), s->loose, s->loose_bytes);
		if (s->projectiles)
			csmemcpy(take_record(_record_projectiles, s->projectile_bytes), s->projectiles, s->projectile_bytes);
		if (s->audio)
		{
			at = put_u32(take_record(_record_game_audio, 4 + 4 * s->audio_frames), s->tick);
			csmemcpy(at, s->audio, 4 * s->audio_frames);
		}
		++take.frame;
	}
	if (take.frame == review.count)
		put_u32(take_record(_record_end, 4), review.samples[review.count - 1].tick);
	if (!block_write(take.file, take.block, take.used))
	{
		take_finish("Export failed. Check free space.");
		return;
	}
	take.used = 0;
	if (take.frame == review.count)
	{
		int failed = fclose(take.file);
		take.file = NULL;
		if (failed || !MoveFileA(take.pending, take.path))
		{
			DeleteFileA(take.pending);
			take_finish("Export failed. Check exports folder.");
			return;
		}
		error(_error_silent, "camera review: exported %s", take.path);
		take_finish("Saved in recordings / exports");
	}
}

void network_recording_review_close(void)
{
	take_finish("");
#ifdef HREC_DESKTOP_SOUND
	if (review.audio_packets) hrec_audio_review(FALSE, 0.f);
	sound_playing = FALSE;
#endif
	review_free(&review);
	csmemset(&review, 0, sizeof(review));
}

/* Recordings and finished takes share a timeline. Only the fixed exports
 * directory can contribute a prefix. Never search public copies or partials. */
static char const *review_basename(char const *name)
{
	char const *slash = strrchr(name, '\\');
	return slash ? slash + 1 : name;
}

static int review_order(void const *left, void const *right)
{
	int order = strcmp(review_basename(left), review_basename(right));
	return order ? order : strcmp(left, right);
}

/* Directory order is arbitrary. Keep the least useful name at the root of
 * a bounded heap: the earliest for Open/Previous, the latest for Next.
 * The caller sorts the retained private films and exports together. */
static boolean review_farther(char const *a, char const *b, int direction)
{
	int order = review_order(a, b);
	return direction > 0 ? order > 0 : order < 0;
}

static int review_collect(char names[][MAX_PATH], char const *prefix, int direction, char const *current)
{
	WIN32_FIND_DATAA data;
	HANDLE files;
	char path[MAX_PATH];
	int count = 0;
	snprintf(path, sizeof(path), RECORDING_FOLDER "\\%s*.hrec", prefix);
	files = FindFirstFileA(path, &data);
	if (files == INVALID_HANDLE_VALUE) return 0;
	do
	{
		int order, slot;
		char const *name;
		if (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY ||
			data.nFileSizeHigh || data.nFileSizeLow < 17 || data.nFileSizeLow > REVIEW_MAX_FILE_BYTES ||
			strpbrk(data.cFileName, "/\\:") ||
			snprintf(path, sizeof(path), RECORDING_FOLDER "\\%s%s", prefix, data.cFileName) >= (int)sizeof(path) ||
			(recording.file && !csstrcasecmp(path, recording.name)))
			continue;
		name = path + sizeof(RECORDING_FOLDER);
		order = review_order(name, current);
		if ((direction < 0 && order >= 0) || (direction > 0 && order <= 0)) continue;
		if (count < RECORDING_MAXIMUM_FILES)
		{
			slot = count++;
			while (slot && review_farther(name, names[(slot - 1) / 2], direction))
			{
				strcpy(names[slot], names[(slot - 1) / 2]);
				slot = (slot - 1) / 2;
			}
		}
		else
		{
			if (!review_farther(names[0], name, direction)) continue;
			slot = 0;
			while (2 * slot + 1 < count)
			{
				int child = 2 * slot + 1;
				if (child + 1 < count && review_farther(names[child + 1], names[child], direction))
					child++;
				if (!review_farther(names[child], name, direction)) break;
				strcpy(names[slot], names[child]);
				slot = child;
			}
		}
		strcpy(names[slot], name);
	}
	while (FindNextFileA(files, &data));
	CloseHandle(files);
	return count;
}

static boolean review_open_relative(int direction)
{
	struct network_game *game = network_game_get_game();
	byte hash[MAP_SHARE_HASH_BYTES];
	byte empty_hash[MAP_SHARE_HASH_BYTES] = { 0 };
	char map[MAX_PATH], path[MAX_PATH], (*recent)[MAX_PATH];
	byte *scratch;
	short family = recording_map_identity(game_connection() == _game_connection_local ?
		main_get_map_name() : (game ? game->map.name : NULL), map, hash);
	int count, index;
	unsigned long budget = REVIEW_MAX_FILE_BYTES;
	struct recording_camera_review previous = review;
	if (family == NONE || !memcmp(hash, empty_hash, sizeof(hash)))
	{
		error(_error_silent, "camera review: could not identify the loaded map");
		return FALSE;
	}
	recent = malloc(2 * RECORDING_MAXIMUM_FILES * sizeof(*recent));
	if (!recent) return FALSE;
	count = review_collect(recent, "", direction, previous.filename);
	count += review_collect(recent + count, "exports\\", direction, previous.filename);
	/* Allocate one decode workspace for the whole lookup, including misses. */
	if (!count || !(scratch = malloc(2 * REVIEW_MAX_BLOCK_BYTES)))
	{
		free(recent);
		return FALSE;
	}
	qsort(recent, count, sizeof(*recent), review_order);
	csmemset(&review, 0, sizeof(review));
	for (index = 0; index < count && budget; index++)
	{
		FILE *file;
		boolean ok;
		char const *candidate = recent[direction > 0 ? index : count - 1 - index];

		snprintf(path, sizeof(path), RECORDING_FOLDER "\\%s", candidate);
		file = fopen(path, "rb");
		if (!file)
			continue;
		csmemset(review.models, 0xff, sizeof(review.models));
		ok = review_read(file, family, map, hash, &budget, scratch, scratch + REVIEW_MAX_BLOCK_BYTES);
		fclose(file);
		if (ok)
		{
			take.status[0] = 0;
			review.speed = 2;
			review.family = family;
			snprintf(review.map, sizeof(review.map), "%s", map);
			csmemcpy(review.hash, hash, sizeof(review.hash));
			strcpy(review.filename, candidate);
			free(scratch);
			free(recent);
			review_free(&previous);
#ifdef HREC_DESKTOP_SOUND
			review_sound_reset();
			if (review.audio_packets)
				error(_error_silent, "camera review: loaded %ld game audio packets", review.audio_packets);
#endif
			if (review.actor_frames)
				error(_error_silent, "camera review: loaded %ld actor snapshots", review.actor_frames);
			error(_error_silent, "camera review: %s %ld frames at %hd Hz: %s",
				review.recovered ? "recovered" : "opened", review.count, review.rate, review.filename);
			return TRUE;
		}
		network_recording_review_close();
	}
	free(scratch);
	free(recent);
	review = previous;
#ifdef HREC_DESKTOP_SOUND
	review_sound_reset();
#endif
	return FALSE;
}

void network_recording_solo_end(void)
{
	if (recording.solo)
		recording_end();
}

boolean network_recording_review_open(void)
{
	network_recording_solo_end();
	return review_open_relative(0);
}

boolean network_recording_review_change(int direction)
{
	return review.count && direction && !take.file && review_open_relative(direction);
}

/* The SlipstreamCE Theater controls use discrete playback speeds and pause.
   Keep the camera's clock independent of the parked simulation. */
void network_recording_review_cut(int direction)
{
	long index;
	if (!review.count || !direction) return;
	review.playing = FALSE;
	index = (long)review.frame;
	if (direction > 0)
	{
		while (index < review.count - 1 && !review.samples[++index].cut)
			;
	}
	else
	{
		if (index && review.frame == index) index--;
		while (index && !review.samples[index].cut) index--;
	}
	review.frame = index;
#ifdef HREC_DESKTOP_SOUND
	review_sound_update(TRUE);
#endif
}

/* A camera record is a rendered view, not necessarily a simulation tick.
 * Preserve elapsed game time across missed renders. Only explicit camera
 * stops splice out time. Keep frame indices for single stepping and seeks. */
static void review_advance(double ticks)
{
	while (ticks > 0.0 && review.frame < review.count - 1)
	{
		long i = (long)review.frame;
		struct recording_camera_sample const *next = &review.samples[i + 1];
		double duration = next->elapsed - review.samples[i].elapsed;
		double remaining = (i + 1 - review.frame) * duration;

		if (ticks < remaining)
		{
			review.frame += ticks / duration;
			break;
		}
		ticks -= remaining;
		review.frame = i + 1;
	}
}

void network_recording_review_update(real seconds, boolean toggle, int step, int speed, int seek)
{
	if (!review.count)
		return;
	take_update();
	if (toggle && review.count > 1)
	{
		if (review.frame == review.count - 1)
			review.frame = 0.0;
		review.playing = !review.playing;
	}
	if (speed)
		review.speed = (short)PIN(review.speed + speed, 0, (short)NUMBEROF(review_speeds) - 1);
	if (step || seek)
	{
		review.playing = FALSE;
		/* Between samples Previous lands on the preceding recorded view,
		 * including when a missed render holds that view for several ticks. */
		review.frame = seek ? (seek < 0 ? 0.0 : review.count - 1) :
			(step < 0 ? ceil(review.frame) : floor(review.frame)) + step;
	}
	else if (review.playing)
		review_advance(PIN(seconds, 0.f, 0.1f) * review.rate * review_speeds[review.speed]);
	review.frame = PIN(review.frame, 0.0, review.count - 1);
	if (review.frame == review.count - 1)
		review.playing = FALSE;
#ifdef HREC_DESKTOP_SOUND
	review_sound_update(toggle || speed || step || seek);
#endif
	if (toggle || step || speed || seek)
		error(_error_silent, "camera review: frame %ld/%ld at %.2fx (%s)",
			(long)review.frame + 1, review.count, review_speeds[review.speed], review.playing ? "playing" : "paused");
}

/* A private camera take uses the same playback panel regardless of input. */
enum { REVIEW_PANEL_X = 82, REVIEW_PANEL_Y = 375, REVIEW_PANEL_WIDTH = 476,
	REVIEW_SEEK_X = 98, REVIEW_SEEK_Y = 411, REVIEW_SEEK_WIDTH = 444 };
enum { REVIEW_BUTTON_OLDER, REVIEW_BUTTON_PLAY, REVIEW_BUTTON_NEWER, REVIEW_BUTTON_EXPORT, REVIEW_BUTTON_CLOSE };

static char const *const review_button_names[] = { "Older film", "Play", "Newer film", "Export take", "Close" };

/* Seek to the nearest recorded sample in playback time. The cumulative
 * ticks are strictly increasing and no larger than the source tick span. */
static long review_seek_time(double tick)
{
	long lo = 0, hi = review.count - 1;
	while (hi - lo > 1)
	{
		long mid = lo + (hi - lo) / 2;
		if (review.samples[mid].elapsed <= tick) lo = mid;
		else hi = mid;
	}
	return tick - review.samples[lo].elapsed < review.samples[hi].elapsed - tick ? lo : hi;
}

static double review_elapsed(void)
{
	long i = (long)review.frame;
	double ticks = review.samples[i].elapsed;
	if (i + 1 < review.count)
		ticks += (review.frame - i) * (review.samples[i + 1].elapsed - ticks);
	return ticks;
}

void network_recording_review_draw(void)
{
	char stamp[48], status[48];
	float progress, x;
	int button;

	if (!review.count)
		return;
	progress = review.count == 1 ? 0.f : (real)(review_elapsed() / review.samples[review.count - 1].elapsed);
	snprintf(stamp, sizeof(stamp), "%s   %.19s", review.recovered ? "RECOVERED" :
		review_basename(review.filename) != review.filename ? "EXPORTED TAKE" : "CAMERA REVIEW",
		review_basename(review.filename));
	if (take.file)
		snprintf(stamp, sizeof(stamp), "Exporting take  %ld%%", 100 * take.frame / review.count);
	else if (take.status[0])
		snprintf(stamp, sizeof(stamp), "%s", take.status);
	snprintf(status, sizeof(status), "%.2fx   %ld / %ld", review_speeds[review.speed],
		(long)review.frame + 1, review.count);
	ui_overlay_panel(REVIEW_PANEL_X, REVIEW_PANEL_Y, REVIEW_PANEL_WIDTH, 101, FALSE);
	ui_overlay_text(UI_FONT_MENU, 13, REVIEW_SEEK_X, 383, UI_ALIGN_LEFT, 0xB6E9FFFF, stamp);
	ui_overlay_text(UI_FONT_MENU, 13, REVIEW_SEEK_X + REVIEW_SEEK_WIDTH, 383,
		UI_ALIGN_RIGHT, 0xB6E9FFFF, status);
	ui_overlay_rect(REVIEW_SEEK_X, REVIEW_SEEK_Y, REVIEW_SEEK_WIDTH, 4, 2, 0x284665FF);
	if (progress > 0.f)
		ui_overlay_rect(REVIEW_SEEK_X, REVIEW_SEEK_Y, REVIEW_SEEK_WIDTH * progress, 4, 2, 0x52B7FFFF);
	ui_overlay_rect(REVIEW_SEEK_X + REVIEW_SEEK_WIDTH * progress - 3,
		REVIEW_SEEK_Y - 3, 6, 10, 3, 0xC9F2FFFF);
	for (button = 0; button < NUMBEROF(review_button_names); button++)
	{
		char const *label = review_button_names[button];
		if (take.file && button == REVIEW_BUTTON_EXPORT) label = "Saving...";
		if (button == REVIEW_BUTTON_PLAY)
		{
			if (review.count == 1)
				label = "Single frame";
			else if (review.playing)
				label = "Pause";
			else if (review.frame == review.count - 1)
				label = "Replay";
		}

		x = REVIEW_SEEK_X + button * (REVIEW_SEEK_WIDTH / NUMBEROF(review_button_names));
		ui_overlay_rect(x + 2, 424, REVIEW_SEEK_WIDTH / NUMBEROF(review_button_names) - 4, 20, 4, 0x294F74CF);
		ui_overlay_text(UI_FONT_MENU, 11, x + REVIEW_SEEK_WIDTH / (2 * NUMBEROF(review_button_names)), 428, UI_ALIGN_CENTER, 0xD9F5FFFF, label);
	}
	ui_overlay_text(UI_FONT_MENU, 11, 320, 451, UI_ALIGN_CENTER, 0xB6D9F5FF,
		ui_overlay_keyboard() ? "ALT + K: PLAY / PAUSE    ALT + ARROWS: STEP / SPEED" :
		"A: PLAY / PAUSE    D-PAD: STEP / SPEED    LB/RB: CHANGE FILM");
	ui_overlay_text(UI_FONT_MENU, 10, 320, 462, UI_ALIGN_CENTER, 0xB6D9F5FF,
		ui_overlay_keyboard() ? "ALT + [ / ]: CUT    ALT + T: HIDE    ALT + P: CLOSE" : "X: HIDE    B: CLOSE");
}

boolean network_recording_review_click(short x, short y)
{
	int button;

	if (!review.count || x < REVIEW_SEEK_X || x > REVIEW_SEEK_X + REVIEW_SEEK_WIDTH)
		return FALSE;
	if (y >= REVIEW_SEEK_Y - 8 && y <= REVIEW_SEEK_Y + 10)
	{
		review.frame = review_seek_time((double)(x - REVIEW_SEEK_X) * review.samples[review.count - 1].elapsed / REVIEW_SEEK_WIDTH);
		review.playing = FALSE;
#ifdef HREC_DESKTOP_SOUND
		review_sound_update(TRUE);
#endif
		error(_error_silent, "camera review: scrubbed to frame %ld/%ld", (long)review.frame + 1, review.count);
		return FALSE;
	}
	if (y < 424 || y > 444)
		return FALSE;
	button = MIN((x - REVIEW_SEEK_X) / (REVIEW_SEEK_WIDTH / NUMBEROF(review_button_names)), REVIEW_BUTTON_CLOSE);
	if (button == REVIEW_BUTTON_EXPORT)
	{
		take_start();
		return FALSE;
	}
	if (button == REVIEW_BUTTON_CLOSE)
		return TRUE;
	if (button == REVIEW_BUTTON_PLAY)
		network_recording_review_update(0.f, TRUE, 0, 0, 0);
	else
		network_recording_review_change(button == REVIEW_BUTTON_OLDER ? -1 : 1);
	return FALSE;
}

boolean network_recording_review_camera(struct render_camera *view)
{
	long index;
	struct recording_camera_sample const *a, *b;
	real fraction, tilt;

	if (!review.count)
		return FALSE;
	index = (long)review.frame;
	a = &review.samples[index];
	b = index + 1 < review.count && !a[1].cut && !a[1].gap ? a + 1 : a;
	fraction = (real)(review.frame - index);
	view->position.x = a->position.x + (b->position.x - a->position.x) * fraction;
	view->position.y = a->position.y + (b->position.y - a->position.y) * fraction;
	view->position.z = a->position.z + (b->position.z - a->position.z) * fraction;
	view->forward.i = a->forward.i + (b->forward.i - a->forward.i) * fraction;
	view->forward.j = a->forward.j + (b->forward.j - a->forward.j) * fraction;
	view->forward.k = a->forward.k + (b->forward.k - a->forward.k) * fraction;
	view->up.i = a->up.i + (b->up.i - a->up.i) * fraction;
	view->up.j = a->up.j + (b->up.j - a->up.j) * fraction;
	view->up.k = a->up.k + (b->up.k - a->up.k) * fraction;
	normalize3d(&view->forward);
	tilt = dot_product3d(&view->forward, &view->up);
	view->up.i -= view->forward.i * tilt;
	view->up.j -= view->forward.j * tilt;
	view->up.k -= view->forward.k * tilt;
	normalize3d(&view->up);
	view->vertical_field_of_view = a->fov + (b->fov - a->fov) * fraction;
	return TRUE;
}

short network_recording_review_bsp(void)
{
	return review.count && scenario_uses_regional_gameplay(global_scenario_get()) ?
		review.samples[(long)review.frame].bsp : NONE;
}


static long review_actor_sample(void)
{
	long index = (long)review.frame, i;
	if (!review.actor_frames || !VALID_INDEX(index, review.count)) return NONE;
	for (i = index; i >= 0 && review.samples[index].tick - review.samples[i].tick < ACTOR_INTERVAL; --i)
	{
		if (review.samples[i].actors) return i;
		if (review.samples[i].cut || review.samples[i].gap) break;
	}
	return NONE;
}

boolean network_recording_review_has_actors(void)
{
	/* A cut or missing pose must never reveal the paused live players. */
	return review.actor_frames != 0;
}

static void actor_node(byte const *p, real_point3d const *center, real_orientation *node)
{
	node->translation.x = center->x + (short)actor_u16(p) / 2048.f;
	node->translation.y = center->y + (short)actor_u16(p + 2) / 2048.f;
	node->translation.z = center->z + (short)actor_u16(p + 4) / 2048.f;
	node->rotation.v.i = (short)actor_u16(p + 6) / 32767.f;
	node->rotation.v.j = (short)actor_u16(p + 8) / 32767.f;
	node->rotation.v.k = (short)actor_u16(p + 10) / 32767.f;
	node->rotation.w = (short)actor_u16(p + 12) / 32767.f;
	quaternion_normalize(&node->rotation);
	node->scale = actor_u16(p + 14) / 4096.f;
}

static byte const *review_snapshot(long index, byte track)
{
	struct recording_camera_sample const *s = &review.samples[index];
	return track == _record_projectiles ? s->projectiles : track == _record_loose_weapons ? s->loose : s->actors;
}

static void review_draw_track(recording_actor_draw draw, long index, byte track)
{
	static byte const *next[RECORDING_MAXIMUM_OBJECTS];
	long i;
	byte const *snapshot, *actor;
	real t = 0.f;
	csmemset(next, 0, sizeof(next));
	for (i = index + 1; i < review.count && !review.samples[i].cut && !review.samples[i].gap &&
		review.samples[i].tick - review.samples[index].tick <= ACTOR_INTERVAL; ++i)
	{
		long n;
		if (track != _record_projectiles && !review.samples[i].actors) continue;
		snapshot = review_snapshot(i, track);
		if (!snapshot) break;
		t = (real)((review.frame - index) / (i - index));
		actor = snapshot + 6;
		for (n = actor_u16(snapshot + 4); n; --n)
		{
			long id = DATUM_INDEX_TO_ABSOLUTE_INDEX(recording_read_u32(actor));
			if (VALID_INDEX(id, NUMBEROF(next))) next[id] = actor;
			actor += ACTOR_HEADER_BYTES + actor[6] * ACTOR_NODE_BYTES;
		}
		break;
	}
	snapshot = review_snapshot(index, track);
	actor = snapshot + 6;
	for (i = actor_u16(snapshot + 4); i; --i)
	{
		long id = DATUM_INDEX_TO_ABSOLUTE_INDEX(recording_read_u32(actor));
		byte const *other = VALID_INDEX(id, NUMBEROF(next)) ? next[id] : NULL;
		real_matrix4x3 nodes[MAXIMUM_NODES_PER_MODEL];
		real_point3d a = actor_center(actor), b = a, center;
		real_rgb_color colors[NUMBER_OF_OBJECT_CHANGE_COLORS];
		short j;
		for (j = 0; j < NUMBER_OF_OBJECT_CHANGE_COLORS * 3; ++j)
			colors[j / 3].n[j % 3] = actor[24 + MAXIMUM_REGIONS_PER_OBJECT + j] / 255.f;
		if (other && !memcmp(actor, other, 8))
			b = actor_center(other);
		else other = NULL;
		if (distance_squared3d(&a, &b) > 4.f) other = NULL;
		points_interpolate(&a, &b, other ? t : 0.f, &center);
		for (j = 0; j < actor[6]; ++j)
		{
			real_orientation from, to;
			short offset = ACTOR_HEADER_BYTES + j * ACTOR_NODE_BYTES;
			actor_node(actor + offset, &a, &from);
			if (other)
			{
				real_quaternion rotation;
				actor_node(other + offset, &b, &to);
				quaternions_interpolate_and_normalize(&from.rotation, &to.rotation, t, &rotation);
				from.rotation = rotation;
				points_interpolate(&from.translation, &to.translation, t, &from.translation);
				from.scale += t * (to.scale - from.scale);
			}
			matrix4x3_from_point_and_quaternion(&nodes[j], &from.translation, &from.rotation);
			nodes[j].scale = from.scale;
		}
		draw(review.models[actor_u16(actor + 4)], nodes, &center, recording_read_real(actor + 20),
			(char const *)(actor + 24), colors);
		actor += ACTOR_HEADER_BYTES + actor[6] * ACTOR_NODE_BYTES;
	}
}

boolean network_recording_review_has_loose_weapons(void)
{
	/* Mask the paused world's weapons for the entire recorded track.
	 * Only review_actor_sample decides whether a pose can be drawn. */
	return review.loose_track;
}

boolean network_recording_review_has_projectiles(void)
{
	return review.projectile_track;
}

void network_recording_review_actors(recording_actor_draw draw)
{
	long index = (long)review.frame;
	if (VALID_INDEX(index, review.count) && review.samples[index].projectiles &&
		actor_u16(review.samples[index].projectiles + 4))
		review_draw_track(draw, index, _record_projectiles);
	index = review_actor_sample();
	if (index == NONE) return;
	review_draw_track(draw, index, _record_actors);
	if (review.samples[index].loose && actor_u16(review.samples[index].loose + 4))
		review_draw_track(draw, index, _record_loose_weapons);
}

/* A regional camera is unusable without its following BSP record. Keep
 * both headers and payloads in one independently recoverable HREC block. */
static byte *recording_camera_begin(boolean active, short bsp)
{
	unsigned long size = active ? 44 : 4;
	if (recording.file && active && bsp != NONE &&
		recording.length + 5 + size + 5 + 6 > RECORDING_BUFFER_BYTES)
		recording_flush();
	return recording_begin(_record_camera, size);
}

/* Solo has no network tick. Use the rendered camera's simulation tick,
 * splitting at a checkpoint rewind or a change of resident campaign BSP. */
static void recording_solo_frame(void)
{
	struct scenario const *scenario;
	short bsp;
	long now;

	if (!config_boolean("network.record_my_games") ||
		(!config_boolean("network.record_player_view") && !director_machinima_active(0)))
	{
		network_recording_solo_end();
		return;
	}
	scenario = global_scenario_try_and_get();
	if (!scenario || scenario->type != _scenario_type_solo || !game_in_progress() ||
		network_game_is_active() || (recording.started && !recording.solo))
		return;
	bsp = global_structure_bsp_index_get();
	if (!VALID_INDEX(bsp, scenario->structure_bsp_references.count)) return;
	now = game_time_get();
	if (recording.solo && (recording.solo_bsp != bsp || now < recording.last_tick ||
		recording_segment_full()))
		recording_end();
	if (recording.failed) return;
	if (!recording.started)
	{
		char const *map = main_get_map_name();
		if (!map || !*map) return;
		recording.solo = recording.own = TRUE;
		recording.solo_bsp = bsp;
		recording_start(map);
	}
	if (!recording.file || now <= recording.last_tick) return;
	recording.last_tick = now;
	recording_note_where();
	if (recording.length >= RECORDING_BLOCK_BYTES || now - recording.flushed_time >= RECORDING_BLOCK_TICKS)
		recording_flush();
}

void network_recording_camera_frame(short local_player_index, struct render_camera const *view)
{
	boolean active;
	short bsp = NONE;
	byte *at;
#ifdef HREC_DESKTOP_SOUND
	unsigned audio_span = 0;
#endif

	if (local_player_index != 0) return;
	if (game_connection() == _game_connection_local)
		recording_solo_frame();
	if (!recording.file || !recording.own ||
		recording.camera_tick >= recording.last_tick || recording.last_tick != game_time_get() ||
		!config_boolean("network.record_my_games"))
		return;
	/* A client's prediction may rewind. Keep a strictly increasing HREC
	   track and record only the view this operator actually rendered. */
	active = ((!recording.client && director_machinima_active(local_player_index)) ||
		config_boolean("network.record_player_view")) &&
		valid_real_point3d(&view->position) && valid_real_vector3d_axes2(&view->forward, &view->up) &&
		valid_real(view->vertical_field_of_view) && view->vertical_field_of_view > 0.f &&
		view->vertical_field_of_view < _pi;
	if (active && recording.solo && global_scenario_get()->structure_bsp_references.count > 1)
		bsp = recording.solo_bsp;
	else if (active && scenario_uses_regional_gameplay(global_scenario_get()))
	{
		bsp = observer_get_camera_bsp(local_player_index, &view->position, TRUE);
		/* Stop the track until the region resolves. An invalid BSP record
		 * would make the entire film fail admission on reopen. */
		if (!VALID_INDEX(bsp, MIN(global_scenario_get()->structure_bsp_references.count,
			MAXIMUM_STRUCTURE_BSPS_PER_SCENARIO)))
			active = FALSE;
	}
#ifdef HREC_DESKTOP_SOUND
	if (!active || !config_boolean("network.record_game_audio"))
		hrec_audio_capture(FALSE);
#endif
	if (!active && !recording.camera_open)
		return;

	at = recording_camera_begin(active, bsp);
	if (!at)
		return;
	if (active)
	{
		static struct recording_camera_sample last;
		struct recording_camera_sample sample = { 0 };
		sample.tick = recording.last_tick;
		sample.position = view->position;
		sample.forward = view->forward;
		sample.up = view->up;
		/* Playback cannot borrow a pose from before a camera cut. */
		if (!recording.camera_open || sample.tick - last.tick > 1 || camera_cut(&last, &sample))
			recording.actor_tick = NONE;
		last = sample;
	}
#ifdef HREC_DESKTOP_SOUND
	if (recording.camera_open)
	{
		unsigned long span = (unsigned long)(recording.last_tick - recording.camera_tick);
		audio_span = MIN(span, TICKS_PER_SECOND) * HREC_AUDIO_RATE / TICKS_PER_SECOND;
		if (audio_span > HREC_AUDIO_CAPACITY) audio_span = HREC_AUDIO_CAPACITY;
	}
#endif
	recording.camera_tick = recording.last_tick;
	recording.camera_open = active;
	if (active) recording.private_frames++;
	at = put_u32(at, (unsigned long)recording.camera_tick);
	if (active)
	{
		at = put_real(at, view->position.x);
		at = put_real(at, view->position.y);
		at = put_real(at, view->position.z);
		at = put_real(at, view->forward.i);
		at = put_real(at, view->forward.j);
		at = put_real(at, view->forward.k);
		at = put_real(at, view->up.i);
		at = put_real(at, view->up.j);
		at = put_real(at, view->up.k);
		put_real(at, view->vertical_field_of_view);
		if (bsp != NONE)
		{
			at = recording_begin(_record_camera_bsp, 6);
			if (at)
				put_u16(put_u32(at, (unsigned long)recording.camera_tick), bsp);
		}
		recording_actor_frame(recording.solo ? NONE : bsp, &view->position);
#ifdef HREC_DESKTOP_SOUND
		if (recording.file && config_boolean("network.record_game_audio"))
		{
			static short pcm[HREC_AUDIO_CAPACITY * 2];
			unsigned count;
			hrec_audio_capture(TRUE);
			count = hrec_audio_read(pcm, audio_span);
			if (count && (at = recording_begin(_record_game_audio, 4 + count * 4)) != NULL)
				csmemcpy(put_u32(at, recording.camera_tick), pcm, count * 4);
		}
#endif
	}
}
#endif

void network_recording_host_tick(
	void)
{
	recording_tick(TRUE);
}

void network_recording_client_tick(
	void)
{
	recording_tick(FALSE);
}

void network_recording_update(
	void)
{
	/* (no network game any more: the player left it, or it ended) */
	if (recording.started && !recording.solo && !global_network_game_server_get() && !global_network_game_client_get())
	{
		error(_error_silent, "recording: its network game has gone; it ends");
		recording_end();
	}
}

int network_recording_public_name(
	char *name,
	int size)
{
	if (!recording.public_name[0] || size <= 0)
		return 0;
	snprintf(name, (size_t)size, "%s", recording.public_name);
	return 1;
}

void network_recording_public_report(
	char const *name,
	char const *report_url)
{
	char path[MAX_PATH + 32];
	char url[256];
	size_t length = strlen(name);
	FILE *file;

	/* (only a name the public folder could have: no folders) */
	if (length < 6 || length >= MAX_PATH || strpbrk(name, "\\/:") || strcmp(name + length - 5, ".hrec"))
		return;
	public_json_text(url, sizeof(url), report_url);
	snprintf(path, sizeof(path), RECORDING_FOLDER "\\public\\%.*s.json", (int)(length - 5), name);
	file = fopen(path, "wb");
	if (!file)
		return;
	fprintf(file, "{\"report\": \"%s\"}\n", url);
	fclose(file);
}

void network_recording_hit(
	short shooter_index,
	short victim_index,
	real_point3d const *impact,
	byte verdict,
	real angle,
	real distance)
{
	byte *at = recording_begin(_record_hit, 4 + 1 + 1 + 12 + 1 + 4 + 4);

	if (!at)
		return;
	at = put_u32(at, (unsigned long)game_time_get());
	at = put_u8(at, (unsigned long)shooter_index);
	at = put_u8(at, (unsigned long)victim_index);
	at = put_real(at, impact->x);
	at = put_real(at, impact->y);
	at = put_real(at, impact->z);
	at = put_u8(at, verdict);
	at = put_real(at, angle);
	put_real(at, distance);
}

void network_recording_move(
	short player_index,
	byte kind,
	real amount)
{
	byte *at = recording_begin(_record_move, 4 + 1 + 1 + 4);

	if (!at)
		return;
	at = put_u32(at, (unsigned long)game_time_get());
	at = put_u8(at, (unsigned long)player_index);
	at = put_u8(at, kind);
	put_real(at, amount);
}

void network_recording_kill(
	short killer_index,
	short victim_index,
	boolean headshot)
{
	byte *at = recording_begin(_record_kill, 4 + 1 + 1 + 1);

	if (!at)
		return;
	at = put_u32(at, (unsigned long)game_time_get());
	at = put_u8(at, (unsigned long)(killer_index & 0xFF));
	at = put_u8(at, (unsigned long)(victim_index & 0xFF));
	put_u8(at, headshot ? 1 : 0);
}

void network_recording_kill_seen(
	long killing_player_index,
	long dead_player_index)
{
	short dead;

	/* (a host's recording has its kills from the fair play checks) */
	if (!recording.file || !recording.client || dead_player_index == NONE)
		return;
	dead = (short)DATUM_INDEX_TO_ABSOLUTE_INDEX(dead_player_index);
	/* (no player's kill: the player's own death, as the viewer shows one) */
	network_recording_kill(killing_player_index != NONE ? (short)DATUM_INDEX_TO_ABSOLUTE_INDEX(killing_player_index) :
		dead, dead, FALSE);
}

void network_recording_event(
	long tick,
	short type,
	short player_index,
	short other_index,
	char const *const tags[3],
	int const values[4],
	unsigned long bits,
	float const position[3],
	float const other_position[3])
{
	unsigned long numbers[3];
	short index;
	byte *at;

	if (!recording.file)
		return;
	/* (the tags first) */
	for (index = 0; index < 3; index++)
		numbers[index] = tags && tags[index] ? recording_tag_named(tags[index]) : RECORDING_NO_TAG;
	at = recording_begin(_record_event, 4 + 1 + 1 + 1 + 6 + 16 + 4 + 24);
	if (!at)
		return;
	at = put_u32(at, (unsigned long)tick);
	at = put_u8(at, (unsigned long)(byte)type);
	at = put_u8(at, player_index >= 0 && player_index < 255 ? (unsigned long)player_index : 255);
	at = put_u8(at, other_index >= 0 && other_index < 255 ? (unsigned long)other_index : 255);
	for (index = 0; index < 3; index++)
		at = put_u16(at, numbers[index]);
	for (index = 0; index < 4; index++)
		at = put_u32(at, values ? (unsigned long)values[index] : 0);
	at = put_u32(at, bits);
	for (index = 0; index < 3; index++)
		at = put_real(at, position ? position[index] : 0.0f);
	for (index = 0; index < 3; index++)
		at = put_real(at, other_position ? other_position[index] : 0.0f);
}

void network_recording_chat(
	byte kind,
	byte scope,
	short speaker_index,
	char const *name,
	int name_length,
	char const *text,
	int length)
{
	char speaker[64];
	char line[256];
	byte *at;

	if (!recording.file || !text || length <= 0)
		return;
	if (length > (int)sizeof(line) - 1)
		length = (int)sizeof(line) - 1;
	csmemcpy(line, text, (size_t)length);
	line[length] = 0;
	if (!name || name_length < 0)
		name_length = 0;
	if (name_length > (int)sizeof(speaker) - 1)
		name_length = (int)sizeof(speaker) - 1;
	if (name_length)
		csmemcpy(speaker, name, (size_t)name_length);
	speaker[name_length] = 0;
	at = recording_begin(_record_chat, 4 + 1 + 1 + 1 + text_size(speaker) + text_size(line));
	if (!at)
		return;
	at = put_u32(at, (unsigned long)game_time_get());
	at = put_u8(at, kind);
	at = put_u8(at, scope);
	at = put_u8(at, speaker_index >= 0 && speaker_index < 255 ? (unsigned long)speaker_index : 255);
	at = put_text(at, speaker);
	put_text(at, line);
}

void network_recording_chat_heard(
	byte kind,
	byte scope,
	short speaker_index,
	char const *name,
	int name_length,
	char const *text,
	int length)
{
	/* (a host's recording has the lines it sent on, route's) */
	if (recording.client)
		network_recording_chat(kind, scope, speaker_index, name, name_length, text, length);
}
