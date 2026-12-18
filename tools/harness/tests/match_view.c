#include <assert.h>
#include <float.h>
#include <string.h>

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
char const *config_string(char const *name) {
    assert(!strcmp(name, "display.death_camera"));
    return body ? "body" : "xbox";
}
static int game_engine_running(void) { return multiplayer; }
static int game_engine_has_teams(void) { return teams; }
static int network_coop_active(void) { return coop; }
static long local_player_get_player_index(long view) { return view + 10; }
static void *rasterizer_memory_alloc(void *data, size_t n) {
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
    assert(player_view_colors(1, &u.base) == original);
    red = 1; revision++;
    assert(player_view_colors(1, &u.base) == draw);
    assert(draw[0].red == 1 && draw[0].green == 0 && draw[1].blue == 1 && original[0].green == 1);
    render.local_player_index = 1;
    assert(player_view_colors(1, &u.base) == original);
    render.local_player_index = 0;
    teams = 1;
    assert(player_view_colors(1, &u.base) == original);
    teams = 0; coop = 1;
    assert(player_view_colors(1, &u.base) == original);
    coop = 0; out_of_memory = 1;
    assert(player_view_colors(1, &u.base) == original);
    out_of_memory = 0; u.unit.player_index = NONE;
    assert(player_view_colors(1, &u.base) == original);
    u.unit.player_index = 11; red = 0; revision++;
    assert(player_view_colors(1, &u.base) == original);
    return 0;
}
