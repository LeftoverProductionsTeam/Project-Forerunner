"""PC lobby guest admission, team ordering and selection across live changes."""
import shutil
import subprocess

import pytest
from harness import ROOT, function, read


@pytest.fixture(scope="module")
def guest_lobby(tmp_path_factory):
    tmp_path = tmp_path_factory.mktemp("guest_lobby")
    cc = shutil.which("clang") or shutil.which("cc")
    if not cc:
        pytest.skip("no C compiler")
    menu = read("port/linux/game/menu_functions.c")
    # Exercise the panel decision before the ordinary game description formatter.
    lobby = function(menu, "lobby_update").split("lobby_map_show(description, game->map.name);")[0]
    source = tmp_path / "guest_lobby.c"
    source.write_text(r"""
#include <assert.h>
#include <string.h>
#include <wchar.h>
typedef int boolean;
enum { FALSE, TRUE, _client_state_joining, _client_state_pregame, NONE = -1,
       LOBBY_TEXT_LENGTH = 512, HALO_PORT_MAXIMUM_NETWORK_PLAYERS = 128, LOBBY_ROWS = 11, MAXIMUM_ROWS = 11 };
struct widget_instance {
    const char *name;
    struct widget_instance *child, *next, *focused_child;
    struct {struct {struct widget_instance *extended_description; short selected_index;} list;} parameters;
    int visible;
};
struct network_player { int valid, team_index, machine_index, controller_index; };
struct network_game {
    struct {char name[32];} map;
    struct {struct {int teams;} universal_variant;} variant;
    struct network_player players[HALO_PORT_MAXIMUM_NETWORK_PLAYERS];
};
static struct network_game record;
static struct {short lobby_first;} multiplayer;
static struct network_player *lobby_players[HALO_PORT_MAXIMUM_NETWORK_PLAYERS];
static int hosting, phase, lobby_player_count, formatted, coop, scroll;
static struct {
    struct widget_instance *texts[LOBBY_ROWS];
    long machines[LOBBY_ROWS];
    short count;
    unsigned long updated_at;
} lobby_icons;
static wchar_t status[LOBBY_TEXT_LENGTH];
#define global_network_game_client_get() (&record)
#define global_network_game_server_get() hosting
#define network_game_client_get_game(c) (&record)
#define network_game_client_get_state(c,d) (*(d)=0,phase)
#define network_player_is_valid(p) ((p)->valid)
#define game_cooperative(game) coop
#define system_milliseconds() 90
#define MAX(a,b) ((a)>(b)?(a):(b))
#define MIN(a,b) ((a)<(b)?(a):(b))
#define PIN(x,lo,hi) MIN(MAX(x,lo),hi)
#define list_scrolls_at_end() scroll
#define rows_update(...) ((void)0)
#define lobby_rows_color(...) ((void)0)
#define lobby_join_help(...) ((void)0)
#define map_vote_lobby_check() ((void)0)
#define focus_off_hidden(...) ((void)0)
#define profile_name_show(...) ((void)0)
#define bots_local_lobby_allows_roster() 0
#define bots_wanted_count() 0
#define NUMBEROF(a) (sizeof(a)/sizeof((a)[0]))
#define usnprintf swprintf
static void text_set_length(struct widget_instance *w, const wchar_t *message, int capacity)
{
    assert(w && !strcmp(w->name, "lobby_game_data") && capacity == LOBBY_TEXT_LENGTH);
    wcscpy(status, message);
}
""" + "\n".join(function(menu, name) for name in (
        "descendant", "named", "visible_set", "focused_row", "focus_row", "list_scroll",
        "lobby_refresh_players", "lobby_guest_waiting")) + "\n" + lobby + r"""
    (void)text;
    formatted++;
}
static void roster(struct widget_instance *list)
{
    struct widget_instance rows[LOBBY_ROWS+1] = {0}, names[LOBBY_ROWS] = {0};
    struct network_player *p = record.players;
    list->child = rows;
    for (int i = 0; i < LOBBY_ROWS; i++) {
        rows[i].name = "list_item_0";
        rows[i].next = &rows[i+1];
        rows[i].child = &names[i];
        names[i].name = "list_item_text";
    }
    rows[LOBBY_ROWS].name = "lobby_button_bar";
    strcpy(record.map.name, "bloodgulch");
    phase = _client_state_pregame;
    record.variant.universal_variant.teams = TRUE;
    for (int i = 0; i < 128; i++) p[i] = (struct network_player){1, !(i % 2), i, 0};
    p[1].machine_index = 0; p[1].controller_index = 1; /* split-screen guest */
    focus_row(list, 0);
    lobby_update(list);
    assert(lobby_player_count == 128 && lobby_icons.count == LOBBY_ROWS);
    for (int i = 0; i < 64; i++) {
        assert(lobby_players[i] == &p[2*i+1] && lobby_players[64+i] == &p[2*i]);
        assert(!p[2*i+1].team_index && p[2*i].team_index);
    }
    assert(lobby_icons.texts[0] == &names[0] && lobby_icons.machines[0] == 0);
    p[1].team_index = 1;
    lobby_update(list);
    assert(multiplayer.lobby_first == 64 && focused_row(list) == 0);
    assert(lobby_players[64] == &p[1] && lobby_players[64]->controller_index == 1);
    p[3].valid = 0;
    lobby_update(list);
    assert(lobby_player_count == 127 && multiplayer.lobby_first == 63 && lobby_players[63] == &p[1]);
    scroll = TRUE;
    focus_row(list, LOBBY_ROWS-1);
    lobby_update(list);
    assert(multiplayer.lobby_first == 64 && focused_row(list) == LOBBY_ROWS-2);
    assert(lobby_icons.machines[0] == lobby_players[64]->machine_index);
    scroll = FALSE;
    focus_row(list, NONE);
    record.variant.universal_variant.teams = FALSE;
    lobby_update(list);
    assert(list->focused_child == &rows[LOBBY_ROWS] && lobby_players[1] == &p[1] && lobby_players[3] == &p[4]);
    record.variant.universal_variant.teams = coop = TRUE;
    lobby_update(list);
    assert(lobby_players[0] == &p[0] && lobby_players[3] == &p[4] && lobby_players[126] == &p[127]);
    multiplayer.lobby_first = 127 - LOBBY_ROWS;
    focus_row(list, LOBBY_ROWS-1);
    for (int i = 0; i < 127; i++) p[i].valid = i == 5;
    coop = FALSE;
    lobby_update(list);
    assert(!multiplayer.lobby_first && lobby_player_count == 2 && focused_row(list) == 1);
    assert(lobby_icons.count == 2 && lobby_icons.machines[1] == 127);
    p[127].valid = FALSE;
    lobby_update(list);
    assert(focused_row(list) == 0 && lobby_players[0] == &p[5]);
    phase = _client_state_joining;
    lobby_update(list);
    assert(!lobby_player_count && !lobby_icons.count && !multiplayer.lobby_first);
}
int main(int argc, char **argv)
{
    struct widget_instance list = {0}, description = {0}, panel = {0}, fields[5] = {0};
    const char *names[] = {"lobby_map_pic", "lobby_map_name", "replay_level_right_pic",
                           "replay_level_right_name", "lobby_game_data"};
    list.parameters.list.extended_description = &description;
    description.child = &panel;
    panel.name = "lobby_right_item";
    panel.child = fields;
    for (int i=0; i<5; ++i) {
        fields[i].name = names[i];
        fields[i].visible = TRUE;
        if (i) fields[i-1].next = &fields[i];
    }
    if (argc == 2 && !strcmp(argv[1], "roster")) {
        roster(&list);
        return 0;
    }
    phase = _client_state_joining;
    lobby_update(&list);
    assert(panel.visible && !formatted && !wcscmp(status, L"Connecting..."));
    phase = _client_state_pregame;
    lobby_update(&list);
    assert(panel.visible && !formatted && !wcscmp(status, L"Waiting for\r\nhost settings..."));
    for (int i=0; i<4; ++i) assert(!fields[i].visible);
    strcpy(record.map.name, "bloodgulch");
    lobby_update(&list);
    assert(formatted == 1 && !lobby_player_count); /* A real, empty roster is valid. */
    record.map.name[0] = 0;
    hosting = 1;
    lobby_update(&list);
    assert(formatted == 2); /* Host and split-screen retain their normal path. */
    return 0;
}
""")
    binary = tmp_path / "guest_lobby"
    subprocess.run([cc, "-std=c99", "-Wall", "-Wextra", "-Werror", str(source), "-o", str(binary)],
                   check=True, timeout=30)
    return binary


def test_guest_pending_settings(guest_lobby):
    subprocess.run([str(guest_lobby)], check=True, timeout=10)


def test_lobby_team_roster(guest_lobby):
    subprocess.run([str(guest_lobby), "roster"], check=True, timeout=10)
