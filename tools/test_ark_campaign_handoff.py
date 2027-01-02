"""Host-only continuation across the Ark network campaign lobby."""
import os
import subprocess

import pytest

from test_ark_firefight import PATCHES, compiler, patched_function


def test_direct_mcc_identity(compiler, tmp_path):
    launcher = (PATCHES.parents[1] / "port/linux/src/ark_inventory.inl").read_text(encoding="utf-8")
    start = launcher.index("static int ark_mcc_file_matches(")
    function = launcher[start:launcher.index("\n}", start) + 2]
    source, exe = tmp_path / "cache_identity.c", tmp_path / "cache_identity.exe"
    source.write_text(r"""
#include <assert.h>
#include <stdint.h>
#include <string.h>
#ifdef _WIN32
#define SDL_strncasecmp _strnicmp
#else
#include <strings.h>
#define SDL_strncasecmp strncasecmp
#endif
typedef int64_t Sint64;
typedef uint32_t Uint32;
#define SDL_Swap32LE(x) (x)
""" + function + r"""
int main(int argc, char **argv) {
    unsigned char h[0x4000] = {0};
    h[9] = 0x40;
    memcpy(h + 0xc0, "L200", 5);
    assert(ark_mcc_file_matches(h, sizeof h, "l200"));
    assert(!ark_mcc_file_matches(h, sizeof h - 1, "l200"));
    assert(!ark_mcc_file_matches(h, sizeof h, "l300"));
    assert(!ark_mcc_file_matches(h, sizeof h, "l20"));
    assert(!ark_mcc_file_matches(h, sizeof h, ""));
    memset(h + 0xc0, 'x', 32);
    assert(!ark_mcc_file_matches(h, sizeof h, "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx"));
    return 0;
}
""")
    subprocess.run([compiler, "-std=c99", str(source), "-o", str(exe)], check=True, timeout=30)
    subprocess.run([exe], check=True, timeout=5)


def test_h3_zoom_per_player(compiler, tmp_path):
    text, getter = patched_function("0076-h3-zoom-aim.patch", "float h3_first_person_aim_fraction(short")
    assert "game == 2 ? HUD1_H2_AIM_K : h3_first_person_aim_fraction(local_player_index)" in text
    state = next(line for line in text.splitlines() if line.startswith("static float h3_fp_view_aim_fraction["))
    source, exe = tmp_path / "zoom.c", tmp_path / "zoom.exe"
    source.write_text("""
#include <assert.h>
#include <string.h>
static float measured = 1, override = -1;
static float h3_fp_env(const char *key, float fallback) {
    if (!strcmp(key, "HALO_H3_FOV_MEASURED")) return measured;
    if (!strcmp(key, "HALO_H3_RETICLE") && override >= 0) return override;
    return fallback;
}
""" + state + "\n" + getter + """
int main(void) {
    assert(h3_first_person_aim_fraction(0) == 0.224f);
    measured = 0;
    assert(h3_first_person_aim_fraction(3) == 7.0f/32.0f);
    override = 0.3f;
    for (short i=0; i<4; ++i) h3_fp_view_aim_fraction[i] = i * 0.125f;
    for (short i=0; i<4; ++i) assert(h3_first_person_aim_fraction(i) == i * 0.125f);
    assert(h3_first_person_aim_fraction(-1) == 0.3f);
    override = 1;
    assert(h3_first_person_aim_fraction(4) == 0);
    return 0;
}
""")
    subprocess.run([compiler, "-std=c99", str(source), "-o", str(exe)], check=True, timeout=30)
    subprocess.run([exe], check=True, timeout=5)


def test_h3_stable_make(compiler, tmp_path):
    patch = (PATCHES / "0079-stable-level.patch").read_text()
    block = patch.split("+++ b/port/linux/game/halo2/h3_make_portable.h\n", 1)[1].split("diff --git", 1)[0]
    header = "".join(line[1:] for line in block.splitlines(True) if line.startswith("+"))
    assert "+\tH3_LEVEL_MAKE_VERSION = 28," in patch
    assert patch.count('+#include "h3_make_portable.h"') == 4
    source, exe = tmp_path / "stable.c", tmp_path / "stable.exe"
    source.write_text(header + r"""
#include <assert.h>
struct row { int key, ordinal; };
static int compare(const void *x, const void *y) {
    return ((const struct row *)x)->key - ((const struct row *)y)->key;
}
int main(void) {
    struct row rows[4097];
    for (int n=1; n<=4097; n=n*2+1) {
        for (int i=0; i<n; i++) rows[i]=(struct row){(i*31)%13,i};
        qsort(rows,n,sizeof(*rows),compare);
        for (int i=1; i<n; i++) {
            assert(rows[i-1].key<=rows[i].key);
            if (rows[i-1].key==rows[i].key) assert(rows[i-1].ordinal<rows[i].ordinal);
        }
    }
    for (int i=1; i<=4096; i++) {
        float x=i/151.0f;
        assert(sinf(x)==(float)sin((double)x));
        assert(atan2f(x,-1.0f)==(float)atan2((double)x,-1.0));
        assert(powf(x,1.5f)==(float)pow((double)x,1.5));
    }
    return 0;
}
""")
    subprocess.run([compiler, str(source), "-o", str(exe), *([] if os.name == "nt" else ["-lm"])], check=True, timeout=30)
    subprocess.run([str(exe)], check=True, timeout=10)


def test_banshee_controls(compiler, tmp_path):
    _, trigger = patched_function("0078-banshee-flight.patch", "void h2_vehicle_gunner_triggers(")
    _, choose = patched_function("0078-banshee-flight.patch", "static unsigned char h3vp_trick_asked(")
    source, exe = tmp_path / "flight.c", tmp_path / "flight.exe"
    source.write_text(r"""
#include <assert.h>
#include <math.h>
typedef int boolean;
typedef float real;
struct vehicle_datum { struct { struct { real i,j; } throttle; } unit; };
enum { H2VP_TRICK_NONE, H2VP_TRICK_LEFT, H2VP_TRICK_RIGHT, H2VP_TRICK_LOOP };
struct unit_datum { long definition_index; struct { long player_index, control_flags; } unit; };
static struct definition { unsigned secondary_on_melee; } gun;
static real boost;
#define NONE (-1)
#define FALSE 0
#define HALO_ENV_ONCE(key) 0
#define platform_log(...) ((void)0)
#define TEST_FLAG(flags,bit) (((flags) >> (bit)) & 1)
#define SET_FLAG(flags,bit,v) ((flags) = ((flags) & ~(1L << (bit))) | ((long)(v) << (bit)))
enum { _unit_control_weapon_secondary_trigger_bit, _unit_control_use_equipment_bit };
static boolean h2_vehicle_secondary_on_melee(long id){return gun.secondary_on_melee & 1;}
static struct definition *h2_vehicle_physics_definition_made(long id){return &gun;}
static real h2_vehicle_boost_value(long id){return boost;}
""" + choose + trigger + r"""
int main(void) {
    struct vehicle_datum v = {0};
    struct unit_datum craft = {0}, pilot = {0};
    for (int mode=0; mode<=3; mode++) {
        if (mode==2) continue;
        gun.secondary_on_melee=mode;
        for (int mask=0; mask<16; mask++) {
            int ai=mask&1, left=(mask>>1)&1, melee=(mask>>2)&1;
            boost=(mask>>3)&1;
            pilot.unit.player_index=ai ? NONE : 0;
            pilot.unit.control_flags=left | (melee<<1);
            craft.unit.control_flags=0x40 | left;
            h2_vehicle_gunner_triggers(1,&craft,&pilot);
            int bomb=(ai || !mode) ? left : melee && !(mode==3 && boost);
            assert(craft.unit.control_flags==(0x40 | bomb));
            assert(pilot.unit.control_flags==(left | (melee<<1)));
        }
    }
    assert(h3vp_trick_asked(&v,1,0)==H2VP_TRICK_NONE);
    v.unit.throttle.j=1;
    assert(h3vp_trick_asked(&v,0,0)==H2VP_TRICK_NONE);
    assert(h3vp_trick_asked(&v,1,1)==H2VP_TRICK_NONE);
    assert(h3vp_trick_asked(&v,1,0)==H2VP_TRICK_LEFT);
    v.unit.throttle.j=-1;
    assert(h3vp_trick_asked(&v,1,0)==H2VP_TRICK_RIGHT);
    v.unit.throttle.j=0;
    v.unit.throttle.i=-1;
    assert(h3vp_trick_asked(&v,1,0)==H2VP_TRICK_LOOP);
    v.unit.throttle.i=1;
    assert(h3vp_trick_asked(&v,1,0)==H2VP_TRICK_NONE);
    return 0;
}
""")
    subprocess.run([compiler, str(source), "-o", str(exe), *([] if os.name == "nt" else ["-lm"])], check=True, timeout=30)
    subprocess.run([str(exe)], check=True, timeout=10)


def test_h3_turret_recovery(compiler, tmp_path):
    patch = "0077-turret-recovery.patch"
    text, note = patched_function(patch, "static void mpbots_turret_failure_note(")
    _, near = patched_function(patch, "static boolean mpbots_turret_failure_near(")
    limits = "\n".join(line for line in text.splitlines() if line.startswith("#define MPBOTS_TURRET_FAILURE"))
    source, exe = tmp_path / "turrets.c", tmp_path / "turrets.exe"
    source.write_text(limits + r"""
#include <assert.h>
#include <math.h>
typedef int boolean;
typedef float real;
typedef struct {float x,y,z;} real_point3d;
#define TRUE 1
#define FALSE 0
#define TICKS_PER_SECOND 30
static long tick;
static long game_time_get(void){return tick;}
static float mpbots_distance2d(const real_point3d *a,const real_point3d *b){
    return hypotf(a->x-b->x,a->y-b->y);
}
static struct {
    struct {long vehicle_index; real_point3d point; long until_tick;} turret_failures[MPBOTS_TURRET_FAILURES];
} mpbots_globals;
""" + note + near + r"""
int main(void){
    real_point3d low={0}, high={0,0,3}, far={9,0,0};
    float reach=MPBOTS_TURRET_FAILURE_REACH;
    mpbots_turret_failure_note(5,&low);
    assert(mpbots_turret_failure_near(5,&low,reach));
    assert(!mpbots_turret_failure_near(6,&low,reach));
    assert(!mpbots_turret_failure_near(5,&high,reach));
    assert(!mpbots_turret_failure_near(5,&far,reach));
    tick=119*TICKS_PER_SECOND;
    assert(mpbots_turret_failure_near(5,&low,reach));
    tick=120*TICKS_PER_SECOND;
    assert(!mpbots_turret_failure_near(5,&low,reach));
    return 0;
}
""")
    subprocess.run([compiler, "-std=c99", source, "-lm", "-o", exe], check=True, timeout=30)
    subprocess.run([exe], check=True, timeout=5)


def test_mcc_menu_level_headers(compiler, tmp_path):
    from harness import function
    launcher = (PATCHES.parents[1] / "port/linux/src/ark_inventory.inl").read_text(encoding="utf-8")
    source, exe = tmp_path / "levels.c", tmp_path / "levels.exe"
    source.write_text(r"""
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#ifdef _WIN32
#define SDL_strncasecmp _strnicmp
#else
#include <strings.h>
#define SDL_strncasecmp strncasecmp
#endif
#define PATH_SIZE 1024
#define SDL_Swap32LE(x) (x)
typedef int64_t Sint64;
typedef uint32_t Uint32;
typedef struct {int type;} SDL_PathInfo;
enum { SDL_PATHTYPE_FILE=1 };
typedef struct { unsigned char bytes[0x4000]; int length; } SDL_IOStream;
static SDL_IOStream first, second;
static int reads;
static SDL_IOStream *SDL_IOFromFile(const char *path, const char *mode) {
    if(!strcmp(path,"local/010_jungle.map") || !strcmp(path,"local/c100.map")) return &first;
    if(!strcmp(path,"local/guardian.map") || !strcmp(path,"local/sc130.map")) return &second;
    return NULL;
}
static int SDL_GetPathInfo(const char *p, SDL_PathInfo *info) {
    info->type=SDL_PATHTYPE_FILE; return SDL_IOFromFile(p,"rb")!=NULL;
}
static int SDL_GetIOSize(SDL_IOStream *stream) {return stream->length;}
static size_t SDL_ReadIO(SDL_IOStream *stream, void *dst, size_t n) {
    reads++;
    if (stream->length<(int)n) return 0;
    memcpy(dst,stream->bytes,n);return n;
}
static void SDL_CloseIO(SDL_IOStream *stream) {(void)stream;}
""" + "\n".join(function(launcher, name) for name in
                  ("ark_mcc_file_matches", "ark_h3_cache", "ark_has_level")) + r"""
int main(void) {
    assert(ark_has_level("local",0,0) && !reads);
    assert(!ark_has_level("local",0,1));
    second.length=0x4000;
    memcpy(second.bytes,"daeh",4);second.bytes[4]=13;second.bytes[9]=0x40;
    memcpy(second.bytes+0x3ffc,"toof",4);
    strcpy((char*)second.bytes+0xc0,"Guardian");
    assert(ark_has_level("local",0,1) && !ark_has_level("local",1,1));
    strcpy((char*)second.bytes+0xc0,"sc130");
    assert(!ark_has_level("local",0,1) && ark_has_level("local",1,1));
    second.length++;
    assert(!ark_has_level("local",1,1));
    second.length--;
    memcpy(second.bytes+0x7fc,"toof",4);
    assert(!ark_has_level("local",1,1));
    return 0;
}
""")
    subprocess.run([compiler, "-std=c99", str(source), "-o", str(exe)], check=True, timeout=30)
    subprocess.run([exe], check=True, timeout=5)


