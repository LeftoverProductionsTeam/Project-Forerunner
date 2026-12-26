/* OpenCE 5ed6e7088d lobby_network.c, adapted for the eight-choice CE vote.
   The actual director's name selector, family decoder and vote handlers
   share only a reliable in-memory connection. */
#include "harness.h"
#ifndef _WIN32
#include <strings.h>
#define _stricmp strcasecmp
#define _strnicmp strncasecmp
#endif
typedef unsigned short word, message_header;
#include "../../../port/linux/include/halo_map_families.h"
#include "../../../port/linux/src/server_rotation.h"
#include "../../../port/linux/game/network_map_vote.h"
#define HALO_PORT_MAXIMUM_NETWORK_MACHINES 4
#define NUMBEROF(a) (sizeof(a) / sizeof((a)[0]))
#define PIN(n, a, b) ((n) < (a) ? (a) : (n) > (b) ? (b) : (n))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define csmemset memset
#define csmemcpy memcpy
#define csmemcmp memcmp
#define game_in_progress() FALSE
#define game_time_get() 0
#define build_message_header(h, size, type, flags) (*(h) = (size))
struct network_game_server { int placeholder; };
struct network_game { struct { int machine_index, valid; } players[4]; };
static struct network_game_server mock_server;
static struct network_game roster = { { {1,1}, {1,1}, {2,0}, {3,0} } };
#define network_player_is_valid(player) ((player)->valid)
#define global_network_game_server_get() (host ? &mock_server : NULL)
#define network_game_server_get_game(s) (&roster)
static boolean fail_send;

static boolean host;
static unsigned long now = 100;
static word down[640], up[8];
static unsigned long system_milliseconds(void) { return now; }

static short network_distributed_server_machines(long *machines, short capacity)
{
	CHECK(capacity >= 3, "missing slots");
	machines[0] = 0; /* dedicated console */
	machines[1] = 1; /* two players, one machine */
	machines[2] = 2; /* no profile yet */
	return 3;
}

static boolean network_distributed_server_send_to_machine_reliably(long machine, void *data, word size)
{
	CHECK(host && (machine == 1 || (machine == 2 && roster.players[2].valid)) && size == 500,
		"invalid recipient %ld or status size %u", machine, size);
	memcpy(down, data, size);
	return TRUE;
}

static boolean network_distributed_client_send_reliably(void *data, word size)
{
	CHECK(!host && size == 16, "legacy choice changed: %u", size);
	if (fail_send)
		return FALSE;
	memcpy(up, data, size);
	return TRUE;
}

#include "under_test.inc"

static char names[8][NETWORK_MAP_VOTE_MAP_SIZE];
static char const games[8][NETWORK_MAP_VOTE_GAMETYPE_SIZE] = { "slayer", "ctf" };

static void row(int i, int kind, char const *level, char const *leaf)
{
	struct server_entry entry = {0};
	entry.map_kind = kind;
	strcpy(entry.level, level);
	strcpy(entry.map_name, leaf);
	snprintf(names[i], sizeof(names[i]), "%s", server_map_vote_name(&entry));
	CHECK(!strcmp(entry.map_name, leaf) && !strcmp(entry.level, level), "changed the rotation");
}

static void start(short count)
{
	host = TRUE;
	network_map_vote_begin(names, games, count, 20);
	host = FALSE;
}

