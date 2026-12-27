"""Exercise the host's native pregame silence checks without sockets or a map."""

from harness import enum_with, function, read
from test_hud_button_style import run_c


def test_lobby_timeout(tmp_path):
    source = read("source/networking/network_server_manager.c")
    native = "\n".join(function(source, name) for name in (
        "network_game_server_client_machine_is_joined_to_game",
        "network_game_server_client_machine_is_local",
        "network_game_server_client_machine_heard",
        "network_game_server_client_machine_is_precached",
        "network_game_server_lobby_timeout_milliseconds",
        "network_game_server_client_machine_timed_out",
    ))
    run_c(tmp_path, r'''
#include <assert.h>
#include <limits.h>
#include <string.h>
typedef int boolean;
#define TRUE 1
#define FALSE 0
#define TEST_FLAG(f,b) (((f) & (1U << (b))) != 0)
#define SET_FLAG(f,b,on) ((f) = (on) ? (f) | (1U << (b)) : (f) & ~(1U << (b)))
#define match_assert(file,line,condition) assert(condition)
#define csstrcmp strcmp
#define MILLISECONDS_PER_SECOND 1000UL
#define HALO_PORT_MAXIMUM_NETWORK_MACHINES 4
#define HALO_PORT_MAXIMUM_NETWORK_PLAYERS 4
#define HALO_PORT_MAXIMUM_NETWORK_MESSAGE_SIZE 1024
#define MAXIMUM_LOCAL_PLAYERS 4
''' + enum_with(source, "_network_client_machine_precached_bit,") +
        enum_with(source, "NUMBER_OF_NETWORK_GAME_SERVER_STATES") + r'''
struct network_game_server { int state, sent_start_game_message; };
struct network_game_server_client_machine { short machine_index; unsigned flags; unsigned long last_heard_time; };
struct network_game_client { short machine_index; };
static struct network_game_client local = {0}, *local_client = &local;
#define global_network_game_client_get() local_client
#define network_game_client_get_machine_index(c) ((c)->machine_index)
#define main_get_multiplayer_map_name() "bloodgulch"
static unsigned long now, revision = ULONG_MAX;
static int reads, downloading = -1;
static long seconds = 30;
static int ready;
static void network_event(const char *text, int index) {
    assert(strstr(text, "selected map") && index == 1);
    ++ready;
}
static unsigned long system_milliseconds(void) { return now; }
static unsigned long config_changes(void) { return revision; }
static long config_integer(const char *key) {
    assert(!strcmp(key, "network.lobby_timeout"));
    reads++;
    return seconds;
}
#define map_share_machine_downloading(i) ((i) == downloading)
#define NETWORK_GAME_SERVER_MACHINE_DOWNLOADING(i) map_share_machine_downloading(i)
static boolean network_game_server_map_pending[MAXIMUM_NETWORK_MACHINE_COUNT];
static unsigned long network_game_server_client_machine_join_times[MAXIMUM_NETWORK_MACHINE_COUNT];
#define NETWORK_GAME_SERVER_PLAYERLESS_MACHINE_TIMEOUT 15000UL
#define network_client_timeout_milliseconds() NETWORK_GAME_SERVER_CLIENT_TIMEOUT
#define network_game_server_machine_has_players(s,i) TRUE
#define network_game_server_machine_has_waiting_players(s,i) FALSE
''' + native + r'''
#define expired() network_game_server_client_machine_timed_out(&server, &guest)
int main(void) {
    struct network_game_server server = { _network_game_server_state_pregame, FALSE };
    struct network_game_server_client_machine guest = {1, 0, 0};
    now = NETWORK_GAME_SERVER_JOIN_TIMEOUT + 1;
    assert(expired()); /* Original unauthenticated join limit. */
    SET_FLAG(guest.flags, _network_client_machine_validated_bit, TRUE);
    now = 90000;
    assert(!expired());
    network_game_server_client_machine_is_precached(&server, &guest, "ratrace");
    assert(!expired() && !reads && !ready);

    now = ULONG_MAX - 20000UL;
    network_game_server_client_machine_is_precached(&server, &guest, "bloodgulch");
    network_game_server_client_machine_heard(&server, &guest);
    network_game_server_client_machine_is_precached(&server, &guest, "bloodgulch");
    assert(ready == 1); /* Periodic ready messages produce one host log line. */
    now += 30000UL;
    assert(!expired()); /* The clock wrapped. Exactly at the limit is still valid. */
    now++;
    assert(expired() && reads == 1);
    network_game_server_client_machine_heard(&server, &guest);
    assert(!expired());
    now += 30001;
    downloading = guest.machine_index;
    assert(!expired());
    downloading = 2; /* A different guest's transfer cannot protect this one. */
    assert(expired());
    local.machine_index = guest.machine_index;
    assert(!expired());
    local_client = NULL; /* A dedicated host has no local machine. */
    assert(expired() && reads == 1);
    server.sent_start_game_message = TRUE;
    assert(!expired());
    server.sent_start_game_message = FALSE;
    server.state = _network_game_server_state_postgame;
    assert(!expired());
    server.state = _network_game_server_state_pregame;

    seconds = 0;
    revision++;
    assert(!expired() && reads == 2);
    seconds = -1;
    revision++;
    assert(!expired());
    seconds = 60;
    revision++;
    assert(!expired());
    now += 30000;
    assert(expired());
    seconds = 9999999;
    revision++;
    now = guest.last_heard_time + 3600000UL;
    assert(!expired());
    now++;
    assert(expired());

    server.state = _network_game_server_state_ingame;
    seconds = 0;
    revision++;
    network_game_server_client_machine_heard(&server, &guest);
    now += NETWORK_GAME_SERVER_CLIENT_TIMEOUT + 1;
    assert(!expired()); /* In-progress join still loading. */
    SET_FLAG(guest.flags, _network_client_machine_level_loaded_bit, TRUE);
    assert(expired()); /* The in-game timeout is independent. */
    return 0;
}
''')


def test_lobby_timeout_dispatch_and_setting():
    source = read("source/networking/network_server_manager.c")
    idle = function(source, "network_game_server_handle_client_machines")
    assert idle.index("network_game_server_client_machine_heard(") < idle.index(
        "network_game_server_client_machine_timed_out(")
    rows = read("port/linux/src/settings_rows.c")
    assert '_in_network, "LOBBY TIMEOUT", "network.lobby_timeout", _kind_choices' in rows
    assert 'lobby_timeout_choices[] = { "0", "15", "30", "60", "120", "300", "600", NULL }' in rows
