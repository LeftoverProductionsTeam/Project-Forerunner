"""Native ODST placement, collision, offline and split-screen rendering checks."""
import shutil
import struct
import subprocess
from pathlib import Path

import pytest


PATCHES = Path(__file__).parent / "ark-patches"
UNCHANGED = "-1 7 8 9"


@pytest.fixture(scope="module")
def compiler():
    cc = shutil.which("clang") or shutil.which("cc")
    if not cc:
        pytest.skip("no C compiler")
    return cc


def patched_function(patch, signature):
    # The Firefight selector's closing brace is unchanged context.
    lines = (PATCHES / patch).read_text().splitlines(True)
    text = "".join(line[1:] for line in lines if line.startswith(("+", " ")))
    start = text.index(signature)
    return text, text[start:text.index("\n}\n", start) + 3]


@pytest.fixture(scope="module")
def selector(tmp_path_factory, compiler):
    text, function = patched_function("0001-odst-firefight.patch", "H3_ALIGN static long survival_arena_start(")
    assert "wanted = survival_arena_start(build," in text
    root = tmp_path_factory.mktemp("ark-firefight")
    source, exe = root / "arena.c", root / "arena.exe"
    source.write_text(r"""
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define H3_ALIGN
#define H3_PLAYER_START_SIZE 0x1c
#define NONE (-1)
#define platform_log(...) ((void)0)
struct build { void *cache; unsigned long scenario; };
static long insertion, masks[7];
static long h3_insertion_asked(void) { return insertion; }
static unsigned read16(unsigned char *p) { return p[0] | (p[1] << 8); }
static int h3_cache_block(void *cache, unsigned long at, long size, long *count, unsigned long *addr)
{
    assert(at == 0x174 && size == 0x28);
    *count = 7;
    *addr = 0x400;
    return 1;
}
static unsigned long h3_cache_read32(void *cache, unsigned long at)
{
    assert(at >= 0x40c && (at-0x40c) % 0x28 == 0 && (at-0x40c) / 0x28 < 7);
    return masks[(at-0x40c) / 0x28];
}
static int h3_cache_read(void *cache, unsigned long at, size_t size, unsigned char *out)
{
    /* In the sibling BSP, wrong insertion, not Firefight, outside, valid. */
    static const float points[][3] = {{1,2,3}, {20,1,1}, {21,2,2}, {-1,3,3}, {22,4,5}};
    unsigned long i = (at-0x800)/0x1c;
    assert(at == 0x800 + 0x1c*i && i < 5 && size == 0x18);
    memset(out, 0, size);
    memcpy(out, points[i], 12);
    out[0x14] = i == 1 ? 4 : 5;
    out[0x16] = i == 2 ? 0 : 1;
    return 1;
}
/* Compact cluster indices need not equal scenario BSP order. */
static struct { struct { int order; } bsps[2]; } level_clusters = {{{2},{1}}};
static long level_clusters_of(float const *p, unsigned long mask)
{
    return p[0] < 0 ? NONE : p[0] < 10 ? 1 : 0;
}
""" + function + r"""
int main(int argc, char **argv)
{
    struct build b = {NULL, 0x100};
    float point[3] = {7,8,9};
    insertion = atoi(argv[1]);
    masks[5] = atoi(argv[2]);
    masks[6] = atoi(argv[3]);
    long bsp = survival_arena_start(&b, "", "arena", 0x800, atoi(argv[4]), point);
    printf("%ld %.0f %.0f %.0f\n", bsp, point[0], point[1], point[2]);
    return 0;
}
""")
    subprocess.run([compiler, "-std=c99", str(source), "-o", str(exe)], check=True, timeout=30)
    return exe


@pytest.fixture
def select(selector, tmp_path):
    (tmp_path / "info").mkdir()
    path = tmp_path / r"info\arena.mapinfo"  # Ark's path separator, including on POSIX hosts.

    def run(data, insertion=5, sibling=3, active=7, count=5):
        if data is not None:
            path.write_bytes(data)
        args = [selector, str(insertion), str(sibling), str(active), str(count)]
        return subprocess.check_output(args, cwd=tmp_path, text=True, timeout=5).strip()
    return run


def mapinfo():
    data = bytearray(0x98F0)
    data[:4] = b"_blf"
    struct.pack_into(">4sIHH", data, 0x30, b"levl", 0x98C0, 3, 1)
    for index, flags, zone in [(4, 3, 5), (5, 1, 6)]:
        struct.pack_into(">BBH", data, 0x1160 + index * 0xF10, 1, flags, zone)
    return data


def test_overlapping_arenas_select_an_authored_start(select):
    data = mapinfo()
    assert select(data) == "2 22 4 5"
    assert select(data, sibling=5) == "1 1 2 3"
    assert select(data, count=4) == UNCHANGED
    assert select(data, insertion=4) == UNCHANGED


def test_ambiguous_or_unrelated_zones_keep_the_original_start(select):
    data = mapinfo()
    for sibling, active in [(0, 7), (3, 3), (3, 15), (9, 5)]:
        assert select(data, sibling=sibling, active=active) == UNCHANGED


def test_missing_or_malformed_metadata_preserves_position(select):
    assert select(None) == UNCHANGED
    data = mapinfo()
    assert select(data[:0x1160 + 8 * 0xF10 + 3]) == UNCHANGED  # Truncated final insertion.
    row = 0x1160 + 5 * 0xF10
    for offset, value in [(0, 0), (0x30, 0), (0x39, 4), (row + 1, 0), (row + 3, 7)]:
        invalid = data.copy()
        invalid[offset] = value
        assert select(invalid) == UNCHANGED
    for insertion in (-1, 9):
        assert select(data, insertion=insertion) == UNCHANGED


def test_scenery_collision_accepts_only_upright_unscaled_half_turns(tmp_path, compiler):
    text, function = patched_function("0002-odst-scenery-collision.patch", "H3_ALIGN static boolean prop_scenery_half_turn(")
    assert "prop_scenery_half_turn(cache, prop, nodes, turn, offset)" in text
    source, exe = tmp_path / "scenery.c", tmp_path / "scenery.exe"
    source.write_text(r"""
#include <assert.h>
#include <math.h>
#define H3_ALIGN
typedef int boolean;
struct h3_cache { unsigned long group; float scale; };
struct h3_cache_tag { unsigned long group_tag; };
struct prop { long object_tag; };
static int h3_cache_tag_get(struct h3_cache *cache, long tag, struct h3_cache_tag *object)
{
    if (tag != 7) return 0;
    object->group_tag = cache->group;
    return 1;
}
static float h3_cache_readf(struct h3_cache *cache, unsigned long address)
{
    assert(address == 0x428);
    return cache->scale;
}
""" + function + r"""
int main(void)
{
    struct h3_cache cache = {'scen', 1.0f};
    struct prop prop = {7};
    /* sc130 bridge root, including the residual sine and translation. */
    float turn[3][3] = {{-1, 1.510e-7f, 0}, {-1.510e-7f, -1, 0}, {0, 0, 1}};
    float offset[3] = {1e-12f, -1e-12f, 0};
    float quarter[3][3] = {{0, 1, 0}, {-1, 0, 0}, {0, 0, 1}};
#define accepts(matrix) prop_scenery_half_turn(&cache, &prop, 0x400, matrix, offset)
    assert(accepts(turn));
    assert(!accepts(quarter));
    turn[1][0] = turn[0][1]; /* shear instead of opposite sine terms */
    assert(!accepts(turn));
    turn[1][0] = turn[0][1] = 0;
    assert(accepts(turn));
    turn[0][0] = 1; /* mirror */
    assert(!accepts(turn));
    turn[0][0] = -1;
    turn[2][0] = 0.1f;
    assert(!accepts(turn));
    turn[2][0] = 0;
    offset[2] = 0.25f;
    assert(!accepts(turn));
    offset[2] = 0;
    cache.scale = 0.5f;
    assert(!accepts(turn));
    cache.scale = 1.0f;
    assert(accepts(turn));
    cache.group = 'mach';
    assert(!accepts(turn));
    cache.group = 'scen';
    prop.object_tag = -1;
    assert(!accepts(turn));
    return 0;
}
""")
    subprocess.run([compiler, "-std=c99", str(source), "-o", str(exe)], check=True, timeout=30)
    subprocess.run([exe], cwd=tmp_path, check=True, timeout=5)