def test_direct_mcc_inventory(compiler, tmp_path):
    src = PATCHES.parents[1] / "port/linux/src"
    launcher = (src / "ark_inventory.inl").read_text(encoding="utf-8")
    functions = []
    for declaration in ("static const char *ark_mcc_folder_problem(",
                        "static const char *ark_mcc_level_problem(",
                        "void ark_mcc_inventory_read("):
        start = launcher.index(declaration)
        functions.append(launcher[start:launcher.index("\n}", start) + 2])
    source, exe = tmp_path / "inventory.c", tmp_path / "inventory.exe"
    source.write_text(r"""
#include <assert.h>
#include <stdio.h>
#ifndef _WIN64
#define _WIN64 1
#endif
#include "ark_component.h"
#define PATH_SIZE 1024
#define HALO_MCC 0
static const char *bad;
static int ark_h3_cache(const char *folder, const char *id, int *complete) {
    assert(!strcmp(folder,"test/Ark/maps_halo3odst") || !strcmp(folder,"test/Ark/maps_halo3_mcc"));
    *complete = strcmp(id,bad) != 0;
    return 1;
}
static int ark_has_level(const char *folder, int odst, int verify) {
    if (verify && !strcmp(bad,"all")) return 0;
    return odst || !strcmp(folder,"test/Ark/maps_halo3_mcc");
}
static int ark_alpha_site_info(const char *folder) {return 0;}
""" + "\n".join(functions) + r"""
int main(void) {
    char folder[PATH_SIZE];
    bad="shared";
    assert(!strcmp(ark_mcc_folder_problem("test/Ark",0,0,folder,NULL),"shared.map"));
    bad="campaign";
    assert(!ark_mcc_folder_problem("test/Ark",0,0,folder,NULL));
    assert(!strcmp(ark_mcc_folder_problem("test/Ark",0,1,folder,NULL),"campaign.map"));
    struct ark_mcc_inventory state = {0};
    bad="shared";
    ark_mcc_inventory_read("test/",1,&state);
    assert(!strcmp(state.missions[0],"shared.map"));
    assert(!strcmp(state.shared_problem,"shared.map"));
    assert(!state.level_verified);
    bad="all";
    ark_mcc_inventory_read("test/",1,&state);
    assert(!state.shared_problem && !state.level_verified);
    bad="campaign";
    ark_mcc_inventory_read("test/",1,&state);
    assert(!strcmp(state.arenas[4],"campaign.map"));
    assert(!state.shared_problem && state.level_verified && !state.campaign_verified);
    assert(!strcmp(state.selected_root,"maps_halo3odst") && !state.nested_maps);
    ark_mcc_inventory_read(NULL,1,&state);
    assert(!state.selected_root && !state.campaign_verified && !state.level_verified);
    bad="h100";
    ark_mcc_inventory_read("test/",1,&state);
    assert(state.campaign_verified);
    for(int a=0;a<ARK_ODST_ARENA_COUNT;a++) {
        if(!strcmp(ark_odst_arenas[a].id,"h100"))
            assert(!strcmp(state.arenas[a],"scenario"));
        else if(ark_alpha_site(a))
            assert(!strcmp(state.arenas[a],ARK_ALPHA_SITE_INFO));
        else assert(!state.arenas[a]);
    }
    for(int m=0;m<ARK_ODST_MISSION_COUNT;m++)
        assert(!!state.missions[m] == !strcmp(ark_odst_missions[m].id,"h100"));
    return 0;
}
""")
    subprocess.run([compiler, "-std=c99", "-I", src, source, "-o", exe], check=True, timeout=30)
    subprocess.run([exe], check=True, timeout=5)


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


def test_campaign_entry_clock(compiler, tmp_path):
    """Only the two blocking Halo 3 network campaign boundaries consume a load marker."""
    patch = "0049-campaign-entry.patch"
    text, clock = patched_function(patch, "real h3_loading_coop_seconds(real elapsed)")
    hook = next(line for line in text.splitlines() if "main_globals.seconds_elapsed = h3_loading_coop_seconds" in line)
    assert text.count("h3e.loaded_since_clock = TRUE;") == 2
    source, exe = tmp_path / "entry.c", tmp_path / "entry.exe"
    source.write_text(r"""
#include <assert.h>
#include <stdlib.h>
#define HALO2(...) __VA_ARGS__
#define FALSE 0
#define NONE (-1)
#define TICKS_PER_SECOND 30
#define platform_log(...) ((void)0)
typedef float real;
static struct { int in, loaded_since_clock, cover_frame; } h3e;
static int h3, coop;
static struct { int movie; real seconds_elapsed; } main_globals;
#define halo3_mode_active() h3
#define network_coop_active() coop
""" + clock + r"""
static real frame(real seconds_elapsed) {
    main_globals.seconds_elapsed=seconds_elapsed;
""" + hook + r"""
    return main_globals.seconds_elapsed;
}
int main(void) {
    h3e.loaded_since_clock=1;
    h3e.in=1;
    coop=1;
    assert(frame(.25f)==.25f);
    h3=1; coop=0;
    assert(frame(.25f)==.25f);
    coop=1; main_globals.movie=1;
    assert(frame(.25f)==.25f);
    main_globals.movie=0;
    assert(frame(18.f)==1.f/30);
    assert(frame(.25f)==.25f);
    h3e.loaded_since_clock=1;
    assert(frame(3.9f)==1.f/30);
    assert(frame(.12f)==.12f);
    h3e.loaded_since_clock=1;
    assert(frame(.008f)==.008f && !h3e.loaded_since_clock);
    h3e.in=0; h3e.loaded_since_clock=1;
    assert(frame(.25f)==.25f);
    return 0;
}
""", encoding="utf8")
    subprocess.run([compiler, "-std=c99", str(source), "-o", str(exe)], check=True, timeout=30)
    subprocess.run([exe], check=True, timeout=5)


def test_campaign_mcc_cube_faces(compiler, tmp_path, monkeypatch):
    """Compare the actual MCC reflection and horizon offsets with all six tagged faces."""
    _, mapping = patched_function("0047-cube-reflection.patch", "H3_ALIGN static int h3cube_mcc_face(")
    horizon = (PATCHES / "0048-cube-horizon.patch").read_text(encoding="utf8")
    offset = next(line.split("bytes + ", 1)[1].rstrip(",") for line in horizon.splitlines()
                  if line.startswith("+") and "bytes + " in line and "mip_bytes(" in line)
    source, exe = tmp_path / "cube.c", tmp_path / "cube.exe"
    source.write_text(r"""
#include <assert.h>
#include <stdlib.h>
#define H3_ALIGN
#define mip_bytes(format, w, h) ((w)*(h)*4)
""" + mapping + r"""
int main(int argc, char **argv) {
    unsigned long side=16;
    const int faces[]={0,2,1,3,4,5};
    for (int face=0; face<6; face++) {
        unsigned long at=""" + offset + r""";
        assert(at==1024UL*faces[face]);
        assert(h3cube_mcc_face(face)==(argc==1 ? faces[face] : face));
    }
    return 0;
}
""", encoding="utf8")
    subprocess.run([compiler, "-std=c99", str(source), "-o", str(exe)], check=True, timeout=30)
    monkeypatch.delenv("HALO_H3_MCC_CUBE_FACES", raising=False)
    subprocess.run([exe], check=True, timeout=5)
    monkeypatch.setenv("HALO_H3_MCC_CUBE_FACES", "0")
    subprocess.run([exe, "stored"], check=True, timeout=5)


def test_campaign_late_join_profile(compiler, tmp_path):
    """Late guests use the selected scenario profile, without touching armed players."""
    _, join = patched_function("0023-h3-campaign-join-profile.patch",
                               "void h3_campaign_join_equipment(long player_index)\n{\n\tshort slot;")
    source, exe = tmp_path / "join.c", tmp_path / "join.exe"
    source.write_text(r"""
#include <assert.h>
#define TRUE 1
#define NONE -1
#define _game_connection_network_server 2
#define platform_log(...) ((void)0)
static struct { short spawn_profile; } h3s;
static int active = 1, connection = 2, weapons, grants;
static long body = 93;
static short guest = 1;
static int h3_coop_active(void) { return active; }
static int game_connection(void) { return connection; }
static short h3_coop_player_slot(long player) { assert(player == 17); return guest; }
static long player_slot_unit(short index) { assert(index == guest && guest > 0); return body; }
static int unit_get_weapon_count(long id) { assert(id != NONE && id == body); return weapons; }
static void equipment_step(long packed, int reset, const char *reason) {
    assert((packed >> 16) == guest && (packed & 0xffff) == 7 && reset);
    ++grants;
    weapons = 2;
}
""" + join + r"""
int main(void) {
    h3_campaign_join_equipment(17); /* No mission fallback. */
    h3s.spawn_profile = 7;
    active = 0;
    h3_campaign_join_equipment(17);
    active = 1;
    connection = 1;
    h3_campaign_join_equipment(17);
    connection = 2;
    guest = 0;
    h3_campaign_join_equipment(17);
    guest = NONE;
    h3_campaign_join_equipment(17);
    guest = 1;
    body = NONE;
    h3_campaign_join_equipment(17);
    body = 93;
    weapons = 1;
    h3_campaign_join_equipment(17);
    assert(grants == 0 && weapons == 1);
    for (guest = 1; guest <= 3; ++guest) {
        weapons = 0;
        h3_campaign_join_equipment(17);
        h3_campaign_join_equipment(17);
        assert(grants == guest && weapons == 2);
    }
    return 0;
}
""", encoding="utf8")
    subprocess.run([compiler, "-std=c99", str(source), "-o", str(exe)], check=True, timeout=30)
    subprocess.run([exe], check=True, timeout=5)


def test_campaign_mcc_training_controls(compiler, tmp_path):
    patch, controls = patched_function("0024-h2-training-controls.patch", "static void text_training_controls(")
    assert "if (!h2_text.xbox_source)\n\t\ttext_training_controls(h2_text.training);" in patch
    source, exe = tmp_path / "training.c", tmp_path / "training.exe"
    source.write_text(r"""
#include <assert.h>
#include <wchar.h>
#define NUMBEROF(a) (sizeof(a) / sizeof((a)[0]))
enum { TOKEN_BUTTON = 0xf000 };
""" + controls + r"""
static void check(const wchar_t *input, const wchar_t *expected) {
    wchar_t prompt[256];
    assert(wcslen(input) < NUMBEROF(prompt));
    wcscpy(prompt, input);
    text_training_controls(prompt);
    assert(wcscmp(prompt, expected ? expected : input) == 0);
}
int main(void) {
#define MOVE L"\uf010"
#define LOOK L"\uf011"
#define ALT(k) L"\nPress " k L"\nPress " k L", Hold " k L", Press " k
    check(LOOK L" at beacon" ALT(LOOK) L" or Press " LOOK, LOOK L" at beacon");
    check(MOVE L" inside" ALT(MOVE) L", Press " MOVE, MOVE L" inside");
    check(MOVE L" inside" ALT(MOVE) L" or Press " MOVE, MOVE L" inside");
    check(MOVE L" inside" ALT(MOVE) L" or Press " LOOK, NULL);
    check(LOOK L" up" ALT(LOOK) L" or Press " LOOK L"\nKeep moving", NULL);
    check(LOOK L" up" ALT(LOOK), NULL);
    check(LOOK L" up\nPress " MOVE, NULL);
    check(L"Press " LOOK L" to turn", NULL);
    check(L"\uf002 up" ALT(L"\uf002") L" or Press \uf002", NULL);
    check(L"", NULL);
    return 0;
}
""", encoding="utf8")
    subprocess.run([compiler, "-std=c99", str(source), "-o", str(exe)], check=True, timeout=30)
    subprocess.run([exe], check=True, timeout=5)


