"""The PC guest lobby must not display the uninitialized game record."""
import shutil
import subprocess

import pytest
from harness import ROOT, function, read


def test_guest_pending_settings(tmp_path):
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
       LOBBY_TEXT_LENGTH = 512, HALO_PORT_MAXIMUM_NETWORK_PLAYERS = 1, LOBBY_ROWS = 1 };
struct widget_instance {
    const char *name;
    struct widget_instance *child, *next;
    struct {struct {struct widget_instance *extended_description;} list;} parameters;
    int visible;
};
struct network_game {
    struct {char name[32];} map;
    struct {struct {int teams;} universal_variant;} variant;
    int players[1];
};
static struct network_game record;
static struct {int lobby_first;} multiplayer;
static int hosting, phase, lobby_player_count, *lobby_players[1], formatted;
static wchar_t status[LOBBY_TEXT_LENGTH];
#define global_network_game_client_get() (&record)
#define global_network_game_server_get() hosting
#define network_game_client_get_game(c) (&record)
#define network_game_client_get_state(c,d) (*(d)=0,phase)
#define network_player_is_valid(p) (*(p))
#define MAX(a,b) ((a)>(b)?(a):(b))
#define list_scroll(...) ((void)0)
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
        "descendant", "named", "visible_set", "lobby_guest_waiting")) + "\n" + lobby + r"""
    (void)text;
    formatted++;
}
int main(void)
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
    subprocess.run([str(binary)], check=True, timeout=10)