def test_odst_refuses_remote_before_the_general_halo3_rule(compiler, tmp_path):
    # Assemble the postimage of the changed function body without needing a checkout.
    lines = (PATCHES / "0003-odst-offline.patch").read_text().splitlines(True)
    body = "".join(l[1:] for l in lines if l.startswith((" ", "+")) and not l.startswith("+++"))
    source, exe = tmp_path / "admission.c", tmp_path / "admission.exe"
    source.write_text("""
#include <assert.h>
#include <stdint.h>
#define TRUE 1
#define FALSE 0
#define platform_log(...) ((void)0)
#define halo2_mode_active() (game != 0)
#define halo2_mode_game() game
#define halo3odst_mode_active() (game == 3 && odst)
#define network_rules_address_is_local(a) ((a) == 1)
static int game, odst;
static int refused(unsigned long address)
""" + body + """
    return TRUE;
}
int main(void) {
    assert(!refused(2));
    game = 2;
    assert(!refused(2));
    game = 3;
    assert(!refused(1) && !refused(2));
    odst = 1;
    assert(refused(1) && refused(2));
}
""")
    subprocess.run([compiler, "-std=c99", str(source), "-o", str(exe)], check=True, timeout=30)
    subprocess.run([exe], check=True, timeout=5)


def test_loaded_difficulty_readback_keeps_solo_save_isolated(compiler, tmp_path):
    patch = (PATCHES / "0008-local-difficulty.patch").read_text()
    level = patch.split("+++ b/port/linux/game/halo2_mode.c\n")[1]
    block = "".join(line[1:] for line in level.splitlines(True) if line.startswith("+"))
    source, exe = tmp_path / "loaded.c", tmp_path / "loaded.exe"
    source.write_text(r"""
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef int boolean;
enum { _game_connection_local = 0 };
static int connection, loaded, arena, split, saved;
static char message[128];
static const char *h3_solo_candidate = "sc130";
#define game_connection() connection
#define h3_level_direct_loaded() loaded
#define h3_survival_asked() arena
#define h3_coop_level_wanted() split
#define game_difficulty_level_get() 2
#define platform_log(...) snprintf(message, sizeof(message), __VA_ARGS__)
static void h3_menu_campaign_saved(const char *mission, short level) {
    assert(!strcmp(mission,"sc130") && level==2);
    ++saved;
}
static void update(void) {
""" + block + r"""
}
int main(void) {
    for (int i=0;i<16;i++) {
        connection=i&1; loaded=(i>>1)&1; arena=(i>>2)&1; split=(i>>3)&1;
        message[0]=0; saved=0;
        update();
        assert(saved==(!connection && loaded && !arena && !split));
        if (connection || !loaded) assert(!message[0]);
        else {
            char expected[128];
            snprintf(expected,sizeof(expected),"h3 local level sc130 difficulty 2 survival %d coop %d",arena,split);
            assert(!strcmp(expected,message));
        }
    }
    return 0;
}
""")
    subprocess.run([compiler, "-std=c99", str(source), "-o", str(exe)], check=True, timeout=30)
    subprocess.run([exe], check=True, timeout=5)


def test_local_difficulty_launch_and_menu(compiler, tmp_path):
    patch = "0008-local-difficulty.patch"
    text, select = patched_function(patch, "static short odst_difficulty(")
    _, direct = patched_function(patch, "void h3_menu_direct_campaign_players(")
    _, draw = patched_function(patch, "static void odst_difficulty_draw(")
    assert "main_set_difficulty(odst_difficulty(firefight, 0));" in text
    assert "odst_difficulty(basic.screen == _basic_screen_firefight" in text
    assert "odst_difficulty_draw(TRUE, y)" in text and "odst_difficulty_draw(FALSE, y)" in text
    source, exe = tmp_path / "difficulty.c", tmp_path / "difficulty.exe"
    source.write_text(r"""
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ark_component.h"
typedef int boolean;
enum { NONE=-1, FALSE=0, TRUE=1, _game_difficulty_level_normal=1 };
static const char *difficulty, *players, *survival;
static int odst, lobby, level;
static const char *get_setting(const char *key) {
    if (!strcmp(key,"HALO_H3_LOCAL_DIFFICULTY")) return difficulty;
    if (!strcmp(key,"HALO_H3_COOP_PLAYERS")) return players;
    assert(!strcmp(key,"HALO_H3_SURVIVAL")); return survival;
}
#define getenv get_setting
#define halo3odst_mode_active() odst
#define BASIC_ODST_ARENAS ARK_ODST_ARENA_COUNT
#define basic_odst_arenas ark_odst_arenas
#define file id
static void main_set_difficulty(short d) { level=d; }
static void h3_coop_lobby_start(void) { ++lobby; }
static int h3_coop_campaign_level(const char *s) {
    for (int i=0;i<ARK_H3_MISSION_COUNT;i++) if (!strcmp(ark_h3_missions[i].id,s)) return 1;
    return 0;
}
static int h3_menu_odst_campaign_file(const char *s) {
    for (int i=0;i<ARK_ODST_MISSION_COUNT;i++) if (!strcmp(ark_odst_missions[i].id,s)) return 1;
    return 0;
}
static char display[64];
#define text_draw(a,b,c,d,e,f,g) strcpy(display,g)
""" + select + draw + direct + r"""
#undef file
static void check(const char *mission, int expected, int count) {
    level=-1; lobby=0;
    h3_menu_direct_campaign_players(mission);
    assert(level==expected && lobby==count);
}
int main(int argc,char **argv) {
    difficulty=argc==3 ? argv[2] : NULL;
    int d=atoi(argv[1]);
    const char *names[]={"Easy","Normal","Heroic","Legendary"};
    for (int split=0;split<=1;split++) {
        players=split ? "4" : NULL;
        odst=0; survival=NULL;
        check(NULL,-1,0); check("guardian",-1,0);
        for (int i=0;i<ARK_H3_MISSION_COUNT;i++) {
            int playable=ark_mission_local_limit(&ark_h3_missions[i])>1;
            check(ark_h3_missions[i].id,playable ? d : -1,playable && split);
        }
        odst=1;
        for (int i=0;i<ARK_ODST_MISSION_COUNT;i++) check(ark_odst_missions[i].id,d,split);
        survival="1";
        check("guardian",-1,0);
        for (int i=0;i<ARK_ODST_ARENA_COUNT;i++) check(ark_odst_arenas[i].id,d,0);
    }
    for (int i=0;i<4;i++) {
        odst_difficulty_draw(FALSE,0);
        assert(strstr(display,names[(d+i)%4]));
        assert(odst_difficulty(FALSE,1)==(d+i+1)%4);
        assert(odst_difficulty(TRUE,0)==d);
    }
    assert(odst_difficulty(TRUE,-1)==(d+3)%4);
    assert(odst_difficulty(FALSE,0)==d);
    return 0;
}
""")
    subprocess.run([compiler, "-std=c99", "-I", str(PATCHES.parents[1] / "port/linux/src"),
                    str(source), "-o", str(exe)], check=True, timeout=30)
    for value in (None, "", "-1", "4", "02", "3x", "0", "1", "2", "3"):
        expected = value if value in ("0", "1", "2", "3") else "1"
        subprocess.run([exe, expected] + ([] if value is None else [value]), check=True, timeout=5)


