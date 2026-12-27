"""Exercise the native map admission code with synthetic tag graphs."""
from pathlib import Path
from test_hud_button_style import run_c
import port_settings

ROOT = Path(__file__).resolve().parents[1]


def test_infection_menu():
    name, rows = next((k, v) for k, v in port_settings.settings_files().items()
                      if k.endswith('.video_settings.xml'))
    xml = (ROOT / 'port/assets/menus/ce' / name).read_text()
    assert xml.rstrip() == '\n'.join(rows).rstrip()
    assert 'INFECTION LOOK' in xml and 'FLOOD HUMAN' in xml and 'FLOOD ELITE' in xml


def test_infection_map_change(tmp_path):
    code = (ROOT / 'port/linux/game/floodfection_forms.c').read_text()
    run_c(tmp_path, r'''
#include <string.h>
#include <assert.h>
#include <math.h>
#define _pi 3.14159265f
#define csmemset memset
#define DATUM_INDEX_TO_ABSOLUTE_INDEX(i) (i)
#define TEST_FLAG(x,b) ((x)&(1<<(b)))
#define MIN(a,b) ((a)<(b)?(a):(b))
#define MAX(a,b) ((a)>(b)?(a):(b))
#define PIN(a,b,c) MIN(MAX(a,b),c)
enum { _unit_state_melee_attack=1, _unit_state_melee_airborne, _unit_state_land_soft,
    _unit_state_land_hard, _unit_base_seat_crouch, _biped_airborne_bit, _object_dead_bit };
typedef struct { float i,j,k; } real_vector3d;
struct player_datum { long unit_index; int quit_out_of_game; };
static struct player_datum test_player = {15,0};
#define player_get(i) (&test_player)
#define unit_datum biped_datum
static struct biped_datum {
    struct { real_vector3d translational_velocity, forward; int parent_object_index, damage_flags; } object;
    struct { struct { int state, base_seat_index; } animation; } unit;
    struct { int flags, player_melee_ticks; } biped;
} actor;
#define biped_try_and_get(i) (&actor)
typedef int boolean, real_matrix4x3;
typedef float real;
typedef unsigned char byte;
#define NONE (-1)
#define MAXIMUM_NODES_PER_MODEL 64
#define MAXIMUM_REGIONS_PER_OBJECT 8
#define HALO_PORT_MAXIMUM_NETWORK_PLAYERS 128
#define VALID_INDEX(i,n) ((unsigned)(i)<(unsigned)(n))
struct block { int count; };
static struct model { struct block nodes; int node_list_checksum; } test_model = {{12},7};
static struct animation_graph { struct block nodes, animations; } test_graph = {{12},{1}};
#define _animation_base 0
static struct animation { int frame_count, node_count, node_list_checksum, type; } test_clip = {4,12,7};
#define TAG_BLOCK_GET_ELEMENT(a,b,c) (&test_clip)
#define model_definition_get(i) (&test_model)
#define animation_graph_definition_get(i) (&test_graph)
static const char *test_choice;
#define config_string(k) test_choice
#define platform_log(...) ((void)0)
static int human, elite, lookups, alternate;
struct object_definition { struct { struct { long index; } model, animation_graph; } object; };
static struct object_definition test_biped;
struct tag_iterator { long next; };
#define object_definition_get(i) (&test_biped)
static void tag_iterator_new(struct tag_iterator *it, int group) {
    it->next = group == 'bipd' ? 2 : 3;
}
static long tag_iterator_next(struct tag_iterator *it) {
    long value = it->next;
    it->next = NONE;
    return value;
}
static int tag_loaded(int group, const char *name) {
    ++lookups;
    if (alternate && group == 'antr') return NONE;
    return strstr(name, "_human") ? human : elite;
}
static short animation_graph_get_animation_by_name(long i, const char *name) {
    return strstr(name, "idle") ? 0 : NONE;
}
''' + code[code.index('/* the forms ('):code.index('/* ---- each frame')] + r'''
int main(void) {
    test_choice = "classic";
    floodfection_forms_reset();
    assert(!floodfection_forms_active() && lookups == 0);
    human = NONE; elite = 4; test_choice = "human";
    floodfection_forms_reset();
    assert(forms.preferred == _form_elite && forms.animation_index[_form_elite][_form_action_run] == 0);
    forms.players[3].unit_index = 15;
    human = 1;
    floodfection_forms_reset();
    assert(forms.players[3].unit_index == NONE && forms.preferred == _form_human);
    actor.object.forward.i = 1;
    actor.object.parent_object_index = NONE;
    floodfection_forms_update(3, 1);
    assert(forms.players[3].unit_index == 15 && forms.players[3].action == _form_action_idle);
    actor.object.translational_velocity.i = FORM_RUN_SPEED;
    floodfection_forms_update(3, 1);
    assert(forms.players[3].action == _form_action_run);
    actor.biped.player_melee_ticks = 4;
    floodfection_forms_update(3, 1);
    assert(forms.players[3].action == _form_action_melee);
    floodfection_forms_update(3, 0);
    assert(forms.players[3].unit_index == NONE);
    actor.object.parent_object_index = 101;
    floodfection_forms_update(3, 1);
    assert(forms.players[3].unit_index == NONE);
    actor.object.parent_object_index = NONE;
    actor.object.damage_flags = 1 << _object_dead_bit;
    floodfection_forms_update(3, 1);
    assert(forms.players[3].unit_index == NONE && test_player.unit_index == 15);
    test_clip.type = 1;
    floodfection_forms_reset();
    assert(!floodfection_forms_active());
    test_clip.type = _animation_base;
    test_clip.node_list_checksum++;
    floodfection_forms_reset();
    assert(!floodfection_forms_active());
    test_clip.node_list_checksum--; test_graph.nodes.count--;
    floodfection_forms_reset();
    assert(!floodfection_forms_active());
    test_graph.nodes.count++;
    alternate = 1;
    test_biped.object.model.index = 8;
    test_biped.object.animation_graph.index = 3;
    floodfection_forms_reset();
    assert(!floodfection_forms_active());
    test_biped.object.model.index = human;
    test_biped.object.animation_graph.index = 5;
    floodfection_forms_reset();
    assert(!floodfection_forms_active());
    test_biped.object.animation_graph.index = 3;
    floodfection_forms_reset();
    assert(forms.preferred == _form_human && forms.animation_graph_index[_form_human] == 3);
    human = elite = NONE;
    floodfection_forms_reset();
    assert(!floodfection_forms_active());
    return 0;
}
''')
