#include <assert.h>
#include <float.h>
#include <string.h>
#include <stdio.h>

typedef float real;
typedef int boolean;
typedef struct { real red, green, blue; } real_rgb_color;
enum { NONE = -1, _object_type_biped = 1, NUMBER_OF_OBJECT_CHANGE_COLORS = 4 };
struct object_datum { struct { int type; } object; };
struct unit_datum { struct object_datum base; struct { long player_index; } unit; };
static struct { long local_player_index; } render;
static struct { real multiplayer_switch_timer, singleplayer_switch_timer; } dead_camera_constants = {15, 3};
static int multiplayer, teams, coop, red, body, out_of_memory;
static unsigned long revision;
static real_rgb_color original[4] = {{0, 1, 0}, {0, 0, 1}}, draw[4];
static real_rgb_color const *object_get_change_colors(long index) { (void)index; return original; }
static unsigned long config_changes(void) { return revision; }
static int config_boolean(char const *name) { assert(!strcmp(name, "display.simple_colors")); return red; }
#define FORERUNNER_ARMOR
#define NUMBEROF(x) ((int)(sizeof(x)/sizeof(*(x))))
#define VALID_INDEX(i, n) ((i) >= 0 && (i) < (n))
#define MIN(a,b) ((a) < (b) ? (a) : (b))
#define TAG_BLOCK_GET_ELEMENT(block, i, type) (&(block)->items[i])
#define platform_log(...) ((void)0)
enum { FALSE, TRUE, MAXIMUM_REGIONS_PER_OBJECT = 8 };
typedef unsigned char byte;
struct model_region_permutation { char name[32]; };
struct model_region { char name[32]; struct { int count; struct model_region_permutation items[3]; } permutations; };
struct model { struct { int count; struct model_region items[4]; } regions; };
static struct model test_model;
static struct model *model_definition_get(long index) { assert(index == 42); return &test_model; }
static byte source_perms[8], frame_perms[8];
static byte *object_get_region_permutations(long index, short *n) { (void)index; *n = 8; return source_perms; }
#define MAXIMUM_NUMBER_OF_LOCAL_PLAYERS 4
#define SERVICE_RECORD_MAXIMUM_COUNT 2000000000
#define SERVICE_RECORD_FILE_NAME "service_record.txt"
#define _game_connection_film_playback 7
#define error(...) ((void)0)
struct service_record { long covenant_kills, kills; };
static struct service_record saved[2];
struct player_datum { int quit_out_of_game; short local_player_index; };
static struct player_datum who = {0,1};
static long profile_id = NONE;
static int playback, notices, blocked, writes;
static int game_connection(void) { return playback; }
static struct player_datum *player_try_and_get(long player) { return player == 11 ? &who : NULL; }
static void hud_print_notice(short local, char const *s) { assert(local == 1 && strstr(s, "Scout")); notices++; }
static int armor_stock_model(long model_index) { return model_index == 7; }
static void armor_geometry_reset(void) {}
static int stubbs_mode_active(void) { return 0; }
static long player_ui_get_active_player_profile_index(short local) { return local == 1 ? profile_id : NONE; }
static long player_ui_get_player1_last_used_profile_index(void) { return 0; }
static int player_profile_get_enclosing_directory_path(long id, char *directory) {
    assert(id == 0 || id == 1);
    strcpy(directory, id ? "B/" : "A"); return 1;
}
static void platform_translate_path(char const *path, char *out, unsigned long len) {
    assert(strlen(path) < len); strcpy(out, path);
}
static int service_record_load(char const *path, struct service_record *r) {
    assert(!strcmp(path+1, "/service_record.txt"));
    *r = saved[path[0] == 'B']; return 1;
}
static int service_record_save(char const *path, struct service_record const *r) {
    if (blocked) return 0;
    ++writes; saved[path[0] == 'B'] = *r; return 1;
}
char const *config_string(char const *name) {
    if (!strcmp(name,"debug.network_test")) return "";
    if (!strcmp(name,"display.armor_finish")) return "recon";
    if (!strcmp(name,"display.armor_helmet")) return "scout";
    if (!strcmp(name,"display.armor_shoulders")) return "commando";
    if (!strcmp(name,"display.armor_chest")) return "recon";
    assert(!strcmp(name, "display.death_camera"));
    return body ? "body" : "xbox";
}
static int game_engine_running(void) { return multiplayer; }
static int game_engine_has_teams(void) { return teams; }
static int network_coop_active(void) { return coop; }
static long local_player_get_player_index(long view) { return view + 10; }
static void *rasterizer_memory_alloc(void *data, size_t n) {
    if (n == sizeof(frame_perms)) return out_of_memory ? NULL : memcpy(frame_perms, data, n);
    assert(n == sizeof(draw));
    return out_of_memory ? NULL : memcpy(draw, data, n);
}
#define csstrcmp strcmp
#define csmemcpy memcpy
#include "under_test.inc"