def test_ark_direct_campaign_uses_lobby_for_playable_local_missions(compiler, tmp_path):
    patch = "0005-local-mission-players.patch"
    text, function = patched_function(patch, "void h3_menu_direct_campaign_players(")
    assert "game_connection() == _game_connection_local && mission == asked_mission" in text
    assert text.index("h3_menu_direct_campaign_players(mission);") < text.index("main_set_map_name(level);")
    source, exe = tmp_path / "direct.c", tmp_path / "direct.exe"
    source.write_text(r"""
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include "ark_component.h"
static const char *party, *survival;
static int odst, started;
static const char *test_setting(const char *key) {
    if (!strcmp(key, "HALO_H3_COOP_PLAYERS")) return party;
    assert(!strcmp(key, "HALO_H3_SURVIVAL"));
    return survival;
}
#define getenv test_setting
static int halo3odst_mode_active(void) { return odst; }
static int h3_coop_campaign_level(const char *name) {
    for (int i=0; i<ARK_H3_MISSION_COUNT; ++i)
        if (!strcmp(ark_h3_missions[i].id, name)) return 1;
    return 0;
}
static void h3_coop_lobby_start(void) { ++started; }
#define BASIC_ODST_LEVELS ARK_ODST_MISSION_COUNT
#define basic_odst_levels ark_odst_missions
#define file id
""" + function + r"""
#undef file
static void check(const char *name, int expected) {
    started = 0;
    h3_menu_direct_campaign_players(name);
    assert(started == expected);
}
int main(void) {
    const char *counts[] = {NULL, "", "0", "1", "2", "3", "4", "5", "-2", "02", "3x"};
    for (int i=0; i<11; ++i) {
        party = counts[i];
        int split = i >= 4 && i <= 6;
        for (odst=0; odst<=1; ++odst) {
            survival = NULL;
            check(NULL, 0); check("", 0); check("guardian", 0);
            for (int k=0; k<ARK_H3_MISSION_COUNT; ++k)
                check(ark_h3_missions[k].id, !odst && split && k != 0 && k != ARK_H3_MISSION_COUNT-1);
            for (int k=0; k<ARK_ODST_MISSION_COUNT; ++k)
                check(ark_odst_missions[k].id, odst && split);
            survival = "1";
            for (int k=0; k<ARK_ODST_ARENA_COUNT; ++k)
                check(ark_odst_arenas[k].id, 0);
        }
    }
    return 0;
}
""")
    subprocess.run([compiler, "-std=c99", "-I", str(PATCHES.parents[1] / "port/linux/src"),
                    str(source), "-o", str(exe)], check=True, timeout=30)
    subprocess.run([exe], check=True, timeout=5)


def test_ark_solo_restart_is_title_and_profile_local(compiler, tmp_path):
    patch = "0007-campaign-restart.patch"
    text, valid = patched_function(patch, "static boolean solo_mission_valid(")
    _, levels = patched_function(patch, "boolean h3_menu_odst_campaign_file(char const *mission)\n{")
    _, sync = patched_function(patch, "static void profile_sync(void)")
    _, last = patched_function(patch, "char const *h3_menu_last_solo(short *difficulty)\n{")
    _, save = patched_function(patch, "void h3_menu_campaign_saved(char const *mission, short difficulty)\n{")
    # The decision to record comes after native session setup, never from menu intent.
    guard = text[text.index("if (game_connection() == _game_connection_local"):
                 text.index("h3_menu_campaign_saved(h3_solo_candidate")]
    assert "!h3_coop_level_wanted()" in guard and "!h3_survival_asked()" in guard
    assert "h3_level_direct_loaded()" in guard
    assert "host_fopen(temporary" in text and "posix_replace_file(temporary, target)" in text
    source, exe = tmp_path / "restart.c", tmp_path / "restart.exe"
    source.write_text(r"""
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "ark_component.h"
#define TRUE 1
#define FALSE 0
#define NONE (-1)
#define NUMBEROF(a) (sizeof(a) / sizeof((a)[0]))
#define platform_log(...) ((void)0)
typedef int boolean;
static int odst, active, writes, fail;
static struct profile {
    int read, profile_index, solo_saved;
    short solo_difficulty;
    char solo_mission[32];
} h3p, saved[2];
static int player_ui_get_active_player_profile_index(int player) { assert(!player); return active; }
static void profile_read(void) { h3p = saved[active]; h3p.profile_index = active; h3p.read = 1; }
static int profile_write(int mission) {
    assert(mission && active == h3p.profile_index);
    if (fail) return FALSE;
    saved[active] = h3p;
    ++writes;
    return TRUE;
}
void halo2_mode_profile_remember(void) { assert(active != NONE); }
boolean halo3odst_mode_active(void) { return odst; }
boolean menus_campaign_profile_ensure(void) { return FALSE; }
static const char *h3m_missions[ARK_H3_MISSION_COUNT];
#define BASIC_ODST_LEVELS ARK_ODST_MISSION_COUNT
#define basic_odst_levels ark_odst_missions
#define file id
""" + levels + valid + sync + last + save + r"""
#undef file
int main(void) {
    short difficulty = -1;
    for (int k=0; k<ARK_H3_MISSION_COUNT; ++k) h3m_missions[k] = ark_h3_missions[k].id;
    for (odst=0; odst<2; ++odst) {
        assert(!solo_mission_valid(NULL) && !solo_mission_valid("../sc130") && !solo_mission_valid("guardian"));
        for (int k=0; k<ARK_ODST_MISSION_COUNT; ++k)
            assert(solo_mission_valid(ark_odst_missions[k].id) == odst);
        for (int k=0; k<ARK_H3_MISSION_COUNT; ++k)
            assert(solo_mission_valid(h3m_missions[k]) == (!odst && k>0 && k<ARK_H3_MISSION_COUNT-1));
    }
    odst = 0;
    active = NONE;
    h3_menu_campaign_saved("010_jungle", 0);
    assert(!writes && !h3_menu_last_solo(NULL));
    active = 0;
    h3_menu_campaign_saved("010_jungle", 2);
    h3_menu_campaign_saved("010_jungle", 2);
    h3_menu_campaign_saved("020_base", 4);
    h3_menu_campaign_saved("sc130", 1);
    assert(writes == 1);
    active = 1;
    assert(!h3_menu_last_solo(NULL));
    h3_menu_campaign_saved("020_base", 0);
    assert(!strcmp(h3_menu_last_solo(&difficulty), "020_base") && difficulty == 0);
    active = 0;
    assert(!strcmp(h3_menu_last_solo(&difficulty), "010_jungle") && difficulty == 2);
    fail = 1;
    h3_menu_campaign_saved("040_voi", 1);
    assert(!strcmp(h3_menu_last_solo(NULL), "010_jungle") && writes == 2);
    return 0;
}
""")
    subprocess.run([compiler, "-std=c99", "-I", str(PATCHES.parents[1] / "port/linux/src"),
                    str(source), "-o", str(exe)], check=True, timeout=30)
    subprocess.run([exe], check=True, timeout=5)


