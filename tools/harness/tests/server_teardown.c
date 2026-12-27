/* Actual server disposal and menu callbacks; the network/transport are ordered
   recorders. No sockets, assets, user profile or wall-clock sleeps. */
#include "harness.h"
#include "config.inc"
#define NETWORK_SERVER_MANAGER_FILE "server"
#define _error_silent 0
#define csmemset memset
#define SET_FLAG(flags, bit, value) ((value) ? ((flags) |= FLAG(bit)) : ((flags) &= ~FLAG(bit)))
typedef unsigned short word;

struct network_connection { int unused; };
struct network_game_server
{
	short state;
	unsigned flags;
	struct network_connection *connection;
	unsigned long time_of_first_client_loading_completion;
	boolean sent_start_game_message;
};
struct network_game_client { int unused; };
struct network_message { int unused; };
struct widget_instance { int unused; };
struct event_record { int unused; };
static struct
{
	struct network_game_server *server;
	struct network_game_client *client;
	boolean quickstart_local, client_started;
} bss_004566dc;
static char network_game_server_cooperative_next_map[128];
static boolean network_game_server_memory_do_not_use_directly_in_use;
/* (ui_widget_port_host's: the new server is the PC menus' Create Game's) */
static boolean network_game_port_pc_menus_hosting;
/* (ChupathingyCE's: whether the game hosted is split screen's, its ports this computer's) */
static boolean network_game_hosting_local;
static struct network_message message;
static struct network_game_server *disposing;
static char order[64];
static int slept, messages, broadcasts, handled, closed, terminated, errors;
static int new_servers, clients_closed, joins_cleared, variants_cleared;
static short expected_message;
static boolean message_fails, send_fails, machines_fail, notified_before_dispose;

/* These legacy teardown cases have no pending MCC restart. */
static void mcc_ui_network_server_dispose(struct network_game_server *server) { (void)server; }

static void note(char event)
{
	size_t length = strlen(order);
	CHECK(length + 1 < sizeof(order), "event recorder overflow");
	order[length] = event; order[length + 1] = 0;
}
static void network_event(const char *text, ...) { }
static void error(int level, const char *text, ...) { errors++; }
static struct network_message *create_network_game_message(short kind, const void *packet, long size)
{
	CHECK(kind == expected_message && size == sizeof(long) && *(const long *)packet == 0,
		"graceful-exit packet changed or contained uninitialized data");
	messages++; note('M');
	return message_fails ? NULL : &message;
}
static boolean network_game_server_send_message_to_all_machines(struct network_game_server *server, struct network_message *packet)
{
	CHECK(server == disposing && packet == &message && !closed && !terminated, "exit notice sent after cleanup");
	broadcasts++; note('B'); return !send_fails;
}
static boolean network_game_server_handle_client_machines(struct network_game_server *server)
{
	CHECK(server == disposing && !server->time_of_first_client_loading_completion && !server->sent_start_game_message &&
		!TEST_FLAG(server->flags, _network_game_server_game_open_bit), "teardown could start another game or accept clients");
	CHECK(!network_game_server_cooperative_next_map[0], "next co-op map survived teardown");
	handled++; note('H'); return !machines_fail;
}
static void network_connection_delete(struct network_connection *connection)
{
	CHECK(connection == disposing->connection && handled == !notified_before_dispose && !terminated,
		"socket cleanup order changed");
	CHECK(!disposing->time_of_first_client_loading_completion && !disposing->sent_start_game_message &&
		!TEST_FLAG(disposing->flags, _network_game_server_game_open_bit), "server left open during deletion");
	closed++; note('C');
}
static void SleepEx(unsigned long milliseconds, boolean alertable)
{
	CHECK(closed == 1 && !terminated && !alertable, "legacy wait moved before connection cleanup");
	slept += milliseconds; note('S');
}
static short transport_server_terminate(void)
{
	CHECK(closed == 1 && slept == EXPECTED_SLEEP, "transport terminated before cleanup/required legacy grace");
	terminated++; note('T'); return 0;
}
/* (the fork's map torrents: the hosted map no longer seeded; nothing of the
teardown's order) */
static void map_torrents_playing(const char *level_name, unsigned long version, int hosting) { }
/* (network_damage.c: the host's damage tables, let go with the server) */
static void network_damage_host_tables_free(void) { }
/* (the fork's Delta compatibility: hosting's hold on the network number
announced ends with the server; nothing of the teardown's order) */
static void delta_legacy_hold(int hold)
{
	CHECK(!hold, "teardown held the announced network number instead of releasing it");
}
static void p2p_set_game_player_counts(int count, int maximum)
{
	struct network_game_server empty = { 0 };
	CHECK(count == 0 && maximum == 0 && terminated == 1 &&
		!network_game_server_memory_do_not_use_directly_in_use && !memcmp(disposing, &empty, sizeof(empty)),
		"server state/counts not cleared after transport cleanup");
	note('P');
}
static void network_game_client_dispose(struct network_game_client *client)
{
	CHECK(client == bss_004566dc.client && !messages && !handled, "local client disposal order changed");
	clients_closed++; note('L');
}
static void player_ui_clear_multiplayer_joins(void) { joins_cleared++; note('J'); }
static void player_ui_clear_multiplayer_variant(void) { variants_cleared++; note('V'); }
static boolean expect_campaign;
static boolean network_game_start_new_server(struct widget_instance *widget, struct event_record *event, boolean *deleted, boolean campaign_chooser)
{
	CHECK(campaign_chooser == expect_campaign, "host lost campaign chooser selection");
	CHECK(!bss_004566dc.client && !bss_004566dc.server, "new host started before old host/client disposed");
	CHECK(network_game_port_pc_menus_hosting, "Create Game's new server not marked as the PC menus' hosting");
	new_servers++; note('N'); return TRUE;
}