def test_h3_carry_pose_grids(compiler, tmp_path):
    """Use the overlay's own grid only when it resolves a Halo 3 mismatch."""
    patch = "0025-h3-carry-poses.patch"
    text, fits = patched_function(patch, "H2_ALIGN static boolean screen_fits(")
    _, data = patched_function(patch, "H2_ALIGN static unsigned char const *screen_data(")
    assert '{ "mgt", "turret", "mgt", TRUE }' in text
    assert text.count("screen_data(graph, e, screens, count)") == 3
    source, exe = tmp_path / "grids.c", tmp_path / "grids.exe"
    source.write_text(r"""
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#define H2_ALIGN
#define FALSE 0
typedef int boolean;
struct h2_graph {
    int names_loose, screen_used, a_screen, a_frames, blend_screen_size;
    unsigned char rows[20 * 28];
};
#define LAYOUT(graph) (graph)
static const char *setting_override;
#define getenv(name) setting_override
static short read16(const unsigned char *p) { return (short)(p[0] | (p[1] << 8)); }
static const void *src_at(struct h2_graph *g, unsigned long off, unsigned long size) {
    assert(off + size <= sizeof(g->rows));
    return g->rows + off;
}
""" + fits + data + r"""
int main(void) {
    struct h2_graph g = {1, 0x12, 0x0c, 0x10, 0x1c, {0}};
    unsigned char e[0x88] = {0};
    unsigned char *base = g.rows + 28 + 4, *own = g.rows + 7*28 + 4;
    base[8] = base[10] = base[20] = base[22] = 1;
    own[8] = own[10] = 2;
    own[20] = own[22] = 1;
    e[0x12] = 1;
    e[0x0c] = 7;
    e[0x10] = 15;
    assert(screen_data(&g, e, 0, 8) == own);
    setting_override = "0";
    assert(screen_data(&g, e, 0, 8) == base);
    setting_override = NULL;
    g.names_loose = 0;
    assert(screen_data(&g, e, 0, 8) == base);
    g.names_loose = 1;
    g.screen_used = 0x0c;
    assert(screen_data(&g, e, 0, 8) == own);
    g.screen_used = 0x12;
    assert(screen_data(&g, e, 0, 7) == base);
    e[0x10] = 9;
    assert(screen_data(&g, e, 0, 8) == base);
    e[0x10] = 21;
    assert(screen_data(&g, e, 0, 8) == base);
    e[0x10] = 15;
    base[8] = base[10] = 2;
    assert(screen_data(&g, e, 0, 8) == base);
    e[0x12] = 255;
    assert(screen_data(&g, e, 0, 8) == own);
    e[0x0c] = 255;
    assert(!screen_data(&g, e, 0, 8));
    e[0x0c] = 7;
    own[8] = own[9] = 255;
    own[10] = 5;
    assert(!screen_data(&g, e, 0, 8));
    return 0;
}
""", encoding="utf8")
    subprocess.run([compiler, "-std=c99", str(source), "-o", str(exe)], check=True, timeout=30)
    subprocess.run([exe], check=True, timeout=5)


@pytest.mark.parametrize("component", ["ark", "ce"])
def test_campaign_guest_reserve(compiler, tmp_path, component):
    """Both campaign receivers preserve the authored allowance, subject to prediction."""
    signature = "static short distributed_campaign_reserve_limit("
    if component == "ark":
        text, limit = patched_function("0026-campaign-reserve.patch", signature)
        start = text.index("#ifdef HALO_HALO2", text.index("short loaded = inventory->"))
        capacity = 32
    else:
        text = (PATCHES.parents[1] / "port/linux/game/network_objects.c").read_text()
        start = text.index(signature)
        limit = text[start:text.index("\n}\n", start) + 3]
        start = text.index("if (!predicting", text.index("short loaded = inventory->", start))
        capacity = 256
    apply_ammo = text[start:text.index("\n\t\t}", start)]
    source, exe = tmp_path / "reserve.c", tmp_path / "reserve.exe"
    source.write_text(f"#define PROFILE_CAP {capacity}\n" + r"""
#include <assert.h>
#include <stddef.h>
#define HALO_HALO2 1
#define NONE (-1)
#define MIN(a,b) ((a)<(b)?(a):(b))
#define MAX(a,b) ((a)>(b)?(a):(b))
#define distributed_client_own_settled(time) 0
static int predicting;
struct grant { struct { long index; } weapon; short rounds_loaded, rounds_total; };
struct scenario_starting_profile { struct grant primary_weapon, secondary_weapon; };
struct scenario { struct { long count; struct scenario_starting_profile rows[PROFILE_CAP]; } starting_profiles; };
static struct scenario map, *active = &map;
static int ark=1, coop=1, reads;
static int halo2_mode_active(void) { return ark; }
static int network_coop_active(void) { return coop; }
static struct scenario *global_scenario_get(void) { ++reads; return active; }
#define TAG_BLOCK_GET_ELEMENT(block,i,type) (&(block)->rows[i])
""" + limit + r"""
static int receive(long player, long tag, short magazine, short total, short loaded,
                   short total_maximum, short clip) {
    struct { struct { long player_index; } unit; } u={{player}}, *unit=&u;
    struct { long definition_index; } w={tag}, *weapon=&w;
    struct { short rounds_loaded_maximum; } d={clip}, *magazine_definition=&d;
    struct { short rounds_total, rounds_loaded; } m={0}, *state=&m;
""" + apply_ammo + r"""
    return state->rounds_total + state->rounds_loaded;
}
#define RIFLE 0x10062a
#define AR(n) receive(1,RIFLE,0,n,32,352,32)
int main(void) {
    map.starting_profiles.count=2;
    map.starting_profiles.rows[0].primary_weapon=(struct grant){{RIFLE},32,480};
    map.starting_profiles.rows[1].secondary_weapon=(struct grant){{4},36,144};
    assert(AR(300)==332 && AR(-1)==32);
    assert(receive(1,RIFLE,1,480,32,352,32)==384);
    assert(receive(NONE,RIFLE,0,480,32,352,32)==384);
    assert(receive(1,RIFLE,0,480,32,0,0)==0);
#if PROFILE_CAP == 32
    ark=0; assert(AR(480)==384);
#else
    predicting=1; assert(AR(480)==0); predicting=0;
#endif
    ark=1; coop=0; assert(AR(480)==384);
    assert(reads==0);
    coop=1;
    assert(AR(480)==512 && AR(448)==480 && AR(32767)==512);
    assert(receive(0,RIFLE,0,480,90,352,32)==512);
    assert(receive(0,RIFLE,0,480,17,352,32)==497);
    assert(receive(1,0x20062a,0,480,32,352,32)==384);
    assert(receive(1,4,0,200,36,108,36)==180);
    assert(receive(1,4,0,140,36,108,36)==176);
    map.starting_profiles.count=PROFILE_CAP;
    map.starting_profiles.rows[PROFILE_CAP-1].primary_weapon=(struct grant){{5},4,64};
    assert(receive(1,5,0,64,4,24,4)==68 && receive(1,5,0,99,4,24,4)==68);
    map.starting_profiles.count=PROFILE_CAP+1; assert(AR(480)==384);
    map.starting_profiles.count=0; assert(AR(480)==384);
    active=NULL; assert(AR(480)==384);
    return 0;
}
""", encoding="utf8")
    subprocess.run([compiler, "-std=c99", str(source), "-o", str(exe)], check=True, timeout=30)
    subprocess.run([exe], check=True, timeout=5)


def test_campaign_fall_marker(compiler, tmp_path):
    text, marker = patched_function("0027-campaign-falls.patch", "static byte distributed_h3_fall_marker(")
    # Exercise the sender, the actual BSP hold condition and the marker itself.
    send = text[text.index("if (game_connection() == _game_connection_network_server)"):
                text.index("state->unit_flags |= distributed_h3_fall_marker(state);") +
                len("state->unit_flags |= distributed_h3_fall_marker(state);")]
    first = text.index("if (network_coop_active() && scenario_leaf_index_from_point")
    hold = text[first:text.index("\n\t}", first) + 3]
    source, exe = tmp_path / "falls.c", tmp_path / "falls.exe"
    source.write_text(r"""
#include <assert.h>
typedef unsigned char byte, boolean;
#define HALO_HALO2 1
#define NONE (-1)
#define UNIT_WORLD_BOUND 50000
#define _distributed_unit_placed_bit 1
#define TEST_FLAG(value,bit) ((value) & (1 << (bit)))
#define _game_connection_network_server 1
static int h3=1, odst, coop=1, parts=1, installed, made, server=1, held;
static int game_connection(void) { return server; }
static int halo3_mode_active(void) { return h3; }
boolean halo3odst_mode_active(void) { return odst; }
boolean h3_level_parts_on(void) { return parts; }
long h3_level_parts_installed(void) { return installed; }
long h3_level_made_bsp(void) { return made; }
static int network_coop_active(void) { return coop; }
static int distributed_point_valid(int const *p, int bound) { return *p < bound; }
static int scenario_leaf_index_from_point(int const *p) { return *p > 0 ? NONE : 0; }
static struct { struct { int position; } object; } body;
#define object_get(i) (&body)
struct distributed_unit_state { struct { short k; } velocity; int position; byte flags, unit_flags; };
""" + marker + r"""
static void send_state(struct distributed_unit_state *state) {
    """ + send + r"""
}
static void correct(struct distributed_unit_state *state) {
    held=1;
    """ + hold + r"""
    held=0;
}
int main(void) {
    struct distributed_unit_state s={{-1},1,2,3};
    for (installed=0; installed<32; installed++) {
        s.unit_flags=3; server=0; send_state(&s); assert(s.unit_flags==3);
        correct(&s); assert(held);
        server=1; send_state(&s); assert((s.unit_flags&3)==3);
        correct(&s); assert(!held);
        installed^=1; correct(&s); assert(held); installed^=1;
    }
    correct(&s); assert(held);
    installed=-1; made=31; correct(&s); assert(held);
    parts=0; correct(&s); assert(!held);
    s.velocity.k=0; correct(&s); assert(held);
    s.velocity.k=-1; s.flags=0; correct(&s); assert(held);
    s.flags=2; h3=0; correct(&s); assert(held);
    h3=1; odst=1; correct(&s); assert(held);
    odst=0; s.position=UNIT_WORLD_BOUND; correct(&s); assert(held);
    s.position=0; assert(!distributed_h3_fall_marker(&s)); correct(&s); assert(!held);
    s.position=1; coop=0; assert(!distributed_h3_fall_marker(&s)); correct(&s); assert(!held);
    return 0;
}
""", encoding="utf8")
    subprocess.run([compiler, "-std=c99", str(source), "-o", str(exe)], check=True, timeout=30)
    subprocess.run([exe], check=True, timeout=5)


def test_campaign_clock_recovery(compiler, tmp_path):
    text, _ = patched_function("0027-campaign-falls.patch", "long distributed_h3_campaign_ticks(long local,")
    current = "0060-client-ordered-time.patch"
    body, select = patched_function(current, "boolean distributed_pace_client(void)")
    _, uncovered = patched_function(current, "long distributed_uncovered_ticks(long due, long taken, long local)")
    _, recover = patched_function(current, "long distributed_h3_campaign_ticks(long local,")
    _, threshold = patched_function(current, "long game_time_client_catch_up_ticks(")
    pace = select + uncovered + recover + threshold
    assert body.index("ticks_elapsed = distributed_uncovered_ticks") < body.index("game_time_client_guard.taken_this_frame = 0;")
    assert "!game_time_client_guard.engaged && game_time_client_guard.ticks_left == 0" in text
    source, exe = tmp_path / "clock.c", tmp_path / "clock.exe"
    source.write_text(r"""
#include <assert.h>
typedef unsigned char boolean;
typedef float real;
#define TICKS_PER_SECOND 30
#define CLIENT_CLOCK_WINDOW_MILLISECONDS 2000
#define CLIENT_CLOCK_AHEAD_TICKS 15
#define MIN(a,b) ((a)<(b)?(a):(b))
#define MAX(a,b) ((a)>(b)?(a):(b))
static long distributed_host_time=120;
static unsigned long now=5000, distributed_host_time_received=5000;
static real distributed_own_round_trip;
static struct { int heard; } distributed_host_heard={1};
#define HALO_HALO2 1
#define GAME_TIME_CLIENT_GUARD_TICKS 4
static struct {long taken_this_frame, ticks_left, limit;} game_time_client_guard;
static int h3=1, odst, coop=1, sync=1, mixed, title;
int halo2_mode_game(void) { return title; }
boolean h2_tag_map_other_set(void) { return mixed; }
static int halo3_mode_active(void) { return h3; }
boolean halo3odst_mode_active(void) { return odst; }
static int network_coop_active(void) { return coop; }
static int network_objects_client_synchronized(void) { return sync; }
static unsigned long system_milliseconds(void) { return now; }
""" + pace + r"""
#define STEP(t) distributed_h3_campaign_ticks(t,1,30,30.f)
int main(void) {
    assert(STEP(105)==2 && STEP(120)==1 && STEP(122)==0);
    assert(distributed_h3_campaign_ticks(105,1,1,30.f)==1);
    assert(distributed_h3_campaign_ticks(105,0,30,30.f)==0);
    assert(distributed_h3_campaign_ticks(105,5,5,30.f)==5);
    assert(distributed_h3_campaign_ticks(105,1,30,0.f)==1);
    assert(STEP(40)==1 && STEP(200)==1);
    distributed_own_round_trip=6; assert(STEP(124)==1);
    distributed_own_round_trip=0; now+=200; assert(STEP(125)==1);
    now+=1800; assert(STEP(122)==1 && STEP(105)==1);
    now=5000; sync=0; assert(STEP(105)==1);
    sync=1; h3=0; assert(STEP(105)==1);
    assert(distributed_uncovered_ticks(20,42,120)==20);
    game_time_client_guard.taken_this_frame=57;
    assert(game_time_client_catch_up_ticks()==30);
    title=2; coop=0; assert(STEP(104)==2);
    assert(game_time_client_catch_up_ticks()==0);
    game_time_client_guard.taken_this_frame=0;
    game_time_client_guard.ticks_left=1; game_time_client_guard.limit=6;
    assert(game_time_client_catch_up_ticks()==6);
    game_time_client_guard.ticks_left=0;
    assert(game_time_client_catch_up_ticks()==30);
    assert(distributed_uncovered_ticks(30,87,102)==18);
    assert(distributed_uncovered_ticks(3,87,102)==3);
    assert(distributed_uncovered_ticks(30,57,60)==0);
    sync=0; assert(distributed_uncovered_ticks(30,87,102)==0);
    sync=1; now+=2000; assert(distributed_uncovered_ticks(30,87,102)==0);
    now=5000;
    assert(distributed_uncovered_ticks(20,42,120)==0);
    assert(distributed_uncovered_ticks(44,42,120)==2);
    assert(distributed_uncovered_ticks(1,0,120)==1);
    mixed=1; assert(STEP(104)==2 && STEP(119)==1 && STEP(122)==0);
    sync=0; assert(STEP(104)==1);
    sync=1; now+=2000; assert(STEP(104)==1);
    now=5000; title=0; assert(STEP(104)==1);
    title=3; coop=1; mixed=0;
    h3=1; odst=1; assert(STEP(105)==1);
    assert(distributed_uncovered_ticks(20,42,120)==20);
    odst=0; coop=0; assert(STEP(105)==2);
    assert(distributed_uncovered_ticks(20,42,120)==0);
    assert(STEP(122)==0 && STEP(119)==1);
    coop=1; distributed_host_time=-1; assert(STEP(122)==1);
    return 0;
}
""", encoding="utf8")
    subprocess.run([compiler, "-std=c99", str(source), "-o", str(exe)], check=True, timeout=30)
    subprocess.run([exe], check=True, timeout=5)


