/* Existing campaign interaction and inventory functions over focused world stubs. */
#include <math.h>
#include "harness.h"

enum { FIRST = 1, ALLY = 2, LEFT = 31, RIGHT = 32, BACKUP = 33, MAXIMUM_WEAPONS_PER_UNIT = 4 };
enum { _object_dead_bit, _object_connected_to_map_bit };
enum { _object_mask_biped = 1, _collision_result_object = 1, _collision_test_for_line_of_sight_flags = 1 };
enum { _scenario_type_solo, _scenario_type_multiplayer };
enum { _weapon_state_idle, _weapon_state_primary_reload };
enum { _player_action_result_swap_for_weapon, _player_action_result_add_weapon_to_inventory };
enum { _network_pickup_weapon };
#define VALID_INDEX(index, count) ((index) >= 0 && (index) < (count))
#define players_decide_pickups() (!client)

struct scenario { short type; };
struct player_datum { long unit_index, action_object_index; short action_result, local_player_index; };
struct unit_datum {
    long definition_index;
    struct { long parent_object_index, damage_flags, type; short owner_team_index; real_point3d position, bounding_sphere_center; real bounding_sphere_radius; } object;
    struct { long player_index, actor_index, weapon_object_indices[4], weapon_last_used_at_game_time[4];
             short current_weapon_index, desired_weapon_index; real_vector3d aiming_vector; } unit;
};
struct weapon_datum {
    long definition_index;
    struct { long parent_object_index, flags; } object;
    struct { short state; long flags; struct { short rounds_loaded, rounds_total; } magazines[2]; } weapon;
};
struct collision_result { int type; long object_index; };

static struct scenario map;
static struct player_datum player = { FIRST, RIGHT, _player_action_result_swap_for_weapon, 0 };
static struct unit_datum units[2];
static struct weapon_datum weapons[3];
static boolean enabled = TRUE, client = FALSE, friendly = TRUE, sight = TRUE, region = TRUE;
static boolean blocked, managed, compatible = TRUE, running_game, cutscene;
static int ready_count, hud_count;

static struct scenario *global_scenario_try_and_get(void) { return &map; }
static struct player_datum *player_get(long id) { (void)id; return &player; }
static struct unit_datum *unit_try_and_get(long id) { return id == FIRST || id == ALLY ? &units[id-1] : NULL; }
static void *object_try_and_get_and_verify_type(long id, int type) { (void)type; return unit_try_and_get(id); }
static struct unit_datum *unit_get(long id) { return unit_try_and_get(id); }
static struct weapon_datum *weapon_try_and_get(long id) { return id >= LEFT && id <= BACKUP ? &weapons[id-LEFT] : NULL; }
static struct weapon_datum *weapon_get(long id) { return weapon_try_and_get(id); }
static boolean extraction_owns_map(void) { return managed; }
static boolean cinematic_in_progress(void) { return cutscene; }
static boolean game_engine_running(void) { return running_game; }
static boolean config_boolean(char const *name) { CHECK(!strcmp(name, "network.coop_allied_weapon_exchange"),"wrong setting"); return enabled; }
static boolean game_solo_teams_are_friendly(long first, long second) { (void)first; (void)second; return friendly; }
static boolean player_action_target_in_region(long player_id, long target) { (void)player_id; (void)target; return region; }
static real distance3d(real_point3d const *a, real_point3d const *b) { return fabsf(a->x-b->x); }
static void vector_from_points3d(real_point3d const *a, real_point3d const *b, real_vector3d *v) { v->i=b->x-a->x; }
static void unit_get_camera_position(long id, real_point3d *p) { *p=unit_get(id)->object.position; }
static boolean fast_vector_intersects_sphere(real_point3d const *eye, real_vector3d const *dir, real_point3d const *p, real r)
{ (void)eye; (void)dir; (void)p; (void)r; return sight; }
static boolean collision_test_vector(int flags, real_point3d const *p, real_vector3d const *dir, long id, struct collision_result *hit)
{ (void)flags; (void)p; (void)dir; (void)id; hit->object_index=NONE; return blocked; }
static boolean weapon_is_flag(long id) { (void)id; return FALSE; }
static boolean unit_approve_weapon_pickup(long unit, long weapon)
{
    for (short slot=0; slot<MAXIMUM_WEAPONS_PER_UNIT; ++slot) {
        struct weapon_datum *other=weapon_try_and_get(unit_get(unit)->unit.weapon_object_indices[slot]);
        if (other && other->definition_index==weapon_get(weapon)->definition_index)
            return FALSE;
    }
    return TRUE;
}
enum { _weapon_ally_swap_given_bit=7, _weapon_type_plasma_pistol=3, _object_type_biped=0,
       _weapon_doesnt_count_toward_maximum_bit=1 };
