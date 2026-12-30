/* A machine that joined the last game in progress, then a new lobby (#1049):
   the host's own code for the late join (network_game_server_start_late_joiner,
   network_game_server_late_joiner_loaded), the switch back to the pregame
   (network_game_server_reset_to_pregame), the machines' precache reports
   and the pregame load timeout (network_game_server_pregame_load_timeout,
   which network_game_server_idle_pregame_tasks calls each frame of the
   countdown). The late joiner's state is the others' once the lobby opens; a
   machine that never says it has the map loaded holds the start no longer
   than network.pregame_load_timeout seconds past the countdown, and is
   dropped; one that says so starts with the others. The connection and the
   messages are fakes that record what was sent. */
#include <stdarg.h>
#include <wchar.h>
#include "harness.h"
#include "config.inc"

#define MILLISECONDS_PER_SECOND 1000
#define TICKS_PER_SECOND 30
#define MAXIMUM_LOCAL_PLAYERS 4
#define MAXIMUM_NUMBER_OF_LOCAL_PLAYERS 4
#define HALO_PORT_MAXIMUM_NETWORK_MACHINES 8
#define HALO_PORT_MAXIMUM_NETWORK_PLAYERS 16
#define HALO_PORT_MAXIMUM_NETWORK_MESSAGE_SIZE 0x1000
#define NUMBEROF(array) ((long)(sizeof(array) / sizeof((array)[0])))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define SET_FLAG(flags, bit, value) ((value) ? ((flags) |= FLAG(bit)) : ((flags) &= ~FLAG(bit)))
#define csmemset memset
#define csmemcpy memcpy
#define csstrcmp strcmp
#define csstrncpy strncpy
#define ustrncpy wcsncpy
#define match_vassert(file, line, condition, text) ((void)0)
#define _error_silent 0

#include "enums.inc"

typedef unsigned short word;
struct network_connection { boolean active; int switches_sent; int begins_sent; };
struct network_player
{
	short machine_index, controller_index, team_index;
	char player_list_index;
	boolean valid;
};
struct network_machine { short machine_index; };
struct universal_variant { boolean teams; };
struct game_variant { int game_engine_index; struct universal_variant universal_variant; wchar_t human_readable_game_description[32]; };
struct game_variant_options { short friendly_fire; };
struct network_game
{
	struct network_player players[HALO_PORT_MAXIMUM_NETWORK_PLAYERS];
	struct network_machine machines[HALO_PORT_MAXIMUM_NETWORK_MACHINES];
	struct game_variant variant;
	struct game_variant_options variant_options;
	struct { char name[32]; long version; } map;
	short maximum_teams, minimum_players, maximum_players, difficulty, cooperative_flags;
	long number_of_games_played;
};
struct countdown_timer { long time_remaining; unsigned long last_update_time; };
struct countdown_state
{
	boolean active, paused, adjusted_time_this_tick;
	struct countdown_timer timer;
	long last_countdown_message_time;
};
struct network_game_server_client_machine
{
	short machine_index;
	unsigned long flags;
	struct network_connection *connection;
	unsigned long last_heard_time;
	long last_received_update_sequence_number;
};
struct network_game_server
{
	short state;
	struct network_game game;
	struct network_game_server_client_machine client_machines[HALO_PORT_MAXIMUM_NETWORK_MACHINES];
	struct countdown_state countdown_state;
	long next_update_number;
	unsigned long time_of_first_client_loading_completion;
	boolean sent_start_game_message, queued_player_valid;
	short waiting_player_count;
	struct network_player waiting_players[MAXIMUM_NETWORK_PLAYER_COUNT];
};
struct network_message { word header; short type; };

#include "structures.inc"

/* ---------- the fake world */