def test_campaign_driver_orders(compiler, tmp_path):
    """Keep cs_run_command_script's target separate from its command argument."""
    lines = (PATCHES / "0029-campaign-driver-orders.patch").read_text().splitlines(True)
    code = "".join(line[1:] for line in lines if line.startswith(("+", " ")))
    start = code.index("if (ai && expression_script(ai)")
    end = code.index("step_add(_step_cs_run,", start)
    body = code[start:code.index(";", end) + 1]
    source, exe = tmp_path / "driver.c", tmp_path / "driver.exe"
    source.write_text(r"""
#include <assert.h>
#include <string.h>
#define NONE (-1)
#define H3S_EXPRESSION_VALUE 9
static struct { struct { const char *name; } scripts[1]; } h3s;
static unsigned char nodes[4][24];
static unsigned long get32(const unsigned char *p) {
    return p[0] | p[1]<<8 | p[2]<<16 | (unsigned long)p[3]<<24;
}
#define get16(p) ((p)[0] | (p)[1]<<8)
#define expression_next(p) get32((p)+8)
#define expression_script(p) ((p)[6]==10 ? 0 : NONE)
static const unsigned char *expression_at(unsigned long i) { return i<4 ? nodes[i] : NULL; }
#define step_add(kind, target, command) return (unsigned long)(target)&0xffffffffUL
static unsigned long order(const unsigned char *ai, long index) {
""" + body + r"""
    return 0;
}
int main(void) {
    /* Outer script goes to command 3. The call at 1 names location 2. */
    h3s.scripts[0].name="ai_get_driver";
    nodes[0][6]=10; nodes[0][8]=3; nodes[0][16]=1;
    nodes[1][6]=9; nodes[1][8]=2;
    nodes[2][6]=9; memset(nodes[2]+8,255,4);
    nodes[2][19]=128; nodes[2][18]=2;
    assert(order(nodes[0],271)==0x80020000UL);
    assert(order(nodes[2],271)==0x80020000UL);
    assert(!order(nodes[0],NONE));
    h3s.scripts[0].name="player1"; assert(!order(nodes[0],271));
    h3s.scripts[0].name="ai_get_driver";
    nodes[2][19]=32; assert(!order(nodes[0],271));
    nodes[2][19]=128; nodes[2][8]=1; assert(!order(nodes[0],271));
    nodes[2][8]=255; nodes[2][6]=10; assert(!order(nodes[0],271));
    nodes[1][8]=90; assert(!order(nodes[0],271));
    nodes[0][16]=90; assert(!order(nodes[0],271));
    return 0;
}
""", encoding="utf8")
    subprocess.run([compiler, "-std=c99", str(source), "-o", str(exe)], check=True, timeout=30)
    subprocess.run([exe], check=True, timeout=5)


def test_scripted_guest_first_spawn(compiler, tmp_path):
    """Opening script request only. Never respawn an existing or dead player."""
    _, spawn = patched_function("0030-campaign-guest-boarding.patch",
                                "void players_coop_spawn_scripted_rider(long player_index)")
    source, exe = tmp_path / "rider.c", tmp_path / "rider.exe"
    source.write_text(r"""
#include <assert.h>
#include <stddef.h>
#define NONE (-1)
#define _game_connection_network_server 1
#define COOP_LEVEL_START_TICKS 60
static struct player_datum {
    int quit_out_of_game;
    struct { int deaths; } statistics;
    long unit_index;
} guest;
static int server=1, coop=1, engine=0, tick=9, spawns;
#define game_connection() server
#define network_coop_active() coop
#define game_engine_running() engine
#define game_time_get() tick
static struct player_datum *player_try_and_get(long index) { return index==1 ? &guest : NULL; }
static void player_spawn(long index) { assert(index==1); ++spawns; guest.unit_index=51; }
""" + spawn + r"""
int main(void) {
    guest.unit_index=NONE;
    players_coop_spawn_scripted_rider(NONE);
    players_coop_spawn_scripted_rider(8);
    server=0; players_coop_spawn_scripted_rider(1);
    server=1; coop=0; players_coop_spawn_scripted_rider(1);
    coop=1; engine=1; players_coop_spawn_scripted_rider(1);
    engine=0; tick=60; players_coop_spawn_scripted_rider(1);
    tick=9; guest.quit_out_of_game=1; players_coop_spawn_scripted_rider(1);
    guest.quit_out_of_game=0; guest.statistics.deaths=1; players_coop_spawn_scripted_rider(1);
    assert(!spawns);
    guest.statistics.deaths=0; players_coop_spawn_scripted_rider(1);
    players_coop_spawn_scripted_rider(1);
    assert(spawns==1 && guest.unit_index==51);
    return 0;
}
""", encoding="utf8")
    subprocess.run([compiler, "-std=c99", str(source), "-o", str(exe)], check=True, timeout=30)
    subprocess.run([exe], check=True, timeout=5)


def test_campaign_section_recovery_and_queue(compiler, tmp_path):
    """A refused switch cannot reuse another BSP's floor or cancel an active make."""
    def body(name):
        lines = (PATCHES / name).read_text().splitlines(True)
        return "".join(line[1:] for line in lines if line.startswith(("+", " ")))
    floor = body("0031-campaign-floor-recovery.patch")
    guard = next(row for row in floor.splitlines() if "if (check && !floor_after" in row)
    queue = body("0032-campaign-zone-priority.patch")
    trim = queue[queue.index("void h3_level_parts_trim"):queue.index("for (bsp = 0; bsp < PARTS_MAXIMUM; bsp++)")]
    urgent = queue[queue.index("parts_worker_urgent = TRUE;"):]
    source, exe = tmp_path / "sections.c", tmp_path / "sections.exe"
    source.write_text(r"""
#include <assert.h>
#include <string.h>
#define NONE (-1)
#define TRUE 1
#define FALSE 0
#define PART_NONE 0
#define PART_MAKING 1
#define platform_log(...) ((void)0)
#define __atomic_load_n(p, order) (*(p))
static struct { int inside_valid, inside_bsp; } h3s;
static struct { long queue[8], queued; int lock; } parts_worker;
static struct { long on, installed, window_slots; unsigned long window_used;
    struct h3_part { int state, window_plus1; } part[8]; } parts;
static int parts_worker_urgent;
static void pthread_mutex_lock(int *l) { assert(!*l); *l=1; }
static void pthread_mutex_unlock(int *l) { assert(*l); *l=0; }
static int h3_level_part_request(long bsp) { assert(parts_worker_urgent); return parts.part[bsp].state; }
static int recover(int check,int floor_before,int floor_after,int installed) {
""" + guard + r"""
    return 1;
    return 0;
}
""" + trim + r"""
}
static int urgent(long bsp) {
    int state;
""" + urgent + r"""
int main(void) {
    h3s.inside_valid=1; h3s.inside_bsp=0;
    assert(!recover(1,0,0,4));
    h3s.inside_bsp=4;
    assert(recover(1,0,0,4));
    assert(!recover(1,1,0,4) && !recover(1,0,1,4));
    h3s.inside_valid=0; assert(!recover(1,0,0,4));
    parts.on=1; parts.installed=2; parts.window_slots=5; parts.window_used=31;
    for(int i=0;i<5;i++) {
        parts.part[i].state=PART_MAKING;
        parts.part[i].window_plus1=i+1;
        if(i<4) parts_worker.queue[parts_worker.queued++]=i;
    }
    h3_level_parts_trim((1u<<0)|(1u<<3));
    assert(parts_worker.queued==3 && parts.window_used==29);
    assert(!parts.part[1].state && !parts.part[1].window_plus1);
    assert(parts.part[4].state==PART_MAKING && parts.part[2].state==PART_MAKING);
    assert(urgent(3)==PART_MAKING && urgent(3)==PART_MAKING);
    assert(urgent(4)==PART_MAKING && !urgent(1));
    assert(parts_worker.queue[0]==3 && parts_worker.queue[1]==0 && parts_worker.queue[2]==2);
    assert(!parts_worker.lock && !parts_worker_urgent);
    return 0;
}
""", encoding="utf8")
    subprocess.run([compiler, "-std=c99", str(source), "-o", str(exe)], check=True, timeout=30)
    subprocess.run([exe], check=True, timeout=5)


def test_campaign_cache_eviction(compiler, tmp_path):
    """A stream stays at its original address when an older page is released."""
    patch = "0033-campaign-page-reuse.patch"
    text, drop = patched_function(patch, "H3_ALIGN static void kept_let_go(")
    _, clear = patched_function(patch, "H3_ALIGN static void kept_let_go_all(struct h3_cache *cache)\n{")
    _, budget = patched_function(patch, "H3_ALIGN static unsigned long long kept_budget(")
    _, acquire = patched_function(patch, "H3_ALIGN static struct h3_kept *kept_for(")
    fields = text[text.index("struct h3_kept\n"):text.index("/* (the log) bytes given")]
    source, exe = tmp_path / "pages.c", tmp_path / "pages.exe"
    source.write_text(r"""
#include <assert.h>
#include <string.h>
#include <stdlib.h>
#define H3_ALIGN
#define H3_KEPT_MAXIMUM 3
#define H3_ACCESS_PAGE_LEAST 2
#define H3_WINDOW 64
#define Z_OK 0
#define TRUE 1
#define kept_bytes_alloc malloc
#define kept_bytes_free free
#define platform_log(...) ((void)0)
typedef int boolean;
typedef struct stream { struct stream *self; } z_stream;
static int streams;
static int inflateInit2(z_stream *s,int bits) { assert(bits==-15); s->self=s; streams++; return 0; }
static void inflateEnd(z_stream *s) { assert(s==s->self); streams--; }
static const char *setting_value;
#define getenv(key) setting_value
#define kept_budget get_test_budget
""" + budget + r"""
#undef kept_budget
#undef getenv
static unsigned long long kept_budget(void) { return 20; }
struct h3_page_request { int done, size; };
struct h3_cache {
""" + fields + "\n};\n" + drop + clear + acquire + r"""
int main(void) {
    setting_value = getenv("TEST_PAGE_MB");
    assert(get_test_budget() == strtoull(getenv("TEST_EXPECT_BYTES"), NULL, 10));
    struct h3_cache c={0};
    struct h3_page_request r={0,1}, *items[]={&r};
    #define PAGE(id,size) kept_for(&c,id,size,items,1)
    assert(!PAGE(8,2) && !PAGE(8,21));
    r.done=1; assert(!PAGE(8,3)); r.done=0;
    struct h3_kept *a=PAGE(1,9), *b=PAGE(2,9);
    assert(a && b && streams==2);
    b->made=5;
    assert(PAGE(3,9)==a);
    assert(PAGE(2,9)==b && b->made==5);
    assert(c.kept_bytes==18 && streams==2);
    assert(PAGE(4,20) && streams==1);
    assert(PAGE(5,3) && PAGE(6,3) && PAGE(7,3));
    assert(PAGE(5,3) && PAGE(8,3));
    assert(c.kept_count==3 && c.kept_bytes==9 && streams==3);
    kept_let_go_all(&c);
    assert(!c.kept_count && !c.kept_bytes && !streams);
    return 0;
}
""", encoding="utf8")
    subprocess.run([compiler, "-std=c99", str(source), "-o", str(exe)], check=True, timeout=30)
    import os
    for value, expected in [(None, 0), ("0", 0), ("1", 1 << 20), ("1024", 1 << 30),
                            ("1025", 0), ("-5", 0), ("4mb", 0), ("9999999999999999999999", 0)]:
        env = dict(os.environ, TEST_EXPECT_BYTES=str(expected))
        env.pop("TEST_PAGE_MB", None)
        if value is not None:
            env["TEST_PAGE_MB"] = value
        subprocess.run([exe], check=True, timeout=5, env=env)