def test_odst_split_atmosphere_falls_back_only_for_local_coop(compiler, tmp_path):
    patch = "0004-odst-split-atmosphere.patch"
    text, requested = patched_function(patch, "static int frame_atmosphere_requested(void)")
    _, enabled = patched_function(patch, "int h3_frame_atmosphere_enabled(void)")
    # A shared cinematic can render one window after the level was baked.
    # Check the actual controls for all three sources of post-process fog.
    assign = "use_atmosphere = frame_atmosphere_requested();"
    assert text.index("main_get_window_count() > 1") < text.index(assign)
    controls = text[text.index("if (!use_atmosphere)"):text.index("/* (3 leaves")]
    source, exe = tmp_path / "atmosphere.c", tmp_path / "atmosphere.exe"
    source.write_text(r"""
#include <assert.h>
#include <string.h>
#define FALSE 0
static short player_spawn_count;
static int odst, available = 1;
static struct { int atmosphere; } frame_state = {1};
static int h3_level_odst(void) { return odst; }
static int h3_frame_enabled(void) { return available; }
""" + requested + enabled + r"""
static void check(int expected) {
    struct { struct { int on; } sky; int sky_inscatter; float sky_radius[1]; } level = {{1}, 2, {7}}, *f = &level;
    struct { struct { int on; } level; int sky_inscatter; float sky_radius[1], sky_ground[1]; } parameters = {{1}};
    float frame_sky_ground[] = {1};
    int use_atmosphere;
    assert(h3_frame_atmosphere_enabled() == expected);
""" + assign + "\n" + controls + r"""
    assert(parameters.level.on == expected);
    assert(parameters.sky_inscatter == (expected ? 2 : 0));
    assert(parameters.sky_ground[0] == expected);
}
int main(void) {
    odst = 1;
    player_spawn_count = 1;
    check(1);
    for (player_spawn_count = 2; player_spawn_count <= 4; ++player_spawn_count) {
        check(0);
        assert(frame_state.atmosphere);
        odst = 0;
        check(1);
        odst = 1;
    }
    player_spawn_count = 1;
    check(1);
    frame_state.atmosphere = 0;
    check(0);
    frame_state.atmosphere = 1;
    available = 0;
    assert(!h3_frame_atmosphere_enabled());
    return 0;
}
""")
    subprocess.run([compiler, "-std=c99", str(source), "-o", str(exe)], check=True, timeout=30)
    subprocess.run([exe], check=True, timeout=5)


@pytest.mark.parametrize("original", [True, False], ids=["upstream-control", "patched"])
def test_odst_firefight_credit_lifecycle(compiler, tmp_path, original):
    """Compile both sides of the same pinned watcher diff, even outside a Git checkout."""
    patch = (PATCHES / "0009-odst-kill-credit.patch").read_text(encoding="utf-8")
    side = (" ", "-" if original else "+")
    text = "".join(line[1:] for line in patch.splitlines(True) if line.startswith(side))
    code = text[text.index("enum { H3V_", text.index("long h3_characters_kill_points")):text.index("/* ---------- the events:")]
    src, exe = tmp_path / "credit.c", tmp_path / "credit.exe"
    src.write_text(r"""
#include <assert.h>
#include <limits.h>
#include <string.h>
#include <stdio.h>
enum { NONE=-1, MAXIMUM_OBJECTS_PER_MAP=8192, MAXIMUM_ATTACKERS_PER_UNIT=2, _object_dead_bit=0 };
#define TEST_FLAG(v,i) ((v)&(1<<(i)))
#define DATUM_INDEX_TO_ABSOLUTE_INDEX(x) ((x)&65535)
#define platform_log(...) ((void)0)
#define log_on() 0
struct unit_attacker { unsigned long game_time_stamp; long player_index; };
struct object_data { int damage_flags,owner_team_index; };
struct object_datum { struct object_data object; };
struct unit_datum { struct object_data object; struct { struct unit_attacker attackers[2]; } unit; };
static struct unit_datum units[8192];
static struct actor_datum { struct { long unit_index,variant_definition_index,team_index; } meta; } actors[8200];
struct data_iterator { long i; };
static int count, actor_data=1;
static unsigned long tick=100;
static long h3v_watched_count;
static struct { long unit_index; } test_player={0};
static struct { int on,over,score; float multiplier; } h3v={1,0,0,1};
#define local_player_get_player_index(i) 1
#define player_get(i) (&test_player)
#define player_try_and_get(i) ((i)==1)
#define object_try_and_get(i) ((i)==NONE ? NULL : (struct object_datum*)&units[(i)&65535])
#define object_get(i) object_try_and_get(i)
#define game_team_is_enemy(a,b) ((a)!=(b))
#define data_iterator_new(it,d) ((it)->i=0)
#define data_iterator_next(it) ((it)->i<count ? &actors[(it)->i++] : NULL)
#define tag_get_name(i) "enemy"
#define h3_characters_kill_points(t) 10
#define h3_survival_award(p) (h3v.score+=(p))
#define game_time_get() tick
""" + code + r"""
static void target(int i,long handle,int dead,unsigned long when){
    actors[i].meta.unit_index=handle;
    actors[i].meta.team_index=1;
    struct unit_datum *u=&units[handle&65535];
    u->object.damage_flags=dead;
    u->unit.attackers[0]=(struct unit_attacker){when,1};
}
int main(void){
#ifndef CONTROL
    kills_reset();
#endif
    count=1;target(0,1,0,99);h3_survival_kills_update();
    units[1].object.damage_flags=1;
    h3_survival_kills_update();assert(h3v.score==10);
    h3_survival_kills_update();
#ifdef CONTROL
    assert(h3v.score==20); /* Pinned watcher admits the same corpse twice. */
#else
    assert(h3v.score==10);
    target(0,65537,1,100);h3_survival_kills_update();assert(h3v.score==20);
    target(0,65537,0,100);h3_survival_kills_update();
    target(0,131073,0,100);h3_survival_kills_update();assert(h3v_watched_count==1);
    count=0;units[1].object.damage_flags=1;
    h3_survival_kills_update();assert(h3v.score==30 && !h3v_watched_count);
    count=5;
    target(0,2,1,10);target(1,3,1,9);target(2,4,1,101);
    target(3,5,1,99);actors[3].meta.team_index=0;
    target(4,6,1,99);units[6].unit.attackers[0].player_index=2;
    h3_survival_kills_update();assert(h3v.score==40);
    tick=3;count=1;target(0,7,1,ULONG_MAX-3);
    h3_survival_kills_update();assert(h3v.score==50);
    kills_reset();count=600;
    for(int i=0;i<count;i++)target(i,i+1,0,3);
    h3_survival_kills_update();assert(h3v_watched_count==600);
    for(int i=0;i<count;i++)units[i+1].object.damage_flags=1;
    h3_survival_kills_update();h3_survival_kills_update();
    assert(!h3v_watched_count && h3v.score==6050);
#endif
    return 0;
}
""", encoding="utf-8")
    subprocess.run([compiler, "-std=c99", *(["-DCONTROL"] if original else []),
                    str(src), "-o", str(exe)], check=True, timeout=30)
    subprocess.run([exe], check=True, timeout=5)