#define SET_FLAG(f,b,x) ((f)=(x)?((f)|FLAG(b)):((f)&~FLAG(b)))
#ifndef _WIN32
#include <strings.h>
#define _stricmp strcasecmp
#endif
struct block { int count; void *data; };
#define TAG_BLOCK_GET_ELEMENT(block,i,type) (&((type *)(block)->data)[i])
struct animation_graph_weapon_type { const char *label; };
struct animation_graph_weapon_class { const char *label; struct block weapon_types; };
struct animation_graph_unit_seat { const char *label; struct block weapon_classes; };
struct animation_graph { struct block unit_seats; };
static struct animation_graph_weapon_type rifle[]={{"ar"}}, pistol[]={{""},{"hp"}}, plasma[]={{"pr"}};
static struct animation_graph_weapon_class standing[]={{"rifle",{1,rifle}},{"pistol",{2,pistol}},{"rifle",{1,plasma}}};
static struct animation_graph_unit_seat seats[]={{"stand",{3,standing}},{"crouch",{2,standing}}};
static struct animation_graph graph={{2,seats}};
struct weapon_magazine_definition { short rounds_loaded_maximum; };
struct weapon_definition { struct { int flags,weapon_type; struct block magazines; } weapon; };
#define NUMBEROF(a) (sizeof(a)/sizeof((a)[0]))
static struct weapon_magazine_definition magazine[2]={{12},{6}};
static struct weapon_definition def={{0,_weapon_type_plasma_pistol,{1,magazine}}};
static struct { struct { struct { long index; } animation_graph; } object; } biped;
static int depleted;
#define weapon_definition_get(i) (&def)
#define weapon_can_be_fired(i) (!depleted)
#define weapon_get_label(i) ((i)==LEFT?"pp":"ar")
#define unit_definition_get(i) (&biped)
static struct animation_graph *animation_graph_definition_get(long index) { (void)index; return &graph; }
#define unit_get_current_weapon_index(i) (unit_get(i)->unit.weapon_object_indices[unit_get(i)->unit.current_weapon_index])
#define unit_get_desired_weapon_index(i) (unit_get(i)->unit.weapon_object_indices[unit_get(i)->unit.desired_weapon_index])
#define network_game_distributed_client() client
#define network_coop_active() client
#define network_objects_client_has(i) ((i)!=NONE)
#define unit_get_seat_label(i) "stand"
#define game_engine_allow_pick_up(u,w) compatible
static boolean unit_set_or_test_seat_and_weapon_label(long id, const char *seat, const char *label, boolean change)
{
    (void)seat; (void)change;
    return id!=ALLY || strcmp(label,"pp");
}
static void object_detach(long id) { weapon_get(id)->object.parent_object_index=NONE; }
static void object_disconnect_from_map(long id) { weapon_get(id)->object.flags &= ~FLAG(_object_connected_to_map_bit); }
static void object_set_visibility(long id, boolean visible) { (void)id; (void)visible; }
static void item_in_unit_inventory(long item, long owner) { (void)item; (void)owner; }
static void first_person_weapon_message_from_unit(long id, short message) { (void)id; CHECK(message==13,"wrong native removal message"); }
static void unit_ready_desired_weapon(long id, boolean immediate)
{
    struct unit_datum *unit=unit_get(id);
    CHECK(!immediate && unit->unit.current_weapon_index==NONE,"normal ready animation must run on the new slot");
    unit->unit.current_weapon_index=unit->unit.desired_weapon_index;
    long index=unit->unit.weapon_object_indices[unit->unit.current_weapon_index];
    weapon_get(index)->object.parent_object_index=id;
    ready_count++;
}
static void hud_picked_up_weapon(short local, long tag) { (void)local; (void)tag; hud_count++; }
static void player_network_picked_up(struct player_datum *p,long id, int kind,long tag, int count)
{ (void)p; (void)id; (void)kind; (void)tag; CHECK(!count,"exchange must not grant ammo"); }
static void player_control_unzoom(long id) { (void)id; }
static boolean unit_drop_current_weapon(long id, boolean a) { (void)id; (void)a; CHECK(FALSE,"exchange used world drop"); return FALSE; }
static boolean unit_drop_selected_weapon(long id) { return unit_drop_current_weapon(id,FALSE); }
static boolean unit_add_weapon_to_inventory(long id,long weapon,long mode)
{ (void)weapon; (void)mode; return unit_drop_current_weapon(id,FALSE); }