def test_halo3_dedicated_model_requests(compiler, tmp_path):
    """A screen always reads pixels. Requiring alpha restores the original requests."""
    patch = "0066-h3-headless-models.patch"
    _, wanted = patched_function(patch, "H3_ALIGN static boolean blank_wanted(")
    _, restore = patched_function(patch, "H3_ALIGN static boolean image_unblank(")
    source, exe = tmp_path / "model_requests.c", tmp_path / "model_requests.exe"
    source.write_text(r"""
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#define H3_ALIGN
#define TRUE 1
#define FALSE 0
typedef int boolean;
static int dedicated, h3_spartan_multipurpose_compact;
static boolean h2_map_source_headless(void) { return dedicated; }
struct image_wanted {
    long request_first;
    unsigned char blank_parts;
    boolean blank;
    unsigned char *top, *chain;
    unsigned long top_size, chain_size;
};
struct h3_page_request { unsigned char *out; long tag; };
""" + wanted + restore + r"""
int main(int argc, char **argv) {
    assert(!blank_wanted());
    dedicated = 1;
    assert(blank_wanted() == (argc == 1));
    h3_spartan_multipurpose_compact = 1;
    assert(!blank_wanted());
    for (int parts = 1; parts <= 3; ++parts) {
        struct image_wanted image = {1, parts, TRUE, NULL, NULL, 32, 8};
        struct h3_page_request requests[4] = {{NULL, 99}, {NULL, -2}, {NULL, -2}, {NULL, 98}};
        assert(image_unblank(&image, requests));
        assert(!image.blank && !image.blank_parts);
        assert(!!image.top == !!(parts & 1) && !!image.chain == !!(parts & 2));
        assert(requests[1].tag == 0 && requests[1].out == (image.top ? image.top : image.chain));
        if (parts == 3)
            assert(requests[2].tag == 0 && requests[2].out == image.chain);
        else
            assert(requests[2].tag == -2 && !requests[2].out);
        assert(requests[0].tag == 99 && requests[3].tag == 98);
        free(image.top);
        free(image.chain);
    }
    return 0;
}
""", encoding="utf8")
    subprocess.run([compiler, "-std=c99", str(source), "-o", str(exe)], check=True, timeout=30)
    env = os.environ.copy()
    env.pop("HALO_H3_SPARTAN_MP_DXT", None)
    subprocess.run([exe], env=env, check=True, timeout=5)
    for value in ("0", "1"):
        env["HALO_H3_SPARTAN_MP_DXT"] = value
        subprocess.run([exe, "override"], env=env, check=True, timeout=5)


def test_halo2_single_weapon_collection(compiler, tmp_path):
    patch = "0065-h2-item-reference.patch"
    text, lookup = patched_function(patch, "static long netgame_item_stand_in(")
    _, resolve = patched_function(patch, "H2_ALIGN static long netgame_collection_stand_in(")
    assert text.count("netgame_collection_stand_in(build->cache, collection,") == 5
    source, exe = tmp_path / "collection.c", tmp_path / "collection.exe"
    source.write_text(r"""
#include <assert.h>
#include <string.h>
#define H2_ALIGN
#define NONE (-1)
struct h2_cache_tag { unsigned long group_tag,address; };
struct h2_cache { const char *item; long count,index; unsigned long group; };
static const struct { const char *name; unsigned long group; } netgame_stand_ins[]={
    {"battle_rifle",'weap'},{"energy_sword",'weap'},{"shotgun",'weap'},{"ghost",'vehi'}
};
static long netgame_stand_in(const char *name){
    for(int i=0;i<4;i++) if(strstr(name,netgame_stand_ins[i].name)) return i;
    return NONE;
}
static int h2_cache_tag_get(struct h2_cache *cache,long index,struct h2_cache_tag *tag){
    tag->group_tag=index==3?'itmc':cache->group;
    tag->address=200;
    return index==3 || index==9;
}
static int h2_cache_block(struct h2_cache *cache,unsigned long at,long size,long *n,unsigned long *start){
    assert(at==200 && size==16);
    *n=cache->count; *start=256;
    return *n>=0;
}
static long h2_cache_reference(struct h2_cache *cache,unsigned long at){
    assert(at==260);
    return cache->index;
}
static const char *h2_cache_tag_name(struct h2_cache *cache,long index){
    assert(index==9);
    return cache->item;
}
""" + lookup + resolve + r"""
int main(void){
    struct h2_cache c={"objects\\weapons\\melee\\energy_blade\\energy_blade",1,9,'weap'};
    const char *old="multiplayer\\single_weapons\\battle_rifle";
    assert(netgame_collection_stand_in(&c,3,old)==1);
    c.item="objects\\weapons\\shotgun";
    assert(netgame_collection_stand_in(&c,3,old)==2);
    assert(netgame_collection_stand_in(&c,3,"custom_pickup")==2);
    c.count=2;
    assert(netgame_collection_stand_in(&c,3,old)==0);
    c.count=1; c.group='eqip';
    assert(netgame_collection_stand_in(&c,3,old)==0);
    c.group='weap'; c.index=NONE;
    assert(netgame_collection_stand_in(&c,3,old)==0);
    c.index=9; c.item="unknown";
    assert(netgame_collection_stand_in(&c,3,old)==0);
    assert(netgame_collection_stand_in(&c,NONE,"ghost")==3);
    assert(netgame_collection_stand_in(&c,NONE,NULL)==NONE);
}
""", encoding="utf8")
    subprocess.run([compiler, "-std=c99", str(source), "-o", str(exe)], check=True, timeout=30)
    subprocess.run([exe], check=True, timeout=5)


def test_halo2_scripted_prop_bodies(compiler, tmp_path):
    patch = "0069-h2-jolt-scripted-props.patch"
    text, add = patched_function(patch, "static void props_jolt_add_made(\n")
    _, remove = patched_function(patch, "static void props_jolt_remove_freed(\n")
    assert text.index("props_jolt_remove_freed(prop);") < text.index("memset(prop, 0")
    assert text.index("props.count++;") < text.index("props_jolt_add_made(prop);")
    source, exe = tmp_path / "scripted.c", tmp_path / "scripted.exe"
    source.write_text(r"""
#include <assert.h>
enum { NONE = -1, _prop_free = 0, _prop_asleep = 1 };
struct props_prop { int state, jolt_body; };
static int on, halo_map_generation = 2, made, freed;
static struct { int built, map_generation; } props_jolt;
static int props_jolt_on(void) { return on; }
static void props_jolt_add_prop(struct props_prop *p) {
    assert(p->jolt_body == NONE);
    p->jolt_body = ++made;
}
static void h2_physics_jolt_remove_body(int id) { assert(id == ++freed); }
""" + add + remove + r"""
int main(void) {
    struct props_prop p = { _prop_asleep, NONE };
    props_jolt.map_generation = 2;
    on = 1;
    props_jolt_add_made(&p);
    props_jolt.built = 1;
    on = 0;
    props_jolt_add_made(&p);
    on = 1;
    props_jolt.map_generation = 1;
    props_jolt_add_made(&p);
    assert(!made && !freed);
    props_jolt.map_generation = halo_map_generation;
    for (int i = 1; i <= 256; ++i) {
        p.state = _prop_asleep;
        props_jolt_add_made(&p);
        assert(p.jolt_body == i);
        p.state = _prop_free;
        props_jolt_remove_freed(&p);
        props_jolt_remove_freed(&p);
        assert(p.jolt_body == NONE && freed == i);
    }
    return 0;
}
""", encoding="utf8")
    subprocess.run([compiler, "-std=c99", str(source), "-o", str(exe)], check=True, timeout=30)
    subprocess.run([exe], check=True, timeout=5)


def test_ark_shader_lod_coverage(compiler, tmp_path):
    patch = "0070-ark-shader-model-lods.patch"
    text, distinct = patched_function(patch, "static boolean enumerate_distinct_level(")
    assert "converted && level && !enumerate_distinct_level" in text
    source, exe = tmp_path / "lod.c", tmp_path / "lod.exe"
    source.write_text(r"""
#include <assert.h>
#define MAXIMUM_REGIONS_PER_MODEL 2
#define TAG_BLOCK_GET_ELEMENT(block,index,type) ((type *)(block)->data + (index))
typedef int boolean;
enum { TRUE = 1 };
struct block { int count; void *data; };
struct model_region_permutation { short geometry_indices[5]; };
struct model_region { struct block permutations; };
struct model { struct block regions; };
""" + distinct + r"""
int main(void) {
    struct model_region_permutation choices[2][2] = {0};
    struct model_region regions[] = { {{2, choices[0]}}, {{2, choices[1]}} };
    struct model m = {{2, regions}};
    char pick[] = {1, 0};
    /* Every pair of five-level region sequences over absent, mesh 0, mesh 1.
       Equal individual regions at different prior levels do not form a hit. */
    for (int code = 0; code < 59049; code++) {
        int sequence = code, seen = 0;
        for (int i = 0; i < 5; i++) {
            int key = sequence % 9;
            sequence /= 9;
            choices[0][1].geometry_indices[i] = key / 3 - 1;
            choices[1][0].geometry_indices[i] = key % 3 - 1;
            assert(enumerate_distinct_level(&m, pick, i) == !(seen & (1 << key)));
            seen |= 1 << key;
        }
    }
    pick[0] = 2;
    assert(enumerate_distinct_level(&m, pick, 1));
    return 0;
}
""", encoding="utf8")
    subprocess.run([compiler, "-std=c99", str(source), "-o", str(exe)], check=True, timeout=30)
    subprocess.run([exe], check=True, timeout=5)


def test_hud_uses_only_matching_indexed_level(compiler, tmp_path):
    patch = "0067-h3-hud-index.patch"
    _, same = patched_function(patch, "H3_ALIGN boolean h3_cache_same_mcc_file(")
    text, batch = patched_function(patch, "H3_ALIGN void h3_level_hud_bitmaps(")
    assert text.count("h3_level_hud_bitmaps(cache, tags,") == 2
    source, exe = tmp_path / "hud_index.c", tmp_path / "hud_index.exe"
    source.write_text(r"""
#include <assert.h>
#include <string.h>
#define H3_ALIGN
#define TRUE 1
#define FALSE 0
typedef int boolean;
struct h3_cache {
    char opened_name[32], directory[32], name[32], scenario[32];
    int x360, tag_count, virtual_base;
    struct { unsigned long file_size; } map;
    unsigned long tag_groups[2], tag_addresses[2];
};
static struct { int made, lock; } direct;
static struct { int read_lock; } native_workers;
static struct { struct h3_cache *cache; } native;
static int indexed, trims, reads;
static struct h3_cache hud, level;
static void pthread_mutex_lock(int *lock) {
    assert(!*lock && (lock != &native_workers.read_lock || direct.lock));
    *lock = 1;
}
static void pthread_mutex_unlock(int *lock) {
    assert(*lock && (lock != &direct.lock || !native_workers.read_lock));
    *lock = 0;
}
static int h3_cache_access_bytes(struct h3_cache *c) {
    assert(c == &level && native_workers.read_lock);
    return indexed;
}
static void h3_cache_trim(struct h3_cache *c) {
    assert(c == &level && native_workers.read_lock);
    trims++;
}
static void h3_bitmaps_read_rgba(struct h3_cache *c, const long *tags, long n, unsigned char **p,
    unsigned long *w, unsigned long *h) {
    assert(n == 1 && *tags == 42 && c == (direct.lock ? &level : &hud));
    assert(native_workers.read_lock == direct.lock);
    reads++;
}
""" + same + batch + r"""
static void check(int reuse) {
    int before = trims;
    long tag = 42;
    reads = 0;
    h3_level_hud_bitmaps(&hud, &tag, 1, NULL, NULL, NULL);
    assert(trims == before + reuse && reads == 1 && !direct.lock && !native_workers.read_lock);
}
int main(void) {
    strcpy(hud.opened_name, "guardian");
    hud.tag_count = 2;
    level = hud;
    check(0);
    direct.made = 1;
    check(0);
    native.cache = &level;
    check(0);
    indexed = 1;
    check(1);
    level.tag_addresses[1]++;
    check(0);
    level = hud;
    strcpy(level.directory, "other/");
    check(0);
    level = hud;
    level.x360 = 1;
    check(0);
    level = hud;
    direct.made = 0;
    check(0);
    return 0;
}
""")
    subprocess.run([compiler, str(source), "-o", str(exe)], check=True, timeout=30)
    subprocess.run([exe], check=True, timeout=5)