static unsigned long now_milliseconds = 5000;
static long timeout_setting = 90;
static unsigned long settings_changes = 1;
static char server_map[64] = "putput";
static struct network_message last_message;
static long completion = -1, switch_completion = -1;
static int game_over_broadcasts;
static int budget_resets[HALO_PORT_MAXIMUM_NETWORK_MACHINES];
static int dropped[HALO_PORT_MAXIMUM_NETWORK_MACHINES];
static char drop_line[256];
static short local_machine_index = 0;
static int join_wait, expected_players;
static boolean waiting_settings;
static int settings_attempts, reject_settings, reject_begin;
static int delta_peer_game_machine_local_players(int machine)
{
	return machine == 3 ? expected_players : 0;
}

static unsigned long system_milliseconds(void) { return now_milliseconds; }
static long config_integer(const char *name)
{
	if (!strcmp(name, "network.pregame_load_timeout"))
		return timeout_setting;
	if (!strcmp(name, "network.late_join_wait"))
		return join_wait;
	CHECK(0, "an unknown setting was read: %s", name);
	return 0;
}
static unsigned long config_changes(void) { return settings_changes; }
static long game_time_get(void) { return 19900; }
static char *main_get_multiplayer_map_name(void) { return server_map; }
static boolean network_player_is_valid(struct network_player *player) { return player->valid; }
static void network_event(const char *format, ...)
{
	char text[256];
	va_list arguments;

	va_start(arguments, format);
	vsnprintf(text, sizeof(text), format, arguments);
	va_end(arguments);
	if (strstr(text, "pregame_load_timeout"))
		snprintf(drop_line, sizeof(drop_line), "%s", text);
}
static void error(int level, const char *format, ...) { (void)level; (void)format; }
static int tagged_wins;
static void *create_network_game_message(short type, void *data, long size)
{
	if (type == _message_server_game_over)
	{
		CHECK(size == sizeof(struct message_server_game_over), "wrong completion message size");
		completion = ((struct message_server_game_over *)data)->campaign_completion;
	}
	if (type == _message_server_switch_to_pregame)
		switch_completion = ((struct message_server_switch_to_pregame *)data)->campaign_completion;
	last_message.type = type;
	return &last_message;
}
static void *create_network_game_message_with_tail_bytes(short type, void *data, long size, const void *tail, short length)
{
	CHECK(type == _message_server_game_over && length == 6 && !memcmp(tail, "FR\0\0\0\2", 6), "wrong campaign round");
	tagged_wins++;
	return create_network_game_message(type, data, size);
}
static boolean network_connection_active(struct network_connection *connection)
{
	return connection && connection->active;
}
static boolean network_game_server_send_message_to_client_machine(struct network_game_server *server,
	struct network_game_server_client_machine *machine, void *message)
{
	short type = ((struct network_message *)message)->type;