int main(int argc, char **argv)
{
	char const *case_name = argc > 1 ? argv[1] : "";
	struct network_map_vote_status status;

	row(0, _server_map_name, "levels\\test\\bloodgulch\\bloodgulch", "bloodgulch");
	row(1, _server_map_custom, "bloodgulch@ce", "bloodgulch");
	CASE("families")
	{
		static char const *const expected[] = {
			"bloodgulch", "bloodgulch@ce", "mcc_maps\\123\\bloodgulch", "mcc_maps\\456\\bloodgulch",
			"crater@ce", "beaverc_1@md", "bloodgulch@pc", "bloodgulch@cex"
		};
		row(2, _server_map_mcc, expected[2], "bloodgulch");
		row(3, _server_map_mcc, expected[3], "bloodgulch");
		strcpy(names[4], "custom_maps\\crater");
		strcpy(names[5], "maps_md\\beaverc_1.md");
		strcpy(names[6], "maps_pc\\bloodgulch.pc");
		strcpy(names[7], "maps_cex\\bloodgulch.cex");
		start(8);
		network_map_vote_handle_message(NONE, down, 500, TRUE);
		CHECK(network_map_vote_status_get(&status) && status.count == 8, "missing choices");
		for (int i = 0; i < 8; ++i)
			CHECK(!strcmp(status.map_names[i], expected[i]), "row %d: %s", i, status.map_names[i]);
		CHECK(!strcmp(status.gametypes[1], "ctf") && network_map_vote_choose(7), "eighth choice");
		host = TRUE;
		network_map_vote_handle_message(1, up, 16, TRUE);
		CHECK(network_map_vote_host_update() == 7 && network_map_vote_votes(7) == 1, "wrong winner");
		host = FALSE;
		network_map_vote_handle_message(NONE, down, 500, TRUE);
		CHECK(network_map_vote_status_get(&status) && status.winner == 7, "missing winner");
	}
	CASE("bounds")
	{
		row(0, _server_map_mcc, "mcc_maps\\0123456789\\abcdefghijk", "abcdefghijk");
		row(1, _server_map_mcc, "mcc_maps\\0123456789\\abcdefghijkl", "abcdefghijkl");
		row(2, _server_map_custom, "abcdefghijklmnopqrstuvwxyz12@ce", "abcdefghijklmnopqrstuvwxyz12");
		row(3, _server_map_custom, "abcdefghijklmnopqrstuvwxyz123@ce", "abcdefghijklmnopqrstuvwxyz123");
		row(4, _server_map_mcc, "mcc_maps\\over\x80\\arena", "arena");
		row(5, _server_map_path, "levels\\a10\\a10", "a10");
		start(6);
		network_map_vote_handle_message(NONE, down, 500, TRUE);
		CHECK(network_map_vote_status_get(&status), "missing status");
		CHECK(!strcmp(status.map_names[0], "mcc_maps\\0123456789\\abcdefghijk"), "31-byte MCC path");
		CHECK(!strcmp(status.map_names[1], "abcdefghijkl"), "partial MCC path");
		CHECK(!strcmp(status.map_names[2], "abcdefghijklmnopqrstuvwxyz12@ce"), "31-byte CE name");
		CHECK(!strcmp(status.map_names[3], "abcdefghijklmnopqrstuvwxyz123"), "partial suffix");
		CHECK(!strcmp(status.map_names[4], "arena") && !strcmp(status.map_names[5], "a10"), "legacy names");
	}
	CASE("packets")
	{
		struct distributed_message_header header;
		start(2);
		network_map_vote_handle_message(1, down, 500, TRUE);
		network_map_vote_handle_message(NONE, down, 500, FALSE);
		network_map_vote_handle_message(NONE, down, 499, TRUE);
		network_map_vote_handle_message(NONE, down, 501, TRUE);
		network_map_vote_handle_message(NONE, down, 1268, TRUE);
		CHECK(!network_map_vote_status_get(&status), "accepted foreign, unreliable or unnegotiated ballot");
		memcpy(&header, down, sizeof(header));
		header.count = 2;
		memcpy(down, &header, sizeof(header));
		network_map_vote_handle_message(NONE, down, 500, TRUE);
		CHECK(!network_map_vote_status_get(&status), "accepted multiple records");
		start(2);
		network_map_vote_handle_message(NONE, down, 500, TRUE);
		CHECK(network_map_vote_status_get(&status), "lost valid vote");
		short round = status.round;
		start(2);
		memset((byte *)down + sizeof(header) + 8, 'x', NETWORK_MAP_VOTE_MAP_SIZE);
		network_map_vote_handle_message(NONE, down, 500, TRUE);
		CHECK(network_map_vote_status_get(&status) && status.round == round, "unterminated map replaced vote");
	}
	CASE("roster")
	{
		roster.players[2].valid = 1;
		start(2);
		network_map_vote_handle_message(NONE, down, 500, TRUE);
		fail_send = TRUE;
		CHECK(!network_map_vote_choose(1) && network_map_vote_status_get(&status) && status.chosen == NONE,
			"failed send should leave the selection unchanged");
		fail_send = FALSE;
		CHECK(network_map_vote_choose(1), "retry failed");
		host = TRUE;
		network_map_vote_handle_message(1, up, 16, TRUE);
		CHECK(network_map_vote_host_update() == NONE && network_map_vote_votes(1) == 1,
			"split-screen counted twice or live peer skipped");
		roster.players[2].valid = 0;
		CHECK(network_map_vote_host_update() == 1 && network_map_vote_votes(1) == 1,
			"empty connection delayed ballot");
	}
	CASE("deadline")
	{
		start(2);
		network_map_vote_handle_message(NONE, down, 500, TRUE);
		CHECK(network_map_vote_choose(1), "could not choose");
		host = TRUE;
		now += 20000;
		network_map_vote_handle_message(1, up, 16, TRUE);
		network_map_vote_host_update();
		CHECK(!network_map_vote_votes(1), "late choice counted");
	}
	return 0;
}