def test_campaign_mcc_page_gaps(compiler, tmp_path):
    """A jump must preserve partial requests and restore a wrapped deflate dictionary."""
    import zlib

    patch = "0064-h3-stream-page-gaps.patch"
    text, before = patched_function(patch, "H3_ALIGN static struct h3_access_point const *point_before(")
    _, needed = patched_function(patch, "H3_ALIGN static boolean next_needed(")
    _, begin = patched_function(patch, "H3_ALIGN static boolean stream_begin(")
    gap = text[text.index("unsigned long needed;"):text.index("if (stream.avail_in == 0)")]
    # A sync flush starts a byte-aligned block without clearing the compressor's history.
    prefix = bytes(range(251)) * 137
    tail = prefix[-2048:]
    stream = zlib.compressobj(wbits=-15)
    block = stream.compress(prefix) + stream.flush(zlib.Z_SYNC_FLUSH)
    final = stream.compress(tail) + stream.flush()
    (tmp_path / "page.bin").write_bytes(b"header" + block + final)
    source, exe = tmp_path / "gaps.c", tmp_path / "gaps.exe"
    source.write_text(r"""
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "zlib.h"
#define H3_ALIGN
#define H3_ACCESS_WINDOW 32768
#define NONE (-1)
#define TRUE 1
#define FALSE 0
typedef int boolean;
struct h3_file { FILE *file; };
struct h3_access_point { unsigned long out, in; int bits; unsigned long window_size; unsigned char *window; };
struct h3_access { long count; struct h3_access_point *points; };
struct h3_page_request { unsigned long offset, size; int got; };
""" + before + needed + begin + r"""
int main(void) {
    unsigned char in[4096], circle[H3_ACCESS_WINDOW], out[4096], window[H3_ACCESS_WINDOW];
    unsigned long at, read, offset=6, i, want;
    struct h3_file page={fopen("page.bin","rb")}, *file=&page;
    struct h3_access_point points[]={{40}, {START, BLOCK, 0, sizeof window, window}, {START+100}};
    struct h3_access access={3,points}, *a=&access;
    struct h3_page_request r[]={{0,64,0},{100,10,1},{START+3,32,0}};
    struct h3_page_request *sorted[]={r,r+1,r+2};
    struct counts { unsigned long pages_skipped; } counters={0}, *cache=&counters;
    long last=3, next=0;
    int ok=1, status=Z_BUF_ERROR;
    z_stream stream={0};
    assert(file->file && inflateInit2(&stream,-15)==Z_OK);
    assert(!point_before(a,39) && point_before(a,START)==points+1);
    assert(next_needed(sorted,last,next,32,&want) && want==32);
    assert(!next_needed(sorted,last,next,START+35,&want));
    for (i=0;i<sizeof window;i++) window[i]=(START-sizeof window+i)%251;
    assert(stream_begin(&stream,file,offset,NULL,circle,&at,&read));
    assert(at==0 && read==0 && ftell(file->file)==6);
    stream.next_in=in;
    stream.avail_in=(uInt)fread(in,1,sizeof in,file->file);
    stream.next_out=out;
    stream.avail_out=64;
    assert(inflate(&stream,Z_NO_FLUSH)==Z_OK && !stream.avail_out && stream.avail_in);
    at=64;
    do {
""" + gap + r"""
    } while (0);
    assert(ok && status==Z_OK && at==START && read==BLOCK && !stream.avail_in);
    assert(cache->pages_skipped==START-64);
    for (i=0;i<sizeof window;i++) assert(circle[(START+i)%sizeof window]==window[i]);
    stream.next_in=in;
    stream.avail_in=(uInt)fread(in,1,sizeof in,file->file);
    stream.next_out=out;
    stream.avail_out=sizeof out;
    assert(inflate(&stream,Z_FINISH)==Z_STREAM_END && stream.total_out==2048);
    assert(!memcmp(out,window+sizeof window-2048,2048));
    inflateEnd(&stream);
    fclose(file->file);
    return 0;
}
""", encoding="utf8")
    lib = PATCHES.parents[1] / "port/third_party/zlib"
    units = ["adler32", "crc32", "inffast", "inflate", "inftrees", "zutil"]
    subprocess.run([compiler, "-std=c99", f"-DSTART={len(prefix)}", f"-DBLOCK={len(block)}",
                    f"-I{lib}", str(source), *(str(lib / f"{name}.c") for name in units),
                    "-o", str(exe)], cwd=tmp_path, check=True, timeout=30)
    subprocess.run([exe], cwd=tmp_path, check=True, timeout=5)


def test_first_campaign_seat_before_view(compiler, tmp_path):
    """The first camera attachment must not interpret a seat offset as world space."""
    lines = (PATCHES / "0035-campaign-rider-view.patch").read_text().splitlines(True)
    seat = "".join(line[1:] for line in lines if line.startswith("+") and not line.startswith("+++"))
    assert "network_objects_set_seat" in seat
    source, exe = tmp_path / "seat.c", tmp_path / "seat.exe"
    source.write_text(r"""
#include <assert.h>
#define NONE (-1)
#define HALO_HALO2 1
#define MAXIMUM_TRACKED_PLAYERS 4
typedef int boolean;
static int active=1, coop=1, odst, ready, seats, attached;
#define halo3_mode_active() active
#define network_coop_active() coop
boolean halo3odst_mode_active(void) { return odst; }
#define distributed_object_index_valid(x) ((x)>0)
#define network_objects_client_has(x) ready
static struct { struct { long parent_object_index; } object; } unit={{NONE}};
#define object_get(x) (&unit)
static void network_objects_set_seat(int body,int vehicle,int seat_index) {
    assert(!attached && body==5 && vehicle==7 && seat_index==1);
    unit.object.parent_object_index=vehicle;
    seats++;
}
static struct { int unit_index; } p={NONE}, *player=&p;
static struct { int vehicle_index, seat_index, player_index, unit_index; } s={7,1,1,5}, *state=&s;
static void observe(int local) {
""" + seat + r"""
    attached++;
}
int main(void) {
    observe(1); assert(!attached && !seats);
    ready=1; observe(0); assert(attached==1 && !seats);
    active=0; observe(1); active=1;
    coop=0; observe(1); coop=1;
    odst=1; observe(1); odst=0;
    p.unit_index=5; observe(1); p.unit_index=NONE;
    s.vehicle_index=NONE; observe(1); s.vehicle_index=7;
    assert(attached==6 && !seats);
    attached=0; observe(1); assert(attached==1 && seats==1);
    observe(1); assert(seats==1);
    return 0;
}
""", encoding="utf8")
    subprocess.run([compiler, "-std=c99", str(source), "-o", str(exe)], check=True, timeout=30)
    subprocess.run([exe], check=True, timeout=5)


def test_campaign_object_filters(compiler, tmp_path):
    """Keep held inventory through death and lift only gravity-driven projectiles."""
    _, armed = patched_function("0039-armed-bodies.patch", "static boolean recycling_body_holds_weapon(")
    _, thrown = patched_function("0044-lift-grenades.patch", "static struct projectile_definition const *h2_phantoms_thrown(")
    source, exe = tmp_path / "filters.c", tmp_path / "filters.exe"
    source.write_text(r"""
#include <assert.h>
#include <stddef.h>
#define NONE (-1)
#define TRUE 1
#define FALSE 0
#define MAXIMUM_WEAPONS_PER_UNIT 4
typedef int boolean;
struct unit_datum { struct { long weapon_object_indices[MAXIMUM_WEAPONS_PER_UNIT]; } unit; };
enum { _object_type_projectile = 5 };
struct object_datum { struct { int type; } object; int definition_index; };
static struct projectile_definition { struct { float air_gravity_scale; } projectile; } tag;
static int lookups;
#define tag_get(group, index) (++lookups, (index) == NONE ? NULL : &tag)
""" + armed + thrown + r"""
int main(void) {
    struct unit_datum body = {{{NONE,NONE,NONE,NONE}}};
    assert(!recycling_body_holds_weapon(&body));
    for (int i=0; i<MAXIMUM_WEAPONS_PER_UNIT; i++) {
        body.unit.weapon_object_indices[i]=0;
        assert(recycling_body_holds_weapon(&body));
        body.unit.weapon_object_indices[i]=NONE;
        assert(!recycling_body_holds_weapon(&body));
    }
    struct object_datum item={{0},NONE};
    assert(!h2_phantoms_thrown(&item) && lookups==0);
    item.object.type=_object_type_projectile;
    assert(!h2_phantoms_thrown(&item));
    item.definition_index=1;
    assert(!h2_phantoms_thrown(&item));
    tag.projectile.air_gravity_scale=0.5f;
    assert(h2_phantoms_thrown(&item)==&tag);
    return 0;
}
""", encoding="utf8")
    subprocess.run([compiler, "-std=c99", str(source), "-o", str(exe)], check=True, timeout=30)
    subprocess.run([exe], check=True, timeout=5)


def test_campaign_shot_camera(compiler, tmp_path):
    """Use the active game's camera, preserving ordinary script shots when no track is playing."""
    lines = (PATCHES / "0036-campaign-shot-camera.patch").read_text().splitlines(True)
    code = "".join(line[1:] for line in lines if line.startswith("+") and not line.startswith("+++"))
    credits = "0038-campaign-credits.patch"
    delta = (PATCHES / credits).read_text(encoding="utf8").split("+++ b/source/camera/camera_scripting.c\n")[1]
    hunk = delta.splitlines(True)[1:]
    before = "".join(line[1:] for line in hunk if line.startswith((" ", "-")))
    after = "".join(line[1:] for line in hunk if line.startswith((" ", "+")))
    assert before in code
    block = code.replace(before, after).split("switch (camera_script_globals.mode)")[0]
    _, point_camera = patched_function(credits, "boolean h3_campaign_camera_frame(real_point3d *position,")
    source, exe = tmp_path / "shots.c", tmp_path / "shots.exe"
    source.write_text(r"""
#include <assert.h>
#define HALO2(...) __VA_ARGS__
#define NONE (-1)
typedef unsigned char boolean;
typedef float real;
#include <math.h>
#define FALSE 0
typedef struct { real x,y,z; } real_point3d;
typedef union { struct { real x,y,z; }; struct { real i,j,k; }; } real_vector3d;
static struct { int set, control, ticks, from_clock; float from_position[3], position[3],
    yaw, pitch, from_yaw, from_pitch; } h3cam;
static struct { int clock; } h3s;
static struct { int playing; } h3cin;
""" + point_camera + r"""
enum { _camera_script_mode_point = 3 };
static struct {
    int mode, camera_point_index, relative_object_index;
    real_point3d point;
    real_vector3d forward, up;
    real field_of_view, timer;
} camera_script_globals;
static int title3, playing, reads[2];
boolean halo3_mode_active(void) { return title3; }
static boolean read_frame(int game, real_point3d *p, real_vector3d *f, real_vector3d *u, real *v) {
    reads[game]++;
    *p=(real_point3d){1,game,reads[game]};
    *f=(real_vector3d){1,0,0}; *u=(real_vector3d){0,0,1};
    *v=1.25f;
    return playing;
}
boolean h2_cinematics_camera_frame(real_point3d *p, real_vector3d *f, real_vector3d *u, real *v) {
    return read_frame(0,p,f,u,v);
}
boolean h3_cinematics_camera_frame(real_point3d *p, real_vector3d *f, real_vector3d *u, real *v) {
    return read_frame(1,p,f,u,v);
}
static void shot(void) {
""" + block + r"""
}
int main(void) {
    for (title3=0;title3<2;title3++) {
        camera_script_globals.camera_point_index=7;
        camera_script_globals.relative_object_index=5;
        camera_script_globals.timer=2;
        playing=0; shot();
        assert(camera_script_globals.camera_point_index==7 && camera_script_globals.relative_object_index==5);
        assert(camera_script_globals.timer==2);
        playing=1; shot(); shot();
        assert(camera_script_globals.point.y==title3 && camera_script_globals.point.z==3);
        assert(camera_script_globals.mode==3 && camera_script_globals.forward.x==1 && camera_script_globals.up.z==1);
        assert(camera_script_globals.field_of_view==1.25f && camera_script_globals.timer==0);
        assert(camera_script_globals.camera_point_index==NONE && camera_script_globals.relative_object_index==NONE);
    }
    assert(reads[0]==3 && reads[1]==3);
    h3cam.set=h3cam.control=1;
    h3cam.position[0]=20;
    h3cam.ticks=20;
    h3s.clock=10;
    h3cin.playing=NONE;
    title3=0; playing=0; shot();
    assert(camera_script_globals.point.x==1); /* no Halo 3 fallback in Halo 2 */
    title3=1; playing=1; shot();
    assert(camera_script_globals.point.x==1); /* scene wins */
    playing=0; shot();
    assert(camera_script_globals.point.x==10);
    assert(fabsf(camera_script_globals.field_of_view-1.2217305f)<0.0001f);
    h3s.clock=25; h3cin.playing=1; shot();
    assert(camera_script_globals.point.x==10); /* scene held while loading */
    h3cin.playing=NONE; shot();
    assert(camera_script_globals.point.x==20);
    h3cam.position[0]=NAN; shot();
    assert(camera_script_globals.point.x==20);
    h3cam.position[0]=5; h3cam.control=0; shot();
    assert(camera_script_globals.point.x==20);
    return 0;
}
""", encoding="utf8")
    subprocess.run([compiler, "-std=c99", str(source), "-o", str(exe)], check=True, timeout=30)
    subprocess.run([exe], check=True, timeout=5)


