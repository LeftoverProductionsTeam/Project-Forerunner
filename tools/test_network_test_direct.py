"""Direct Link private QA uses the responder's IP and port, even with a busy LAN."""
import shutil
import subprocess

import pytest
from harness import ROOT, function, read


def test_first_available_skips_incompatible_hosts(tmp_path):
    compiler = shutil.which("clang") or shutil.which("cc")
    if not compiler:
        pytest.skip("a C compiler is needed")
    client = read("source/networking/network_client_manager.c")
    code = r"""
#include <assert.h>
#include <string.h>
typedef int boolean;
enum { FALSE, TRUE, _network_game_client_state_searching, MAXIMUM_NETWORK_ADVERTISED_GAMES = 4 };
struct network_advertised_game { int valid, platform, open, compatible; };
struct network_game_client {
    int state, join_in_progress, connection;
    struct network_advertised_game available_games[4];
};
struct transport_address { struct { unsigned long long_words[1]; } address; int port; };
struct network_join_parameters { int join_token; };
static struct network_game_client test;
static int network_game_client_incompatibility_told, notices, attempts;
static char network_game_client_refusal_text[96];
#define global_network_game_client_get() (&test)
#define network_connection_connected(c) 0
#define network_game_client_advertised_game_is_valid(g) ((g)->valid)
#define network_game_get_local_platform() 1
#define csmemset memset
#define transport_client_start(a,b,c,d,out) do { (out)->address.long_words[0]=1; (out)->port=5150; } while(0)
#define network_game_generate_join_game_token(t) ((t)=1)
#define network_game_client_initiate_join_game(c,g,p,a) (++attempts, (g)==&test.available_games[3])
static int network_game_client_advertised_game_compatible(struct network_game_client *c,
    struct network_advertised_game *g, int tell) {
    if (!g->compatible) {
        network_game_client_refusal_text[0]='x';
        if (tell) { assert(g==c->available_games); ++notices; }
    }
    return g->compatible;
}
""" + function(client, "network_game_client_join_first_available_game") + r"""
int main(void) {
    test.state=_network_game_client_state_searching;
    test.connection=1;
    test.available_games[0]=(struct network_advertised_game){1,1,1,0};
    test.available_games[1]=(struct network_advertised_game){1,2,1,1};
    test.available_games[2]=(struct network_advertised_game){1,1,0,1};
    test.available_games[3]=(struct network_advertised_game){1,1,1,1};
    assert(network_game_client_join_first_available_game());
    assert(attempts==1 && !notices && !network_game_client_refusal_text[0]);
    test.available_games[3].compatible=0;
    assert(!network_game_client_join_first_available_game());
    assert(!network_game_client_join_first_available_game());
    assert(attempts==1 && notices==1 && network_game_client_refusal_text[0]);
    return 0;
}
"""
    binary = tmp_path / "first_available.exe"
    subprocess.run([compiler, "-std=c99", "-Werror", "-x", "c", "-", "-o", str(binary)],
                   input=code, text=True, cwd=ROOT, check=True, timeout=30)
    subprocess.run([str(binary)], check=True, timeout=10)


