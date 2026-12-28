"""Host-only continuation across the Ark network campaign lobby."""
import subprocess

from test_ark_firefight import PATCHES, compiler, patched_function


def test_campaign_next_lobby(compiler, tmp_path):
    patch = "0021-h3-campaign-handoff.patch"
    # Skip the declaration in the mission and the handheld stubs.
    _, arm = patched_function(patch, "void h3_net_campaign_next(char const *level)\n{")
    _, tick = patched_function(patch, "void h3_net_campaign_tick(void)\n{")
    source, exe = tmp_path / "continuation.c", tmp_path / "continuation.exe"
    source.write_text(r"""
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define FALSE 0
#define game_engine_none 0
#define platform_log(...) ((void)0)
struct network_game_server { int id; } first, second, *server = &first;
struct network_game_client { int id; } local, *client = &local;
struct network_game {
    struct { char name[128]; } map;
    struct { int game_engine_index; } variant;
} game;
static struct {
    struct network_game_server *next_host;
    char next_level[128];
    struct { int coop; char map[128]; } game;
} h3n;
static int menu, scene, state, resumed, started;
static const char *dedicated;
static const char *fake_env(const char *name) { return dedicated; }
#define getenv fake_env
static struct network_game_server *global_network_game_server_get(void) { return server; }
static struct network_game_client *global_network_game_client_get(void) { return client; }
#define network_game_client_get_state(c,ignored) state
#define main_menu_is_active() menu
#define h3_menu_scene() scene
static struct network_game *network_game_server_get_game(struct network_game_server *s) { return &game; }
static void network_game_server_pause_countdown(struct network_game_server *s, int pause) {
    assert(s == &first && !pause);
    ++resumed;
}
static void network_game_client_request_immediate_start(void) {
    assert(++started == resumed);
}
""" + arm + tick + r"""
int main(void) {
    const char *level = "levels\\solo\\010_jungle\\010_jungle";
    strcpy(game.map.name, level);
    h3n.game.coop = 1;
    h3_net_campaign_next(level);
    assert(!strcmp(h3n.game.map, level));
    state = 2;
    h3_net_campaign_tick();
    menu = 1;
    state = 1;
    h3_net_campaign_tick();
    assert(!resumed);
    state = 2;
    h3_net_campaign_tick();
    h3_net_campaign_tick();
    assert(started == 1 && resumed == 1);

    h3_net_campaign_next(level);
    server = &second;
    h3_net_campaign_tick();
    server = &first;
    h3_net_campaign_tick();
    h3_net_campaign_next(level);
    client = NULL;
    h3_net_campaign_tick();
    client = &local;
    h3_net_campaign_tick();
    h3_net_campaign_next("another mission");
    h3_net_campaign_tick();
    h3_net_campaign_next(level);
    game.variant.game_engine_index = 1;
    h3_net_campaign_tick();
    game.variant.game_engine_index = 0;
    h3_net_campaign_tick();
    dedicated = "1";
    h3_net_campaign_next(level);
    h3_net_campaign_tick();
    assert(started == 1 && resumed == 1);

    menu = 0;
    scene = 1;
    dedicated = NULL;
    h3_net_campaign_next(level);
    h3_net_campaign_tick();
    assert(started == 2 && resumed == 2);
    return 0;
}
""", encoding="utf8")
    subprocess.run([compiler, "-std=c99", str(source), "-o", str(exe)], check=True, timeout=30)
    subprocess.run([exe], check=True, timeout=5)


def test_campaign_bitmap_owner(compiler, tmp_path):
    """Exercise the real prefetch bounds before any tag can be dereferenced."""
    patch = "0022-h3-campaign-bitmap-ownership.patch"
    text = "".join(line[1:] for line in (PATCHES / patch).read_text().splitlines(True)
                   if line.startswith(("+", " ")))
    start = text.index("H3_ALIGN void h3_level_native_bitmaps_warm(")
    prefix = text[start:text.index("unsigned char const *group;", start)]
    assert "parts.initial_native_count = native.count;" in text
    source, exe = tmp_path / "warm.c", tmp_path / "warm.exe"
    source.write_text(r"""
#include <assert.h>
#include <stdlib.h>
#define H3_ALIGN
#define getenv(name) NULL
#define h3_level_direct_loaded() 1
#define native_workers_start() 1
static struct { int on, objects_made, installed, bsp_of_ce[1], initial_native_count; } parts;
static struct { long count; } native;
static int visits;
""" + prefix + r"""
        visits++;
    }
}
int main(void) {
    native.count = 8;
    h3_level_native_bitmaps_warm();
    assert(visits == 8);
    visits = 0;
    parts.on = 1;
    parts.initial_native_count = 5;
    parts.bsp_of_ce[0] = 3;
    parts.installed = 2;
    h3_level_native_bitmaps_warm();
    assert(visits == 0); /* Joining client has never placed objects. */
    parts.installed = 3;
    h3_level_native_bitmaps_warm();
    assert(visits == 5); /* Three more published, not installed. */
    visits = 0;
    parts.objects_made = 1;
    h3_level_native_bitmaps_warm();
    assert(visits == 0);
    return 0;
}
""", encoding="utf8")
    subprocess.run([compiler, "-std=c99", str(source), "-o", str(exe)], check=True, timeout=30)
    subprocess.run([exe], check=True, timeout=5)