def test_halo2_map_reads_and_prop_recycling(compiler, tmp_path):
    """Exercise Milenko's #4382 and #4384 patch bodies, including the fallback and stale-owner cases."""
    def additions(filename):
        lines = (PATCHES / filename).read_text(encoding="utf8").splitlines(True)
        return "".join(line[1:] for line in lines if line.startswith("+") and not line.startswith("+++"))

    cache = additions("0061-h2-string-reads.patch")
    preload, lookup = cache.split("\t\tif (cache->xbox_strings)")
    # The outer closing brace is unchanged context in the diff.
    load = preload[preload.index("if (cache->xbox_string_count &&"):preload.rindex("free(cache->xbox_strings);")] + "}"
    lookup = "if (cache->xbox_strings)" + lookup
    current = "0063-h2-client-prop-slots.patch"
    text, release = patched_function(current, "static void props_forget_deleted(short index)")
    _, sweep = patched_function(current, "static void props_reclaim_client_slots(void)")
    assert text.index("props_reclaim_client_slots();") < text.index("index < props_made.count")
    source = tmp_path / "map_and_props.c"
    source.write_text(r"""
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#define FALSE 0
#define NONE (-1)
#define PROPS_BODIES 24
enum {
""" + cache[:cache.index("/* (the Xbox's)")] + r"""
};
struct cache {
    unsigned long xbox_string_count, xbox_string_size, xbox_string_offsets, xbox_string_data;
    unsigned char *xbox_strings, *files[1];
    unsigned long file_sizes[1];
};
static int calls, fail;
static int file_read_at(unsigned char *src, unsigned long off, unsigned char *dst, unsigned long len) {
    if (++calls == fail) return 0;
    memcpy(dst, src + off, len);
    return 1;
}
static unsigned long read_le32(unsigned char *p) {
    return p[0] | (p[1]<<8) | (p[2]<<16) | ((unsigned long)p[3]<<24);
}
static void open_table(struct cache *cache) {
""" + load + r"""
}
static int lookup(struct cache *cache, unsigned long index, char *out, long out_size) {
    unsigned long at, n;
""" + lookup + r"""
    return -1; /* falls through to the existing file reader */
}
static struct { int owner; } props_bodies[PROPS_BODIES];
#define MAXIMUM_OBJECTS_PER_MAP 16
#define DATUM_INDEX_TO_ABSOLUTE_INDEX(i) ((i)&0xffff)
#define _prop_free 0
struct props_prop { int body; void *particles, *rest; int object_index, definition_index, state, settled; };
static struct {struct props_prop props[4]; int count, unsettled, slot_by_object[16];} props;
static struct object_datum {int definition_index;} current_object={12};
static struct object_datum *object_try_and_get(int id) {
    return id==0x20003 || id==0x20004 ? &current_object : NULL;
}
""" + release + sweep + r"""
int main(void) {
    unsigned char map[12] = {0,0,0,0,4,0,0,0,'s','m','g',0};
    struct cache c = {2,4,0,8,NULL,{map},{sizeof(map)}};
    char out[8];
    int i;
    open_table(&c);
    assert(c.xbox_strings && calls==2);
    for (i=0; i<1000; i++) assert(lookup(&c,0,out,sizeof(out))==1 && !strcmp(out,"smg"));
    assert(lookup(&c,0,out,3)==1 && !strcmp(out,"sm"));
    assert(!lookup(&c,1,out,sizeof(out)) && !lookup(&c,2,out,sizeof(out)) && calls==2);
    free(c.xbox_strings);
    c.xbox_strings=NULL;
    fail=4;
    open_table(&c);
    assert(!c.xbox_strings && calls==4 && lookup(&c,0,out,8)==-1);
    c.file_sizes[0]--;
    open_table(&c);
    assert(!c.xbox_strings && calls==4);
    for(i=0;i<PROPS_BODIES;i++) props_bodies[i].owner=NONE;
    props.count=3;
    props.props[1]=(struct props_prop){NONE,NULL,NULL,0x20003,12,1,1};
    props.props[2]=(struct props_prop){NONE,NULL,NULL,0x20004,9,1,0};
    props.unsettled=1;
    props.slot_by_object[3]=2;
    props.slot_by_object[4]=3;
    for(i=0;i<10*PROPS_BODIES;i++) {
        int b=i%PROPS_BODIES;
        props.props[0]=(struct props_prop){b,out,map,0x10003,12,1,1};
        assert(props_bodies[b].owner==NONE);
        props_bodies[b].owner=0;
        props_reclaim_client_slots();
        assert(props.props[0].body==NONE && !props.props[0].particles && !props.props[0].rest);
        assert(props_bodies[b].owner==NONE && props.props[0].state==_prop_free);
        assert(props.slot_by_object[3]==2 && props.props[1].state==1);
        assert(!props.slot_by_object[4] && !props.unsettled && !props.props[2].state);
    }
    props.props[0]=(struct props_prop){0,out,map,0x10003,12,1,1};
    props_bodies[0].owner=1;
    props_reclaim_client_slots();
    assert(props_bodies[0].owner==1 && props.props[0].body==NONE);
    return 0;
}
""", encoding="utf8")
    exe = tmp_path / "map_and_props.exe"
    subprocess.run([compiler, "-std=c99", str(source), "-o", str(exe)], check=True, timeout=30)
    subprocess.run([exe], check=True, timeout=5)


def test_halo2_indoor_caster_state(compiler, tmp_path):
    patch = "0050-h2-indoor-shadows.patch"
    _, sun = patched_function(patch, "boolean h2_sun_shadows_in_sun(")
    _, begin = patched_function(patch, "int h2_sun_shadows_object_begin(")
    _, end = patched_function(patch, "void h2_sun_shadows_object_end(")
    source, exe = tmp_path / "lighting.c", tmp_path / "lighting.exe"
    source.write_text(r"""
#include <assert.h>
#include <math.h>
#include <stddef.h>
typedef int boolean;
typedef float real;
enum {TRUE=1,_h2_sun_shadows_none=0,_h2_sun_shadows_objects=2};
struct vector {real i,j;};
struct render_lighting {struct vector shadow_vector;};
static struct {struct vector sun;} h2_sun_shadows_globals={{1,0}};
static int halo_sun_shadow_casting=_h2_sun_shadows_objects;
""" + sun + begin + end + r"""
int main(void){
    struct render_lighting indoor={{0,1}},outdoor={{-1,0}},weak={{0.01f,0}};
    int outer=h2_sun_shadows_object_begin(&indoor);
    assert(outer==2 && !halo_sun_shadow_casting);
    int inner=h2_sun_shadows_object_begin(&outdoor);
    assert(!inner && !halo_sun_shadow_casting);
    h2_sun_shadows_object_end(inner);
    assert(!halo_sun_shadow_casting);
    h2_sun_shadows_object_end(outer);
    assert(halo_sun_shadow_casting==2);
    assert(h2_sun_shadows_in_sun(&weak) && h2_sun_shadows_in_sun(NULL));
    assert(h2_sun_shadows_object_begin(&outdoor)==2 && halo_sun_shadow_casting==2);
    return 0;
}
""", encoding="utf8")
    subprocess.run([compiler, "-std=c99", str(source), "-o", str(exe)], check=True, timeout=30)
    subprocess.run([exe], check=True, timeout=5)


def test_halo2_damage_feedback(compiler, tmp_path):
    patch = "0051-h2-hit-flash.patch"
    text, start = patched_function(patch, "boolean h2_damage_screen_flash(")
    _, take = patched_function(patch, "boolean h2_damage_screen_flash_take(")
    state = text[text.index("static struct\n{\n\tboolean pending;"):text.index("/* (player_effect_start) FALSE")]
    _, blast = patched_function("0052-h2-object-blasts.patch", "static long h2_explosive_blast_damage(")
    source, exe = tmp_path / "damage.c", tmp_path / "damage.exe"
    source.write_text(r"""
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef int boolean;
typedef float real;
enum {NONE=-1,FALSE=0,TRUE=1,MAXIMUM_NUMBER_OF_LOCAL_PLAYERS=2,H2_SHIELDED_SCREEN_FLASH_MAGIC=19,
      _transition_function_linear,_transition_function_late,_transition_function_very_late};
struct screen_flash_definition {
    int type,priority,fade_function;
    float duration,max_intensity;
    struct {float red,green,blue,alpha;} screen_flash_color;
};
struct h2_shielded_screen_flash {int magic; struct screen_flash_definition screen_flash;};
struct damage_effect_definition {
    struct h2_shielded_screen_flash unused1[1];
    struct screen_flash_definition screen_flash;
} tag;
static struct unit_datum {struct {float shield_vitality;} object;struct {int parent_seat_index;} unit;} units[2];
static struct {int local_player_index,unit_index;} players[]={{0,0},{1,1},{-1,-1}};
static struct object_datum {int definition_index;} obj;
static int h2=1,h3;
static char const *object_name;
boolean h3_level_direct_loaded(void){return h3;}
#define h2_damage_rules() h2
#define getenv(key) NULL
#define HALO_ENV_ONCE(key) 0
#define object_get(i) (&obj)
#define tag_get_name(i) object_name
#define tag_loaded(group,s) (!strcmp(s,"coil blast")?19:NONE)
#define unit_try_and_get(i) (&units[i])
#define player_get(i) (&players[i])
#define local_player_get_player_index(i) (i)
#define tag_get(group,i) (&tag)
#define csmemset memset
#define platform_log(...) ((void)0)
#define MAX(a,b) ((a)>(b)?(a):(b))
#define transition_function_evaluate(curve,x) (x)
""" + state + start + take + blast + r"""
int main(void){
    struct screen_flash_definition f;
    struct screen_flash_definition response={1,0,0,0.2f,1,{1,0,0,1}};
    tag.screen_flash=response;
    tag.unused1->magic=H2_SHIELDED_SCREEN_FLASH_MAGIC;
    tag.unused1->screen_flash=response;
    h3=1;assert(!h2_damage_screen_flash(0,1,1,1));
    h3=0;h2=0;assert(!h2_damage_screen_flash(0,1,1,1));
    h2=1;assert(h2_damage_screen_flash(0,1,1,-1));
    assert(!h2_damage_screen_flash_take(0,&f));
    units[0].object.shield_vitality=units[1].object.shield_vitality=1;
    assert(h2_damage_screen_flash(0,1,1,1) && h2_damage_screen_flash(1,1,1,1));
    units[0].object.shield_vitality=0;
    assert(h2_damage_screen_flash_take(0,&f) && f.duration==0.3f && f.screen_flash_color.red==1);
    assert(!h2_damage_screen_flash_take(0,&f));
    assert(h2_damage_screen_flash_take(1,&f) && f.duration==0.2f && f.screen_flash_color.blue==0.8f);
    tag.screen_flash.duration=1;
    units[0].unit.parent_seat_index=NONE;
    assert(h2_damage_screen_flash(0,1,1,1) && h2_damage_screen_flash_take(0,&f) && f.duration==0.8f);
    units[0].unit.parent_seat_index=1;
    assert(h2_damage_screen_flash(0,1,1,1) && h2_damage_screen_flash_take(0,&f) && f.duration==0.3f);
    object_name="coil";assert(h2_explosive_blast_damage(0)==19);
    object_name="crate";assert(h2_explosive_blast_damage(0)==NONE);
    return 0;
}
""", encoding="utf8")
    subprocess.run([compiler, "-std=c99", str(source), "-o", str(exe)], check=True, timeout=30)
    subprocess.run([exe], check=True, timeout=5)


def test_ark_spatial_handoff(compiler, tmp_path):
    """A CE option must not silently reset the other half of Ark's 3D Audio row."""
    patch = "0074-ark-spatial-handoff.patch"
    _, level = patched_function(patch, "static int config_audio_spatial_set(")
    _, headphones = patched_function(patch, "const char *config_audio_hrtf(void)")
    _, reverb = patched_function(patch, "int config_audio_reverb(void)")
    source, exe = tmp_path / "audio.c", tmp_path / "audio.exe"
    source.write_text(r"""
#include <assert.h>
#include <string.h>
#define DEFAULT_AUDIO_SPATIAL_WORD "headphones"
static const struct { const char *hrtf; int reverb; } config_audio_spatial_levels[] = {{"on", 1}};
static int shared, hrtf, echo, spatial, chosen = 1;
static const char *config_getenv(const char *key) {
    if (!strcmp(key, "HALO_AUDIO_SPATIAL")) return spatial ? "headphones" : NULL;
    if (!strcmp(key, "HALO_ARK_SHARED_AUDIO")) return shared ? "1" : NULL;
    if (!strcmp(key, "HALO_AUDIO_HRTF")) return hrtf ? "off" : NULL;
    assert(!strcmp(key, "HALO_REVERB"));
    return echo ? "false" : NULL;
}
#define config_setting_set(key) chosen
#define config_string(key) DEFAULT_AUDIO_SPATIAL_WORD
#define config_audio_spatial_level(word) 0
#define config_audio_hrtf_older() "off"
#define config_audio_reverb_older() 0
""" + level + headphones + reverb + r"""
static void expect(int headphone, int room) {
    assert(!strcmp(config_audio_hrtf(), headphone ? "on" : "off"));
    assert(config_audio_reverb() == room);
}
int main(void) {
    expect(1,1);
    echo = 1; expect(0,0);
    shared = 1; expect(1,0);
    echo = 0; hrtf = 1; expect(0,1);
    echo = 1; expect(0,0);
    spatial = 1; expect(1,1);
    spatial = echo = chosen = 0; expect(0,0);
    return 0;
}
""", encoding="utf-8")
    subprocess.run([compiler, "-std=c99", str(source), "-o", str(exe)], check=True, timeout=15)
    subprocess.run([str(exe)], check=True, timeout=5)


def test_ark_partial_inventory_transfer(compiler, tmp_path):
    """A fresh transfer revokes just the named slots, including multi-weapon swaps."""
    patch = "0081-pending-ownership.patch"
    _, revoke = patched_function(patch, "static void distributed_client_forget_pending_ownership(")
    _, receive = patched_function(patch, "void network_objects_handle_inventories(")
    source, exe = tmp_path / "transfer.c", tmp_path / "transfer.exe"
    source.write_text(r"""
#include <assert.h>
typedef int boolean;
enum { FALSE=0, TRUE=1, NONE=-1, MAXIMUM_WEAPONS_PER_UNIT=4 };
struct distributed_inventory { long unit_index; long weapon_indices[4]; int current_weapon_index; };
struct distributed_pending_inventory { struct distributed_inventory inventory; long time; };
static struct distributed_pending_inventory objects_client_pending_inventories[4];
static short objects_client_pending_inventory_count;
static int deliveries;
static void distributed_client_apply_inventory(struct distributed_inventory const *entry) {
    assert(entry->unit_index==20);
    deliveries++;
}
""" + revoke + receive + r"""
int main(void) {
    for(int a=0;a<4;a++) for(int b=0;b<4;b++) for(int count=1;count<=3;count++) {
        struct distributed_inventory fresh={20,{-1,-1,-1,-1},b};
        struct distributed_pending_inventory *p=objects_client_pending_inventories;
        int keep=(a+1)%4;
        *p=(struct distributed_pending_inventory){{10,{-1,-1,-1,-1},a},55};
        p->inventory.weapon_indices[a]=fresh.weapon_indices[b]=101;
        if(count>1)p->inventory.weapon_indices[keep]=102;
        if(count==3)p->inventory.weapon_indices[(a+2)%4]=fresh.weapon_indices[(b+1)%4]=103;
        objects_client_pending_inventory_count=1;
        network_objects_handle_inventories(&fresh,1);
        assert(objects_client_pending_inventory_count==(count>1));
        if(count>1) {
            assert(p->time==55 && p->inventory.current_weapon_index==NONE);
            for(int i=0;i<4;i++)assert(p->inventory.weapon_indices[i]==(i==keep?102:NONE));
        }
    }
    assert(deliveries==48);
    return 0;
}
""", encoding="utf-8")
    subprocess.run([compiler, "-std=c99", str(source), "-o", str(exe)], check=True, timeout=20)
    subprocess.run([str(exe)], check=True, timeout=5)