	(void)server;
	if (!network_connection_active(machine->connection))
		return FALSE;
	if (type == _message_server_switch_to_pregame)
		machine->connection->switches_sent++;
	if (type == _message_server_begin_game)
	{
		if (reject_begin)
			return FALSE;
		machine->connection->begins_sent++;
	}
	return TRUE;
}
static boolean network_game_server_send_message_to_all_machines(struct network_game_server *server, void *message)
{
	if (((struct network_message *)message)->type == _message_server_game_over)
	{
		CHECK(server->state == _network_game_server_state_postgame, "wrong game over order");
		game_over_broadcasts++;
	}
	return TRUE;
}
static boolean network_game_server_send_game_settings_to_client_machine(struct network_game_server *server,
	struct network_game_server_client_machine *machine, void const *game, long size)
{
	(void)server;
	(void)machine;
	(void)game;
	(void)size;
	settings_attempts++;
	return !reject_settings;
}
boolean network_game_server_send_game_settings_to_all_machines(struct network_game_server *, void const *, long);
static unsigned long network_game_settings_update_time;
static boolean network_game_settings_update_pending;
static int sends[HALO_PORT_MAXIMUM_NETWORK_MACHINES], fail_slot = -1, queue_change;
static boolean send_record(int slot)
{
	sends[slot]++;
	if (queue_change) network_game_settings_update_pending = TRUE;
	return slot != fail_slot;
}
#define network_game_server_send_settings_pieces(s,m,w,n,z,o) send_record((m)->machine_index)
#define network_game_server_settings_layout(s,m,o) sizeof(struct network_game)
#define network_game_server_settings_refused(s,m,z) FALSE
#define network_game_server_machine_is_loading_late(s,m) FALSE
#define network_game_server_wire_game(g,n) (g)
#define mcc_identity_host_settings(g,n,m) (g)
#define mcc_identity_host_ready(n) TRUE
#define NETWORK_GAME_SETTINGS_UPDATE_INTERVAL 250
static boolean network_game_server_settings_waiting(struct network_game_server *server,
	struct network_game_server_client_machine *machine)
{
	(void)server;
	(void)machine;
	return waiting_settings;
}
static boolean network_game_server_client_machine_is_local(struct network_game_server *server,
	struct network_game_server_client_machine *machine)
{
	(void)server;
	return machine->machine_index == local_machine_index;
}
static boolean network_game_server_player_among(struct network_player const *player, struct network_player *players,
	long count)
{
	(void)player;
	(void)players;
	(void)count;
	return TRUE;
}
static void network_game_server_tell_late_joiner_of_quitters(struct network_game_server *server,
	struct network_game_server_client_machine *machine, struct network_player *started, long count)
{
	(void)server;
	(void)machine;
	(void)started;
	(void)count;
}
static void network_game_reset_for_next_round(struct network_game *game, boolean client)
{
	(void)game;
	(void)client;
}
static int playlist_calls, missing_playlist, opened;
static void network_game_server_open_game(struct network_game_server *game_server)
{
	(void)game_server;
	opened++;
}
static boolean network_game_server_setup_game_from_playlist(struct network_game_server *server)
{
	playlist_calls++;
	if (missing_playlist) return FALSE;
	server->game.maximum_players = 128;
	server->game.minimum_players = 2;
	server->game.variant_options.friendly_fire = 1;
	strcpy(server->game.map.name, "putput");
	return TRUE;
}
static void map_share_level_name_choose(char *name, size_t size) { (void)name; (void)size; }
static long cache_files_map_version(char const *name) { return strcmp(name, "a30") == 0 ? 7 : 0; }
static void main_set_multiplayer_map_name(char const *name) { (void)name; }
static boolean network_game_server_handle_client_machines(struct network_game_server *server)
{
	(void)server;
	return TRUE;
}
static void network_distributed_lobby_budget_reset(long machine_index)
{
	if (machine_index >= 0 && machine_index < HALO_PORT_MAXIMUM_NETWORK_MACHINES)
		budget_resets[machine_index]++;
}

/* a machine dropped as a timed-out one is: out of the game with its players */
static boolean network_game_server_drop_client_machine(struct network_game_server *server,
	struct network_game_server_client_machine *machine)
{
	long index;

	CHECK(machine->machine_index >= 0, "a machine with no index was dropped");
	dropped[machine->machine_index]++;
	for (index = 0; index < HALO_PORT_MAXIMUM_NETWORK_PLAYERS; index++)
	{
		if (server->game.players[index].machine_index == machine->machine_index)
			server->game.players[index].valid = FALSE;
	}
	machine->machine_index = NONE;
	machine->flags = 0;
	machine->connection = NULL;
	return TRUE;
}

/* (port, this fork: the machines still downloading the map, whose players
are held out of the game until it is done (map sharing: none here), and a
dedicated server's own machine (not this host)) */
static boolean network_game_server_map_pending[HALO_PORT_MAXIMUM_NETWORK_MACHINES];
static int held_players_restored;
static void network_game_server_restore_held_players(struct network_game_server *server)
{
	(void)server;
	held_players_restored++;
}
static boolean halo_server_mode(void) { return FALSE; }
static short checking = NONE, downloading = NONE;
static int mcc_admission_host_needs_map(long index) { return index == checking; }
static boolean map_share_machine_needs_map(short machine_index)
{
	return machine_index == downloading || mcc_admission_host_needs_map(machine_index);
}