def test_direct_loopback_join(tmp_path):
    compiler = shutil.which("clang") or shutil.which("cc")
    if not compiler:
        pytest.skip("a C compiler is needed")
    network = read("port/linux/game/network_test.c")
    menu = read("port/linux/game/menu_functions.c")
    client = read("source/networking/network_client_manager.c")
    # Use the game's real join dispatch up to the post-join game script.
    dispatch = function(network, "network_test_update").split("case _network_test_join:")[1]
    dispatch = dispatch.split("else if (network_test.joined)")[0]
    source = tmp_path / "direct.c"
    source.write_text(r"""
#include "direct_address.h"
#include <assert.h>
#include <stdlib.h>
typedef int boolean;
typedef unsigned short word;
enum { FALSE, TRUE, _multiplayer_mode_direct_link, _multiplayer_mode_server_browser,
       NETWORK_GAME_SERVER_PORT = 5150, MAXIMUM_ADVERTISED_GAMES = 3,
       MAXIMUM_NETWORK_ADVERTISED_GAMES = MAXIMUM_ADVERTISED_GAMES };
#define MENU_DIRECT_IP
#define NETWORK_TEST_DIRECT
#define MAX(a,b) ((a)>(b)?(a):(b))
struct widget_instance { int id; };
struct advertised_game { int valid; };
static struct network_game_client { struct advertised_game available_games[3]; } machine;
static struct { unsigned long source_ip; word source_port; } network_game_client_advertised_versions[3];
static struct { int mode, game_count, game_chosen; struct advertised_game *games[3]; } multiplayer;
static struct { int set_up, joined, local_players; struct direct_address direct; } network_test;
static struct { int controller; } map_fetch;
static struct direct_address direct_link_target;
static struct widget_instance fake_screen;
static unsigned long direct_search_ip, direct_search_seen, direct_link_started, test_clock;
static word direct_search_port;
static int direct_link_timed_out, direct_link_lookup, attempts, stale;
#define global_network_game_client_get() (&machine)
#define network_game_client_get_available_games(c) ((struct network_game_client *)(c))->available_games
#define network_game_client_advertised_game_is_valid(g) ((g)->valid)
#define direct_lookup_cancel() assert(0)
#define direct_lookup_start(s) (assert(0),0)
#define direct_link_resolve() assert(0)
#define advertised_in_progress(g) 0
#define game_from_peer(g) 0
#define browser_list_filter_allows(m) 1
#define system_milliseconds() test_clock
#define ui_widget_port_active_screen(i) (&fake_screen)
#define LOBBY_NAME "lobby"
#define lobby_dedicated_set(g,d) ((void)0)
#define platform_log(...) ((void)0)
#define dispose_global_network_game_client() ((void)0)
#define dispose_global_network_game_server() ((void)0)
#define network_test_use_saved_profile() 1
#define config_boolean(key) 0
#define config_string(key) (strcmp(key, "debug.network_test") ? "127.0.0.1" : "direct:127.0.0.1:5150")
#define network_test_select_profile(name) assert(0)
#define network_test_set_name() ((void)0)
#define create_global_network_game_client() 1
#define game_connection_set(n) ((void)0)
#define player_ui_local_player_joined_multiplayer_game(c) ((void)0)
#define network_game_client_join_first_available_game() (assert(0),0)
#define ui_widgets_close_all() assert(0)
#define ui_widget_load_by_name_or_tag(...) assert(0)
""" + function(network, "network_test_direct_address") + "\n" +
        "\n".join(function(client, name) for name in (
            "network_game_client_search_address", "network_game_client_direct_match")) + "\n" +
        "\n".join(function(menu, name) for name in (
            "direct_link_clear", "direct_link_begin", "menu_direct_ip_target",
            "browser_games_read", "browser_games_refresh")) + r"""
static boolean ui_widget_port_join(struct widget_instance *widget, struct advertised_game *game,
                                   const char *lobby, boolean *deleted)
{
    unsigned long ip = 0;
    word port = 0;
    assert(widget == &fake_screen && game == &machine.available_games[2]);
    assert(!strcmp(lobby, "lobby") && !*deleted);
    attempts++;
    if (stale) network_game_client_advertised_versions[2].source_port++;
    if (!menu_direct_ip_target(game, &ip, &port)) return FALSE;
    return ip == network_test.direct.ipv4 && port == network_test.direct.port;
}
""" + function(menu, "browser_join_slot") + "\n" + function(menu, "menu_network_test_direct_join") +
        "\nstatic void frame(void) { do {" + dispatch + " } while (0); }\n" + r"""
int main(void)
{
    struct direct_address *target = &network_test.direct;
    assert(!network_test_direct_address("", target));
    assert(!network_test_direct_address("localhost:5150", target));
    assert(!network_test_direct_address("192.168.0.1:5150", target));
    assert(!network_test_direct_address("127.0.0.1", target));
    assert(!network_test_direct_address("127.0.0.1:0", target));
    assert(!network_test_direct_address("127.0.0.1:65536", target));
    assert(!network_test_direct_address("127.0.0.300:5150", target));
    assert(network_test_direct_address("127.0.0.215:5150", target));

    for (int i=0; i<3; ++i) machine.available_games[i].valid = TRUE;
    network_game_client_advertised_versions[0].source_ip = target->ipv4 + 1;
    network_game_client_advertised_versions[0].source_port = target->port;
    network_game_client_advertised_versions[1].source_ip = target->ipv4;
    network_game_client_advertised_versions[1].source_port = target->port + 1;
    network_test.local_players = 1;
    frame();
    for (test_clock=100; test_clock<1200; test_clock+=100) {
        frame();
        assert(direct_search_seen == test_clock && direct_search_ip == target->ipv4 && direct_search_port == target->port);
        assert(!attempts && !network_test.joined);
    }
    test_clock = 15000;
    assert(menu_network_test_direct_join(target, FALSE) < 0 && !direct_search_ip && !attempts);

    network_test.set_up = FALSE;
    frame();
    network_game_client_advertised_versions[2].source_ip = target->ipv4;
    network_game_client_advertised_versions[2].source_port = target->port;
    stale = TRUE;
    assert(menu_network_test_direct_join(target, FALSE) < 0 && attempts == 1);
    stale = FALSE;
    network_game_client_advertised_versions[2].source_port = target->port;
    frame();
    frame();
    assert(network_test.joined && attempts == 2);
    return 0;
}
""")
    binary = tmp_path / "direct"
    subprocess.run([compiler, "-std=c99", "-Wall", "-Wextra", "-Werror", "-Iport/linux/src",
                    str(source), "-o", str(binary)], cwd=ROOT, check=True, timeout=30)
    subprocess.run([str(binary)], check=True, timeout=10)