int main(void) {
    struct unit_datum u = {{{_object_type_biped}}, {11}};
    assert(dead_camera_cycle_time() == 3);
    multiplayer = 1;
    assert(dead_camera_cycle_time() == 15);
    body = 1;
    assert(dead_camera_cycle_time() == FLT_MAX);
    assert(player_view_colors(1, &u.base, 42) == original);
    red = 1; revision++;
    assert(player_view_colors(1, &u.base, 42) == draw);
    assert(draw[0].red == 1 && draw[0].green == 0 && draw[1].blue == 1 && original[0].green == 1);
    render.local_player_index = 1;
    assert(player_view_colors(1, &u.base, 42) == original);
    render.local_player_index = 0;
    teams = 1;
    assert(player_view_colors(1, &u.base, 42) == original);
    teams = 0; coop = 1;
    assert(player_view_colors(1, &u.base, 42) == original);
    coop = 0; out_of_memory = 1;
    assert(player_view_colors(1, &u.base, 42) == original);
    out_of_memory = 0; u.unit.player_index = NONE;
    assert(player_view_colors(1, &u.base, 42) == original);
    u.unit.player_index = 11; red = 0; revision++;
    assert(player_view_colors(1, &u.base, 42) == original);
    test_model.regions.count = 4;
    for (int i = 0; i < 4; ++i) {
        char const *names[] = {"fr_helmet", "fr_shoulders", "fr_chest", "torso"};
        struct model_region *region = &test_model.regions.items[i];
        strcpy(region->name, names[i]);
        region->permutations.count = 3;
        strcpy(region->permutations.items[1].name, i == 1 ? "commando" : "scout");
        strcpy(region->permutations.items[2].name, "recon");
    }
    armor_bind(1,11); /* Guest must never use slot zero's last profile. */
    armor_covenant_kill(11);
    assert(!writes && !profiles[1].pending);
    profile_id = 1; saved[1].covenant_kills = 9;
    armor_bind(1,11);
    playback = _game_connection_film_playback;
    armor_covenant_kill(11);
    playback = 0; who.quit_out_of_game = 1;
    armor_covenant_kill(11);
    who.quit_out_of_game = 0;
    armor_covenant_kill(12);
    assert(!notices && !profiles[1].pending);
    armor_covenant_kill(11);
    assert(notices == 1 && armor_rank(1,11) == 1 && armor_rank(1,12) == 0);
    profile_id = 0; blocked = 1;
    armor_bind(1,11);
    assert(!armor_rank(1,11) && !writes);
    saved[1].kills = 12; /* A multiplayer report completed since binding. */
    blocked = 0; armor_leave(); armor_leave();
    assert(writes == 1 && !saved[0].covenant_kills && saved[1].covenant_kills == 10 && saved[1].kills == 12);
    profile_id = 1; armor_bind(1,11);
    assert(armor_rank(1,11) == 2);
    assert(player_view_regions(1, &u.base, 42) == source_perms);
    render.local_player_index = 1;
    assert(player_view_colors(1, &u.base, 42) == draw && draw[0].blue == .35f && original[0].green == 1);
    assert(player_view_colors(1, &u.base, 7) == draw && draw[2].blue == .35f && draw[0].green == 1);
    assert(player_view_regions(1, &u.base, 42) == frame_perms);
    assert(frame_perms[0] == 1 && !frame_perms[1] && frame_perms[2] == 2 && !frame_perms[3]);
    assert(!source_perms[0] && !source_perms[2]);
    teams = 1; saved[1].kills = 25; armor_bind(1,11); source_perms[0] = 2;
    assert(player_view_colors(1, &u.base, 42) == original);
    assert(player_view_regions(1, &u.base, 42) == frame_perms);
    assert(frame_perms[0] == 2 && frame_perms[1] == 1);
    out_of_memory = 1; teams = 0;
    assert(player_view_regions(1, &u.base, 42) == source_perms);
    assert(player_view_colors(1, &u.base, 42) == original);
    return 0;
}