static struct network_game_server server;
static struct network_game_server *global_network_game_server_get(void) { return &server; }
/* Capture what the lobby publishes, before a later round can correct it. */
#define csmemcmp memcmp
static struct game_variant selected;
static struct game_variant_options selected_options;
static int publications, published_teams, published_fire;
static boolean player_ui_game_variant_specified(struct game_variant *variant)
{
	*variant = selected;
	return TRUE;
}
static struct game_variant_options const *player_ui_get_game_variant_options(void)
{
	return &selected_options;
}
static void game_variant_options_default(struct game_variant const *variant, struct game_variant_options *options)
{
	(void)variant;
	memset(options, 0, sizeof(*options));
}
static boolean network_game_server_send_game_data_pregame(struct network_game_server *host)
{
	publications++;
	published_teams = host->game.maximum_teams;
	published_fire = host->game.variant_options.friendly_fire;
	return TRUE;
}
#define network_game_server_get_client_machine_at_index(s,i) (&(s)->client_machines[i])
#define network_game_server_get_client_connection(m) ((m)->connection)
#define network_game_server_get_game(s) (&(s)->game)
#define network_game_server_settings_size(s,m) (!waiting_settings)
#define HALO_GAME_BROWSER 1
#include "under_test.inc"

/* ---------- the session */

static struct network_connection connections[HALO_PORT_MAXIMUM_NETWORK_MACHINES];

static void add_machine(short index, boolean with_player)
{
	struct network_game_server_client_machine *machine = &server.client_machines[index];

	machine->machine_index = index;
	machine->flags = FLAG(_network_client_machine_connected_bit) | FLAG(_network_client_machine_validated_bit);
	connections[index].active = TRUE;
	machine->connection = &connections[index];
	if (with_player)
	{
		struct network_player *player = &server.game.players[index];

		player->valid = TRUE;
		player->machine_index = index;
		player->team_index = index & 1;
		player->player_list_index = (char)index;
	}
}

/* the game the machines played: #0 the host's own (no player, as a dedicated
server's), #1 and #2 there from the start, #3 joined it in progress */
static void play_a_game_with_a_late_joiner(boolean campaign, boolean restart)
{
	struct network_game_server_client_machine *late = &server.client_machines[3];

	memset(&server, 0, sizeof(server));
	for (short index = 0; index < HALO_PORT_MAXIMUM_NETWORK_MACHINES; index++)
		server.client_machines[index].machine_index = NONE;
	add_machine(0, FALSE);
	add_machine(1, TRUE);
	add_machine(2, TRUE);
	for (short index = 0; index <= 2; index++)
	{
		server.client_machines[index].flags |= FLAG(_network_client_machine_precached_bit) |
			FLAG(_network_client_machine_level_loaded_bit);
	}
	server.state = _network_game_server_state_ingame;
	add_machine(3, TRUE);
	network_game_server_start_late_joiner(&server, late);
	CHECK(connections[3].begins_sent == 1, "the late joiner was not started");
	CHECK(TEST_FLAG(late->flags, _network_client_machine_started_late_bit), "the late joiner was not marked started");
	now_milliseconds += 6000;
	network_game_server_late_joiner_loaded(&server, late);
	CHECK(TEST_FLAG(late->flags, _network_client_machine_level_loaded_bit), "the late joiner's load was refused");
	/* (a precache report it made before, of the map it joined) */
	late->flags |= FLAG(_network_client_machine_precached_bit);
	/* the game ends; its carnage report; the next game's lobby */
	now_milliseconds += 8 * 60 * 1000;
	strcpy(server.game.map.name, "a10");
	server.game.number_of_games_played = 2;
	server.game.minimum_players = 1;
	server.game.maximum_players = 6;
	server.game.difficulty = 3;
	server.game.cooperative_flags = 1;
	server.queued_player_valid = TRUE;
	server.waiting_player_count = 2;
	now_milliseconds += 20 * 1000;
	if (campaign)
	{
		network_game_server_port_cooperative_won(restart ? NULL : "a30", restart ? 0 : 0x46524303L);
		CHECK(tagged_wins == !restart && game_over_broadcasts == 1 && completion == (restart ? 0 : 0x46524303L), "wrong completion broadcast");
		for (int index = 1; index <= 3; index++)
			CHECK(connections[index].switches_sent == 1, "missing co-op lobby switch for machine %d", index);
	}
	else
	{
		server.state = _network_game_server_state_postgame;
		CHECK(network_game_server_reset_to_pregame(&server), "the server did not go back to the pregame");
	}
	CHECK(switch_completion == (campaign && !restart ? 0x43000203L : 0), "incorrect lobby recovery code");
	CHECK(server.state == _network_game_server_state_pregame, "the server is not in the pregame");
	CHECK(!server.queued_player_valid && !server.waiting_player_count,
		"the previous game's player requests survived the pregame reset");
}