def test_odst_wave_restart_and_reinforcement(compiler, tmp_path):
    patch = "0010-odst-wave-lifetime.patch"
    text, reset = patched_function(patch, "static void survival_wave_reset(void)")
    _, select = patched_function(patch, "static void survival_wave_select_group(")
    assert "survival_wave_reset();\n\th3_survival_begin();" in text
    assert "void h3_campaign_clear(void)\n{\n\tsurvival_wave_reset();" in text
    begin = text.index("if ((group_value >> 29) == 2)")
    placement = text[begin:text.index("/* (the bonus round asks", begin)]
    src, exe = tmp_path / "wave.c", tmp_path / "wave.exe"
    src.write_text(r"""
#include <assert.h>
#include <stdlib.h>
#include <string.h>
typedef int boolean;
enum { NONE=-1, FALSE=0 };
static unsigned char *h3s_wave_member;
static long h3s_wave_group;
static boolean h3s_wave_bare;
static struct { int used_count, round; } h3s_waves;
struct h3s_squad { int placed, live; };
static struct { long squad_count; struct h3s_squad squads[32]; } h3s;
static struct survival { int bonus; } mode, *state=&mode;
static int attempts, advances;
static long squad_living(long s) {return h3s.squads[s].live;}
static void survival_wave_advance(long s) {assert(squad_living(s)>0); advances++;}
static void spawn(long s) {
    attempts++;
    h3s.squads[s].placed=1;
    h3s.squads[s].live=s ? 3 : 0;
}
#define ai_act(step,value,who) spawn((value)&65535)
#define rand() 0
""" + reset + select + r"""
static int place(long count, long *members, long member_count, int group) {
    unsigned long group_value=(2UL<<29)|group;
    long placed=0,actors=0;
""" + placement + r"""
    assert(actors==placed*3);
    return placed;
}
int main(void) {
    h3s.squad_count=1;
    h3s_wave_member=calloc(1,1);
    h3s_wave_member[0]=1;
    h3s_wave_bare=1;h3s_wave_group=17;h3s_waves.used_count=2;
    survival_wave_reset();survival_wave_reset();
    assert(!h3s_wave_member && h3s_wave_group==NONE && !h3s_wave_bare && !h3s_waves.used_count);
    h3s.squad_count=32;
    h3s_wave_member=calloc(32,1);
    long initial[]={0,1,31};
    assert(place(2,initial,3,17)==2 && attempts==3 && advances==2);
    assert(!h3s_wave_member[0] && h3s_wave_member[1] && h3s_wave_member[31]);
    mode.bonus=1;
    long extra[]={1,2};
    assert(place(2,extra,2,17)==1 && attempts==4);
    assert(h3s_wave_member[1] && h3s_wave_member[31] && h3s_wave_member[2]);
    survival_wave_select_group(18,1);
    assert(!h3s_wave_member[1] && !h3s_wave_member[31] && !h3s_wave_member[2]);
    mode.bonus=0;
    h3s_wave_member[7]=1;
    h3s.squads[31].live=0;
    long next[]={31};
    assert(place(1,next,1,18)==1 && !h3s_wave_member[7] && h3s_wave_member[31]);
    long empty[]={0};
    assert(place(1,empty,1,18)==0 && !h3s_wave_member[0]);
    survival_wave_reset();
    return 0;
}
""", encoding="utf-8")
    subprocess.run([compiler, "-std=c99", str(src), "-o", str(exe)], check=True, timeout=30)
    subprocess.run([exe], check=True, timeout=5)


@pytest.mark.parametrize("patched", [False, True], ids=["upstream", "arena-first"])
def test_odst_bonus_family_search(compiler, tmp_path, patched):
    # Compile both sides of the actual search. Supply already classified
    # squads so the result depends on the search order, not tag spelling.
    delta = (PATCHES / "0011-odst-bonus-families.patch").read_text().split("@@\n", 1)[1]
    text = "".join(line[1:] for line in delta.splitlines(True)
                   if line.startswith((" ", "+" if patched else "-")))
    search = text[text.index("families:\n"):text.index("\t\tlong named")]
    src, exe = tmp_path / "families.c", tmp_path / "families.exe"
    src.write_text(r"""
#include <assert.h>
#include <stdio.h>
#include <string.h>
enum { NONE=-1, FALSE=0, TRUE=1, H3S_WAVE_FAMILIES=48,
       _h3_survival_wave_initial, _h3_survival_wave_main,
       _h3_survival_wave_boss, _h3_survival_wave_bonus, bare };
struct squad {char *name; int encounter,spare,group,kind;};
static struct {struct squad squads[5];int squad_count;} h3s;
static struct mode {int bonus;} current,*state=&current;
static int h3s_wave_bare, requested, probes;
static int h3_survival_wave_kind(void){return requested;}
static int squad_in_group(int i,int group){return h3s.squads[i].group==group;}
static int wave_family(char const *name,int kind,char *family,size_t size){
    assert(++probes<100);
    for(int i=0;i<h3s.squad_count;i++)
        if(name==h3s.squads[i].name && h3s.squads[i].kind==(h3s_wave_bare?bare:kind)){
            snprintf(family,size,"%s",name);
            return TRUE;
        }
    return FALSE;
}
static int select_family(int n,char arena,int type){
    unsigned long group_value=(2UL<<29)|17;
    int in_group=TRUE,i,k,kind=type,family_count=0;
    char families[H3S_WAVE_FAMILIES][32],family[32];
    h3s.squad_count=n; requested=type; state->bonus=type==_h3_survival_wave_bonus;
    h3s_wave_bare=probes=0;
""" + search + r"""
        return NONE;
    }
    assert(family_count==1);
    for(i=0;i<n;i++) if(!strcmp(families[0],h3s.squads[i].name)) return i;
    assert(0);
    return NONE;
}
int main(void){
    int bonus=_h3_survival_wave_bonus;
    h3s.squads[0]=(struct squad){"sq_sur_a_wave01_01",1,0,9,_h3_survival_wave_main};
    h3s.squads[1]=(struct squad){"sq_sur_b_initial_01",2,0,17,_h3_survival_wave_initial};
    h3s.squads[2]=(struct squad){"sq_sur_b2_wave01_01",NONE,1,18,_h3_survival_wave_main};
    h3s.squads[3]=(struct squad){"sq_sur_wave_01",4,0,9,bare};
    h3s.squads[4]=(struct squad){"sq_sur_b_bonus_round_01",5,0,17,_h3_survival_wave_bonus};
    assert(select_family(0,0,bonus)==NONE);
    assert(select_family(1,'b',bonus)==NONE);
    assert(select_family(2,'b',bonus)==(FIXED?1:NONE));
    assert(select_family(3,'b',bonus)==(FIXED?2:NONE));
    assert(select_family(4,'b',bonus)==(FIXED?2:3));
    assert(select_family(5,'b',bonus)==4);
    assert(select_family(5,'b',_h3_survival_wave_main)==2);
    assert(select_family(5,'b',_h3_survival_wave_boss)==1);
    h3s.squads[0]=h3s.squads[3];
    assert(select_family(1,0,bonus)==0);
    return 0;
}
""", encoding="utf-8")
    subprocess.run([compiler, "-std=c99", f"-DFIXED={int(patched)}", str(src), "-o", str(exe)],
                   check=True, timeout=30)
    subprocess.run([exe], check=True, timeout=5)