static int checkpoint_resets;
static void network_coop_continue_request(boolean enabled)
{
	CHECK(!enabled, "teardown armed a future lobby's checkpoint");
	checkpoint_resets++;
}

#include "under_test.inc"

int main(int argc, char **argv)
{
	const char *case_name = argc > 1 ? argv[1] : "";
	struct network_connection connection = { 0 };
	struct network_game_client client = { 0 };
	struct network_game_server host = { _network_game_server_state_pregame,
		FLAG(_network_game_server_game_open_bit) | FLAG(_network_game_server_game_valid_bit), &connection, 123, TRUE };
	boolean deleted = FALSE;
	disposing = &host;
	bss_004566dc.server = &host; bss_004566dc.client = &client;
	bss_004566dc.quickstart_local = bss_004566dc.client_started = TRUE;
	network_game_hosting_local = TRUE;
	network_game_server_memory_do_not_use_directly_in_use = TRUE;
	strcpy(network_game_server_cooperative_next_map, "next-level");
	expected_message = _message_server_graceful_game_exit_pregame;
	boolean back = !strcmp(case_name, "back"), reopen = !strcmp(case_name, "reopen");
	CASE("postgame") { host.state = _network_game_server_state_postgame; expected_message = _message_server_graceful_game_exit_postgame; }
	CASE("ingame") { host.state = _network_game_server_state_ingame; }
	CASE("message-failure") { message_fails = TRUE; }
	CASE("send-failure") { send_fails = TRUE; }
	CASE("machine-failure") { machines_fail = TRUE; }
	if (!strncmp(case_name, "quit-", 5))
	{
		if (strcmp(case_name, "quit-lobby"))
		{
			host.state = _network_game_server_state_postgame;
			expected_message = _message_server_graceful_game_exit_postgame;
		}
		message_fails = !strcmp(case_name, "quit-alloc-failure");
		send_fails = !strcmp(case_name, "quit-send-failure");
		notified_before_dispose = !message_fails && !send_fails;
		CHECK(network_game_server_graceful_shutdown(&host) == notified_before_dispose, "wrong quit result");
		CHECK(!strcmp(order, message_fails ? "M" : "MB"), "wrong first notice");
		/* Disposal must retry a failed notice, never a successful one. */
		messages = broadcasts = 0;
		order[0] = 0;
		message_fails = send_fails = FALSE;
	}
	CASE("no-server")
	{
		bss_004566dc.server = NULL;
		CHECK(ui_widget_port_host(NULL, NULL, &deleted, FALSE), "new host failed");
		CHECK(!slept && !closed && !handled && !terminated && clients_closed == 1 && new_servers == 1,
			"first host creation performed nonexistent server teardown");
		return 0;
	}
	if (back) CHECK(clear_multiplayer_player_joins(NULL, NULL, &deleted), "back callback failed");
	else if (reopen)
	{
		expect_campaign = TRUE;
		CHECK(ui_widget_port_host(NULL, NULL, &deleted, TRUE), "reopen callback failed");
	}
	else network_game_server_dispose(&host);
	CHECK(checkpoint_resets == (back || reopen), "old lobby retained a pending co-op checkpoint");
	CHECK(slept == EXPECTED_SLEEP && closed == 1 && handled == !notified_before_dispose && terminated == 1,
		"wrong sleep or incomplete teardown: %s", order);
	CHECK(errors == (machines_fail ? 1 : 0), "error handling changed");
	int expected_messages = !notified_before_dispose && strcmp(case_name, "ingame");
	CHECK(messages == expected_messages && broadcasts == (message_fails ? 0 : expected_messages), "graceful-exit notice lost");
	char expected[64] = "";
	if (back || reopen) strcat(expected, "L");
	if (expected_messages) strcat(expected, message_fails ? "M" : "MB");
	if (!notified_before_dispose) strcat(expected, "H");
	strcat(expected, EXPECTED_SLEEP ? "CSTP" : "CTP");
	if (back) strcat(expected, "JV");
	if (reopen) strcat(expected, "N");
	CHECK(!strcmp(order, expected), "cleanup sequence changed: %s != %s", order, expected);
	if (back || reopen)
		CHECK(!bss_004566dc.server && !bss_004566dc.client && !bss_004566dc.quickstart_local && !bss_004566dc.client_started &&
			clients_closed == 1 && new_servers == reopen && joins_cleared == back && variants_cleared == back &&
			!network_game_port_pc_menus_hosting && !network_game_hosting_local,
			"menu lifecycle state changed");
	return 0;
}