def test_ark_local_files_join(compiler, tmp_path):
    """Pass the invite and the actual admission result through without relaunching."""
    patch = "0073-ark-local-file-joins.patch"
    _, join = patched_function(patch, "int h2_menu_offline_join(char const *id, char const *password)")
    source, exe = tmp_path / "invite.c", tmp_path / "invite.exe"
    source.write_text(r"""
#include <assert.h>
#include <string.h>
static int calls, accept;
static int browser_join(const char *id, int spectate) {
    assert(!strcmp(id, "abc123") && !spectate);
    ++calls;
    return accept;
}
""" + join + r"""
int main(void) {
    assert(!h2_menu_offline_join(NULL, NULL) && !h2_menu_offline_join("", NULL) && !calls);
    assert(!h2_menu_offline_join("abc123", NULL) && calls == 1);
    accept = 1;
    assert(h2_menu_offline_join("abc123", NULL) && calls == 2);
    return 0;
}
""", encoding="utf-8")
    subprocess.run([compiler, "-std=c99", str(source), "-o", str(exe)], check=True, timeout=15)
    subprocess.run([str(exe)], check=True, timeout=5)


def test_ark_gl_meter_readback(compiler, tmp_path):
    """Exercise Milenko's delayed meter with a busy queue and level changes, without a GL context."""
    patch = (PATCHES / "0075-h3-gl-meter.patch").read_text(encoding="utf-8")
    added = "\n".join(line[1:] for line in patch.splitlines() if line.startswith("+"))
    body = added[added.index("#define H3_FRAME_READS "):added.index("\n#endif", added.index("#define H3_FRAME_READS "))]
    assert "parameters.meter_generation = (unsigned int)halo_map_generation" in added
    assert "h3_frame_reads_slot(parameters->meter_generation)" in added
    assert "read_slot != H3_METER_BUSY" in added and "read_slot != H3_METER_SYNC" in added
    source, exe = tmp_path / "meter.c", tmp_path / "meter.exe"
    source.write_text(r"""
#include <assert.h>
#include <math.h>
#include <stddef.h>
#include <string.h>
typedef int BOOL, GLint;
typedef unsigned GLuint, GLenum;
typedef size_t GLsizeiptr;
typedef void *GLsync;
#define GLAPIENTRY
#define TRUE 1
#define FALSE 0
#define platform_log(...) ((void)0)
#define H3_FRAME_CELLS_X 2
#define H3_FRAME_CELLS_Y 2
enum { GL_PIXEL_PACK_BUFFER, GL_STREAM_READ, GL_BUFFER_SIZE, GL_MAP_READ_BIT,
       GL_TIMEOUT_EXPIRED, GL_ALREADY_SIGNALED, GL_CONDITION_SATISFIED, GL_WAIT_FAILED,
       GL_SYNC_GPU_COMMANDS_COMPLETE, GL_TEXTURE_2D, H3_FRAME_METER_LEVEL, GL_RGBA, GL_FLOAT };
struct halo_h3_frame_parameters {float exposure; float *meter_cells;};
static float pixels[5][20];
static int ready, mapped, drops, freed, corrupt, no_sync, fail_fence, short_buffer, bad_wait;
static GLuint bound, next;
static void glGenBuffers(int n, GLuint *out) { assert(n==1); *out=next++%4+1; }
static void glBindBuffer(int t,GLuint name) { assert(t==GL_PIXEL_PACK_BUFFER); bound=name; }
static void glBufferData(int t, size_t size, void *p,int mode) {assert(bound && size==sizeof(pixels[0]));}
static void size_query(GLenum t,GLenum key,GLint *out) {assert(bound && key==GL_BUFFER_SIZE); *out=sizeof(pixels[0])-short_buffer;}
static void *gl_function_extra(const char *name) {assert(!strcmp(name,"glGetBufferParameteriv"));return (void*)size_query;}
static void glDeleteBuffers(int count,GLuint *names) { assert(!bound && count==1 && *names); freed++; }
static GLsync insert(int mode,int flags) { return fail_fence ? NULL : pixels; }
static unsigned poll(GLsync sync,unsigned flags,unsigned long long timeout) {
    assert(sync && !flags && !timeout);
    return bad_wait ? GL_WAIT_FAILED : ready ? GL_CONDITION_SATISFIED : GL_TIMEOUT_EXPIRED;
}
static void release(GLsync f) {assert(f);drops++;}
static struct {
    GLsync (*fence_sync)(int,int);
    unsigned (*client_wait_sync)(GLsync,unsigned,unsigned long long);
    void (*delete_sync)(GLsync);
} buffer_ring_sync = {insert,poll,release};
static int buffer_ring_sync_look_up(void) {return !no_sync;}
static void glGetTexImage(int t,int l,int f,int type,void *offset) {
    assert(bound && (size_t)offset==16*sizeof(float));
    pixels[bound][0]=1; pixels[bound][4]=2; pixels[bound][8]=3; pixels[bound][12]=4;
    pixels[bound][16]=2*bound; pixels[bound][17]=4; pixels[bound][18]=2;
}
static void *glMapBufferRange(int target,int offset,size_t size,int access) {
    assert(bound && ready && !bad_wait && !offset && size==sizeof(pixels[0])); mapped++;
    return pixels[bound];
}
static int glUnmapBuffer(int target) {assert(bound);return !corrupt;}
""" + body + r"""
int main(void) {
    float cells[4]={0}, measured[2]={-20,-20};
    struct halo_h3_frame_parameters p={2,cells};
    int i, slot;
    for (i=0;i<4;++i) {
        slot=h3_frame_reads_slot(11);
        assert(slot==i);
        h3_frame_reads_submit(slot,&p,measured);
    }
    assert(h3_frame_reads_slot(11)==H3_METER_BUSY && !bound && !mapped && !drops);
    h3_frame_reads_submit(H3_METER_BUSY,&p,measured);
    assert(measured[0]==-20 && next==4);
    ready=1;
    slot=h3_frame_reads_slot(11);
    assert(slot==0 && mapped==4 && drops==4);
    p.exposure=4;
    h3_frame_reads_submit(slot,&p,measured);
    assert(measured[0]==5 && fabsf(measured[1]-2)<.0001f);
    assert(cells[0]==6 && cells[1]==8 && cells[2]==2 && cells[3]==4);
    ready=0;
    slot=h3_frame_reads_slot(12);
    assert(!slot && freed==4 && drops==5 && !h3_frame_reads.measured_exposure);
    measured[0]=-20;
    h3_frame_reads_submit(slot,&p,measured);
    assert(measured[0]==-20);
    bad_wait=1;
    assert(h3_frame_reads_slot(12)==H3_METER_SYNC && mapped==4 && !bound && freed==5 && drops==6);
    bad_wait=0;
    h3_frame_reads_release();
    no_sync=1;
    assert(h3_frame_reads_slot(12)==H3_METER_SYNC);
    no_sync=0;
    h3_frame_reads_release();
    short_buffer=1;
    assert(h3_frame_reads_slot(12)==H3_METER_SYNC && !bound);
    short_buffer=0;
    h3_frame_reads_release();
    fail_fence=1;
    h3_frame_reads_submit(h3_frame_reads_slot(12),&p,measured);
    assert(h3_frame_reads_slot(12)==H3_METER_SYNC && !bound);
    h3_frame_reads_release();
    fail_fence=0;
    h3_frame_reads_submit(h3_frame_reads_slot(12),&p,measured);
    corrupt=ready=1;
    assert(h3_frame_reads_slot(12)==H3_METER_SYNC && !bound && !h3_frame_reads.measured_exposure);
    assert(freed==next);
    return 0;
}
""", encoding="utf-8")
    subprocess.run([compiler, "-std=c11", str(source), "-o", str(exe)] +
                   ([] if os.name == "nt" else ["-lm"]), check=True, timeout=15)
    subprocess.run([str(exe)], check=True, timeout=5)


def test_scenario_vehicle_physics(compiler, tmp_path):
    _, getter = patched_function("0080-preview-handshake.patch", "int h2_net_stamp_host_physics(void)")
    source, exe = tmp_path / "stamp_hull.c", tmp_path / "stamp_hull.exe"
    source.write_text("""
#include <assert.h>
static unsigned long halo_scenario_generation;
static struct { unsigned long heard_at, heard_generation; int host_physics, refused; } h2_net_stamp;
""" + getter + """
int main(void) {
    assert(h2_net_stamp_host_physics() == -1);
    h2_net_stamp.heard_at = 101;
    h2_net_stamp.host_physics = 1;
    assert(h2_net_stamp_host_physics() == 1);
    h2_net_stamp.refused = 1;
    assert(h2_net_stamp_host_physics() == -1);
    h2_net_stamp.refused = 0;
    ++halo_scenario_generation;
    assert(h2_net_stamp_host_physics() == -1);
    h2_net_stamp.heard_generation = halo_scenario_generation;
    h2_net_stamp.host_physics = 0;
    assert(h2_net_stamp_host_physics() == 0);
    return 0;
}
""")
    subprocess.run([compiler, "-std=c99", str(source), "-o", str(exe)], check=True, timeout=30)
    subprocess.run([exe], check=True, timeout=5)


def test_native_campaign_route_matrix(compiler, tmp_path):
    from pathlib import Path
    import json
    from test_spark_discovery import check_ark_campaign_routes
    src = Path(__file__).resolve().parents[1] / "port/linux/src"
    code = (src / "server_mode.c").read_text(encoding="utf-8")
    block = code[code.index("const char *ark_base = SDL_GetBasePath();"):code.index('#endif\n\tserver_json_array_begin(&json, "process_entrypoints")')]
    launcher = (src / "ark_inventory.inl").read_text(encoding="utf-8")
    present = launcher[launcher.index("int ark_companion_present("):launcher.index("const char *ark_package_problem(")]
    source, exe = tmp_path / "route_matrix.c", tmp_path / "route_matrix.exe"
    source.write_text(r"""
#include <stdio.h>
#include <stdlib.h>
#ifndef _WIN64
#define _WIN64 1
#endif
#define FALSE 0
#define HALO_MCC 1
#include "ark_component.h"
#include "server_json.h"
static int state;
#define SDL_GetBasePath() "fixture/"
#define config_boolean(key) (state & 8)
#define config_string(key) ((state & 16) ? "4" : "1")
const char *ark_package_problem(const char *base,int companion){
    return (state & (companion ? 2 : 1)) ? NULL : "missing";
}
const char *ark_check_nightly(const char *base,int *legacy){
    *legacy=0;
    return ark_package_problem(base,0);
}
int ark_stable_present(const char *base,int verify){return 0;}
int ark_h2_steam_scenario_matches(int level){return 0;}
#define PATH_SIZE 512
static int SDL_GetPathInfo(const char *path, void *info){
    if(!strcmp(path,"fixture/Ark/" ARK_ODST_EXE))return !!(state & 2);
    if(!strcmp(path,"fixture/Ark/odst/THIRD-PARTY-NOTICES.txt"))return !!(state & 6);
    return 0;
}
""" + present + r"""
const char *ark_shadowrun_marker(const char *base){return NULL;}
const char *ark_halo2_steam_problem(void){return "missing";}
void ark_mcc_inventory_read(const char *base,int odst,struct ark_mcc_inventory *i){
    i->selected_root="steam";
    i->campaign_verified=i->level_verified=1;
    if(state & 32){i->missions[0]="scenario";i->arenas[0]="scenario";}
}
int main(void){
 for(state=0;state<64;state++){
    struct server_json json;
    server_json_begin(&json);
    server_json_object_begin(&json,NULL);
""" + block + r"""
    server_json_object_end(&json);
    if(json.failed || json.depth) return 1;
    puts(json.text);
    server_json_free(&json);
 }
 return 0;
}
""", encoding="utf-8")
    subprocess.run([compiler, "-std=c99", "-I", src, source, src / "server_json.c", "-o", exe], check=True, timeout=30)
    rows = subprocess.run([exe], capture_output=True, check=True, timeout=10).stdout.splitlines()
    assert len(rows) == 64
    for state, line in enumerate(rows):
        games = {g["mode"]: g for g in json.loads(line)["compatibility_components"]}
        for mode in ("halo3", "halo3odst"):
            game = games[mode]
            check_ark_campaign_routes(game)
            party = game["direct_campaign_players"]
            companion = bool(state & 8) if mode == "halo3" else bool(state & 1 and state & 6)
            assert (party["selected_route"] != "nightly") == companion
            assert party["route_verified"] == bool(state & 1 and (not companion or state & 2))
            assert game["mcc_campaign"][0]["files_verified"] == (not state & 32)