def test_odst_play_driver_wave_targets(compiler, tmp_path):
    text, goal = patched_function("0012-odst-play-goals.patch", "static boolean play_wave_goal(")
    assert text.index("if (play_route(unit, here))") < text.index("if (play_wave_goal(here))")
    src, exe = tmp_path / "goals.c", tmp_path / "goals.exe"
    src.write_text(r"""
#include <assert.h>
typedef int boolean;
typedef struct {float x;} real_point3d;
enum {FALSE=0,TRUE=1,NONE=-1,_play_goal_squad=2,_play_goal_none=3};
static int actor_data=1, calls;
static struct {long squad_count;} h3s={4};
static struct {int goal_kind;} h3p={9};
static struct {int on;} state;
#define h3_survival_state() (&state)
static unsigned char members[]={0,1,1,1}, *h3s_wave_member;
static int alive[]={1,1,0,1};
static float x[]={1,15,3,9};
static long selected;
static int play_squad_actor(long i,real_point3d const *here,real_point3d *at){
    assert(i>0 && i<4);calls++;at->x=x[i];return alive[i];
}
static float distance_squared3d(real_point3d const *a,real_point3d const *b){
    return (a->x-b->x)*(a->x-b->x);
}
static void play_goal_set(int kind,long i,real_point3d const *at,char const *why){
    assert(kind==_play_goal_squad && at->x==x[i]);h3p.goal_kind=kind;selected=i;
}
""" + goal + r"""
int main(void){
    real_point3d feet={0};
    assert(!play_wave_goal(&feet) && h3p.goal_kind==9 && !calls);
    state.on=1;
    assert(play_wave_goal(&feet) && h3p.goal_kind==_play_goal_none && !calls);
    h3s_wave_member=members;
    assert(play_wave_goal(&feet) && selected==3);
    feet.x=14;
    assert(play_wave_goal(&feet) && selected==1);
    alive[1]=0;
    assert(play_wave_goal(&feet) && selected==3);
    alive[3]=0;
    assert(play_wave_goal(&feet) && h3p.goal_kind==_play_goal_none);
    actor_data=0;calls=0;
    assert(play_wave_goal(&feet) && !calls);
    return 0;
}
""", encoding="utf-8")
    subprocess.run([compiler, "-std=c99", str(src), "-o", str(exe)], check=True, timeout=30)
    subprocess.run([exe], check=True, timeout=5)


@pytest.mark.parametrize("variant", ["upstream", "live-mode", "no-ark"])
def test_odst_menu_navigation(compiler, tmp_path, variant):
    delta = (PATCHES / "0013-odst-menu-navigation.patch").read_text().splitlines(True)
    text = "".join(line[1:] for line in delta
                   if line.startswith((" ", "-" if variant == "upstream" else "+")))
    start = text.index("static boolean ai_nav_actor_on(void)")
    gate = text[start:text.index("\n}\n", start) + 3]
    src, exe = tmp_path / "navigation.c", tmp_path / "navigation.exe"
    src.write_text(r"""
#include <assert.h>
#include <stdlib.h>
#include <string.h>
typedef int boolean;
enum {FALSE, TRUE, AI_NAV_ACTOR_MEMO=4};
static int ai_nav_helper_thread_flag, menu, direct, ready=1, odst=1;
static char const *override;
static struct {short enabled; int structure,surface_count;struct {int valid;} memo[4];} ai_nav_actor;
static struct {int structure,surface_count;} ai_nav_added={2,3};
static int ai_nav_added_ready(void){return ready;}
static char const *setting_value(char const *k){
    if(!strcmp(k,"HALO_H3_SURVIVAL")) return direct?"1":NULL;
    assert(!strcmp(k,"HALO_H3_NAV_ACTORS"));
    return override;
}
#define getenv setting_value
#ifdef HALO_HALO2
boolean halo3odst_mode_active(void){return odst;}
boolean h3_survival_asked(void){assert(!ai_nav_helper_thread_flag);return odst && (menu || direct);}
#endif
""" + gate + r"""
int main(int argc,char **argv){
    direct=atoi(argv[1]);override=argc>2?argv[2]:NULL;
    int enabled=!override || atoi(override);
    int auto_mode=enabled && !override;
    int expected=enabled && !(auto_mode && direct && ARK);
    assert(ai_nav_actor_on()==expected);
    menu=1;
    assert(ai_nav_actor_on()==(expected && !(LIVE && auto_mode)));
    menu=0;
    assert(ai_nav_actor_on()==expected);
    odst=0;
    assert(ai_nav_actor_on()==enabled);
    ai_nav_helper_thread_flag=1;
    assert(!ai_nav_actor_on());
    ai_nav_helper_thread_flag=0;ready=0;
    assert(!ai_nav_actor_on());
    ready=1;menu=1;odst=1;
    assert(ai_nav_actor_on()==(expected && !(LIVE && auto_mode)));
    return 0;
}
""", encoding="utf-8")
    flags = ["-DHALO_HALO2", "-DARK=1"] if variant != "no-ark" else ["-DARK=0"]
    subprocess.run([compiler, "-std=c99", *flags, f"-DLIVE={int(variant == 'live-mode')}",
                    str(src), "-o", str(exe)], check=True, timeout=30)
    for launch in ("0", "1"):
        for setting in ([], ["0"], ["1"]):
            subprocess.run([exe, launch, *setting], check=True, timeout=5)


@pytest.mark.parametrize("patched", [False, True], ids=["upstream", "retry"])
def test_odst_guard_retry(compiler, tmp_path, patched):
    lines = (PATCHES / "0014-odst-guard-retry.patch").read_text().splitlines(True)
    text = "".join(line[1:] for line in lines if line.startswith((" ", "+" if patched else "-")))
    body = text[text.index("if (tick >= t1.actor_sent"):text.index("\n\t}\n\telse\n\t\treturn;")]
    src, exe = tmp_path / "guard.c", tmp_path / "guard.exe"
    src.write_text(r"""
#include <assert.h>
typedef int boolean;
enum { NONE=-1, TRUE=1 };
struct point { float x,y,z; };
struct firing_position_definition { struct point position; long surface_index; };
static struct firing_position_definition target={{149.5f,20.3f,-38.1f},80657};
#define TAG_BLOCK_GET_ELEMENT(block,index,type) (&target)
#define platform_log(...) ((void)0)
static struct {int log;} a1;
static struct {
 long actor_sent[1], actor_task[1], walked, cleared;
 struct {int zone_follow;} tasks[1];
} t1;
static struct unit {
 struct {long pathfinding_surface_index;} input;
 struct {int flying; struct {struct {int guard_location_type,find_new_guard_position;} guard;} action_data;} state;
} unit;
static int attempts, accept;
static int actor_move_to_point(long index, struct point const *p, long surface, long ignore) {
 assert(index==12 && p==&target.position && surface==80657 && ignore==NONE);
 ++attempts;
 return accept;
}
static void send(long tick) {
 struct unit *actor=&unit;
 long absolute=0, actor_index=12, nearest=1;
""" + body + r"""
}
int main(void) {
 t1.tasks[0].zone_follow=1;
 unit.input.pathfinding_surface_index=NONE;
 send(29);
 assert(!attempts && !t1.cleared);
 send(30);
 assert(t1.actor_sent[0]==30 && t1.walked==!PATCHED && attempts==!PATCHED);
 assert(unit.state.action_data.guard.find_new_guard_position==PATCHED);
 unit.input.pathfinding_surface_index=10;
 send(59);
 assert(attempts==!PATCHED);
 send(60);
 assert(t1.cleared==2*PATCHED && attempts==2-PATCHED);
 accept=1;
 send(90);
 assert(t1.walked==3-2*PATCHED && t1.actor_sent[0]==90);
 t1.tasks[0].zone_follow=0;
 accept=0;
 unit.input.pathfinding_surface_index=NONE;
 send(120);
 assert(t1.walked==4-2*PATCHED && attempts==4-PATCHED);
 t1.tasks[0].zone_follow=1;
 unit.state.flying=1;
 accept=1;
 send(150);
 assert(t1.walked==5-2*PATCHED && attempts==5-PATCHED);
 return 0;
}
""", encoding="utf-8")
    subprocess.run([compiler, "-std=c99", f"-DPATCHED={int(patched)}", str(src), "-o", str(exe)],
                   check=True, timeout=30)
    subprocess.run([exe], check=True, timeout=5)