/* each machine named says it has the map loaded, as its precache report does */
static void reports(int first, int last)
{
	for (int index = first; index <= last; index++)
	{
		if (server.client_machines[index].machine_index != NONE)
			network_game_server_client_machine_is_precached(&server, &server.client_machines[index], "putput");
	}
}

/* frames of the countdown's end (held) or before it, a second at a time; TRUE
once the game would start (network_game_server_idle_pregame_tasks) */
static boolean frames(int seconds, boolean held)
{
	for (int second = 0; second < seconds; second++)
	{
		now_milliseconds += 1000;
		network_game_server_pregame_load_timeout(&server, held);
		if (held && network_game_server_have_all_machines_have_precached(&server))
			return TRUE;
	}
	return FALSE;
}

int main(int argc, char **argv)
{
	const char *case_name = argc > 1 ? argv[1] : "";

	boolean restart = !strcmp(case_name, "coop-restart");
	boolean campaign = restart || !strcmp(case_name, "coop-round-rules") || !strcmp(case_name, "coop-no-playlist");

	CASE("isolated-settings-retry")
	{
		server.state = _network_game_server_state_pregame;
		add_machine(2, TRUE);
		add_machine(3, TRUE);
		network_game_server_settings_machines[2].connection = &connections[2];
		network_game_server_settings_machines[3].connection = &connections[3];
		fail_slot = 3;
		network_game_settings_update_pending = TRUE;
		now_milliseconds = 1000;
		CHECK(!network_game_server_flush_game_data_pregame(&server), "missed failed send");
		CHECK(network_game_server_settings_owed(&server), "lost guest retry");
		for (int tick = 1; tick <= 4; tick++)
		{
			now_milliseconds += 250;
			network_game_server_settings_frame(&server);
			network_game_server_flush_game_data_pregame(&server);
		}
		CHECK(sends[2] == 1 && sends[3] == 1 && settings_attempts == 1,
			"one failed guest caused a full lobby retry");
		CHECK(!network_game_server_settings_owed(&server), "guest retry did not clear");
		queue_change = TRUE;
		fail_slot = -1;
		network_game_settings_update_pending = TRUE;
		CHECK(network_game_server_flush_game_data_pregame(&server), "new update failed");
		CHECK(network_game_settings_update_pending, "lost change queued during send");
		queue_change = FALSE;
		now_milliseconds += 250;
		CHECK(network_game_server_flush_game_data_pregame(&server), "queued update failed");
		CHECK(sends[2] == 3 && sends[3] == 3 && !network_game_settings_update_pending,
			"changed settings did not reach both guests");
		return 0;
	}
	CASE("settings-recovery")
	{
		struct network_game_server_settings_machine *pending = &network_game_server_settings_machines[3];
		server.state = _network_game_server_state_pregame;
		add_machine(3, TRUE);
		pending->connection = &connections[3];
		pending->owed = TRUE;
		waiting_settings = TRUE;
		network_game_server_settings_frame(&server);
		CHECK(!settings_attempts && network_game_server_settings_owed(&server), "sent before negotiation");
		waiting_settings = FALSE;
		reject_settings = TRUE;
		now_milliseconds = ~0UL - 200;
		network_game_server_settings_frame(&server);
		CHECK(settings_attempts == 1 && network_game_server_settings_owed(&server), "discarded failed settings");
		now_milliseconds += 999;
		network_game_server_settings_frame(&server);
		CHECK(settings_attempts == 1, "retried settings every frame");
		reject_settings = FALSE;
		now_milliseconds++;
		network_game_server_settings_frame(&server);
		CHECK(settings_attempts == 2 && !network_game_server_settings_owed(&server), "settings did not recover");
		add_machine(4, TRUE);
		network_game_server_settings_machines[4].connection = &connections[4];
		network_game_server_settings_sent(4, FALSE);
		network_game_server_settings_sent(3, TRUE);
		CHECK(network_game_server_settings_owed(&server), "one send released another guest's hold");
		network_game_server_settings_sent(4, TRUE);
		CHECK(!network_game_server_settings_owed(&server), "new broadcast left a stale hold");
		pending->refused = TRUE;
		CHECK(network_game_server_settings_owed(&server), "refused version bypassed countdown hold");
		pending->refused = FALSE;
		pending->owed = TRUE;
		server.client_machines[3].connection = &connections[4];
		network_game_server_settings_frame(&server);
		CHECK(!pending->owed && settings_attempts == 2, "stale settings reached a reused slot");
		return 0;
	}
	CASE("join-send-recovery")
	{
		struct network_game_server_client_machine *late = &server.client_machines[3];
		server.state = _network_game_server_state_ingame;
		add_machine(3, TRUE);
		now_milliseconds = ~0UL - 400;
		reject_settings = TRUE;
		network_game_server_start_late_joiner(&server, late);
		CHECK(settings_attempts == 1 && !connections[3].begins_sent, "started without settings");
		reject_settings = FALSE;
		reject_begin = TRUE;
		now_milliseconds += 999;
		network_game_server_start_waiting_late_joiners(&server);
		CHECK(settings_attempts == 1, "retry every frame");
		now_milliseconds++;
		network_game_server_start_waiting_late_joiners(&server);
		CHECK(settings_attempts == 2 && !TEST_FLAG(late->flags, _network_client_machine_started_late_bit),
			"failed begin was lost or marked started");
		reject_begin = FALSE;
		waiting_settings = TRUE;
		now_milliseconds += 1000;
		network_game_server_start_waiting_late_joiners(&server);
		CHECK(settings_attempts == 2, "retry bypassed settings hold");
		waiting_settings = FALSE;
		network_game_server_start_waiting_late_joiners(&server);
		now_milliseconds += 1000;
		network_game_server_start_waiting_late_joiners(&server);
		CHECK(settings_attempts == 3 && connections[3].begins_sent == 1 &&
			TEST_FLAG(late->flags, _network_client_machine_started_late_bit), "failed to recover exactly once");
		add_machine(4, TRUE);
		reject_settings = TRUE;
		network_game_server_start_late_joiner(&server, &server.client_machines[4]);
		connections[4].active = FALSE;
		now_milliseconds += 1000;
		network_game_server_start_waiting_late_joiners(&server);
		CHECK(settings_attempts == 4 && !network_game_server_late_joiner_waiting[4],
			"disconnected guest kept retrying");
		return 0;
	}
	CASE("join-deadline")
	{
		server.state = _network_game_server_state_ingame;
		add_machine(3, TRUE);
		join_wait = 5;
		now_milliseconds = ~0UL - 2000;
		network_game_server_start_late_joiner(&server, &server.client_machines[3]);
		now_milliseconds += 4999;
		network_game_server_start_waiting_late_joiners(&server);
		CHECK(!connections[3].begins_sent, "legacy guest released before deadline");
		now_milliseconds++;
		server.waiting_player_count = 1;
		server.waiting_players[0].machine_index = 3;
		network_game_server_start_waiting_late_joiners(&server);
		CHECK(!connections[3].begins_sent, "queued player skipped");
		server.waiting_player_count = 0;
		network_game_server_start_waiting_late_joiners(&server);
		network_game_server_start_waiting_late_joiners(&server);
		CHECK(connections[3].begins_sent == 1, "legacy guest did not start once after clock wrap");
		return 0;
	}
	CASE("split-hint")
	{
		struct network_game_server_client_machine *late = &server.client_machines[3];
		server.state = _network_game_server_state_ingame;
		add_machine(3, TRUE);
		join_wait = 5;
		now_milliseconds = 0;
		expected_players = 0;
		network_game_server_start_late_joiner(&server, late);
		CHECK(!connections[3].begins_sent, "unknown count skipped legacy wait");
		expected_players = 5;
		CHECK(network_game_server_late_joiner_expects_players(&server, 3), "invalid count trusted");
		expected_players = 2;
		now_milliseconds += 100;
		network_game_server_start_late_joiner(&server, late);
		CHECK(!connections[3].begins_sent, "second controller still missing");
		server.game.players[4] = server.game.players[3];
		server.game.players[4].controller_index = 1;
		server.game.players[4].player_list_index = 4;
		waiting_settings = TRUE;
		network_game_server_start_late_joiner(&server, late);
		CHECK(!connections[3].begins_sent, "hint bypassed settings");
		waiting_settings = FALSE;
		network_game_server_start_waiting_late_joiners(&server);
		CHECK(connections[3].begins_sent == 1, "completed split-screen machine waited for timeout");
		return 0;
	}
	missing_playlist = !strcmp(case_name, "coop-no-playlist");
	play_a_game_with_a_late_joiner(campaign, restart);

	if (campaign)
	{
		CHECK(server.game.maximum_players == 6 && server.game.minimum_players == 1,
			"campaign inherited the playlist admission limits");
		CHECK(server.game.cooperative_flags == 1 && server.game.difficulty == 3,
			"campaign lost the host options");
		CHECK(!playlist_calls && opened == 1, "campaign did not reopen directly");
		CHECK(strcmp(server.game.map.name, restart ? "a10" : "a30") == 0 && server.game.map.version == (restart ? 0 : 7),
			"next campaign lobby did not select the next map");
		CHECK(server.game.variant_options.friendly_fire == 0,
			"the temporary playlist overwrote the host's co-op rule");
		CHECK(server.game.maximum_teams == 1 && !network_game_server_cooperative_next_map[0],
			"co-op lobby was not applied and consumed");
		return 0;
	}

	CASE("variant-switch")
	{
		struct game_variant other = { 0 };
		server.game.maximum_teams = 1;
		selected.universal_variant.teams = TRUE;
		selected_options.friendly_fire = 1;
		network_game_server_change_game_variant(&server, &selected);
		CHECK(publications == 1 && published_teams == 2 && published_fire == 1, "team lobby published stale rules");
		selected_options.friendly_fire = 2;
		network_game_server_change_game_variant(&server, &selected);
		CHECK(publications == 2 && published_teams == 2 && published_fire == 2, "options-only update lost");
		network_game_server_change_game_variant(&server, &other);
		CHECK(publications == 3 && published_teams == 1 && !published_fire, "FFA inherited the team lobby");
		return 0;
	}
	CASE("state-reset")
	{
		CHECK(playlist_calls == 1 && !strcmp(server.game.map.name, "putput"), "ordinary playlist bypassed");
		/* the late joiner's state is the others' */
		for (int index = 1; index <= 3; index++)
		{
			unsigned long flags = server.client_machines[index].flags;

			CHECK(!TEST_FLAG(flags, _network_client_machine_level_loaded_bit), "machine #%d still loaded", index);
			CHECK(!TEST_FLAG(flags, _network_client_machine_started_late_bit), "machine #%d still started late", index);
			CHECK(!TEST_FLAG(flags, _network_client_machine_precached_bit),
				"machine #%d's precache report of the last lobby still counts", index);
			CHECK(budget_resets[index] == 1, "machine #%d's lobby budget was not renewed", index);
			CHECK(connections[index].switches_sent == 1, "machine #%d was not switched to the pregame", index);
		}
		CHECK(!network_game_server_late_joiner_waiting[3] && !network_game_server_late_joiner_first_added[3],
			"the late join's wait is left over");
		CHECK(held_players_restored == 1, "players held for a map download were not put back (%d)",
			held_players_restored);
		return 0;
	}
	CASE("coop-chapter-check")
	{
		reports(1, 2);
		checking = 3;
		server.game.variant.game_engine_index = 0;
		CHECK(!frames(3, TRUE), "co-op started while a returning player checked the new chapter");
		checking = NONE;
		CHECK(!frames(1, TRUE), "validation alone was treated as a precache report");
		reports(3, 3);
		CHECK(frames(1, TRUE) && !dropped[3], "validated guest did not advance with the host");
		return 0;
	}
	CASE("ordinary-download")
	{
		reports(1, 2);
		downloading = 3;
		CHECK(frames(1, TRUE), "a real map download prevented the start");
		return 0;
	}
	CASE("late-joiner-reports")
	{
		reports(1, 2);
		CHECK(!frames(5, TRUE), "the game started before the late joiner said it had the map");
		reports(3, 3);
		CHECK(frames(1, TRUE), "the game did not start once every machine had the map");
		CHECK(!dropped[3] && !dropped[1] && !dropped[2], "a machine was dropped");
		return 0;
	}
	CASE("late-joiner-silent")
	{
		reports(1, 2);
		CHECK(!frames(timeout_setting - 1, TRUE), "the game started without the late joiner before the timeout");
		CHECK(!dropped[3], "the late joiner was dropped before the timeout");
		CHECK(frames(3, TRUE), "the lobby is still held after the timeout");
		CHECK(dropped[3] == 1, "the late joiner was not dropped");
		CHECK(!dropped[0] && !dropped[1] && !dropped[2], "a machine that had the map was dropped");
		CHECK(strstr(drop_line, "machine #3 ") != NULL, "the log does not name the machine: %s", drop_line);
		/* (an address in the log: digits, a dot, digits) */
		for (const char *at = drop_line; *at; at++)
			CHECK(!(at[0] >= '0' && at[0] <= '9' && at[1] == '.' && at[2] >= '0' && at[2] <= '9'),
				"the log has an address: %s", drop_line);
		return 0;
	}
	CASE("timeout-off")
	{
		timeout_setting = 0;
		settings_changes++;
		reports(1, 2);
		CHECK(!frames(3600, TRUE), "the game started without the late joiner");
		CHECK(!dropped[3], "the late joiner was dropped with the timeout off");
		return 0;
	}
	CASE("timeout-setting")
	{
		timeout_setting = 20;
		settings_changes++;
		reports(1, 2);
		CHECK(!frames(19, TRUE), "the game started before the timeout");
		CHECK(frames(3, TRUE) && dropped[3] == 1, "a 20-second timeout did not drop the machine");
		return 0;
	}
	CASE("countdown-not-over")
	{
		/* the wait counts only while the countdown is over: a pause starts it again */
		reports(1, 2);
		CHECK(!frames(80, TRUE), "the game started");
		CHECK(!frames(30, FALSE), "the game started while paused");
		CHECK(!frames(80, TRUE), "the game started");
		CHECK(!dropped[3], "the machine was dropped though the countdown was over for less than the timeout");
		return 0;
	}
	CASE("host-never-dropped")
	{
		/* a player's host with its own player, whose report is late too */
		server.game.players[0].valid = TRUE;
		server.game.players[0].machine_index = 0;
		reports(1, 3);
		CHECK(!frames(200, TRUE), "the game started without the host's own machine");
		CHECK(!dropped[0], "the host's own machine was dropped");
		return 0;
	}
	CHECK(0, "no such case: %s", case_name);
	return 0;
}