#include "exchange.inc"

int main(int argc, char **argv)
{
    char const *test = argc > 1 ? argv[1] : "";
    for (short i=0; i<2; ++i) {
        units[i].object.parent_object_index=NONE;
        for (short slot=0; slot<4; ++slot)
            units[i].unit.weapon_object_indices[slot]=NONE;
        units[i].unit.current_weapon_index=units[i].unit.desired_weapon_index=i;
        units[i].unit.weapon_object_indices[i]=LEFT+i;
        units[i].unit.player_index=i ? NONE : 0;
        units[i].unit.actor_index=i ? 17 : NONE;
        weapons[i].object.parent_object_index=FIRST+i;
        weapons[i].definition_index=100+i;
        weapons[i].weapon.magazines[0].rounds_loaded=7+i;
        weapons[i].weapon.magazines[0].rounds_total=17+i;
    }
    units[0].unit.weapon_object_indices[2]=BACKUP;
    weapons[2].definition_index=102;
    units[1].object.position.x=.9f;
    if (!strcmp(test,"poses")) {
        CHECK(!strcmp(unit_exchange_animation_label(&graph,"stand","pr",0),"pr"),"native pose lost");
        CHECK(!strcmp(unit_exchange_animation_label(&graph,"crouch","pr",0),"ar"),"crouched rifle fallback");
        CHECK(!strcmp(unit_exchange_animation_label(&graph,"crouch","pp",3),"hp"),"pistol fallback");
        CHECK(!strcmp(unit_exchange_animation_label(&graph,"missing","pp",3),"pp"),"invented missing seat");
        CHECK(!strcmp(unit_exchange_label(ALLY,LEFT,"stand",FALSE),"pp"),"untraded weapon changed");
        CHECK(!strcmp(unit_exchange_label(FIRST,LEFT,"stand",TRUE),"pp"),"player got fallback");
        CHECK(player_handle_weapon_swap(0),"exchange rejected valid fallback");
        CHECK(!strcmp(unit_exchange_label(ALLY,LEFT,"crouch",FALSE),"hp"),"lost pose on crouch");
        CHECK(!strcmp(unit_exchange_label(FIRST,LEFT,"stand",FALSE),"pp"),"player pose changed");
        return 0;
    }
    if (!strcmp(test,"second-magazine")) {
        def.weapon.magazines.count=2;
        weapons[0].weapon.magazines[0].rounds_loaded=weapons[0].weapon.magazines[0].rounds_total=0;
        CHECK(!unit_weapon_tradeable(LEFT),"both magazines empty");
        weapons[0].weapon.magazines[1].rounds_total=5;
        CHECK(player_handle_weapon_swap(0),"ignored secondary ammunition");
        CHECK(weapons[0].weapon.magazines[1].rounds_total==5,"lost secondary ammunition");
        return 0;
    }
    if (!strcmp(test,"replica")) {
        client=TRUE;
        CHECK(!strcmp(unit_exchange_label(ALLY,LEFT,"stand",FALSE),"pp"),"unowned client weapon changed");
        units[1].unit.weapon_object_indices[1]=LEFT;
        CHECK(!strcmp(unit_exchange_label(ALLY,LEFT,"stand",FALSE),"hp"),"missing replica pose");
        enabled=FALSE;
        CHECK(!strcmp(unit_exchange_label(ALLY,LEFT,"stand",FALSE),"pp"),"disabled replica pose changed");
        return 0;
    }
    if (!strcmp(test,"same-type")) weapons[1].definition_index=weapons[0].definition_index;
    CHECK(player_allied_weapon_offer(&player, ALLY)==RIGHT,"valid ally does not offer the exact weapon object");

    if (!strcmp(test,"enabled") || !strcmp(test,"same-type")) {
        CHECK(player_handle_weapon_swap(0),"native held action did not swap");
        CHECK(units[0].unit.weapon_object_indices[0]==RIGHT && units[1].unit.weapon_object_indices[1]==LEFT,"slot identity was lost");
        CHECK(units[0].unit.weapon_object_indices[2]==BACKUP,"back-up weapon changed");
        CHECK(weapons[0].object.parent_object_index==ALLY && weapons[1].object.parent_object_index==FIRST,"attached ownership disagrees");
        CHECK(weapons[0].weapon.magazines[0].rounds_loaded==7 && weapons[1].weapon.magazines[0].rounds_loaded==8 &&
            weapons[0].weapon.magazines[0].rounds_total==17 && weapons[1].weapon.magazines[0].rounds_total==18,"weapon ammo was changed");
        CHECK(ready_count==2 && hud_count==1,"native ready or pickup acknowledgment count was wrong");
        CHECK(!player_handle_weapon_swap(0) && ready_count==2,"stale cached request exchanged again");
        return 0;
    }
    if (!strcmp(test,"disabled")) enabled=FALSE;
    else if (!strcmp(test,"spent")) depleted=TRUE;
    else if (!strcmp(test,"empty")) weapons[1].weapon.magazines[0].rounds_loaded=weapons[1].weapon.magazines[0].rounds_total=0;
    else if (!strcmp(test,"objective")) def.weapon.flags=FLAG(_weapon_doesnt_count_toward_maximum_bit);
    else if (!strcmp(test,"no-pose")) graph.unit_seats.count=0;
    else if (!strcmp(test,"client")) { client=TRUE; units[1].unit.actor_index=NONE; CHECK(player_allied_weapon_offer(&player, ALLY)==RIGHT,"remote offer requires host-only actor data"); }
    else if (!strcmp(test,"enemy")) friendly=FALSE;
    else if (!strcmp(test,"space")) units[1].object.position.x=1.01f;
    else if (!strcmp(test,"wall")) blocked=TRUE;
    else if (!strcmp(test,"incompatible")) compatible=FALSE;
    else if (!strcmp(test,"seated")) units[1].object.parent_object_index=11;
    else if (!strcmp(test,"busy")) weapons[0].weapon.state=_weapon_state_primary_reload;
    else if (!strcmp(test,"duplicate")) weapons[2].definition_index=101;
    else if (!strcmp(test,"managed")) managed=TRUE;
    else if (!strcmp(test,"region")) region=FALSE;
    else if (!strcmp(test,"human-player")) units[1].unit.player_index=3;
    else if (!strcmp(test,"stale")) units[1].unit.current_weapon_index=NONE;
    else if (!strcmp(test,"competitive")) running_game=TRUE;
    else if (!strcmp(test,"cutscene")) cutscene=TRUE;
    else return 2;
    CHECK(!player_handle_weapon_swap(0) && !ready_count && !hud_count, "invalid request changed an inventory");
    CHECK(units[0].unit.weapon_object_indices[0]==LEFT && units[1].unit.weapon_object_indices[1]==RIGHT,
        "one side of a refused exchange lost its weapon");
    return 0;
}