FOLLOW_FIXTURE = r"""
#include <assert.h>
typedef float real;
typedef int boolean;
typedef struct {real x,y,z;} real_point3d;
enum {NONE=-1};
struct firing_position_definition {real_point3d position; int surface_index,group_index;};
struct encounter_definition {struct {int count; struct firing_position_definition row[5];} firing_positions;};
#define TEST_FLAG(mask,bit) ((mask)&(1UL<<(bit)))
#define TAG_BLOCK_GET_ELEMENT(block,i,t) (&(block)->row[i])
static real distance_squared3d(real_point3d const *a, real_point3d const *b) {
    real x=a->x-b->x,y=a->y-b->y,z=a->z-b->z;
    return x*x+y*y+z*z;
}
"""


def test_odst_follow_step(compiler, tmp_path):
    text, step = patched_function("0015-odst-follow-step.patch", "static long t3_follow_step(")
    assert "task->zone_follow && have_player ? &player : NULL" in text
    resolve = text[text.index("boolean moved;"):text.index("if (a1.log >= 2 && follow)")]
    src, exe = tmp_path / "follow.c", tmp_path / "follow.exe"
    src.write_text(FOLLOW_FIXTURE + r"""
static struct {struct {int flying;} state; struct {int pathfinding_surface_index;} input;} unit,*actor=&unit;
static int found=NONE, lookups, moves;
static void actor_find_pathfinding_location(int i) {
    assert(i==1); ++lookups; unit.input.pathfinding_surface_index=found;
}
static int actor_move_to_point(int i, real_point3d const *at, int surface, int ignore) {
    assert(i==1 && surface==9 && ignore==NONE); ++moves;return 1;
}
""" + step + r"""
static int send(int follow,struct firing_position_definition *p) {
    int actor_index=1;
""" + resolve + r"""
    return moved;
}
int main(void) {
    struct encounter_definition def={{5,{{{1,0,0},1,0},{{6,0,0},9,0},{{9,0,0},NONE,0},{{10,0,0},10,1},{{8,0,7},11,0}}}};
    real_point3d here={0}, player={10,0,0};
    assert(t3_follow_step(&def,1,&here,&player)==1);
    assert(t3_follow_step(&def,2,&here,&player)==3);
    assert(t3_follow_step(&def,0,&here,&player)==NONE);
    assert(t3_follow_step(&def,1,&player,&player)==NONE);
    struct firing_position_definition *p=&def.firing_positions.row[1];
    unit.input.pathfinding_surface_index=NONE;
    assert(!send(1,p) && lookups==1 && !moves);
    found=5;
    assert(send(1,p) && lookups==2 && moves==1);
    assert(send(1,p) && lookups==2 && moves==2);
    unit.input.pathfinding_surface_index=NONE;
    assert(send(0,p) && lookups==2 && moves==3);
    unit.state.flying=1;
    assert(send(1,p) && lookups==2 && moves==4);
    return 0;
}
""",encoding="utf8")
    subprocess.run([compiler, "-std=c99", str(src), "-o", str(exe)], check=True, timeout=30)
    subprocess.run([exe], check=True, timeout=5)


def test_odst_follow_retry(compiler, tmp_path):
    text, retry = patched_function("0016-odst-follow-retry.patch", "static long t3_follow_retry(")
    assert "follow_failed[absolute] = moved ? NONE : nearest" in text
    assert text.count("follow_failed[absolute] = NONE") == 3
    src, exe = tmp_path / "retry.c", tmp_path / "retry.exe"
    src.write_text(FOLLOW_FIXTURE + retry + r"""
int main(void) {
    struct encounter_definition def={{5,{{{9,0,7},80161,0},{{6,0,0},NONE,0},
        {{5,0,0},10,1},{{1,0,0},11,0},{{-4,0,0},80216,0}}}};
    real_point3d here={0};
    assert(t3_follow_retry(&def,1,&here,NONE)==NONE);
    assert(t3_follow_retry(&def,1,&here,5)==NONE);
    /* The nearest ledge fails. A ramp behind the guard is still assigned. */
    assert(t3_follow_retry(&def,1,&here,0)==4);
    assert(t3_follow_retry(&def,1,&here,4)==0);
    assert(t3_follow_retry(&def,3,&here,0)==2);
    assert(t3_follow_retry(&def,2,&here,2)==NONE);
    def.firing_positions.count=0;
    assert(t3_follow_retry(&def,1,&here,0)==NONE);
    return 0;
}
""", encoding="utf8")
    subprocess.run([compiler, "-std=c99", str(src), "-o", str(exe)], check=True, timeout=30)
    subprocess.run([exe], check=True, timeout=5)


def test_odst_arena_floors(compiler, tmp_path):
    lines = (PATCHES / "0017-odst-arena-floors.patch").read_text().splitlines(True)
    text = "".join(line[1:] for line in lines if line.startswith(("+", " ")))
    setup = text[text.index("build->survival_floors = FALSE;"):text.index("if (!bsp_write(")]
    wanted = text[text.index('if (env_float("HALO_H3_NAV_FLOORS"'):text.index("\n}\n", text.index('if (env_float("HALO_H3_NAV_FLOORS"'))]
    src, exe = tmp_path / "floors.c", tmp_path / "floors.exe"
    src.write_text(r"""
#include <assert.h>
#include <string.h>
#include <stdlib.h>
enum {FALSE, TRUE};
static struct {int survival_floors, menu_level;} level, *build=&level;
static struct {int multiplayer;} game, *ng=&game;
static int h3_odst=1, part_only, survival=1, floors=1;
static char const *flag;
#define getenv(key) (strcmp(key,"HALO_H3_NAV_ACTORS")==0 ? flag : NULL)
#define env_float(key,d) floors
static int h3_survival_asked(void) { assert(!part_only && h3_odst && !ng->multiplayer); return survival; }
static int choose(const char *name) {
""" + setup + wanted + r"""
}
int main(void) {
    const char *arena="levels\\atlas\\l200\\l200";
    assert(!choose(arena));
    flag="0"; assert(!choose(arena));
    flag="1"; assert(choose(arena));
    assert(!choose(NULL) && !choose("levels\\ui\\mainmenu"));
    part_only=1; assert(!choose(arena)); part_only=0;
    survival=0; assert(!choose(arena)); survival=1;
    floors=0; assert(!choose(arena)); floors=1;
    level.menu_level=1; assert(!choose(arena)); level.menu_level=0;
    game.multiplayer=1; assert(!choose(arena) && choose("levels\\multi\\pit"));
    game.multiplayer=0; h3_odst=0; assert(!choose("levels\\solo\\010"));
    return 0;
}
""", encoding="utf8")
    subprocess.run([compiler, "-std=c99", str(src), "-o", str(exe)], check=True, timeout=30)
    subprocess.run([exe], check=True, timeout=5)


def test_odst_floor_budget(compiler, tmp_path):
    lines = (PATCHES / "0018-odst-islands.patch").read_text().splitlines(True)
    text = "".join(line[1:] for line in lines if line.startswith("+"))
    fit = text[text.index("struct navf_island"):text.index("if (build->survival_floors")]
    src, exe = tmp_path / "budget.c", tmp_path / "budget.exe"
    src.write_text(r"""
#include <assert.h>
#include <string.h>
#include <stdlib.h>
#define NONE (-1)
#define H3_ALIGN
#define TRUE 1
struct navf_face {int count; long v[3];};
struct edge {long face[2];};
struct navf {
    long face_count,vertex_count,edge_count,failed;
    struct navf_face faces[3]; struct edge edges[8]; float vertices[27];
};
static long navf_part(long *parent,long i) {while(i!=parent[i]) i=parent[i]; return i;}
static int paired;
static void navf_edges_pair(struct navf *m) {
    ++paired;
    for(int i=0;i<m->face_count;i++) for(int j=0;j<3;j++)
        assert(m->faces[i].v[j]>=0 && m->faces[i].v[j]<m->vertex_count);
}
""" + fit + r"""
int main(void) {
    float at[3]={0};
    struct navf source={3,9,8,0,{{3,{1,2,3}},{3,{4,5,7}},{3,{4,7,8}}},
        {{{0,-1}},{{0,-1}},{{0,-1}},{{1,2}},{{1,-1}},{{1,-1}},{{2,-1}},{{2,-1}}},
        {999,0,0, 20,0,0, 21,0,0, 22,0,0, 1,0,0, 2,0,0, 998,0,0, 3,0,0, 4,0,0}};
    struct navf m=source;
    navf_fit_arena(&m,at,3,8,9);
    assert(!paired && !memcmp(&m,&source,sizeof(m)));
    navf_fit_arena(&m,at,3,8,7);
    assert(paired==1 && m.face_count==3 && m.vertex_count==7 && m.vertices[18]==4);
    m=source;
    navf_fit_arena(&m,at,2,5,4);
    assert(m.face_count==2 && m.vertex_count==4 && m.vertices[0]==1);
    assert(m.faces[0].v[2]==2 && m.faces[1].v[1]==2 && m.faces[1].v[2]==3);
    m=source;
    navf_fit_arena(&m,at,3,4,9);
    assert(m.face_count==1 && m.vertex_count==3 && m.vertices[0]==20);
    m=source;
    navf_fit_arena(&m,at,3,8,2);
    assert(!m.face_count && !m.vertex_count);
    m=source;
    navf_fit_arena(&m,at,-1,8,9);
    assert(m.failed);
    return 0;
}
""", encoding="utf8")
    subprocess.run([compiler, "-std=c99", str(src), "-o", str(exe)], check=True, timeout=30)
    subprocess.run([exe], check=True, timeout=5)


def test_wave_route_progress(tmp_path, compiler):
    patch = "0019-odst-wave-path.patch"
    functions = "".join(patched_function(patch, signature)[1] for signature in (
        "static boolean play_way_reached(", "static void play_way_end(",
        "static void play_waypoint(", "static boolean play_wave_goal("))
    source = tmp_path / "wave.c"
    exe = tmp_path / "wave.exe"
    source.write_text(r"""
#include <assert.h>
typedef int boolean;
typedef struct { float x, y, z; } real_point3d;
enum { FALSE, TRUE, NONE = -1, _play_goal_none = 0, _play_goal_squad = 1 };
static struct { int on; } survival;
#define h3_survival_state() (&survival)
static struct { long squad_count, clock; } h3s;
static struct {
    int goal_kind, goal_index, path_valid, sub_valid, way_count, way_index;
    long path_clock, headway_clock;
    real_point3d goal, sub, way[2];
    struct { int step_count, step_index; struct { real_point3d point; } steps[2]; } path;
} h3p;
static int live[] = {1, 0, 1}, *h3s_wave_member = live, actor_data = 1;
static float play_distance2d(const real_point3d *a, const real_point3d *b) {
    float d = a->x - b->x; return d < 0 ? -d : d; /* fixture lies on y=0 */
}
static float distance_squared3d(const real_point3d *a, const real_point3d *b) {
    float d = a->x - b->x, z = a->z - b->z;
    return d*d + z*z;
}
static int play_squad_actor(long i, const real_point3d *here, real_point3d *at) {
    *at = *here; at->x += i + 1; return 1;
}
static void play_goal_set(int kind, long i, const real_point3d *at, const char *why) {
    if (kind != h3p.goal_kind || i != h3p.goal_index)
        h3p.headway_clock = h3s.clock;
    h3p.goal_kind = kind; h3p.goal_index = i; h3p.goal = *at;
}
""" + functions + r"""
int main(void) {
    real_point3d here = {0}, point;
    h3s.squad_count = 3;
    assert(!play_wave_goal(&here));
    survival.on = 1;
    assert(play_wave_goal(&here) && h3p.goal_index == 0);
    h3s.clock = 180;
    assert(play_wave_goal(&here) && h3p.goal_index == 2);
    h3s.clock += 45;
    assert(play_wave_goal(&here) && h3p.goal_index == 2);
    live[0] = 0;
    h3s.clock += 180;
    assert(play_wave_goal(&here) && h3p.goal_index == 2);
    h3p.path_clock = h3s.clock;
    h3p.path_valid = h3p.way_count = 1;
    h3p.way[0].z = 2.6f;
    play_waypoint(&here, &point);
    assert(point.z == 2.6f && !h3p.way_index);
    h3p.way[0].z = 0;
    play_waypoint(&here, &point);
    assert(!h3p.path_valid && h3p.path_clock == h3s.clock);
    h3p.way_count = 0;
    h3p.path_valid = h3p.path.step_count = 1;
    h3p.path.steps[0].point.z = 2.6f;
    play_waypoint(&here, &point);
    assert(point.z == 2.6f && !h3p.path.step_index);
    h3s.clock++;
    play_waypoint(&point, &here);
    assert(h3p.path_clock == -100000);
    survival.on = 0;
    h3p.path.step_index = 0;
    point.z = 0;
    play_waypoint(&point, &here);
    assert(h3p.path.step_index == 1);
    return 0;
}
""", encoding="utf-8")
    subprocess.run([compiler, str(source), "-o", str(exe)], check=True, timeout=30)
    subprocess.run([str(exe)], check=True, timeout=5)
