/* Real Extraction + shared gear + native inventory operations in one bounded
 * world. No native rendering, packets, identity proof or AI is simulated here. */
#define GEAR_FIXTURE_ONLY
#define EXTRACTION_FIXTURE
#include "gear.c"
#include <wchar.h>
#include <math.h>
#ifndef _WIN32
#include <strings.h>
#define _stricmp strcasecmp
#endif
#define valid_real(x) isfinite(x)
#define HALO_GAME_BROWSER 1
#define HALO_GUIDE 1
static int field_panel_requests;
#define HALO_PORT_MAXIMUM_NETWORK_PLAYERS 16
#define HALO_PORT_MAXIMUM_NETWORK_MACHINES 16
#define MAXIMUM_NUMBER_OF_LOCAL_PLAYERS 4
#define MAXIMUM_FILENAME_LENGTH 255
#define MAXIMUM_WEAPONS_PER_UNIT 4
#define TICKS_PER_SECOND 30
#define WEAPON_DEFINITION_TAG 1
#define EQUIPMENT_DEFINITION_TAG 0x65716970
#define BIPED_DEFINITION_TAG 2
#define VEHICLE_DEFINITION_TAG 0x76656869
typedef unsigned short word;
typedef struct {real yaw,pitch,roll;} real_euler_angles3d;
typedef struct {real r,g,b;} real_rgb_color;
#define NETWORK_RULES_TIME_WINDOW_TICKS 450
#define csmemset memset
#define SET_FLAG(value, bit, set) ((value) = (set) ? ((value) | FLAG(bit)) : ((value) & ~FLAG(bit)))
#define TAG_BLOCK_GET_ELEMENT(block,index,type) (&((type *)(block)->address)[index])
enum { _object_mask_biped=1, _object_mask_control=2, _object_mask_weapon=4, _object_mask_vehicle=8, _object_type_vehicle=1, _object_type_biped=0, _object_type_control=8,
 _object_mask_unit=_object_mask_biped|_object_mask_vehicle, _object_type_weapon=2,
 _object_dead_bit=0, _unit_grenade_throw_idle=0, _unit_add_weapon_starting=0,
 _object_die_act_of_god_bit=1,
 _object_die_act_of_god_silent_bit=2, _object_die_act_of_god_no_statistics_bit=3, _object_shield_over_charging_bit=4,
 _unit_control_crouch_modifier_bit=0, _unit_control_jump_bit=1, _unit_control_integrated_light_bit=4, _unit_control_action_bit=6,
 _unit_control_weapon_reload_bit=10, _unit_control_weapon_primary_trigger_bit=11,
 _unit_control_weapon_secondary_trigger_bit=12, _unit_control_throw_grenade_bit=13,
 _unit_control_use_equipment_bit=7, _unit_control_swap_weapons_bit=14, _unit_control_user_animation1_bit=2,
 _collision_test_structure_bit=0, _collision_test_objects_bit=1,
 _collision_test_front_facing_surfaces_bit=2, _collision_test_back_facing_surfaces_bit=3,
 _delta_capability_coop=6, _delta_capability_object_sync=17 };
struct tag_block { long count; void *address; };
struct tag_reference {long index;};
#include "body_types.inc"
#include "native_teams.inc"
#include "medical_hud_types.inc"
#include "equipment_ownership.inc"
struct object_fields { long first_child_object_index, next_object_index; short type; long parent_object_index, owner_player_index; unsigned long flags; short name_index; long damage_flags; real_point3d position;
 real_point3d bounding_sphere_center; real body_vitality, shield_vitality, maximum_shield_vitality; short owner_team_index, shield_stun_ticks; real_vector3d forward,up,translational_velocity,angular_velocity;
 real_rgb_color base_change_colors[4], outgoing_change_colors[4]; };
struct object_datum { long definition_index; struct object_fields object; };
struct unit_animation { short state, seat_index; };
struct unit_datum { long definition_index; struct object_fields object;
 struct { long player_index, actor_index, swarm_actor_index, equipment_object_index, weapon_object_indices[4], driver_object_index; short current_weapon_index, desired_weapon_index, parent_seat_index;
  signed char grenade_counts[2]; short grenade_throw_state; unsigned long control_flags,flags;
  struct unit_animation animation;
  real active_camouflage,active_camouflage_super_amount;long cause_for_camo_regrowth;
  real_vector3d throttle; } unit;
 struct { unsigned long flags; unsigned char on_ground_ticks; } vehicle; };
struct weapon_datum { long definition_index; struct object_fields object;
 struct { unsigned long flags; } item;
 struct { struct { short rounds_loaded, rounds_total; } magazines[2]; float age; } weapon; };
struct control_datum { long definition_index; struct object_fields object;
 struct {short position_group_index,power_group_index;unsigned short flags;} device; };
#define device_datum control_datum
struct device_group_datum {real actual_value;unsigned short flags;};
struct player_datum { long unit_index,team_index,dead_unit_index,action_result,action_object_index; short local_player_index; boolean quit_out_of_game;
 short powerup_durations[NUMBER_OF_PLAYER_POWERUPS];
 struct {short kills[4],deaths;} statistics;
 struct { short machine_index, controller_index; } network_player_data; };
struct weapon_definition { struct { unsigned long flags; struct tag_block magazines; } weapon; };
struct weapon_magazine_definition { short rounds_loaded_maximum, rounds_total_maximum, rounds_total_initial; };
struct game_globals_grenade { short maximum_count; };
struct game_globals_player_information { struct tag_reference player_unit; };
struct game_globals { struct tag_block grenades, player_information; };
struct control_definition { struct { short triggers_when,type;real call_value;
 struct {long index;} on_effect,off_effect,denied_effect; } control; };
struct scenario_object_name { char name[32]; short runtime_object_type,runtime_scenario_datum_index; };
struct unit_definition {struct {struct tag_block seats;} unit;struct {struct tag_reference model,animation_graph;} object;};
enum {_scenario_trigger_volume_type_oriented=1};
struct scenario_trigger_volume { char name[32]; short type; };
#include "mission_types.inc"
#include "profile_types.inc"
struct player_starting_location { real_point3d position; real facing; short team_index, structure_bsp_reference_index; };
struct ai_command_list_definition { char name[32]; short runtime_structure_bsp_reference_index; struct tag_block commands,points; };
struct scenario { short type; struct tag_block object_names, trigger_volumes, players, hs_scripts, starting_profiles, device_groups,bipeds,biped_palette; struct tag_reference hud_messages; struct tag_block controls, control_palette, structure_bsp_references, vehicles, vehicle_palette, cutscene_flags, ai_encounters, ai_command_lists; };
struct object_placement_data { long definition_index,owner_player_index; short owner_team_index,variant_number; real_point3d position; real_vector3d forward,up,translational_velocity,angular_velocity; };
struct delta_peer_identity { byte account[16]; int bound; };
struct data_iterator { short next; long datum_index; };
struct player_action { unsigned long control_flags; real primary_trigger; struct {real i,j;} throttle;
 short desired_zoom_level, desired_weapon_index; };
struct collision_result { long object_index; };

static struct player_datum players[8];
static long player_handles[8] = { 0x10000, 0x10001, 0x10002, 0x10003, 0x10004, 0x10005, 0x10006, 0x10007 };
static long unit_handles[8] = { 0x1000a, 0x1000b, 0x1000c, 0x1000d, 0x1000e, 0x1000f, 0x10010, 0x10011 };
static struct unit_datum units[8];
static struct unit_datum model_bodies[4];
static long model_handles[4];
static boolean original_deleted[8];
static short body_creations,fail_body_create;
static long incompatible_body_weapon=NONE;
static struct unit_datum dropships[2];
static long dropship_handles[2]={0x10014,0x10015};
#include "transport_seat_flags.inc"
struct unit_seat {unsigned long flags; char label[32],marker_name[32];};
static struct unit_seat transport_seats[2];
static struct unit_definition dropship_tag={{{2,transport_seats}}},character_tag;
static boolean native_cinematic;
static long recorded_aircraft=NONE;
static long human_plane_aircraft=NONE;
static struct unit_definition *unit_definition_get(long index) { if(index==4||index==5)return &character_tag;CHECK(index==300,"native vehicle definition");return &dropship_tag; }
static short active_players=2;
static struct { long handle; struct weapon_datum datum; boolean flag; } weapons[96];
static short weapon_count, fail_allocate, fail_attach;
static boolean fail_refund, fail_confirm, publish_confirm;
static struct control_datum controls[7];
static long control_handles[7] = { 0x10003, 0x10004, 0x10005, 0x10006, 0x10007, 0x10008, 0x10009 };
static struct control_definition control_tag;
static struct device_group_datum device_groups[12];
static struct data_array device_group_table;
static struct data_array *device_groups_data=&device_group_table;
static int control_updates[7],control_effects[7];
#include "controls_types.inc"
static struct weapon_magazine_definition magazine = { 20, 200, 0 };
static struct weapon_definition weapon_tag = { { 0, { 1, &magazine } } };
static long missing_tag = NONE, unusable_tag = NONE;
static struct game_globals_grenade grenades[2] = { {4}, {4} };
static struct game_globals_player_information native_player_body = { {4} };
static struct game_globals globals = { { 2, grenades }, { 1, &native_player_body } };
static struct scenario_object_name names[11] = { {"extraction_deploy"}, {"extraction_activate"}, {"extraction_loadout"},
 {"extraction_pelican",_object_type_vehicle},{"extraction_spirit",_object_type_vehicle},
 {"extraction_unsc"},{"extraction_covenant"}, {"extraction_unsc_body",_object_type_biped,0},{"extraction_covenant_body",_object_type_biped,1} };
static struct scenario_starting_profile faction_profiles[2];
static struct scenario_object_datum body_placements[2];
static struct scenario_object_palette_entry body_palette[2];
enum { _scenario_device_not_usable_bit = 4 };
struct scenario_device_datum { short power_group_index, position_group_index; unsigned long flags; };
struct scenario_control_datum { struct scenario_object_datum object; struct scenario_device_datum device; };
static struct scenario_control_datum placed_controls[7];
static struct scenario_device_datum const *control_scenario_device_data(struct scenario_control_datum const *control)
{ return &control->device; }
static struct scenario_object_palette_entry control_palette[1];
#define CONTROL_DEFINITION_TAG 0x6374726c
static struct scenario_trigger_volume volumes[7] = { {"extraction_zone"}, {"extraction_return"} };
static boolean overlap_hub_starts;
static struct player_starting_location starts[3];
static boolean scenario_uses_regional_gameplay(struct scenario const *scenario)
{
 return scenario->structure_bsp_references.count > 1;
}
static struct scenario scenario = { _scenario_type_solo, {3,names}, {2,volumes}, {2,starts}, {0,NULL} };
static struct hs_script completion_script;
static struct hs_script transport_scripts[3];
static short completion_wakes, transport_wakes[2], transport_aborts[2];
static struct hs_script squad_scripts[6];
static short squad_wakes[2], squad_aborts[2], squad_begins[2];
static boolean supply_fixture, supply_inbound;
static short hs_find_script_by_name(char const *name) {(void)name;return NONE;}
static short hs_runtime_port_scenario_boolean(char const *name)
{return supply_fixture&&!strcmp(name,"supply_unsc_busy")?supply_inbound:NONE;}
static boolean hs_scenario_script_disabled(short index) {(void)index;return FALSE;}
static boolean hs_evaluate_by_name(char const *name)
{
 if(!supply_fixture||strcmp(name,"supply_unsc_dispatch"))return FALSE;
 supply_inbound=TRUE;return TRUE;
}
static boolean hs_wake_by_name(char const *name)
{
 if(!strcmp(name,"forerunner_pelican_complete"))transport_wakes[0]++;
 else if(!strcmp(name,"forerunner_spirit_complete"))transport_wakes[1]++;
 else if(!strcmp(name,"forerunner_pelican_aborted"))transport_aborts[0]++;
 else if(!strcmp(name,"forerunner_spirit_aborted"))transport_aborts[1]++;
 else if(!strcmp(name,"forerunner_squad_01_complete"))squad_wakes[0]++;
 else if(!strcmp(name,"forerunner_squad_02_complete"))squad_wakes[1]++;
 else if(!strcmp(name,"forerunner_squad_01_aborted"))squad_aborts[0]++;
 else if(!strcmp(name,"forerunner_squad_02_aborted"))squad_aborts[1]++;
 else if(!strcmp(name,"forerunner_squad_01_begin"))squad_begins[0]++;
 else if(!strcmp(name,"forerunner_squad_02_begin"))squad_begins[1]++;
 else {CHECK(!strcmp(name,"forerunner_extraction_complete"),"wrong mission continuation");completion_wakes++;}
 return TRUE;
}
static struct scenario *global_scenario = &scenario;
static struct scenario *global_scenario_get(void) {return global_scenario;}
static struct tag_block *scenario_get_object_type_scenario_datums(struct scenario *s,short type,long *size)
{if(type==_object_type_control){*size=sizeof(struct scenario_control_datum);return &s->controls;}
 *size=sizeof(struct scenario_object_datum);
 if(type==_object_type_vehicle)return &s->vehicles;
 CHECK(type==_object_type_biped,"unexpected template type");return &s->bipeds;}
static struct tag_block *scenario_get_object_type_scenario_palette(struct scenario *s,short type)
{if(type==_object_type_control)return &s->control_palette;
 if(type==_object_type_vehicle)return &s->vehicle_palette;
 CHECK(type==_object_type_biped,"unexpected template palette");return &s->biped_palette;}
static void *tag_block_get_element_with_size(struct tag_block *block,long index,long size)
{CHECK(VALID_INDEX(index,block->count),"template outside native block");return (byte *)block->address+index*size;}
#include "device_binding.inc"
static struct scenario_device_group authored_groups[12];
static short boarding_changes;
static real device_group_get_value(short index) {CHECK(index>=0&&index<12,"invalid native group read");return device_groups[index].actual_value;}
static void device_group_set_actual_value(short index,real value)
{CHECK(index>=0&&index<12,"invalid native group output");device_groups[index].actual_value=value;boarding_changes++;}
static boolean extra_grenades;
static boolean mcc_grenades_active(void) {return extra_grenades;}
static short mcc_grenades_type_count(void) {return extra_grenades?4:2;}
static int team_updates,actor_team_updates;
static void actor_set_team(long actor,short team) {CHECK(actor==7,"unexpected faction actor");actor_team_updates++;}
static void ai_update_team_status(void) {team_updates++;}
static void *player_data;
static long tick;
static boolean enabled=TRUE, director, profile=TRUE, verified=TRUE;
static boolean medical_setting, medical_support=TRUE, medical_object_sync=TRUE, wall;
static unsigned int epoch=1;
static int native_kills;
void platform_log(char const *format, ...) { (void)format; }
static byte remote_account[16] = {1};
static byte host_account[16] = {2};
static boolean delta_session, online=TRUE;
static unsigned long guest_address=0x7f000002UL;
static unsigned long network_game_server_machine_address(long machine)
{ CHECK(machine==1,"wrong LAN peer"); return guest_address; }
static int log_address_local(byte const *address,int size)
{ CHECK(size==4,"unexpected IP size"); return address[0]==127||address[0]==100; }
static int local_notices, remote_notices, respawns;
static char local_notice_history[4][160];
static char last_remote_notice[160],remote_notice_history[4][160];

static boolean config_boolean(char const *name)
{ CHECK(strcmp(name,"debug.network_test"),"network-test string queried as boolean"); return !strcmp(name,"game.extraction") ? enabled : !strcmp(name,"game.revive") ? medical_setting :
  !strcmp(name,"game.shared_gear") ? shared_cache : !strcmp(name,"network.online") ? online : director; }
static long config_integer(char const *name) { return !strcmp(name,"game.revive_seconds") ? 5 : 30; }
static char const *config_string(char const *name) { CHECK(!strcmp(name,"debug.network_test"),"unknown string setting"); return ""; }
static boolean network_coop_active(void) { return TRUE; }
static struct { boolean enabled, gear, victory, resupply; short phase,lives,waves_per_round,rounds_per_set; long wave,wave_limit,deadline,wipe_deadline;char outcome[128];
 long respawn_players[HALO_PORT_MAXIMUM_NETWORK_PLAYERS]; } firefight;
#include "survival.inc"
static long game_time_get(void) { return tick; }
static struct player_datum *player_try_and_get(long handle)
{ short i; for(i=0;i<active_players;i++) if(player_handles[i]==handle) return &players[i]; return NULL; }
static struct player_datum *player_get(long h) { struct player_datum *p=player_try_and_get(h); CHECK(p,"invalid player"); return p; }
static struct update_client_queue_datum { unsigned long latched_control_flags; } input_queues[8];
static struct { boolean initialized; void *queues; } update_client_globals={TRUE,input_queues};
static void *input_queue_get(void *data,long handle)
{ short i;CHECK(data==input_queues,"wrong native queue");for(i=0;i<active_players;i++)if(player_handles[i]==handle)return &input_queues[i];return NULL; }
#define datum_try_and_get(data,index) input_queue_get(data,index)
#include "reload_queue.inc"
#undef datum_try_and_get
static void *object_try_and_get_and_verify_type(long h,long mask)
{
 short i;
 if(h==NONE) return NULL;
 for(i=0;i<2;i++) if(h==dropship_handles[i] && (mask&_object_mask_vehicle)) return &dropships[i];
 for(i=0;i<active_players;i++) if(h==unit_handles[i] && !original_deleted[i] && (mask&_object_mask_biped)) return &units[i];
 for(i=0;i<4;i++) if(model_handles[i]!=NONE && h==model_handles[i] && (mask&_object_mask_biped)) return &model_bodies[i];
 for(i=0;i<NUMBEROF(controls);i++) if(h==control_handles[i] && (mask&_object_mask_control)) return &controls[i];
 for(i=0;i<weapon_count;i++) if(h==weapons[i].handle && (mask&_object_mask_weapon)) return &weapons[i].datum;
 return NULL;
}
static struct unit_datum *unit_get(long h) { void *p=object_try_and_get_and_verify_type(h,_object_mask_biped|_object_mask_vehicle); CHECK(p,"invalid unit"); return p; }
static struct weapon_datum *weapon_try_and_get(long h) { return object_try_and_get_and_verify_type(h,_object_mask_weapon); }
static struct weapon_datum *weapon_get(long h) { struct weapon_datum *p=weapon_try_and_get(h); CHECK(p,"invalid weapon"); return p; }
static boolean cinematic_in_progress(void) { return native_cinematic; }
static boolean recorded_animation_has_thread(long vehicle_index) { return vehicle_index==recorded_aircraft; }
boolean vehicle_is_human_plane(long vehicle_index) { return vehicle_index==human_plane_aircraft; }
boolean vehicle_is_flipped(long vehicle_index) { return unit_get(vehicle_index)->object.up.k<.2f; }
static boolean unit_controllable(long h) { return !(unit_get(h)->object.damage_flags & 1); }
static boolean unit_is_busy(long h) { return FALSE; }
static void object_deplete_shield(long h) { unit_get(h)->object.shield_vitality=0.f; }
static void unit_kill(long h) { native_kills++; unit_get(h)->object.damage_flags |= FLAG(_object_die_act_of_god_bit); }
static unsigned int network_distributed_epoch(void) { return epoch; }
static boolean delta_peer_game_room_has(int capability) { return capability==_delta_capability_object_sync ? medical_object_sync : medical_support; }
static boolean game_team_is_enemy(short a,short b) { return a!=b; }
static boolean collision_test_vector(unsigned long flags,real_point3d const *from,real_vector3d const *way,long ignore,struct collision_result *result)
{ result->object_index=NONE; return wall; }
static boolean weapon_is_flag(long h)
{ short i; for(i=0;i<weapon_count;i++) if(weapons[i].handle==h) return weapons[i].flag; return FALSE; }
static char const *tag_get_name(long tag) { return tag==90 ? "vehicles\\pelican" : tag==99 ? "devices\\terminal" : tag==4 ? "characters\\human" : tag==5 ? "characters\\covenant" : tag==1 ? "weapons\\rifle\\rifle" : "weapons\\pistol\\pistol"; }
static long tag_loaded(long group,char const *path)
{ long tag=group==CONTROL_DEFINITION_TAG ? (!strcmp(path,tag_get_name(99))?99:NONE) :
  group==BIPED_DEFINITION_TAG ? (!strcmp(path,tag_get_name(4))?4:!strcmp(path,tag_get_name(5))?5:NONE) :
  !strcmp(path,tag_get_name(1)) ? 1 : !strcmp(path,tag_get_name(2)) ? 2 : NONE;
 if(group==VEHICLE_DEFINITION_TAG)
  tag=!strcmp(path,"vehicles\\pelican")?90:supply_fixture&&!strcmp(path,"vehicles\\warthog\\mp_warthog")?92:NONE;
 return tag==missing_tag ? NONE : tag; }
static struct weapon_definition *weapon_definition_get(long tag) { return &weapon_tag; }
static struct game_globals *scenario_get_game_globals(void) { return &globals; }
static void object_placement_data_new(struct object_placement_data *p,long tag,long owner) { memset(p,0,sizeof(*p)); p->definition_index=tag; }
static long object_new(struct object_placement_data const *p)
{
 short i;
 if(p->definition_index==4 || p->definition_index==5) {
  short j;struct unit_datum *u;
  if(fail_body_create && !--fail_body_create)return NONE;
  for(i=0;i<4;i++)if(model_handles[i]==NONE)break;
  CHECK(i<4,"body pool full");u=&model_bodies[i];memset(u,0,sizeof(*u));
  model_handles[i]=0x50060+(++body_creations)*0x10000+i;
  u->definition_index=p->definition_index;u->object.position=p->position;u->object.bounding_sphere_center=p->position;
  u->object.forward=p->forward;u->object.up=p->up;u->object.parent_object_index=NONE;
  u->object.owner_player_index=p->owner_player_index;u->object.owner_team_index=p->owner_team_index;
  u->object.body_vitality=u->object.shield_vitality=1;
  u->unit.player_index=u->unit.actor_index=u->unit.equipment_object_index=NONE;
  u->unit.current_weapon_index=u->unit.desired_weapon_index=u->unit.parent_seat_index=NONE;
  for(j=0;j<4;j++)u->unit.weapon_object_indices[j]=NONE;
  return model_handles[i];
 }
 if(fail_allocate && !--fail_allocate) return NONE;
 i=weapon_count++; CHECK(i<96,"world full"); weapons[i].handle=0x10020+i;
 weapons[i].datum.definition_index=p->definition_index; weapons[i].datum.object.parent_object_index=NONE;weapons[i].datum.object.type=_object_type_weapon;
 weapons[i].datum.object.position=p->position; return weapons[i].handle;
}
static void object_delete(long h)
{ short i,j;for(i=0;i<4;i++)if(model_handles[i]!=NONE&&model_handles[i]==h) {
   for(j=0;j<4;j++)CHECK(model_bodies[i].unit.weapon_object_indices[j]==NONE,"body deletion erased an original weapon");model_handles[i]=NONE;return;
  }
 for(i=0;i<active_players;i++)if(unit_handles[i]==h) {for(j=0;j<4;j++)CHECK(units[i].unit.weapon_object_indices[j]==NONE,"old body erased gear");original_deleted[i]=TRUE;return;}
 for(i=0;i<weapon_count;i++) if(weapons[i].handle==h) { weapons[i].handle=NONE; return; } }
static boolean unit_can_use_weapon(long u,long w)
{ return weapon_get(w)->definition_index!=unusable_tag && !(unit_get(u)->definition_index==5 && weapon_get(w)->definition_index==incompatible_body_weapon); }
static boolean unit_drop_weapon(long u,long w)
{
 short i; struct unit_datum *unit=unit_get(u); struct weapon_datum *weapon=weapon_try_and_get(w);
 if(!weapon || (weapon->object.parent_object_index!=NONE && weapon->object.parent_object_index!=u)) return FALSE;
 for(i=0;i<4;i++) if(unit->unit.weapon_object_indices[i]==w) { unit->unit.weapon_object_indices[i]=NONE; weapon->object.parent_object_index=NONE;
  weapon->item.flags=0;weapon->object.flags|=FLAG(_object_connected_to_map_bit);return TRUE; }
 return FALSE;
}
static boolean unit_add_weapon_to_inventory(long u,long w,long mode)
{
 short i; struct unit_datum *unit=unit_get(u); struct weapon_datum *weapon=weapon_get(w);
 if(fail_attach && !--fail_attach) { if(fail_refund) fail_write=TRUE; return FALSE; }
 if(!unit_can_use_weapon(u,w)) return FALSE;
 if(weapon->object.parent_object_index!=NONE) return FALSE;
 for(i=0;i<4;i++) if(unit->unit.weapon_object_indices[i]==NONE) { unit->unit.weapon_object_indices[i]=w; weapon->object.parent_object_index=u;
  weapon->item.flags=FLAG(_item_attached_to_unit_bit)|FLAG(_item_belongs_to_player_bit);
  weapon->object.owner_player_index=unit->unit.player_index;weapon->object.flags&=~FLAG(_object_connected_to_map_bit);
  if(fail_confirm)fail_write=TRUE;if(publish_confirm)publish_failure=TRUE;return TRUE; }
 return FALSE;
}
static void unit_delete_all_weapons(long u)
{short i;struct unit_datum *unit=unit_get(u);for(i=0;i<4;i++)if(unit->unit.weapon_object_indices[i]!=NONE) {
 long w=unit->unit.weapon_object_indices[i];CHECK(unit_drop_weapon(u,w),"default weapon drop failed");object_delete(w);}}
static void item_in_unit_inventory(long w,long u)
{struct weapon_datum *item=weapon_get(w);item->object.owner_player_index=unit_get(u)->unit.player_index;
 item->item.flags=FLAG(_item_attached_to_unit_bit)|(unit_get(u)->unit.player_index!=NONE?FLAG(_item_belongs_to_player_bit):0);}
static real_rgb_color *game_engine_player_get_change_color(real_rgb_color *color,long player)
{*color=player==player_handles[0]?(real_rgb_color){.8f,.2f,.1f}:(real_rgb_color){.1f,.6f,.9f};return color;}
static void placement_data_set_change_color(struct object_placement_data *placement,real_rgb_color const *color)
{(void)placement;(void)color;}
static boolean game_engine_has_teams(void) {return FALSE;}
static void infection_reconcile_player(long player) {(void)player;}
static void unit_set_actively_controlled(long unit,boolean enabled) {(void)enabled;unit_get(unit);}
static void player_control_new_unit(short local,long unit) {(void)local;(void)unit;}
static void observer_obsolete_position(short local) {(void)local;}
static long local_player_get_player_index(short local);
static long player_control_get_unit_index(short local) {return player_get(local_player_get_player_index(local))->unit_index;}
#define datum_try_and_get(data,index) player_try_and_get(index)
#include "body_binding.inc"
#undef datum_try_and_get
static short local_views=1;
static short local_player_get_next(short index) { return index+1<local_views ? index+1 : NONE; }
static short native_hud_notices;
static boolean notice_chat_visible=TRUE;
static boolean network_chat_notice_visible(void){return notice_chat_visible;}
static void hud_print_message(short local,wchar_t const *text) {
 native_hud_notices++;
 short i;CHECK(local>=0&&local<local_views,"wrong local notice");CHECK(wcslen(text)<63,"native HUD record truncated a notice");
 for(i=0;text[i];i++)local_notice_history[local_notices%4][i]=(char)text[i];
 local_notice_history[local_notices%4][i]=0;local_notices++;
}
short distributed_client_machines(long *machines,short max) { machines[0]=1; return 1; }
/* Native distributed_host_tick maps remote clients only, never the host. */
long distributed_player_machine(short slot) { CHECK(slot>=0 && slot<active_players,"unsalted absolute player lookup"); return players[slot].local_player_index==NONE ? 1 : NONE; }
void distributed_send_notice_to_machine(long machine,char const *text) {
 if(machine==NONE) {
  CHECK(strlen(text)<160,"host notice exceeds existing packet");
  snprintf(local_notice_history[local_notices++%4],sizeof(local_notice_history[0]),"%s",text);return;
 }
 CHECK(machine==1,"wrong remote notice");
 CHECK(strlen(text)<160,"client notice exceeds existing packet");
 snprintf(remote_notice_history[remote_notices%4],sizeof(remote_notice_history[0]),"%s",text);
 remote_notices++;snprintf(last_remote_notice,sizeof(last_remote_notice),"%s",text);
}
static long player_ui_get_active_player_profile_index(short local) { return profile ? 0 : NONE; }
static boolean player_ui_get_path_to_local_player_profile_directory(short local,char *path)
{ strcpy(path,local==1 ? "owned/second-profile" : "owned/profile"); return TRUE; }
static boolean delta_peer_game_player_identity(int machine,int controller,struct delta_peer_identity *id)
{ CHECK((machine==1 && controller==2)||(delta_session && machine==players[0].network_player_data.machine_index && controller==players[0].network_player_data.controller_index),"wrong authenticated controller"); memcpy(id->account,machine==1?remote_account:host_account,16); id->bound=verified; return TRUE; }
static boolean delta_peer_game_on_delta(void) { return delta_session; }
#include "vehicle_landing_types.inc"
static real magnitude_squared3d(real_vector3d const *v) { return v->i*v->i+v->j*v->j+v->k*v->k; }
#define vehicle_datum unit_datum
#include "vehicle_landing.inc"
#undef vehicle_datum
static long object_index_from_name_index(short index) { return index>=9 && index<11 ? control_handles[index-4] : index>=5 && index<7 ? control_handles[index-2] : index>=3 && index<5 ? dropship_handles[index-3] : index>=0 && index<3 ? control_handles[index] : NONE; }
static struct control_datum *control_try_and_get(long h) { return object_try_and_get_and_verify_type(h,_object_mask_control); }
static struct control_definition *control_definition_get(long h) { return &control_tag; }
static struct control_datum *control_get(long h) { struct control_datum *c=control_try_and_get(h);CHECK(c,"invalid control");return c; }
static struct device_datum *device_get(long h) { return control_get(h); }
static boolean device_group_set_desired_value(short index,real value)
{
 CHECK((index>=0&&index<3)||index==6||index==7||index==10,"invalid position group");
 if((device_groups[index].flags&FLAG(_device_group_can_change_only_once_bit))&&
    (device_groups[index].flags&FLAG(_device_group_changed_once_bit)))return FALSE;
 device_groups[index].actual_value=value;device_groups[index].flags|=FLAG(_device_group_changed_once_bit);control_updates[index==10?5:index<3?index:index-3]++;return TRUE;
}
static void device_effect_new(long control,long effect) { for(short i=0;i<NUMBEROF(controls);i++)if(control_handles[i]==control){control_effects[i]=(int)effect;return;}CHECK(FALSE,"invalid effect owner"); }
static void __attribute__((noreturn)) display_assert(void *unused,char const *path,int line,boolean fatal) { (void)unused;(void)path;(void)line;(void)fatal;abort(); }
static void __attribute__((noreturn)) system_exit(long code) { (void)code;abort(); }
boolean device_can_change_position(long control_index);
boolean device_can_change_position_via_binding(long control_index);
static boolean scenario_trigger_volume_test_point(short zone,real_point3d const *p)
{
 if(zone==2)return p->x>10.f&&p->x<25.f;
 if(zone==3)return p->x>25.f;
 if(zone==4)return p->x>6.f&&p->x<9.f;
 if(zone==5)return p->z>0.f;
 if(zone==6)return p->z<0.f||overlap_hub_starts;
 return zone==0 ? p->x>10.f : p->x<5.f;
}
static boolean scenario_trigger_volume_test_object(short zone,long h) { return scenario_trigger_volume_test_point(zone,&unit_get(h)->object.position); }
static boolean players_are_all_dead(void) { return (units[0].object.damage_flags&1) && (units[1].object.damage_flags&1); }
static void players_respawn_at_start(void) { respawns++; }
static void data_iterator_new(struct data_iterator *i,void *data) { i->next=0; }
static void *data_iterator_next(struct data_iterator *i) { if(i->next>=active_players) return NULL; i->datum_index=player_handles[i->next]; return &players[i->next++]; }
static void firefight_notice(char const *text);
#include "survival_lives.inc"

#include "equipment_flags.inc"
enum {_object_change_color_a=0, NUMBER_OF_OBJECT_CHANGE_COLORS=4};
struct object_change_color_definition {short scaled_by, darken_by;struct tag_block permutations;};
struct object_definition {struct {struct tag_block change_colors;} object;};
static struct object_change_color_definition armor_channels[2]={{0,0,{1,NULL}},{0,0,{1,NULL}}};
static struct object_definition armor_model={{{2,armor_channels}}};
static struct object_definition *object_definition_get(long definition){return &armor_model;}
static struct object_datum *object_get(long index);
#include "body_armor_color.inc"
struct structure_bsp;
static short object_get_regional_bsp(long object);
static struct structure_bsp const *scenario_structure_bsp_try_and_get(short bsp);
static short global_structure_bsp_index_get(void) {return 0;}
static long object_new_in_bsp(struct object_placement_data *placement,short bsp,struct structure_bsp const *structure);
static void object_activate(long object);
#include "equipment.inc"
/* Native object-list adapters; list allocation/provenance itself is exercised
 * with the real pool code in coop_gate and script_stale_objects. */
static boolean authored_player_actions=TRUE,list_used[8],list_players[8];
static short list_sizes[8],list_failure_at;
static long list_units[8][6];
static boolean list_allocation_failure;
static boolean coop_scripts_native_player_actions(void){return authored_player_actions;}
static long object_list_new(void){if(list_allocation_failure)return NONE;for(short i=0;i<8;i++)if(!list_used[i]){list_used[i]=TRUE;list_sizes[i]=0;list_players[i]=FALSE;return i;}return NONE;}
static boolean object_list_add(long l,long u){if(l==NONE||list_sizes[l]==6||list_sizes[l]+1==list_failure_at)return FALSE;list_units[l][list_sizes[l]++]=u;return TRUE;}
static void object_list_mark_players(long l){if(l!=NONE)list_players[l]=TRUE;}
static void object_list_delete(long l){if(l!=NONE)list_used[l]=FALSE;}
static long object_list_get_first(long l,long *r){*r=0;return list_sizes[l]?list_units[l][0]:NONE;}
static long object_list_get_next(long l,long *r){return ++*r<list_sizes[l]?list_units[l][*r]:NONE;}
struct tag_data {long size;void *address;};
#include "notice_hud_types.inc"
static wchar_t authored_notice[256]=L"Squad 01: recover technology.";
static struct hud_state_message_element notice_element={_hud_message_type_text,29};
static struct hud_state_message_definition notice_message={.element_count=1};
static struct hud_message_text_definition notice_text;
#define HUD_MESSAGE_TEXT_DEFINITION_GET(index) (&notice_text)
static void *tag_data_get_pointer(struct tag_data *d,long offset,long size){return (byte *)d->address+offset;}
#define SOUND_DEFINITION_TAG 0x736e6421UL
static int private_radio_calls,private_radio_played,private_radio_remote;
static boolean radio_queue_full;
static boolean distributed_tag_of_group(long tag,unsigned long group){return group==SOUND_DEFINITION_TAG&&tag==91;}
static boolean network_coop_private_sound(long machine,long sound){CHECK(machine==1&&sound==91,"wrong private radio");if(radio_queue_full)return FALSE;private_radio_remote++;return TRUE;}
static void scripted_sound_new_private(long sound,boolean play){CHECK(sound==91,"wrong native radio definition");private_radio_calls++;private_radio_played+=play;}
#include "notice_hud.inc"
#include "native_unit_state.inc"
#include "native_seat_busy.inc"
static char const *coop_enemies_authored_round(void) { return NULL; }
static short scenario_object_name_index_from_string(struct scenario *map, char const *name)
{
 short index;
 struct scenario_object_name const *entries=map->object_names.address;
 for(index=0;index<map->object_names.count;index++)
  if(!strcmp(entries[index].name,name))return index;
 return NONE;
}
enum {MAXIMUM_STRUCTURE_BSPS_PER_SCENARIO = 16};
struct collision_bsp {short dummy;};
struct collision_bsp_test_vector_result {real t;};
struct structure_bsp {short bsp;struct tag_block collision_bsp;};
static struct structure_bsp fixture_hub_geometry={.bsp=10};
static struct collision_bsp supply_floor;
static struct structure_bsp const supply_geometry={.bsp=0,.collision_bsp={1,&supply_floor}};
static boolean collision_bsp_test_vector(unsigned long flags,struct collision_bsp const *bsp,
 short breakable_count,byte const *breakable_flags,real_point3d const *point,real_vector3d const *direction,
 real limit,struct collision_bsp_test_vector_result *result)
{
 (void)flags;(void)breakable_count;(void)breakable_flags;(void)point;(void)direction;(void)limit;
 if(bsp!=&supply_floor)return FALSE;
 /* The original 0.125 cast from z=5.1 along -24 hits the pad at 2.1. */
 result->t=(2.1f-point->z)/direction->k;return TRUE;
}
static boolean body_region_loaded;
static unsigned long players_occupied_regional_bsps(void) {return body_region_loaded?FLAG(10):0;}
static short body_created_bsp=NONE, weapon_created_bsp=NONE;
static long activated_body=NONE;
static struct structure_bsp const *scenario_structure_bsp_try_and_get(short bsp)
{
 if(supply_fixture&&bsp==supply_geometry.bsp)return &supply_geometry;
 return body_region_loaded&&bsp==fixture_hub_geometry.bsp?&fixture_hub_geometry:NULL;
}
static long object_new_in_bsp(struct object_placement_data *placement,short bsp,struct structure_bsp const *structure)
{
 CHECK(structure ? bsp==structure->bsp : bsp==NONE,"object placement got the wrong region geometry");
 if(placement->definition_index==4||placement->definition_index==5)body_created_bsp=bsp;
 else weapon_created_bsp=bsp;
 return object_new(placement);
}
static void object_activate(long object){activated_body=object;}
static struct structure_bsp const *scenario_structure_bsp_preview(short bsp, boolean prefetch)
{return prefetch&&bsp==fixture_hub_geometry.bsp?&fixture_hub_geometry:NULL;}
static boolean scenario_structure_bsp_contains_placement(struct structure_bsp const *bsp,real_point3d const *position)
{return bsp->bsp==10&&position->z==-3.f;}
typedef struct {real yaw,pitch;} real_euler_angles2d;
#define TAG_STRING_LENGTH 32
#include "cutscene_flag.inc"
static short hud_ground_flag=NONE;
static short find_nav_point(char const *name){return strcmp(name,"default") ? NONE : 0;}
static real distance3d(real_point3d const *left,real_point3d const *right)
{
 real x=left->x-right->x,y=left->y-right->y,z=left->z-right->z;
 return sqrtf(x*x+y*y+z*z);
}
static void hud_unit_activate_nav_point_with_flag(short style,long unit,short flag,real offset)
{
 CHECK(style==0&&unit==unit_handles[0]&&hud_ground_flag==NONE,"wrong viewer, style or uncleared previous guide");
 hud_ground_flag=flag;
}
static void hud_unit_deactivate_nav_point_with_flag(long unit,short flag)
{
 CHECK(unit==unit_handles[0]&&flag==hud_ground_flag,"cleared the wrong ground guide");
 hud_ground_flag=NONE;
}
static long hud_terminal_object[2]={NONE,NONE};
static void hud_unit_activate_nav_point_with_object(short style,long unit,long object,real offset)
{
 CHECK(style==0&&(unit==unit_handles[0]||unit==unit_handles[1])&&hud_terminal_object[unit==unit_handles[1]]==NONE,
       "wrong object guide viewer, style or uncleared marker");
 hud_terminal_object[unit==unit_handles[1]]=object;
}
static void hud_unit_deactivate_nav_point_with_object(long unit,long object)
{
 CHECK((unit==unit_handles[0]||unit==unit_handles[1])&&object==hud_terminal_object[unit==unit_handles[1]],"cleared the wrong object guide");
 hud_terminal_object[unit==unit_handles[1]]=NONE;
}
static boolean game_engine_extraction_pools_valid(void) {return TRUE;}
static boolean extraction_pools_enabled;
static boolean game_engine_extraction_pools_enabled(void) {return extraction_pools_enabled;}
static short extraction_pool_rolls;
static void game_engine_begin_extraction_pool_run(void) {extraction_pool_rolls++;}
static boolean use_pool_fixture;
static unsigned long blocked_pool_bsps;
static short game_engine_extraction_pool_start(short region,short choice) {return use_pool_fixture ? 2 * region + choice : NONE;}
static short random_range(short lo,short hi) {return lo;}
static boolean players_extraction_deployment_clear(long player,struct player_starting_location const *start,short bsp)
{return use_pool_fixture && !TEST_FLAG(blocked_pool_bsps, bsp);}
static real_vector3d const pool_up={0,0,1};
static real_vector3d const *global_up3d=&pool_up;
static void vector3d_from_angle(real_vector3d *direction,real angle) {direction->i=1;direction->j=direction->k=0;}
struct scenario_structure_bsp_reference {short bsp;};
static unsigned long fixture_simulation_holds;
static boolean fixture_hold_refused;
static short fixture_pose_bsp=NONE;
static int rollback_requests;
static boolean rollback_fixture, rollback_unloaded;
static int rollback_commits;
static void mcc_cache_bsp_set_in_use(struct scenario_structure_bsp_reference const *reference,boolean in_use)
{
 CHECK(in_use&&reference->bsp==10,"deployment touched another BSP hold");
 if(!fixture_hold_refused) {
  fixture_simulation_holds |= FLAG(reference->bsp);
  body_region_loaded=TRUE;
 }
}
static boolean object_set_physics_pose(long object,short bsp,real_point3d const *point,real_vector3d const *forward,real_vector3d const *up)
{
 if(!use_pool_fixture)return FALSE;
 if(rollback_fixture){
  CHECK(object==unit_handles[0],"moved replacement body");
  if(rollback_unloaded){
   if(bsp==0){fail_write=TRUE;body_region_loaded=FALSE;fixture_hold_refused=TRUE;}
   else {CHECK(bsp==10&&body_region_loaded,"restore entered an unloaded region");rollback_requests++;}
   fixture_pose_bsp=bsp;
   return TRUE;
  }
  if(bsp==0){rollback_requests++;if(rollback_requests<3)return FALSE;}
  else {CHECK(bsp==10,"wrong region");fail_write=TRUE;}
  fixture_pose_bsp=bsp;
  return TRUE;
 }
 CHECK(object==unit_handles[0]&&point->x==25.f&&up->k==1.f,"wrong deployment body or pose");
 CHECK(bsp==0||scenario_structure_bsp_try_and_get(bsp),"pose changed before destination activation");
 fixture_pose_bsp=bsp;
 return TRUE;
}
#include "regional_deployment.inc"
static word populated_bsp_flags;
static struct { boolean suppress_bsp_object_creation; } reconnect_cinematic, *cinematic_globals = &reconnect_cinematic;
static unsigned long rebound_roots;
static int placement_calls;
static struct structure_bsp const *global_structure_bsp_get(void) {return &fixture_hub_geometry;}
static void object_types_place_objects(boolean reconnect)
{
 CHECK(reconnect,"foreground did not request reconnect placement");
 placement_calls++;
 populated_bsp_flags |= FLAG(global_structure_bsp_index_get());
}
static void rebound_root(short bsp,struct structure_bsp const *structure,unsigned long root_mask)
{
 CHECK(bsp==global_structure_bsp_index_get()&&structure==global_structure_bsp_get(),"reconnected a root in foreign geometry");
 CHECK(!(rebound_roots&root_mask),"reconnected an already populated root");
 rebound_roots |= root_mask;
}
static void object_types_connect_regional_controls(short bsp,struct structure_bsp const *structure)
{rebound_root(bsp,structure,FLAG(0));}
static void object_types_connect_regional_vehicles(short bsp,struct structure_bsp const *structure)
{rebound_root(bsp,structure,FLAG(1));}
static void object_types_connect_regional_items(short bsp,struct structure_bsp const *structure)
{rebound_root(bsp,structure,FLAG(2));}
#include "regional_root_reconnect.inc"
static void players_extraction_deployment_commit(long player,real_vector3d const *forward) {rollback_commits++;}
void control_apply_touch_effect(long control_index);
#include "overshield_charge.inc"
#include "encounter_binding.inc"
struct encounter_definition {char name[TAG_STRING_LENGTH+1]; unsigned long flags; short runtime_structure_bsp_reference_index; short team_index; struct tag_block squads;};
struct actor_datum {struct {long encounter_index;} meta;};
static struct actor_datum *actor_try_and_get(long index) {return NULL;}
static struct unit_datum *unit_try_and_get(long index);
#define object_try_and_get(index) object_try_and_get_and_verify_type((index), _object_mask_unit|_object_mask_weapon|_object_mask_control)
static short rival_team[2]={NONE,NONE}, rival_team_at_place[2]={NONE,NONE};
static struct {long maximum_count,actual_count;} encounter_object_headers={.maximum_count=128};
#define object_header_data (&encounter_object_headers)
enum {GARBAGE_LIMIT_FREE_OBJECTS_TRIGGER=6};
static short rival_alive[2], rival_placed[2], rival_erased[2];
static short ai_scripting_living_count(long row) {CHECK(row>=0&&row<2,"unrelated encounter checked");return rival_alive[row];}
static void ai_scripting_place(long row) {CHECK(row>=0&&row<2,"unrelated encounter placed");rival_team_at_place[row]=rival_team[row];rival_placed[row]++;rival_alive[row]=2;}
static void ai_scripting_set_team(long row,short team) {CHECK(row>=0&&row<2,"unrelated encounter retagged");rival_team[row]=team;}
static void ai_erase(long row,long platoon,long squad,boolean immediate)
{
 CHECK(row>=0&&row<2&&platoon==NONE&&squad==NONE&&immediate,"unsafe takeover erase");
 rival_erased[row]++;rival_alive[row]=0;
}
boolean ui_widget_request_extraction_terminal(long player, long unit, long control, boolean store)
{
 if(control!=NONE)return FALSE;
 field_panel_requests++;
 return TRUE;
}
boolean player_activate_extraction_powerup(long player_index, boolean camouflage);
#include "extraction.inc"
boolean player_activate_extraction_powerup(long player_index, boolean camouflage)
{
 return camouflage ? extraction_camouflage_use(player_index,TRUE) : extraction_overshield_activate(player_index);
}

#define vehicle_datum unit_datum
#include "vehicle_brake.inc"
#undef vehicle_datum
static struct object_datum *object_get(long index) {struct object_datum *o=object_try_and_get_and_verify_type(index,_object_mask_unit|_object_mask_weapon|_object_mask_control);CHECK(o,"invalid object");return o;}
static struct unit_datum *unit_try_and_get(long index) {return object_try_and_get_and_verify_type(index,_object_mask_unit);}
static void error(short priority,char const *text,...) {CHECK(FALSE,"native starting equipment failed");}
static void mcc_player_profile_grenades(long unit,struct scenario_starting_profile *profile,boolean reset) {}
#include "spawn_equipment_types.inc"
#include "spawn_equipment.inc"
#include "native_seat_animation_types.inc"
#define csstrncpy strncpy
#define csstrcat strcat
typedef struct {real_point3d position;} real_matrix4x3;
struct object_marker {real_matrix4x3 matrix;};
struct model_node {real_point3d default_translation;};
struct model {struct tag_block nodes;};
struct animation {short frame_count;};
struct animation_graph_animation_index {short animation_index;};
struct animation_graph_unit_seat {char label[32];struct tag_block animations;};
struct animation_graph {struct tag_block unit_seats,animations;};
static struct unit_seat native_seat;
static struct animation_graph_unit_seat native_animation_seat;
static struct animation_graph_animation_index native_animation_indices[12];
static struct animation native_animations[2];
static struct animation_graph native_animation_graph;
static struct model_node native_root_node={{0,0,.15f}};
static struct model native_model={{1,&native_root_node}};
static short observed_root_frame=NONE;
static boolean native_seat_marker=TRUE;
static struct model *model_definition_get(long index) {(void)index;return &native_model;}
static struct animation_graph *animation_graph_definition_get(long index) {(void)index;return &native_animation_graph;}
static struct animation_graph_animation_index *animation_graph_animation_index_get(struct tag_block *block) {return block->address;}
static long object_get_marker_by_name(long index,char const *name,struct object_marker *marker,short count)
{(void)index;(void)name;(void)count;marker->matrix.position=(real_point3d){10,20,30};return native_seat_marker?1:0;}
static void animation_get_root_matrix(struct model *model,struct animation *animation,short frame,real_matrix4x3 *root)
{(void)model;CHECK(frame>=0&&frame<animation->frame_count,"root frame outside native clip");observed_root_frame=frame;root->position=(real_point3d){(real)frame,0,0};}
static void matrix4x3_multiply(real_matrix4x3 const *a,real_matrix4x3 const *b,real_matrix4x3 *out)
{out->position=(real_point3d){a->position.x+b->position.x,a->position.y+b->position.y,a->position.z+b->position.z};}
static boolean exit_unarmed_supported=TRUE,exit_stand_supported=TRUE,exit_ground_pose;
static short exit_pose_fallbacks,exit_pose_queries,exit_ready_calls;
static short unit_weapon_next_index(long u,short current,short delta){for(short i=0;i<4;i++)if(unit_get(u)->unit.weapon_object_indices[i]!=NONE)return i;return NONE;}
static void unit_ready_desired_weapon(long u,boolean immediate){CHECK(immediate,"seat weapon not readied immediately");unit_get(u)->unit.current_weapon_index=unit_get(u)->unit.desired_weapon_index;exit_ready_calls++;}
static long unit_get_current_weapon_index(long u){short i=unit_get(u)->unit.current_weapon_index;return i==NONE?NONE:unit_get(u)->unit.weapon_object_indices[i];}
static boolean unit_set_or_test_seat_and_weapon_label(long u,char const *seat,char const *weapon,boolean change){
 CHECK(!strcmp(seat,"stand"),"exit selected a vehicle/foreign animation seat");
 if(weapon){CHECK(!strcmp(weapon,"unarmed")&&!change,"exit mutated a supported unarmed binding");exit_pose_queries++;return exit_unarmed_supported;}
 CHECK(change,"exit fallback was not applied");exit_pose_fallbacks++;exit_ground_pose=exit_stand_supported;return exit_stand_supported;
}
static void unit_exit_seat_end(long u){unit_get(u)->object.parent_object_index=NONE;}
static void unit_open(long u){}
static short animation_choose_random_permutation(long graph,short index){return index;}
static void unit_set_animation(long u,long graph,short index){CHECK(index==1,"wrong native exit animation");}
static void object_set_visibility(long u,boolean visible){}
static void ai_handle_exit_vehicle(long u,long parent){}
static long parked_region_vehicle = NONE;
#define vehicle_hijack_enemies_aboard_allowed(u,v,s) FALSE
static boolean network_game_port_enemy_vehicle_entry(void) { return FALSE; }
static boolean game_engine_object_parked_for_unit(long index,short type,long unit)
{(void)unit;return index==parked_region_vehicle&&type==_object_type_vehicle;}
static void matrix4x3_transform_point(real_matrix4x3 const *matrix,real_point3d const *point,real_point3d *out)
{*out=(real_point3d){matrix->position.x+point->x,matrix->position.y+point->y,matrix->position.z+point->z};}
static void object_get_origin(long unit,real_point3d *origin) {*origin=unit_get(unit)->object.position;}
static void biped_get_physics_pill(long unit, real_point3d *base, real *height, real *width)
{object_get_origin(unit,base);base->z+=.25f;*height=.5f;*width=.25f;}
static boolean biped_fix_position(long unit,long ship,real_point3d const *position,real_point3d *out,real radius,
 boolean below,boolean dont_teleport,boolean scale)
{CHECK(dont_teleport && out,"hover clearance must supply a probe result without moving the passenger");
 CHECK(position->x==13.f && fabsf(position->z-30.1f)<.001f,"hover clearance did not use the native clip and biped capsule base");
 return !wall;}
enum { _biped_spherical_bit, _biped_pill_centered_at_origin_bit };
struct biped_definition { struct {unsigned long flags; real collision_radius, collision_height_standing;} biped; };
static struct biped_definition fixture_elite = {{0, .35f, 1.4f}};
static struct biped_definition *biped_definition_get(long tag)
{CHECK(tag==5,"clearance used a different faction body");return &fixture_elite;}
#ifndef MAX
#define MAX(a,b) ((a)>(b)?(a):(b))
#endif

static short fixture_unit_bsp = NONE, fixture_control_bsp = NONE, fixture_aircraft_bsp = NONE;
static short object_get_regional_bsp(long object)
{
 if(fixture_aircraft_bsp!=NONE&&(object==dropship_handles[0]||object==dropship_handles[1]))return fixture_aircraft_bsp;
 for(short i=0;i<NUMBEROF(control_handles);i++)
  if(control_handles[i]!=NONE&&control_handles[i]==object)return fixture_control_bsp;
 return fixture_unit_bsp;
}
#include "spawn_clearance.inc"
#include "native_seats.inc"
#include "controls.inc"

static struct hud_waypoint_arrow medical_arrows[2]={{"default"},{"target_blue"}};
static struct medical_hud_fixture {struct {struct tag_block arrows;struct {long index;} arrow_bitmap;} waypoint;} medical_hud={{{2,medical_arrows},{1}}};
static struct medical_hud_fixture *hud_globals=&medical_hud;
static long drawn_units[4];static real_point3d drawn_positions[4];static short drawn_styles[4],drawn_screens[4];
static short medical_draws,medical_traces;
static long local_player_get_player_index(short local) {return local>=0&&local<2 ? player_handles[local] : NONE;}
static void object_get_bounding_sphere(long u,real_point3d *p,real *r) {*p=unit_get(u)->object.bounding_sphere_center;*r=.5f;}
static void render_interpolation_object_point(long u,real_point3d *p) {(void)u;p->x+=.1f;}
static void unit_get_head_position(long u,real_point3d *p) {*p=unit_get(u)->object.bounding_sphere_center;p->z+=.6f;}
static short hud_get_nav_point_render_type(short local,real_point3d const *head,real_point3d const *p,long u)
{(void)local;(void)head;(void)p;CHECK(medical_traces<4,"unbounded medical line-of-sight tests");drawn_units[medical_traces++]=u;return wall ? 2 : 0;}
static void custom_render_nav_point(short local,real_point3d const *p,short style,short screen)
{(void)local;CHECK(medical_draws<4,"medical draw budget exceeded");drawn_positions[medical_draws]=*p;drawn_styles[medical_draws]=style;drawn_screens[medical_draws++]=screen;}
#include "medical_hud.inc"
static short medical_markers(short local) {medical_draws=medical_traces=0;hud_render_medical_nav_points(local);CHECK(medical_draws==medical_traces,"marker did not use native line-of-sight/draw path");return medical_draws;}

#include "survival_notices.inc"
#include "firefight_objectives.inc"
static int lobby_transitions;
static void main_won_map(void) {lobby_transitions++;}
#include "survival_lobby.inc"
#include "resupply.inc"
#include "evacuation.inc"
static void advance(short count) { while(count--) { tick++; extraction_update();firefight_try_evacuation(tick); } }
static void touch(short control,short player) { control_touched(control_handles[control],players[player].unit_index); }
static struct extraction_run *run(short player) { return &extraction_runs[player]; }
static long pickup(short player,long tag)
{
 struct object_placement_data p; struct weapon_datum *weapon; long h;
 object_placement_data_new(&p,tag,NONE); h=object_new(&p); CHECK(h!=NONE,"pickup allocation failed");
 weapon=weapon_get(h); weapon->weapon.age=.25f; weapon->weapon.magazines[0].rounds_loaded=7;
 weapon->weapon.magazines[0].rounds_total=63;
 CHECK(unit_add_weapon_to_inventory(players[player].unit_index,h,0),"pickup failed"); return h;
}
static void escape(short player)
{
 unit_get(players[player].unit_index)->object.position.x=20.f; touch(1,player); advance(300);
 CHECK(run(player)->phase==_extraction_ready,"signal not ready");
 advance(900); CHECK(run(player)->phase==_extraction_ready,"mandatory raid timer expired");
 unit_get(players[player].unit_index)->object.position.x=0.f; advance(1);
 CHECK(run(player)->phase==_extraction_returned,"escape did not settle");
}
static void initialize(void)
{
 short i,j; connection=_game_connection_network_server;firefight.wave_limit=3;
 for(i=0;i<4;i++)model_handles[i]=NONE;
 device_group_table.data=(byte *)device_groups;device_group_table.size=sizeof(device_groups[0]);device_group_table.maximum_count=NUMBEROF(device_groups);
 for(i=0;i<2;i++) {
  players[i].unit_index=unit_handles[i]; players[i].local_player_index=i ? NONE : 0;
  units[i].definition_index=4;units[i].unit.equipment_object_index=NONE;
  units[i].object.forward.i=1;units[i].object.up.k=1;
  players[i].network_player_data.controller_index=i ? 2 : 0; units[i].unit.player_index=player_handles[i];
  units[i].object.body_vitality=units[i].object.shield_vitality=1.f;
  units[i].object.parent_object_index=NONE;
  units[i].unit.actor_index=NONE;
  units[i].unit.current_weapon_index=0; units[i].unit.grenade_counts[0]=1;
  for(j=0;j<4;j++) units[i].unit.weapon_object_indices[j]=NONE;
 }
 for(i=0;i<3;i++) {controls[i].object.name_index=i;controls[i].device.position_group_index=i;controls[i].device.power_group_index=i+3;device_groups[i+3].actual_value=1.f;}
 for(i=3;i<5;i++) {controls[i].object.name_index=i+2;controls[i].device.position_group_index=i+3;controls[i].device.power_group_index=i+5;device_groups[i+5].actual_value=1.f;}
 control_tag.control.on_effect.index=1;control_tag.control.off_effect.index=2;control_tag.control.denied_effect.index=3;
 extraction_reset(); advance(1); CHECK(extraction_owns_map(),"valid authored hub refused");
}
static void treat(short count,boolean hit_last)
{
 short i; struct player_action action;
 for(i=0;i<count;i++) {
  tick++; memset(&action,0,sizeof(action)); action.control_flags=FLAG(_unit_control_swap_weapons_bit);
  extraction_medical_control(player_handles[0],&action);
  if(hit_last && i==count-1) extraction_medical_damaged(unit_handles[0]);
  extraction_update();
 }
}
static void enable_factions(boolean ships)
{
 short i;
 extraction_reset();scenario.object_names.count=7;
 if(!ships)names[3].name[0]=names[4].name[0]=0;
 scenario.starting_profiles.count=2;scenario.starting_profiles.address=faction_profiles;
 memset(faction_profiles,0,sizeof(faction_profiles));
 for(i=0;i<2;i++) {
  strcpy(faction_profiles[i].name,i?"extraction_covenant":"extraction_unsc");
  faction_profiles[i].primary_weapon.weapon.index=i+1;
  faction_profiles[i].primary_weapon.rounds_loaded=10;faction_profiles[i].primary_weapon.rounds_total=40;
  faction_profiles[i].secondary_weapon.weapon.index=NONE;
  faction_profiles[i].grenade_counts[i]=i?2:1;
  units[i].object.owner_team_index=_game_team_player;players[i].team_index=_game_team_player;
  dropships[i].definition_index=300;dropships[i].object.body_vitality=1;
 }
}
int main(int argc,char **argv)
{
 if(argc==2&&!strcmp(argv[1],"mode-isolation")) {
  struct tag_block authored=scenario.object_names;
  scenario.object_names.count=0;
  extraction_reset();
  CHECK(!extraction_mode_selected(),"saved Extraction setting armed stock Campaign");
  CHECK(!extraction_map_can_bank(),"stock campaign suppressed remote grenade throws");
  scenario.object_names=authored;
  extraction_reset();
  CHECK(extraction_mode_selected(),"explicit authoring launch refused an authored operation");
  extraction_select_solo(FALSE);
  CHECK(!extraction_mode_selected(),"normal menu launch inherited Extraction");
  extraction_select_solo(TRUE); enabled=FALSE;
  CHECK(extraction_mode_selected(),"Extraction menu requires a global setting");
  connection=_game_connection_network_client; client=TRUE;
  CHECK(extraction_map_can_bank(),"guest missed that a grenade could be banked");
  return 0;
 }
 char const *case_name=argv[1]; long a; short before,i;
 boolean light=!strncmp(case_name,"light:",6);
 if(light)case_name+=6;
 initialize();
 if(!strncmp(case_name,"supply-release-",15)) {
  struct scenario_cutscene_flag cargo={.position={7.f,8.f,5.f}};
  struct extraction_run *buyer=run(0);
  struct extraction_supply_order *order=&extraction_supply_orders[0];
  struct gear_record funded;
  unsigned long generation;
  short before;
  boolean switched=!strcmp(case_name,"supply-release-switch-account");
  boolean unverified=!strcmp(case_name,"supply-release-proof-lost");
  boolean custom=!strcmp(case_name,"supply-release-store");
  boolean expect_delivery=custom||!strcmp(case_name,"supply-release-deployed");
  struct scenario_cutscene_flag flags[4]={0};
  struct ai_command_list_definition delivery={0};
  char const *message;

  supply_fixture=TRUE;
  delta_session=switched||unverified;
  players[0].team_index=units[0].object.owner_team_index=_game_team_player;
  scenario.cutscene_flags=(struct tag_block){1,&cargo};
  *order=(struct extraction_supply_order){.enabled=TRUE,.cargo=0,.delivered=10,.aborted=11};
  CHECK(extraction_open_gear(buyer,&players[0]),"buyer wallet did not open");
  if(custom) {
   struct extraction_store *store=&extraction.pools.stores[0];
   struct extraction_terminal_view view={0};
   extraction.pools.custom_stores=TRUE;
   cargo.position.z=3.f;flags[0]=cargo;strcpy(flags[0].name,"supply_unsc_cargo");strcpy(flags[1].name,"supply_unsc_in");
   strcpy(flags[2].name,"supply_unsc_release");strcpy(flags[3].name,"supply_unsc_out");
   scenario.cutscene_flags=(struct tag_block){4,flags};
   scenario.structure_bsp_references.count=1;
   scenario.trigger_volumes.count=5;strcpy(volumes[4].name,"supply_unsc_drop_zone");
   strcpy(delivery.name,"supply_unsc_delivery");delivery.commands.count=1;delivery.points.count=3;
   scenario.ai_command_lists=(struct tag_block){1,&delivery};
   store->count=1;store->zone=4;store->approach=1;store->release=2;store->departure=3;
   store->delivered=10;store->aborted=11;store->position[0]=7.5f;store->position[1]=8;store->position[2]=3;
   strcpy(store->offers[0].kind,"vehi");strcpy(store->offers[0].path,"vehicles\\warthog\\mp_warthog");
   store->offers[0].price=37;store->offers[0].id=91;
   CHECK(!extraction_bind_store(0,order),"stale tag ID accepted");
   store->offers[0].id=92;store->position[0]=8;
   CHECK(!extraction_bind_store(0,order),"off-marker delivery accepted");
   store->position[0]=7.5f;
   CHECK(extraction_bind_store(0,order)&&!extraction_product_count(1),"authored faction catalog not isolated");
   extraction_terminal_wallet_view(buyer,&view);extraction_terminal_products(buyer,&view);
   CHECK(view.supply_count==1&&view.products[0].price==37&&!strcmp(view.products[0].label,"mp_warthog"),
    "display did not use authored price and product");
   CHECK(!strcmp(extraction_supply_action(buyer,0,FALSE,2),"Select a supply item.")&&!supply_inbound,
    "unlisted stock item dispatched");
  }
  funded=buyer->gear.record;funded.credits=150;
  CHECK(gear_commit(&buyer->gear,&funded),"could not fund fixture");
  message=extraction_apply_gear_action(buyer,players[0].unit_index,buyer->gear.record.generation,
   _extraction_terminal_supply_buy,custom?0:2,NONE);
  CHECK(supply_inbound&&order->active&&buyer->gear.record.credits==150,"Warthog order did not start without charging: %s",message);
  touch(0,0);
  CHECK(buyer->phase==_extraction_deployed&&buyer->gear.record.phase==_gear_deployed,
   "buyer could not deploy while the order was inbound");
  before=weapon_count;generation=buyer->gear.record.generation;
  extraction_update_supply();
  CHECK(order->active&&before==weapon_count,"inbound aircraft released its cargo too early");
  device_groups[order->delivered].actual_value=1.f;
  if(switched||unverified) {
   if(switched) host_account[0]++;
   else verified=FALSE;
   extraction_update_supply();
   CHECK(!order->active&&weapon_count==before&&buyer->gear.record.credits==150&&
    buyer->gear.record.generation==generation,"stale buyer charged or cargo spawned after proof changed");
   if(switched) host_account[0]--;
   verified=TRUE;
   extraction_update_supply();
   CHECK(weapon_count==before&&buyer->gear.record.generation==generation,"expired cargo release replayed");
   return 0;
  }
  fail_write=!expect_delivery;
  extraction_update_supply();
  CHECK(weapon_count==before+1,"cargo release did not attempt Warthog placement");
  CHECK(!order->active&&buyer->gear.record.phase==_gear_deployed,"delivery changed the active run");
  if(expect_delivery) {
   CHECK(weapons[before].handle!=NONE&&weapons[before].datum.definition_index==92&&weapon_created_bsp==0&&
    fabsf(weapons[before].datum.object.position.z-2.45f)<.001f,"Warthog missed its grounded faction cargo pad");
  } else CHECK(weapons[before].handle==NONE,"failed debit left a free Warthog");
  fail_write=FALSE;
  extraction_update_supply();
  if(custom)CHECK(fabsf(weapons[before].datum.object.position.x-7.5f)<.001f,"authored destination ignored");
  CHECK(weapon_count==before+1&&buyer->gear.record.credits==(custom?113:expect_delivery?50:150)&&
   buyer->gear.record.generation==generation+expect_delivery,"release did not settle exactly once");
  return 0;
 }
 if(!strncmp(case_name,"squad-vacant-bot-",17)) {
  struct encounter_definition bots[] = {
   {.name="extraction_squad_01_bots",.flags=FLAG(_encounter_not_initially_created_bit),.runtime_structure_bsp_reference_index=10,.squads={1}},
   {.name="extraction_squad_02_bots",.flags=FLAG(_encounter_not_initially_created_bit),.runtime_structure_bsp_reference_index=10,.squads={1}},
   {.name="extraction_squad_01_bots",.flags=FLAG(_encounter_not_initially_created_bit),.runtime_structure_bsp_reference_index=10,.squads={1}}
  };
  scenario.structure_bsp_references.count=11;
  scenario.ai_encounters=(struct tag_block){2,bots};
  extraction.squads[0].name=5;extraction.squads[1].name=6;
  extraction_bind_vacant_squads();
  CHECK(extraction.squads[0].bot_encounter==0&&extraction.squads[1].bot_encounter==1,"reserved native encounters missing");
  if(!strcmp(case_name,"squad-vacant-bot-binding")) {
   scenario.ai_encounters.count=3;
   extraction.pools.region_count=1;
   extraction.pools.regions[0].encounter_count=1;
   extraction.pools.encounter_rows[0]=1;
   extraction_bind_vacant_squads();
   CHECK(extraction.squads[0].bot_encounter==NONE&&extraction.squads[1].bot_encounter==NONE,
    "duplicate or pool-owned encounter accepted as stand-ins");
   return 0;
  }
  if(!strcmp(case_name,"squad-vacant-bot-multiplayer-team")) {
   bots[0].team_index=_game_team_human;bots[1].team_index=_game_team_covenant;
   body_region_loaded=TRUE;
   scenario.type=_scenario_type_multiplayer;extraction.separate_hubs=TRUE;
   extraction_update_vacant_squad(0,FALSE,TICKS_PER_SECOND);
   extraction_update_vacant_squad(1,FALSE,TICKS_PER_SECOND);
   CHECK(rival_placed[0]==1&&rival_placed[1]==1&&rival_team_at_place[0]==_team_red&&rival_team_at_place[1]==_team_blue,
    "vacant patrols did not acquire the faction lobby allegiance before placement");
   CHECK(bots[0].team_index==_game_team_human&&bots[1].team_index==_game_team_covenant,
    "runtime faction assignment overwrote the authored teams");
   return 0;
  }
  advance(TICKS_PER_SECOND);
  CHECK(!rival_placed[0]&&!rival_placed[1],"rivals placed in unloaded base");
  body_region_loaded=TRUE;
  advance(TICKS_PER_SECOND);
  CHECK(rival_placed[0]==1&&rival_placed[1]==1,"vacant squad not populated");
  rival_alive[1]=0;
  players[0].team_index=units[0].object.owner_team_index=_game_team_player;
  extraction_squad_choose(run(0),&players[0],0,TRUE);
  CHECK(run(0)->squad==0,"normal hub selection did not claim the bot squad");
  advance(1);
  CHECK(rival_erased[0]==1&&!rival_alive[0]&&!rival_erased[1],"joining did not replace only the claimed squad");
  advance(TICKS_PER_SECOND);
  CHECK(rival_placed[0]==1&&rival_placed[1]==1,"occupied or defeated bot squad spawned again");
  extraction_squad_choose(run(0),&players[0],0,TRUE);
  CHECK(run(0)->squad==NONE,"normal hub selection did not leave the squad");
  advance(TICKS_PER_SECOND);
  CHECK(rival_placed[0]==2&&rival_placed[1]==1,"only the newly vacant squad should repopulate");
  return 0;
 }
 if(!strcmp(case_name,"regional-root-reconnect")) {
  scenario.structure_bsp_references.count=1;
  object_types_reconnect_to_structure_bsp();
  CHECK(placement_calls==1&&!rebound_roots,"classic reconnect scanned regional roots");
  scenario.structure_bsp_references.count=2;
  object_types_reconnect_to_structure_bsp();
  CHECK(placement_calls==2&&rebound_roots==7,"full reconnect left parked roots disconnected");
  object_types_reconnect_foreground();
  CHECK(placement_calls==2,"view change populated an existing region again");
  populated_bsp_flags=0;
  rebound_roots=0;
  object_types_reconnect_foreground();
  CHECK(placement_calls==3&&rebound_roots==7,"foreground did not restore the same roots");
  rebound_roots=0;
  native_cinematic=reconnect_cinematic.suppress_bsp_object_creation=TRUE;
  object_types_reconnect_to_structure_bsp();
  CHECK(placement_calls==3&&rebound_roots==7,"cinematic suppressed existing roots");
  return 0;
 }
 if(!strcmp(case_name,"regional-deployment-hold")) {
  struct scenario_structure_bsp_reference references[11] = {{0}};
  struct player_starting_location start = {.position={25.f,0.f,0.f}};
  real_vector3d forward = {1.f,0.f,0.f};
  unsigned long prior_holds=FLAG(3);
  references[10].bsp=10;
  scenario.structure_bsp_references=(struct tag_block){11,references};
  use_pool_fixture=TRUE;
  fixture_simulation_holds=prior_holds;
  fixture_hold_refused=TRUE;
  CHECK(!players_extraction_deployment_move(player_handles[0],10,&start.position,&forward,global_up3d),"unavailable BSP accepted deployment");
  CHECK(fixture_pose_bsp==NONE&&fixture_simulation_holds==prior_holds,"failed activation moved a unit or changed another hold");
  fixture_hold_refused=FALSE;
  CHECK(players_extraction_deployment_move(player_handles[0],10,&start.position,&forward,global_up3d),"first move into a preview BSP failed");
  CHECK(fixture_pose_bsp==10&&fixture_simulation_holds==(prior_holds|FLAG(10)),"deployment did not preserve concurrent residency");
  return 0;
 }
 if(!strcmp(case_name,"pool-rollback")||!strcmp(case_name,"pool-replacement")||!strcmp(case_name,"pool-unloaded")) {
  struct scenario_structure_bsp_reference references[11]={{0}};
  struct player_starting_location authored[2]={{0}};
  touch(0,0);pickup(0,1);escape(0);
  references[10].bsp=10;
  scenario.structure_bsp_references=(struct tag_block){11,references};
  scenario.players=(struct tag_block){2,authored};
  scenario.type=_scenario_type_solo;
  connection=_game_connection_local;
  extraction_pools_enabled=use_pool_fixture=rollback_fixture=TRUE;
  extraction.pools.region_count=1;
  extraction.pools.regions[0].bsp_index=10;
  extraction.dropship_boarding_groups[0]=NONE;
  players[0].team_index=units[0].object.owner_team_index=_game_team_player;
  authored[0].team_index=authored[1].team_index=NONE;
  fixture_unit_bsp=fixture_control_bsp=0;
  rollback_commits=0;
  if(!strcmp(case_name,"pool-unloaded")){
   rollback_unloaded=body_region_loaded=TRUE;
   fixture_unit_bsp=fixture_control_bsp=10;
   extraction.pools.regions[0].bsp_index=0;
   touch(0,0);
   CHECK(run(0)->restore_pose&&run(0)->phase==_extraction_cancelling,"missing rollback after origin eviction");
   fail_write=FALSE;
   advance(TICKS_PER_SECOND);
   CHECK(run(0)->restore_pose&&!rollback_requests&&!rollback_commits,"blocked hold moved a player");
   fixture_hold_refused=FALSE;
   advance(TICKS_PER_SECOND);
   CHECK(run(0)->phase==_extraction_hub&&fixture_pose_bsp==10&&rollback_requests==1&&rollback_commits==1&&
         run(0)->gear.record.count==1,"reloaded hub did not restore position and gear once");
   extraction_reset();return 0;
  }
  touch(0,0);
  CHECK(run(0)->phase==_extraction_cancelling&&run(0)->restore_pose&&rollback_requests==1,
        "failed deployment did not retain rollback phase=%d attempts=%d pose=%d",run(0)->phase,rollback_requests,fixture_pose_bsp);
  fail_write=FALSE;
  advance(TICKS_PER_SECOND);
  CHECK(run(0)->phase==_extraction_cancelling&&rollback_requests==2&&run(0)->gear.record.count==1,
        "refund released player before pose recovery");
  if(!strcmp(case_name,"pool-replacement"))players[0].unit_index=unit_handles[2];
  advance(TICKS_PER_SECOND);
  CHECK(run(0)->phase==_extraction_hub&&!run(0)->restore_pose&&run(0)->gear.record.count==1,
        "rollback lost or duplicated gear");
  CHECK(!strcmp(case_name,"pool-replacement")?rollback_requests==2:fixture_pose_bsp==0,
        "rollback failed to respect body identity");
  extraction_reset();return 0;
 }
 if(!strcmp(case_name,"regional-pool-run")) {
  extraction_pools_enabled=TRUE;
  for(i=0;i<2;i++)players[i].team_index=units[i].object.owner_team_index=_game_team_player;
  extraction.dropship_boarding_groups[0]=0;
  units[0].object.damage_flags=FLAG(_object_die_act_of_god_bit);
  CHECK(!extraction_deploy(run(0),&players[0],FALSE,GEAR_LOADOUT_WEAPONS)&&!extraction_pool_rolls,
   "failed deployment rolled the world");
  units[0].object.damage_flags=0;
  touch(0,0);
  CHECK(run(0)->phase==_extraction_deployed&&extraction_pool_rolls==1,
   "first committed deployment did not roll");
  touch(0,1);
  CHECK(run(1)->phase==_extraction_deployed&&extraction_pool_rolls==1,
   "overlapping deployment rerolled the shared world");
  escape(0);
  touch(0,0);
  CHECK(run(0)->phase==_extraction_deployed&&extraction_pool_rolls==1,
   "redeployment disturbed a guest still in the raid");
  escape(0);escape(1);
  advance(30);touch(0,0);
  CHECK(run(0)->phase==_extraction_deployed&&extraction_pool_rolls==2,
   "next settled raid reused the old roll");
  extraction_reset();return 0;
 }
 if(!strcmp(case_name,"regional-pool-deploy")) {
  struct player_starting_location authored[8] = {0};
  struct player_starting_location const *chosen;
  short region=NONE,bsp=NONE;
  use_pool_fixture=TRUE;
  scenario.type=_scenario_type_solo;
  connection=_game_connection_local;
  scenario.players=(struct tag_block){8,authored};
  extraction.pools.region_count=4;
  for(i=0;i<4;i++){
   extraction.pools.regions[i].bsp_index=i;
   authored[2*i].team_index=authored[2*i+1].team_index=_team_blue;
  }
  authored[0].team_index=authored[1].team_index=_team_red;
  blocked_pool_bsps=FLAG(3);
  run(0)->squad=NONE;
  chosen=extraction_pool_deployment(run(0),1,&region,&bsp);
  CHECK(chosen==&authored[4]&&region==2&&bsp==2,"fallback used receipt ordering or ignored the faction or occupied start");
  run(0)->squad=0;
  run(1)->squad=0;
  run(1)->phase=_extraction_deployed;
  run(1)->squad_operation=extraction.squads[0].operation=1;
  extraction.squads[0].pool_region=1;
  chosen=extraction_pool_deployment(run(0),1,&region,&bsp);
  CHECK(chosen==&authored[2]&&region==1&&bsp==1,"Covenant squad did not stay in its operation's region");
  blocked_pool_bsps|=FLAG(1);
  CHECK(!extraction_pool_deployment(run(0),1,&region,&bsp),"blocked squad was sent to another region");
  return 0;
 }
 if(!strcmp(case_name,"regional-ground-guidance")) {
  struct scenario_cutscene_flag flags[]={
   {.name="gs_unsc_deploy"}, {.name="gs_unsc_resupply",.position={9.f,0.f,0.f}},
   {.name="gs_unsc_ground_call"}, {.name="gs_unsc_bank"}, {.name="gs_cov_deploy"},
   {.name="gs_unsc_exit_01",.position={1.f,0.f,0.f}},
   {.name="gs_unsc_exit_02",.position={3.f,0.f,0.f}},
   {.name="gs_unsc_exit_03",.position={5.f,0.f,0.f}},
   {.name="gs_unsc_return_01",.position={7.5f,0.f,0.f}},
   {.name="gs_unsc_return_02",.position={2.f,0.f,0.f}}};
  struct extraction_run *host=run(0);
  scenario.cutscene_flags=(struct tag_block){5,flags};
  memset(extraction.guidance_flags,NONE,sizeof(extraction.guidance_flags));
  extraction_bind_guidance();
  host->player=player_handles[0];
  players[0].team_index=units[0].object.owner_team_index=_game_team_player;
  extraction_update_guidance(host,&players[0]);
  CHECK(hud_ground_flag==0,"hub guide did not bind to the authored deploy flag");
  host->phase=_extraction_deployed;
  extraction_update_guidance(host,&players[0]);
  CHECK(hud_ground_flag==1,"deployment skipped native resupply guidance");
  units[0].object.position.x=8.f;
  extraction_update_guidance(host,&players[0]);
  CHECK(hud_ground_flag==2&&host->resupply_visited,"arrival did not advance the guide to the field call");
  host->phase=_extraction_ready;
  host->ground_evacuation=TRUE;
  extraction_update_guidance(host,&players[0]);
  CHECK(hud_ground_flag==3,"ready ground evacuation did not point to home");
  host->phase=_extraction_returned;
  extraction_update_guidance(host,&players[0]);
  CHECK(hud_ground_flag==0,"settlement did not restore redeploy guidance");
  units[0].object.damage_flags=FLAG(_object_dead_bit);
  extraction_update_guidance(host,&players[0]);
  CHECK(hud_ground_flag==NONE,"a dead viewer retained its prior marker");

  scenario.cutscene_flags.count=NUMBEROF(flags);
  extraction_bind_guidance();
  units[0].object.damage_flags=0;
  units[0].object.position.x=0.f;
  host->phase=_extraction_deployed;
  host->resupply_visited=FALSE;
  extraction_update_guidance(host,&players[0]);
  CHECK(hud_ground_flag==5,"deployment did not point to the first route flag");
  units[0].object.position.x=3.f;
  extraction_update_guidance(host,&players[0]);
  CHECK(hud_ground_flag==7,"a later route point did not advance an alternate approach");
  units[0].object.position.x=5.f;
  extraction_update_guidance(host,&players[0]);
  CHECK(hud_ground_flag==1,"end of the outbound route did not point to resupply");
  units[0].object.position.x=9.f;
  host->phase=_extraction_ready;
  extraction_update_guidance(host,&players[0]);
  CHECK(hud_ground_flag==8,"evacuation did not point to the start of its return route");
  units[0].object.position.x=7.5f;
  extraction_update_guidance(host,&players[0]);
  CHECK(hud_ground_flag==9,"evacuation did not advance to its next return flag");
  units[0].object.position.x=2.f;
  extraction_update_guidance(host,&players[0]);
  CHECK(hud_ground_flag==3,"end of the return route did not point to banking");

  scenario.structure_bsp_references.count=3;
  extraction.ground_calls[0]=1;
  extraction.faction_hub_bsps[0]=0;
  fixture_control_bsp=1;
  fixture_unit_bsp=2;
  memset(host->guidance_route_next,0,sizeof(host->guidance_route_next));
  host->phase=_extraction_deployed;
  host->resupply_visited=FALSE;
  units[0].object.position.x=3.f;
  extraction_update_guidance(host,&players[0]);
  CHECK(hud_ground_flag==2&&!host->guidance_route_next[_extraction_guidance_route_outbound],
        "overlapping BSP advanced a field waypoint or replaced the main objective");
  units[0].object.position.x=9.f;
  extraction_update_guidance(host,&players[0]);
  CHECK(!host->resupply_visited,"another region completed the resupply cue");
  fixture_unit_bsp=1;
  units[0].object.position.x=3.f;
  extraction_update_guidance(host,&players[0]);
  CHECK(hud_ground_flag==7,"field region did not resume its authored route");
  units[0].object.position.x=9.f;
  extraction_update_guidance(host,&players[0]);
  CHECK(hud_ground_flag==2&&host->resupply_visited,"field region did not complete the resupply cue");

  host->phase=_extraction_ready;
  units[0].object.position.x=2.f;
  extraction_update_guidance(host,&players[0]);
  CHECK(hud_ground_flag==3&&!host->guidance_route_next[_extraction_guidance_route_return],
        "another region advanced the overlapping return corridor");
  fixture_unit_bsp=0;
  units[0].object.position.x=9.f;
  extraction_update_guidance(host,&players[0]);
  CHECK(hud_ground_flag==8,"hub region did not resume its return route");
  return 0;
 }
 if(!strcmp(case_name,"regional-completed-guidance")) {
  struct scenario_cutscene_flag flags[]={
   {.name="gs_unsc_deploy"}, {.name="gs_unsc_resupply",.position={9.f,0.f,0.f}},
   {.name="gs_unsc_ground_call"}};
  struct extraction_run *host=run(0);
  extraction_reset();
  scenario.cutscene_flags=(struct tag_block){NUMBEROF(flags),flags};
  extraction_bind_guidance();
  host->player=player_handles[0];host->phase=_extraction_deployed;
  host->squad=0;host->squad_operation=extraction.squads[0].operation=2;
  extraction.squads[0].ready_group=8;
  players[0].team_index=units[0].object.owner_team_index=_game_team_player;
  units[0].object.position.x=0.f;
  device_groups[8].actual_value=0;
  extraction_update_guidance(host,&players[0]);
  CHECK(hud_ground_flag==1,"outbound guidance missing");
  device_groups[8].actual_value=1;
  extraction_update_guidance(host,&players[0]);
  CHECK(hud_ground_flag==2&&!host->resupply_visited,"optional loot hid the evacuation call");
  device_groups[8].actual_value=0;
  extraction_update_guidance(host,&players[0]);
  CHECK(hud_ground_flag==1,"withdrawn objective left a stale evacuation marker");
  return 0;
 }
 if(!strcmp(case_name,"regional-passenger-guidance")) {
  struct scenario_cutscene_flag flags[]={
   {.name="gs_unsc_deploy"}, {.name="gs_unsc_resupply",.position={9.f,0.f,0.f}},
   {.name="gs_unsc_ground_call"}};
  struct extraction_run *host=run(0);
  extraction_reset();
  scenario.cutscene_flags=(struct tag_block){NUMBEROF(flags),flags};
  extraction_bind_guidance();
  host->player=player_handles[0];
  host->phase=_extraction_deployed;
  players[0].team_index=units[0].object.owner_team_index=_game_team_player;
  extraction.dropship_names[0]=3;
  extraction.dropship_boarding_groups[0]=10;
  units[0].object.parent_object_index=NONE;
  units[0].object.position.x=9.f;
  extraction_update_guidance(host,&players[0]);
  CHECK(hud_ground_flag==NONE&&!host->resupply_visited,"walking to the aircraft completed on-foot resupply guidance");

  host->field_reached=TRUE;
  units[0].object.parent_object_index=dropship_handles[0];
  extraction_update_guidance(host,&players[0]);
  CHECK(hud_ground_flag==NONE&&!host->resupply_visited,"seated insertion completed on-foot resupply guidance");
  units[0].object.parent_object_index=NONE;
  extraction_update_guidance(host,&players[0]);
  CHECK(hud_ground_flag==2&&host->resupply_visited,"field disembark did not resume walking guidance");
  return 0;
 }
 if(!strcmp(case_name,"guest-field-kit")) {
  struct extraction_run *guest=run(1);
  unsigned long use=FLAG(_unit_control_action_bit);
  unsigned long generation;
  long carried;
  int host_before;
  touch(0,1);
  players[1].team_index=units[1].object.owner_team_index=_game_team_human;
  players[1].action_result=_player_action_result_reload;players[1].action_object_index=NONE;
  units[1].object.position.x=20.f;
  carried=pickup(1,1);pickup(1,2);
  generation=guest->gear.record.generation;
  host_before=local_notices;
  input_queues[1].latched_control_flags=FLAG(_unit_control_integrated_light_bit);
  CHECK(extraction_field_input(player_handles[1],use)&&guest->field_hud.open&&
   !field_panel_requests&&local_notices==host_before&&strstr(last_remote_notice,"Objectives"),
   "guest field kit did not open on the intended peer");
  input_queues[1].latched_control_flags=0;
  CHECK(extraction_field_input(player_handles[1],use)&&guest->field_hud.row==0,
   "holding Action advanced the field kit");
  extraction_field_input(player_handles[1],0);
  CHECK(extraction_field_input(player_handles[1],use)&&strstr(last_remote_notice,"loaded"),
   "guest could not inspect native ammunition");
  extraction_field_input(player_handles[1],0);
  extraction_field_input(player_handles[1],use);
  extraction_field_input(player_handles[1],0);
  input_queues[1].latched_control_flags=FLAG(_unit_control_integrated_light_bit);
  CHECK(extraction_field_input(player_handles[1],use)&&units[1].unit.desired_weapon_index==1&&
   strstr(last_remote_notice,"Weapon selected")&&guest->gear.record.generation==generation,
   "guest selection did not preserve inventory and ownership");
  extraction_field_input(player_handles[1],0);
  players[1].action_object_index=carried;
  CHECK(!extraction_field_input(player_handles[1],use),"guest field kit intercepted a native interaction");
  players[1].action_object_index=NONE;
  CHECK(extraction_field_input(player_handles[1],use|FLAG(_unit_control_crouch_modifier_bit))&&
   !guest->field_hud.open&&local_notices==host_before,"guest field kit did not close privately");
  return 0;
 }
 if(!strcmp(case_name,"field-kit")) {
  struct extraction_terminal_view view={0};
  struct extraction_run *host=run(0);
  unsigned long use=FLAG(_unit_control_action_bit);
  long first, second;
  touch(0,0);
  players[0].team_index=units[0].object.owner_team_index=_game_team_human;
  players[0].action_result=_player_action_result_reload;players[0].action_object_index=NONE;
  CHECK(!extraction_terminal_active(player_handles[0],unit_handles[0],NONE),"field kit opened at the hub");
  units[0].object.position.x=20.f;
  first=pickup(0,1);second=pickup(0,2);
  input_queues[0].latched_control_flags=FLAG(_unit_control_integrated_light_bit);
  CHECK(extraction_field_input(player_handles[0],use)&&field_panel_requests==1,"field chord did not request the local panel");
  CHECK(extraction_field_input(player_handles[0],use)&&field_panel_requests==1,"held field chord reopened the panel");
  CHECK(extraction_terminal_read(player_handles[0],unit_handles[0],NONE,&view)&&
   view.carried.count==2&&!view.count,"field read exposed banked equipment or missed carried weapons");
  CHECK(strstr(extraction_terminal_apply(player_handles[0],unit_handles[0],NONE,view.generation,
   _extraction_terminal_field_weapon,second,NONE),"selected")&&units[0].unit.desired_weapon_index==1,
   "field selection did not select a carried native weapon");
  CHECK(strstr(extraction_terminal_apply(player_handles[0],unit_handles[0],NONE,view.generation,
   _extraction_terminal_deposit,NONE,NONE),"base terminal")&&weapon_try_and_get(first)&&weapon_try_and_get(second),
   "field kit allowed remote banking");
  host->overshield_body=unit_handles[0];host->camouflage=1;
  units[0].object.maximum_shield_vitality=1.f;
  CHECK(strstr(extraction_terminal_apply(player_handles[0],unit_handles[0],NONE,view.generation,
   _extraction_terminal_field_powerup,3,NONE),"activated")&&!host->camouflage,
   "field kit did not apply its carried powerup");
  units[0].object.damage_flags=FLAG(_object_dead_bit);
  CHECK(!extraction_terminal_active(player_handles[0],unit_handles[0],NONE),"dead player retained field kit authority");
  return 0;
 }
 if(!strcmp(case_name,"regional-air-action")||!strcmp(case_name,"regional-air-to-ground-kit")||
    !strcmp(case_name,"regional-air-to-ground-action")) {
  unsigned long use=FLAG(_unit_control_action_bit);
  struct extraction_run *host=run(0);
  touch(0,0);
  extraction.separate_hubs=TRUE;
  scenario.controls=(struct tag_block){7,placed_controls};
  names[1].runtime_object_type=_object_type_control;
  names[1].runtime_scenario_datum_index=1;
  placed_controls[1].object.name_index=1;
  CHECK(!extraction_field_use_authored(1),"unmarked aircraft binding opted into in-zone Use");
  placed_controls[1].device.flags=FLAG(_scenario_device_not_usable_bit);
  CHECK(extraction_field_use_authored(1),"aircraft flag did not survive native placement readback");
  extraction.field_use_air[0]=extraction.field_use_ground[0]=TRUE;
  extraction.activate_name=extraction.zone=extraction.loadout_name=NONE;
  extraction.dropship_names[0]=3;
  extraction.dropship_activate_names[0]=1;extraction.dropship_zones[0]=2;
  extraction.ground_calls[0]=2;extraction.ground_zones[0]=2;
  controls[1].device.flags|=FLAG(_device_not_usable_bit);
  controls[2].device.flags|=FLAG(_device_not_usable_bit);
  players[0].action_result=_player_action_result_reload;players[0].action_object_index=NONE;
  players[0].team_index=units[0].object.owner_team_index=_game_team_human;
  units[0].object.position.x=20.f;
  extraction.guidance_arrow=0;
  memset(extraction.guidance_flags,NONE,sizeof(extraction.guidance_flags));
  controls[1].object.position.x=0.f;
  extraction_update_guidance(host,&players[0]);
  CHECK(hud_terminal_object[0]==NONE,"badly placed aircraft anchor received a pickup marker");
  controls[1].object.position.x=20.f;
  extraction_update_guidance(host,&players[0]);
  CHECK(hud_terminal_object[0]==control_handles[1],
        "completed objectives did not mark the native aircraft zone for its player");
  {
   struct extraction_terminal_view view={0};
   extraction_terminal_field_status(host,&players[0],&view);
   CHECK(!view.field_air_reason&&!view.field_ground_reason,"valid routes were disabled");
   units[0].object.position.x=30.f;
   extraction_terminal_field_status(host,&players[0],&view);
   CHECK(view.field_air_reason&&strstr(view.field_air_reason,"pickup zone")&&
    view.field_ground_reason&&strstr(view.field_ground_reason,"ground zone"),"field menu missed route-specific directions");
   CHECK(strstr(extraction_apply_field_action(host,&players[0],host->gear.record.generation,
    _extraction_terminal_field_evac,0),"pickup zone")&&!control_updates[1],"stale evacuation preview dispatched after leaving zone");
   units[0].object.position.x=20.f;
  }
  CHECK(extraction_field_calls_apply(host,&players[0],use)&&
   host->phase==_extraction_activating&&!host->ground_evacuation&&control_updates[1]==1&&!control_updates[2],
   "plain Action did not dispatch only the native aircraft binding");
  extraction_update_guidance(host,&players[0]);
  CHECK(hud_terminal_object[0]==control_handles[1],"activation lost the pickup marker");
  CHECK(strstr(extraction_field_route(host,&players[0],FALSE,NULL),"Hold"),"countdown gave no hold instruction");
  if(strcmp(case_name,"regional-air-action")) {
   long item=pickup(0,2);
   unsigned long generation=host->gear.record.generation;
   extraction.faction_hubs[0]=1; extraction.faction_hub_bsps[0]=0;
   advance(300);
   CHECK(host->phase==_extraction_ready&&!host->ground_evacuation,"air call never ready");
   {
    int before=local_notices;
    struct extraction_terminal_view ready_view={0};
    extraction_field_calls_apply(host,&players[0],0);
    extraction_terminal_field_status(host,&players[0],&ready_view);
    CHECK(local_notices==before&&ready_view.field_air_ready&&!ready_view.field_air_reason,
     "ready guidance overwritten by a fresh call prompt or recall missing");
   }
   CHECK(!extraction_field_route(host,&players[0],TRUE,NULL),"waiting passenger locked out of ground route");
   units[0].object.parent_object_index=dropship_handles[0];
   extraction_apply_field_action(host,&players[0],generation,_extraction_terminal_field_evac,1);
   CHECK(!control_updates[2]&&host->phase==_extraction_ready,"seated passenger switched to ground");
   units[0].object.parent_object_index=NONE;
   units[0].object.position.x=30.f;
   extraction_apply_field_action(host,&players[0],generation,_extraction_terminal_field_evac,1);
   CHECK(!control_updates[2]&&host->phase==_extraction_ready,"stale call bypassed ground zone");
   units[0].object.position.x=20.f;
   if(!strcmp(case_name,"regional-air-to-ground-kit"))
    extraction_apply_field_action(host,&players[0],generation,_extraction_terminal_field_evac,1);
   else {
    extraction_field_calls_apply(host,&players[0],0);
    extraction_field_calls_apply(host,&players[0],use|FLAG(_unit_control_crouch_modifier_bit));
   }
   CHECK(host->phase==_extraction_activating&&host->ground_evacuation&&control_updates[2]==1&&control_updates[1]==1,
    "ground switch failed or repeated the aircraft call");
   advance(299);
   CHECK(host->phase==_extraction_activating&&host->gear.record.generation==generation&&weapon_try_and_get(item),
    "ground switch skipped hold or settled gear in field");
   advance(1);
   CHECK(host->phase==_extraction_ready&&host->ground_evacuation,"ground hold never completed");
   units[0].object.position.x=0.f; advance(1);
   CHECK(host->phase==_extraction_ready&&weapon_try_and_get(item),"settled in wrong HQ region");
   fixture_unit_bsp=0; advance(2);
   CHECK(host->phase==_extraction_returned&&!weapon_try_and_get(item)&&host->gear.record.count==1,
    "ground switch failed to bank real gear once at HQ");
   return 0;
  }
  host->phase=_extraction_ready;
  extraction_update_guidance(host,&players[0]);
  CHECK(hud_terminal_object[0]==control_handles[1],"pickup marker disappeared before boarding");
  CHECK(strstr(extraction_field_objective(host),"lands"),"landed pickup instructions missing");
  extraction.dropship_hover_transfer[0]=TRUE;
  CHECK(strstr(extraction_field_objective(host),"hover"),"hover pickup required landing");
  extraction.dropship_hover_transfer[0]=FALSE;
  extraction.dropship_names[0]=NONE;
  CHECK(strstr(extraction_field_objective(host),"return point"),"hub-only return requested an aircraft");
  extraction.dropship_names[0]=3;
  units[0].object.parent_object_index=dropship_handles[0];
  extraction_update_guidance(host,&players[0]);
  CHECK(hud_terminal_object[0]==NONE,"seated passenger still directed to pickup");
  units[0].object.parent_object_index=NONE;
  extraction_update_guidance(host,&players[0]);
  CHECK(hud_terminal_object[0]==control_handles[1],"cancelled boarding did not restore pickup marker");
  host->phase=_extraction_settling;
  extraction_update_guidance(host,&players[0]);
  CHECK(hud_terminal_object[0]==NONE,"settlement redirected player to pickup");
  host->phase=_extraction_deployed;
  CHECK(extraction_field_calls_apply(host,&players[0],use)&&control_updates[1]==1&&!control_updates[2],
   "held Action dispatched a second call");
  extraction_field_calls_apply(host,&players[0],0);
  CHECK(extraction_field_calls_apply(host,&players[0],use|FLAG(_unit_control_crouch_modifier_bit))&&
   host->phase==_extraction_activating&&host->ground_evacuation&&control_updates[1]==1&&control_updates[2]==1,
   "crouched Action did not select ground evacuation in the shared zone");
  return 0;
 }
 if(!strcmp(case_name,"regional-overland-unsc")||!strcmp(case_name,"regional-overland-spirit")) {
  short faction=!strcmp(case_name,"regional-overland-spirit");
  short team=faction?_game_team_covenant:_game_team_human;
  struct extraction_run *host=run(0);
  touch(0,0);
  players[0].team_index=units[0].object.owner_team_index=team;
  scenario.structure_bsp_references.count=12;
  extraction.separate_hubs=TRUE;
  extraction.faction_hubs[faction]=1;extraction.faction_hub_bsps[faction]=0;
  extraction.ground_calls[faction]=1;extraction.ground_zones[faction]=2;
  extraction.activate_name=extraction.zone=NONE;
  extraction.dropship_names[faction]=3;
  extraction.dropship_boarding_groups[faction]=10;
  fixture_unit_bsp=0;fixture_control_bsp=10;
  units[0].object.position.x=20.f;
  advance(1);
  CHECK(!host->field_reached&&strstr(extraction_field_objective(host),"Board"),"wrong region released insertion");
  fixture_unit_bsp=10;units[0].object.position.x=10.f;
  advance(1);
  CHECK(!host->field_reached,"leaving HQ alone counted as field arrival");
  units[0].object.position.x=20.f;advance(1);
  CHECK(host->field_reached&&host->phase==_extraction_deployed&&
   !strstr(extraction_field_objective(host),"Board"),"overland arrival still requested boarding");
  units[0].object.position.x=0.f;fixture_unit_bsp=0;advance(1);
  CHECK(host->phase==_extraction_deployed&&!host->gear.record.extractions,"overland arrival bypassed evacuation");
  fixture_control_bsp=0;
  int before=local_notices;
  touch(2,0);
  CHECK(local_notices>before&&strstr(local_notice_history[(local_notices-1)%4],"EVACUATION REQUIRED")&&
    host->phase==_extraction_deployed&&!host->gear.record.extractions,"HQ ignored a return without evacuation");
  return 0;
 }
 if(!strcmp(case_name,"regional-ground-evacuation")||!strcmp(case_name,"regional-ground-action")) {
  boolean field_action=!strcmp(case_name,"regional-ground-action");
  struct extraction_run *host=run(0);
  touch(0,0);
  CHECK(host->phase==_extraction_deployed,"deployment did not reserve the player's gear");
  a=pickup(0,2);
  extraction.separate_hubs=TRUE;
  extraction.faction_hubs[0]=1; extraction.faction_hub_bsps[0]=0;
  extraction.faction_hubs[1]=6; extraction.faction_hub_bsps[1]=11;
  extraction.ground_calls[0]=1; extraction.ground_zones[0]=2;
  extraction.activate_name=extraction.zone=NONE;
  scenario.structure_bsp_references.count=12;
  scenario.type=_scenario_type_multiplayer;
  CHECK(extraction_faction(_team_red)==0 && extraction_faction(_team_blue)==1 &&
        extraction_faction(_game_team_covenant)==NONE,"network teams used the campaign team indices");
  scenario.type=_scenario_type_solo; /* This host fixture has no negotiated native room. */
  units[0].object.position.x=20.f;
  fixture_unit_bsp=0; fixture_control_bsp=10;
  touch(1,0);
  CHECK(host->phase==_extraction_deployed,"ground call crossed the region boundary");
  fixture_unit_bsp=10;
  players[0].team_index=units[0].object.owner_team_index=_game_team_covenant;
  touch(1,0);
  CHECK(host->phase==_extraction_deployed,"another faction used the ground call");
  players[0].team_index=units[0].object.owner_team_index=_game_team_human;
  if(field_action) {
   unsigned long use=FLAG(_unit_control_action_bit);
   players[0].action_result=_player_action_result_reload;players[0].action_object_index=NONE;
   controls[1].device.flags|=FLAG(_device_not_usable_bit);
   CHECK(!extraction_field_calls_apply(host,&players[0],use)&&host->phase==_extraction_deployed,
    "unmarked field binding accepted Action");
   extraction.field_use_ground[0]=TRUE;
   extraction_field_calls_apply(host,&players[0],0);
   touch(1,0);
   CHECK(host->phase==_extraction_deployed,"indirect field control allowed direct targeting");
   fixture_unit_bsp=0;
   CHECK(!extraction_field_calls_apply(host,&players[0],use),"field action ignored BSP ownership");
   fixture_unit_bsp=10;
   CHECK(extraction_field_calls_apply(host,&players[0],use)&&host->phase==_extraction_deployed,
    "held Action triggered across a BSP boundary");
   extraction_field_calls_apply(host,&players[0],0);
   players[0].action_object_index=control_handles[2];
   CHECK(!extraction_field_calls_apply(host,&players[0],use),"field action took priority over an offered object");
   extraction_field_calls_apply(host,&players[0],0);
   players[0].action_object_index=NONE;
   CHECK(extraction_field_calls_apply(host,&players[0],use),"field action did not use the opted-in ground binding");
  } else touch(1,0);
  advance(300);
  CHECK(host->phase==_extraction_ready && host->ground_evacuation,"ground evacuation depended on an aircraft");
  advance(900); CHECK(host->phase==_extraction_ready,"ground evacuation imposed a raid timer");
  units[0].object.position.x=0.f; advance(1);
  CHECK(host->phase==_extraction_ready,"ground evacuation settled in the wrong region");
  fixture_unit_bsp=0;
  units[0].object.parent_object_index=dropship_handles[0]; advance(1);
  CHECK(host->phase==_extraction_ready,"ground evacuation settled before the player dismounted");
  units[0].object.parent_object_index=NONE; advance(1);
  CHECK(host->phase==_extraction_returned && !weapon_try_and_get(a) && host->gear.record.count==1,
        "ground evacuation did not consume and bank the real equipped item once");
  return 0;
 }
 if(!strcmp(case_name,"regional-hub-default-squad")) {
  struct extraction_run *host=run(0);
  host->player=player_handles[0];
  extraction.separate_hubs=TRUE;
  players[0].team_index=units[0].object.owner_team_index=_game_team_human;
  extraction.faction_hubs[0]=5;
  extraction.faction_hub_bsps[0]=fixture_unit_bsp=fixture_control_bsp=0;
  controls[5].object.name_index=9;controls[6].object.name_index=10;
  controls[5].object.position.z=1.f;controls[6].object.position.z=-1.f;
  controls[5].device.position_group_index=6;controls[6].device.position_group_index=7;
  controls[5].device.power_group_index=controls[6].device.power_group_index=3;
  device_groups[3].actual_value=1.f;
  extraction.squads[0].name=9;extraction.squads[1].name=10;
  units[0].object.position.z=1.f;
  CHECK(extraction_hub_default_squad(0)==0,"faction selector at the hub was not resolved");
  fixture_control_bsp=11;
  CHECK(extraction_hub_default_squad(0)==NONE,"a selector in another BSP was accepted");
  fixture_control_bsp=0;
  controls[6].object.position.z=1.f;
  CHECK(!extraction_squad_deployment_ready(host,&players[0])&&host->squad==NONE,
        "deployment silently selected between two squads");
  controls[6].object.position.z=-1.f;
  units[0].object.parent_object_index=dropship_handles[0];
  CHECK(!extraction_squad_deployment_ready(host,&players[0])&&host->squad==NONE,
        "a seated player was auto-assigned");
  units[0].object.parent_object_index=NONE;
  CHECK(extraction_squad_deployment_ready(host,&players[0])&&host->squad==0,
        "deployment did not select the only squad at the base");
  host->squad=1;
  CHECK(extraction_squad_deployment_ready(host,&players[0])&&host->squad==1,
        "deployment overrode a squad already selected");
  return 0;
 }
 if(!strcmp(case_name,"regional-hub-briefing")) {
  struct extraction_run *guest=run(1);
  int host_before=local_notices, guest_before=remote_notices;
  guest->player=player_handles[1];
  players[1].team_index=_game_team_covenant;
  units[1].object.position.z=1.f;
  extraction.faction_hubs[1]=5;
  extraction.faction_hub_bsps[1]=11;
  fixture_unit_bsp=0;
  extraction_brief_regional_player(guest,&players[1]);
  CHECK(remote_notices==guest_before,"coordinates alone triggered a faction briefing");
  fixture_unit_bsp=11;
  units[1].object.damage_flags=FLAG(_object_dead_bit);
  extraction_brief_regional_player(guest,&players[1]);
  CHECK(remote_notices==guest_before,"dead guest received deployment guidance");
  units[1].object.damage_flags=0;
  extraction_brief_regional_player(guest,&players[1]);
  extraction_brief_regional_player(guest,&players[1]);
  CHECK(remote_notices==guest_before+1 && local_notices==host_before && strstr(last_remote_notice,"board the Spirit"),
        "first live Covenant hub briefing repeated or went to the wrong player");
  guest->hub_briefed=FALSE;
  extraction.separate_hubs=TRUE;
  extraction.guidance_arrow=0;
  extraction.faction_names[1]=6;
  units[1].object.owner_team_index=players[1].team_index;
  controls[4].object.name_index=6;
  fixture_control_bsp=11;
  players[1].action_object_index=NONE;
  extraction.faction_arrival_staging[1]=2;
  units[1].object.flags|=FLAG(_object_on_ground_bit);
  units[1].object.position.x=20.f;
  extraction_brief_regional_player(guest,&players[1]);
  extraction_update_guidance(guest,&players[1]);
  CHECK(!guest->hub_briefed&&hud_terminal_object[1]==NONE,"airlift staging exposed the terminal at spawn");
  units[1].object.position.x=0.f;
  units[1].object.parent_object_index=dropship_handles[1];
  extraction_brief_regional_player(guest,&players[1]);
  extraction_update_guidance(guest,&players[1]);
  CHECK(!guest->hub_briefed&&hud_terminal_object[1]==NONE,"seated airlift exposed the terminal early");
  units[1].object.parent_object_index=NONE;
  units[1].object.flags&=~FLAG(_object_on_ground_bit);
  extraction_brief_regional_player(guest,&players[1]);
  CHECK(!guest->hub_briefed,"airborne disembarkation exposed the terminal early");
  units[1].object.flags|=FLAG(_object_on_ground_bit);
  fixture_unit_bsp=0;
  extraction_brief_regional_player(guest,&players[1]);
  extraction_update_guidance(guest,&players[1]);
  CHECK(!guest->hub_briefed&&hud_terminal_object[1]==NONE,"landing in another BSP exposed the terminal");
  fixture_unit_bsp=11;
  extraction_brief_regional_player(guest,&players[1]);
  CHECK(guest->hub_briefed&&strstr(last_remote_notice,"wall terminal"),"faction HQ did not introduce its mounted terminal");
  extraction_update_guidance(guest,&players[1]);
  CHECK(hud_terminal_object[1]==control_handles[4],"hub marker missed the live faction terminal");
  players[1].action_result=_player_action_result_touch_device;
  players[1].action_object_index=control_handles[4];
  extraction_update_guidance(guest,&players[1]);
  CHECK(hud_terminal_object[1]==NONE,"terminal marker obscured the native Action prompt");
  CHECK(!guest->gear.opened && !file_count,"briefing reserved gear");
  return 0;
 }
 if(!strcmp(case_name,"transport-authored-high-slot")) {
  struct scenario_object_datum vehicles[229]={0};
  struct scenario_object_palette_entry palette[1]={0};
  scenario.vehicles=(struct tag_block){NUMBEROF(vehicles),vehicles};
  scenario.vehicle_palette=(struct tag_block){NUMBEROF(palette),palette};
  names[0].runtime_object_type=_object_type_vehicle;
  names[0].runtime_scenario_datum_index=228;
  vehicles[228].name_index=0;
  vehicles[228].palette_entry_index=0;
  palette[0].reference.index=90;
  scenario.structure_bsp_references.count=12;
  vehicles[228].on_bsp_flags=FLAG(11);
  CHECK(extraction_authored_dropship(0,11),"valid named regional dropship above the classic tool limit did not resolve");
  extraction.dropship_names[1]=0;
  extraction.faction_hub_bsps[1]=11;
  extraction.dropship_zones[1]=2;
  extraction.dropship_activate_names[1]=3;
  extraction.dropship_boarding_groups[1]=0;
  extraction.dropship_call_groups[1]=1;
  extraction.dropship_landing_groups[1]=2;
  CHECK(extraction_regional_transport_bound(1),"complete faction transport refused admission");
  extraction.dropship_boarding_groups[1]=NONE;
  CHECK(!extraction_regional_transport_bound(1),"regional route admitted without a crew-ready signal");
  extraction.dropship_boarding_groups[1]=0;
  extraction.dropship_call_groups[1]=NONE;
  CHECK(!extraction_regional_transport_bound(1),"regional route admitted without a pickup request signal");
  extraction.dropship_call_groups[1]=1;
  extraction.dropship_landing_groups[1]=NONE;
  CHECK(!extraction_regional_transport_bound(1),"regional route admitted without a safe arrival signal");
  CHECK(!extraction_authored_dropship(0,NONE),"dropship admitted without an authored faction home");
  CHECK(!extraction_authored_dropship(0,0),"another region claimed the named dropship");
  vehicles[228].on_bsp_flags=FLAG(11)|FLAG(0);
  CHECK(!extraction_authored_dropship(0,11),"an ambiguous aircraft home passed regional admission");
  vehicles[228].on_bsp_flags=0;
  CHECK(!extraction_authored_dropship(0,11),"an unassigned aircraft could fall back to the active BSP");
  vehicles[228].on_bsp_flags=FLAG(11);
  names[0].runtime_scenario_datum_index=229;
  CHECK(!extraction_authored_dropship(0,11),"vehicle placement beyond the native block was admitted");
  names[0].runtime_scenario_datum_index=228;
  vehicles[228].name_index=1;
  CHECK(!extraction_authored_dropship(0,11),"a different placement claimed the dropship name");
  vehicles[228].name_index=0;
  palette[0].reference.index=4;
  CHECK(!extraction_authored_dropship(0,11),"non-vehicle tag passed the named dropship check");
  return 0;
 }
 if(!strncmp(case_name,"separate-hubs-",14)) {
  long const parked=control_handles[5];
  enable_factions(FALSE);
  strcpy(names[0].name,"extraction_unsc_deploy");
  strcpy(names[2].name,"extraction_unsc_loadout");
  strcpy(names[9].name,"extraction_covenant_deploy");
  strcpy(names[10].name,"extraction_covenant_debrief");
  names[7].name[0]=names[8].name[0]=0;
  scenario.object_names.count=11;scenario.trigger_volumes.count=7;
  strcpy(volumes[5].name,"extraction_unsc_hub");
  strcpy(volumes[6].name,"extraction_covenant_hub");
  volumes[5].type=volumes[6].type=_scenario_trigger_volume_type_oriented;
  volumes[1].name[0]=0;
  starts[0].position.z=units[0].object.position.z=3.f;
  starts[1].position.z=units[1].object.position.z=-3.f;
  players[1].team_index=units[1].object.owner_team_index=_game_team_covenant;
  scenario.controls=(struct tag_block){7,placed_controls};
  scenario.control_palette=(struct tag_block){1,control_palette};
  control_palette[0].reference.index=99;
  for(i=0;i<7;i++){
   short name=i>=5 ? i+4 : i>=3 ? i+2 : i;
   controls[i].object.name_index=placed_controls[i].object.name_index=name;
   placed_controls[i].device.power_group_index=placed_controls[i].device.position_group_index=NONE;
   names[name].runtime_object_type=_object_type_control;
   names[name].runtime_scenario_datum_index=i;
   placed_controls[i].object.position.z=(i==4||i>=5)?-3.f:3.f;
  }
  if(!strcmp(case_name,"separate-hubs-outside"))placed_controls[5].object.position.z=0.f;
  if(!strcmp(case_name,"separate-hubs-missing"))names[9].name[0]=0;
  if(!strcmp(case_name,"separate-hubs-alias"))names[9].runtime_scenario_datum_index=0;
  if(!strcmp(case_name,"separate-hubs-deferred"))placed_controls[5].object.placement_flags=FLAG(_scenario_object_placement_not_automatic_bit);
  control_handles[5]=NONE; /* auth layout before the other BSP has a live control */
  if(!strncmp(case_name,"separate-hubs-regional-",23)){
   scenario.players.count=3;
   scenario.structure_bsp_references.count=11;
   starts[0].structure_bsp_reference_index=0;
   starts[1].structure_bsp_reference_index=10;
   starts[2].position.z=0.f;
   starts[2].structure_bsp_reference_index=4;
   for(i=0;i<7;i++)
    placed_controls[i].object.on_bsp_flags=(i==4||i>=5)?FLAG(10):FLAG(0);
   if(!strcmp(case_name,"separate-hubs-regional-control"))
    placed_controls[5].object.on_bsp_flags=FLAG(0)|FLAG(10);
   else
    placed_controls[5].object.on_bsp_flags=0;
   if(!strcmp(case_name,"separate-hubs-regional-missing-geometry"))
    fixture_hub_geometry.bsp=NONE;
   if(!strcmp(case_name,"separate-hubs-regional-mixed"))starts[2].position.z=3.f;
   if(!strcmp(case_name,"separate-hubs-regional-unassigned"))starts[1].structure_bsp_reference_index=NONE;
   advance(1);
   if(strcmp(case_name,"separate-hubs-regional-starts")){
    CHECK(!extraction_owns_map(),"invalid regional start ownership admitted");
    return 0;
   }
   CHECK(extraction_owns_map(),"ordinary multiplayer start prevented hub admission");
   CHECK(extraction_player_spawn_bsp(player_handles[0])==0&&
         extraction_player_spawn_bsp(player_handles[1])==10,"faction spawn used the wrong BSP");
   {
    long biped=4;
    short profile=NONE,variant=0;
    CHECK(extraction_player_spawn_profile(player_handles[1],&biped,&profile,&variant)&&biped==4&&profile==1,
          "native default body lost its authored regional faction equipment");
   }
   CHECK(!extraction_player_start_allowed(player_handles[1],&starts[0])&&
         !extraction_player_start_allowed(player_handles[1],&starts[2])&&
         extraction_player_start_allowed(player_handles[1],&starts[1]),"faction start filter escaped the hub");
   control_handles[5]=parked;
   controls[5].device.power_group_index=3;
   controls[5].device.position_group_index=6;
   fixture_unit_bsp=10;
   fixture_control_bsp=0;
   touch(5,1);
   CHECK(!file_count,"a control in another BSP granted gear");
   fixture_unit_bsp=0;
   touch(5,1);
   CHECK(!file_count,"coordinates alone granted access from another BSP");
   fixture_unit_bsp=fixture_control_bsp=10;
   body_region_loaded=TRUE; /* The live guest and terminal share the resident BSP. */
   touch(5,1);
   CHECK(run(1)->phase==_extraction_deployed,"host refused an owned control inside its hub");
   return 0;
  }
  advance(1);
  if(strcmp(case_name,"separate-hubs-control") && strcmp(case_name,"separate-hubs-debrief-auto") &&
     strcmp(case_name,"separate-hubs-report-terminal")){
   CHECK(!extraction_owns_map()&&!file_count,"invalid dual hub admitted");
   return 0;
  }
  CHECK(extraction_owns_map(),"parked faction terminal rejected its authored hub");
  control_handles[5]=parked;
  controls[5].device.power_group_index=3;controls[6].device.power_group_index=4;
  controls[5].device.position_group_index=6;controls[6].device.position_group_index=7;
  units[0].object.position.z=-3.f;touch(5,0);
  CHECK(!file_count&&run(0)->phase!=_extraction_deployed,"wrong faction could deploy at the other hub");
  units[0].object.position.z=3.f;touch(2,0);
  CHECK(run(0)->loadout_seen,"UNSC loadout terminal did not route to stash");
  touch(0,0);touch(5,1);
  CHECK(run(0)->phase==_extraction_deployed&&run(1)->phase==_extraction_deployed,
   "an owned deploy control did not reserve gear at its hub");
  if(!strcmp(case_name,"separate-hubs-report-terminal")){
   struct extraction_run *r=run(0);
   struct gear_record bank;
   int guest_notices;
   extraction.regional_receipt_valid=TRUE;
   pickup(0,1);escape(0);bank=r->gear.record;
   before=local_notices;guest_notices=remote_notices;
   CHECK(!r->report.announced&&strstr(local_notice_history[(local_notices-1)%4],"GEAR BANKED"),"bank and report were announced together");
   advance(1);
   CHECK(r->report.announced&&!r->report_page&&local_notices==before+1&&
    strstr(local_notice_history[(local_notices-1)%4],"REPORT READY"),"settled player was not directed to the existing gear report");
   advance(2);
   CHECK(local_notices==before+1&&remote_notices==guest_notices,"terminal reminder repeated or reached the other player");
   CHECK(!memcmp(&bank,&r->gear.record,sizeof(bank)),"terminal reminder changed the bank");
   return 0;
  }
  units[1].object.position.z=3.f;
  CHECK(!extraction_at_return(run(1),unit_handles[1]),"opposing hub accepted a Covenant return");
  units[1].object.position.z=-3.f;
  pickup(1,1);escape(1);
  CHECK(run(1)->gear.record.count==2,"Covenant hub did not bank the kit and recovered gear");
  if(!strcmp(case_name,"separate-hubs-debrief-auto")){
   struct extraction_run *r=run(1);
   struct gear_record bank=r->gear.record;
   int local_before=local_notices;
   CHECK(strstr(last_remote_notice,"GEAR BANKED"),"Covenant settlement did not announce its bank");
   CHECK(strstr(last_remote_notice,"Debrief available at the hub"),"Covenant bank did not direct this player to the debrief");
   before=remote_notices;
   units[1].object.parent_object_index=dropship_handles[1];
   advance(1);
   CHECK(!r->report.announced&&remote_notices==before,"debrief interrupted the seated passenger");
   units[1].object.parent_object_index=NONE;
   units[1].object.position.z=3.f;
   advance(1);
   CHECK(!r->report.announced&&remote_notices==before,"debrief announced in the opposing hub");
   units[1].object.position.z=-3.f;
   advance(1);
   CHECK(r->report.announced&&r->report_page==1&&remote_notices==before+4&&
    strstr(remote_notice_history[before%4],"P3 | DEBRIEF"),"on-foot faction report did not reach its owner");
   advance(2);
   CHECK(remote_notices==before+4&&local_notices==local_before,"faction debrief repeated or leaked to the other player");
   CHECK(!memcmp(&bank,&r->gear.record,sizeof(bank)),"automatic faction report changed the bank");
   return 0;
  }
  before=remote_notices;
  touch(6,1);
  CHECK(remote_notices==before+4 && strstr(remote_notice_history[before%4],"DEBRIEF"),
   "Covenant operation report did not route to the debrief");
  return 0;
 }
 if(!strcmp(case_name,"faction-hub-clearance")) {
  real_point3d start={0,0,0};
  units[1].object.position=(real_point3d){.55f,0,0};
  CHECK(!player_extraction_start_clear(player_handles[0],5,&start,NONE),"overlapping Elite and Spartan spawn was clear");
  CHECK(!player_extraction_start_clear(player_handles[0],5,&start,0),"unassigned body did not block");
  fixture_unit_bsp=1;
  CHECK(player_extraction_start_clear(player_handles[0],5,&start,0),"different BSP blocked a regional spawn");
  CHECK(!player_extraction_start_clear(player_handles[0],5,&start,1),"same BSP did not block a regional spawn");
  units[1].object.position.x=.65f;
  CHECK(player_extraction_start_clear(player_handles[0],5,&start,1),"non-overlapping neighboring spawn was blocked");
  units[1].object.position=(real_point3d){0,0,2.f};
  CHECK(player_extraction_start_clear(player_handles[0],5,&start,1),"same horizontal coordinates blocked on a different level");
  units[1].object.position.z=0;
  units[1].object.damage_flags=FLAG(_object_dead_bit);
  CHECK(player_extraction_start_clear(player_handles[0],5,&start,1),"dead player blocked a replacement spawn");
  return 0;
 }
 if(!strncmp(case_name,"faction-hub-",12)) {
  enable_factions(FALSE);
  starts[0].position.z=3.f;
  starts[1].position.z=-3.f;
  strcpy(volumes[5].name,"extraction_unsc_hub");
  strcpy(volumes[6].name,"extraction_covenant_hub");
  volumes[5].type=volumes[6].type=_scenario_trigger_volume_type_oriented;
  scenario.trigger_volumes.count=7;
  if(!strcmp(case_name,"faction-hub-overlap"))overlap_hub_starts=TRUE;
  if(!strcmp(case_name,"faction-hub-unpaired"))scenario.trigger_volumes.count=6;
  if(!strcmp(case_name,"faction-hub-shape"))volumes[6].type=0;
  if(!strcmp(case_name,"faction-hub-empty"))starts[1].position.z=0.f;

  CHECK(extraction_player_start_allowed(player_handles[0],&starts[0]),"native first UNSC spawn refused");
  if(strcmp(case_name,"faction-hub-starts")) {
   CHECK(!extraction_owns_map(),"malformed faction hubs admitted");
   return 0;
  }
  CHECK(extraction_owns_map()&&!extraction_player_start_allowed(player_handles[0],&starts[1]),
        "UNSC start overlapped Covenant on the vertically separated placement");
  players[0].team_index=_game_team_covenant;
  CHECK(extraction_player_start_allowed(player_handles[0],&starts[1])&&
        !extraction_player_start_allowed(player_handles[0],&starts[0]),"Covenant respawn ignored faction hub");
  return 0;
 }
 if(!strncmp(case_name,"resupply-profile-",17)) {
  char const *kind=case_name+17;struct scenario_starting_profile *p=&faction_profiles[0];
  boolean reset=strcmp(kind,"additive")!=0;
  scenario.starting_profiles=(struct tag_block){2,faction_profiles};
  p->primary_weapon.weapon.index=1;p->secondary_weapon.weapon.index=NONE;
  firefight.enabled=TRUE;firefight.phase=2;
  units[0].object.body_vitality=.75f;units[0].object.shield_vitality=.5f;
  units[0].unit.grenade_counts[0]=2;units[0].unit.grenade_counts[1]=1;
  p->grenade_counts[0]=1;p->grenade_counts[1]=2;pickup(0,2);
  if(!strcmp(kind,"classic")){
   firefight.enabled=FALSE;
   enabled=FALSE;
  }
  else if(!strcmp(kind,"explicit")){p->starting_health_modifier=.4f;p->starting_shield_modifier=.8f;}
  else if(!strcmp(kind,"shield-only"))p->starting_shield_modifier=1.f;
  else if(!strcmp(kind,"unshielded"))units[0].object.shield_vitality=0;
  else if(!strcmp(kind,"incapacitated")){units[0].object.body_vitality=0;units[0].object.shield_vitality=0;}
  else CHECK(!strcmp(kind,"native")||!strcmp(kind,"additive"),"unknown spawn profile case");
  player_add_equipment(players[0].unit_index,0,reset);
  real body=!strcmp(kind,"classic")||!strcmp(kind,"incapacitated")||!strcmp(kind,"shield-only")?0:!strcmp(kind,"explicit")?.4f:.75f;
  real shield=!strcmp(kind,"classic")||!strcmp(kind,"incapacitated")||!strcmp(kind,"unshielded")?0:!strcmp(kind,"explicit")?.8f:!strcmp(kind,"shield-only")?1.f:.5f;
  CHECK(units[0].object.body_vitality==body&&units[0].object.shield_vitality==shield,"equipment profile erased native vitality, healed a downed body or changed explicit/classic profile semantics");
  CHECK(units[0].unit.grenade_counts[0]==(reset?1:3)&&units[0].unit.grenade_counts[1]==(reset?2:3),"profile reset changed native grenade grants");
  CHECK(units[0].object.damage_flags==0,"profile reset changed death flags");
  CHECK(weapon_get(units[0].unit.weapon_object_indices[0])->definition_index==(reset?1:2),"profile changed native weapon replacement");
  return 0;
 }
 if(!strncmp(case_name,"resupply-",9)) {
  char const *kind=case_name+9;long weapon=pickup(0,1),second=NONE;
  struct weapon_datum *w=weapon_get(weapon);boolean changed=TRUE;
  short count=weapon_count;int notices=local_notices+remote_notices;
  players[1].quit_out_of_game=TRUE;firefight.resupply=TRUE;
  if(!strncmp(kind,"stowed",6))w->object.parent_object_index=NONE;
  if(!strcmp(kind,"battery")||!strcmp(kind,"stowed-battery"))weapon_tag.weapon.magazines.count=0;
  else if(!strcmp(kind,"two-owned")||!strcmp(kind,"mixed-stale")) {
   second=pickup(0,2);count=weapon_count;weapon_get(second)->object.parent_object_index=NONE;
   if(!strcmp(kind,"mixed-stale")){weapon_get(second)->object.owner_player_index=player_handles[1];changed=FALSE;}
  } else if(!strcmp(kind,"transferred")){w->object.parent_object_index=unit_handles[1];changed=FALSE;}
  else if(!strcmp(kind,"dropped")){w->object.parent_object_index=NONE;w->item.flags=0;changed=FALSE;}
  else if(!strcmp(kind,"stowed-owner")){w->object.owner_player_index=player_handles[1];changed=FALSE;}
  else if(!strcmp(kind,"stowed-ground")){w->object.flags|=FLAG(_object_connected_to_map_bit);changed=FALSE;}
  else if(!strcmp(kind,"stowed-unmarked")){w->item.flags&=~FLAG(_item_attached_to_unit_bit);changed=FALSE;}
  else if(!strcmp(kind,"stowed-nonplayer")){w->item.flags&=~FLAG(_item_belongs_to_player_bit);changed=FALSE;}
  else if(!strcmp(kind,"quit")){players[0].quit_out_of_game=TRUE;changed=FALSE;}
  else if(!strcmp(kind,"dead")){units[0].object.damage_flags=FLAG(_object_dead_bit);changed=FALSE;}
  else if(!strcmp(kind,"pending")){units[0].object.damage_flags=FLAG(_object_die_act_of_god_bit);changed=FALSE;}
  else if(!strcmp(kind,"pending-silent")){units[0].object.damage_flags=FLAG(_object_die_act_of_god_silent_bit);changed=FALSE;}
  else if(!strcmp(kind,"pending-no-stats")){units[0].object.damage_flags=FLAG(_object_die_act_of_god_no_statistics_bit);changed=FALSE;}
  else if(!strcmp(kind,"wrong-body")){units[0].unit.player_index=player_handles[1];changed=FALSE;}
  else if(!strcmp(kind,"disabled")){firefight.resupply=FALSE;changed=FALSE;}
  else if(!strcmp(kind,"objective")){weapons[0].flag=TRUE;changed=FALSE;}
  else if(!strcmp(kind,"full")){w->weapon.magazines[0].rounds_total=200;changed=FALSE;}
  else CHECK(!strcmp(kind,"owned")||!strcmp(kind,"stowed"),"unknown resupply case");
  firefight_resupply_players();
  CHECK(weapon_count==count&&!extraction_runs[0].gear.opened,"resupply spawned gear or opened a stash");
  CHECK(w->weapon.magazines[0].rounds_loaded==7,"resupply changed loaded rounds");
  CHECK(weapon_tag.weapon.magazines.count ? w->weapon.age==.25f : w->weapon.age==0.f,"resupply changed ballistic age or failed battery recharge");
  CHECK(w->weapon.magazines[0].rounds_total==(!strcmp(kind,"full")||(changed&&weapon_tag.weapon.magazines.count)?200:63),"resupply changed refused gear or failed valid native reserve refill");
  if(second!=NONE)CHECK(weapon_get(second)->weapon.magazines[0].rounds_total==(changed?200:63),"stowed secondary did not follow authoritative admission");
  CHECK((local_notices+remote_notices>notices)==changed,"resupply notice did not match actual equipment change");
  return 0;
 }
 if(!strcmp(case_name,"ff-objectives")) {
  char const *names[]={"gs_ff_generator_lost","gs_ff_hold","gs_ff_wave_live","gs_ff_wave_clear",
   "gs_ff_round_clear","gs_ff_set_clear","gs_ff_victory","gs_ff_defeat"};
  int changes;
  scenario.device_groups.count=8;scenario.device_groups.address=authored_groups;
  for(int n=0;n<8;n++) {strcpy(authored_groups[n].name,names[n]);device_groups[n].actual_value=0;}
  CHECK(firefight_bind_groups(),"objective setup");
  firefight.phase=2;firefight.wave=1;
  device_groups[1].actual_value=.5f;
  firefight_publish_groups();changes=boarding_changes;firefight_publish_groups();
  CHECK(firefight_input(ff_hold)&&device_group_get_value(2)==1&&changes==boarding_changes,"live or repeated writes");
  firefight.phase=3;firefight_publish_groups();
  CHECK(!device_group_get_value(2)&&device_group_get_value(3)&&!device_group_get_value(4),"ungrouped clear");
  firefight.waves_per_round=2;firefight.rounds_per_set=2;firefight.wave=2;firefight_publish_groups();
  CHECK(device_group_get_value(4)&&!device_group_get_value(5),"round boundary");
  firefight.wave=4;firefight_publish_groups();
  CHECK(device_group_get_value(5),"set boundary");
  device_groups[0].actual_value=.5f;firefight_check_generator(10);firefight_check_generator(11);firefight_publish_groups();
  CHECK(firefight.phase==4&&!firefight.victory&&firefight.deadline==10+5*TICKS_PER_SECOND&&
   strstr(firefight.outcome,"generator")&&device_group_get_value(7)&&!device_group_get_value(6)&&
   !device_group_get_value(3),"generator defeat at final clear");
  firefight.victory=TRUE;firefight_check_generator(12);firefight_publish_groups();
  CHECK(device_group_get_value(6)&&!device_group_get_value(7),"terminal score changed");
  strcpy(authored_groups[1].name,names[0]);CHECK(!firefight_bind_groups(),"ambiguous generator");
  return 0;
 }
 if(!strncmp(case_name,"ff-notice-",10)) {
  int host_before=local_notices,remote_before=remote_notices;char const *message="Firefight: wave cleared - recover and prepare.";
  firefight.wave=2;firefight.phase=2;
  if(!strcmp(case_name,"ff-notice-fallback"))notice_chat_visible=FALSE;
  firefight_notice(message);firefight_equipment_reports();
  CHECK(local_notices==host_before+2&&remote_notices==remote_before+2,"Survival notices lost or duplicated recipients");
  CHECK(strstr(local_notice_history[host_before%4],message)&&strstr(local_notice_history[(host_before+1)%4],"P1 | Firefight wave 2 equipment"),"host Survival report lost shared layout/controller scope");
  CHECK(strstr(remote_notice_history[(remote_before+1)%4],"P3 | Firefight wave 2 equipment"),"remote Survival equipment report lost controller scope");
  CHECK(native_hud_notices==(!strcmp(case_name,"ff-notice-fallback")?2:0),"Survival ignored native fallback or overlapped visible chat");
  if(!strcmp(case_name,"ff-notice-outcome")) {
   firefight.phase=4;firefight_notice("Firefight: victory");
   CHECK(!strcmp(firefight.outcome,"Firefight: victory"),"shared rendering lost the reconnect outcome");
  }
  return 0;
 }
 if(!strcmp(case_name,"ff-opening")) {
  real_point3d origin;
  CHECK(firefight_opening_ready(&origin),"two ready players could not start Survival");
  units[1].object.body_vitality=0.f;
  CHECK(!firefight_opening_ready(&origin),"downed guest allowed the opening to clear native enemies");
  units[1].object.body_vitality=1.f;
  units[1].object.damage_flags=FLAG(_object_die_act_of_god_silent_bit);
  CHECK(!firefight_opening_ready(&origin),"pending death allowed the opening");
  units[1].object.damage_flags=0;
  units[1].unit.player_index=player_handles[0];
  CHECK(!firefight_opening_ready(&origin),"a different player's body allowed the opening");
  units[1].unit.player_index=player_handles[1];
  units[1].object.parent_object_index=unit_handles[0];
  CHECK(!firefight_opening_ready(&origin),"seated guest allowed the on-foot opening");
  units[1].object.parent_object_index=NONE;
  CHECK(firefight_opening_ready(&origin),"recovered guest did not release the opening");
  players[1].quit_out_of_game=TRUE;
  units[1].object.body_vitality=0.f;
  CHECK(firefight_opening_ready(&origin),"disconnected guest blocked the remaining player");
  players[0].quit_out_of_game=TRUE;
  CHECK(!firefight_opening_ready(&origin),"empty game started Survival");
  return 0;
 }
 if(!strncmp(case_name,"ff-wipe-",8)) {
  firefight.enabled=firefight.gear=TRUE;firefight.phase=3;firefight.lives=0;
  memset(firefight.respawn_players,0xff,sizeof(firefight.respawn_players));
  if(!strncmp(case_name,"ff-wipe-final",13)) {
   firefight.phase=3;firefight.lives=1;firefight.wave=3;firefight.deadline=tick;
   units[0].object.damage_flags=FLAG(_object_dead_bit);
   coop_enemies_firefight_player_died(unit_handles[0]);
   CHECK(!firefight_check_defeat(tick)&&!firefight.wipe_deadline,"standing teammate counted as wipe");
   firefight.wave_limit=0;
   CHECK(firefight_wave_clear_ready(tick),"endless wave stalled");
   firefight.wave_limit=4;
   CHECK(firefight_wave_clear_ready(tick),"intermediate wave stalled");
   firefight.wave_limit=3;
   CHECK(!firefight_wave_clear_ready(tick),"final victory cancelled reserved life");
   if(!strcmp(case_name,"ff-wipe-final-quit"))players[0].quit_out_of_game=TRUE;
   else if(!strcmp(case_name,"ff-wipe-final-recycled"))player_handles[0]+=0x10000;
   else {
    units[0].object.damage_flags=0;
    coop_enemies_firefight_player_spawned(player_handles[0]);
   }
   CHECK(!firefight_wave_clear_ready(tick-1)&&firefight_wave_clear_ready(tick),"final wave deadline or release failed");
   firefight.phase=4;
   CHECK(!firefight_wave_clear_ready(tick),"finished game awarded twice");
   return 0;
  }
  if(!strcmp(case_name,"ff-wipe-empty")) {
   players[0].quit_out_of_game=players[1].quit_out_of_game=TRUE;
   CHECK(!firefight_check_defeat(tick)&&firefight.wipe_deadline==NONE,"vacant room advanced the wave");
   tick+=300;
   CHECK(!firefight_check_defeat(tick)&&firefight.wipe_deadline==NONE,"vacancy triggered a defeat timer");
   players[1].quit_out_of_game=FALSE;
   CHECK(!firefight_check_defeat(++tick)&&!firefight.wipe_deadline,"returning survivor did not release the wave");
   return 0;
  }
  if(!strcmp(case_name,"ff-wipe-living")) {
   units[1].object.damage_flags=FLAG(_object_dead_bit);
   CHECK(!firefight_check_defeat(tick)&&!firefight.wipe_deadline,"living survivor blocked ordinary wave completion");return 0;
  }
  if(!strcmp(case_name,"ff-wipe-owner")) {
   units[0].unit.player_index=player_handles[1];units[1].object.damage_flags=FLAG(_object_dead_bit);
   CHECK(!firefight_check_defeat(tick)&&firefight.wipe_deadline,"orphaned unit authorized completion");return 0;
  }
  if(!strcmp(case_name,"ff-wipe-paid")||!strcmp(case_name,"ff-wipe-recycled")) {
   firefight.lives=1;
   units[0].object.damage_flags=units[1].object.damage_flags=FLAG(_object_dead_bit);
   coop_enemies_firefight_player_died(unit_handles[0]);coop_enemies_firefight_player_died(unit_handles[1]);
   CHECK(!firefight.lives&&firefight.respawn_players[0]==player_handles[0],"last life did not reserve its actual player");
   if(!strcmp(case_name,"ff-wipe-recycled")) {
    player_handles[0]+=0x10000;units[0].unit.player_index=player_handles[0];
    CHECK(!coop_enemies_firefight_can_spawn(player_handles[0])&&coop_enemies_firefight_out_of_lives(),"recycled player inherited a paid respawn");return 0;
   }
   CHECK(!firefight_check_defeat(tick)&&firefight.wipe_deadline,"cleared wave could finish before the paid respawn");
   CHECK(coop_enemies_firefight_can_spawn(player_handles[0])&&!coop_enemies_firefight_can_spawn(player_handles[1]),"waiting wave denied its paid spawn or granted a free one");
   tick+=120;CHECK(!firefight_check_defeat(tick)&&firefight.wipe_deadline&&coop_enemies_firefight_can_spawn(player_handles[0]),"paid respawn wait became a timed defeat");
   unit_handles[0]+=0x10000;players[0].unit_index=unit_handles[0];units[0].object.damage_flags=0;units[0].object.body_vitality=1.f;
   coop_enemies_firefight_player_spawned(player_handles[0]);
   CHECK(firefight.respawn_players[0]==NONE&&!firefight_check_defeat(++tick)&&!firefight.wipe_deadline,"new living paid body did not release progression");return 0;
  }
  medical_setting=TRUE;extraction_reset();
  for(i=0;i<2;i++) {
   if(!strcmp(case_name,"ff-wipe-pending"))units[i].object.damage_flags=FLAG(_object_die_act_of_god_bit);
   else {units[i].object.body_vitality=-.1f;CHECK(extraction_medical_lethal(unit_handles[i]),"native living casualty setup failed");}
   coop_enemies_firefight_player_died(unit_handles[i]);
  }
  CHECK(!firefight_check_defeat(tick)&&firefight.wipe_deadline,"team unable to act advanced the cleared wave");
  tick+=120;CHECK(!firefight_check_defeat(tick),"living casualties became a premature defeat");
  if(!strcmp(case_name,"ff-wipe-eliminated")) {
   for(i=0;i<2;i++) {units[i].object.damage_flags=FLAG(_object_dead_bit);coop_enemies_firefight_player_died(unit_handles[i]);}
   CHECK(!firefight_check_defeat(tick)&&firefight.wipe_deadline==tick+90,"downed wait shortened the true elimination grace");
   CHECK(!firefight_check_defeat(tick+89)&&firefight_check_defeat(tick+90),"native elimination delay changed");
  } else {
   units[0].object.damage_flags=0;units[0].object.body_vitality=.25f;
   CHECK(!firefight_check_defeat(++tick)&&!firefight.wipe_deadline,"standing native survivor did not resume progression");
  }
  CHECK(!firefight.victory&&coop_enemies_firefight_outcome()==0,"waiting state invented successful rewards");return 0;
 }
 if(!strncmp(case_name,"squad-",6)) {
  extraction_reset();
  names[3].name[0]=names[4].name[0]=names[5].name[0]=names[6].name[0]=names[7].name[0]=names[8].name[0]=0;
  scenario.object_names.count=11;
  for(i=0;i<2;i++) {
   snprintf(names[9+i].name,32,"extraction_squad_%02d",i+1);
   controls[5+i].object.name_index=9+i;controls[5+i].device.position_group_index=10;controls[5+i].device.power_group_index=11;
   snprintf(squad_scripts[i].name,32,"forerunner_squad_%02d_complete",i+1);
   squad_scripts[i].return_type=_hs_type_void;squad_scripts[i].script_type=_hs_script_continuous;
   snprintf(squad_scripts[2+i].name,32,"forerunner_squad_%02d_aborted",i+1);
   squad_scripts[2+i].return_type=_hs_type_void;squad_scripts[2+i].script_type=_hs_script_continuous;
  }
  device_groups[11].actual_value=1;scenario.hs_scripts.count=4;scenario.hs_scripts.address=squad_scripts;
  if(!strcmp(case_name,"squad-return-roam")) {
   strcpy(squad_scripts[4].name,"forerunner_extraction_complete");
   squad_scripts[4].script_type=_hs_script_dormant;squad_scripts[4].return_type=_hs_type_void;
   scenario.hs_scripts.count++;
  }
  if(!strcmp(case_name,"squad-operation-begin")) {
   for(i=0;i<2;i++) {
    snprintf(squad_scripts[4+i].name,32,"forerunner_squad_%02d_begin",i+1);
    squad_scripts[4+i].return_type=_hs_type_void;squad_scripts[4+i].script_type=_hs_script_continuous;
   }
   scenario.hs_scripts.count=6;
  }
  if(!strcmp(case_name,"squad-reconnect-deferred-escrow-account")||strstr(case_name,"squad-reconnect-deferred-escrow-auto-"))strcpy(names[2].name,"extraction_debrief");
  if(!strcmp(case_name,"squad-duplicate"))strcpy(names[10].name,names[9].name);
  if(!strcmp(case_name,"squad-alias"))control_handles[6]=control_handles[5];
  if(!strcmp(case_name,"squad-missing"))control_handles[6]=NONE;
  if(!strcmp(case_name,"squad-objective-text")) {
   static wchar_t const words[]=L"Coast patrol\0Visit the pass.\0Return the cargo.";
   static struct hud_state_message_element lines[]={{0,13},{0,16},{0,18}};
   static struct hud_state_message_definition rows[]={
    {.name="sq01_title",.element_count=1},
    {.name="sq01_brief",.element_count=1,.text_start_index=13,.element_start_index=1},
    {.name="delivery",.element_count=1,.text_start_index=29,.element_start_index=2}};
   char out[25];
   for(i=0;i<3;i++)lines[i].type=_hud_message_type_text;
   scenario.hud_messages.index=3;
   notice_text.text_data=(struct tag_data){sizeof(words),(void*)words};
   notice_text.elements=(struct tag_block){3,lines};notice_text.messages=(struct tag_block){3,rows};
   strcpy(rows[2].name,"sq01_title");
   CHECK(!hud_messaging_named_notice("sq01_title",out,sizeof(out))&&!out[0],"duplicate title accepted");
   strcpy(rows[2].name,"delivery");
   CHECK(!hud_messaging_named_notice("sq01_title",out,12)&&!out[0],"title silently truncated");
  }
  if(!strncmp(case_name,"squad-objective-",16)) {
   scenario.device_groups.count=10;scenario.device_groups.address=authored_groups;
   strcpy(authored_groups[8].name,"extraction_squad_01_ready");strcpy(authored_groups[9].name,"extraction_squad_02_ready");
   device_groups[8].actual_value=device_groups[9].actual_value=1;
   if(!strcmp(case_name,"squad-objective-alias"))controls[5].device.power_group_index=8;
   if(!strcmp(case_name,"squad-objective-duplicate"))strcpy(authored_groups[9].name,authored_groups[8].name);
  }
  advance(1);
  if(!strcmp(case_name,"squad-duplicate")||!strcmp(case_name,"squad-alias")||!strcmp(case_name,"squad-missing")||
   !strcmp(case_name,"squad-objective-alias")||!strcmp(case_name,"squad-objective-duplicate")) {
   CHECK(!extraction_owns_map(),"ambiguous or missing squad terminal admitted");return 0;
  }
  CHECK(extraction_owns_map(),"valid squad hub refused");
  for(i=0;i<2;i++)players[i].team_index=units[i].object.owner_team_index=_game_team_player;
  if(!strncmp(case_name,"squad-radio-",12)) {
   short private0=extraction_voice_group(NONE,0),private1=extraction_voice_group(NONE,1);
   CHECK(private0!=private1&&private0>=2+EXTRACTION_SQUADS&&private1<=255,"unknown radio groups collide");
   CHECK(extraction_voice_group(player_handles[0],0)==0&&extraction_voice_group(player_handles[1],1)==0,"unsquadded UNSC radio missing");
   if(!strcmp(case_name,"squad-radio-state")) {
    extraction.bound=FALSE;CHECK(extraction_voice_group(player_handles[0],0)==private0,"unbound operation broadcast TEAM voice");extraction.bound=TRUE;
    extraction.admitted=FALSE;CHECK(extraction_voice_group(player_handles[0],0)==NONE,"rejected classic map lost legacy radio");extraction.admitted=TRUE;
    connection=_game_connection_network_client;CHECK(extraction_voice_group(player_handles[0],0)==NONE,"client authored voice authority");connection=_game_connection_network_server;
    CHECK(extraction_voice_group(NONE,-1)==NONE&&extraction_voice_group(NONE,HALO_PORT_MAXIMUM_NETWORK_MACHINES)==NONE,"invalid machine got a radio group");return 0;
   }
   if(!strcmp(case_name,"squad-radio-faction")) {
    players[1].team_index=_game_team_covenant;
    CHECK(extraction_voice_group(player_handles[1],1)==1,"Covenant fallback shared UNSC radio");return 0;
   }
   touch(5,0);touch(!strcmp(case_name,"squad-radio-separate")?6:5,1);
   CHECK(extraction_voice_group(player_handles[0],0)==2,"joined squad lost its host-owned radio label");
   CHECK(extraction_voice_group(player_handles[1],1)==(!strcmp(case_name,"squad-radio-separate")?3:2),"radio labels crossed authoritative memberships");
   if(!strcmp(case_name,"squad-radio-restored")) {
    extraction_restored();advance(1);
    CHECK(extraction_voice_group(player_handles[0],0)==private0&&extraction_voice_group(player_handles[1],1)==private1,"restored operation broadcast former squad radio");
   } else if(!strcmp(case_name,"squad-radio-recycled")) {
    player_handles[0]+=0x10000;
    CHECK(extraction_voice_group(player_handles[0],0)==0,"recycled player inherited previous squad radio");
   } else if(!strcmp(case_name,"squad-radio-dead")) {
    units[0].object.damage_flags=FLAG(_object_dead_bit);
    CHECK(extraction_voice_group(player_handles[0],0)==2,"death erased trusted squad radio membership");
   } else if(!strcmp(case_name,"squad-radio-leave")) {
    touch(5,0);CHECK(extraction_voice_group(player_handles[0],0)==0,"departed member retained private squad radio");
   }
   return 0;
  }
  if(!strcmp(case_name,"squad-reconnect-settlement-order")||
     !strncmp(case_name,"squad-reconnect-deferred-escrow",31)) {
   boolean deferred=strcmp(case_name,"squad-reconnect-settlement-order")!=0;
   boolean stale=!strcmp(case_name,"squad-reconnect-deferred-escrow-stale");
   boolean reported=!strcmp(case_name,"squad-reconnect-deferred-escrow-reported");
   byte recovered[GEAR_ID_BYTES];
   boolean churn=!strcmp(case_name,"squad-reconnect-deferred-escrow-churn");
   struct extraction_run newcomer={0};
   int i;

   delta_session=TRUE;
   if(reported) touch(5,0);
   touch(5,1);touch(0,1);a=pickup(1,2);
   if(reported) { touch(0,0);pickup(0,1);escape(0); }
   units[1].object.position.x=20;touch(1,1);advance(300);
   publish_failure=TRUE;units[1].object.position.x=0;advance(1);
   CHECK(run(1)->phase==_extraction_settling&&!weapon_try_and_get(a)&&!squad_wakes[0],
         "reconnect fixture did not reach durable escape escrow");
   if(strstr(case_name,"-auto-")) {
    boolean proof_lost=strstr(case_name,"-proof")!=NULL;
    boolean outage=strstr(case_name,"-outage")!=NULL;
    if(proof_lost) verified=FALSE; else remote_account[0]++;
    int prior=remote_notices;
    publish_failure=outage;advance(31);
    CHECK(remote_notices-prior<=4,"receipt check exceeded notice history");
    for(i=prior;i<remote_notices;i++)
     CHECK(!strstr(remote_notice_history[i%4],"GEAR BANKED")&&!strstr(remote_notice_history[i%4],"MISSION COMPLETE"),
           "automatic settlement sent a personal bank receipt to the wrong player");
    CHECK(!run(1)->gear.opened&&run(1)->phase==_extraction_hub&&!run(1)->report.ready&&
          !run(1)->squad_operation,"automatic retry left old account state on the player");
    publish_failure=FALSE;
    if(proof_lost) verified=TRUE; else remote_account[0]--;
    touch(2,1);advance(1);
    CHECK(run(1)->gear.record.count==1&&squad_wakes[0]==1&&!squad_aborts[0],
          "original account lost the automatic settlement");
    extraction_reset();return 0;
   }
   if(!strcmp(case_name,"squad-reconnect-deferred-escrow-account")) {
    byte previous[GEAR_ID_BYTES];
    memcpy(previous,run(1)->owner,sizeof(previous));
    remote_account[0]++;touch(2,1);
    CHECK(!run(1)->gear.opened||memcmp(previous,run(1)->owner,sizeof(previous)),
          "new account still using previous owner's session");
    CHECK(run(1)->phase==_extraction_hub&&!run(1)->gear.record.count&&
          !run(1)->squad_operation&&!run(1)->report.ready,"new account inherited the previous escape");
    publish_failure=FALSE;
    remote_account[0]--;touch(2,1);advance(1);
    CHECK(run(1)->gear.record.count==1&&squad_wakes[0]==1&&!squad_aborts[0],
          "returning owner lost escrow or its squad completion");
    touch(2,1);advance(1);
    CHECK(run(1)->gear.record.count==1&&squad_wakes[0]==1,"repeated debrief duplicated settlement");
    extraction_reset();return 0;
   }
   if(churn) {
    newcomer.squad=1;
    for(i=0;i<2*NUMBEROF(extraction.squad_choices);i++) {
     memset(newcomer.owner,96+i,sizeof(newcomer.owner));
     extraction_remember_squad(&newcomer,0);
    }
    CHECK(extraction_squad_choice(run(1)->owner),"churn erased a live squad member before escrow");
   }
   if(deferred) {
    players[1].quit_out_of_game=TRUE;advance(1);
    CHECK(!run(1)->gear.opened&&squad_wakes[0]==reported&&!squad_aborts[0],
          "failed escrow close changed the verified squad outcome");
    if(churn) {
     for(i=0;i<2*NUMBEROF(extraction.squad_choices);i++) {
      memset(newcomer.owner,32+i,sizeof(newcomer.owner));
      extraction_remember_squad(&newcomer,0);
     }
     CHECK(extraction_squad_choice(newcomer.owner),"new preference was not remembered during churn");
    }
    players[1].quit_out_of_game=FALSE;
   }

   publish_failure=FALSE;
   player_handles[1]+=0x10000;units[1].unit.player_index=player_handles[1];
   unit_handles[1]+=0x10000;players[1].unit_index=unit_handles[1];
   if(stale) {
    touch(5,0);touch(0,0);
    CHECK(run(0)->squad_operation==2,"fixture did not start a newer operation");
    touch(2,1);
    CHECK(run(1)->gear.record.count==1&&!extraction.squads[0].banked,
          "older escrow receipt completed the current operation");
    units[0].object.damage_flags=FLAG(_object_dead_bit);advance(1);
    CHECK(!squad_wakes[0]&&squad_aborts[0]==1,"old receipt hid the new operation's loss");
    extraction_reset();return 0;
   }
   touch(0,1);
   if(reported) {
    CHECK(run(1)->phase==_extraction_deployed&&run(1)->squad_operation==2&&
          run(1)->gear.record.reserved_count==1,"reported squad blocked escrow recovery and redeployment");
    advance(1);CHECK(squad_wakes[0]==1&&!squad_aborts[0],"reopened escrow repeated a reported completion");
    extraction_reset();return 0;
   }
   CHECK(run(1)->phase==_extraction_hub&&run(1)->gear.record.phase==_gear_idle&&
         run(1)->gear.record.count==1&&extraction.squads[0].operation==1&&!squad_wakes[0],
         "reconnect started a new operation before reporting the prior escape");
   memcpy(recovered,run(1)->gear.record.items[0].id,sizeof(recovered));

   advance(1);
   CHECK(squad_wakes[0]==1&&!squad_aborts[0],"reconnect lost its settled operation callback");
   touch(0,1);
   CHECK(run(1)->phase==_extraction_deployed&&run(1)->squad_operation==2&&
         run(1)->gear.record.reserved_count==1&&
         !memcmp(recovered,run(1)->gear.record.reserved[0].id,sizeof(recovered)),
         "reconnect could not redeploy the exact banked item after the callback");
   if(!strcmp(case_name,"squad-reconnect-deferred-escrow-repeat")) {
    byte second_run[GEAR_ID_BYTES];
    unsigned long balance=run(1)->gear.record.credits;
    CHECK(run(1)->gear.record.extractions==1,"first recovery counted incorrectly");
    memcpy(second_run,run(1)->gear.run,sizeof(second_run));
    units[1].object.position.x=20;touch(1,1);advance(300);
    CHECK(run(1)->phase==_extraction_ready,"second signal failed");
    publish_failure=TRUE;units[1].object.position.x=0;advance(1);
    CHECK(run(1)->phase==_extraction_settling,"second escrow failed");
    players[1].quit_out_of_game=TRUE;advance(1);
    CHECK(!run(1)->gear.opened&&squad_wakes[0]==1&&!squad_aborts[0],"second outage completed early");
    players[1].quit_out_of_game=FALSE;publish_failure=FALSE;
    player_handles[1]+=0x10000;units[1].unit.player_index=player_handles[1];
    unit_handles[1]+=0x10000;players[1].unit_index=unit_handles[1];
    touch(2,1);advance(60);
    CHECK(run(1)->gear.record.extractions==2&&run(1)->gear.record.credits==balance+GEAR_EXTRACTION_CREDITS,
          "second recovery did not pay exactly once");
    players[1].quit_out_of_game=TRUE;advance(1);
    CHECK(!run(1)->gear.opened,"settled account remained open");
    players[1].quit_out_of_game=FALSE;touch(2,1);advance(60);
    CHECK(run(1)->gear.record.extractions==2&&run(1)->gear.record.credits==balance+GEAR_EXTRACTION_CREDITS,
          "reopening the settled account changed the reward");
    CHECK(run(1)->gear.record.count==1&&!memcmp(second_run,run(1)->gear.record.settled_run,sizeof(second_run))&&
          !memcmp(recovered,run(1)->gear.record.items[0].id,sizeof(recovered)),
          "second receipt lost or duplicated the redeployed item");
    CHECK(squad_wakes[0]==2&&!squad_aborts[0],"expected one callback per operation");
   }
   extraction_reset();return 0;
  }
  if(!strncmp(case_name,"squad-reconnect",15)) {
   delta_session=TRUE;
   touch(5,1);
   CHECK(run(1)->squad==0,"initial verified squad choice refused");
   if(!strcmp(case_name,"squad-reconnect-leave")) {
    touch(5,1);
    CHECK(run(1)->squad==NONE,"explicit squad leave refused");
   } else {
    touch(0,1); pickup(1,2); escape(1); touch(0,1);
    CHECK(run(1)->gear.record.reserved_count==1,"prior run did not put a real item at risk");
   }
   players[1].quit_out_of_game=TRUE; advance(1);
   CHECK(!run(1)->gear.opened,"departed member kept their gear lock");
   player_handles[1]+=0x10000; units[1].unit.player_index=player_handles[1];
   players[1].quit_out_of_game=FALSE; advance(1);
   CHECK(run(1)->squad==NONE,"new slot inherited live squad state");
   if(!strcmp(case_name,"squad-reconnect-reset")) { extraction_reset(); advance(1); }
   if(!strcmp(case_name,"squad-reconnect-reset")||!strcmp(case_name,"squad-reconnect-leave")) {
    touch(0,1); CHECK(run(1)->phase==_extraction_hub&&run(1)->squad==NONE,"cleared choice returned");return 0;
   }
   if(!strcmp(case_name,"squad-reconnect-owner")) {
    verified=FALSE;touch(0,1);
    CHECK(run(1)->squad==NONE&&run(1)->phase==_extraction_hub,"unbound reconnect recovered squad");
    verified=TRUE;remote_account[0]++;
    touch(0,1);
    CHECK(run(1)->squad==NONE&&run(1)->phase==_extraction_hub,"new owner inherited remembered squad");
    remote_account[0]--;
   } else if(!strcmp(case_name,"squad-reconnect-faction")) {
    players[1].team_index=units[1].object.owner_team_index=_game_team_covenant;
    touch(0,1);
    CHECK(run(1)->squad==NONE&&run(1)->phase==_extraction_hub,"opposing faction recovered squad");
    players[1].team_index=units[1].object.owner_team_index=_game_team_player;
   } else if(!strcmp(case_name,"squad-reconnect-full")) {
    active_players=8;
    for(i=2;i<8;i++) {players[i].team_index=_game_team_player;run(i)->player=player_handles[i];run(i)->squad=0;}
    touch(0,1);
    CHECK(run(1)->squad==NONE&&run(1)->phase==_extraction_hub,"remembered choice overfilled the squad");
    active_players=2;
   } else if(!strcmp(case_name,"squad-reconnect-active")) {
    touch(5,0);touch(0,0);
    CHECK(run(0)->phase==_extraction_deployed,"remaining squad member did not deploy");
    touch(0,1);
    CHECK(run(1)->squad==NONE&&run(1)->phase==_extraction_hub,"reconnected player entered active operation");
    escape(0);
   }
   touch(0,1);
   CHECK(run(1)->squad==0&&run(1)->phase==_extraction_deployed&&run(1)->squad_operation,
    "verified owner could not redeploy with their remembered squad");
   CHECK(!run(1)->gear.record.reserved_count&&!run(1)->gear.record.count,"reconnect returned gear lost on disconnect");
   return 0;
  }
  touch(0,0);CHECK(run(0)->phase==_extraction_hub&&!weapon_count,"ungrouped player deployed without squad selection");
  if(!strcmp(case_name,"squad-capacity")) {
   active_players=7;
   /* Membership capacity only: six bounded existing players, not six real accounts or banks. */
   for(i=1;i<7;i++) {players[i].team_index=_game_team_player;players[i].local_player_index=NONE;run(i)->player=player_handles[i];run(i)->squad=0;}
   touch(5,0);CHECK(run(0)->squad==NONE,"seventh member admitted");
   touch(6,0);CHECK(run(0)->squad==1,"independent squad blocked by full squad");
   players[6].quit_out_of_game=TRUE;touch(5,0);CHECK(run(0)->squad==0,"departed player retained a live membership slot");return 0;
  }
  if(!strcmp(case_name,"squad-state")) {
   units[0].object.position.x=20;touch(5,0);CHECK(run(0)->squad==NONE,"field squad join");units[0].object.position.x=0;
   units[0].object.parent_object_index=dropship_handles[0];touch(5,0);CHECK(run(0)->squad==NONE,"seated squad join");units[0].object.parent_object_index=NONE;
   device_groups[11].actual_value=0;touch(5,0);CHECK(run(0)->squad==NONE,"unpowered squad join");device_groups[11].actual_value=1;
   connection=_game_connection_network_client;touch(5,0);CHECK(run(0)->squad==NONE,"client chose authoritative membership");connection=_game_connection_network_server;return 0;
  }
  touch(5,0);CHECK(run(0)->squad==0&&!control_updates[5],"squad choice missing or shared native switch toggled");
  if(!strcmp(case_name,"squad-identity")) {
   verified=FALSE;touch(5,1);CHECK(run(1)->squad==NONE,"unverified remote identity joined");return 0;
  }
  if(!strcmp(case_name,"squad-faction")) {
   players[1].team_index=units[1].object.owner_team_index=_game_team_covenant;
   touch(5,1);CHECK(run(1)->squad==NONE,"opposing factions joined one squad");touch(6,1);CHECK(run(1)->squad==1,"opposing independent squad refused");return 0;
  }
  if(!strcmp(case_name,"squad-operation-begin")) {
   touch(5,1);CHECK(run(1)->squad==0,"existing squad selection failed");
   fail_write=TRUE;touch(0,0);
   CHECK(run(0)->phase==_extraction_hub&&!squad_begins[0],"failed reservation started mission setup");
   fail_write=FALSE;advance(120);
   touch(0,0);
   CHECK(run(0)->phase==_extraction_deployed&&squad_begins[0]==1&&!squad_begins[1],
    "first confirmed deployment did not wake its own setup");
   strcpy(extraction.squads[0].task,"Active stage");
   touch(0,1);advance(1);
   CHECK(!strcmp(extraction.squads[0].task,"Active stage"),"second deployment reset current task");
   CHECK(run(1)->phase==_extraction_deployed&&squad_begins[0]==1,"another member restarted the active squad");
   escape(0);escape(1);
   CHECK(squad_wakes[0]==1&&!squad_wakes[1],"setup interfered with independent settlement");
   touch(6,1);touch(0,1);
   CHECK(run(1)->phase==_extraction_deployed&&squad_begins[1]==1,"independent squad could not begin");
   touch(0,0);
   CHECK(!extraction.squads[0].task[0],"redeployment retained previous task");
   CHECK(run(0)->squad_operation==2&&squad_begins[0]==2&&squad_begins[1]==1,
    "redeployment did not rearm only the returning squad");
   return 0;
  }
  if (!strcmp(case_name, "squad-join-active")) {
   touch(0, 0);
   CHECK(run(0)->phase == _extraction_deployed, "first squad did not deploy");
   touch(5, 1);
   CHECK(run(1)->squad == NONE, "hub player joined an active squad");
   touch(0, 1);
   CHECK(run(1)->phase == _extraction_hub, "late join inherited a deployment");
   touch(6, 1);
   CHECK(run(1)->squad == 1, "active operation locked another squad");
   escape(0);
   CHECK(run(0)->phase == _extraction_returned, "first squad could not settle");
   touch(5, 1);
   CHECK(run(1)->squad == 0, "finished squad did not accept a member");
   touch(0, 0);
   touch(0, 1);
   CHECK(run(0)->phase == _extraction_deployed && run(1)->phase == _extraction_deployed &&
    run(0)->squad_operation == 2 && run(1)->squad_operation == 2,
    "members selected before departure could not deploy in sequence");
   return 0;
  }
  if(!strcmp(case_name,"squad-leave")) {
   touch(5,0);CHECK(run(0)->squad==NONE&&run(0)->gear.record.phase==_gear_idle,"leave changed gear ownership or retained membership");return 0;
  }
  if(!strncmp(case_name,"squad-radio-cue",15)) {
   long sound=91;
   CHECK(!extraction_script_radio("ordinary_radio",sound),"ordinary sound script intercepted");
   CHECK(extraction_script_radio("forerunner_squad_01_radio",sound)&&!private_radio_calls,"undeployed radio");
   touch(strstr(case_name,"shared")?5:6,1);touch(0,0);touch(0,1);
   if(strstr(case_name,"local"))players[1].local_player_index=1;
   if(strstr(case_name,"remote-mixed")){active_players=3;players[2].local_player_index=NONE;}
   if(strstr(case_name,"owner"))profile=FALSE;
   if(strstr(case_name,"client"))connection=_game_connection_network_client;
   if(strstr(case_name,"invalid"))sound=NONE;
   if(strstr(case_name,"full"))radio_queue_full=TRUE;
   if(strstr(case_name,"remote"))extraction_script_radio("forerunner_squad_02_radio",sound);
   else extraction_script_radio("forerunner_squad_01_radio",sound);
   if(!strcmp(case_name,"squad-radio-cue-loop")) {
    CHECK(private_radio_calls==1&&private_radio_played==1&&!private_radio_remote,"host radio broadcast");
    extraction_script_radio("forerunner_squad_02_radio",sound);
    CHECK(private_radio_calls==2&&private_radio_played==1&&private_radio_remote==1,"remote radio heard on host or missing");
   } else if(strstr(case_name,"shared")) {
    CHECK(private_radio_calls==1&&private_radio_played==1&&private_radio_remote==(!strstr(case_name,"local")),"same squad local/remote duplicate audio");
   } else CHECK(!private_radio_calls&&!private_radio_played&&!private_radio_remote,"private radio escaped eligible machine scope");
   for(i=0;i<8;i++)CHECK(!list_used[i],"radio list leaked");
   return 0;
  }
  if(!strncmp(case_name,"squad-notice",12)) {
   int before_local,before_remote;long list;
   notice_text.text_data=(struct tag_data){sizeof(authored_notice),authored_notice};
   notice_text.elements=(struct tag_block){1,&notice_element};
   notice_text.messages=(struct tag_block){1,&notice_message};
   scenario.hud_messages.index=3;notice_element.data=(byte)(wcslen(authored_notice)+1);
   CHECK(!extraction_script_notice("ordinary_notice",0),"ordinary message script intercepted");
   before_local=local_notices;before_remote=remote_notices;
   CHECK(extraction_script_notice("forerunner_squad_01_notice",0)&&local_notices==before_local&&remote_notices==before_remote,"undeployed squad received notice");
   touch(!strcmp(case_name,"squad-notice-shared")?5:6,1);touch(0,0);touch(0,1);
   before_local=local_notices;before_remote=remote_notices;
   if(!strcmp(case_name,"squad-notice-policy"))authored_player_actions=FALSE;
   if(!strcmp(case_name,"squad-notice-owner"))profile=FALSE;
   if(!strcmp(case_name,"squad-notice-death"))units[0].object.damage_flags=FLAG(_object_die_act_of_god_bit);
   if(!strcmp(case_name,"squad-notice-epoch"))run(0)->squad_operation++;
   if(!strcmp(case_name,"squad-notice-client"))connection=_game_connection_network_client;
   if(!strcmp(case_name,"squad-notice-restored"))extraction_restored();
   if(!strcmp(case_name,"squad-notice-storage"))list_allocation_failure=TRUE;
   if(!strcmp(case_name,"squad-notice-text"))authored_notice[2]=0x100;
   if(!strcmp(case_name,"squad-notice-icon"))notice_element.type=_hud_message_type_icon;
   if(!strcmp(case_name,"squad-notice-bounds"))notice_text.text_data.size=2;
   if(!strcmp(case_name,"squad-notice-termination"))authored_notice[notice_element.data-1]='x';
   if(!strcmp(case_name,"squad-notice-long")){wmemset(authored_notice,L'x',128);authored_notice[128]=0;notice_element.data=129;}
   if(!strcmp(case_name,"squad-notice-index"))notice_message.element_start_index=1;
   CHECK(extraction_script_notice("forerunner_squad_01_notice",0),"reserved notice not handled");
   if(!strcmp(case_name,"squad-notice-loop")||!strcmp(case_name,"squad-notice-shared")) {
    CHECK(local_notices==before_local+1&&strstr(local_notice_history[before_local%4],"P1 | Squad 01: recover technology."),"local squad cue missing");
    CHECK(remote_notices==before_remote+(!strcmp(case_name,"squad-notice-shared")),"squad cue crossed recipients");
    if(!strcmp(case_name,"squad-notice-loop")) {
     extraction_script_notice("forerunner_squad_02_notice",0);
     CHECK(local_notices==before_local+1&&remote_notices==before_remote+1,"remote squad cue not isolated");
    }
   } else CHECK(local_notices==before_local&&remote_notices==before_remote,"invalid notice or unauthorized participant received text");
   for(i=0;i<8;i++)CHECK(!list_used[i],"squad notice leaked native object list");
   return 0;
  }
  if(!strncmp(case_name,"squad-query",11)) {
   long list=42;short j;
   CHECK(!extraction_script_players("ordinary_players",&list)&&list==42,"ordinary static script intercepted");
   CHECK(extraction_script_players("forerunner_squad_01_players",&list)&&list==NONE,"undeployed members exposed to objective");
   touch(!strcmp(case_name,"squad-query-storage")?5:6,1);touch(0,0);touch(0,1);
   CHECK(run(0)->phase==_extraction_deployed&&run(1)->phase==_extraction_deployed,"query participants not deployed");
   if(!strcmp(case_name,"squad-query-storage")) {
    list_failure_at=2;extraction_script_players("forerunner_squad_01_players",&list);CHECK(list==NONE,"partial player list escaped reference exhaustion");
    for(j=0;j<8;j++)CHECK(!list_used[j],"partial query list leaked");
    list_failure_at=0;list_allocation_failure=TRUE;extraction_script_players("forerunner_squad_01_players",&list);CHECK(list==NONE,"allocation failure exposed participants");return 0;
   }
   if(!strcmp(case_name,"squad-query-policy")) {
    authored_player_actions=FALSE;extraction_script_players("forerunner_squad_01_players",&list);CHECK(list==NONE&&extraction.squad_script_warning,"legacy follower policy accepted for scoped mission");authored_player_actions=TRUE;
   }
   CHECK(extraction_script_players("forerunner_squad_01_players",&list)&&list!=NONE&&list_players[list]&&list_sizes[list]==1&&list_units[list][0]==unit_handles[0],"squad query crossed ownership or lost provenance");object_list_delete(list);
   if(!strcmp(case_name,"squad-query-state")) {
    units[0].object.damage_flags=FLAG(_object_die_act_of_god_silent_bit);extraction_script_players("forerunner_squad_01_players",&list);CHECK(list!=NONE&&!list_sizes[list],"pending death advanced objective");object_list_delete(list);units[0].object.damage_flags=0;
    player_handles[0]+=0x10000;extraction_script_players("forerunner_squad_01_players",&list);CHECK(list!=NONE&&!list_sizes[list],"recycled player inherited objective membership");object_list_delete(list);player_handles[0]-=0x10000;
    profile=FALSE;extraction_script_players("forerunner_squad_01_players",&list);CHECK(list!=NONE&&!list_sizes[list],"unverified owner advanced objective");object_list_delete(list);profile=TRUE;
   }
   escape(0);extraction_script_players("forerunner_squad_01_players",&list);CHECK(list!=NONE&&list_sizes[list]==1,"durably returned participant absent from callback query");object_list_delete(list);
   touch(0,0);extraction_script_players("forerunner_squad_01_players",&list);CHECK(list!=NONE&&list_sizes[list]==1&&run(0)->squad_operation==2,"fresh operation query lost member");object_list_delete(list);
   extraction_restored();extraction_script_players("forerunner_squad_01_players",&list);CHECK(list==NONE,"saved-world query continued operation");return 0;
  }
  if(!strncmp(case_name,"squad-objective-",16)) {
   CHECK(extraction.squads[0].ready_group==8&&device_groups[8].actual_value==0,"stale authored objective admitted");
   touch(6,1);touch(0,0);touch(0,1);a=pickup(0,1);
   units[0].object.position.x=units[1].object.position.x=20;
   if(!strcmp(case_name,"squad-objective-text")) {
    int before=remote_notices;
    CHECK(!strcmp(extraction.squads[0].title,"Coast patrol")&&!extraction.squads[1].title[0],"title lost or crossed squads");
    CHECK(!strcmp(extraction_field_objective(run(0)),"Visit the pass."),"initial briefing missing");
    CHECK(extraction_script_notice("forerunner_squad_02_objective",2)&&remote_notices==before+1&&
     !strcmp(extraction_field_objective(run(1)),"Return the cargo.")&&!strcmp(extraction_field_objective(run(0)),"Visit the pass."),"stage not scoped to guest");
    touch(1,1);
    CHECK(strstr(last_remote_notice,"Return the cargo.")&&run(1)->phase==_extraction_deployed&&!control_updates[1],"blocked call lost guest instructions or advanced");
    extraction_script_notice("forerunner_squad_02_notice",0);
    extraction_script_notice("forerunner_squad_02_objective",8);
    CHECK(!strcmp(extraction_field_objective(run(1)),"Return the cargo.")&&!extraction_squad_objectives_ready(run(1)),"ordinary notice or invalid index changed mission");
    device_groups[9].actual_value=1;
    CHECK(strstr(extraction_field_objective(run(1)),"Objectives ready"),"task masked ready state");
    return 0;
   }
   if(!strcmp(case_name,"squad-objective-insertion-prompt")) {
    int before=local_notices;
    extraction.dropship_names[0]=12;
    extraction.dropship_boarding_groups[0]=7;
    touch(1,0);
    CHECK(run(0)->phase==_extraction_deployed&&!control_updates[1], "missing insertion opened evacuation");
    CHECK(local_notices==before+1&&strstr(local_notice_history[before%4],"Board the Pelican"),"missing insertion had no actionable prompt");
    run(0)->field_reached=TRUE;
    before=local_notices;
    touch(1,0);
    CHECK(local_notices==before+1&&strstr(local_notice_history[before%4],"OBJECTIVES INCOMPLETE"),"field objectives lost their own prompt");
    return 0;
   }
   if(!strcmp(case_name,"squad-objective-guidance")) {
    extraction.guidance_arrow=0;
    extraction.guidance_flags[0][_extraction_guidance_call]=2;
    run(0)->resupply_visited=run(1)->resupply_visited=TRUE;
    advance(1);
    CHECK(hud_ground_flag==NONE,"locked evacuation showed a call marker");
    int local_before=local_notices, remote_before=remote_notices;
    device_groups[8].actual_value=1.f;
    advance(1);
    CHECK(hud_ground_flag==2&&local_notices==local_before+1&&remote_notices==remote_before,
     "completed objective did not guide just the eligible squad");
    CHECK(strstr(local_notice_history[local_before%4],"OBJECTIVES COMPLETE"),"host completion notice missing");
    advance(1);
    CHECK(local_notices==local_before+1,"ready notice repeated");
    device_groups[8].actual_value=0.f;
    advance(1);
    CHECK(hud_ground_flag==NONE,"revoked objective left an evacuation marker");
    extraction.guidance_arrow=NONE;
    device_groups[9].actual_value=1.f;
    advance(1);
    CHECK(remote_notices==remote_before+1&&strstr(last_remote_notice,"OBJECTIVES COMPLETE")&&
     local_notices==local_before+1,"second squad's completion notice did not reach only its guest");
    return 0;
   }
   touch(1,0);CHECK(run(0)->phase==_extraction_deployed&&!control_updates[1],"incomplete objective activated extraction");
   device_groups[8].actual_value=.5f;touch(1,0);CHECK(run(0)->phase==_extraction_deployed,"partial objective signal admitted");
   device_groups[8].actual_value=1;touch(1,0);touch(1,1);CHECK(run(0)->phase==_extraction_activating&&run(1)->phase==_extraction_deployed,"squad objective unlocked other squad");
   device_groups[8].actual_value=0;advance(1);CHECK(run(0)->phase==_extraction_deployed&&!run(0)->activation_ticks,"objective revocation did not cancel countdown");
   device_groups[8].actual_value=1;touch(1,0);advance(300);
   if(!strcmp(case_name,"squad-objective-escrow")) {
    units[0].object.position.x=0;publish_failure=TRUE;advance(1);CHECK(run(0)->phase==_extraction_settling,"escrow not pending");
    CHECK(!run(0)->report.ready&&!extraction_take_mission_report(run(0)),"pending save showed mission success");
    device_groups[8].actual_value=0;publish_failure=FALSE;advance(30);
    CHECK(run(0)->report.ready&&run(0)->report.mission&&run(0)->report.paid==GEAR_EXTRACTION_CREDITS+GEAR_OBJECTIVE_CREDITS,
     "retry lost the committed objective reward");
    CHECK(run(0)->phase==_extraction_returned&&run(0)->gear.record.count==1,"revocation rewound committed native consumption");return 0;
   }
   device_groups[8].actual_value=0;units[0].object.position.x=0;advance(1);CHECK(run(0)->phase==_extraction_deployed&&!run(0)->gear.record.count&&weapon_try_and_get(a),"revoked objective banked gear");
   device_groups[8].actual_value=1;escape(0);CHECK(run(0)->gear.record.count==1&&run(1)->phase==_extraction_deployed,"scoped objective escape changed other squad");
   CHECK(run(0)->gear.record.extractions==1&&run(0)->gear.record.completed_operations==1&&
    run(0)->gear.record.credits==GEAR_EXTRACTION_CREDITS+GEAR_OBJECTIVE_CREDITS&&
    !run(1)->gear.record.credits,"authored objective reward did not settle for the exact returning owner");
   {
    struct extraction_terminal_view view={0};
    struct gear_record settled=run(0)->gear.record;
    CHECK(strstr(local_notice_history[(local_notices-1)%4],"MISSION COMPLETE")&&!run(1)->report.ready,
     "personal objective receipt buried by redeploy or leaked to another player");
    players[0].action_result=_player_action_result_touch_device;players[0].action_object_index=control_handles[2];
    CHECK(!extraction_terminal_take_report(player_handles[0],unit_handles[0],NONE)&&
     !extraction_terminal_take_report(player_handles[1],unit_handles[0],control_handles[2]),"wrong viewer consumed the receipt");
    CHECK(extraction_terminal_read(player_handles[0],unit_handles[0],control_handles[2],&view)&&
     strstr(view.report_title,"MISSION COMPLETE")&&strstr(view.report_title,"+50 cr")&&strstr(view.report[0][0],"1 weapon |"),
     "bank did not show the completed mission and actual reward");
    CHECK(extraction_terminal_take_report(player_handles[0],unit_handles[0],control_handles[2])&&
     !extraction_terminal_take_report(player_handles[0],unit_handles[0],control_handles[2]),"automatic debrief did not open exactly once");
    CHECK(!memcmp(&settled,&run(0)->gear.record,sizeof(settled)),"report modified bank or replayed payout");
   }
   touch(0,0);CHECK(run(0)->phase==_extraction_deployed&&device_groups[8].actual_value==0,"new operation inherited old mission success");return 0;
  }
  if(!strcmp(case_name,"squad-wipe-independent")) {
   touch(6,1);touch(0,0);touch(0,1);
   CHECK(run(0)->phase==_extraction_deployed&&run(1)->phase==_extraction_deployed,"independent squads did not deploy");
   units[0].object.damage_flags=FLAG(_object_dead_bit);advance(1);
   CHECK(squad_aborts[0]==1&&!squad_aborts[1]&&!completion_wakes,"wipe crossed squads or advanced global success");
   CHECK(run(1)->phase==_extraction_deployed&&run(1)->gear.record.phase==_gear_deployed,"wipe changed the other squad's run");
   units[0].object.damage_flags=0;touch(0,0);
   CHECK(run(0)->phase==_extraction_deployed&&run(0)->squad_operation==2,"wiped squad could not redeploy");
   pickup(0,1);escape(0);
   CHECK(squad_aborts[0]==1&&squad_wakes[0]==1&&!squad_wakes[1],"redeployed squad could not bank independently");
   return 0;
  }
  touch(!strcmp(case_name,"squad-independent")?6:5,1);
  CHECK(run(1)->squad==(!strcmp(case_name,"squad-independent")?1:0),"second member not assigned");
  touch(0,0);touch(0,1);
  CHECK(run(0)->phase==_extraction_deployed&&run(1)->phase==_extraction_deployed,"squad did not deploy");
  if(!strcmp(case_name,"squad-independent")) {
   a=pickup(0,1);escape(0);CHECK(squad_wakes[0]==1&&!squad_wakes[1],"another deployed squad blocked or received completion");
   CHECK(run(1)->phase==_extraction_deployed&&run(1)->gear.record.phase==_gear_deployed,"another squad's settlement changed gear");
   touch(0,0);CHECK(run(0)->phase==_extraction_deployed&&run(0)->squad_operation==2,"independent redeploy blocked");
   escape(0);CHECK(squad_wakes[0]==2&&!squad_wakes[1],"fresh operation callback absent or crossed squads");
   a=pickup(1,2);escape(1);CHECK(squad_wakes[1]==1&&run(1)->gear.record.count==1,"other squad did not bank separately");return 0;
  }
  CHECK(run(0)->squad_operation==run(1)->squad_operation,"same squad did not share operation epoch");
  if(!strncmp(case_name,"squad-bank-",11)) {
   boolean unconfirmed=!strcmp(case_name,"squad-bank-escrow-unconfirmed");
   boolean escrow=!strcmp(case_name,"squad-bank-escrow-disconnect")||unconfirmed;
   boolean captured=strcmp(case_name,"squad-bank-unsettled-disconnect")!=0;
   if(captured) {
    a=pickup(1,2);
    if(escrow) {
     units[1].object.position.x=20.f;touch(1,1);advance(300);
     publish_failure=TRUE;units[1].object.position.x=0.f;advance(1);
     CHECK(run(1)->phase==_extraction_settling,"guest did not reach pending escrow");
    } else escape(1);
    CHECK(!weapon_try_and_get(a),"escaped item was not consumed");
   }
   CHECK(!squad_wakes[0],"unfinished squad accepted an early callback");
   publish_failure=unconfirmed;
   players[1].quit_out_of_game=TRUE;advance(1);
   CHECK(!squad_wakes[0]&&!squad_aborts[0],"disconnect ended an operation with a member still in the field");
   units[0].object.damage_flags=FLAG(_object_dead_bit);
   publish_failure=TRUE;advance(1);
   CHECK(run(0)->phase==_extraction_losing&&!squad_wakes[0]&&!squad_aborts[0],"pending loss ended the squad operation");
   publish_failure=FALSE;advance(30);
   CHECK(run(0)->phase==_extraction_lost&&!run(0)->gear.record.count,"surviving player earned gear from a loss");
   CHECK(squad_wakes[0]==(captured&&!unconfirmed)&&!squad_wakes[1],"same-squad durable bank vanished after disconnect or an unbanked run completed");
   CHECK(squad_aborts[0]==!captured&&!squad_aborts[1],"loss callback missing, crossed squads, or presumed an unknown escrow lost");
   advance(30);CHECK(squad_wakes[0]==(captured&&!unconfirmed)&&squad_aborts[0]==!captured,"same operation sent duplicate callbacks");
   units[0].object.damage_flags=0;touch(0,0);
   CHECK(run(0)->phase==_extraction_deployed&&run(0)->squad_operation==2,"old completion blocked a new deployment");
   units[0].object.damage_flags=FLAG(_object_dead_bit);advance(1);
   CHECK(squad_wakes[0]==(captured&&!unconfirmed)&&squad_aborts[0]==1+!captured,"new operation inherited the previous outcome");
   return 0;
  }
  touch(6,0);CHECK(run(0)->squad==0,"deployed member changed squad");
  a=pickup(0,1);escape(0);CHECK(!squad_wakes[0],"partial squad return notified completion");
  touch(0,0);CHECK(run(0)->phase==_extraction_returned,"returned member redeployed into an unfinished operation");
  touch(6,0);CHECK(run(0)->squad==0,"returned member abandoned unfinished squad");
  if(!strcmp(case_name,"squad-return-roam")) {
   units[0].object.position.x=20;advance(1);
   CHECK(!squad_wakes[0],"banked member completed squad with a teammate still deployed");
  }
  units[1].object.position.x=20;touch(1,1);advance(300);units[1].object.position.x=0;
  if(!strcmp(case_name,"squad-pending")||!strcmp(case_name,"squad-return-roam")) {
   publish_failure=TRUE;advance(1);CHECK(run(1)->phase==_extraction_settling&&!squad_wakes[0],"pending banking completed squad");publish_failure=FALSE;advance(30);
  } else if(!strcmp(case_name,"squad-loss")) {
   units[1].object.damage_flags=FLAG(_object_dead_bit);advance(1);
  } else {advance(1);}
  CHECK(squad_wakes[0]==1&&!squad_wakes[1]&&run(0)->gear.record.count==1,"durable squad completion or individual stash wrong");
  if(!strcmp(case_name,"squad-return-roam")) {
   CHECK(run(1)->phase==_extraction_returned&&!run(1)->gear.pending,"last member did not durably settle");
   CHECK(!completion_wakes,"named squad completion bypassed the global player return check");
   units[0].object.position.x=0;advance(1);
   CHECK(completion_wakes==1,"global mission stopped waiting for both players at the return point");
  }
  advance(30);CHECK(squad_wakes[0]==1,"same operation repeated completion");
  if(!strcmp(case_name,"squad-restore")) {
   extraction_restored();advance(1);CHECK(squad_wakes[0]==1,"saved-world replay completed squad again");return 0;
  }
  touch(0,0);CHECK(run(0)->phase==_extraction_deployed&&run(0)->squad_operation==2,"finished squad could not redeploy");
  escape(0);CHECK(squad_wakes[0]==2,"old return blocked fresh operation or callback did not rearm");
  extraction_reset();return 0;
 }
 if(!strncmp(case_name,"stash-browser-",14)) {
  struct gear_record saved;byte first[GEAR_ID_BYTES],second[GEAR_ID_BYTES];int messages;
  strcpy(names[2].name,"extraction_debrief");extraction_reset();advance(1);
  touch(0,0);pickup(0,1);pickup(0,2);escape(0);extraction_reset();advance(1);
  touch(2,0);saved=run(0)->gear.record;saved.items[0].map_checksum++;
  CHECK(gear_commit(&run(0)->gear,&saved),"older-cache stash setup failed");saved=run(0)->gear.record;
  memcpy(first,saved.items[0].id,sizeof(first));memcpy(second,saved.items[1].id,sizeof(second));
  if(!strcmp(case_name,"stash-browser-fallback"))notice_chat_visible=FALSE;
  messages=local_notices;touch(2,0);
  CHECK(local_notices==messages+4,"stash page did not reuse the four-row native notice layout");
  CHECK(strstr(local_notice_history[(notice_chat_visible?messages:messages+3)%4],"STASH 1/2"),"debrief cannot browse every stored item");
  CHECK(strstr(local_notice_history[(messages+2)%4],notice_chat_visible?"Unavailable":"Weapon:"),"unavailable item was hidden or fallback rows were reversed");
  CHECK(!memcmp(&saved,&run(0)->gear.record,sizeof(saved)),"reading stash changed loadout or item ownership");
  if(!strcmp(case_name,"stash-browser-view")||!strcmp(case_name,"stash-browser-fallback")) {
   touch(2,0);CHECK(strstr(local_notice_history[(notice_chat_visible?local_notices-4:local_notices-1)%4],"STASH 2/2"),"stash browser skipped an owned item");return 0;
  }
  if(!strcmp(case_name,"stash-browser-stale")) {
   CHECK(gear_commit(&run(0)->gear,&saved),"stash generation setup failed");
   units[0].unit.control_flags=1;touch(2,0);
   CHECK(!run(0)->discard_deadline&&run(0)->gear.record.count==2,"changed stash accepted an old page as a deletion preview");return 0;
  }
  units[0].unit.control_flags=1;touch(2,0);
  CHECK(run(0)->discard_deadline&&run(0)->gear.record.count==2&&!memcmp(run(0)->discard_id,first,sizeof(first)),"unavailable stored item cannot be deliberately reviewed for discard");
  touch(2,0);CHECK(run(0)->gear.record.count==2,"duplicate action discarded stored gear before confirmation delay");
  advance(30);
  if(!strcmp(case_name,"stash-browser-cancel")) {
   units[0].unit.control_flags=0;touch(2,0);CHECK(!run(0)->discard_deadline&&run(0)->gear.record.count==2,"next-page action did not cancel deletion preview");return 0;
  }
  if(!strcmp(case_name,"stash-browser-pending")||!strcmp(case_name,"stash-browser-expired")) {
   publish_failure=TRUE;touch(2,0);CHECK(run(0)->gear.pending&&run(0)->gear.record.count==1,"published stash deletion was forgotten");
   units[0].unit.control_flags=0;touch(2,0);CHECK(run(0)->gear.pending&&run(0)->discard_deadline,"paging cancelled a published deletion");
   if(!strcmp(case_name,"stash-browser-expired"))advance(301);
   publish_failure=FALSE;
  }
  touch(2,0);
  CHECK(run(0)->gear.record.count==1&&!memcmp(run(0)->gear.record.items[0].id,second,sizeof(second))&&!run(0)->discard_deadline&&!run(0)->gear.pending,"stash discard removed another item or failed to finish");
  extraction_reset();advance(1);touch(2,0);
  CHECK(run(0)->gear.record.count==1&&!memcmp(run(0)->gear.record.items[0].id,second,sizeof(second)),"discard failed to persist or changed surviving gear");return 0;
 }
 if(!strncmp(case_name,"debrief-",8)) {
  struct gear_record before;struct game_modes_inventory captured;long carried[GAME_MODES_INVENTORY_WEAPONS];
  short j,k;int messages;char page[256];struct extraction_run *r;
  strcpy(names[2].name,"extraction_debrief");extraction_reset();advance(1);
  CHECK(extraction_owns_map()&&extraction.debrief_name==2,"native debrief binding unavailable");
  if(!strcmp(case_name,"debrief-empty")) {
   touch(2,0);CHECK(run(0)->gear.record.count==0&&!run(0)->report.ready,"empty debrief created a reward");
   for(j=0;j<4;j++)CHECK(!strstr(local_notice_history[j],"RECOVERED"),"empty report claimed recovery");
   return 0;
  }
  if(!strcmp(case_name,"debrief-npc-credit")) {
   struct unit_datum *victim = &model_bodies[0];
   const long npc = 2000;
   model_handles[0] = npc;
   victim->unit.player_index = NONE;
   victim->unit.actor_index = 1;
   victim->unit.swarm_actor_index = NONE;
   victim->object.owner_team_index = _game_team_covenant;
   victim->object.damage_flags = FLAG(_object_dead_bit);
   extraction_npc_eliminated(npc,player_handles[1]);
   CHECK(!run(1)->npc_kills,"hub kill credited");
   touch(0,1);pickup(1,2);
   r=run(1);
   extraction_npc_eliminated(npc,NONE);
   victim->object.damage_flags = 0;
   extraction_npc_eliminated(npc,player_handles[1]);
   victim->object.damage_flags = FLAG(_object_dead_bit);
   victim->object.owner_team_index = (short)players[1].team_index;
   extraction_npc_eliminated(npc,player_handles[1]);
   victim->object.owner_team_index = _game_team_covenant;
   connection = _game_connection_network_client;
   extraction_npc_eliminated(npc,player_handles[1]);
   connection = _game_connection_network_server;
   CHECK(!r->npc_kills,"environmental, living, allied or replica kill credited");
   remote_account[0]++;
   extraction_npc_eliminated(npc,player_handles[1]);
   remote_account[0]--;
   CHECK(!r->npc_kills,"replacement account earned credit on a prior deployment");
   verified=FALSE;
   extraction_npc_eliminated(npc,player_handles[1]);
   verified=TRUE;
   CHECK(!r->npc_kills,"unverified attacker earned personal credit");
   players[1].unit_index+=0x10000;
   extraction_npc_eliminated(npc,player_handles[1]);
   players[1].unit_index-=0x10000;
   CHECK(!r->npc_kills,"replacement body earned credit on a prior deployment");
   extraction_npc_eliminated(npc,player_handles[1]);
   victim->unit.actor_index = NONE;
   extraction_npc_eliminated(npc,player_handles[1]);
   CHECK(r->npc_kills==1 && !run(0)->npc_kills,"final kill duplicated or credited to another player");
   CHECK(!players[1].statistics.kills[0],"NPC kill changed the native player kill counter");
   escape(1);
   CHECK(r->report.ready && r->report.statistics && r->report.kills==1,"remote debrief lost the NPC elimination");
   touch(0,1);
   CHECK(r->phase==_extraction_deployed && !r->npc_kills,"redeployment retained NPC credit from the preceding operation");
   return 0;
  }
  if(!strcmp(case_name,"debrief-remote")) {
   touch(0,1);a=pickup(1,2);escape(1);before=run(1)->gear.record;messages=remote_notices;
   touch(2,1);CHECK(remote_notices==messages+4&&strstr(remote_notice_history[messages%4],"P3 | DEBRIEF")&&
    strstr(remote_notice_history[messages%4],"RECOVERED"),"remote personal report missing");
   CHECK(!memcmp(&before,&run(1)->gear.record,sizeof(before)),"remote report modified banking");
   verified=FALSE;touch(2,1);CHECK(strstr(last_remote_notice,"BLOCKED")&&!strstr(last_remote_notice,"RECOVERED"),"unverified remote read personal report");
   return 0;
  }
  players[0].statistics.kills[0]=2;players[0].statistics.deaths=1;
  touch(0,0);a=pickup(0,1);players[0].statistics.kills[0]=5;
  if(!strcmp(case_name,"debrief-battery")) {
   /* Native plasma pistol tags retain a magazine despite using age as charge. */
   weapon_tag.weapon.flags|=FLAG(_weapon_cannot_fire_at_maximum_age_bit);
   weapon_get(a)->weapon.age=.375f;
  }
  r=run(0);
  if(!strcmp(case_name,"debrief-pending")) {
   CHECK(game_modes_inventory_capture(player_handles[0],&captured),"report capture unavailable");
   memcpy(carried,units[0].unit.weapon_object_indices,sizeof(carried));
   CHECK(gear_prepare_escape(&r->gear,&captured,carried)&&game_modes_inventory_consume(player_handles[0],&captured,carried),"native escrow preparation failed");
   r->phase=_extraction_settling;publish_failure=TRUE;extraction_finish_return(r);
   CHECK(r->gear.record.phase==_gear_idle&&r->gear.pending&&r->report.staged&&!r->report.ready,"uncertain bank exposed a report or kept escrow unexpectedly");
   before=r->gear.record;touch(2,0);
   CHECK(!r->report.ready&&!memcmp(&before,&r->gear.record,sizeof(before)),"reading pending report changed settlement");
   messages=0;for(j=0;j<4;j++) {
    if(strstr(local_notice_history[j],"DEBRIEF PENDING"))messages++;
    CHECK(!strstr(local_notice_history[j],"LAST RUN RECOVERED"),"uncertain write reported confirmed recovery");
   }
   CHECK(messages,"pending debrief did not explain settlement");
   publish_failure=FALSE;advance(31);
   CHECK(r->report.ready&&r->report.weapon_count==1&&r->gear.record.count==1,"flush retry lost recovered report details or duplicated gear");
  } else {
   if(!strcmp(case_name,"debrief-stats-reset"))players[0].statistics.kills[0]=0;
   escape(0);
  }
  CHECK(r->report.ready&&r->report.outcome==_gear_escaped&&r->report.weapon_count==1,"confirmed recovery report missing");
  if(!strcmp(case_name,"debrief-loss")) {
   touch(0,0);players[0].statistics.deaths++;units[0].object.damage_flags=FLAG(_object_dead_bit);advance(1);
   CHECK(r->phase==_extraction_lost&&r->report.ready&&r->report.outcome==_gear_lost&&r->report.weapon_count==1,"confirmed ownership loss missing from report");
   CHECK(r->report.deaths==1&&!r->gear.record.count&&!r->gear.record.reserved_count,"death report awarded gear or miscounted deaths");
   units[0].object.damage_flags=0;
  } else if(!strcmp(case_name,"debrief-restart")) {
   extraction_reset();advance(1);r=run(0);touch(2,0);
   CHECK(!r->report.ready&&r->gear.record.outcome==_gear_escaped&&r->gear.record.count==1,"restart invented details or lost confirmed outcome");
   return 0;
  } else if(!strcmp(case_name,"debrief-field")) {
   units[0].object.position.x=20;messages=local_notices;touch(2,0);
   CHECK(local_notices>messages&&!r->report_page,"field report advanced pages");
   units[0].object.position.x=0;units[0].object.parent_object_index=dropship_handles[0];touch(2,0);
   CHECK(!r->report_page,"seated report advanced pages");return 0;
  } else if(!strcmp(case_name,"debrief-redeploy"))touch(0,0);
  else if(!strcmp(case_name,"debrief-owner")) {
   delta_session=TRUE;host_account[0]++;touch(2,0);
   CHECK(!r->report.ready&&r->gear.record.count==0,"new owner saw old owner's report/stash");return 0;
  }
  if(!strcmp(case_name,"debrief-auto")) {
   messages=local_notices;advance(1);
   CHECK(r->report.announced&&r->report_page==1&&local_notices==messages+4,"confirmed on-foot hub report not announced once");
   messages=local_notices;advance(2);CHECK(local_notices==messages,"auto debrief repeated");
  }
  if(!strcmp(case_name,"debrief-fallback")) {
   notice_chat_visible=FALSE;r->report_page=0;messages=local_notices;short hud_before=native_hud_notices;
   touch(2,0);CHECK(local_notices==messages+4&&native_hud_notices==hud_before+4,"offline/hidden-chat report lost native HUD fallback");
   CHECK(strstr(local_notice_history[(local_notices-1)%4],"DEBRIEF")&&strstr(local_notice_history[(local_notices-2)%4],"Secured:"),"HUD report read in reverse order");return 0;
  }
  r->report_page=0;before=r->gear.record;
  for(k=0;k<r->report.weapon_count+2;k++) {
   touch(2,0);page[0]=0;
   for(j=0;j<4;j++){CHECK(strlen(local_notice_history[j])<=62,"report row exceeds native remote-prefix budget");strcat(page,local_notice_history[j]);}
   CHECK(strstr(page,"DEBRIEF")&&strstr(page,"Loadout terminal"),"report page lost navigation/headline");
   if(k==1) {
    CHECK(strstr(page,"rifle"),"weapon name missing from report");
    if(!strcmp(case_name,"debrief-battery"))CHECK(strstr(page,"battery: 62%")&&!strstr(page,"ammo:"),"native battery weapon with placeholder magazine reported ammunition");
    else CHECK(strstr(page,"ammo"),"weapon ammunition missing from report");
   }
   if(k==r->report.weapon_count+1)CHECK(strstr(page,!strcmp(case_name,"debrief-stats-reset")?"unavailable":"eliminations")!=NULL,"personal combat report missing");
   CHECK(!memcmp(&before,&r->gear.record,sizeof(before)),"report viewing mutated gear transaction");
  }
  for(k=0;k<r->gear.record.count;k++) {
   messages=local_notices;touch(2,0);
   CHECK(strstr(local_notice_history[messages%4],"STASH"),"owned stash pages did not follow the operation report");
   CHECK(!memcmp(&before,&r->gear.record,sizeof(before)),"browsing stash pages changed equipment");
  }
  CHECK(!r->report_page,"combined report/stash pages did not wrap");
  if(!strcmp(case_name,"debrief-stats-reset"))CHECK(!r->report.statistics,"native stat reset produced invented totals");
  extraction_reset();return 0;
 }
 if(!strncmp(case_name,"seat-exit-",10)) {
  short expected=1;long old=players[0].unit_index;
  exit_unarmed_supported=FALSE;
  if(!strcmp(case_name,"seat-exit-supported")){exit_unarmed_supported=TRUE;expected=0;}
  if(!strcmp(case_name,"seat-exit-armed")){pickup(0,1);expected=0;}
  if(!strcmp(case_name,"seat-exit-npc")){units[0].unit.player_index=NONE;expected=0;}
  if(!strcmp(case_name,"seat-exit-attached")){units[0].object.parent_object_index=dropship_handles[0];expected=0;}
  if(!strcmp(case_name,"seat-exit-dead")){units[0].object.damage_flags=FLAG(_object_dead_bit);expected=0;}
  if(!strcmp(case_name,"seat-exit-pending")){units[0].object.damage_flags=FLAG(_object_die_act_of_god_bit);expected=0;}
  if(!strcmp(case_name,"seat-exit-pending-silent")){units[0].object.damage_flags=FLAG(_object_die_act_of_god_silent_bit);expected=0;}
  if(!strcmp(case_name,"seat-exit-pending-no-stats")){units[0].object.damage_flags=FLAG(_object_die_act_of_god_no_statistics_bit);expected=0;}
  if(!strcmp(case_name,"seat-exit-no-stand"))exit_stand_supported=FALSE;
  short weapons_before=weapon_count;long inventory[4];memcpy(inventory,units[0].unit.weapon_object_indices,sizeof(inventory));
  unit_adjust_for_seat_change(old);
  CHECK(exit_ready_calls==1&&exit_pose_fallbacks==expected,"native exit fallback changed an armed/NPC/dead/attached/supported unit or failed its unarmed player");
  CHECK(exit_pose_queries==(expected||!strcmp(case_name,"seat-exit-supported")),"ineligible exit queried new pose");
  CHECK(exit_ground_pose==(expected&&exit_stand_supported),"missing graph manufactured a pose or valid stand was not selected");
  CHECK(weapon_count==weapons_before&&!memcmp(inventory,units[0].unit.weapon_object_indices,sizeof(inventory))&&players[0].unit_index==old,"exit fallback created, lost or replaced equipment/body");
  return 0;
 }
 if(!strncmp(case_name,"seat-entrance-",14)) {
  real_point3d entry={1,2,3},seat={1,2,3},hint={1,2,3};boolean expected;
  dropships[0].definition_index=300;dropship_tag.unit.seats.count=1;dropship_tag.unit.seats.address=&native_seat;
  strcpy(native_seat.label,"CD-passengerL01");strcpy(native_seat.marker_name,"CD-passengerL01");
  strcpy(native_animation_seat.label,native_seat.label);
  native_animation_seat.animations.count=12;native_animation_seat.animations.address=native_animation_indices;
  for(i=0;i<12;i++)native_animation_indices[i].animation_index=NONE;
  native_animation_indices[_unit_seat_animation_seat_exit].animation_index=0;
  native_animations[0].frame_count=native_animations[1].frame_count=10;
  native_animation_graph.unit_seats=(struct tag_block){1,&native_animation_seat};
  native_animation_graph.animations=(struct tag_block){2,native_animations};
  if(!strcmp(case_name,"seat-entrance-normal")||!strcmp(case_name,"seat-entrance-normal-marker"))native_animation_indices[_unit_seat_animation_seat_enter].animation_index=1;
  if(!strcmp(case_name,"seat-entrance-npc"))units[0].unit.player_index=NONE;
  if(!strcmp(case_name,"seat-entrance-corrupt"))native_animation_indices[_unit_seat_animation_seat_enter].animation_index=2;
  if(!strcmp(case_name,"seat-entrance-missing"))native_animation_indices[_unit_seat_animation_seat_exit].animation_index=NONE;
  if(!strcmp(case_name,"seat-entrance-zero"))native_animations[0].frame_count=0;
  if(!strcmp(case_name,"seat-entrance-marker")||!strcmp(case_name,"seat-entrance-normal-marker"))native_seat_marker=FALSE;
  expected=!strcmp(case_name,"seat-entrance-exit")||!strcmp(case_name,"seat-entrance-normal")||!strcmp(case_name,"seat-entrance-normal-marker");
  CHECK(unit_get_seat_entrance_point(unit_handles[0],dropship_handles[0],0,&entry,&seat,&hint)==expected,"native exit-only admission differs");
  if(expected)CHECK(observed_root_frame==(!strncmp(case_name,"seat-entrance-normal",20)?0:9)&&
   entry.x==10+observed_root_frame&&seat.x==10&&hint.x==10,"native entrance used the wrong endpoint/marker");
  else CHECK(entry.x==1&&seat.x==1&&hint.x==1&&observed_root_frame==NONE,"refused seat changed output or read invalid frames");
  extraction_reset();return 0;
 }
 if(!strncmp(case_name,"body-",5)) {
  long old=players[0].unit_index,b,body;struct unit_datum *unit;short i,profile,variant;long definition;
  byte saved_id[GEAR_ID_BYTES];unsigned long generation;
  if(!strcmp(case_name,"body-stash")) {touch(0,0);pickup(0,1);escape(0);memcpy(saved_id,run(0)->gear.record.items[0].id,GEAR_ID_BYTES);}
  enable_factions(FALSE);scenario.object_names.count=9;
  scenario.bipeds.count=scenario.biped_palette.count=2;scenario.bipeds.address=body_placements;scenario.biped_palette.address=body_palette;
  for(i=0;i<2;i++) {body_placements[i].name_index=7+i;body_placements[i].palette_entry_index=i;
   body_placements[i].placement_flags=FLAG(_scenario_object_placement_not_automatic_bit);body_palette[i].reference.index=4+i;}
  if(!strncmp(case_name,"body-native-",12))names[7].name[0]=0;
  if(!strcmp(case_name,"body-binding"))names[8].runtime_object_type=_object_type_vehicle;
  if(!strcmp(case_name,"body-placement"))body_placements[1].placement_flags=0;
  if(!strcmp(case_name,"body-palette"))body_placements[1].palette_entry_index=2;
  if(!strcmp(case_name,"body-duplicate"))strcpy(names[7].name,names[8].name);
  if(!strcmp(case_name,"body-profile"))scenario.starting_profiles.count=1;
  advance(1);
  if(!strcmp(case_name,"body-binding")||!strcmp(case_name,"body-placement")||!strcmp(case_name,"body-palette")||
     !strcmp(case_name,"body-duplicate")||!strcmp(case_name,"body-profile")) {
   CHECK(!extraction_owns_map()&&!body_creations,"bad character binding admitted or created a body");return 0;
  }
  CHECK(extraction_owns_map(),"valid native character bindings refused");
  if(!strncmp(case_name,"body-native-",12)) {
   a=pickup(0,1);
   touch(3,0);
   CHECK(players[0].unit_index==old&&players[0].team_index==_game_team_human&&!body_creations,
         "choosing the existing native body replaced it");
   touch(4,0);
   body=players[0].unit_index;
   CHECK(body!=old&&unit_get(body)->definition_index==5&&players[0].team_index==_game_team_covenant,
         "the explicit Covenant body was not possessed");
   if(!strcmp(case_name,"body-native-missing"))globals.player_information.count=0;
   touch(3,0);
   unit=unit_get(players[0].unit_index);
   if(!strcmp(case_name,"body-native-missing")) {
    CHECK(players[0].unit_index==body&&players[0].team_index==_game_team_covenant,
          "a missing default body changed native faction anyway");
   } else {
    CHECK(players[0].unit_index!=body&&unit->definition_index==4&&players[0].team_index==_game_team_human,
          "choosing UNSC retained the Covenant body");
    CHECK(!extraction_player_spawn_profile(player_handles[0],&definition,&profile,&variant),
          "a fallback faction stopped using the native respawn body");
   }
   CHECK(unit->unit.weapon_object_indices[0]==a&&weapon_try_and_get(a)&&
         run(0)->gear.record.phase==_gear_idle&&!run(0)->gear.record.reserved_count,
         "body selection erased carried equipment or reserved gear");
   return 0;
  }
  if(!strcmp(case_name,"body-armor-color")) {
   touch(4,0);touch(4,1);
   for(i=0;i<2;i++) {
    real_rgb_color selected;
    unit=unit_get(players[i].unit_index);
    game_engine_player_get_change_color(&selected,player_handles[i]);
    CHECK(unit->definition_index==5&&unit->unit.player_index==player_handles[i],"Covenant model lost its player");
    CHECK(unit->object.base_change_colors[0].r==selected.r&&unit->object.outgoing_change_colors[0].b==selected.b,
          "faction body did not receive its player's individual color");
    CHECK(!unit->object.base_change_colors[1].r&&!unit->object.outgoing_change_colors[1].b,
          "personal armor color replaced an authored secondary color channel");
   }
   return 0;
  }
  if(!strcmp(case_name,"body-stash")) {
   incompatible_body_weapon=1;touch(4,0);
   CHECK(players[0].unit_index!=old&&run(0)->gear.record.count==1&&!run(0)->gear.record.reserved_count&&
    !memcmp(saved_id,run(0)->gear.record.items[0].id,GEAR_ID_BYTES),"character selection lost/reserved incompatible stash");
   CHECK(unit_get(players[0].unit_index)->definition_index==5,"compatible kit could not change character");
   touch(0,0);CHECK(run(0)->gear.record.count==1&&!run(0)->gear.record.reserved_count,"incompatible stash was reserved for a different body");
   escape(0);CHECK(run(0)->gear.record.count==2&&gear_has(run(0)->gear.record.items,run(0)->gear.record.count,saved_id),"character run overwrote unselected stored gear");
   touch(3,0);CHECK(unit_get(players[0].unit_index)->definition_index==4,"UNSC reselect failed");
   touch(0,0);CHECK(gear_has(run(0)->gear.record.reserved,run(0)->gear.record.reserved_count,saved_id),"compatible body could not redeploy original stash item");
   escape(0);CHECK(run(0)->gear.record.count==2&&gear_has(run(0)->gear.record.items,run(0)->gear.record.count,saved_id),"recovered original was duplicated/lost");
   extraction_reset();return 0;
  }
  a=pickup(0,1);b=pickup(0,2);units[0].unit.current_weapon_index=1;
  units[0].object.body_vitality=.4f;units[0].object.shield_vitality=.3f;
  units[0].unit.grenade_counts[0]=2;units[0].unit.grenade_counts[1]=1;
  units[0].unit.flags=FLAG(_unit_active_camouflaged_bit)|FLAG(_unit_super_camouflaged_bit);
  units[0].unit.active_camouflage=.6f;players[0].powerup_durations[0]=300;
  if(!strcmp(case_name,"body-local"))connection=_game_connection_local;
  if(!strcmp(case_name,"body-allocation"))fail_body_create=1;
  if(!strcmp(case_name,"body-preview"))unusable_tag=2;
  if(!strcmp(case_name,"body-transfer"))fail_attach=1;
  if(!strcmp(case_name,"body-flag"))weapons[0].flag=TRUE;
  if(!strcmp(case_name,"body-item"))units[0].unit.equipment_object_index=0x700;
  if(!strncmp(case_name,"body-region-",12)) {
   scenario.structure_bsp_references.count=11;
   fixture_unit_bsp=fixture_control_bsp=10;
   body_region_loaded=!strcmp(case_name,"body-region-loaded");
  }
  incompatible_body_weapon=1;touch(4,0);
  if(!strcmp(case_name,"body-region-unavailable")||!strcmp(case_name,"body-allocation")||!strcmp(case_name,"body-preview")||!strcmp(case_name,"body-transfer")||
     !strcmp(case_name,"body-flag")||!strcmp(case_name,"body-item")) {
   CHECK(players[0].unit_index==old&&players[0].team_index==_game_team_player&&!original_deleted[0],"failed model change replaced original player");
   CHECK(weapon_try_and_get(a)&&weapon_try_and_get(b)&&run(0)->gear.record.phase==_gear_idle&&!run(0)->gear.record.reserved_count,
    "failed model change erased originals or reserved gear");extraction_reset();return 0;
  }
  body=players[0].unit_index;unit=unit_get(body);
  if(!strcmp(case_name,"body-region-loaded"))
   CHECK(body_created_bsp==10&&activated_body==body,"character change did not attach and activate in the player's own region");
  CHECK(body!=old&&unit->definition_index==5&&unit->unit.player_index==player_handles[0]&&players[0].team_index==_game_team_covenant&&original_deleted[0],"native player did not adopt selected body");
  CHECK(weapon_get(a)->object.parent_object_index==NONE&&unit->unit.weapon_object_indices[0]==b&&weapon_get(b)->object.owner_player_index==player_handles[0],"character change copied, erased or misowned actual weapons");
  CHECK(weapon_get(a)->weapon.magazines[0].rounds_loaded==7&&weapon_get(b)->weapon.magazines[0].rounds_total==63&&
   unit->unit.desired_weapon_index==0,"character change refilled ammo or lost selected compatible weapon");
  CHECK(unit->object.body_vitality==.4f&&unit->object.shield_vitality==.3f&&unit->unit.grenade_counts[0]==2&&unit->unit.grenade_counts[1]==1&&
   unit->unit.active_camouflage==.6f&&TEST_FLAG(unit->unit.flags,_unit_super_camouflaged_bit)&&players[0].powerup_durations[0]==300,"character change healed, restocked or lost native powerup state");
  before=body_creations;generation=run(0)->gear.record.generation;touch(4,0);
  CHECK(players[0].unit_index==body&&body_creations==before&&run(0)->gear.record.generation==generation,"same selection recreated body or mutated stash");
  if(!strcmp(case_name,"body-spawn")) {
   definition=4;profile=NONE;variant=0;
   CHECK(extraction_player_spawn_profile(player_handles[0],&definition,&profile,&variant)&&definition==5&&profile==1,"respawn lost native faction body/profile");
   client=TRUE;connection=_game_connection_network_client;
   CHECK(!extraction_player_spawn_profile(player_handles[0],&definition,&profile,&variant),"client overrode native spawn profile");
   client=FALSE;connection=_game_connection_network_server;
  } else {
   touch(0,0);
   if(!strcmp(case_name,"body-region-loaded"))
    CHECK(weapon_created_bsp==10,"deployed weapon was not created in the player's own region");
   escape(0);CHECK(run(0)->gear.record.count==1,"selected character failed to bank native kit");
   memcpy(saved_id,run(0)->gear.record.items[0].id,GEAR_ID_BYTES);
   touch(3,0);CHECK(unit_get(players[0].unit_index)->definition_index==4,"UNSC body could not be restored");
   touch(0,0);CHECK(run(0)->gear.record.reserved_count==1&&!memcmp(saved_id,run(0)->gear.record.reserved[0].id,GEAR_ID_BYTES),"body change lost banked item identity");
   escape(0);CHECK(run(0)->gear.record.count==2&&!memcmp(saved_id,run(0)->gear.record.items[0].id,GEAR_ID_BYTES),"native role/deploy/bank loop duplicated or erased saved gear");
  }
  extraction_reset();return 0;
 }
 if(!strncmp(case_name,"faction-",8)) {
  struct gear_record saved;long old_count;
  if(!strcmp(case_name,"faction-saved")||!strcmp(case_name,"faction-confirm")||!strcmp(case_name,"faction-reserve")) {
   touch(0,0);a=pickup(0,1);weapon_get(a)->weapon.magazines[0].rounds_loaded=3;
   weapon_get(a)->weapon.magazines[0].rounds_total=37;escape(0);
  }
  enable_factions(!strcmp(case_name,"faction-transport")||!strcmp(case_name,"faction-transport-missing"));
  if(!strcmp(case_name,"faction-transport-missing"))names[4].name[0]=0;
  if(!strcmp(case_name,"faction-binding"))scenario.starting_profiles.count=1;
  if(!strcmp(case_name,"faction-duplicate"))strcpy(faction_profiles[1].name,faction_profiles[0].name);
  if(!strcmp(case_name,"faction-alias"))control_handles[3]=control_handles[0];
  advance(1);
  if(!strcmp(case_name,"faction-binding")||!strcmp(case_name,"faction-duplicate")||!strcmp(case_name,"faction-alias")) {
   CHECK(!extraction_owns_map(),"ambiguous/missing faction interface admitted");return 0;
  }
  CHECK(extraction_owns_map(),"valid native faction hub refused");
  if(!strcmp(case_name,"faction-default-deploy")) {
   CHECK(players[0].team_index==_game_team_player&&players[1].team_index==_game_team_player,
    "hub startup rewrote unselected player teams");
   touch(2,0);fail_write=TRUE;touch(0,0);
   CHECK(players[0].team_index==_game_team_player&&run(0)->phase==_extraction_hub,
    "failed deployment changed team");
   fail_write=FALSE;touch(0,0);
   CHECK(run(0)->phase==_extraction_deployed&&players[0].team_index==_game_team_human&&
    units[0].object.owner_team_index==_game_team_human&&players[1].team_index==_game_team_player&&team_updates==1,
    "confirmed default UNSC deployment did not match explicit UNSC allegiance");
   touch(4,1);touch(0,1);
   CHECK(run(1)->phase==_extraction_deployed&&players[1].team_index==_game_team_covenant&&
    units[1].object.owner_team_index==_game_team_covenant,"explicit Covenant deployment was overridden");
   return 0;
  }
  if(!strcmp(case_name,"faction-transport-missing")) {
   touch(4,0);
   CHECK(players[0].team_index==_game_team_player&&!file_count&&!weapon_count,"missing Spirit changed faction or reserved gear");
   touch(3,0);CHECK(players[0].team_index==_game_team_human,"available Pelican faction was refused");return 0;
  }
  if(!strcmp(case_name,"faction-invalid")) {
   faction_profiles[1].starting_health_modifier=1;touch(4,0);
   CHECK(players[0].team_index==_game_team_player&&!weapon_count,"unsupported vitality profile changed role or granted gear");
   faction_profiles[1].starting_health_modifier=0;faction_profiles[1].primary_weapon.rounds_loaded=21;touch(4,0);
   CHECK(players[0].team_index==_game_team_player&&!weapon_count,"over-capacity kit changed role");
   faction_profiles[1].primary_weapon.rounds_loaded=10;extra_grenades=TRUE;touch(4,0);
   CHECK(players[0].team_index==_game_team_player&&!weapon_count,"expanded grenades silently narrowed into a faction kit");
   extra_grenades=FALSE;faction_profiles[1].primary_weapon.weapon.index=NONE;touch(4,0);
   CHECK(players[0].team_index==_game_team_player&&!weapon_count,"missing kit tag changed role");return 0;
  }
  if(!strcmp(case_name,"faction-state")) {
   units[0].object.position.x=20;touch(4,0);CHECK(!team_updates,"field player changed faction");
   units[0].object.position.x=0;units[0].object.parent_object_index=55;touch(4,0);
   CHECK(!team_updates,"seated player changed faction");units[0].object.parent_object_index=NONE;
   units[0].unit.grenade_throw_state=1;touch(4,0);CHECK(!team_updates,"throwing player changed faction");
   units[0].unit.grenade_throw_state=_unit_grenade_throw_idle;
   device_groups[9].actual_value=0;touch(4,0);CHECK(!team_updates,"unpowered choice changed faction");
   device_groups[9].actual_value=1;
  }
  if(!strcmp(case_name,"faction-choice"))units[0].unit.actor_index=7;
  before=weapon_count;
  touch(4,0);touch(3,1);
  CHECK(players[0].team_index==_game_team_covenant&&units[0].object.owner_team_index==_game_team_covenant&&
   players[1].team_index==_game_team_human&&units[1].object.owner_team_index==_game_team_human,
   "per-player faction choice changed another player or missed native allegiance");
  CHECK(!control_updates[3]&&!control_updates[4]&&weapon_count==before,
   "selection toggled shared state or granted a starter kit");
  if(!strcmp(case_name,"faction-choice")) {
   CHECK(team_updates==2&&actor_team_updates==1,"native actor allegiance refresh not reused");return 0;
  }
  if(!strcmp(case_name,"faction-transport")) {
   units[0].object.parent_object_index=dropship_handles[1];units[0].unit.parent_seat_index=0;
   CHECK(extraction_player_dropship(&units[0])==dropship_handles[1],"Covenant choice did not select Spirit");
   touch(3,0);CHECK(players[0].team_index==_game_team_covenant,"seated passenger switched factions");
   units[0].object.parent_object_index=dropship_handles[0];
   CHECK(extraction_player_dropship(&units[0])==NONE,"Covenant choice boarded UNSC transport");return 0;
  }
  old_count=weapon_count;
  if(!strcmp(case_name,"faction-reserve")) {
   fail_write=TRUE;touch(0,0);CHECK(weapon_count==old_count&&run(0)->phase==_extraction_hub,
    "failed reservation issued starter equipment");return 0;
  }
  if(!strcmp(case_name,"faction-confirm")) {
   fail_confirm=TRUE;touch(0,0);
   CHECK(run(0)->phase==_extraction_cancelling&&run(0)->gear.record.phase==_gear_reserved,
    "failed confirmation issued a faction run");
   for(a=0;a<4;a++)CHECK(units[0].unit.weapon_object_indices[a]==NONE,"failed confirmation left kit or saved weapon usable");
   CHECK(!units[0].unit.grenade_counts[1],"failed confirmation left starter grenades");
   fail_confirm=fail_write=FALSE;advance(120);
   CHECK(run(0)->gear.record.phase==_gear_idle&&run(0)->gear.record.count==1,"saved weapon refund lost after kit rollback");return 0;
  }
  touch(0,0);CHECK(run(0)->phase==_extraction_deployed,"valid faction deployment refused");
  CHECK(weapon_get(units[0].unit.weapon_object_indices[!strcmp(case_name,"faction-saved")?1:0])->definition_index==2,
   "Covenant kit not granted through native inventory");
  CHECK(units[0].unit.grenade_counts[1]==2,"Covenant grenade kit missing");
  touch(3,0);CHECK(players[0].team_index==_game_team_covenant,"deployed player changed faction");
  if(!strcmp(case_name,"faction-kit")) {
   touch(0,1);CHECK(run(1)->phase==_extraction_deployed&&weapon_get(units[1].unit.weapon_object_indices[0])->definition_index==1,
    "UNSC player did not receive its separate native kit");
   CHECK(units[1].unit.grenade_counts[0]==1,"starter grenades stacked with currently carried grenades");return 0;
  }
  if(!strcmp(case_name,"faction-state"))return 0;
  CHECK(!strcmp(case_name,"faction-saved"),"unknown faction case");
  CHECK(run(0)->gear.record.reserved_count==1&&weapon_get(units[0].unit.weapon_object_indices[0])->definition_index==1,
   "starter kit displaced or reserved itself as owned gear");
  CHECK(weapon_get(units[0].unit.weapon_object_indices[0])->weapon.magazines[0].rounds_loaded==3&&
   weapon_get(units[0].unit.weapon_object_indices[0])->weapon.magazines[0].rounds_total==37,
   "starter kit overwrote saved weapon ammunition");
  escape(0);CHECK(run(0)->gear.record.count==2,"faction escape failed to bank owned and recovered equipment");
  saved=run(0)->gear.record;touch(0,0);CHECK(run(0)->phase==_extraction_deployed&&run(0)->gear.record.reserved_count==2,
   "faction equipment did not redeploy");
  CHECK(run(0)->gear.record.reserved_grenades[1]==2&&units[0].unit.grenade_counts[1]==2,
   "starter kit stacked with recovered grenades on redeployment");
  escape(0);CHECK(run(0)->gear.record.count==2&&!memcmp(saved.items[0].id,run(0)->gear.record.items[0].id,GEAR_ID_BYTES)&&
   !memcmp(saved.items[1].id,run(0)->gear.record.items[1].id,GEAR_ID_BYTES),"redeployment duplicated faction equipment identities");
  return 0;
 }
 if(!strncmp(case_name,"transport-",10)) {
  short faction=!strcmp(case_name,"transport-covenant")||
                !strcmp(case_name,"transport-callback-spirit-escrow-outage")?1:0;
  long craft=dropship_handles[faction],loot;
  boolean split_routes=!strncmp(case_name,"transport-called-split",22);
  boolean managed_call=!strcmp(case_name,"transport-called-managed-detour");
  boolean spirit_retry=!strcmp(case_name,"transport-spirit-return-retry");
  boolean spirit_return=spirit_retry||!strcmp(case_name,"transport-spirit-return");
  boolean retry_return=spirit_retry||!strcmp(case_name,"transport-pelican-return-retry");
  boolean managed_return=spirit_return||retry_return||!strcmp(case_name,"transport-pelican-return");
  boolean stash_space=!strcmp(case_name,"transport-stash-space");
  if(stash_space) {
   struct gear_record filled;
   touch(0,0);pickup(0,1);escape(0);
   filled=run(0)->gear.record;
   CHECK(filled.count==1,"native stash seed missing");
   for(a=1;a<GEAR_CAPACITY;a++) {
    filled.items[a]=filled.items[0];
    filled.items[a].id[0]^=(byte)a;
   }
   filled.count=GEAR_CAPACITY;
   filled.grenades[0]=filled.grenades[1]=SHORT_MAX;
   CHECK(gear_commit(&run(0)->gear,&filled),"could not seed near-capacity stash");
  }
  extraction_reset();scenario.object_names.count=5;
  if(!strncmp(case_name,"transport-called",16)) {
   scenario.device_groups.count=12;scenario.device_groups.address=authored_groups;
   strcpy(authored_groups[10].name,"extraction_pelican_called");
   strcpy(authored_groups[11].name,managed_call?"extraction_pelican_boarded":"extraction_spirit_called");
   device_groups[10].actual_value=device_groups[11].actual_value=1.f;
   if(split_routes) {
    scenario.object_names.count=11;scenario.trigger_volumes.count=4;
    names[1].name[0]=volumes[0].name[0]=0;
    for(a=5;a<9;a++)names[a].name[0]=0;
    strcpy(names[9].name,"extraction_pelican_activate");
    strcpy(names[10].name,"extraction_spirit_activate");
    strcpy(volumes[2].name,"extraction_pelican_zone");
    strcpy(volumes[3].name,"extraction_spirit_zone");
    controls[5].object.name_index=9;controls[6].object.name_index=10;
    controls[5].object.position.x=20;controls[6].object.position.x=30;
    controls[5].device.position_group_index=6;controls[6].device.position_group_index=7;
    controls[5].device.power_group_index=3;controls[6].device.power_group_index=4;
    if(!strcmp(case_name,"transport-called-split-missing"))volumes[3].name[0]=0;
    if(!strcmp(case_name,"transport-called-split-alias"))controls[6].device.power_group_index=10;
   }
   if(!strcmp(case_name,"transport-called-duplicate"))strcpy(authored_groups[11].name,authored_groups[10].name);
   if(!strcmp(case_name,"transport-called-capacity"))device_group_table.maximum_count=10;
   if(!strcmp(case_name,"transport-called-missing"))scenario.object_names.count=3;
   if(!strcmp(case_name,"transport-called-alias")) {
    strcpy(authored_groups[1].name,authored_groups[10].name);authored_groups[10].name[0]=0;
   }
  }
  if(!strcmp(case_name,"transport-admission-deployment")||!strcmp(case_name,"transport-admission-evacuation")||
     !strcmp(case_name,"transport-admission-pilot")||!strcmp(case_name,"transport-pilot-receipt")||
     !strcmp(case_name,"transport-callback-settlement-fault")||stash_space) {
   scenario.device_groups.count=12;scenario.device_groups.address=authored_groups;
   strcpy(authored_groups[10].name,"extraction_pelican_boarded");
   strcpy(authored_groups[11].name,"extraction_pelican_landed");
  }
  if(!strcmp(case_name,"transport-callback-recording")||!strcmp(case_name,"transport-callback-aborted-recording")||
     !strncmp(case_name,"transport-admission-recorded-",29)) {
   scenario.device_groups.count=11;scenario.device_groups.address=authored_groups;
   strcpy(authored_groups[10].name,"extraction_pelican_boarded");
  }
  if(!strncmp(case_name,"transport-boarded",17)) {
   scenario.device_groups.count=12;scenario.device_groups.address=authored_groups;
   strcpy(authored_groups[10].name,"extraction_pelican_boarded");
   strcpy(authored_groups[11].name,"extraction_spirit_boarded");
   device_groups[10].actual_value=device_groups[11].actual_value=1.f;
   if(!strncmp(case_name,"transport-boarded-squad-call",28)) {
    if(!strcmp(case_name,"transport-boarded-squad-call-mission"))
     strcpy(authored_groups[8].name,"extraction_squad_01_ready");
    scenario.object_names.count=11;
    for(a=5;a<9;a++)names[a].name[0]=0;
    for(a=0;a<2;a++) {
     snprintf(names[9+a].name,32,"extraction_squad_%02d",(int)a+1);
     controls[5+a].object.name_index=9+a;
     controls[5+a].device.position_group_index=6+a;
     controls[5+a].device.power_group_index=3;
    }
   }
   if(!strcmp(case_name,"transport-boarded-duplicate"))strcpy(authored_groups[11].name,authored_groups[10].name);
   if(!strcmp(case_name,"transport-boarded-capacity"))device_group_table.maximum_count=10;
   if(!strcmp(case_name,"transport-boarded-missing"))scenario.object_names.count=3;
   if(!strcmp(case_name,"transport-boarded-alias")) {
    strcpy(authored_groups[0].name,authored_groups[10].name);authored_groups[10].name[0]=0;
   }
  }
  if(!strncmp(case_name,"transport-landed",16)||!strncmp(case_name,"transport-hover-",16)) {
   scenario.device_groups.count=12;scenario.device_groups.address=authored_groups;
   strcpy(authored_groups[10].name,"extraction_pelican_landed");
   strcpy(authored_groups[11].name,"extraction_spirit_landed");
   if(!strcmp(case_name,"transport-landed-alias")) {
    strcpy(authored_groups[0].name,authored_groups[10].name);authored_groups[10].name[0]=0;
   }
  }
  if(managed_return) {
   scenario.trigger_volumes.count=5;strcpy(volumes[4].name,spirit_return?"spirit_return":"pelican_return");
   scenario.device_groups.count=12;scenario.device_groups.address=authored_groups;
   strcpy(authored_groups[10].name,spirit_return?"extraction_spirit_boarded":"extraction_pelican_boarded");
   strcpy(authored_groups[11].name,spirit_return?"extraction_spirit_landed":"extraction_pelican_landed");
  }
  if(!strcmp(case_name,"transport-binding"))names[3].runtime_object_type=0;
  if(!strcmp(case_name,"transport-duplicate"))strcpy(names[4].name,"extraction_pelican");
  if(!strcmp(case_name,"transport-missing-faction"))scenario.object_names.count=4;
  for(a=0;a<2;a++) {
   dropships[a].definition_index=300;dropships[a].object.body_vitality=1;
   dropships[a].object.position.x=20;dropships[a].object.up.k=1;
   dropships[a].object.flags|=FLAG(_object_on_ground_bit);dropships[a].vehicle.on_ground_ticks=5;
  }
  if(!strncmp(case_name,"transport-hover-",16)) {
   boolean paid=strstr(case_name,"-fare-")!=NULL;
   boolean delayed=strstr(case_name,"-pending-")!=NULL;
   boolean retry_fare=strstr(case_name,"-retry-")!=NULL;
   boolean failed_fare=strstr(case_name,"-failed-")!=NULL;
   boolean exit_fare=strstr(case_name,"-exit-")!=NULL;
   boolean hover_home=!strncmp(case_name,"transport-hover-home-",21);
   short faction=strstr(case_name,"spirit")!=NULL;
   long craft=dropship_handles[faction];
   struct unit_datum *ship=&dropships[faction];
   short group=10+faction;
   strcpy(transport_scripts[0].name,faction?"gs_spirit_hover_field":"gs_pelican_hover_field");
   transport_scripts[0].script_type=_hs_script_static;
   transport_scripts[0].return_type=_hs_type_boolean;
   scenario.hs_scripts.count=1;scenario.hs_scripts.address=transport_scripts;
   if(hover_home) {
    strcpy(transport_scripts[1].name,faction?"gs_spirit_hover_home":"gs_pelican_hover_home");
    transport_scripts[1].script_type=_hs_script_static;
    transport_scripts[1].return_type=_hs_type_boolean;
    scenario.hs_scripts.count=2;
    scenario.trigger_volumes.count=5;
    strcpy(volumes[4].name,faction?"spirit_return":"pelican_return");
    strcpy(authored_groups[11-faction].name,faction?"extraction_spirit_boarded":"extraction_pelican_boarded");
   }
   players[faction].team_index=units[faction].object.owner_team_index=faction?_game_team_covenant:_game_team_human;
   human_plane_aircraft=craft;
   ship->object.parent_object_index=ship->object.first_child_object_index=NONE;
   ship->object.flags &= ~FLAG(_object_on_ground_bit);
   ship->vehicle.on_ground_ticks=0;
   ship->vehicle.flags=FLAG(_vehicle_hovering_bit);
   ship->object.position.x=0;
   if(paid) {
    scenario.object_names.count=10;
    for(a=5;a<9;a++) names[a].name[0]=0;
    strcpy(names[9].name,"extraction_squad_01");
    controls[5].object.name_index=9;
    controls[5].device.position_group_index=6;
    controls[5].device.power_group_index=3;
    strcpy(authored_groups[8].name,"extraction_squad_01_ready");
   }
   advance(1);
   if(paid) touch(5,faction);
   touch(0,faction);
   CHECK(run(faction)->phase==_extraction_deployed,"fixture could not deploy from the hub");
   CHECK(!device_groups[group].actual_value &&
         !unit_can_enter_seat(unit_handles[faction],craft,0,NULL),"field opt-in bypassed hub landing");
   if(hover_home) {
    ship->object.position.x=7.f;
    ship->object.flags|=FLAG(_object_on_ground_bit);
    advance(1);
    CHECK(!device_groups[group].actual_value&&!extraction_transport_can_board(unit_handles[faction],craft,0),
     "home hover accepted ground contact");
    ship->object.flags&=~FLAG(_object_on_ground_bit);
    advance(1);
    if(paid) {
     struct extraction_run *r=run(faction);
     struct gear_record funded=r->gear.record;
     struct player_datum *buyer=&players[faction];
     unsigned long gen;
     char const *message;
     extraction.faction_hubs[faction]=extraction.return_zone;
     extraction.pools.fares[faction]=37;
     strcpy(extraction.pools.destinations[faction],"Ridge");
     CHECK(!extraction_transport_can_board(unit_handles[faction],craft,0),"free boarding on paid insertion");
     message=extraction_apply_field_action(r,buyer,funded.generation,_extraction_terminal_book_ride,2);
     CHECK(!r->booked_fare&&strstr(message,"Insufficient"),"unfunded ride: %s",message);
     funded.credits=50;
     CHECK(gear_commit(&r->gear,&funded),"fund ride");
     gen=r->gear.record.generation;
     extraction_apply_field_action(r,buyer,gen-1,_extraction_terminal_book_ride,2);
     CHECK(!r->booked_fare,"stale booking");
     message=extraction_apply_field_action(r,buyer,gen,_extraction_terminal_book_ride,2);
     CHECK(r->booked_fare==37&&r->gear.record.credits==50,"book at home: %s",message);
     extraction.guidance_arrow=0;
     /* Home ends at x=5 and the return pad starts at x=6. */
     real home_x=units[faction].object.position.x;
     units[faction].object.position.x=5.5f;
     advance(1);
     CHECK(r->booked_fare==37&&r->gear.record.credits==50,"lost ticket walking from terminal to pad");
     extraction_update_guidance(r,buyer);
     CHECK(hud_terminal_object[faction]==craft,"booking did not mark the buyer's aircraft");
     buyer->action_result=_player_action_result_enter_vehicle;
     buyer->action_object_index=dropship_handles[!faction];
     extraction_update_guidance(r,buyer);
     CHECK(hud_terminal_object[faction]==craft,"another seat hid the booked aircraft");
     buyer->action_object_index=craft;
     extraction_update_guidance(r,buyer);
     CHECK(hud_terminal_object[faction]==NONE,"boarding marker overlaps native seat offer");
     buyer->action_result=buyer->action_object_index=NONE;
     extraction_update_guidance(r,buyer);
     CHECK(hud_terminal_object[faction]==craft,"backing away lost boarding guidance");
     struct extraction_terminal_view quote={0};
     extraction_terminal_wallet_view(r,&quote);
     extraction_terminal_field_status(r,buyer,&quote);
     CHECK(quote.credits==13&&quote.held_fare==37&&strstr(quote.ride_label,"37 cr held"),"fare hold shown as payment");
     CHECK(!extraction_can_afford_supply(r,14)&&extraction_can_afford_supply(r,13),"supply spent held fare");
     extraction_apply_field_action(r,buyer,gen,_extraction_terminal_cancel_ride,2);
     CHECK(!r->booked_fare&&r->gear.record.credits==50,"cancellation changed credits");
     extraction_update_guidance(r,buyer);
     CHECK(hud_terminal_object[faction]==NONE,"cancelled booking still marked the hull");
     extraction_apply_field_action(r,buyer,gen,_extraction_terminal_book_ride,2);
     CHECK(!r->booked_fare,"walking between volumes allowed a new purchase");
     units[faction].object.position.x=home_x;
     extraction_terminal_wallet_view(r,&quote);
     extraction_terminal_field_status(r,buyer,&quote);
     CHECK(quote.credits==50&&!quote.held_fare&&strstr(quote.ride_label,"Book"),"stale fare after cancellation");
     ship->object.damage_flags|=FLAG(_object_dead_bit);
     extraction_apply_field_action(r,buyer,gen,_extraction_terminal_book_ride,2);
     CHECK(!r->booked_fare&&r->gear.record.credits==50,"destroyed ship accepted booking");
     ship->object.damage_flags&=~FLAG(_object_dead_bit);
     extraction_apply_field_action(r,buyer,gen,_extraction_terminal_book_ride,2);
     CHECK(!extraction_ride_ticket(r,faction,craft+0x10000),"replacement hull inherited booking");
     extraction_update_guidance(r,buyer);
     CHECK(hud_terminal_object[faction]==craft,"rebooking did not restore the marker");
     fixture_aircraft_bsp=10;
     fixture_unit_bsp=9;
     advance(1);
     CHECK(!r->booked_fare&&r->gear.record.credits==50&&hud_terminal_object[faction]==NONE,
           "cross-region ticket or marker survived before boarding");
     fixture_unit_bsp=fixture_aircraft_bsp=NONE;
     extraction_apply_field_action(r,buyer,gen,_extraction_terminal_book_ride,2);
     units[faction].object.parent_object_index=craft;units[faction].unit.parent_seat_index=0;
     advance(1);
     CHECK(r->ride_boarded&&r->gear.record.credits==50,"boarded charge before arrival");
     CHECK(hud_terminal_object[faction]==NONE,"seated buyer still directed to board");
     extraction.guidance_arrow=NONE;
     CHECK(extraction_transport_crew_ready(faction,craft),"booked insertion did not become ready");
     if(faction) remote_account[0]++; else profile=FALSE;
     CHECK(!extraction_transport_crew_ready(faction,craft),"changed owner released paid departure");
     if(faction) remote_account[0]--; else profile=TRUE;
     CHECK(extraction_transport_crew_ready(faction,craft)&&r->gear.record.credits==50,"restoring identity charged or lost booking");
    }
    CHECK(extraction.dropship_hover_home[faction]&&device_groups[group].actual_value==1.f&&
     extraction_transport_can_board(unit_handles[faction],craft,0)&&!extraction_transport_brake_at_pad(craft),
     "airborne hub transfer did not publish native boarding");
   }
   ship->object.position.x=20;
   units[faction].object.parent_object_index=craft;units[faction].unit.parent_seat_index=0;
   recorded_aircraft=craft;advance(1);
   CHECK(!device_groups[group].actual_value&&!extraction_transport_can_disembark(&units[faction]),
         "active playback opened a hovering transfer");
   recorded_aircraft=NONE;
   if(paid) {
    units[faction].object.damage_flags|=FLAG(_object_dead_bit);
    extraction_ride_arrived(run(faction),faction,craft);
    CHECK(run(faction)->gear.record.credits==50,"charged dead passenger");
    units[faction].object.damage_flags&=~FLAG(_object_dead_bit);
   }
   publish_failure=delayed;
   fail_write=retry_fare||failed_fare||exit_fare;
   advance(1);
   if(fail_write) {
    struct extraction_run *r=run(faction);
    unsigned long generation=r->gear.record.generation;
    fail_write=failed_fare;
    if(exit_fare) {
     CHECK(r->booked_fare==37&&extraction_transport_can_disembark(&units[faction]),"pending fare blocked exit");
     unit_exit_seat_end(unit_handles[faction]);
     units[faction].unit.animation.state=_unit_state_idle;
     units[faction].object.position.x=20.f;advance(TICKS_PER_SECOND+1);
     CHECK(!r->booked_fare&&r->gear.record.generation==generation&&r->gear.record.credits==50,
           "detached passenger retained fare or was charged later");
     return 0;
    }
    advance(TICKS_PER_SECOND-1);
    CHECK(r->booked_fare==37&&r->gear.record.credits==50&&r->gear.record.generation==generation,
          "fare hold lost or retried early");
    advance(1);fail_write=FALSE;
    if(failed_fare) {
     CHECK(!r->booked_fare&&extraction_transport_can_disembark(&units[faction]),"failed debit trapped rider");
     advance(TICKS_PER_SECOND+1);
     CHECK(r->gear.record.credits==50&&r->gear.record.generation==generation,"late debit after release");
     return 0;
    }
    CHECK(!r->booked_fare&&r->gear.record.generation==generation+1,"fare retry did not settle once");
   }
   if(delayed) {
    struct extraction_run *r=run(faction);
    unsigned long generation=r->gear.record.generation;
    CHECK(r->gear.pending&&r->gear.record.credits==13&&!r->booked_fare,"unconfirmed fare not retained");
    advance(TICKS_PER_SECOND+1);
    CHECK(r->gear.pending&&r->gear.record.generation==generation&&r->gear.record.credits==13,"fare replayed during retry");
    publish_failure=FALSE;advance(TICKS_PER_SECOND);
    CHECK(!r->gear.pending&&r->gear.record.generation==generation&&r->gear.record.credits==13,"fare flush changed receipt");
   }
   if(paid) {
    CHECK(run(faction)->gear.record.credits==13&&!run(faction)->booked_fare,"arrival fare not settled");
    extraction_ride_arrived(run(faction),faction,craft);
    CHECK(run(faction)->gear.record.credits==13,"repeated receipt charged twice");
   }
   CHECK(extraction.dropship_hover_transfer[faction], "compiled hover marker was not bound");
   scenario.structure_bsp_references.count=11;
   fixture_unit_bsp=9;fixture_control_bsp=10;
   CHECK(!extraction_transport_landed(faction,craft), "hover opened in an overlapping but different region");
   fixture_unit_bsp=10;
   CHECK(extraction_transport_landed(faction,craft), "hover failed in the native field terminal region");
   extraction.faction_hubs[0]=5;extraction.faction_hub_bsps[0]=9;extraction.separate_hubs=TRUE;
   ship->object.position.z=1.f;
   CHECK(extraction_transport_at_field(faction,craft),"a different BSP's hub masked the field");
   fixture_unit_bsp=9;
   CHECK(extraction_in_faction_hub(0,craft),"a different BSP's field masked the hub");
   fixture_control_bsp=9;
   CHECK(!extraction_in_faction_hub(0,craft)&&!extraction_transport_at_field(faction,craft),
         "overlap exclusions were lost within one BSP");
   ship->object.position.z=0.f;
   extraction.faction_hubs[0]=extraction.faction_hub_bsps[0]=NONE;extraction.separate_hubs=FALSE;
   fixture_unit_bsp=fixture_control_bsp=NONE;
   scenario.structure_bsp_references.count=0;
   CHECK(device_groups[group].actual_value==1.f, "hover readiness was not published");
   CHECK(extraction_transport_can_disembark(&units[faction]) && extraction_transport_uses_hover_exit(&units[faction]),
         "authored field hover did not permit a native passenger transfer");
   CHECK(extraction_transport_passenger_prompt(&units[faction]) &&
     !wcscmp(extraction_transport_passenger_prompt(&units[faction]),L"Press %action to deploy"),
     "hover transfer did not display a bound deployment action");
   CHECK(run(faction)->field_reached,"hovering insertion did not mark field arrival");
   native_animation_graph.unit_seats=(struct tag_block){1,&native_animation_seat};
   native_animation_graph.animations=(struct tag_block){2,native_animations};
   native_animation_seat.animations=(struct tag_block){9,native_animation_indices};
   native_animation_indices[8].animation_index=1;
   native_animations[1].frame_count=4;
   wall=TRUE;
   extraction.admitted=FALSE;
   CHECK(!unit_try_voluntary_seat_exit(unit_handles[faction]) &&
         units[faction].unit.animation.state!=_unit_state_exiting_seat,
         "unmanaged native hover skipped passenger exit clearance");
   CHECK(unit_try_and_exit_seat(unit_handles[faction]),
         "unmanaged scripted exit inherited the voluntary hover restriction");
   units[faction].unit.animation.state=_unit_state_idle;
   wall=FALSE;
   CHECK(unit_try_voluntary_seat_exit(unit_handles[faction]),
         "clear unmanaged hover could not transfer a passenger");
   units[faction].unit.animation.state=_unit_state_idle;
   extraction.admitted=TRUE;
   wall=TRUE;
   CHECK(!unit_try_and_exit_seat(unit_handles[faction]) &&
         units[faction].unit.animation.state!=_unit_state_exiting_seat,
         "blocked exit started a hover disembarkation");
   wall=FALSE;
   CHECK(unit_try_and_exit_seat(unit_handles[faction]) &&
         units[faction].unit.animation.state==_unit_state_exiting_seat && observed_root_frame==3,
         "the native exit clip did not start after clearance");
   units[faction].unit.animation.state=_unit_state_idle;
   units[faction].unit.player_index=NONE;
   CHECK(unit_try_and_exit_seat(unit_handles[faction]) &&
         units[faction].unit.animation.state==_unit_state_exiting_seat,
         "a scripted infantry rider could not play its native exit while hovering");
   units[faction].unit.player_index=player_handles[faction];
   ship->vehicle.flags=0;advance(1);
   CHECK(!device_groups[group].actual_value && !extraction_transport_can_disembark(&units[faction]),
         "released hover left the passenger gate open");
   ship->vehicle.flags=FLAG(_vehicle_hovering_bit);
   human_plane_aircraft=NONE;advance(1);
   CHECK(!device_groups[group].actual_value && !extraction_transport_can_disembark(&units[faction]),
         "a vehicle without native hover opened the field gate");

   human_plane_aircraft=craft;
   unit_exit_seat_end(unit_handles[faction]);
   units[faction].unit.animation.state=_unit_state_idle;
   units[faction].object.position.x=20;
   if(paid) {
    CHECK(run(faction)->squad==0&&!extraction_squad_objectives_ready(run(faction)),"wrong mission");
    pickup(faction,1);
    touch(1,faction); advance(1);
    CHECK(run(faction)->phase==_extraction_deployed,"mission bypassed");
    device_groups[8].actual_value=1.f;
   }
   touch(1,faction);advance(300);
   CHECK(run(faction)->phase==_extraction_ready &&
         unit_can_enter_seat(unit_handles[faction],craft,0,NULL),"a ready crew could not board at a field hover");
   units[faction].object.parent_object_index=craft;
   units[faction].unit.parent_seat_index=0;advance(1);
   CHECK(run(faction)->dropship==craft,"hover pickup failed to register physical boarding");
   if(paid) {
    CHECK(extraction_transport_crew_ready(faction,craft),"eligible pickup crew not ready");
    if(faction) remote_account[0]++; else profile=FALSE;
    CHECK(!extraction_transport_can_board(unit_handles[faction],craft,0)&&
     !extraction_transport_crew_ready(faction,craft),"changed account accepted for evacuation");
    if(faction) remote_account[0]--; else profile=TRUE;
    device_groups[8].actual_value=0.f;
    CHECK(!extraction_transport_crew_ready(faction,craft),"revoked objective permitted pickup");
    device_groups[8].actual_value=1.f;
    CHECK(extraction_transport_crew_ready(faction,craft),"restored pickup remained locked");
   }
   recorded_aircraft=craft;ship->object.position.x=hover_home?7.f:0.f;advance(1);
   CHECK(run(faction)->phase==_extraction_ready,"active return recording settled the run");
   recorded_aircraft=NONE;
   if(paid && hover_home) {
    CHECK(!unit_try_voluntary_seat_exit(unit_handles[faction]) &&
      units[faction].unit.animation.state!=_unit_state_exiting_seat,
      "Action during HQ arrival started an exit before occupied banking");
   }
   advance(1);
   if(hover_home) {
    CHECK(run(faction)->phase==_extraction_returned&&
      !extraction.dropship_return_stop[faction]&&device_groups[group].actual_value==1.f&&
      extraction_transport_can_disembark(&units[faction])&&extraction_transport_uses_hover_exit(&units[faction]),
      "native airborne return did not bank and release the passenger");
    wall=TRUE;
    CHECK(!unit_try_voluntary_seat_exit(unit_handles[faction]),"blocked home exit skipped native clearance");
    wall=FALSE;
    CHECK(unit_try_voluntary_seat_exit(unit_handles[faction]),"clear home hover exit failed");
    if(paid) {
     struct extraction_run *r=run(faction);
     byte item_id[GEAR_ID_BYTES];
     long weapon;
     unsigned long generation;
     CHECK(r->gear.record.credits==63&&r->gear.record.count==1&&r->gear.record.completed_operations==1&&
      r->report.paid==50,"first mission bank");
     memcpy(item_id,r->gear.record.items[0].id,sizeof(item_id));
     unit_exit_seat_end(unit_handles[faction]);units[faction].unit.animation.state=_unit_state_idle;
     units[faction].object.position.x=0.f;advance(3);
     generation=r->gear.record.generation;
     if(!faction) {
      struct extraction_terminal_view view={0};
      players[0].action_result=_player_action_result_touch_device;
      players[0].action_object_index=control_handles[2];
      CHECK(extraction_terminal_read(player_handles[0],unit_handles[0],control_handles[2],&view)&&
       strstr(view.report_title,"MISSION COMPLETE")&&strstr(view.report_title,"+50 cr")&&
       extraction_terminal_take_report(player_handles[0],unit_handles[0],control_handles[2]),
       "missing occupied return debrief");
      CHECK(r->phase==_extraction_returned&&r->gear.record.generation==generation,"report changed the bank");
      CHECK(strstr(extraction_terminal_apply(player_handles[0],unit_handles[0],control_handles[2],generation,
       _extraction_terminal_deploy_one,NONE,NONE),"Deployment started"),"redeploy from the bank failed");
     } else {
      touch(2,faction);
      CHECK(r->hud_bank.page==_extraction_bank_report&&r->report.presented&&
       r->phase==_extraction_returned&&r->gear.record.generation==generation,"guest report restarted the run");
      touch(0,faction);
     }
     CHECK(r->phase==_extraction_deployed&&!r->booked_fare&&!r->ride_boarded&&
      !extraction_squad_objectives_ready(r),"redeploy did not reset objective and fare");
     weapon=units[faction].unit.weapon_object_indices[0];
     CHECK(weapon!=NONE&&weapon_get(weapon)->weapon.magazines[0].rounds_total==63,"reissued ammo");
     extraction.faction_hubs[faction]=extraction.return_zone;
     if(faction) {
      unsigned long use=FLAG(_unit_control_action_bit);
      int step;
      players[1].action_result=_player_action_result_reload;players[1].action_object_index=NONE;
      input_queues[1].latched_control_flags=FLAG(_unit_control_integrated_light_bit);
      CHECK(extraction_field_input(player_handles[1],use)&&r->field_hud.open,"guest HQ kit locked");
      input_queues[1].latched_control_flags=0;
      for(step=0;step<16&&r->field_hud.action!=_extraction_terminal_book_ride;step++) {
       extraction_field_input(player_handles[1],0);
       extraction_field_input(player_handles[1],use);
      }
      CHECK(strstr(last_remote_notice,"Spirit")&&strstr(last_remote_notice,"Ridge")&&strstr(last_remote_notice,"37"),
       "missing guest quote: %s",last_remote_notice);
      extraction_field_input(player_handles[1],0);
      input_queues[1].latched_control_flags=FLAG(_unit_control_integrated_light_bit);
      extraction_field_input(player_handles[1],use);
      input_queues[1].latched_control_flags=0;
      extraction_field_input(player_handles[1],0);
      CHECK(r->booked_fare==37&&r->field_hud.action==_extraction_terminal_cancel_ride,"guest booking failed: %s",last_remote_notice);
      for(int attempt=0;attempt<2;attempt++) {
       input_queues[1].latched_control_flags=FLAG(_unit_control_integrated_light_bit);
       extraction_field_input(player_handles[1],use);
       input_queues[1].latched_control_flags=0;
       extraction_field_input(player_handles[1],0);
       CHECK(r->booked_fare==(attempt?37:0)&&r->gear.record.credits==63&&
        r->field_hud.action==(attempt?_extraction_terminal_cancel_ride:_extraction_terminal_book_ride),
        "guest cancellation or rebooking needed another press or spent credits");
      }
     } else extraction_apply_field_action(r,&players[faction],r->gear.record.generation,_extraction_terminal_book_ride,2);
     CHECK(extraction_transport_can_board(unit_handles[faction],craft,0),"second insertion refused");
     units[faction].object.parent_object_index=craft;units[faction].unit.parent_seat_index=0;advance(1);
     ship->object.position.x=20.f;advance(3);
     CHECK(r->gear.record.credits==26&&r->field_reached,"second ride debit");
     unit_exit_seat_end(unit_handles[faction]);units[faction].unit.animation.state=_unit_state_idle;
     units[faction].object.position.x=20.f;advance(900);
     CHECK(r->phase==_extraction_deployed,"timer expired deployment");
     device_groups[8].actual_value=1.f;touch(1,faction);advance(300);
     CHECK(r->phase==_extraction_ready&&extraction_transport_can_board(unit_handles[faction],craft,0),"free evacuation refused");
     units[faction].object.parent_object_index=craft;units[faction].unit.parent_seat_index=0;advance(1);
     ship->object.position.x=7.f;
     if(delayed) {
      /* Allow escrow, then lose confirmation of the actual reward. */
      writes_before_publish_failure=1;publish_failure=TRUE;advance(1);
      generation=r->gear.record.generation;
      CHECK(r->gear.pending&&r->gear.record.completed_operations==2&&r->gear.record.credits==76,"missing published reward");
      advance(TICKS_PER_SECOND+1);
      CHECK(r->gear.pending&&r->gear.record.generation==generation&&r->gear.record.credits==76,"reward replay during retry");
      publish_failure=FALSE;
     } else {
     fail_write=TRUE;advance(1);fail_write=FALSE;
     CHECK(r->phase==_extraction_ready&&r->blocked&&r->gear.record.credits==26&&
       weapon_try_and_get(weapon)&&extraction_transport_can_disembark(&units[faction])&&
       !extraction_transport_awaits_bank(unit_handles[faction],&units[faction]),
       "failed banking trapped the rider or consumed inventory");
     }
     advance(TICKS_PER_SECOND);
     if(delayed) CHECK(!r->gear.pending&&r->gear.record.generation==generation,"reward was rewritten on confirmation");
     CHECK(r->phase==_extraction_returned&&r->gear.record.completed_operations==2&&r->gear.record.extractions==2&&
      r->gear.record.count==1&&!memcmp(item_id,r->gear.record.items[0].id,sizeof(item_id))&&
      r->gear.record.credits==76&&r->report.paid==50,"second mission bank");
     generation=r->gear.record.generation;advance(60);
     CHECK(r->gear.record.generation==generation&&r->gear.record.credits==76,"replayed bank");
    }
    return 0;
   }
   CHECK(run(faction)->phase==_extraction_ready,"a hub hover settled a field-only route");
   ship->vehicle.flags=0;ship->vehicle.on_ground_ticks=5;
   ship->object.flags|=FLAG(_object_on_ground_bit);advance(1);
   CHECK(run(faction)->phase==_extraction_returned,"grounded return failed to settle the hover operation");
   return 0;
  }
  advance(1);
  if(!strcmp(case_name,"transport-landed-egress")) {
   native_animation_graph.unit_seats=(struct tag_block){1,&native_animation_seat};
   native_animation_seat.animations=(struct tag_block){9,native_animation_indices};
   native_animation_indices[8].animation_index=1;
   units[0].definition_index=4;units[0].unit.parent_seat_index=0;
   for(a=0;a<2;a++) {
    units[0].object.parent_object_index=dropship_handles[a];
    dropships[a].object.flags&=~FLAG(_object_on_ground_bit);
    CHECK(!unit_try_and_exit_seat(unit_handles[0]),"live passenger started exit while aircraft was airborne");
    dropships[a].object.flags|=FLAG(_object_on_ground_bit);
    if(a==0) {
     human_plane_aircraft=dropship_handles[a];
     short landed_group=extraction.dropship_landing_groups[a];
     advance(1);
     CHECK(!device_groups[landed_group].actual_value&&!unit_try_and_exit_seat(unit_handles[0]),
           "a field Pelican still rolling announced arrival or allowed exit");
     dropships[a].object.flags|=FLAG(_object_at_rest_bit);
     dropships[a].object.up.k=.929f;advance(1);
     CHECK(!device_groups[landed_group].actual_value&&!unit_try_and_exit_seat(unit_handles[0]),
           "an under-threshold resting Pelican announced arrival or allowed exit");
     dropships[a].object.up.k=.98f;advance(1);
     CHECK(device_groups[landed_group].actual_value==1.f,"a safely settled Pelican did not publish arrival");
    }
    CHECK(unit_try_and_exit_seat(unit_handles[0]),"grounded passenger exit was refused");
    units[0].unit.animation.state=_unit_state_idle;
   }
   dropships[1].object.flags&=~FLAG(_object_on_ground_bit);
   dropships[1].object.damage_flags=FLAG(_object_die_act_of_god_bit);
   CHECK(unit_try_and_exit_seat(unit_handles[0]),"failing aircraft trapped its passenger");
   dropships[1].object.damage_flags=0;units[0].unit.animation.state=_unit_state_idle;
   units[0].unit.player_index=NONE;
   CHECK(unit_try_and_exit_seat(unit_handles[0]),"authored NPC exit was refused");
   units[0].unit.player_index=player_handles[0];units[0].unit.animation.state=_unit_state_idle;
   extraction.dropship_landing_groups[1]=NONE;
   CHECK(unit_try_and_exit_seat(unit_handles[0]),"legacy authored exit was refused");
   units[0].object.type=_object_type_vehicle;
   units[0].unit.player_index=NONE;
   CHECK(unit_try_and_exit_seat(unit_handles[0]) && units[0].object.parent_object_index==NONE,
         "native exit detached the carried vehicle but reported failure");
   CHECK(!unit_try_and_exit_seat(unit_handles[0]),"native exit reported an already detached vehicle");
   return 0;
  }
  if(managed_return) {
   short faction=spirit_return?1:0;
   long transport=dropship_handles[faction];
   struct unit_datum *ship=&dropships[faction];
   strcpy(transport_scripts[0].name,faction?"forerunner_spirit_complete":"forerunner_pelican_complete");
   transport_scripts[0].script_type=_hs_script_dormant;transport_scripts[0].return_type=_hs_type_void;
   scenario.hs_scripts.count=1;scenario.hs_scripts.address=transport_scripts;
   players[faction].team_index=units[faction].object.owner_team_index=faction?_game_team_covenant:_game_team_human;
   CHECK(extraction_owns_map(),"authored aircraft return rejected the shared hub");
   CHECK(!extraction_transport_brake_at_pad(transport),"empty aircraft acquired evacuation braking");
   ship->object.position.x=7.f;ship->object.first_child_object_index=NONE;
   extraction.faction_hub_bsps[faction]=10;
   scenario.structure_bsp_references.count=11;
   fixture_unit_bsp=9;
   CHECK(!extraction_transport_at_return(faction,transport),"aircraft returned in a different BSP with the same coordinates");
   CHECK(!extraction_transport_landing_signal(faction,transport),"regional landing was published from the wrong pad BSP");
   fixture_unit_bsp=10;
   CHECK(extraction_transport_at_return(faction,transport),"aircraft was refused at its own regional return pad");
   CHECK(extraction_transport_landing_signal(faction,transport),"native landing was refused in the assigned pad BSP");
   CHECK(!extraction_transport_brake_at_pad(transport),"boardable idle aircraft acquired return braking");
   CHECK(!extraction_transport_idle_at_pad(transport),"ordinary parked aircraft lost pilot power");
   {
    short call_group=extraction.dropship_call_groups[faction];
    short call_bsp=fixture_control_bsp;
    real_vector3d force={8.f,-4.f,1.f};
    extraction.dropship_call_groups[faction]=12;
    ship->unit.flags|=FLAG(_unit_not_enterable_by_player_bit);
    ship->unit.control_flags=FLAG(_unit_control_crouch_modifier_bit);
    CHECK(extraction_transport_idle_at_pad(transport),"landed native aircraft kept powered lift at home before physics could settle");
    ship->unit.flags&=~FLAG(_unit_not_enterable_by_player_bit);
    CHECK(extraction_transport_idle_at_pad(transport),"opening passenger seats restarted lift while the native pilot was parked");
    ship->unit.flags|=FLAG(_unit_not_enterable_by_player_bit);
    recorded_aircraft=transport;
    CHECK(!extraction_transport_idle_at_pad(transport),"active flight recording lost pilot power at home");
    recorded_aircraft=NONE;
    ship->object.translational_velocity.i=.0231f;
    CHECK(!extraction_transport_idle_at_pad(transport),"rolling aircraft lost pilot power before native landing");
    vehicle_apply_return_pad_brake(transport,ship,1000.f,&force);
    CHECK(force.i<0.f && force.j==0.f && force.k==1.f && !extraction_transport_landing_signal(faction,transport),
     "empty native rollout kept sideways lift or reported landing before it stopped");
    ship->unit.throttle.i=.1f;force.i=8.f;force.j=-4.f;
    vehicle_apply_return_pad_brake(transport,ship,1000.f,&force);
    CHECK(force.i==8.f && force.j==-4.f && force.k==1.f,"empty rollout brake opposed an active flight command");
    ship->unit.throttle.i=0.f;
    fixture_unit_bsp=9;
    CHECK(!extraction_transport_brake_at_pad(transport),"empty aircraft braked at matching coordinates in the wrong BSP");
    ship->object.translational_velocity.i=0.f;
    CHECK(!extraction_transport_idle_at_pad(transport),"aircraft lost pilot power at matching home coordinates in the wrong BSP");
    fixture_unit_bsp=10;
    ship->object.position.x=20.f;
    fixture_control_bsp=9;
    CHECK(!extraction_transport_brake_at_pad(transport),"field brake ignored the call control's BSP");
    fixture_control_bsp=10;
    CHECK(extraction_transport_brake_at_pad(transport),"locked aircraft could not brake during a ground pickup");
    extraction.dropship_hover_transfer[faction]=TRUE;
    CHECK(!extraction_transport_brake_at_pad(transport),"ground braking interfered with a hover pickup");
    extraction.dropship_hover_transfer[faction]=FALSE;
    fixture_control_bsp=call_bsp;
    ship->object.position.x=7.f;
    ship->unit.flags&=~FLAG(_unit_not_enterable_by_player_bit);
    ship->unit.control_flags=0;
    ship->object.translational_velocity.i=0.f;
    extraction.dropship_call_groups[faction]=call_group;
   }
   ship->object.position.x=9.f;
   CHECK(!extraction_transport_landing_signal(faction,transport),"ordinary terrain published arrival in the hub BSP");
   CHECK(extraction_transport_landed(faction,transport),"safely stopped aircraft could no longer release riders off-pad");
   units[faction].object.parent_object_index=transport;units[faction].unit.parent_seat_index=0;
   CHECK(extraction_transport_can_disembark(&units[faction])&&extraction_transport_passenger_prompt(&units[faction])&&
    !wcscmp(extraction_transport_passenger_prompt(&units[faction]),L"Off pad | %action to exit early"),
    "unscheduled stop advertised a normal arrival or denied emergency exit");
   ship->object.position.x=7.f;
   CHECK(extraction_transport_passenger_prompt(&units[faction])&&
    !wcscmp(extraction_transport_passenger_prompt(&units[faction]),L"Press %action to disembark"),
    "home pad retained the unscheduled exit warning");
   units[faction].object.parent_object_index=NONE;units[faction].unit.parent_seat_index=NONE;
   scenario.structure_bsp_references.count=0;
   CHECK(extraction_transport_landing_signal(faction,transport),"classic grounded return lost its native landing signal");
   fixture_unit_bsp=extraction.faction_hub_bsps[faction]=NONE;
   CHECK(!unit_can_enter_seat(unit_handles[faction],transport,0,NULL),"undeployed player boarded at the aircraft pad");
   touch(0,faction);
   recorded_aircraft=transport;advance(1);
   CHECK(!device_groups[10].actual_value&&!device_groups[11].actual_value &&
    !unit_can_enter_seat(unit_handles[faction],transport,0,NULL),"active recording allowed boarding at touchdown");
   units[faction].object.parent_object_index=transport;units[faction].unit.parent_seat_index=0;advance(1);
   CHECK(!device_groups[10].actual_value&&!extraction_transport_can_disembark(&units[faction]),
    "active recording released an occupied crew");
   units[faction].object.parent_object_index=NONE;
   recorded_aircraft=NONE;
   CHECK(unit_can_enter_seat(unit_handles[faction],transport,0,NULL),"deployed player could not board at its dedicated pad");
   if(faction==1) {
    struct unit_datum original=units[0];
    ship->object.first_child_object_index=unit_handles[0];
    units[0].object.next_object_index=NONE;
    units[0].object.type=_object_type_biped;
    units[0].object.owner_team_index=_game_team_human;
    units[0].unit.player_index=NONE;
    units[0].unit.parent_seat_index=1;
    units[0].object.body_vitality=1.f;
    CHECK(!unit_can_enter_seat(unit_handles[1],transport,0,NULL),"hostile live crew allowed entry");
    units[0].object.body_vitality=0.f;
    CHECK(unit_can_enter_seat(unit_handles[1],transport,0,NULL),"hostile inert gun blocked another seat");
    units[0].unit.parent_seat_index=0;
    CHECK(!unit_can_enter_seat(unit_handles[1],transport,0,NULL),"inert attachment lost its occupied seat");
    units[0]=original;
    ship->object.first_child_object_index=NONE;
   }
   units[faction].object.parent_object_index=transport;units[faction].unit.parent_seat_index=0;
   ship->object.up.k=.887f;
   CHECK(!extraction_transport_can_disembark(&units[faction]),
    "a tilted aircraft allowed exit before coming to rest");
   ship->object.flags|=FLAG(_object_at_rest_bit);advance(1);
   CHECK(extraction_transport_can_disembark(&units[faction]) &&
    !device_groups[10].actual_value && !device_groups[11].actual_value,
    "a first insertion stuck on its pad trapped its passenger or signaled departure");
   recorded_aircraft=transport;
   CHECK(!extraction_transport_can_disembark(&units[faction]),
    "an authored flight allowed exit before native playback cleanup");
   recorded_aircraft=NONE;
   ship->object.position.x=9.f;
   CHECK(!extraction_transport_can_disembark(&units[faction]),
    "a tilted hull allowed the insertion fallback outside its home pad");
   ship->object.position.x=7.f;
   ship->object.up.k=1.f;ship->object.flags&=~FLAG(_object_at_rest_bit);
   units[faction].unit.animation.state=_unit_state_entering_seat;advance(1);
   CHECK(!device_groups[10].actual_value&&device_groups[11].actual_value==1.f,
    "aircraft released insertion before its passenger finished entering the seat");
   units[faction].unit.animation.state=_unit_state_idle;advance(1);
   CHECK(device_groups[10].actual_value==1.f,"physical passenger did not release aircraft insertion at its dedicated pad");
   CHECK(device_groups[11].actual_value==1.f,"ready aircraft did not publish landing");
   extraction_transport_recording_started(dropship_handles[!faction]);
   CHECK(device_groups[10].actual_value==1.f&&device_groups[11].actual_value==1.f,"other aircraft invalidated this crew");
   client=TRUE;extraction_transport_recording_started(transport);client=FALSE;
   CHECK(device_groups[10].actual_value==1.f&&device_groups[11].actual_value==1.f,"client invalidated host readiness");
   recorded_aircraft=transport;extraction_transport_recording_started(transport);
   CHECK(!device_groups[10].actual_value&&!device_groups[11].actual_value,"script could read stale readiness immediately after starting playback");
   advance(1);
   CHECK(!device_groups[10].actual_value&&!device_groups[11].actual_value,"grounded aircraft rearmed during playback");
   recorded_aircraft=NONE;advance(1);
   CHECK(device_groups[10].actual_value==1.f&&device_groups[11].actual_value==1.f,"aircraft did not rearm after native cleanup");
   ship->object.flags&=~FLAG(_object_on_ground_bit);advance(1);
   CHECK(!device_groups[10].actual_value&&!device_groups[11].actual_value,"aircraft output pair stayed ready after liftoff");
   ship->object.flags|=FLAG(_object_on_ground_bit);advance(1);
   CHECK(device_groups[10].actual_value==1.f&&device_groups[11].actual_value==1.f,"aircraft output pair did not rearm on touchdown");
   units[faction].object.parent_object_index=NONE;
   units[faction].object.position.x=ship->object.position.x=20.f;
   pickup(faction,2);touch(1,faction);advance(300);
   CHECK(unit_can_enter_seat(unit_handles[faction],transport,0,NULL),"aircraft field pickup stopped working");
   units[faction].object.parent_object_index=transport;
   units[faction].unit.animation.state=_unit_state_entering_seat;advance(1);
   CHECK(run(faction)->dropship==NONE&&!device_groups[10].actual_value,
    "aircraft acquired an evacuation receipt before its passenger finished boarding");
   units[faction].unit.animation.state=_unit_state_idle;advance(1);
   CHECK(run(faction)->dropship==transport&&device_groups[10].actual_value==1.f,
    "aircraft field boarding did not attach to the operation");
   ship->object.position.x=0.f;advance(1);
   CHECK(run(faction)->phase==_extraction_ready&&!transport_wakes[faction],"aircraft banked at the shared hub outside its dedicated pad");
   CHECK(!extraction_transport_brake_at_pad(transport),"aircraft braked outside its dedicated pad");
   ship->object.position.x=7.f;
   CHECK(extraction_transport_brake_at_pad(transport),"occupied aircraft could not brake at its dedicated pad");
   recorded_aircraft=transport;advance(1);
   CHECK(!extraction_transport_brake_at_pad(transport) && !device_groups[11].actual_value &&
    run(faction)->phase==_extraction_ready && !transport_wakes[faction],"landing bypassed the recorded return handoff");
   recorded_aircraft=NONE;
   units[faction].object.parent_object_index=NONE;
   CHECK(!extraction_transport_brake_at_pad(transport),"disembarked passenger kept the brake active");
   units[faction].object.parent_object_index=transport;
   ship->object.up.k=.94f;advance(1);
   CHECK(run(faction)->phase==_extraction_ready&&!transport_wakes[faction],"aircraft banked before native landing");
   ship->object.up.k=1.f;native_cinematic=TRUE;advance(1);
   CHECK(run(faction)->phase==_extraction_ready&&!transport_wakes[faction],"aircraft banked during the cinematic");
   native_cinematic=FALSE;
   ship->object.translational_velocity.i=.007f;advance(1);
   CHECK(run(faction)->phase==_extraction_ready&&!transport_wakes[faction],"rolling in the pad bypassed native landing");
   ship->unit.control_flags=FLAG(_unit_control_crouch_modifier_bit);
   if(retry_return) publish_failure=TRUE;
   for(a=0;a<3;a++) {
    real_vector3d force={0.f,0.f,1.f};
    vehicle_apply_return_pad_brake(transport,ship,1000.f,&force);
    CHECK(force.i<0.f && force.k==1.f,"brake failed to oppose the roll without altering lift");
    ship->object.translational_velocity.i+=force.i/1000.f;
    advance(1);
    if(a<2)CHECK(run(faction)->phase==_extraction_ready,"braking bypassed native landing speed");
   }
   if(retry_return) {
    real_vector3d force={0.f,0.f,1.f};
    CHECK(run(faction)->phase==_extraction_settling && !transport_wakes[faction],
     "failed bank did not leave the seated passenger awaiting recovery");
    vehicle_apply_return_pad_brake(transport,ship,1000.f,&force);
    CHECK(force.i<0.f && force.k==1.f,"the return-pad brake released before the bank retry");
    units[faction].object.parent_object_index=NONE;
    CHECK(!extraction_transport_brake_at_pad(transport),"an empty craft braked during a retry");
    units[faction].object.parent_object_index=transport;
    publish_failure=FALSE;advance(TICKS_PER_SECOND);
   }
   CHECK(run(faction)->phase==_extraction_returned&&transport_wakes[faction]==1&&run(faction)->gear.record.count==1,
    "aircraft arrival did not bank recovered gear and release its passengers");
   CHECK(!extraction_transport_brake_at_pad(transport),"settled evacuation left the brake active");
   if(retry_return) {
    advance(TICKS_PER_SECOND);
    CHECK(run(faction)->gear.record.extractions==1 && run(faction)->gear.record.count==1 &&
     transport_wakes[faction]==1,"retry repeated the extraction reward or transport completion");
   }
   ship->object.up.k=.947f;
   ship->object.flags|=FLAG(_object_at_rest_bit);
   ship->object.translational_velocity.i=.0001f;advance(1);
   CHECK(device_groups[11].actual_value==1.f&&extraction_transport_can_disembark(&units[faction]),
    "a banked crew lost egress when the grounded aircraft settled on its return pad");
   units[faction].object.parent_object_index=NONE;units[faction].object.position.x=7.f;
   touch(0,faction);CHECK(run(faction)->phase==_extraction_returned,"aircraft pad became a foot deployment hub");
   units[faction].object.position.x=0.f;touch(0,faction);
   CHECK(run(faction)->phase==_extraction_deployed,"shared hub stopped admitting redeployment");
   CHECK(unit_can_enter_seat(unit_handles[faction],transport,0,NULL),
    "second deployment cannot board the same completed return stop");
   units[faction].object.parent_object_index=transport;
   advance(1);
   CHECK(device_groups[10].actual_value==1.f,"a physically seated new crew cannot depart the completed stop");

   ship->object.flags&=~FLAG(_object_on_ground_bit);advance(1);
   CHECK(!device_groups[11].actual_value&&!extraction_transport_can_disembark(&units[faction]),
    "completed return allowed airborne exit");
   ship->object.flags|=FLAG(_object_on_ground_bit);
   ship->object.position.x=0.f;advance(1);
   CHECK(!device_groups[11].actual_value&&!extraction_transport_can_disembark(&units[faction]),
    "completed return allowed slope tolerance away from its pad");
   ship->object.position.x=7.f;
   recorded_aircraft=transport;advance(1);
   CHECK(!device_groups[11].actual_value&&!extraction_transport_can_disembark(&units[faction]),
    "completed return allowed exit before native playback cleanup");
   recorded_aircraft=NONE;
   ship->object.up.k=.93f;advance(1);
   CHECK(!device_groups[11].actual_value&&!extraction_transport_can_disembark(&units[faction]),
    "completed return allowed exit from an excessively tilted hull");
   ship->object.up.k=.947f;advance(1);
   CHECK(!device_groups[11].actual_value&&!extraction_transport_can_disembark(&units[faction]),
    "new flight reused a prior stop's tolerance");
   extraction_reset();return 0;
  }
  if(!strcmp(case_name,"transport-landed-alias")) {
   CHECK(!extraction_owns_map()&&!boarding_changes,"landing output aliased a player input");return 0;
  }
  if(!strncmp(case_name,"transport-landed",16)) {
   CHECK(device_groups[10].actual_value==1.f,"physical landing not published");
   dropships[0].object.damage_flags=FLAG(_object_die_act_of_god_bit);advance(1);
   CHECK(!device_groups[10].actual_value,"pending destruction reported landing");
   dropships[0].object.damage_flags=0;
   dropships[0].vehicle.on_ground_ticks=4;advance(1);
   CHECK(!device_groups[10].actual_value,"transient contact reported landing");
   dropships[0].vehicle.on_ground_ticks=5;dropships[0].object.up.k=.94f;advance(1);
   CHECK(!device_groups[10].actual_value,"tilted craft reported landing");
   dropships[0].object.up.k=1;dropships[0].object.translational_velocity.i=.006f;advance(1);
   CHECK(!device_groups[10].actual_value,"sliding craft reported landing");
   dropships[0].object.translational_velocity.i=0;dropships[0].object.angular_velocity.k=.02f;advance(1);
   CHECK(!device_groups[10].actual_value,"rotating craft reported landing");
   dropships[0].object.angular_velocity.k=0;
   dropships[0].vehicle.flags=FLAG(_vehicle_hovering_bit);dropships[0].vehicle.on_ground_ticks=0;
   advance(1);CHECK(device_groups[10].actual_value==1.f,"native grounded parking lost landing feedback");
   dropships[0].object.flags&=~FLAG(_object_on_ground_bit);advance(1);
   CHECK(!device_groups[10].actual_value,"airborne contact retained landing output");
   dropships[0].vehicle.flags=0;dropships[0].vehicle.on_ground_ticks=5;
   dropships[0].object.flags|=FLAG(_object_on_ground_bit);
  }
  if(!strncmp(case_name,"transport-called",16)) {
   if(!strcmp(case_name,"transport-called-duplicate")||!strcmp(case_name,"transport-called-capacity")||
      !strcmp(case_name,"transport-called-missing")||!strcmp(case_name,"transport-called-alias")||
      !strcmp(case_name,"transport-called-split-missing")||!strcmp(case_name,"transport-called-split-alias")) {
    CHECK(!extraction_owns_map()&&!boarding_changes,"invalid call output admitted map or changed native groups");return 0;
   }
   CHECK(extraction_owns_map()&&!device_groups[10].actual_value&&!device_groups[11].actual_value,"stale call outputs survived binding");
   units[0].object.owner_team_index=_game_team_player;players[0].team_index=_game_team_player;
   units[1].object.owner_team_index=_game_team_covenant;players[1].team_index=_game_team_covenant;
   touch(0,0);touch(0,1);units[0].object.position.x=units[1].object.position.x=20;
   advance(1);CHECK(!device_groups[10].actual_value&&!device_groups[11].actual_value,"mere deployment called a dropship");
   if(split_routes) {
    touch(5,1);touch(6,1);advance(1);
    CHECK(!device_groups[10].actual_value&&!device_groups[11].actual_value,"Covenant called from the UNSC landing zone");
    touch(5,0);advance(1);
    CHECK(device_groups[10].actual_value&&!device_groups[11].actual_value,"Pelican terminal did not call only its craft");
    units[1].object.position.x=30;touch(6,1);advance(1);
    CHECK(device_groups[10].actual_value&&device_groups[11].actual_value,"Spirit terminal did not call its craft independently");
    units[0].object.position.x=30;advance(1);
    CHECK(!device_groups[10].actual_value&&device_groups[11].actual_value,"crossing landing zones did not cancel only the UNSC countdown");
    advance(300);
    CHECK(run(1)->phase==_extraction_ready,"Covenant activation did not finish");
    dropships[1].object.position.x=20;units[1].object.parent_object_index=dropship_handles[1];
    units[1].unit.parent_seat_index=0;advance(1);
    CHECK(run(1)->dropship==NONE&&!extraction_transport_crew_ready(1,dropship_handles[1]),"wrong landing zone produced a Spirit boarding receipt");
    dropships[1].object.position.x=30;advance(1);
    CHECK(run(1)->dropship==dropship_handles[1]&&extraction_transport_crew_ready(1,dropship_handles[1]),"correct Spirit landing zone refused boarding");
    dropships[1].object.position.x=0;advance(1);
    CHECK(run(1)->phase==_extraction_returned&&run(0)->phase==_extraction_deployed,"Spirit arrival did not settle only its passengers");
    extraction_reset();return 0;
   }
   touch(1,0);advance(1);
   CHECK(device_groups[10].actual_value==1.f&&!device_groups[11].actual_value,"UNSC request called Spirit or missed Pelican");
   if(managed_call) {
    scenario.structure_bsp_references.count=12;
    fixture_control_bsp=11;
    fixture_unit_bsp=10;
    extraction_transport_readiness();
    CHECK(!device_groups[10].actual_value,"matching coordinates in another BSP held the pickup request");
    advance(1);
    CHECK(run(0)->phase==_extraction_deployed,"crossing to another BSP kept the extraction countdown");
    fixture_unit_bsp=11;
    touch(1,0);advance(1);
    CHECK(run(0)->phase==_extraction_activating&&device_groups[10].actual_value,
     "matching the field control's region did not rearm the pickup");
    scenario.structure_bsp_references.count=0;
    fixture_control_bsp=fixture_unit_bsp=NONE;
    units[0].object.position.x=7;advance(1);
    CHECK(run(0)->phase==_extraction_deployed&&!device_groups[10].actual_value,
     "unfinished managed countdown survived leaving the landing zone");
    units[0].object.position.x=20;touch(1,0);advance(300);
    CHECK(run(0)->phase==_extraction_ready&&device_groups[10].actual_value,
     "completed managed countdown failed to call the craft");
    units[0].object.position.x=7;advance(1);
    CHECK(device_groups[10].actual_value&&!device_groups[11].actual_value,
     "completed pickup was cancelled by an on-foot approach detour");
    units[0].object.parent_object_index=dropship_handles[1];advance(1);
    CHECK(device_groups[10].actual_value&&!device_groups[11].actual_value,
     "travel in a different vehicle cancelled the pickup or authorized boarding");
    units[0].object.parent_object_index=NONE;
    medical_enabled=TRUE;units[0].object.body_vitality=-.1f;
    CHECK(extraction_medical_lethal(unit_handles[0]),"pickup caller could not enter native incapacitation");
    advance(1);
    CHECK(!device_groups[10].actual_value&&run(0)->phase==_extraction_ready&&run(0)->gear.record.phase==_gear_deployed,
     "downed player kept the aircraft called or lost their completed activation");
    units[0].object.body_vitality=.25f;advance(1);
    CHECK(device_groups[10].actual_value&&!device_groups[11].actual_value,
     "revived player could not resume the completed pickup");
    players[0].quit_out_of_game=TRUE;advance(1);
    CHECK(!device_groups[10].actual_value&&!device_groups[11].actual_value&&
     run(1)->phase==_extraction_deployed,"departed requester held the aircraft or changed another run");
    extraction_reset();return 0;
   }
   /* Both players touch the same native switch. Its position must not choose
    * a faction or cancel the other player's active request. */
   touch(1,1);advance(1);
   CHECK(device_groups[10].actual_value==1.f&&device_groups[11].actual_value==1.f,"shared switch lost independent faction calls");
   if(!strcmp(case_name,"transport-called-ownership")) {
    players[0].team_index=_game_team_covenant;extraction_transport_readiness();
    CHECK(!device_groups[10].actual_value&&device_groups[11].actual_value==1.f,"stale player faction called a transport");
    players[0].team_index=_game_team_player;units[0].unit.player_index=NONE;extraction_transport_readiness();
    CHECK(!device_groups[10].actual_value,"unowned native body called a transport");
    units[0].unit.player_index=player_handles[0];run(0)->gear.pending=TRUE;extraction_transport_readiness();
    CHECK(!device_groups[10].actual_value,"unconfirmed gear called a transport");
    run(0)->gear.pending=FALSE;units[0].object.damage_flags=FLAG(_object_die_act_of_god_bit);extraction_transport_readiness();
    CHECK(!device_groups[10].actual_value,"pending death called a transport");
    units[0].object.damage_flags=0;players[0].quit_out_of_game=TRUE;extraction_transport_readiness();
    CHECK(!device_groups[10].actual_value,"departed player called a transport");
    players[0].quit_out_of_game=FALSE;
   } else {
    units[0].object.position.x=7;advance(1);
    CHECK(!device_groups[10].actual_value&&device_groups[11].actual_value==1.f,"cancelled request recalled wrong craft");
    advance(300);CHECK(run(1)->phase==_extraction_ready&&device_groups[11].actual_value==1.f,"finished activation lost the pending Spirit request");
    units[1].object.parent_object_index=dropship_handles[1];units[1].unit.parent_seat_index=0;advance(1);
    CHECK(device_groups[11].actual_value==1.f,"real LZ boarding lost the call before the flight script could consume it");
    dropships[1].object.position.x=7;advance(1);
    CHECK(!device_groups[11].actual_value&&run(1)->gear.record.phase==_gear_deployed,"flight retained call or banked before arrival");
    dropships[1].object.position.x=0;advance(1);
    CHECK(run(1)->phase==_extraction_returned&&!device_groups[10].actual_value&&!device_groups[11].actual_value,"banked crew retained a recall signal");
    units[1].object.parent_object_index=NONE;units[1].object.position.x=0;touch(0,1);
    CHECK(run(1)->phase==_extraction_deployed,"settled crew could not redeploy");
    units[1].object.position.x=20;touch(1,1);advance(1);
    CHECK(device_groups[11].actual_value==1.f&&!device_groups[10].actual_value,"next operation failed to rearm its faction call");
   }
   extraction_reset();return 0;
  }
  if(!strcmp(case_name,"transport-boarded-duplicate")||!strcmp(case_name,"transport-boarded-capacity")||
     !strcmp(case_name,"transport-boarded-missing")||!strcmp(case_name,"transport-boarded-alias")) {
   CHECK(!extraction_owns_map()&&!boarding_changes,"invalid output binding changed native controls or admitted the hub");return 0;
  }
  if(stash_space) {
   struct extraction_run *r=run(0);
   unsigned long generation;
   long live_count=weapon_count;
   players[0].team_index=units[0].object.owner_team_index=_game_team_player;
   dropships[0].object.first_child_object_index=units[0].object.first_child_object_index=NONE;
   touch(2,0);generation=r->gear.record.generation;
   touch(0,0);
   CHECK(r->phase==_extraction_hub&&r->gear.record.phase==_gear_idle&&
    r->gear.record.count==GEAR_CAPACITY&&r->gear.record.generation==generation&&
    live_count==weapon_count,"full stash began a managed flight or changed ownership");
   for(a=0;a<2;a++) {
    units[0].unit.control_flags=FLAG(_unit_control_crouch_modifier_bit);
    touch(2,0);advance(30);touch(2,0);
   }
   units[0].unit.control_flags=0;
   CHECK(r->gear.record.count==GEAR_CAPACITY-2,"hub discard did not make room");
   CHECK(!extraction_deploy(r,&players[0],FALSE,GEAR_LOADOUT_WEAPONS)&&r->gear.record.count==GEAR_CAPACITY-2,
    "safe-stash deployment counted saved weapons that were not chosen");
   generation=r->gear.record.generation;
   for(a=0;a<2;a++) {
    units[0].unit.grenade_counts[a]=1;
    CHECK(!extraction_deploy(r,&players[0],TRUE,GEAR_LOADOUT_WEAPONS)&&r->gear.record.generation==generation&&
     r->gear.record.phase==_gear_idle&&units[0].unit.grenade_counts[a]==1,
     "carried grenade overflow admitted a flight or consumed inventory");
    units[0].unit.grenade_counts[a]=0;
   }
   touch(0,0);
   CHECK(r->phase==_extraction_deployed&&r->gear.record.reserved_count==2&&
    r->gear.record.count+GAME_MODES_INVENTORY_WEAPONS==GEAR_CAPACITY,"legal reservation did not create exactly enough room");
   pickup(0,1);pickup(0,2);
   units[0].object.position.x=20;touch(1,0);advance(300);
   CHECK(unit_can_enter_seat(unit_handles[0],craft,0,NULL),"capacity-safe passenger was refused");
   units[0].object.parent_object_index=craft;units[0].unit.parent_seat_index=0;advance(1);
   CHECK(device_groups[10].actual_value==1.f,"capacity-safe boarded crew could not depart");
   dropships[0].object.position.x=0;advance(1);
   CHECK(r->phase==_extraction_returned&&r->gear.record.count==GEAR_CAPACITY&&
    r->gear.record.grenades[0]==SHORT_MAX&&r->gear.record.grenades[1]==SHORT_MAX&&
    !r->gear.record.escrow_count,"largest native inventory did not safely fill the stash on return");
   return 0;
  }
  if(!strncmp(case_name,"transport-admission-",20)) {
   long occupant=77;
   for(a=0;a<2;a++){dropships[a].object.first_child_object_index=NONE;units[a].object.first_child_object_index=NONE;}
   players[0].team_index=_game_team_player;units[0].object.owner_team_index=_game_team_player;
   if(!strcmp(case_name,"transport-admission-npc")) {
    units[0].unit.player_index=NONE;units[0].object.owner_team_index=_game_team_covenant;
    CHECK(unit_can_enter_seat(unit_handles[0],dropship_handles[0],0,NULL)&&unit_can_enter_seat(unit_handles[0],dropship_handles[1],0,NULL),"authored NPC pilot admission changed");
   } else if(!strcmp(case_name,"transport-admission-authority")) {
    connection=_game_connection_network_client;
    CHECK(unit_can_enter_seat(unit_handles[0],dropship_handles[1],0,NULL),"client rejected authoritative seat replay");
    connection=_game_connection_network_server;enabled=FALSE;
    CHECK(unit_can_enter_seat(unit_handles[0],dropship_handles[1],0,NULL),"disabled Extraction changed native admission");
    dropships[1].object.type=_object_type_vehicle;
    parked_region_vehicle=dropship_handles[1];
    CHECK(!unit_can_enter_seat(unit_handles[0],dropship_handles[1],0,&occupant)&&occupant==NONE,
     "player could board a parked off-region vehicle");
    units[0].unit.player_index=NONE;
    occupant=77;
    CHECK(!unit_can_enter_seat(unit_handles[0],dropship_handles[1],0,&occupant)&&occupant==NONE,
     "host could attach an NPC to a parked off-region vehicle");
    connection=_game_connection_network_client;
    CHECK(unit_can_enter_seat(unit_handles[0],dropship_handles[1],0,NULL),
     "a receiving peer refused an authoritative NPC attachment");
   } else if(!strcmp(case_name,"transport-admission-owner")) {
    players[0].unit_index=unit_handles[1];CHECK(!unit_can_enter_seat(unit_handles[0],craft,0,NULL),"stale player body boarded");
    players[0].unit_index=unit_handles[0];players[0].quit_out_of_game=TRUE;CHECK(!unit_can_enter_seat(unit_handles[0],craft,0,NULL),"departed owner boarded");
    players[0].quit_out_of_game=FALSE;units[0].unit.player_index=player_handles[0]+0x10000;
    CHECK(!unit_can_enter_seat(unit_handles[0],craft,0,NULL),"reused player salt boarded");
   } else if(!strcmp(case_name,"transport-admission-deployment")) {
    dropships[0].object.position.x=0;
    CHECK(!unit_can_enter_seat(unit_handles[0],craft,0,&occupant)&&occupant==NONE,
     "undeployed player occupied a managed insertion seat");
    touch(0,0);
    CHECK(unit_can_enter_seat(unit_handles[0],craft,0,NULL),"confirmed deployment could not board at the hub");
    CHECK(!unit_can_enter_seat(unit_handles[1],craft,1,NULL),"undeployed player took another crew member's seat");
    dropships[0].object.up.k=.94f;
    CHECK(!unit_can_enter_seat(unit_handles[0],craft,0,NULL),"invalid landing attitude admitted insertion boarding");
    dropships[0].object.up.k=1;
    native_cinematic=TRUE;
    CHECK(!unit_can_enter_seat(unit_handles[0],craft,0,NULL),"cinematic admitted new insertion boarding");
   } else if(!strcmp(case_name,"transport-admission-evacuation")) {
    touch(0,0);units[0].object.position.x=20;
    CHECK(!unit_can_enter_seat(unit_handles[0],craft,0,NULL),"field crew boarded without requesting extraction");
    touch(1,0);
    CHECK(!unit_can_enter_seat(unit_handles[0],craft,0,NULL),"unfinished countdown admitted evacuation boarding");
    advance(300);
    CHECK(strstr(local_notice_history[(local_notices-1)%4],"EVAC SIGNAL READY | Stand clear"),"confirmed signal said to board before the craft could arrive");
    CHECK(unit_can_enter_seat(unit_handles[0],craft,0,NULL),"ready crew could not board at its landing zone");
    dropships[0].object.position.x=0;
    CHECK(!unit_can_enter_seat(unit_handles[0],craft,0,NULL),"ready field crew could acquire a seat at the destination");
    dropships[0].object.position.x=20;run(0)->gear.pending=TRUE;
    CHECK(!unit_can_enter_seat(unit_handles[0],craft,0,NULL),"pending gear admitted evacuation boarding");
   } else if(!strcmp(case_name,"transport-admission-recorded-entry")||
             !strcmp(case_name,"transport-admission-recorded-exit")) {
    boolean entry=!strcmp(case_name,"transport-admission-recorded-entry");
    short crew_group=extraction.dropship_boarding_groups[0];
    CHECK(crew_group!=NONE&&extraction.dropship_landing_groups[0]==NONE,"fixture needs only crew readiness");
    dropships[0].object.position.x=0;touch(0,0);
    CHECK(unit_can_enter_seat(unit_handles[0],craft,1,NULL),"boarding-only map refused initial passenger");
    recorded_aircraft=craft;
    if(entry) {
     CHECK(!unit_can_enter_seat(unit_handles[0],craft,1,NULL),"active recording offered a new passenger seat");
     extraction.dropship_boarding_groups[0]=NONE;
     CHECK(unit_can_enter_seat(unit_handles[0],craft,1,NULL),"unmanaged script path lost its native seat");
     extraction.dropship_boarding_groups[0]=crew_group;
     recorded_aircraft=NONE;
     CHECK(unit_can_enter_seat(unit_handles[0],craft,1,NULL),"finished playback did not reopen boarding");
    } else {
     int notices=local_notices;
     CHECK(notices>0&&strstr(local_notice_history[(notices-1)%4],"Board a Pelican passenger seat"),"deployment did not tell the player how to board");
     units[0].object.parent_object_index=craft;units[0].unit.parent_seat_index=1;
     CHECK(!extraction_transport_can_disembark(&units[0]),"active recording permitted voluntary exit");
     CHECK(extraction_transport_passenger_prompt(&units[0]) &&
       !wcscmp(extraction_transport_passenger_prompt(&units[0]),L"Stay seated until the exit opens"),
       "moving aircraft showed a seat exit action");
     dropships[0].object.position.x=20;advance(1);
     CHECK(!run(0)->field_reached&&local_notices==notices,"recorded fly-through announced a completed insertion");

     dropships[0].object.damage_flags=FLAG(_object_die_act_of_god_bit);
     CHECK(extraction_transport_can_disembark(&units[0]),"damaged craft could not release its rider");
     dropships[0].object.damage_flags=0;recorded_aircraft=NONE;
     units[0].unit.animation.state=_unit_state_hard_ping;advance(1);
     CHECK(run(0)->field_reached&&!run(0)->field_exit_ready&&local_notices==notices,
       "field arrival told a passenger to exit during a native animation lock");
     CHECK(!unit_try_and_exit_seat(unit_handles[0]),"native seat accepted an exit during a reaction animation");
     units[0].unit.animation.state=_unit_state_idle;advance(1);
     CHECK(run(0)->field_reached&&extraction_transport_can_disembark(&units[0]),
       "finished recording did not complete insertion and reopen the exit");
     CHECK(extraction_transport_passenger_prompt(&units[0]) &&
       !wcscmp(extraction_transport_passenger_prompt(&units[0]),L"Press %action to disembark"),
       "landed aircraft did not display a bound disembark action");
     units[0].unit.animation.state=_unit_state_hard_ping;
     CHECK(!unit_try_and_exit_seat(unit_handles[0]) &&
       !wcscmp(extraction_transport_passenger_prompt(&units[0]),L"Stay seated until the exit opens"),
       "passenger reaction showed a seat exit action the native animation refused");
     units[0].unit.animation.state=_unit_state_idle;
     CHECK(local_notices==notices&&!run(0)->field_exit_ready,
       "one tick of native rest published a landing notice");
     recorded_aircraft=craft;advance(1);
     CHECK(local_notices==notices&&!run(0)->field_exit_ready,
       "a one-tick opening and closure spammed the passenger");
     recorded_aircraft=NONE;advance(EXTRACTION_EXIT_NOTICE_STABLE_TICKS);
     CHECK(local_notices==notices+1&&strstr(local_notice_history[notices%4],"LANDED")&&
       strstr(local_notice_history[notices%4],"Press Action to disembark"),
       "safe arrival did not tell the passenger how to disembark without the local seat prompt");
     advance(1);
     CHECK(local_notices==notices+1,"landing notice repeated while the player remained seated");

     recorded_aircraft=craft;advance(1);
     CHECK(run(0)->field_reached&&!run(0)->field_exit_ready&&!extraction_transport_can_disembark(&units[0]),
       "resumed movement either forgot arrival or left the exit ready");
     CHECK(local_notices==notices+2&&strstr(local_notice_history[(notices+1)%4],"WAIT TO DISEMBARK"),
       "resumed movement left the landing notice active");
     advance(1);
     CHECK(local_notices==notices+2,"moving notice repeated while the player remained seated");
     recorded_aircraft=NONE;advance(EXTRACTION_EXIT_NOTICE_STABLE_TICKS);
     CHECK(run(0)->field_exit_ready&&extraction_transport_can_disembark(&units[0])&&
       local_notices==notices+3&&strstr(local_notice_history[(notices+2)%4],"LANDED"),
       "the reopened seat exit did not restore landing guidance");

     units[0].object.parent_object_index=NONE;units[0].object.position.x=20;
     touch(1,0);advance(300);
     CHECK(run(0)->phase==_extraction_ready,"fixture did not activate an evacuation");
     units[0].object.parent_object_index=craft;units[0].unit.parent_seat_index=1;
     recorded_aircraft=craft;advance(1);
     CHECK(run(0)->dropship==NONE,"recorded fly-through accepted an evacuation boarding receipt");
     recorded_aircraft=NONE;advance(1);
     CHECK(run(0)->dropship==craft,"finished recording did not accept valid field boarding");
    }
   } else if(!strcmp(case_name,"transport-admission-pilot")) {
    transport_seats[0].flags=FLAG(_unit_seat_driver_bit);
    dropships[0].object.position.x=0;touch(0,0);
    CHECK(!unit_can_enter_seat(unit_handles[0],craft,0,&occupant)&&occupant==NONE,"player could take the managed driver seat");
    dropships[0].object.first_child_object_index=unit_handles[1];units[1].object.next_object_index=NONE;
    units[1].unit.player_index=NONE;units[1].unit.parent_seat_index=0;
    units[1].object.owner_team_index=_game_team_player;
    CHECK(!unit_can_enter_seat(unit_handles[0],craft,0,&occupant)&&occupant==NONE,"player was offered an AI pilot for eviction");
    CHECK(unit_can_enter_seat(unit_handles[0],craft,1,NULL),"managed passenger seat refused a deployed player");
    dropships[0].object.first_child_object_index=NONE;
    CHECK(unit_can_enter_seat(unit_handles[1],craft,0,NULL),"authored NPC pilot could not take its driver seat");
    extraction.dropship_boarding_groups[0]=NONE;
    CHECK(unit_can_enter_seat(unit_handles[0],craft,0,NULL),"legacy transport unexpectedly reserved its driver seat");
   } else if(!strcmp(case_name,"transport-admission-death")) {
    units[0].object.damage_flags=FLAG(_object_die_act_of_god_bit);CHECK(!unit_can_enter_seat(unit_handles[0],craft,0,NULL),"pending death boarded");
    units[0].object.damage_flags=0;dropships[0].object.damage_flags=FLAG(_object_dead_bit);
    CHECK(!unit_can_enter_seat(unit_handles[0],craft,0,NULL),"dead transport admitted passengers");
   } else if(!strcmp(case_name,"transport-admission-ordinary")) {
    CHECK(unit_can_enter_seat(unit_handles[0],unit_handles[1],0,NULL),"ordinary native target admission changed");
   } else if(!strcmp(case_name,"transport-admission-occupied")) {
    dropships[0].object.first_child_object_index=unit_handles[1];units[1].object.next_object_index=NONE;
    units[1].unit.parent_seat_index=0;units[1].unit.player_index=NONE;
    units[0].object.owner_team_index=_game_team_covenant;players[0].team_index=_game_team_covenant;
    CHECK(!unit_can_enter_seat(unit_handles[0],craft,0,&occupant)&&occupant==NONE,"wrong faction exposed an occupied seat to NPC eviction");
    units[0].object.owner_team_index=_game_team_player;players[0].team_index=_game_team_player;
    CHECK(!unit_can_enter_seat(unit_handles[0],craft,0,&occupant)&&occupant==unit_handles[1],"native occupied-seat reporting changed");
   } else {
    CHECK(unit_can_enter_seat(unit_handles[0],craft,0,NULL)&&!unit_can_enter_seat(unit_handles[0],dropship_handles[1],0,NULL),"UNSC could board wrong faction transport");
    units[0].object.owner_team_index=_game_team_covenant;players[0].team_index=_game_team_covenant;
    CHECK(!unit_can_enter_seat(unit_handles[0],craft,0,NULL)&&unit_can_enter_seat(unit_handles[0],dropship_handles[1],0,NULL),"Covenant could board wrong faction transport");
    players[0].team_index=_game_team_player;CHECK(!unit_can_enter_seat(unit_handles[0],dropship_handles[1],0,NULL),"inconsistent native allegiance boarded");
   }
   extraction_reset();return 0;
  }
  if(!strncmp(case_name,"transport-boarded",17)) {
   CHECK(!device_groups[10].actual_value&&!device_groups[11].actual_value,"authored stale boarding outputs survived binding");
   for(a=0;a<2;a++)players[a].team_index=units[a].object.owner_team_index=_game_team_player;
   if(!strncmp(case_name,"transport-boarded-squad-call",28)) {
    boolean other_squad=!strcmp(case_name,"transport-boarded-squad-call-isolated");
    boolean leaves=!strcmp(case_name,"transport-boarded-squad-call-leaves");
    boolean recall=!strcmp(case_name,"transport-boarded-squad-call-recall");
    long guest_loot;
    touch(5,0);touch(other_squad?6:5,1);
    touch(0,0);touch(0,1);
    CHECK(run(0)->phase==_extraction_deployed&&run(1)->phase==_extraction_deployed,"both squad operations must deploy");
    loot=pickup(0,1);guest_loot=pickup(1,2);
    units[0].object.position.x=dropships[0].object.position.x=20.f;
    units[1].object.position.x=recall?0.f:20.f;
    if(!strcmp(case_name,"transport-boarded-squad-call-mission")) {
     CHECK(extraction.squads[0].ready_group==8,"Pelican mission missing readiness binding");
     device_groups[8].actual_value=1.f;
    }
    touch(1,0);
    CHECK(run(0)->phase==_extraction_activating&&control_updates[1]==1,"one native call did not start");
    CHECK(run(1)->phase==(other_squad||recall?_extraction_deployed:_extraction_activating),"call missed its own squadmate or reached another operation");
    if(leaves)units[1].object.position.x=0.f;
    advance(300);
    CHECK(run(0)->phase==_extraction_ready,"caller did not complete the countdown");
    if(recall) {
     unsigned long generation=run(0)->gear.record.generation;
     CHECK(run(1)->phase==_extraction_deployed,"squadmate outside the zone joined the first call");
     units[1].object.position.x=20.f;
     control_tag.control.type=1;device_group_set_actual_value(1,0.f);touch(1,0);
     CHECK(device_groups[1].actual_value==1.f&&run(0)->phase==_extraction_ready&&
      run(0)->gear.record.generation==generation&&!run(0)->activation_ticks,"recall restarted or changed caller's run");
     CHECK(run(1)->phase==_extraction_activating&&run(1)->activation_ticks==300,"recall missed nearby late squadmate");
     advance(300);
    }
    CHECK(run(1)->phase==(other_squad||leaves?_extraction_deployed:_extraction_ready),"teammate's zone countdown was not independent");
    if(other_squad||leaves) {
     CHECK(run(1)->gear.record.phase==_gear_deployed&&weapon_try_and_get(guest_loot),"excluded squadmate lost native gear");
     extraction_reset();return 0;
    }
    CHECK(extraction_transport_can_board(unit_handles[0],craft,0)&&extraction_transport_can_board(unit_handles[1],craft,1),
     "single request did not make both teammates eligible to board");
    units[0].object.parent_object_index=craft;units[0].unit.parent_seat_index=0;advance(1);
    CHECK(!device_groups[10].actual_value,"unboarded squadmate permitted departure");
    units[1].object.parent_object_index=craft;units[1].unit.parent_seat_index=1;advance(1);
    CHECK(device_groups[10].actual_value==1.f,"boarded crew could not depart");
    CHECK(extraction_transport_passenger_prompt(&units[0]) &&
      !wcscmp(extraction_transport_passenger_prompt(&units[0]),L"Stay aboard to bank your gear"),
      "evacuation seat prompted the rider to abandon recovery");
    before=remote_notices;
    dropships[0].object.position.x=0.f;advance(1);
    boolean guest_released=FALSE;
    int message;
    for(message=before;message<remote_notices;message++)
     if(strstr(remote_notice_history[message%4],"Use your seat exit to disembark"))guest_released=TRUE;
    CHECK(guest_released,"banked remote passenger did not receive normal exit guidance");
    CHECK(run(0)->phase==_extraction_returned&&run(1)->phase==_extraction_returned,
     "both passengers did not physically return and bank");
    CHECK(!weapon_try_and_get(loot)&&!weapon_try_and_get(guest_loot)&&run(0)->gear.record.count==1&&run(1)->gear.record.count==1,
     "shared request did not settle each player's own gear exactly once");
    if(!strcmp(case_name,"transport-boarded-squad-call-mission")) {
     advance(2);
     for(int rider=0;rider<2;rider++) {
      struct extraction_run *r=run(rider);
      CHECK(r->report.ready&&r->report.mission&&r->report.paid==50&&r->gear.record.credits==50&&
       r->gear.record.completed_operations==1&&r->gear.record.extractions==1,
       "occupied Pelican did not settle each mission once");
     }
     CHECK(strstr(last_remote_notice,"MISSION COMPLETE")&&strstr(last_remote_notice,"+50 cr"),"guest lost personal receipt");
    }
    extraction_reset();return 0;
   }
   if(!strcmp(case_name,"transport-boarded-returned-crew")) {
    touch(0,0);loot=pickup(0,1);
    units[0].object.position.x=dropships[0].object.position.x=20.f;
    touch(1,0);advance(300);
    CHECK(extraction_transport_can_board(unit_handles[0],craft,0),"first crew could not board at the field");
    units[0].object.parent_object_index=craft;units[0].unit.parent_seat_index=0;advance(1);
    dropships[0].object.position.x=0.f;advance(1);
    CHECK(run(0)->phase==_extraction_returned&&units[0].object.parent_object_index==craft&&
     !weapon_try_and_get(loot)&&run(0)->gear.record.count==1,"first crew did not bank while still seated");
    touch(0,1);
    CHECK(extraction_transport_can_board(unit_handles[1],craft,1),"next equipment owner could not board at the hub");
    units[1].object.parent_object_index=craft;units[1].unit.parent_seat_index=1;advance(1);
    CHECK(!device_groups[10].actual_value,"hub departure admitted a still-seated passenger from the previous trip");
    unit_exit_seat_end(unit_handles[0]);advance(1);
    CHECK(device_groups[10].actual_value==1.f&&run(0)->gear.record.count==1,
     "native exit did not release the new crew or altered the prior bank");
    extraction_reset();return 0;
   }
   if(!strcmp(case_name,"transport-boarded-hub")||!strcmp(case_name,"transport-boarded-hub-pools")) {
    real_point3d start0=units[0].object.position,start1=units[1].object.position;
    extraction_pools_enabled=!strcmp(case_name,"transport-boarded-hub-pools");
    dropships[0].object.position.x=0;touch(0,0);touch(0,1);
    CHECK(run(0)->phase==_extraction_deployed&&run(1)->phase==_extraction_deployed,
     "hub passengers could not deploy");
    CHECK(!memcmp(&start0,&units[0].object.position,sizeof(start0))&&
     !memcmp(&start1,&units[1].object.position,sizeof(start1)), "deploy moved a passenger away from the aircraft");
    units[0].object.parent_object_index=craft;units[0].unit.parent_seat_index=0;advance(1);
    CHECK(!device_groups[10].actual_value,"first insertion passenger abandoned deployed hub teammate");
    units[1].object.position.x=6.f;advance(1);
    CHECK(!device_groups[10].actual_value,"crossing the hub boundary removed an approaching insertion passenger");
    units[1].object.parent_object_index=craft;units[1].unit.parent_seat_index=1;advance(1);
    CHECK(device_groups[10].actual_value==1.f,"fully boarded insertion crew not ready");
    before=boarding_changes;advance(5);CHECK(boarding_changes==before,"unchanged readiness repeatedly snapped native groups");
    dropships[0].object.flags&=~FLAG(_object_on_ground_bit);advance(1);
    CHECK(device_groups[10].actual_value==1.f,"map without a landing group acquired a new readiness gate");
    dropships[0].object.flags|=FLAG(_object_on_ground_bit);
    units[1].object.parent_object_index=NONE;advance(1);
    CHECK(!device_groups[10].actual_value,"disembarking insertion passenger retained readiness");
    units[1].object.parent_object_index=craft;dropships[0].object.position.x=20.f;advance(1);
    units[1].object.parent_object_index=NONE;units[1].object.position.x=8.f;
    dropships[0].object.position.x=0.f;advance(1);
    CHECK(device_groups[10].actual_value==1.f,"a passenger already inserted into the field blocked the next crew");
    extraction_reset();return 0;
   }
  }
  if(!strcmp(case_name,"transport-binding")||!strcmp(case_name,"transport-duplicate")) {
   CHECK(!extraction_owns_map(),"malformed transport binding admitted as a foot return");return 0;
  }
  CHECK(extraction_owns_map(),"native transport map refused");
  units[0].object.owner_team_index=faction?_game_team_covenant:_game_team_player;
  touch(0,0);loot=pickup(0,1);units[0].object.position.x=20;touch(1,0);advance(300);
  CHECK(run(0)->phase==_extraction_ready&&run(0)->gear.record.phase==_gear_deployed,"activation incorrectly settled transport loot");
  if(!strcmp(case_name,"transport-recall")||!strcmp(case_name,"transport-recall-state")||!strcmp(case_name,"transport-recall-missing")) {
   unsigned long generation=run(0)->gear.record.generation;
   control_tag.control.type=1;device_group_set_actual_value(1,0.f);
   if(!strcmp(case_name,"transport-recall-missing")) {
    extraction.dropship_names[1]=NONE;units[0].object.owner_team_index=_game_team_covenant;touch(1,0);
    CHECK(!device_groups[1].actual_value&&run(0)->gear.record.generation==generation,"missing faction transport accepted recall");
    extraction_reset();return 0;
   }
   if(!strcmp(case_name,"transport-recall-state")) {
    units[0].object.parent_object_index=craft;touch(1,0);
    CHECK(!device_groups[1].actual_value,"seated player recalled the aircraft");units[0].object.parent_object_index=NONE;
    native_cinematic=TRUE;touch(1,0);CHECK(!device_groups[1].actual_value,"cinematic recalled the aircraft");native_cinematic=FALSE;
    units[0].object.damage_flags=FLAG(_object_die_act_of_god_bit);touch(1,0);
    CHECK(!device_groups[1].actual_value,"pending death recalled the aircraft");units[0].object.damage_flags=0;
    units[0].object.position.x=0;touch(1,0);CHECK(!device_groups[1].actual_value,"hub walk recalled the aircraft");units[0].object.position.x=20;
    device_groups[4].actual_value=0;touch(1,0);CHECK(!device_groups[1].actual_value,"unpowered control recalled the aircraft");device_groups[4].actual_value=1;
    profile=FALSE;touch(1,0);
    CHECK(!device_groups[1].actual_value&&run(0)->gear.record.generation==generation&&weapon_try_and_get(loot),
     "unverified owner recalled the aircraft or altered gear");
    profile=TRUE;
   }
   touch(1,0);
   CHECK(device_groups[1].actual_value==1.f&&run(0)->phase==_extraction_ready&&!run(0)->activation_ticks,
    "already-cleared player could not recall without another countdown");
   CHECK(run(0)->gear.record.phase==_gear_deployed&&run(0)->gear.record.generation==generation&&weapon_try_and_get(loot),
    "transport recall changed ownership, gear or rewards");
   extraction_reset();return 0;
  }
  units[0].object.position.x=0;advance(1);
  CHECK(run(0)->phase==_extraction_ready&&weapon_try_and_get(loot),"foot return bypassed physical boarding");
  if(!strcmp(case_name,"transport-landed-loop")) {
   players[0].team_index=_game_team_player;
   units[0].object.position.x=20;
   dropships[0].object.flags&=~FLAG(_object_on_ground_bit);
   units[0].object.parent_object_index=craft;units[0].unit.parent_seat_index=0;
   advance(1);CHECK(run(0)->dropship==NONE,"airborne field attachment counted as landed boarding");
   units[0].object.parent_object_index=NONE;
   CHECK(!extraction_transport_can_board(unit_handles[0],craft,0),
    "landing-only map offered the airborne craft for native boarding");
   units[0].object.parent_object_index=craft;
   dropships[0].object.position.x=0;dropships[0].object.flags|=FLAG(_object_on_ground_bit);
   advance(1);CHECK(run(0)->gear.record.phase==_gear_deployed&&weapon_try_and_get(loot),
    "landing at the hub counted after attachment to an airborne craft");
   units[0].object.parent_object_index=NONE;dropships[0].object.position.x=20;
  }
  units[0].object.parent_object_index=craft;units[0].unit.parent_seat_index=0;
  if(!strcmp(case_name,"transport-loop")) {
   units[0].unit.animation.state=_unit_state_entering_seat;advance(1);
   CHECK(run(0)->dropship==craft,"legacy seat-triggered route lost its evacuation receipt");
   units[0].unit.animation.state=_unit_state_idle;
  }
  if(!strcmp(case_name,"transport-landed-loop"))
   CHECK(extraction_transport_can_board(unit_handles[0],craft,0),"landing-only map refused native boarding after touchdown");
  if(!strcmp(case_name,"transport-pilot-receipt"))transport_seats[0].flags=FLAG(_unit_seat_driver_bit);
  if(!strcmp(case_name,"transport-seat"))units[0].unit.parent_seat_index=2;
  if(!strcmp(case_name,"transport-stale"))units[0].object.parent_object_index=craft+0x10000;
  if(!strcmp(case_name,"transport-wrong-faction")||!strcmp(case_name,"transport-missing-faction"))units[0].object.owner_team_index=_game_team_covenant;
  if(!strcmp(case_name,"transport-dead"))dropships[0].object.damage_flags=FLAG(_object_dead_bit);
  advance(1);
  if(!strcmp(case_name,"transport-seat")||!strcmp(case_name,"transport-stale")||!strcmp(case_name,"transport-pilot-receipt")||
   !strcmp(case_name,"transport-wrong-faction")||!strcmp(case_name,"transport-missing-faction")||!strcmp(case_name,"transport-dead")) {
   CHECK(run(0)->dropship==NONE&&run(0)->phase==_extraction_ready,"invalid native seat/ship/faction received boarding credit");
   dropships[faction].object.position.x=0;advance(1);
   CHECK(run(0)->gear.record.phase==_gear_deployed&&weapon_try_and_get(loot),"invalid transport banked owned equipment");return 0;
  }
  CHECK(run(0)->dropship==craft&&run(0)->phase==_extraction_ready,"real assigned LZ seat not recorded");
  if(!strncmp(case_name,"transport-crash-",16)) {
   unsigned long generation=run(0)->gear.record.generation;
   long replacement=craft+0x10000;
   dropships[0].object.damage_flags=FLAG(!strcmp(case_name,"transport-crash-silent")?_object_die_act_of_god_silent_bit:
    !strcmp(case_name,"transport-crash-no-statistics")?_object_die_act_of_god_no_statistics_bit:_object_die_act_of_god_bit);
   if(!strcmp(case_name,"transport-crash-hub"))dropships[0].object.position.x=0;
   advance(1);
   CHECK(run(0)->dropship==NONE&&run(0)->phase==_extraction_ready,"dying transport retained boarding credit or banked during native destruction");
   dropships[0].object.position.x=0;advance(1);
   CHECK(run(0)->gear.record.phase==_gear_deployed&&run(0)->gear.record.generation==generation&&weapon_try_and_get(loot),
    "failed flight consumed, lost or rewarded surviving player equipment");
   /* Native salted replacement: neither a reused object slot nor a new seat
    * at the hub substitutes for another actual LZ boarding. */
   dropship_handles[0]=replacement;dropships[0].object.damage_flags=0;
   units[0].object.parent_object_index=replacement;advance(1);
   CHECK(run(0)->dropship==NONE&&run(0)->gear.record.phase==_gear_deployed&&weapon_try_and_get(loot),
    "replacement ship inherited the failed trip's arrival receipt");
   units[0].object.parent_object_index=NONE;units[0].object.position.x=20;
   control_tag.control.type=1;device_group_set_actual_value(1,0.f);touch(1,0);
   CHECK(device_groups[1].actual_value==1.f&&!run(0)->activation_ticks&&run(0)->gear.record.generation==generation,
    "survivor could not recall replacement without reserving or rewarding gear again");
   dropships[0].object.position.x=20;units[0].object.parent_object_index=replacement;advance(1);
   CHECK(run(0)->dropship==replacement,"fresh physical LZ boarding did not rearm recovery after a crash");
   dropships[0].object.position.x=7;advance(1);
   CHECK(run(0)->gear.record.phase==_gear_deployed&&weapon_try_and_get(loot),"replacement flight banked before arrival");
   native_cinematic=TRUE;dropships[0].object.position.x=0;advance(1);
   CHECK(run(0)->gear.record.phase==_gear_deployed&&weapon_try_and_get(loot),"replacement banked during departure cinematic");
   native_cinematic=FALSE;advance(1);
   CHECK(run(0)->phase==_extraction_returned&&run(0)->gear.record.count==1&&!weapon_try_and_get(loot),
    "successful replacement flight failed to consume and bank actual gear once");
   units[0].object.parent_object_index=NONE;units[0].object.position.x=0;touch(0,0);
   CHECK(run(0)->phase==_extraction_deployed&&run(0)->gear.record.reserved_count==1,
    "recovered survivor equipment was not available for the next deployment");
   extraction_reset();return 0;
  }
  if(!strncmp(case_name,"transport-boarded",17)) {
   boolean other=!strcmp(case_name,"transport-boarded-other")||!strcmp(case_name,"transport-boarded-identity");
   CHECK(device_groups[10].actual_value==1.f,"single requested evacuation was not ready");
   if(!strcmp(case_name,"transport-boarded-forced-exit")) {
    client=TRUE;
    extraction_transport_seat_transition_started(&units[0]);
    client=FALSE;
    CHECK(device_groups[10].actual_value==1.f,"a client invalidated the host's crew signal");
    units[0].object.owner_team_index=_game_team_covenant;
    dropships[0].object.damage_flags|=FLAG(_object_dead_bit);
    extraction_transport_seat_transition_started(&units[0]);
    CHECK(!device_groups[10].actual_value,"a forced exit left the ship's previous crew visible to HaloScript");
    extraction_reset();return 0;
   }
   if(!strcmp(case_name,"transport-boarded-recording")) {
    short leg;
    CHECK(extraction.dropship_landing_groups[0]==NONE,"fixture requires a boarding-only map");
    for(leg=0;leg<2;leg++) {
     recorded_aircraft=craft;
     extraction_transport_recording_started(dropship_handles[1]);
     CHECK(device_groups[10].actual_value==1.f,"another ship revoked this crew's readiness");
     client=TRUE;extraction_transport_recording_started(craft);client=FALSE;
     CHECK(device_groups[10].actual_value==1.f,"a client revoked host crew readiness");
     extraction_transport_recording_started(craft);
     CHECK(!device_groups[10].actual_value,"boarding-only map kept stale readiness when playback started");
     advance(1);
     CHECK(!device_groups[10].actual_value&&run(0)->dropship==craft,
      "active flight republished readiness or lost its native boarding record");
     recorded_aircraft=NONE;advance(1);
     CHECK(device_groups[10].actual_value==1.f,"cleanup did not rearm the remaining crew");
    }
    extraction_reset();return 0;
   }
   if(!strncmp(case_name,"transport-boarded-squad-",23)) {
    boolean same=!strcmp(case_name,"transport-boarded-squad-wait");
    boolean hub=!strcmp(case_name,"transport-boarded-squad-hub");
    extraction.squads[0].name=9;extraction.squads[1].name=10;
    extraction.squads[0].operation=1;run(0)->squad=0;run(0)->squad_operation=1;
    CHECK(extraction_open_gear(run(1),&players[1]),"fixture second owner could not open existing gear");
    run(1)->squad=same?0:1;touch(0,1);
    CHECK(run(1)->phase==_extraction_deployed,"second squad could not prepare its existing gear");
    if(hub) {
     dropships[0].object.position.x=0;run(0)->phase=_extraction_deployed;run(0)->dropship=NONE;
     advance(1);
     CHECK(device_groups[10].actual_value==1.f,"another squad on foot at the hub blocked a seated insertion crew");
    } else {
     units[1].object.position.x=20;touch(1,1);advance(1);
     CHECK(device_groups[10].actual_value==(same?0.f:1.f),"unboarded squad activation controlled another squad's departure");
     advance(300);
     CHECK(device_groups[10].actual_value==(same?0.f:1.f),"another ready field squad blocked the boarded crew");
     units[1].object.parent_object_index=craft;units[1].unit.parent_seat_index=1;
     extraction_transport_seat_transition_started(&units[1]);
     CHECK(!device_groups[10].actual_value,"late boarder left prior crew readiness visible to HaloScript");
     units[1].unit.animation.state=_unit_state_entering_seat;advance(1);
     CHECK(!device_groups[10].actual_value&&run(1)->dropship==NONE,"late boarder was counted before entering the seat");
     units[1].unit.animation.state=_unit_state_idle;advance(1);
     CHECK(device_groups[10].actual_value==1.f,"actual joint boarding failed to admit both participating squads");
     if(!strcmp(case_name,"transport-boarded-squad-stale")) {
      run(1)->squad_operation++;advance(1);
      CHECK(!device_groups[10].actual_value,"stale operation authorized a shared transport departure");
     }
     if(!strcmp(case_name,"transport-boarded-squad-revoked")) {
      extraction.squads[1].ready_group=8;device_groups[8].actual_value=0.f;advance(1);
      CHECK(run(1)->phase==_extraction_deployed&&units[1].object.parent_object_index==craft,
       "objective revocation did not leave an ineligible passenger physically attached");
      CHECK(!device_groups[10].actual_value,"evacuation admitted a still-seated passenger with revoked objectives");
      unit_exit_seat_end(unit_handles[1]);advance(1);
      CHECK(device_groups[10].actual_value==1.f&&run(1)->gear.record.phase==_gear_deployed,
       "unrelated squad could not proceed after the ineligible passenger disembarked");
     }
     if(!strcmp(case_name,"transport-boarded-squad-mixed")) {
      units[1].object.parent_object_index=NONE;advance(1);
      CHECK(device_groups[10].actual_value==1.f,"a squad that left the shared craft retained its departure veto");
     }
    }
    extraction_reset();return 0;
   }
   players[1].team_index=units[1].object.owner_team_index=other?_game_team_covenant:_game_team_player;
   touch(0,1);units[1].object.position.x=20;touch(1,1);advance(1);
   CHECK(device_groups[10].actual_value==(other?1.f:0.f),"activation crew/faction readiness incorrect");
   advance(300);CHECK(device_groups[10].actual_value==(other?1.f:0.f),"unboarded requesting crew counted as seated");
   units[1].object.parent_object_index=dropship_handles[other?1:0];units[1].unit.parent_seat_index=1;advance(1);
   CHECK(device_groups[10].actual_value==1.f&&device_groups[11].actual_value==(other?1.f:0.f),"native crew boarding did not publish independent readiness");
   if(!strcmp(case_name,"transport-boarded-native-exit")) {
    native_animation_graph.unit_seats=(struct tag_block){1,&native_animation_seat};
    native_animation_seat.animations=(struct tag_block){9,native_animation_indices};
    native_animation_indices[8].animation_index=1;
    units[0].definition_index=4;
    CHECK(unit_try_and_exit_seat(unit_handles[0]),"native exit animation failed to start");
    CHECK(units[0].object.parent_object_index==craft&&units[0].unit.animation.state==_unit_state_exiting_seat,
     "fixture did not leave the exiting passenger attached");
    CHECK(!device_groups[10].actual_value,"departure remained ready after the native exit started");
    advance(1);
    CHECK(!device_groups[10].actual_value,"still-attached exiting passenger republished departure readiness");
    units[0].object.parent_object_index=NONE;units[0].unit.animation.state=_unit_state_idle;advance(1);
    CHECK(!device_groups[10].actual_value,"missing passenger authorized departure after disembarking");
    units[0].object.parent_object_index=craft;advance(1);
    CHECK(device_groups[10].actual_value==1.f,"physical reboarding did not restore departure readiness");
   } else if(!strcmp(case_name,"transport-boarded-ship")) {
    dropships[0].object.damage_flags=FLAG(_object_die_act_of_god_bit);advance(1);
    CHECK(!device_groups[10].actual_value&&run(0)->dropship==NONE,"dying aircraft retained crew readiness or passenger receipt");
   } else if(!strcmp(case_name,"transport-boarded-pending")) {
    units[0].object.damage_flags=FLAG(_object_die_act_of_god_bit);advance(1);
    CHECK(!device_groups[10].actual_value,"pending native death authorized departure");
   } else if(!strcmp(case_name,"transport-boarded-identity")) {
    units[0].unit.player_index=NONE;advance(1);
    CHECK(!device_groups[10].actual_value,"unowned body authorized departure");
   } else if(!strcmp(case_name,"transport-boarded-owner-state")) {
    run(0)->gear.pending=TRUE;extraction_transport_readiness();
    CHECK(!device_groups[10].actual_value,"pending gear authorized a boarded departure");
    run(0)->gear.pending=FALSE;extraction_transport_readiness();
    CHECK(device_groups[10].actual_value==1.f,"valid gear did not recover departure readiness");
    players[0].team_index=_game_team_covenant;extraction_transport_readiness();
    CHECK(!device_groups[10].actual_value,"changed player allegiance authorized a stale seat");
    players[0].team_index=_game_team_player;extraction_transport_readiness();
    CHECK(device_groups[10].actual_value==1.f,"matching allegiance did not recover departure readiness");
   } else {
    units[0].object.parent_object_index=NONE;advance(1);
    CHECK(!device_groups[10].actual_value,"lost seat retained departure readiness");
    units[0].object.parent_object_index=craft;native_cinematic=TRUE;advance(1);
    CHECK(!device_groups[10].actual_value,"cinematic authorized a new departure");
    native_cinematic=FALSE;advance(1);CHECK(device_groups[10].actual_value==1.f,"normal boarding did not recover readiness");
    dropships[0].object.position.x=7;advance(1);CHECK(!device_groups[10].actual_value,"in-flight ship remained ready at a landing pad");
   }
   extraction_reset();return 0;
  }
  if(!strncmp(case_name,"transport-callback",18)) {
   boolean other=!strcmp(case_name,"transport-callback-other");
   boolean lost=!strcmp(case_name,"transport-callback-aborted-loss");
   boolean aborted_recording=!strcmp(case_name,"transport-callback-aborted-recording");
   boolean recording=aborted_recording||!strcmp(case_name,"transport-callback-recording");
   boolean aborted=lost||aborted_recording||!strcmp(case_name,"transport-callback-aborted");
   boolean field=aborted||!strcmp(case_name,"transport-callback-field");
   boolean disconnect=!strcmp(case_name,"transport-callback-disconnect");
   boolean escrow_disconnect=!strcmp(case_name,"transport-callback-escrow-disconnect");
   boolean outage=faction||!strcmp(case_name,"transport-callback-escrow-outage");
   boolean pending=!strcmp(case_name,"transport-callback-pending")||disconnect;
   boolean stale_receipt=!strcmp(case_name,"transport-callback-stale-receipt");
   short i;
   for(i=0;i<3;i++) {
    strcpy(transport_scripts[i].name,i==0?"forerunner_pelican_complete":i==1?"forerunner_spirit_complete":"forerunner_extraction_complete");
    transport_scripts[i].script_type=_hs_script_dormant;transport_scripts[i].return_type=_hs_type_void;
   }
   if(outage)strcpy(transport_scripts[1-faction].name,faction?"forerunner_spirit_aborted":"forerunner_pelican_aborted");
   if(!strcmp(case_name,"transport-callback-signature"))transport_scripts[0].script_type=_hs_script_startup;
   if(!strcmp(case_name,"transport-callback-continuous"))transport_scripts[0].script_type=_hs_script_continuous;
   scenario.hs_scripts.count=3;scenario.hs_scripts.address=transport_scripts;
   units[1].object.owner_team_index=(other||faction)?_game_team_covenant:_game_team_player;
   touch(0,1);pickup(1,2);units[1].object.position.x=20;
   if(!field) {
    touch(1,1);advance(300);
    units[1].object.parent_object_index=dropship_handles[(other||faction)?1:0];units[1].unit.parent_seat_index=1;advance(1);
    CHECK(run(1)->dropship==dropship_handles[(other||faction)?1:0],"second crew member did not board natively");
   }
   CHECK(!transport_wakes[0]&&!transport_wakes[1]&&!completion_wakes,"boarding alone released a transport");
   if(aborted) {
    strcpy(transport_scripts[1].name,"forerunner_pelican_aborted");
    dropships[0].object.position.x=7;
    if(lost) {fail_write=TRUE;units[0].object.damage_flags=FLAG(_object_dead_bit);}
    else players[0].quit_out_of_game=TRUE;
    advance(1);CHECK(!transport_aborts[0],"aborted flight released before reaching the hub");
    dropships[0].object.position.x=0;
    native_cinematic=TRUE;advance(1);
    CHECK(!transport_aborts[0],"aborted flight released during the departure cinematic");
    native_cinematic=FALSE;
    if(recording) {
     recorded_aircraft=craft;advance(2);
     CHECK(!transport_aborts[0]&&!transport_wakes[0],"aborted aircraft released while playback still owned it");
     recorded_aircraft=NONE;
    }
    advance(1);
    if(lost) {
     CHECK(run(0)->phase==_extraction_losing&&!transport_aborts[0],"uncertain loss released the aircraft");
     fail_write=FALSE;advance(30);
     CHECK(run(0)->phase==_extraction_lost&&run(0)->gear.record.count==0,"failed flight banked gear");
    }
    CHECK(transport_aborts[0]==1&&!transport_wakes[0]&&!completion_wakes,
     "abandoned aircraft could not rearm without signaling successful recovery");
    CHECK(run(1)->phase==_extraction_deployed,"unboarded crew lost its independent operation");
    advance(60);CHECK(transport_aborts[0]==1&&!transport_aborts[1],"same abandoned arrival repeated or released the other faction");
    extraction_reset();return 0;
   }
   dropships[faction].object.position.x=0;
   native_cinematic=TRUE;advance(1);
   CHECK(!transport_wakes[0]&&!transport_wakes[1],"transport released during cinematic");
   native_cinematic=FALSE;
   if(recording) {
    long crewmate_loot=units[1].unit.weapon_object_indices[0];
    CHECK(extraction.dropship_landing_groups[0]==NONE,"fixture requires a boarding-only map");
    recorded_aircraft=craft;advance(2);
    CHECK(run(0)->phase==_extraction_ready&&run(1)->phase==_extraction_ready&&
     weapon_try_and_get(loot)&&weapon_try_and_get(crewmate_loot),
     "return playback consumed passenger inventory at the hub");
    CHECK(!transport_wakes[0]&&!transport_aborts[0]&&!completion_wakes,
     "return playback released the transport or completed the mission");
    recorded_aircraft=NONE;
   }
   if(stale_receipt) {
    struct extraction_run old_arrival;
    extraction_update_run(run(0),&players[0],++tick);
    old_arrival=*run(0);
    old_arrival.dropship+=0x10000;
    extraction_remember_bank(&old_arrival);
    CHECK(extraction.dropship_banked[0]==craft,"older aircraft settlement displaced the current aircraft receipt");
    advance(1);
   } else if(pending) {
    extraction_update_run(run(0),&players[0],++tick);
    CHECK(run(0)->phase==_extraction_returned,"first crew member failed to bank");
    fail_write=TRUE;advance(1);
    CHECK(run(1)->phase==_extraction_ready&&!transport_wakes[0],"unbanked same-ship crew released the aircraft");
    if(disconnect) {
     players[0].quit_out_of_game=TRUE;advance(1);
     CHECK(!transport_wakes[0],"banked player leaving released a ship with a pending crewmate");
     fail_write=FALSE;players[1].quit_out_of_game=TRUE;advance(1);
     CHECK(transport_wakes[0]==1&&!completion_wakes,
      "banked player leaving erased this aircraft's receipt");
     advance(60);CHECK(transport_wakes[0]==1,"same arrival repeated after crew disconnected");
     extraction_reset();return 0;
    }
    fail_write=FALSE;advance(30);
   } else if(escrow_disconnect||outage) {
    publish_failure=TRUE;advance(1);
    CHECK(run(0)->phase==_extraction_settling&&run(1)->phase==_extraction_settling&&
     !transport_wakes[0]&&!transport_wakes[1],"uncertain escrow published a transport callback");
    if(outage){
     byte receipts[2][GEAR_ID_BYTES];
     for(i=0;i<2;i++){
      memcpy(receipts[i],run(i)->gear.run,GEAR_ID_BYTES);
      players[i].quit_out_of_game=TRUE;
     }
     advance(2);
     CHECK(!run(0)->gear.opened&&!run(1)->gear.opened&&transport_aborts[faction]==1&&
           !transport_wakes[0]&&!transport_wakes[1]&&!completion_wakes,"unconfirmed crew released a success callback");
     publish_failure=FALSE;
     for(i=0;i<2;i++){
      players[i].quit_out_of_game=FALSE;
      player_handles[i]+=0x10000;units[i].unit.player_index=player_handles[i];
      unit_handles[i]+=0x10000;players[i].unit_index=unit_handles[i];
      units[i].object.parent_object_index=NONE;units[i].unit.parent_seat_index=NONE;
      units[i].object.position.x=0;
     }
     remote_account[0]++;touch(2,1);
     CHECK(run(1)->gear.opened&&!run(1)->gear.record.count&&!run(1)->gear.record.extractions,
           "replacement inherited an escaped passenger's bank");
     remote_account[0]--;
     for(i=1;i>=0;i--){
      touch(2,i);advance(1);
      CHECK(run(i)->gear.opened&&run(i)->gear.record.extractions==1&&run(i)->gear.record.count==1&&
            !memcmp(receipts[i],run(i)->gear.record.settled_run,GEAR_ID_BYTES),"lost passenger %d receipt",i);
      long balance=run(i)->gear.record.credits;
      touch(2,i);advance(30);
      CHECK(run(i)->gear.record.credits==balance&&run(i)->gear.record.extractions==1,
            "duplicate payout for passenger %d",i);
     }
     CHECK(!transport_wakes[0]&&!transport_wakes[1]&&!completion_wakes&&transport_aborts[faction]==1,"late receipt released the old aircraft twice");
     extraction_reset();return 0;
    }
    publish_failure=FALSE;players[0].quit_out_of_game=players[1].quit_out_of_game=TRUE;
    advance(1);CHECK(transport_wakes[0]==1&&!completion_wakes,
     "durable escrow banking on close lost its physical transport receipt");
    extraction_reset();return 0;
   } else if(!strcmp(case_name,"transport-callback-settlement-fault")) {
    long crewmate_loot=units[1].unit.weapon_object_indices[0];
    CHECK(weapon_try_and_get(crewmate_loot),"second crew member had no native loot before arrival");
    CHECK(device_groups[11].actual_value==1.f,"fixture did not publish landing before recovery");
    advance(1);
    CHECK(extraction.suspended&&run(0)->gear.record.phase==_gear_escrow&&weapon_try_and_get(loot),
     "fixture did not stop at an unconsumed first-player escrow");
    CHECK(run(1)->phase==_extraction_ready&&run(1)->gear.record.phase==_gear_deployed&&
     units[1].unit.weapon_object_indices[0]==crewmate_loot&&weapon_try_and_get(crewmate_loot),
     "second crew member settled after the world suspended banking");
    CHECK(!transport_wakes[0]&&!transport_wakes[1]&&!completion_wakes,
     "suspended settlement released the transport or completed the mission");
    CHECK(!device_groups[10].actual_value&&!device_groups[11].actual_value,
     "suspended settlement left aircraft signals enabled");
    advance(30);
    CHECK(run(1)->gear.record.phase==_gear_deployed&&weapon_try_and_get(crewmate_loot),
     "suspended settlement retried another passenger automatically");
    extraction_reset();return 0;
   } else if(!strcmp(case_name,"transport-callback-replaced")) {
    dropship_handles[0]+=0x10000;
    advance(1);
    CHECK(!transport_wakes[0]&&run(0)->phase==_extraction_ready,"replacement ship inherited old crew settlement");
    extraction_reset();return 0;
   } else advance(1);
   CHECK(run(0)->phase==_extraction_returned,"first transport did not bank crew");
   CHECK(transport_wakes[0]==(!strcmp(case_name,"transport-callback-signature")?0:1),"wrong Pelican completion count");
   CHECK(!transport_wakes[1],"Pelican released Spirit");
   if(other||field)CHECK(!completion_wakes&&run(1)->phase!=_extraction_returned,"independent player completed the whole mission");
   if(other) {
    dropships[1].object.position.x=0;advance(1);
    CHECK(transport_wakes[1]==1&&completion_wakes==1,"Spirit crew did not complete independently");
   }
   advance(60);CHECK(transport_wakes[0]<=1&&transport_wakes[1]<=1,"same arrival repeated a transport callback");
   extraction_reset();return 0;
  }
  advance(900);CHECK(run(0)->phase==_extraction_ready,"time alone extracted seated passengers");
  if(!strcmp(case_name,"transport-disembark"))units[0].object.parent_object_index=NONE;
  if(!strcmp(case_name,"transport-team-change"))units[0].object.owner_team_index=_game_team_flood;
  if(!strcmp(case_name,"transport-replaced")) {
   dropship_handles[faction]+=0x10000;units[0].object.parent_object_index=dropship_handles[faction];
  }
  if(!strcmp(case_name,"transport-disembark")||!strcmp(case_name,"transport-team-change")||!strcmp(case_name,"transport-replaced")) {
   advance(1);CHECK(run(0)->dropship==NONE,"lost seat/body/faction kept stale boarding receipt");
   dropships[faction].object.position.x=0;units[0].object.parent_object_index=dropship_handles[faction];
   units[0].object.owner_team_index=faction?_game_team_covenant:_game_team_player;advance(1);
   CHECK(run(0)->phase==_extraction_ready&&weapon_try_and_get(loot),"reboarding at destination bypassed the landing zone");return 0;
  }
  dropships[faction].object.position.x=7;advance(1);
  CHECK(run(0)->phase==_extraction_ready&&weapon_try_and_get(loot),"in-flight/local body position caused early recovery");
  dropships[faction].object.position.x=0;native_cinematic=TRUE;advance(1);
  CHECK(run(0)->phase==_extraction_ready&&weapon_try_and_get(loot),"cinematic banked before departure sequence ended");
  native_cinematic=FALSE;
  if(!strncmp(case_name,"transport-landed",16)) {
   dropships[0].object.flags&=~FLAG(_object_on_ground_bit);advance(1);
   CHECK(run(0)->phase==_extraction_ready&&weapon_try_and_get(loot),"airborne hub arrival banked equipment");
   dropships[0].object.flags|=FLAG(_object_on_ground_bit);
  }
  advance(1);
  CHECK(run(0)->phase==_extraction_returned&&run(0)->gear.record.count==1&&!weapon_try_and_get(loot),"boarded arrival did not bank exactly once");
  advance(30);CHECK(run(0)->gear.record.count==1,"arrived passenger duplicated loot");
  extraction_reset();return 0;
 }
 if(!strcmp(case_name,"notice-routing")||!strcmp(case_name,"notice-controller")||!strcmp(case_name,"notice-broadcast")||!strcmp(case_name,"notice-fallback")) {
  int host_before=local_notices,remote_before=remote_notices;short j;
  char full[128],host_text[160]={0},remote_text[160]={0};
  if(!strcmp(case_name,"notice-broadcast")) {
   local_views=2;extraction_notice("Operation ready.");
   CHECK(local_notices==host_before+1&&remote_notices==remote_before+1,"shared host chat received duplicate global notices");
   CHECK(!strcmp(local_notice_history[host_before%4],remote_notice_history[remote_before%4]),"broadcast recipients saw different text");
   local_views=0;extraction_notice("Operation ready.");CHECK(local_notices==host_before+1&&remote_notices==remote_before+2,"dedicated notice invented a local recipient");
   CHECK(!native_hud_notices,"global notice used conflicting native HUD layout");return 0;
  }
  if(!strcmp(case_name,"notice-controller")) {
   players[0].local_player_index=1;players[0].network_player_data.controller_index=3;
   extraction_player_notice(player_handles[0],"Prepared gear is ready.");
   CHECK(local_notices==host_before+1&&!strncmp(local_notice_history[host_before%4],"P2 | ",5)&&remote_notices==remote_before&&!native_hud_notices,"local notice used wrong view, recipient or renderer");return 0;
  }
  memset(full,'x',127);full[127]=0;
  if(!strcmp(case_name,"notice-fallback")) {
   notice_chat_visible=FALSE;extraction_player_notice(player_handles[0],full);extraction_player_notice(player_handles[1],full);
   CHECK(local_notices==host_before+4&&remote_notices==remote_before+1&&native_hud_notices==4,"unavailable chat hid local feedback or changed remote routing");
   for(j=3;j>=0;j--)strcat(host_text,local_notice_history[(host_before+j)%4]);
   /* A native word boundary puts the prefix on its own line; the newline
    * replaces its separating space, while every data character survives. */
   CHECK(!strncmp(host_text,"P1 |",4)&&!strcmp(host_text+4,full),"native HUD fallback lost the controller or notice tail");
   CHECK(!strncmp(remote_notice_history[remote_before%4],"P3 | ",5)&&!strcmp(remote_notice_history[remote_before%4]+5,full),"host visibility setting changed a remote notice");return 0;
  }
  extraction_player_notice(player_handles[0],full);extraction_player_notice(player_handles[1],full);
  CHECK(local_notices==host_before+1&&remote_notices==remote_before+1&&!native_hud_notices,"long notice truncated or used conflicting layouts");
  for(j=0;j<1;j++) {
   char const *host=local_notice_history[(host_before+j)%4],*remote=remote_notice_history[(remote_before+j)%4];
   CHECK(!strncmp(host,"P1 | ",5)&&!strncmp(remote,"P3 | ",5)&&!strcmp(host+5,remote+5),"host/client formatting or controller ownership differs");
   strcat(host_text,host+5);strcat(remote_text,remote+5);
  }
  CHECK(!strcmp(host_text,full)&&!strcmp(remote_text,full),"packet splitting lost notice characters");return 0;
 }
 if(!strcmp(case_name,"notice-complete")) {
  touch(0,0);pickup(0,1);escape(0);
  CHECK(strstr(local_notice_history[(local_notices-1)%4],"GEAR BANKED | Stash"),"bank result missing from shared notice layout");
  CHECK(!native_hud_notices,"return feedback overlapped the chat/debrief layout");
  extraction_reset();return 0;
 }
 if(!strcmp(case_name,"battery-stash")) {
  struct game_modes_inventory captured,loadout;
  struct gear_record legacy;
  struct weapon_datum *weapon;
  short room[2]={4,4};
  touch(0,0);
  CHECK(run(0)->phase==_extraction_deployed,"initial deployment failed");
  a=pickup(0,1);
  weapon=weapon_get(a);
  weapon->weapon.age=.375f;
  weapon->weapon.magazines[0].rounds_loaded=0;
  weapon->weapon.magazines[0].rounds_total=100;
  weapon_tag.weapon.flags|=FLAG(_weapon_cannot_fire_at_maximum_age_bit);
  memset(&magazine,0,sizeof(magazine));
  CHECK(game_modes_inventory_capture(player_handles[0],&captured)&&captured.weapon_count==1,
   "battery weapon capture failed");
  CHECK(captured.weapons[0].age==.375f&&!captured.weapons[0].rounds_reserve[0],
   "battery capture saved the unused native round count");
  escape(0);
  CHECK(run(0)->gear.record.count==1&&!weapon_try_and_get(a),"battery weapon was not banked once");
  legacy=run(0)->gear.record;
  legacy.items[0].equipment.rounds_reserve[0]=100;
  magazine.rounds_loaded_maximum=20;
  CHECK(!game_modes_inventory_weapon_compatible(&legacy.items[0].equipment),
   "battery tag bypassed the reserve limit of a real magazine");
  magazine.rounds_loaded_maximum=0;
  CHECK(gear_commit(&run(0)->gear,&legacy),"could not seed a previously saved battery weapon");
  extraction_reset();advance(1);touch(2,0);
  CHECK(run(0)->gear.record.count==1&&run(0)->gear.record.items[0].equipment.rounds_reserve[0]==100,
   "reopen rewrote or lost the saved weapon");
  CHECK(gear_loadout(&run(0)->gear,&loadout,FALSE),"empty faction loadout could not initialize");
  scenario.starting_profiles=(struct tag_block){2,faction_profiles};
  faction_profiles[0].primary_weapon.weapon.index=1;
  faction_profiles[0].primary_weapon.rounds_total=100;
  faction_profiles[0].secondary_weapon.weapon.index=NONE;
  CHECK(game_modes_inventory_starting_profile(0,2,room,&loadout)&&loadout.weapon_count==1&&
   !loadout.weapons[0].rounds_reserve[0]&&loadout.weapons[0].age==0.f,
   "native faction profile could not grant a fresh battery weapon");
  scenario.starting_profiles.count=0;
  touch(0,0);
  CHECK(run(0)->phase==_extraction_deployed&&run(0)->gear.record.reserved_count==1,
   "old battery weapon could not be reissued from the stash");
  weapon=weapon_get(units[0].unit.weapon_object_indices[0]);
  CHECK(weapon->weapon.age==.375f&&!weapon->weapon.magazines[0].rounds_loaded&&
   !weapon->weapon.magazines[0].rounds_total,"battery reissue changed charge or restored unused rounds");
  escape(0);
  CHECK(run(0)->gear.record.count==1&&run(0)->gear.record.items[0].equipment.age==.375f&&
   !run(0)->gear.record.items[0].equipment.rounds_reserve[0],"second extraction duplicated gear or lost battery charge");
  extraction_reset();return 0;
 }
 if(!strncmp(case_name,"stowed-",7)) {
  struct game_modes_inventory captured;short room[2];long stowed;
  pickup(0,1);stowed=pickup(0,2);weapon_get(stowed)->object.parent_object_index=NONE;
  if(!strcmp(case_name,"stowed-loop")) {
   CHECK(game_modes_inventory_capture(player_handles[0],&captured)&&captured.weapon_count==2,
    "native stowed weapon blocked capture");
   touch(0,0);CHECK(run(0)->phase==_extraction_deployed,"stowed starting gear blocked deployment");
   escape(0);CHECK(run(0)->gear.record.count==2&&!weapon_try_and_get(stowed),"stowed loot not consumed and banked once");
   touch(0,0);CHECK(run(0)->phase==_extraction_deployed&&run(0)->gear.record.reserved_count==2,"stowed gear not redeployable");
   weapon_get(units[0].unit.weapon_object_indices[1])->object.parent_object_index=NONE;
   escape(0);CHECK(run(0)->gear.record.count==2,"redeployed stowed gear duplicated or lost");
   extraction_reset();advance(1);touch(2,0);CHECK(run(0)->gear.record.count==2,"stowed bank did not survive reopen");
  } else {
   if(!strcmp(case_name,"stowed-owner"))weapon_get(stowed)->object.owner_player_index=player_handles[1];
   else if(!strcmp(case_name,"stowed-ground"))weapon_get(stowed)->object.flags|=FLAG(_object_connected_to_map_bit);
   else if(!strcmp(case_name,"stowed-unmarked"))weapon_get(stowed)->item.flags&=~FLAG(_item_attached_to_unit_bit);
   else if(!strcmp(case_name,"stowed-nonplayer"))weapon_get(stowed)->item.flags&=~FLAG(_item_belongs_to_player_bit);
   else if(!strcmp(case_name,"stowed-parent"))weapon_get(stowed)->object.parent_object_index=unit_handles[1];
   else CHECK(FALSE,"unknown stowed case");
   CHECK(!game_modes_inventory_capture(player_handles[0],&captured)&&!captured.weapon_count,
    "unsafe detached ownership recovered loot");
   CHECK(!game_modes_inventory_grenade_room(player_handles[0],room),"unsafe inventory admitted loadout");
   touch(0,0);CHECK(run(0)->phase==_extraction_hub,"unsafe inventory deployed");
  }
  extraction_reset();return 0;
 }
 if(!strncmp(case_name,"mission-",8)) {
  strcpy(completion_script.name,"forerunner_extraction_complete");
  completion_script.script_type=_hs_script_dormant;completion_script.return_type=_hs_type_void;
  scenario.hs_scripts.count=1;scenario.hs_scripts.address=&completion_script;
  advance(1);CHECK(!completion_wakes,"idle hub completed an operation");
  touch(0,0);touch(0,1);pickup(0,1);pickup(1,2);
  escape(0);CHECK(!completion_wakes,"first survivor completed the whole operation");
  if(!strcmp(case_name,"mission-signature")||!strcmp(case_name,"mission-return-type")) {
   if(!strcmp(case_name,"mission-signature"))completion_script.script_type=_hs_script_continuous;
   else completion_script.return_type=_hs_type_boolean;
   escape(1);CHECK(!completion_wakes,"incompatible mission continuation was woken");
  } else if(!strcmp(case_name,"mission-restore")) {
   extraction_restored();advance(1);CHECK(!completion_wakes,"restored world completed an operation");
  } else {
   units[1].object.position.x=20.f;touch(1,1);advance(300);
   units[1].object.position.x=0.f;
   if(!strcmp(case_name,"mission-pending")) {
    publish_failure=TRUE;advance(1);
    CHECK(run(1)->phase==_extraction_settling&&!completion_wakes,"uncertain banking completed an operation");
    publish_failure=FALSE;advance(30);
   } else {
    units[0].object.damage_flags=FLAG(_object_die_act_of_god_silent_bit);advance(1);
    CHECK(run(1)->phase==_extraction_returned&&!completion_wakes,"pending native death completed an operation");
    units[0].object.damage_flags=0;advance(1);
   }
   CHECK(completion_wakes==1,"durably returned survivors did not wake authored completion");
   advance(30);touch(0,0);escape(0);
   CHECK(completion_wakes==1,"same-map redeployment repeated a one-shot completion");
  }
  extraction_reset();return 0;
 }
 if(!strcmp(case_name,"pending-deploy")||!strcmp(case_name,"pending-escape")) {
  short flags[]={_object_die_act_of_god_bit,_object_die_act_of_god_silent_bit,_object_die_act_of_god_no_statistics_bit};
  short i;struct game_modes_inventory captured;byte item_id[GEAR_ID_BYTES];
  touch(0,0);a=pickup(0,1);escape(0);
  memcpy(item_id,run(0)->gear.record.items[0].id,GEAR_ID_BYTES);
  if(!strcmp(case_name,"pending-escape")) {
   touch(0,0);a=units[0].unit.weapon_object_indices[0];
   units[0].object.position.x=20.f;touch(1,0);advance(300);units[0].object.position.x=0.f;
  }
  for(i=0;i<3;i++) {
   unsigned long generation=run(0)->gear.record.generation;
   units[0].object.damage_flags=FLAG(flags[i]);
   CHECK(!game_modes_inventory_capture(player_handles[0],&captured),"pending native death captured recoverable equipment");
   if(!strcmp(case_name,"pending-deploy")) {
    touch(0,0);CHECK(run(0)->phase==_extraction_returned&&run(0)->gear.record.count==1,
     "pending native death deployed persistent equipment");
   } else {
    advance(1);CHECK(run(0)->phase==_extraction_ready&&weapon_try_and_get(a)&&!run(0)->gear.record.count,
     "pending native death banked a successful escape or consumed native loot");
   }
   CHECK(run(0)->gear.record.generation==generation,"pending death changed the persistent stash");
  }
  units[0].object.damage_flags=0;
  if(!strcmp(case_name,"pending-deploy")) {
   touch(0,0);CHECK(run(0)->phase==_extraction_deployed,"cleared native request prevented legitimate deployment");
  }
  else {
   units[0].object.damage_flags=FLAG(_object_dead_bit);advance(1);
   CHECK(run(0)->phase==_extraction_lost&&!run(0)->gear.record.count,"native death earned escape rewards");
   /* Halo releases the exact carried weapon; a survivor takes it through
    * native ownership, not a new corpse inventory or a former-owner claim. */
   CHECK(unit_drop_weapon(unit_handles[0],a),"native corpse drop failed");touch(0,1);
   CHECK(unit_add_weapon_to_inventory(unit_handles[1],a,0),"survivor could not pick up death loot");escape(1);
   CHECK(run(1)->gear.record.count==1&&!run(0)->gear.record.count&&!weapon_try_and_get(a)&&
    !memcmp(item_id,run(1)->gear.record.items[0].id,GEAR_ID_BYTES),"death loot did not settle once with its original identity for the survivor");
  }
  extraction_reset();return 0;
 } else if(!strncmp(case_name,"biped-",6)) {
  byte ids[2][GEAR_ID_BYTES];long carried[2];short index;
  touch(0,0);pickup(0,1);pickup(0,2);escape(0);
  for(index=0;index<2;index++)memcpy(ids[index],run(0)->gear.record.items[index].id,GEAR_ID_BYTES);
  carried[0]=pickup(0,1);carried[1]=pickup(0,2);
  units[0].unit.current_weapon_index=units[0].unit.desired_weapon_index=1;
  before=weapon_count;
  unusable_tag=!strcmp(case_name,"biped-first") ? 1 : 2;
  if(!strcmp(case_name,"biped-survival")) {
   enabled=FALSE;director=TRUE;firefight.enabled=firefight.gear=TRUE;firefight.phase=1;
   extraction_reset();advance(1);
  } else touch(0,0);
  CHECK(run(0)->phase==_extraction_returned || run(0)->phase==_extraction_hub,
   "unusable biped loadout was deployed");
  CHECK(run(0)->gear.record.count==2&&!run(0)->gear.record.reserved_count,
   "unusable native weapon lost its reservation refund");
  for(index=0;index<2;index++) {
   CHECK(units[0].unit.weapon_object_indices[index]==carried[index]&&
    weapon_get(carried[index])->object.parent_object_index==unit_handles[0],
    "known-incompatible loadout dropped carried equipment before admission");
   CHECK(!memcmp(ids[index],run(0)->gear.record.items[index].id,GEAR_ID_BYTES),
    "refused native loadout changed saved item identity");
  }
  CHECK(units[0].unit.current_weapon_index==1&&units[0].unit.desired_weapon_index==1,
   "known-incompatible loadout changed the carried selection");
  for(index=before;index<weapon_count;index++)CHECK(weapons[index].handle==NONE,
   "refused native loadout left newly created world loot");
  unusable_tag=NONE;
  if(director)advance(30);else touch(0,0);
  CHECK(run(0)->phase==_extraction_deployed&&run(0)->gear.record.reserved_count==2,
   "compatible body could not retry the same saved loadout");
  for(index=0;index<2;index++)CHECK(!memcmp(ids[index],run(0)->gear.record.reserved[index].id,GEAR_ID_BYTES),
   "retry duplicated or substituted recovered equipment");
  if(director){firefight.phase=4;firefight.victory=TRUE;advance(1);}else escape(0);
  CHECK(run(0)->phase==_extraction_returned&&run(0)->gear.record.count==2,
   "retried loadout did not complete the existing recovery loop");
  extraction_reset();return 0;
 }
 if(!strcmp(case_name,"initial-ammo")) {
  struct game_modes_inventory chosen;
  byte id[GEAR_ID_BYTES];
  magazine.rounds_total_maximum=40;magazine.rounds_total_initial=63;
  touch(0,1);pickup(1,1);escape(1);
  memcpy(id,run(1)->gear.record.items[0].id,sizeof(id));
  touch(2,1);
  CHECK(gear_loadout(&run(1)->gear,&chosen,TRUE)&&chosen.weapon_count==1&&
   game_modes_inventory_loadout_valid(&chosen),"authored starting reserve stranded recovered equipment");
  chosen.weapons[0].rounds_reserve[0]=64;
  CHECK(!game_modes_inventory_loadout_valid(&chosen),"reserve above both native limits was admitted");
  touch(0,1);a=units[1].unit.weapon_object_indices[0];
  CHECK(run(1)->phase==_extraction_deployed&&weapon_get(a)->weapon.magazines[0].rounds_total==63,
   "starting reserve was clipped or failed to deploy");
  escape(1);
  CHECK(run(1)->gear.record.count==1&&!memcmp(id,run(1)->gear.record.items[0].id,sizeof(id))&&
   run(1)->gear.record.items[0].equipment.rounds_reserve[0]==63&&!weapon_try_and_get(a),
   "redeployed starting ammunition changed identity, duplicated or lost rounds");
  extraction_reset();return 0;
 }
 if(!strncmp(case_name,"refund-",7)) {
  byte ids[2][GEAR_ID_BYTES], settled[GEAR_ID_BYTES];
  short index;
  touch(0,1);pickup(1,1);pickup(1,2);escape(1);
  memcpy(settled,run(1)->gear.record.settled_run,sizeof(settled));
  for(index=0;index<2;index++) memcpy(ids[index],run(1)->gear.record.items[index].id,GEAR_ID_BYTES);
  before=weapon_count;fail_attach=2;fail_refund=TRUE;touch(0,1);
  CHECK(run(1)->phase==_extraction_cancelling&&run(1)->gear.record.reserved_count==2&&
   !run(1)->gear.record.count,"failed refund was not pending");
  CHECK(!weapon_try_and_get(0x10020+before)&&!weapon_try_and_get(0x10021+before),"ungranted equipment survived refund");
  fail_refund=FALSE;if(!strstr(case_name,"outage"))fail_write=FALSE;
  if(!strcmp(case_name,"refund-disconnect")||!strcmp(case_name,"refund-disconnect-outage")) {
   players[1].quit_out_of_game=TRUE;advance(1);
   CHECK(!run(1)->gear.opened,"disconnected refund retained bank lock");
   players[1].quit_out_of_game=FALSE;advance(1);
  } else if(!strcmp(case_name,"refund-recycled")||!strcmp(case_name,"refund-recycled-outage")) {
   player_handles[1]+=0x10000;units[1].unit.player_index=player_handles[1];advance(1);
  } else if(!strcmp(case_name,"refund-map-exit")||!strcmp(case_name,"refund-map-outage")) {
   extraction_reset();advance(1);
  } else if(!strcmp(case_name,"refund-switch")) {
   remote_account[0]++;advance(31);
   CHECK(!run(1)->gear.opened&&run(1)->phase==_extraction_hub&&!run(1)->report.ready,
         "replacement account inherited cancellation");
   remote_account[0]--;
  } else if(!strcmp(case_name,"refund-retry")) {
   advance(30);
  } else return 2;
  fail_write=FALSE;touch(2,1);
  CHECK(run(1)->gear.record.count==2&&!run(1)->gear.record.reserved_count&&
   run(1)->gear.record.grenades[0]==1,"ungranted reservation became departure loss or lost grenades");
  CHECK(run(1)->gear.record.outcome==_gear_escaped&&!memcmp(settled,run(1)->gear.record.settled_run,sizeof(settled)),
   "cancelled deployment overwrote the prior escape receipt");
  for(index=0;index<2;index++) CHECK(gear_has(run(1)->gear.record.items,2,ids[index]),"refund changed owned item identity");
  touch(0,1);
  CHECK(run(1)->phase==_extraction_deployed&&run(1)->gear.record.reserved_count==2,
   "refunded owner could not redeploy");
  escape(1);
  CHECK(run(1)->gear.record.count==2&&!run(1)->gear.record.reserved_count,
   "redeployed refund did not settle exactly once");
  extraction_reset();return 0;
 }
 if(!strcmp(case_name,"reservation-published")) {
  byte ids[2][GEAR_ID_BYTES];short i;
  touch(0,1);pickup(1,1);pickup(1,2);escape(1);
  for(i=0;i<2;i++)memcpy(ids[i],run(1)->gear.record.items[i].id,GEAR_ID_BYTES);
  before=weapon_count;publish_failure=TRUE;touch(0,1);
  CHECK(run(1)->phase==_extraction_returned&&run(1)->gear.pending&&run(1)->gear.record.phase==_gear_reserved&&weapon_count==before,
   "unflushed preparation granted native equipment");
  players[1].quit_out_of_game=TRUE;advance(1);CHECK(!run(1)->gear.opened,"unissued preparation retained owner lock");
  publish_failure=FALSE;players[1].quit_out_of_game=FALSE;advance(1);touch(2,1);
  CHECK(run(1)->gear.record.count==2&&!run(1)->gear.record.reserved_count,"unissued published preparation lost owned equipment");
  for(i=0;i<2;i++)CHECK(!memcmp(ids[i],run(1)->gear.record.items[i].id,GEAR_ID_BYTES),"unissued preparation changed saved identity");
  extraction_reset();return 0;
 }
 if(!strcmp(case_name,"confirmation-outage")||!strcmp(case_name,"confirmation-published")) {
  byte ids[2][GEAR_ID_BYTES];short i;
  touch(0,1);pickup(1,1);pickup(1,2);escape(1);
  for(i=0;i<2;i++)memcpy(ids[i],run(1)->gear.record.items[i].id,GEAR_ID_BYTES);
  units[1].unit.grenade_counts[0]=1;before=weapon_count;
  if(!strcmp(case_name,"confirmation-outage"))fail_confirm=TRUE;else publish_confirm=TRUE;
  touch(0,1);
  if(fail_confirm) {
   CHECK(run(1)->phase==_extraction_cancelling&&run(1)->gear.record.phase==_gear_reserved,
    "unpublished native confirmation became an issued deployment");
   CHECK(units[1].unit.grenade_counts[0]==1,"confirmation rollback lost or duplicated preexisting grenades");
   for(i=before;i<weapon_count;i++)CHECK(weapons[i].handle==NONE,"unissued confirmation left usable recovered equipment");
   players[1].quit_out_of_game=TRUE;advance(1);CHECK(!run(1)->gear.opened,"outage disconnect retained owner lock");
   fail_confirm=fail_write=FALSE;players[1].quit_out_of_game=FALSE;advance(1);touch(2,1);
   CHECK(run(1)->gear.record.count==2&&!run(1)->gear.record.reserved_count,
    "unissued confirmation lost saved equipment after reconnect");
   touch(0,1);
  } else {
   CHECK(run(1)->phase==_extraction_deployed&&run(1)->gear.pending&&run(1)->gear.record.phase==_gear_deployed,
    "published confirmation revoked the issued loadout");
   for(i=before;i<weapon_count;i++)CHECK(weapons[i].handle!=NONE&&weapons[i].datum.object.parent_object_index==unit_handles[1],
    "published native deployment lost its owned equipment");
   units[1].object.position.x=20.f;touch(1,1);advance(TICKS_PER_SECOND);
   CHECK(run(1)->phase==_extraction_deployed&&run(1)->gear.pending,
    "a run with unflushed confirmation became ready to extract");
   publish_confirm=publish_failure=FALSE;
   before=weapon_count;
   advance(TICKS_PER_SECOND);
   CHECK(!run(1)->gear.pending&&weapon_count==before,
    "storage recovery left the run locked or issued gear again");
  }
  CHECK(run(1)->phase==_extraction_deployed,"confirmed retry failed to deploy");escape(1);
  CHECK(run(1)->gear.record.count==2&&run(1)->gear.record.grenades[0]==2,
   "confirmed recovery duplicated or lost weapons/grenades");
  for(i=0;i<2;i++)CHECK(!memcmp(ids[i],run(1)->gear.record.items[i].id,GEAR_ID_BYTES),"native confirmation changed recovered item identity");
  extraction_reset();return 0;
 }
 if(!strcmp(case_name,"shared-cache")||!strcmp(case_name,"shared-cache-reject")||!strcmp(case_name,"shared-cache-discard")) {
  struct game_modes_inventory chosen,stale;
  byte original[GEAR_ID_BYTES];unsigned long generation;
  touch(0,0);pickup(0,1);pickup(0,2);escape(0);
  CHECK(gear_loadout(&run(0)->gear,&stale,TRUE)&&stale.weapon_count==2,"source loadout missing");
  memcpy(original,run(0)->gear.record.items[1].id,sizeof(original));
  extraction_reset();map="survival@ce";checksum++;advance(1);touch(2,0);
  CHECK(gear_loadout(&run(0)->gear,&chosen,TRUE)&&!chosen.weapon_count&&run(0)->gear.record.count==2,
   "default cache isolation changed");
  CHECK(!game_modes_inventory_loadout_valid(&stale),"stale snapshot bypassed native cache admission");
  shared_cache=TRUE;
  if(!strcmp(case_name,"shared-cache-reject")) {
   generation=run(0)->gear.record.generation;missing_tag=1;touch(2,0);
   CHECK(gear_loadout(&run(0)->gear,&chosen,TRUE)&&chosen.weapon_count==1&&
    !strcmp(chosen.weapons[0].tag_path,tag_get_name(2)),"missing native tag was granted or hid compatible gear");
   missing_tag=NONE;weapon_tag.weapon.flags=FLAG(_weapon_must_be_readied_bit);
   CHECK(gear_loadout(&run(0)->gear,&chosen,TRUE)&&!chosen.weapon_count,"target objective definition became personal loot");
   weapon_tag.weapon.flags=0;weapon_tag.weapon.magazines.count=0;
   CHECK(gear_loadout(&run(0)->gear,&chosen,TRUE)&&!chosen.weapon_count,"absent magazines discarded stored ammunition");
   weapon_tag.weapon.magazines.count=1;magazine.rounds_loaded_maximum=6;
   CHECK(gear_loadout(&run(0)->gear,&chosen,TRUE)&&!chosen.weapon_count,"target magazine silently clipped recovered rounds");
   magazine.rounds_loaded_maximum=20;magazine.rounds_total_maximum=62;
   CHECK(gear_loadout(&run(0)->gear,&chosen,TRUE)&&!chosen.weapon_count,"target reserve silently clipped recovered ammunition");
   CHECK(run(0)->gear.record.count==2&&run(0)->gear.record.generation==generation&&
    run(0)->gear.record.items[0].equipment.rounds_loaded[0]==7,
    "incompatible native definitions changed the owned stash");
  } else {
   touch(2,0);
   CHECK(gear_loadout(&run(0)->gear,&chosen,TRUE)&&chosen.weapon_count==2&&chosen.map_checksum==checksum&&
    !strcmp(chosen.map_name,map)&&!strcmp(chosen.weapons[0].tag_path,tag_get_name(2))&&
    !strcmp(run(0)->gear.record.items[0].map_name,"candidate@ce"),"shared terminal lost target admission or origin provenance");
   if(!strcmp(case_name,"shared-cache-discard")) {
    units[0].unit.control_flags=FLAG(_unit_control_crouch_modifier_bit);touch(2,0);advance(30);touch(2,0);
    CHECK(run(0)->gear.record.count==1&&!gear_has(run(0)->gear.record.items,run(0)->gear.record.count,original),
     "confirmed foreign-cache discard failed or removed another weapon");
   } else {
    touch(0,0);a=units[0].unit.weapon_object_indices[0];
    CHECK(run(0)->phase==_extraction_deployed&&run(0)->gear.record.reserved_count==2&&
     !run(0)->gear.record.count&&weapon_get(a)->definition_index==2&&weapon_get(a)->weapon.magazines[0].rounds_loaded==7,
     "shared deployment changed selection, quantities or reservation");
    weapon_get(a)->weapon.magazines[0].rounds_loaded=3;weapon_get(a)->weapon.age=.5f;escape(0);
    CHECK(run(0)->gear.record.count==2&&!memcmp(original,run(0)->gear.record.items[0].id,sizeof(original))&&
     !strcmp(run(0)->gear.record.items[0].map_name,map)&&run(0)->gear.record.items[0].map_checksum==checksum,
     "target recovery duplicated identity or retained the old cache provenance");
    extraction_reset();map="zombies@ce";checksum++;enabled=FALSE;director=TRUE;
    firefight.enabled=firefight.gear=TRUE;firefight.phase=1;advance(1);
    a=units[0].unit.weapon_object_indices[0];
    CHECK(run(0)->phase==_extraction_deployed&&weapon_get(a)->definition_index==2&&
     weapon_get(a)->weapon.magazines[0].rounds_loaded==3&&weapon_get(a)->weapon.age==.5f&&
     !memcmp(original,run(0)->gear.record.reserved[0].id,sizeof(original)),"different-cache Survival lost recovered gear or identity");
    firefight.phase=4;firefight.victory=TRUE;advance(1);
    CHECK(run(0)->phase==_extraction_returned&&run(0)->gear.record.count==2&&!weapon_try_and_get(a),
     "shared Survival victory did not consume and bank gear exactly once");
   }
  }
  extraction_reset();return 0;
 }
 if(!strcmp(case_name,"native-controls")) {
  device_groups[3].actual_value=0.f;touch(0,0);
  CHECK(run(0)->phase==_extraction_hub&&!file_count&&!control_updates[0],"unpowered deployment changed gear or signaled scripts");
  device_groups[3].actual_value=1.f;fail_write=TRUE;touch(0,0);
  CHECK(run(0)->phase==_extraction_hub&&!control_updates[0],"failed reservation signaled authored deployment");
  fail_write=FALSE;touch(0,0);
  CHECK(run(0)->phase==_extraction_deployed&&control_updates[0]==1&&device_groups[0].actual_value==1.f&&control_effects[0]==1,"accepted deployment did not reach native state/effects");
  {
   int before_notice=local_notices;
   unsigned long generation=run(0)->gear.record.generation;
   touch(0,0);
   CHECK(control_updates[0]==1&&run(0)->gear.record.generation==generation,"duplicate deployment changed authored state or gear");
   CHECK(local_notices==before_notice+1&&strstr(local_notice_history[before_notice%4],"DEPLOYMENT ACTIVE")&&
         strstr(local_notice_history[before_notice%4],extraction_field_objective(run(0))),
    "duplicate deployment did not explain why the terminal was inactive");
  }
  device_groups[0].flags|=FLAG(_device_group_can_change_only_once_bit);touch(0,1);
  CHECK(run(1)->phase==_extraction_hub&&!run(1)->gear.opened&&control_updates[0]==1,"one-use mission lock reserved another player's gear");
  units[0].object.position.x=20.f;device_groups[4].actual_value=0.f;touch(1,0);
  CHECK(run(0)->phase==_extraction_deployed&&!control_updates[1],"unpowered extraction activated");
  device_groups[4].actual_value=1.f;controls[1].device.flags=FLAG(_device_not_usable_bit);touch(1,0);
  CHECK(run(0)->phase==_extraction_deployed&&!control_updates[1],"locked mission control activated");
  controls[1].device.flags=0;touch(1,0);touch(1,0);
  CHECK(run(0)->phase==_extraction_activating&&control_updates[1]==1&&control_effects[1]==1,"accepted activation did not signal exactly once");
  advance(300);units[0].object.position.x=0.f;advance(1);
  CHECK(run(0)->phase==_extraction_returned,"native signal handoff broke durable return");
  controls[2].object.name_index=NONE;touch(2,0);CHECK(control_updates[2]==1,"ordinary native control was intercepted");
  return 0;
 }
 if(!strncmp(case_name,"medical-",8)) {
  enabled=FALSE; medical_setting=TRUE; extraction_reset(); advance(1);
  if(!strcmp(case_name,"medical-checkpoint")) {
   long spent[NUMBEROF(medical_players)],roster[NUMBEROF(medical_players)];
   memset(roster,NONE,sizeof(roster));roster[0]=player_handles[0];roster[1]=player_handles[1];
   CHECK(extraction_medical_checkpoint(spent,NUMBEROF(spent)),"healthy checkpoint refused");
   units[1].object.body_vitality=-.1f;
   CHECK(extraction_medical_lethal(unit_handles[1]),"first down failed");
   extraction_restored();units[1].object.body_vitality=1.f;
   extraction_medical_resume(roster,spent,NUMBEROF(spent));advance(1);
   units[1].object.body_vitality=-.1f;
   CHECK(extraction_medical_lethal(unit_handles[1]),"discarded timeline spent checkpoint rescue");
   advance(60);treat(150,FALSE);
   CHECK(units[1].object.body_vitality==.25f,"cannot revive after checkpoint");
   CHECK(extraction_medical_checkpoint(spent,NUMBEROF(spent)),"treated checkpoint refused");
   extraction_restored();extraction_medical_resume(roster,spent,NUMBEROF(spent));advance(1);
   units[1].object.body_vitality=-.1f;
   CHECK(extraction_medical_host()&&!extraction_medical_lethal(unit_handles[1]),"spent rescue duplicated");
   return 0;
  }
  if(!strncmp(case_name,"medical-target-",15)) {
   struct player_action action;
   active_players=4;
   for(i=2;i<active_players;i++) {
    players[i]=players[1];players[i].unit_index=unit_handles[i];
    units[i]=units[1];units[i].unit.player_index=player_handles[i];
   }
   units[1].object.bounding_sphere_center.x=1.f;
   units[2].object.bounding_sphere_center.x=.4f;
   units[1].object.body_vitality=units[2].object.body_vitality=-.1f;
   CHECK(extraction_medical_lethal(unit_handles[1])&&extraction_medical_lethal(unit_handles[2]),"crowded medical setup failed");
   advance(60);
   if(!strcmp(case_name,"medical-target-continue")||!strcmp(case_name,"medical-target-interrupt")) {
    units[1].object.bounding_sphere_center.x=5.f;treat(30,FALSE);
    CHECK(medical_players[2].progress==30,"initial treatment failed");
    units[1].object.bounding_sphere_center.x=.2f;
    if(!strcmp(case_name,"medical-target-interrupt"))extraction_medical_damaged(unit_handles[2]);
    treat(1,FALSE);
    if(!strcmp(case_name,"medical-target-continue"))
     CHECK(medical_players[2].progress==31&&!medical_players[1].progress,"lower-slot casualty diverted active treatment");
    else CHECK(medical_players[1].progress==1&&!medical_players[2].progress,"damaged casualty retained treatment instead of allowing another ally's rescue");
   } else {
    if(!strcmp(case_name,"medical-target-busy")) {
     units[1].object.bounding_sphere_center.x=.1f;
     medical_players[1].healer=player_handles[3];medical_players[1].healer_unit=unit_handles[3];
     medical_players[1].last_control=tick;medical_players[1].progress=30;
    }
    treat(1,FALSE);
    CHECK(medical_players[2].progress==1&&!medical_players[1].progress,"player-slot order overrode the nearest available casualty");
    memset(&action,0,sizeof(action));action.control_flags=FLAG(_unit_control_swap_weapons_bit);
    extraction_medical_control(player_handles[0],&action);
    CHECK(medical_players[2].progress==1,"duplicate native control advanced treatment twice in one tick");
    CHECK(!action.control_flags,"duplicate treatment input leaked a weapon swap");
    tick++;
    players[3].unit_index=unit_handles[0];
    action.control_flags=FLAG(_unit_control_swap_weapons_bit);
    extraction_medical_control(player_handles[3],&action);
    CHECK(!medical_players[1].progress,"stale healer started treatment with someone else's body");
    players[3].unit_index=unit_handles[3];
    medical_players[2].progress=149;
    action.control_flags=FLAG(_unit_control_swap_weapons_bit);
    extraction_medical_control(player_handles[0],&action);
    CHECK(medical_players[2].progress==150,"final tick not queued");
    players[3].unit_index=unit_handles[0];units[0].unit.player_index=player_handles[3];
    extraction_update();
    CHECK(!medical_players[2].progress && medical_players[2].downed,"reassigned healer completed prior owner's rescue");
   }
  } else if(!strcmp(case_name,"medical-pending-lethal")) {
   short flags[]={_object_die_act_of_god_bit,_object_die_act_of_god_silent_bit,_object_die_act_of_god_no_statistics_bit};
   short i;units[1].object.body_vitality=-.1f;
   for(i=0;i<3;i++) {
    units[1].object.damage_flags=FLAG(flags[i]);
    CHECK(!extraction_medical_lethal(unit_handles[1])&&!medical_players[1].used&&units[1].object.body_vitality==-.1f,
     "native forced death became a living medical casualty");
   }
   units[1].object.damage_flags=0;
   CHECK(extraction_medical_lethal(unit_handles[1]),"refused forced death consumed a legitimate incapacitation");
  } else if(!strcmp(case_name,"medical-guidance-client")) {
   client=TRUE;medical_enabled=FALSE;units[0].object.body_vitality=units[1].object.body_vitality=0.f;
   CHECK(!medical_markers(0),"client invented an unreceived casualty marker");
   extraction_medical_network_state(unit_handles[1],TRUE,epoch,(unsigned short)tick);
   CHECK(medical_markers(0)==1,"negotiated host casualty did not reach a living zero-quantized-health client");
   units[0].object.body_vitality=-.1f;CHECK(!medical_markers(0),"negative-health viewer received guidance");
   units[0].object.body_vitality=NAN;CHECK(!medical_markers(0),"invalid-health viewer received guidance");units[0].object.body_vitality=0.f;
   epoch++;CHECK(!medical_markers(0),"old native epoch leaked a casualty marker");
   tick++;extraction_medical_network_state(unit_handles[1],TRUE,epoch,(unsigned short)tick);
   CHECK(medical_markers(0)==1,"current epoch failed to restore received guidance");
   tick++;extraction_medical_network_state(unit_handles[1],FALSE,epoch,(unsigned short)tick);
   CHECK(!medical_markers(0),"received recovery retained a medical marker");
  } else if(!strcmp(case_name,"medical-guidance-budget")) {
   short i;active_players=8;
   for(i=1;i<active_players;i++) {
    players[i].unit_index=unit_handles[i];players[i].local_player_index=NONE;
    units[i].unit.player_index=player_handles[i];units[i].object.parent_object_index=NONE;
    units[i].object.bounding_sphere_center.x=8.f-i;units[i].object.body_vitality=-.1f;
    CHECK(extraction_medical_lethal(unit_handles[i]),"crowded casualty setup failed");
   }
   CHECK(medical_markers(0)==4&&medical_traces==4,"nearest medical draw/trace bound lost");
   for(i=0;i<4;i++)CHECK(drawn_units[i]==unit_handles[7-i],"medical markers did not prioritize nearest casualties");
   players[7].quit_out_of_game=TRUE;CHECK(medical_markers(0)==4&&drawn_units[0]==unit_handles[6],"departed casualty retained guidance");
  } else if(!strcmp(case_name,"medical-authority")) {
   units[1].object.body_vitality=-.1f; medical_support=FALSE;
   CHECK(!extraction_medical_lethal(unit_handles[1]),"unsupported peer admitted medical gameplay");
   medical_support=TRUE; medical_object_sync=FALSE;
   CHECK(!extraction_medical_lethal(unit_handles[1]),"peer without object sync admitted medical gameplay");
   medical_object_sync=TRUE; client=TRUE;
   CHECK(!extraction_medical_lethal(unit_handles[1]),"client granted itself incapacitation");
  } else if(!strcmp(case_name,"medical-replica")) {
   struct player_action action;
   client=TRUE; units[1].object.body_vitality=0.f;
   extraction_medical_network_state(unit_handles[1],TRUE,epoch,(unsigned short)tick);
   CHECK(extraction_medical_incapacitated(unit_handles[1]),"host medical state not applied");
   memset(&action,0,sizeof(action)); action.primary_trigger=1.f; action.throttle.i=1.f;
   extraction_medical_control(player_handles[1],&action);
   CHECK(!action.primary_trigger && !action.throttle.i && action.control_flags==FLAG(_unit_control_crouch_modifier_bit),"downed client moved/fired");
   extraction_medical_network_state(unit_handles[1],FALSE,epoch,(unsigned short)(tick-1));
   extraction_medical_network_state(unit_handles[1],FALSE,epoch+1,(unsigned short)(tick+1));
   CHECK(extraction_medical_incapacitated(unit_handles[1]),"stale/wrong-epoch state overrode host");
   tick++; extraction_medical_network_state(unit_handles[1],FALSE,epoch,(unsigned short)tick);
   CHECK(!extraction_medical_incapacitated(unit_handles[1]),"new stable state retained input lock");
   extraction_medical_network_state(unit_handles[1]+0x10000,TRUE,epoch,(unsigned short)(tick+1));
   CHECK(!extraction_medical_incapacitated(unit_handles[1]),"recycled object salt controlled player");
  } else {
   units[1].object.body_vitality=-.1f;
   CHECK(extraction_medical_lethal(unit_handles[1]) && !units[1].object.damage_flags && !units[1].object.body_vitality,
    "critical live Spartan died or did not stabilize");
   CHECK(!native_kills,"incapacitation charged a native death");
   advance(60);
   if(!strcmp(case_name,"medical-guidance")) {
    CHECK(medical_markers(0)==1&&drawn_units[0]==unit_handles[1]&&drawn_styles[0]==1&&drawn_screens[0]==0,
     "living ally did not use the native blue target marker");
    CHECK(fabsf(drawn_positions[0].x-.1f)<.0001f&&fabsf(drawn_positions[0].z-.35f)<.0001f,
     "medical marker ignored render interpolation or casualty offset");
    wall=TRUE;CHECK(medical_markers(0)==1&&drawn_screens[0]==2,"occluded casualty bypassed native waypoint selection");wall=FALSE;
    CHECK(medical_markers(0)==1&&!file_count,"repeated local/eye draw modified the bank");
    units[1].object.owner_team_index=1;CHECK(!medical_markers(0),"enemy casualty position was revealed");units[1].object.owner_team_index=0;
    players[1].quit_out_of_game=TRUE;CHECK(!medical_markers(0),"quit casualty position was revealed");players[1].quit_out_of_game=FALSE;
    units[1].object.damage_flags=FLAG(_object_dead_bit);CHECK(!medical_markers(0),"dead corpse retained a revive marker");
    units[1].object.damage_flags=FLAG(_object_die_act_of_god_bit);CHECK(!medical_markers(0),"pending death retained a revive marker");units[1].object.damage_flags=0;
    units[0].unit.player_index=player_handles[1];CHECK(!medical_markers(0),"stale viewer body ownership revealed medical guidance");units[0].unit.player_index=player_handles[0];
    players[0].local_player_index=NONE;CHECK(!medical_markers(0),"unowned local view revealed guidance");players[0].local_player_index=0;
    CHECK(!medical_markers(NONE)&&!medical_markers(MAXIMUM_NUMBER_OF_LOCAL_PLAYERS),"invalid local view drew medical guidance");
    players[1].local_player_index=1;CHECK(!medical_markers(1),"incapacitated local player drew aid targets");players[1].local_player_index=NONE;
    unit_handles[1]+=0x10000;players[1].unit_index=unit_handles[1];CHECK(!medical_markers(0),"recycled body inherited a medical marker");unit_handles[1]-=0x10000;players[1].unit_index=unit_handles[1];
    units[1].object.body_vitality=.25f;CHECK(!medical_markers(0),"recovered native body retained its revive marker");
   } else if(!strcmp(case_name,"medical-guidance-styles")) {
    medical_arrows[1].name[0]=0;CHECK(medical_markers(0)==1&&drawn_styles[0]==0,"custom HUD lost native default marker fallback");
    medical_arrows[0].name[0]=0;CHECK(!medical_markers(0),"missing native marker art produced an invalid draw");
    strcpy(medical_arrows[1].name,"target_blue");medical_hud.waypoint.arrow_bitmap.index=NONE;
    CHECK(!medical_markers(0),"missing native waypoint bitmap produced an invalid draw");
   } else if(!strcmp(case_name,"medical-guidance-countdown")) {
    int notices=remote_notices;
    advance((short)(medical_players[1].deadline-tick-25*TICKS_PER_SECOND-1));
    CHECK(remote_notices==notices,"bleedout guidance spammed every tick");advance(1);
    CHECK(remote_notices==notices+1&&strstr(last_remote_notice,"25 seconds"),"host bleedout deadline did not reach the casualty");
    extraction_update();CHECK(remote_notices==notices+1,"same-tick medical update repeated the countdown");
    advance(20*TICKS_PER_SECOND);
    CHECK(remote_notices==notices+5&&strstr(last_remote_notice,"5 seconds"),"bounded five-second bleedout reminders lost urgency");
    advance(TICKS_PER_SECOND);
    CHECK(remote_notices==notices+6&&strstr(last_remote_notice,"4 seconds"),"final bleedout seconds did not update");
    units[1].object.body_vitality=.25f;advance(150);
    CHECK(remote_notices==notices+6&&!medical_markers(0),"recovery retained countdown or marker");
   } else if(!strcmp(case_name,"medical-pending-final")) {
    short flags[]={_object_die_act_of_god_bit,_object_die_act_of_god_silent_bit,_object_die_act_of_god_no_statistics_bit};
    short i,pending;
    for(pending=0;pending<2;pending++)for(i=0;i<3;i++) {
     struct player_action action;long now=tick;
     medical_players[1].progress=149;medical_players[1].healer=player_handles[0];
     medical_players[1].healer_unit=unit_handles[0];medical_players[1].last_control=now;
     memset(&action,0,sizeof(action));action.control_flags=FLAG(_unit_control_swap_weapons_bit);tick++;
     extraction_medical_control(player_handles[0],&action);
     CHECK(medical_players[1].progress==150,"final treatment tick was not queued before death");
     units[pending].object.damage_flags=FLAG(flags[i]);extraction_update();
     CHECK(units[1].object.body_vitality==0.f&&!medical_players[1].progress,"native death on final tick completed revival");
     units[pending].object.damage_flags=0;
    }
    treat(150,FALSE);CHECK(units[1].object.body_vitality==.25f,"interrupted native death prevented legitimate retry");
   } else if(!strcmp(case_name,"medical-pending-target")||!strcmp(case_name,"medical-pending-healer")) {
    short flags[]={_object_die_act_of_god_bit,_object_die_act_of_god_silent_bit,_object_die_act_of_god_no_statistics_bit};
    short i;long pending=!strcmp(case_name,"medical-pending-target") ? 1 : 0;
    for(i=0;i<3;i++) {
     units[pending].object.damage_flags=FLAG(flags[i]);
     CHECK(!medical_markers(0),"pending native death retained medical guidance");
     treat(150,FALSE);
     CHECK(units[1].object.body_vitality==0.f&&!medical_players[1].progress,"pending native death participated in successful revival");
     units[pending].object.damage_flags=0;
    }
    treat(150,FALSE);CHECK(units[1].object.body_vitality==.25f,"cleared native request prevented later legitimate revival");
   } else if(!strcmp(case_name,"medical-revive")) {
    struct player_action press;
    tick++; memset(&press,0,sizeof(press)); press.control_flags=FLAG(_unit_control_action_bit);
    extraction_medical_control(player_handles[0],&press); extraction_update();
    CHECK(!medical_players[1].progress && !press.control_flags,"a one-tick Action press began held treatment");
    treat(150,FALSE);
    CHECK(!extraction_medical_incapacitated(unit_handles[1]) && units[1].object.body_vitality==.25f && !native_kills,"held biofoam did not revive living body");
    units[1].object.body_vitality=-.1f;
    CHECK(!extraction_medical_lethal(unit_handles[1]),"same body received unlimited free downs");
   } else if(!strcmp(case_name,"medical-interrupt")) {
    treat(150,TRUE);
    CHECK(extraction_medical_incapacitated(unit_handles[1]) && !medical_players[1].progress,"last-tick combat failed to interrupt");
    advance(60); treat(60,FALSE); wall=TRUE; treat(1,FALSE);
    CHECK(!medical_players[1].progress,"biofoam passed through a wall");
    wall=FALSE; units[1].object.bounding_sphere_center.x=3.f; treat(1,FALSE);
    CHECK(!medical_players[1].progress,"out-of-range ally revived");
    units[1].object.bounding_sphere_center.x=0.f; units[1].object.owner_team_index=1; treat(1,FALSE);
    CHECK(!medical_players[1].progress,"hostile body received ally treatment");
    units[1].object.owner_team_index=0; treat(150,FALSE);
    CHECK(units[1].object.body_vitality==.25f,"valid treatment did not recover after interruption");
   } else if(!strcmp(case_name,"medical-bleed")) {
    advance(841); CHECK(native_kills && (units[1].object.damage_flags&FLAG(_object_die_act_of_god_bit)),"bleedout did not request actual native death");
    treat(150,FALSE); CHECK(!units[1].object.body_vitality,"pending native death was medically resurrected");
    CHECK(native_kills==1,"bleedout repeated a pending death");
    units[1].object.damage_flags |= FLAG(_object_dead_bit); treat(150,FALSE);
    CHECK(!units[1].object.body_vitality,"dead Spartan was medically revived");
   } else if(!strcmp(case_name,"medical-restore")) {
    units[1].unit.player_index=player_handles[0];advance(1);
    CHECK(!native_kills && !medical_players[1].downed,"prior owner's rescue state killed a reassigned biped");
    units[1].unit.player_index=player_handles[1];
    extraction_restored();
    units[0].object.body_vitality=-.1f;
    units[0].unit.player_index=NONE;
    advance(2);
    CHECK(native_kills==1 && !extraction_unit_pending_death(&units[0]) && extraction_unit_pending_death(&units[1]),"restore killed a foreign body or repeated pending death");
    CHECK(native_kills && !extraction_medical_host()&&!medical_markers(0),"saved critical body bypassed operation failure/quarantine or retained guidance");
   } else if(!strcmp(case_name,"medical-gear")) {
    /* Downed remains alive and owns the same native items until actual death. */
    units[1].object.body_vitality=1.f; medical_setting=FALSE; extraction_reset(); enabled=TRUE; advance(1); touch(0,1); a=pickup(1,2);
    medical_enabled=TRUE; units[1].object.body_vitality=-.1f; CHECK(extraction_medical_lethal(unit_handles[1]),"geared player did not incapacitate");
    advance(1); CHECK(run(1)->phase==_extraction_deployed && weapon_get(a)->object.parent_object_index==unit_handles[1],"downing lost owned gear");
    units[1].object.damage_flags |= FLAG(_object_dead_bit); advance(1);
    CHECK(run(1)->phase==_extraction_lost && !run(1)->gear.record.reserved_count,"actual death retained reservation");
   } else return 2;
  }
 } else if(!strncmp(case_name,"evac-",5)) {
  extraction_reset();enabled=FALSE;director=TRUE;
  firefight.enabled=firefight.gear=TRUE;firefight.phase=1;firefight.wave_limit=0;
  if(!strcmp(case_name,"evac-binding")) {
   names[1].name[0]=0;advance(1);
   CHECK(!extraction.admitted&&!file_count&&!run(0)->gear.opened,"endless missing activation reserved personal gear");
   strcpy(names[1].name,"extraction_activate");starts[1].position.x=20.f;extraction_reset();advance(1);
   CHECK(!extraction.admitted&&!file_count,"endless field spawn admitted as a safe return hub");
   starts[1].position.x=0.f;control_tag.control.triggers_when=1;extraction_reset();advance(1);
   CHECK(!extraction.admitted&&!file_count,"endless non-player control admitted");
   control_tag.control.triggers_when=0;extraction_reset();advance(1);
   CHECK(extraction.admitted&&extraction.evacuation&&run(0)->phase==_extraction_deployed,"valid endless native recovery refused");
  } else {
   advance(1);
   CHECK(extraction.survival&&extraction.evacuation&&!extraction_owns_map()&&
    run(0)->phase==_extraction_deployed&&run(1)->phase==_extraction_deployed,"Survival recovery bindings or director ownership failed");
   a=pickup(0,1);pickup(1,2);
   if(!strcmp(case_name,"evac-finite-win")||!strcmp(case_name,"evac-finite-loss")) {
    firefight.wave_limit=3;units[0].object.position.x=20.f;touch(1,0);
    CHECK(run(0)->phase==_extraction_activating,"native evacuation activation failed");
    firefight.phase=4;firefight.victory=!strcmp(case_name,"evac-finite-win");advance(1);
    if(firefight.victory) CHECK(run(0)->phase==_extraction_returned&&!weapon_try_and_get(a)&&
     run(0)->gear.record.count==1&&!extraction_survival_settlement_pending(),"finite victory during activation lost or stranded loot");
    else CHECK(run(0)->phase==_extraction_lost&&weapon_try_and_get(a)&&
     !run(0)->gear.record.count,"defeat during activation banked loot");
   } else if(!strcmp(case_name,"evac-no-survivors")) {
    units[0].object.damage_flags=units[1].object.damage_flags=1;advance(1);
    CHECK(!extraction_survival_evacuation_ready()&&!firefight.victory&&
     !run(0)->gear.record.count&&!run(1)->gear.record.count,"zero living evacuees won or banked loot");
   } else {
    escape(0);
    CHECK(!weapon_try_and_get(a)&&run(0)->gear.record.count==1&&!coop_enemies_firefight_outcome(),
     "individual evacuation failed or ended another player's active run");
    advance(1);CHECK(run(0)->phase==_extraction_returned,"escaped player automatically redeployed owned gear");
    if(!strcmp(case_name,"evac-loop")) {
     byte id[GEAR_ID_BYTES];memcpy(id,run(0)->gear.record.items[0].id,GEAR_ID_BYTES);
     touch(0,0);a=units[0].unit.weapon_object_indices[0];
     CHECK(run(0)->phase==_extraction_deployed&&!run(0)->gear.record.count&&weapon_try_and_get(a),"escaped owner could not rejoin through hub deployment");
     escape(0);CHECK(run(0)->gear.record.count==1&&!memcmp(id,run(0)->gear.record.items[0].id,GEAR_ID_BYTES),"redeployment duplicated or changed recovered item identity");
     escape(1);
    } else if(!strcmp(case_name,"evac-pending")) {
     units[1].object.position.x=20.f;touch(1,1);advance(300);units[1].object.position.x=0.f;
     fail_write=TRUE;advance(1);
     CHECK(run(1)->phase==_extraction_ready&&!firefight.victory,"failed recovery write ended encounter");
     fail_write=FALSE;publish_failure=TRUE;advance(30);
     CHECK(run(1)->phase==_extraction_settling&&!firefight.victory,"uncertain banking ended encounter early");
     publish_failure=FALSE;advance(30);
     CHECK(run(1)->gear.record.count==1,"banking retry lost or duplicated escaped loot");
    } else if(!strcmp(case_name,"evac-proof")||!strcmp(case_name,"evac-account")||!strcmp(case_name,"evac-body")) {
     units[0].object.position.x=20.f;escape(1);units[0].object.position.x=0.f;
     if(!strcmp(case_name,"evac-proof"))verified=FALSE;
     else if(!strcmp(case_name,"evac-account"))remote_account[0]++;
     else {unit_handles[1]+=0x10000;players[1].unit_index=unit_handles[1];}
     firefight_try_evacuation(tick);
     CHECK(!firefight.victory&&!extraction_survival_evacuation_ready(),"stale survivor receipt won evacuation");
     if(!strcmp(case_name,"evac-proof"))verified=TRUE;
     else if(!strcmp(case_name,"evac-account"))remote_account[0]--;
     else {unit_handles[1]-=0x10000;players[1].unit_index=unit_handles[1];}
     advance(1);
    } else if(!strcmp(case_name,"evac-paid")||!strcmp(case_name,"evac-paid-quit")) {
     firefight.lives=1;units[1].object.damage_flags=FLAG(_object_dead_bit);
     coop_enemies_firefight_player_died(unit_handles[1]);
     CHECK(firefight_respawn_reserved(player_handles[1]),"last life was not reserved");
     players[1].unit_index=NONE;advance(1);
     CHECK(!firefight.victory,"evacuation cancelled a paid respawn");
     if(!strcmp(case_name,"evac-paid-quit")) { players[1].quit_out_of_game=TRUE;advance(1); }
     else {
      players[1].unit_index=unit_handles[1]+=0x10000;units[1].object.damage_flags=0;
      for(short j=0;j<4;j++)units[1].unit.weapon_object_indices[j]=NONE;
      coop_enemies_firefight_player_spawned(player_handles[1]);advance(1);
      CHECK(!firefight.victory&&run(1)->phase==_extraction_deployed,"paid survivor could not resume");
      escape(1);
     }
    } else if(!strcmp(case_name,"evac-presence")) {
     units[0].object.position.x=20.f;escape(1);
     CHECK(!firefight.victory&&!extraction_survival_evacuation_ready(),"evacuation ignored a living player's physical return");
     units[0].object.position.x=0.f;units[0].unit.player_index=NONE;
     CHECK(!extraction_survival_evacuation_ready(),"stale native ownership completed team evacuation");
     units[0].unit.player_index=player_handles[0];
     { short flags[]={_object_die_act_of_god_bit,_object_die_act_of_god_silent_bit,_object_die_act_of_god_no_statistics_bit};short i;
      for(i=0;i<3;i++) {
       units[0].object.damage_flags=FLAG(flags[i]);
       CHECK(!extraction_survival_evacuation_ready(),"pending native death completed the team's evacuation");
      }
      units[0].object.damage_flags=0;
     }
     advance(1);
    } else return 2;
    CHECK(firefight.phase==4&&firefight.victory&&coop_enemies_firefight_outcome()==1&&
     firefight.deadline==tick+5*TICKS_PER_SECOND,"all recovered living players did not reach the existing result/lobby path");
    touch(0,0);CHECK(run(0)->phase==_extraction_returned&&run(0)->gear.record.count==1,"result-screen deployment reserved gear before lobby return");
   }
  }
 } else if(!strncmp(case_name,"survival-",9)) {
  extraction_reset(); enabled=FALSE; director=TRUE;
  firefight.enabled=firefight.gear=TRUE; firefight.phase=1; advance(1);
  CHECK(extraction.survival && !extraction_owns_map(),"gear policy stole Firefight map/lives ownership");
  CHECK(run(0)->phase==_extraction_deployed && run(1)->phase==_extraction_deployed,"Survival gear not reserved at live spawn");
  a=pickup(0,1); pickup(1,2);
  if(!strcmp(case_name,"survival-full-bank")||!strcmp(case_name,"survival-full-grenades")){
   boolean explosives=!strcmp(case_name,"survival-full-grenades");
   short capacity=explosives?1:GEAR_CAPACITY;
   struct gear_record filled;
   firefight.phase=4;firefight.victory=TRUE;advance(1);
   filled=run(0)->gear.record;
   CHECK(filled.count==1,"missing initial Survival stash");
   for(a=1;a<capacity;a++){
    filled.items[a]=filled.items[0];
    filled.items[a].id[0]^=(byte)a;
   }
   filled.count=capacity;
   if(explosives)filled.grenades[0]=SHORT_MAX;
   CHECK(gear_commit(&run(0)->gear,&filled),"full stash seed failed");
   extraction_reset();players[1].quit_out_of_game=TRUE;
   if(explosives)units[0].unit.grenade_counts[0]=1;
   before=weapon_count;firefight.phase=1;firefight.victory=FALSE;advance(2);
   CHECK(run(0)->blocked&&run(0)->gear.record.phase==_gear_idle&&
         run(0)->gear.record.count==capacity&&weapon_count==before,"unbankable Survival loadout issued");
   firefight.phase=4;firefight.victory=TRUE;firefight.deadline=tick;advance(1);finish_round(tick);
   CHECK(lobby_transitions==1&&run(0)->gear.record.count==capacity,"full bank trapped victory or lost gear");
   extraction_reset();return 0;
  }
  if(!strcmp(case_name,"survival-refund-win")||!strcmp(case_name,"survival-refund-loss")||
     !strcmp(case_name,"survival-refund-disconnect")||!strcmp(case_name,"survival-issued-disconnect")) {
   boolean issued=!strcmp(case_name,"survival-issued-disconnect");
   byte recovered[GEAR_ID_BYTES];
   firefight.phase=4;firefight.victory=TRUE;advance(1);
   CHECK(run(0)->gear.record.count==1,"missing initial recovered weapon");
   memcpy(recovered,run(0)->gear.record.items[0].id,sizeof(recovered));
   extraction_reset();players[1].quit_out_of_game=TRUE;
   firefight.phase=1;firefight.victory=FALSE;fail_confirm=!issued;advance(1);
   if(issued||!strcmp(case_name,"survival-refund-disconnect")){
    CHECK(run(0)->gear.record.phase==(issued?_gear_deployed:_gear_reserved),"wrong saved issue phase");
    fail_write=TRUE;firefight.phase=4;firefight.deadline=tick;
    players[0].quit_out_of_game=TRUE;advance(1);finish_round(tick);
    CHECK(!run(0)->gear.opened&&lobby_transitions==1,"disconnect kept lock or pinned lobby");
    unit_delete_all_weapons(players[0].unit_index);
    extraction_reset();players[0].quit_out_of_game=FALSE;
    fail_write=fail_confirm=FALSE;firefight.phase=1;advance(1);
    CHECK(run(0)->phase==_extraction_deployed&&!run(0)->gear.record.count&&
          run(0)->gear.record.reserved_count==(issued?0:1),"wrong reissue after disconnect");
    CHECK((units[0].unit.weapon_object_indices[0]==NONE)==issued&&
          units[0].unit.weapon_object_indices[1]==NONE,"fresh spawn lost or duplicated a grant");
    if(!issued) CHECK(!memcmp(run(0)->gear.record.reserved[0].id,recovered,sizeof(recovered))&&
          weapon_get(units[0].unit.weapon_object_indices[0])->weapon.magazines[0].rounds_loaded==7,
          "reconnected refund changed identity or ammunition");
    extraction_reset();return 0;
   }
   CHECK(run(0)->phase==_extraction_cancelling&&run(0)->gear.record.reserved_count==1,
         "failed issue did not retain its original refund");
   firefight.phase=4;firefight.victory=!strcmp(case_name,"survival-refund-win");firefight.deadline=tick;
   finish_round(tick);
   CHECK(!lobby_transitions&&firefight.phase==4,"director left before refund retry");
   advance(TICKS_PER_SECOND);finish_round(tick);
   CHECK(!lobby_transitions&&run(0)->phase==_extraction_cancelling,"failed retry released lobby");
   fail_write=fail_confirm=FALSE;advance(TICKS_PER_SECOND);finish_round(tick);finish_round(tick+1);
   CHECK(lobby_transitions==1&&firefight.phase==5&&run(0)->gear.record.count==1&&
         !run(0)->gear.record.reserved_count&&!memcmp(recovered,run(0)->gear.record.items[0].id,sizeof(recovered)),
         "director did not release once with the original weapon restored");
   extraction_reset();firefight.phase=1;firefight.victory=FALSE;advance(1);
   CHECK(run(0)->phase==_extraction_deployed&&run(0)->gear.record.reserved_count==1&&
         weapon_get(units[0].unit.weapon_object_indices[0])->weapon.magazines[0].rounds_loaded==7,
         "next match did not recover the refunded weapon and ammunition");
  } else if(!strcmp(case_name,"survival-win")) {
   /* Only an actual finite success admits a reward. No activation timer,
    * Extraction marker or world rewind is required for this milestone. */
   firefight.phase=4; firefight.victory=TRUE;
   CHECK(extraction_survival_settlement_pending(),"lobby passed unsettled winners"); advance(1);
   CHECK(!extraction_survival_settlement_pending() && run(0)->phase==_extraction_returned &&
    run(0)->gear.record.count==1 && run(1)->gear.record.count==1 && !weapon_try_and_get(a),"finite victory did not bank owned loot");
   advance(60); CHECK(run(0)->gear.record.count==1,"victory retry duplicated reward");
   extraction_reset(); firefight.victory=FALSE; firefight.phase=1; advance(1);
   CHECK(run(0)->gear.record.reserved_count==1 && weapon_get(units[0].unit.weapon_object_indices[0])->weapon.magazines[0].rounds_loaded==7,
    "next Survival session did not restore recovered gear");
   firefight.phase=4; firefight.victory=TRUE; advance(1);
   extraction_reset(); firefight.enabled=FALSE; enabled=TRUE; director=FALSE; advance(1); touch(0,0);
   CHECK(run(0)->gear.record.reserved_count==1 && !run(0)->gear.record.count &&
    weapon_get(units[0].unit.weapon_object_indices[0])->weapon.magazines[0].rounds_loaded==7,
    "same-cache Extraction did not reuse Survival's owned stash");
  } else if(!strcmp(case_name,"survival-loss-retry")||!strcmp(case_name,"survival-loss-disconnect")) {
   CHECK(!extraction_survival_settlement_pending(),"active waves blocked the lobby");
   firefight.phase=4;
   CHECK(extraction_survival_settlement_pending(),"director passed defeat before the inventory tick");
   fail_write=TRUE;
   advance(1);
   CHECK(run(0)->phase==_extraction_losing&&extraction_survival_settlement_pending(),
         "failed loss write released the lobby");
   if(!strcmp(case_name,"survival-loss-disconnect")){
    players[0].quit_out_of_game=players[1].quit_out_of_game=TRUE;
    CHECK(!extraction_survival_settlement_pending(),"departed players pinned the lobby");
   }
   fail_write=FALSE;
   advance(TICKS_PER_SECOND);
   CHECK(!extraction_survival_settlement_pending(),"loss retry never released the lobby");
   if(!players[0].quit_out_of_game){
    CHECK(run(0)->phase==_extraction_lost&&run(1)->phase==_extraction_lost&&
          !run(0)->gear.record.count&&!run(1)->gear.record.count&&weapon_try_and_get(a),
          "defeat retry banked loot or consumed the field weapon");
   }
  } else if(!strcmp(case_name,"survival-loss")) {
   firefight.phase=4; CHECK(coop_enemies_firefight_outcome()==-1,"abort phase treated as victory"); advance(1);
   CHECK(!extraction_survival_settlement_pending() && run(0)->phase==_extraction_lost &&
    !run(0)->gear.record.count && !run(0)->gear.record.reserved_count && weapon_try_and_get(a),"failed run awarded or erased native loot");
  } else if(!strcmp(case_name,"survival-retry")) {
   firefight.phase=4; firefight.victory=TRUE; fail_write=TRUE; advance(1);
   CHECK(extraction_survival_settlement_pending() && run(0)->phase==_extraction_ready && weapon_try_and_get(a),"failed escrow discarded winning loot");
   fail_write=FALSE; publish_failure=TRUE; advance(30);
   CHECK(extraction_survival_settlement_pending() && run(0)->phase==_extraction_settling && !weapon_try_and_get(a),"uncertain saved success was not consumed once");
   publish_failure=FALSE; advance(30);
   CHECK(!extraction_survival_settlement_pending() && run(0)->gear.record.count==1,"winner retry never released lobby");
  } else if(!strcmp(case_name,"survival-restore")) {
   extraction_restored(); advance(1); firefight.phase=4; firefight.victory=TRUE; advance(1);
   CHECK(extraction.suspended && !run(0)->gear.opened && !extraction_survival_settlement_pending(),"restored world minted Survival loot");
  } else if(!strcmp(case_name,"survival-rebind")||!strcmp(case_name,"survival-rebind-retry")) {
   boolean retry=!strcmp(case_name,"survival-rebind-retry");
   byte original[GEAR_ID_BYTES];
   memcpy(original,run(1)->owner,sizeof(original));
   remote_account[0]++;
   if(retry){
    fail_write=TRUE;advance(1);
    CHECK(run(1)->phase==_extraction_losing,"missing delayed loss");
    fail_write=FALSE;
   }
   advance(2*TICKS_PER_SECOND);
   CHECK(run(1)->phase==_extraction_lost,"account replacement redeployed the original living body");
   firefight.phase=4;firefight.victory=TRUE;advance(1);
   CHECK(run(1)->phase==_extraction_lost&&!run(1)->gear.record.count&&
         (retry?!run(1)->gear.opened:!memcmp(original,run(1)->owner,sizeof(original))),
         "replacement banked another account's carried gear");
  } else if(!strcmp(case_name,"survival-respawn")) {
   units[0].object.damage_flags=1; advance(1); CHECK(run(0)->phase==_extraction_lost,"dead survivor retained reservation");
   units[0].object.damage_flags=0; unit_handles[0]+=0x10000; players[0].unit_index=unit_handles[0];
   /* A native respawn is a new biped, not the dead body's stale inventory. */
   { short slot; for(slot=0;slot<4;slot++) units[0].unit.weapon_object_indices[slot]=NONE; }
   advance(1);
   CHECK(run(0)->phase==_extraction_deployed && run(0)->unit==unit_handles[0],"paid native respawn did not enter a new at-risk run");
   units[0].object.damage_flags=1; firefight.phase=4; firefight.victory=TRUE; advance(1);
   CHECK(run(0)->phase==_extraction_lost && !run(0)->gear.record.count,"dead player received finite victory reward");
  } else return 2;
 } else if(!strcmp(case_name,"binding")) {
  extraction_reset(); starts[1].position.x=20; advance(1); CHECK(!extraction_owns_map(),"field spawn admitted");
  starts[1].position.x=0; extraction_reset(); director=TRUE; advance(1); CHECK(!extraction_owns_map(),"duplicate director admitted");
  director=FALSE; extraction_reset(); names[2].name[0]=0; advance(1);
  CHECK(extraction_owns_map(),"optional terminal required"); controls[2].object.name_index=NONE;
  CHECK(!extraction_control_touched(control_handles[2],unit_handles[0]),"unnamed ordinary control intercepted");
 } else if(!strncmp(case_name,"account-host",12)) {
  byte expected[16],item[GEAR_ID_BYTES];
  delta_session=TRUE;
  players[0].network_player_data.machine_index=4;players[0].network_player_data.controller_index=3;
  if(!strcmp(case_name,"account-host-unbound")) {
   verified=FALSE;touch(0,0);
   CHECK(!file_count&&run(0)->phase==_extraction_hub,"unbound Delta host fell back to a local profile stash");
   CHECK(strstr(local_notice_history[(local_notices-1)%4],"Share My Profile"),"Delta host did not get the account requirement");
  } else {
   if(!strcmp(case_name,"account-host-role"))memcpy(host_account,remote_account,16);
   gear_account_owner(host_account,expected);touch(0,0);
   CHECK(run(0)->phase==_extraction_deployed&&!memcmp(run(0)->owner,expected,16),"Delta host used profile ownership instead of its verified account");
   if(!strcmp(case_name,"account-host-role")) {
    pickup(0,1);escape(0);CHECK(run(0)->gear.record.count==1,"host recovery missing");
    memcpy(item,run(0)->gear.record.items[0].id,GEAR_ID_BYTES);
    extraction_reset();players[0].local_player_index=NONE;players[0].network_player_data.controller_index=2;
    advance(1);touch(0,0);
    CHECK(run(0)->phase==_extraction_deployed&&!memcmp(run(0)->owner,expected,16),"joining changed the same verified account's owner: phase %d, owner mismatch %d, notice %s",run(0)->phase,memcmp(run(0)->owner,expected,16),last_remote_notice);
    CHECK(run(0)->gear.record.reserved_count==1&&!memcmp(run(0)->gear.record.reserved[0].id,item,GEAR_ID_BYTES),"host-to-client role change lost or duplicated banked equipment");
   }
  }
 } else if(!strcmp(case_name,"regional-lan-ownership")) {
  byte owner[GEAR_ID_BYTES], expected[GEAR_ID_BYTES];
  boolean session_only;
  online=FALSE;delta_session=TRUE;verified=FALSE;
  extraction.regional_receipt_valid=extraction.lan_session_gear=TRUE;
  gear_session_owner(player_handles[1],expected);
  CHECK(!extraction_resolve_owner_mode(&players[1],player_handles[1],owner,&session_only)&&
        session_only&&!memcmp(owner,expected,GEAR_ID_BYTES),"private regional guest required a Delta account");
  gear_profile_owner("owned/profile",expected);
  CHECK(!extraction_resolve_owner_mode(&players[0],player_handles[0],owner,&session_only)&&
        !session_only&&!memcmp(owner,expected,GEAR_ID_BYTES),"private regional host lost profile ownership");
  guest_address=0x64400001UL;
  CHECK(extraction_resolve_owner_mode(&players[1],player_handles[1],owner,&session_only)&&!session_only,
        "tunnel peer qualified for private storage");
  guest_address=0x7f000001UL;
  verified=TRUE;
  gear_account_owner(remote_account,expected);
  CHECK(!extraction_resolve_owner_mode(&players[1],player_handles[1],owner,&session_only)&&
        !session_only&&!memcmp(owner,expected,GEAR_ID_BYTES),"bound LAN guest did not use its durable account");
  run(1)->player=player_handles[1];
  CHECK(gear_open(&run(1)->gear,owner),"durable LAN fixture could not open its account stash");
  verified=FALSE;
  CHECK(extraction_resolve_owner_mode(&players[1],player_handles[1],owner,&session_only)&&!session_only,
        "guest with an open account stash fell back to temporary gear after losing proof");
  gear_close(&run(1)->gear);
  gear_session_owner(player_handles[1],expected);
  CHECK(gear_open_session(&run(1)->gear,expected),"LAN fixture could not open temporary gear");
  verified=TRUE;
  CHECK(!extraction_resolve_owner_mode(&players[1],player_handles[1],owner,&session_only)&&
        session_only&&!memcmp(owner,expected,GEAR_ID_BYTES),"late account proof replaced active temporary gear");
  gear_close(&run(1)->gear);

  online=TRUE;verified=FALSE;extraction.lan_session_gear=FALSE;
  CHECK(extraction_resolve_owner_mode(&players[0],player_handles[0],owner,&session_only)&&!session_only,
        "authenticated room fell back to a local owner");
 } else if(!strncmp(case_name,"lan-gear-",9)) {
  byte item[GEAR_ID_BYTES],local_owner[GEAR_ID_BYTES];
  online=FALSE; verified=FALSE;
  if(!strcmp(case_name,"lan-gear-delta"))delta_session=TRUE;
  if(!strcmp(case_name,"lan-gear-virtual"))guest_address=0x64400001UL;
  extraction_reset();advance(1);
  touch(0,1);
  if(strcmp(case_name,"lan-gear-loop")) {
   CHECK(run(1)->phase==_extraction_hub&&!run(1)->gear.opened&&!file_count,"non-LAN or Delta guest received session gear");
  } else {
   CHECK(run(1)->phase==_extraction_deployed&&run(1)->gear.session_only&&!file_count,"private LAN guest cannot deploy without disk storage");
   CHECK(strstr(remote_notice_history[(remote_notices-2)%4],"LAN SESSION STASH"),"guest did not see stash lifetime");
   pickup(1,1);escape(1);
   CHECK(run(1)->gear.record.count==1&&!file_count&&strstr(last_remote_notice,"SESSION GEAR BANKED"),"private LAN escape did not bank once in memory");
   memcpy(item,run(1)->gear.record.items[0].id,sizeof(item));
   touch(0,1);
   CHECK(run(1)->phase==_extraction_deployed&&run(1)->gear.record.reserved_count==1&&
    !memcmp(run(1)->gear.record.reserved[0].id,item,sizeof(item))&&!file_count,"session reissue did not reserve the recovered item");
   gear_profile_owner("owned/profile",local_owner);
   touch(0,0);
   CHECK(run(0)->phase==_extraction_deployed&&!run(0)->gear.session_only&&file_count==1&&
    !memcmp(run(0)->owner,local_owner,sizeof(local_owner)),"LAN host did not retain its separate profile");
   players[1].quit_out_of_game=TRUE;advance(1);
   CHECK(!run(1)->gear.opened&&!run(1)->gear.record.count&&file_count==1,"guest exit retained session gear or wrote a file");
   players[1].quit_out_of_game=FALSE;touch(0,1);
   CHECK(run(1)->phase==_extraction_deployed&&run(1)->gear.session_only&&
    !run(1)->gear.record.reserved_count&&file_count==1,"new connection inherited the earlier stash");
  }
 } else if(!strcmp(case_name,"authority")||!strcmp(case_name,"authority-retry")) {
  byte owner[GEAR_ID_BYTES];
  client=TRUE; connection=_game_connection_network_client; advance(1); CHECK(!extraction_owns_map() && !file_count,"client storage access");
  client=FALSE; connection=_game_connection_network_server; profile=FALSE; verified=FALSE;
  touch(0,0); touch(0,1); CHECK(!file_count,"unidentified player opened storage");
  CHECK(strstr(local_notice_history[(local_notices-1)%4],"saved player profile"),"local player did not get the profile requirement");
  CHECK(strstr(last_remote_notice,"Share My Profile"),"guest did not get the account requirement");
  verified=TRUE; touch(0,1); CHECK(run(1)->phase==_extraction_deployed,"verified owner refused");
  a=pickup(1,1);
  remote_account[0]++;
  if(!strcmp(case_name,"authority-retry")){
   fail_write=TRUE;advance(1);
   CHECK(run(1)->phase==_extraction_losing,"loss did not wait for storage");
   fail_write=FALSE;advance(TICKS_PER_SECOND);
  }else advance(1);
  CHECK(run(1)->phase==_extraction_lost,"changed identity retained run");
  touch(0,1);
  CHECK(run(1)->phase==_extraction_lost,"replacement deployed with the former owner's weapon");
  touch(2,1);touch(0,1);
  CHECK(run(1)->phase==_extraction_lost&&weapon_try_and_get(a),"loadout terminal bypassed ownership or deleted gear");
  unit_handles[1]+=0x10000;players[1].unit_index=unit_handles[1];
  for(short slot=0;slot<4;slot++)units[1].unit.weapon_object_indices[slot]=NONE;
  advance(1);touch(0,1);
  gear_account_owner(remote_account,owner);
  CHECK(run(1)->phase==_extraction_deployed&&!memcmp(run(1)->owner,owner,GEAR_ID_BYTES),
        "new body could not deploy under the replacement account");
 } else if(!strcmp(case_name,"stash-discard")) {
  touch(0,0);pickup(0,1);pickup(0,2);escape(0);
  touch(0,1);pickup(1,1);escape(1);
  units[0].unit.control_flags=FLAG(_unit_control_crouch_modifier_bit);touch(2,0);
  CHECK(run(0)->discard_deadline && run(0)->gear.record.count==2,"first use discarded gear without a preview");
  touch(2,0);CHECK(run(0)->gear.record.count==2,"same-tick action confirmed discard");
  advance(30);units[0].unit.control_flags=0;touch(2,0);
  CHECK(!run(0)->discard_deadline && run(0)->gear.record.count==2,"standing did not cancel discard");
  units[0].unit.control_flags=1;touch(2,0);advance(30);touch(2,0);
  CHECK(run(0)->gear.record.count==1 && run(1)->gear.record.count==1,"discard changed another owner's stash");
  extraction_reset();advance(1);units[0].unit.control_flags=0;touch(0,0);
  CHECK(run(0)->gear.record.reserved_count==1 && weapon_get(units[0].unit.weapon_object_indices[0])->definition_index==2,
   "discarded gear returned or surviving gear could not redeploy");
 } else if(!strcmp(case_name,"discard-pending")) {
  unsigned long generation;
  touch(0,0);pickup(0,1);pickup(0,2);escape(0);units[0].unit.control_flags=1;touch(2,0);advance(30);
  fail_write=TRUE;touch(2,0);CHECK(run(0)->blocked && run(0)->gear.record.count==2,"failed discard lost gear");
  fail_write=FALSE;publish_failure=TRUE;touch(2,0);
  CHECK(run(0)->gear.pending && run(0)->gear.record.count==1,"published discard was forgotten");generation=run(0)->gear.record.generation;
  units[0].unit.control_flags=0;touch(2,0);
  CHECK(run(0)->discard_deadline && run(0)->gear.pending,"standing reported a published deletion as cancelled");
  publish_failure=FALSE;touch(2,0);
  CHECK(!run(0)->gear.pending && !run(0)->blocked && !run(0)->discard_deadline && run(0)->gear.record.count==1 &&
   run(0)->gear.record.generation==generation,"discard retry removed another item");
  units[0].unit.control_flags=1;touch(2,0);touch(2,0);
  CHECK(run(0)->gear.record.count==1,"duplicate interactions discarded another item without confirmation delay");
 } else if(!strcmp(case_name,"discard-identity")) {
  touch(0,1);pickup(1,1);pickup(1,2);escape(1);units[1].unit.control_flags=1;touch(2,1);
  CHECK(run(1)->discard_deadline,"remote preview missing");remote_account[0]++;advance(1);
  CHECK(!run(1)->discard_deadline,"changed account retained discard intent");touch(2,1);
  CHECK(!run(1)->discard_deadline && !run(1)->gear.record.count,"new account inherited old stash or confirmation");
  remote_account[0]--;touch(2,1);CHECK(run(1)->gear.record.count==2,"identity change removed original owner's gear");
  verified=FALSE;advance(1);touch(2,1);
  CHECK(!run(1)->discard_deadline && run(1)->gear.record.count==2,"unverified player discarded gear");verified=TRUE;
  touch(2,1);medical_setting=TRUE;extraction_medical_reset();units[1].object.body_vitality=-.1f;
  CHECK(extraction_medical_lethal(unit_handles[1]),"downed fixture failed");advance(1);touch(2,1);
  CHECK(!run(1)->discard_deadline && run(1)->gear.record.count==2,"incapacitated player discarded stored gear");
 } else if(!strcmp(case_name,"discard-state")) {
  touch(0,0);pickup(0,1);pickup(0,2);escape(0);units[0].unit.control_flags=1;touch(2,0);
  units[0].object.position.x=20.f;advance(1);CHECK(!run(0)->discard_deadline,"leaving hub retained confirmation");
  units[0].object.position.x=0.f;touch(2,0);advance(301);CHECK(!run(0)->discard_deadline,"confirmation did not expire");
  touch(2,0);unit_handles[0]+=0x10000;players[0].unit_index=unit_handles[0];advance(1);
  CHECK(!run(0)->discard_deadline,"new native body inherited discard intent");
  touch(2,0);CHECK(run(0)->gear.record.count==2,"body change deleted gear on preview");
  units[0].object.parent_object_index=123;advance(1);touch(2,0);
  CHECK(!run(0)->discard_deadline && run(0)->gear.record.count==2,"vehicle control authorized discard");
  units[0].object.parent_object_index=NONE;
 } else if(!strncmp(case_name,"starter-kit-",12)) {
  struct gear_record original;boolean covenant=!strcmp(case_name,"starter-kit-covenant");
  touch(0,0);pickup(0,1);pickup(0,2);escape(0);original=run(0)->gear.record;
  enable_factions(FALSE);advance(1);touch(covenant?4:3,0);
  input_queues[0].latched_control_flags=FLAG(light?_unit_control_integrated_light_bit:_unit_control_weapon_reload_bit);
  if(!strcmp(case_name,"starter-kit-refund"))fail_confirm=TRUE;
  touch(0,0);
  if(fail_confirm) {
   fail_confirm=fail_write=FALSE;advance(TICKS_PER_SECOND);
   CHECK(run(0)->phase!=_extraction_deployed&&run(0)->gear.record.phase==_gear_idle&&
    !run(0)->gear.record.reserved_count&&run(0)->gear.record.count==2&&
    !memcmp(original.items,run(0)->gear.record.items,2*sizeof(original.items[0])),"failed authored starter grant changed stored gear");
   CHECK(units[0].unit.weapon_object_indices[0]==NONE,"failed starter confirmation left usable issued equipment");
  } else {
   CHECK(run(0)->phase==_extraction_deployed&&run(0)->gear.record.count==2&&!run(0)->gear.record.reserved_count&&
    !memcmp(original.items,run(0)->gear.record.items,2*sizeof(original.items[0])),"faction starter deployment reserved stored gear");
   a=units[0].unit.weapon_object_indices[0];
   CHECK(a!=NONE&&weapon_get(a)->definition_index==(covenant?2:1)&&weapon_get(a)->weapon.magazines[0].rounds_loaded==10,
    "starter-only deployment omitted the authored native faction kit");
  }
 } else if(!strncmp(case_name,"starter-run-",12)) {
  struct gear_record original,other;long carried[2];short j;
  touch(0,0);pickup(0,1);pickup(0,2);escape(0);original=run(0)->gear.record;
  touch(0,1);pickup(1,2);escape(1);other=run(1)->gear.record;
  carried[0]=pickup(0,1);carried[1]=pickup(0,2);units[0].unit.grenade_counts[0]=1;
  input_queues[0].latched_control_flags=FLAG(light?_unit_control_integrated_light_bit:_unit_control_weapon_reload_bit);
  if(!strcmp(case_name,"starter-run-pending"))publish_failure=TRUE;
  if(!strcmp(case_name,"starter-run-storage"))fail_write=TRUE;
  touch(0,0);
  if(publish_failure) {
   CHECK(run(0)->blocked&&run(0)->gear.record.phase==_gear_reserved&&!run(0)->gear.record.reserved_count,"pending starter deployment lost its empty reservation");
   publish_failure=FALSE;input_queues[0].latched_control_flags=0;touch(0,0);
  }
  if(fail_write) {
   fail_write=FALSE;advance(1);
   CHECK(run(0)->phase!=_extraction_deployed&&run(0)->gear.record.count==2&&!run(0)->gear.record.reserved_count,"failed starter issue lost stored gear");
   CHECK(!memcmp(original.items,run(0)->gear.record.items,2*sizeof(original.items[0])),"starter refund changed stored identities");return 0;
  }
  CHECK(run(0)->phase==_extraction_deployed&&run(0)->gear.record.count==2&&!run(0)->gear.record.reserved_count&&
   !run(0)->gear.record.reserved_grenades[0]&&!run(0)->gear.record.reserved_grenades[1]&&
   !memcmp(original.items,run(0)->gear.record.items,2*sizeof(original.items[0]))&&!memcmp(original.grenades,run(0)->gear.record.grenades,sizeof(original.grenades)),"starter deployment reserved protected gear");
  for(j=0;j<2;j++)CHECK(units[0].unit.weapon_object_indices[j]==carried[j]&&weapon_try_and_get(carried[j]),"starter deployment dropped/replaced carried native gear");
  CHECK(units[0].unit.grenade_counts[0]==1&&!memcmp(&other,&run(1)->gear.record,sizeof(other)),"starter choice changed carried grenades or another owner");
  if(!strcmp(case_name,"starter-run-loss")||!strcmp(case_name,"starter-run-disconnect")) {
   if(!strcmp(case_name,"starter-run-loss"))units[0].object.damage_flags=FLAG(_object_die_act_of_god_bit);
   else players[0].quit_out_of_game=TRUE;
   advance(1);extraction_reset();units[0].object.damage_flags=0;players[0].quit_out_of_game=FALSE;advance(1);touch(2,0);
   CHECK(run(0)->gear.record.count==2&&!memcmp(original.items,run(0)->gear.record.items,2*sizeof(original.items[0]))&&
    !memcmp(original.grenades,run(0)->gear.record.grenades,sizeof(original.grenades)),"failed starter run changed banked gear");
  } else {
   weapon_get(carried[0])->weapon.magazines[0].rounds_loaded=3;escape(0);
   CHECK(run(0)->gear.record.count==4&&!memcmp(original.items,run(0)->gear.record.items+2,2*sizeof(original.items[0])),"successful starter loot did not accumulate alongside stored gear");
   input_queues[0].latched_control_flags=0;touch(2,0);input_queues[0].latched_control_flags=FLAG(light?_unit_control_integrated_light_bit:_unit_control_weapon_reload_bit);touch(2,0);
   input_queues[0].latched_control_flags=0;touch(0,0);
   CHECK(run(0)->gear.record.reserved_count==2&&run(0)->gear.record.count==2&&
    !memcmp(original.items[0].id,run(0)->gear.record.reserved[1].id,GEAR_ID_BYTES)&&
    weapon_get(units[0].unit.weapon_object_indices[0])->weapon.magazines[0].rounds_loaded==3,"accumulated gear could not be selected and redeployed");
  }
 } else if(!strncmp(case_name,"loadout-secondary",17)) {
  byte primary[GEAR_ID_BYTES],secondary[GEAR_ID_BYTES];struct gear_record other;
  unsigned long generation;
  touch(0,0);pickup(0,1);pickup(0,2);a=pickup(0,1);weapon_get(a)->weapon.magazines[0].rounds_loaded=3;escape(0);
  touch(0,1);pickup(1,2);escape(1);other=run(1)->gear.record;
  memcpy(primary,run(0)->gear.record.items[0].id,sizeof(primary));memcpy(secondary,run(0)->gear.record.items[2].id,sizeof(secondary));
  input_queues[0].latched_control_flags=FLAG(light?_unit_control_integrated_light_bit:_unit_control_weapon_reload_bit);touch(2,0);
  CHECK(!memcmp(primary,run(0)->gear.record.items[0].id,sizeof(primary)),"first preview reordered primary");
  if(!strcmp(case_name,"loadout-secondary-unavailable")||!strcmp(case_name,"loadout-secondary-release")) {
   if(!strcmp(case_name,"loadout-secondary-unavailable")) {
    CHECK(update_client_loadout_modifier_held(player_handles[0])&&!update_client_loadout_modifier_held(player_handles[1])&&
     !update_client_loadout_modifier_held(NONE)&&!update_client_loadout_modifier_held(player_handles[0]+0x10000),"queue modifier crossed full player handles");
    update_client_globals.queues=NULL;CHECK(!update_client_loadout_modifier_held(player_handles[0]),"absent queue published a modifier");
    update_client_globals.queues=input_queues;update_client_globals.initialized=FALSE;
   }
   else input_queues[0].latched_control_flags=0;
   touch(2,0);
   CHECK(memcmp(primary,run(0)->gear.record.items[0].id,sizeof(primary)),"unavailable/released reload modifier changed the secondary");
   return 0;
  }
  generation=run(0)->gear.record.generation;
  if(!strcmp(case_name,"loadout-secondary-pending"))publish_failure=TRUE;
  touch(2,0);
  if(publish_failure) {
   CHECK(run(0)->blocked&&run(0)->gear.pending,"uncertain secondary did not block deployment");
   publish_failure=FALSE;input_queues[0].latched_control_flags=0;touch(2,0);
  }
  CHECK(run(0)->gear.record.generation==generation+1&&!run(0)->gear.pending&&!run(0)->blocked&&
   !memcmp(primary,run(0)->gear.record.items[0].id,sizeof(primary))&&!memcmp(secondary,run(0)->gear.record.items[1].id,sizeof(secondary)),"terminal changed primary, lost secondary or advanced retry twice");
  CHECK(!memcmp(&other,&run(1)->gear.record,sizeof(other)),"another player's selected equipment changed");
  CHECK(strstr(local_notice_history[(local_notices-2)%4],"second"),"secondary interaction is undiscoverable");
  input_queues[0].latched_control_flags=0;units[0].unit.control_flags=0;extraction_reset();advance(1);touch(0,0);
  CHECK(weapon_get(units[0].unit.weapon_object_indices[0])->definition_index==1&&
   weapon_get(units[0].unit.weapon_object_indices[1])->definition_index==1&&
   weapon_get(units[0].unit.weapon_object_indices[1])->weapon.magazines[0].rounds_loaded==3,"native grant/reopen ignored secondary selection");
  escape(0);extraction_reset();advance(1);touch(0,0);
  CHECK(run(0)->gear.record.reserved_count==2&&!memcmp(secondary,run(0)->gear.record.reserved[1].id,sizeof(secondary)),"recovery/redeployment changed secondary identity");
 } else if(!strcmp(case_name,"gear-client-prompts")) {
  names[2].runtime_object_type=_object_type_control;
  CHECK(extraction_regional_control_prompt(2)==extraction_hub_prompts[_extraction_hub_loadout_control],
   "guest lost the legacy unified terminal prompt");
  names[1].runtime_object_type=_object_type_control;
  CHECK(extraction_regional_control_prompt(1)==extraction_air_call_prompt,
   "guest lost the shared recall prompt");
  strcpy(names[1].name,"extraction_pelican_activate");
  CHECK(extraction_regional_control_prompt(1)==extraction_air_call_prompt,
   "guest lost the Pelican recall prompt");
  strcpy(names[1].name,"extraction_spirit_activate");
  CHECK(extraction_regional_control_prompt(1)==extraction_air_call_prompt,
   "guest lost the Spirit recall prompt");
  CHECK(extraction_regional_control_prompt(3)==NULL,"a vehicle was treated as a terminal");
  strcpy(names[1].name,"extraction_covenant_store");
  CHECK(extraction_regional_control_prompt(1)==extraction_store_prompt,"guest lost the native supply store prompt");
  {
   short side=NONE;
   extraction.separate_hubs=TRUE;
   CHECK(extraction_hub_control(1,&side)==NONE,"nonregional store was admitted");
   extraction.regional_receipt_valid=TRUE;
   CHECK(extraction_hub_control(1,&side)==_extraction_hub_loadout_control&&side==1,
    "Covenant store did not resolve to its own unified terminal");
  }
 } else if(!strcmp(case_name,"gear-faction-terminal")) {
  short faction=NONE;
  scenario.type=_scenario_type_multiplayer;
  extraction.separate_hubs=TRUE;extraction.faction_names[0]=5;extraction.faction_names[1]=6;
  extraction.loadout_name=NONE;
  CHECK(extraction_hub_control(5,&faction)==_extraction_hub_loadout_control&&faction==0&&
   extraction_hub_control(6,&faction)==_extraction_hub_loadout_control&&faction==1,
   "faction terminals were not used when the map lacks loadout controls");
  extraction.hub_controls[0][_extraction_hub_loadout_control]=2;
  CHECK(extraction_hub_control(5,&faction)==_extraction_hub_loadout_control&&faction==0&&
   extraction_hub_control(2,&faction)==_extraction_hub_loadout_control&&faction==0,
   "main terminal displaced a legacy loadout control");
  scenario.type=_scenario_type_solo;
  CHECK(extraction_hub_control(6,&faction)==NONE,"fallback displaced solo faction selection");
 } else if(!strcmp(case_name,"gear-internal-hub-binding")) {
  long deploy=control_handles[0];
  short power=controls[0].device.power_group_index;
  short position=controls[0].device.position_group_index;
  extraction.separate_hubs=TRUE;
  extraction.faction_names[0]=5;
  controls[0].device.flags|=FLAG(_device_not_usable_bit);
  CHECK(!device_can_change_position(deploy)&&!extraction_hub_binding_ready(0,deploy),
   "hidden control was accepted by an ordinary player or solo deployment");
  scenario.type=_scenario_type_multiplayer;
  CHECK(extraction_hub_binding_ready(0,deploy)&&!device_can_change_position(deploy)&&
   !extraction_hub_binding_ready(1,deploy),"only the bound faction should use the internal control");
  device_groups[power].actual_value=0.f;
  CHECK(!extraction_hub_binding_ready(0,deploy),"internal binding ignored power");
  device_groups[power].actual_value=1.f;
  device_groups[position].flags=FLAG(_device_group_can_change_only_once_bit)|FLAG(_device_group_changed_once_bit);
  CHECK(!extraction_hub_binding_ready(0,deploy),"internal binding ignored the native one-use lock");
 } else if(!strcmp(case_name,"gear-unified-squad")) {
  struct extraction_run *guest=run(1);
  extraction.separate_hubs=TRUE;
  extraction.hub_controls[1][_extraction_hub_loadout_control]=2;
  extraction.faction_hubs[0]=5;extraction.faction_hubs[1]=6;
  extraction.faction_hub_bsps[0]=extraction.faction_hub_bsps[1]=fixture_unit_bsp=fixture_control_bsp=0;
  players[1].team_index=units[1].object.owner_team_index=_game_team_covenant;
  units[1].object.position.z=-1.f;
  controls[5].object.name_index=9;controls[6].object.name_index=10;
  controls[5].object.position.z=1.f;controls[6].object.position.z=-1.f;
  controls[5].device.position_group_index=6;controls[6].device.position_group_index=7;
  controls[5].device.power_group_index=controls[6].device.power_group_index=3;
  device_groups[3].actual_value=1.f;
  extraction.squads[0].name=9;extraction.squads[1].name=10;
  touch(2,1);
  CHECK(guest->hud_bank.page==_extraction_bank_items,"main faction terminal did not open the guest menu");
  CHECK(!strcmp(extraction_apply_gear_action(guest,unit_handles[1],guest->gear.record.generation,
   _extraction_terminal_squad,0,NONE),"Squad unavailable at this base.")&&guest->squad==NONE,
   "another faction's squad was selected through the menu");
  for(i=0;i<_extraction_bank_first_weapon;i++)touch(2,1);
  CHECK(strstr(last_remote_notice,"Join Squad 02"),"guest menu did not list its authored squad");
  input_queues[1].latched_control_flags=FLAG(_unit_control_integrated_light_bit);touch(2,1);
  CHECK(guest->squad==1&&run(0)->squad==NONE&&control_updates[3]==0&&control_updates[4]==0,
   "terminal selected the wrong player, squad or native switch");
  touch(2,1);
  CHECK(guest->squad==NONE,"terminal could not leave the selected squad");
 } else if(!strncmp(case_name,"gear-hud-",9)) {
  boolean split=!strcmp(case_name,"gear-hud-split");
  char const *prefix=split ? "P2 | " : "P3 | ";
  byte selected[GEAR_ID_BYTES];
  unsigned long generation, guest_credits;
  int host_before,remote_before;
  if(split) {local_views=2;players[1].local_player_index=1;}
  touch(2,0); /* Open a separate host stash. */
  touch(0,1);pickup(1,1);pickup(1,2);escape(1);
  CHECK(run(1)->gear.record.count==2&&run(1)->gear.record.items[0].recovered,"fixture recovery failed");
  guest_credits=run(1)->gear.record.credits;
  generation=run(0)->gear.record.generation;
  host_before=local_notices;remote_before=remote_notices;
  touch(2,1);
  CHECK(run(1)->hud_bank.page==_extraction_bank_items&&!run(1)->hud_bank.row&&
   !strncmp(split?local_notice_history[(local_notices-1)%4]:last_remote_notice,prefix,5),
   "ordinary Use did not show the correct player's terminal");
  CHECK(split?remote_notices==remote_before:local_notices==host_before,"terminal notice crossed machines");
  {
   unsigned long guest_generation=run(1)->gear.record.generation;
   input_queues[1].latched_control_flags=FLAG(_unit_control_integrated_light_bit);touch(2,1);
   CHECK(run(1)->hud_bank.page==_extraction_bank_report&&!run(1)->hud_bank.report_page&&
    strstr(split?local_notice_history[(local_notices-1)%4]:last_remote_notice,"LAST RUN RECOVERED"),
    "terminal did not show the requesting player's completed run");
   input_queues[1].latched_control_flags=0;touch(2,1);
   CHECK(run(1)->hud_bank.report_page==1,"operation report did not page through recovered equipment");
   units[1].unit.control_flags=FLAG(_unit_control_crouch_modifier_bit);touch(2,1);
   units[1].unit.control_flags=0;
   CHECK(run(1)->hud_bank.page==_extraction_bank_items&&!run(1)->hud_bank.row&&
    run(1)->gear.record.generation==guest_generation&&run(0)->gear.record.generation==generation,
    "reading a report wrote a stash or could not return to the gear bank");
  }
  for(short choice=6;choice<=7;choice++) {
   input_queues[1].latched_control_flags=0;
   for(i=0;i<_extraction_bank_first_weapon;i++)touch(2,1);
   input_queues[1].latched_control_flags=FLAG(_unit_control_integrated_light_bit);touch(2,1);
   input_queues[1].latched_control_flags=0;
   for(i=0;i<choice;i++)touch(2,1);
   CHECK(strstr(split?local_notice_history[(local_notices-1)%4]:last_remote_notice,
    choice==6?"Bank spare ammo":"Refill reserve"),"guest ammo choice not visible");
   input_queues[1].latched_control_flags=FLAG(_unit_control_integrated_light_bit);touch(2,1);
   CHECK(gear_ammo_balance(&run(1)->gear.record,0)==(choice==6?63:0)&&
    run(1)->gear.record.items[0].equipment.rounds_reserve[0]==(choice==6?0:63)&&
    run(1)->gear.record.credits==guest_credits&&run(0)->gear.record.generation==generation,
    "guest ammo transfer affected another account or lost rounds");
  }
  input_queues[1].latched_control_flags=0;
  a=pickup(1,1);touch(2,1);
  input_queues[1].latched_control_flags=FLAG(_unit_control_integrated_light_bit);touch(2,1);
  CHECK(!weapon_try_and_get(a)&&run(1)->gear.record.count==3,"HUD deposit did not move carried gear");
  memcpy(selected,run(1)->gear.record.items[0].id,sizeof(selected));
  input_queues[1].latched_control_flags=0;for(i=0;i<_extraction_bank_first_weapon;i++)touch(2,1);
  input_queues[1].latched_control_flags=FLAG(_unit_control_integrated_light_bit);touch(2,1);
  input_queues[1].latched_control_flags=0;touch(2,1);touch(2,1);
  input_queues[1].latched_control_flags=FLAG(_unit_control_integrated_light_bit);touch(2,1);
  CHECK(!memcmp(selected,run(1)->gear.record.items[1].id,sizeof(selected))&&
   run(1)->gear.record.items[0].recovered,"HUD secondary assignment chose a different weapon");
  input_queues[1].latched_control_flags=0;for(i=0;i<_extraction_bank_first_weapon;i++)touch(2,1);
  input_queues[1].latched_control_flags=FLAG(_unit_control_integrated_light_bit);touch(2,1);
  input_queues[1].latched_control_flags=0;touch(2,1);touch(2,1);touch(2,1);
  input_queues[1].latched_control_flags=FLAG(_unit_control_integrated_light_bit);touch(2,1);touch(2,1);
  CHECK(run(1)->hud_bank.page==_extraction_bank_confirm&&run(1)->gear.record.credits==guest_credits,
   "HUD sale skipped confirmation or credited the sale too early");
  advance(31);touch(2,1);
  CHECK(run(1)->gear.record.credits==guest_credits+GEAR_WEAPON_SALE_CREDITS&&run(1)->gear.record.count==2&&
   run(0)->gear.record.generation==generation&&!run(0)->gear.record.count&&!run(0)->gear.record.credits,
   "HUD sale duplicated a payment or modified another owner's stash");
  input_queues[1].latched_control_flags=0;for(i=0;i<_extraction_bank_first_weapon;i++)touch(2,1);
  input_queues[1].latched_control_flags=FLAG(_unit_control_integrated_light_bit);touch(2,1);touch(2,1);
  CHECK(run(1)->gear.record.count==1&&units[1].unit.weapon_object_indices[0]!=NONE&&
   run(1)->gear.record.credits==guest_credits+GEAR_WEAPON_SALE_CREDITS&&!run(0)->gear.record.count,
   "HUD withdrawal changed currency or another player's gear");
  units[1].unit.control_flags=FLAG(_unit_control_crouch_modifier_bit);touch(2,1);
  CHECK(run(1)->hud_bank.page==_extraction_bank_closed,"HUD terminal could not close");
  units[1].unit.control_flags=0;input_queues[1].latched_control_flags=0;touch(2,1);
  for(i=0;i<_extraction_bank_keep_stash;i++)touch(2,1);
  CHECK(run(1)->hud_bank.row==_extraction_bank_keep_stash,"stash-safe deploy option missing");
  input_queues[1].latched_control_flags=FLAG(_unit_control_integrated_light_bit);touch(2,1);
  CHECK(run(1)->phase==_extraction_deployed&&run(1)->gear.record.count==1&&!run(1)->gear.record.reserved_count&&
   control_updates[0]==2,"unified deploy lost banked gear or bypassed the authored switch");
 } else if(!strcmp(case_name,"gear-capacity")) {
  struct extraction_run *r;
  struct gear_record stocked;
  int before;
  touch(2,0);r=run(0);
  units[0].object.maximum_shield_vitality=1.f;
  stocked=r->gear.record;
  stocked.camouflage=GEAR_OVERSHIELD_BANK;
  stocked.overshields=GEAR_OVERSHIELD_BANK-1;
  CHECK(gear_commit(&r->gear,&stocked),"bank setup failed");
  CHECK(!extraction_camouflage_collect(player_handles[0])&&!r->camouflage,"full bank allowed camo pickup");
  before=local_notices;
  CHECK(!extraction_camouflage_collect(player_handles[0])&&local_notices==before,"duplicate full notice");
  CHECK(extraction_overshield_collect(player_handles[0])&&!extraction_overshield_collect(player_handles[0])&&
   r->overshields==1,"last shield slot was not reserved");
  CHECK(strstr(extraction_apply_gear_action(r,unit_handles[0],r->gear.record.generation,_extraction_terminal_withdraw_powerup,NONE,3),"withdrawn"),
   "full bank prevented withdrawal");
  CHECK(!extraction_camouflage_collect(player_handles[0])&&extraction_camouflage_use(player_handles[0],TRUE)&&
   extraction_camouflage_collect(player_handles[0]),"used charge did not free its bank slot");
  touch(0,0);escape(0);
  CHECK(r->gear.record.camouflage==GEAR_OVERSHIELD_BANK&&r->gear.record.overshields==GEAR_OVERSHIELD_BANK&&
   !r->camouflage&&!r->overshields&&r->gear.record.extractions==1,"full power-up banks blocked settlement");
 } else if(!strcmp(case_name,"gear-overshield")) {
  struct extraction_run *r;
  struct gear_record persisted;
  byte bytes[GEAR_RECORD_BYTES];
  posix_ulong size;
  touch(2,0);r=run(0);
  units[0].object.maximum_shield_vitality=1.f;
  CHECK(extraction_overshield_collect(player_handles[0])&&r->overshields==1&&units[0].object.shield_vitality==1.f,
   "pickup applied its shield instead of storing a charge");
  CHECK(strstr(extraction_apply_gear_action(r,unit_handles[0],r->gear.record.generation,_extraction_terminal_deposit_powerup,NONE,2),"banked")&&
   !r->overshields&&r->gear.record.overshields==1,"deposit failed");
  size=gear_encode(&r->gear.record,bytes);
  CHECK(bytes[4]==3&&gear_decode(bytes,size,r->owner,&persisted)&&persisted.overshields==1,"overshield save did not round-trip");
  CHECK(strstr(extraction_apply_gear_action(r,unit_handles[0],r->gear.record.generation,_extraction_terminal_withdraw_powerup,NONE,2),"withdrawn")&&
   r->overshields==1&&!r->gear.record.overshields,"withdrawal failed");
  CHECK(extraction_overshield_activate(player_handles[0])&&!r->overshields&&extraction_overshield_preserve(unit_handles[0]),
   "activation failed to use native charging or preserve shielding");
  CHECK(extraction_overshield_collect(player_handles[0])&&!extraction_overshield_activate(player_handles[0])&&r->overshields==1,
   "a second activation consumed a charge before the first finished");
  CHECK(extraction_camouflage_collect(player_handles[0])&&r->camouflage==1,"camo pickup failed");
  CHECK(strstr(extraction_apply_gear_action(r,unit_handles[0],r->gear.record.generation,_extraction_terminal_deposit_powerup,NONE,3),"banked")&&
   !r->camouflage&&r->gear.record.camouflage==1,"camo deposit failed");
  size=gear_encode(&r->gear.record,bytes);
  CHECK(bytes[4]==4&&gear_decode(bytes,size,r->owner,&persisted)&&persisted.camouflage==1,"camo save did not round-trip");
  CHECK(strstr(extraction_apply_gear_action(r,unit_handles[0],r->gear.record.generation,_extraction_terminal_withdraw_powerup,NONE,3),"withdrawn")&&
   extraction_camouflage_use(player_handles[0],FALSE)&&extraction_camouflage_use(player_handles[0],TRUE)&&!r->camouflage,
   "camo withdrawal or consumption failed");
  CHECK(extraction_camouflage_collect(player_handles[0]),"second camo pickup failed");
  touch(0,0);escape(0);
  CHECK(r->gear.record.camouflage==1&&!r->camouflage&&!r->gear.record.escrow_camouflage,"escape lost or duplicated camo");
  CHECK(r->gear.record.overshields==1&&!r->overshields&&!r->gear.record.escrow_overshields,
   "unused charge was not recovered exactly once with escape escrow");
  extraction.survival=TRUE;
  CHECK(!extraction_overshield_preserve(unit_handles[0])&&!extraction_overshield_collect(player_handles[0]),
   "overshield feature escaped Extraction mode");
 } else if(!strcmp(case_name,"gear-deposit-one")) {
  long b;
  struct extraction_run *r;
  unsigned long generation;
  local_views=2;players[1].local_player_index=1;
  a=pickup(1,1);b=pickup(1,2);
  units[1].unit.grenade_counts[0]=2;
  touch(2,1);r=run(1);
  generation=r->gear.record.generation;
  for(i=0;i<_extraction_bank_select_deposit;i++)touch(2,1);
  input_queues[1].latched_control_flags=FLAG(_unit_control_integrated_light_bit);touch(2,1);
  CHECK(r->hud_bank.page==_extraction_bank_carried&&r->hud_bank.deposit_weapon==a,"terminal did not preview the actual carried weapon");
  fail_write=TRUE;touch(2,1);
  CHECK(weapon_try_and_get(a)&&weapon_try_and_get(b)&&r->gear.record.generation==generation,"failed save removed carried equipment");
  fail_write=FALSE;touch(2,1);
  CHECK(!weapon_try_and_get(a)&&weapon_try_and_get(b)&&units[1].unit.grenade_counts[0]==2&&r->gear.record.count==1,
   "depositing one weapon changed the rest of the kit");
  CHECK(strstr(extraction_apply_gear_action(r,unit_handles[1],r->gear.record.generation,_extraction_terminal_deposit_selected,a,NONE),
   "Carried weapon changed."),"stale weapon selection was accepted");
  input_queues[1].latched_control_flags=0;touch(2,1);
  input_queues[1].latched_control_flags=FLAG(_unit_control_integrated_light_bit);touch(2,1);
  CHECK(weapon_try_and_get(b)&&units[1].unit.grenade_counts[0]==1&&r->gear.record.count==1&&r->gear.record.grenades[0]==1,
   "depositing one grenade changed the rest of the kit");
 } else if(!strcmp(case_name,"deploy-unarmed")) {
  struct extraction_run *r;
  byte id[GEAR_ID_BYTES];
  touch(2,0);r=run(0);
  a=pickup(0,1);
  CHECK(strstr(extraction_apply_gear_action(r,unit_handles[0],r->gear.record.generation,
   _extraction_terminal_deploy_unarmed,NONE,NONE),"Deposit your carried weapons")&&
   weapon_try_and_get(a)&&r->gear.record.phase==_gear_idle,
   "unarmed deployment stripped carried gear or started reservation");
  units[0].unit.grenade_counts[0]=1;
  extraction_apply_gear_action(r,unit_handles[0],r->gear.record.generation,_extraction_terminal_deposit,NONE,NONE);
  CHECK(r->gear.record.count==1&&r->gear.record.grenades[0]==1,"test setup could not bank carried gear");
  memcpy(id,r->gear.record.items[0].id,sizeof(id));
  for(int armed=0;armed<2;armed++){
   unsigned long generation=r->gear.record.generation;
   publish_failure=TRUE;
   extraction_apply_gear_action(r,unit_handles[0],generation,
    armed?_extraction_terminal_deploy_one:_extraction_terminal_deploy_unarmed,NONE,NONE);
   CHECK(r->gear.record.phase==_gear_reserved&&r->gear.record.reserved_count==armed&&
    !control_updates[0]&&units[0].unit.weapon_object_indices[0]==NONE,"unconfirmed terminal issued equipment");
   advance(31);
   CHECK(r->gear.record.phase==_gear_reserved&&!control_updates[0],"outage advanced terminal");
   publish_failure=FALSE;advance(31);
   CHECK(r->phase==_extraction_hub&&r->gear.record.phase==_gear_idle&&!r->gear.pending&&
    r->gear.record.count==1&&r->gear.record.grenades[0]==1&&!memcmp(id,r->gear.record.items[0].id,sizeof(id)),
    "unissued terminal reservation stranded gear");
   CHECK(strstr(extraction_apply_gear_action(r,unit_handles[0],generation,
    _extraction_terminal_deploy_one,NONE,NONE),"Stash changed")&&!control_updates[0],"stale terminal request replayed");
  }
  CHECK(strstr(extraction_apply_gear_action(r,unit_handles[0],r->gear.record.generation,
   _extraction_terminal_deploy_unarmed,NONE,NONE),"Deployment started")&&
   r->phase==_extraction_deployed&&r->gear.record.count==1&&!r->gear.record.reserved_count&&
   r->gear.record.grenades[0]==1&&!memcmp(id,r->gear.record.items[0].id,sizeof(id))&&
   units[0].unit.weapon_object_indices[0]==NONE&&units[0].unit.weapon_object_indices[1]==NONE&&control_updates[0]==1,
   "unarmed deploy did not preserve the stash and use the authored switch");
 } else if(!strcmp(case_name,"deploy-one-reserve")||!strcmp(case_name,"deploy-two-reserves")) {
  short count=!strcmp(case_name,"deploy-one-reserve") ? 3 : 4;
  enum extraction_terminal_action deploy=count==3 ? _extraction_terminal_deploy_reserve_one : _extraction_terminal_deploy_reserve_two;
  struct extraction_run *r;
  byte kept[GEAR_ID_BYTES], reserve[GEAR_ID_BYTES];
  short slot;
  touch(2,0);r=run(0);
  CHECK(strstr(extraction_apply_gear_action(r,unit_handles[0],r->gear.record.generation,deploy,NONE,NONE),
   "Deployment did not start")&&r->gear.record.phase==_gear_idle,"reserve loadout dispatched without compatible banked gear");
  for(slot=0;slot<4;slot++) {
   a=pickup(0,slot%2+1);
   weapon_get(a)->weapon.magazines[0].rounds_loaded=(short)(slot+3);
  }
  extraction_apply_gear_action(r,unit_handles[0],r->gear.record.generation,_extraction_terminal_deposit,NONE,NONE);
  pickup(0,1);
  extraction_apply_gear_action(r,unit_handles[0],r->gear.record.generation,_extraction_terminal_deposit,NONE,NONE);
  CHECK(r->gear.record.count==5,"could not prepare stash for the reserve loadout");
  memcpy(kept,r->gear.record.items[4].id,sizeof(kept));
  memcpy(reserve,r->gear.record.items[0].id,sizeof(reserve));
  CHECK(strstr(extraction_apply_gear_action(r,unit_handles[0],r->gear.record.generation,
   count==3?_extraction_terminal_reserve_first:_extraction_terminal_reserve_second,0,NONE),"saved"),
   "reserve assignment failed");
  CHECK(strstr(extraction_apply_gear_action(r,unit_handles[0],r->gear.record.generation,deploy,NONE,NONE),
   "Deployment started")&&r->gear.record.reserved_count==count&&r->gear.record.count==5-count&&
   !memcmp(kept,r->gear.record.items[r->gear.record.count-1].id,sizeof(kept))&&
   !memcmp(reserve,r->gear.record.reserved[count-1].id,sizeof(reserve)),
   "reserve deploy moved the wrong gear or changed the untouched stash");
  for(slot=0;slot<count;slot++)CHECK(units[0].unit.weapon_object_indices[slot]!=NONE,"a reserved weapon missed a native slot");
  a=units[0].unit.weapon_object_indices[count-1];
  CHECK(weapon_get(a)->weapon.magazines[0].rounds_loaded==3,"reserve grant lost stored magazine");
  units[0].object.position.x=20.f;
  players[0].team_index=units[0].object.owner_team_index=_game_team_human;
  CHECK(strstr(extraction_terminal_apply(player_handles[0],unit_handles[0],NONE,r->gear.record.generation,
   _extraction_terminal_field_weapon,a,NONE),"selected")&&units[0].unit.desired_weapon_index==count-1,
   "Field Kit could not switch to the reserve weapon");
  escape(0);
  CHECK(r->phase==_extraction_returned&&r->gear.record.count==5&&!r->gear.record.reserved_count,
   "return settlement lost or duplicated reserve gear");
 } else if(!strcmp(case_name,"deploy-one")) {
  struct extraction_run *r;
  byte id[GEAR_ID_BYTES];
  touch(2,0);r=run(0);
  CHECK(strstr(extraction_apply_gear_action(r,unit_handles[0],r->gear.record.generation,
   _extraction_terminal_deploy_one,NONE,NONE),"Deployment did not start")&&
   r->gear.record.phase==_gear_idle,"one-weapon deploy started without a compatible kit");
  a=pickup(0,1);pickup(0,2);
  CHECK(strstr(extraction_apply_gear_action(r,unit_handles[0],r->gear.record.generation,
   _extraction_terminal_deploy_one,NONE,NONE),"Deposit your carried weapons")&&weapon_try_and_get(a)&&
   r->gear.record.phase==_gear_idle,"one-weapon deploy replaced carried equipment without deposit");
  weapon_get(a)->weapon.magazines[0].rounds_loaded=3;
  extraction_apply_gear_action(r,unit_handles[0],r->gear.record.generation,_extraction_terminal_deposit,NONE,NONE);
  CHECK(r->gear.record.count==2,"test could not bank both weapons");
  memcpy(id,r->gear.record.items[1].id,sizeof(id));
  CHECK(strstr(extraction_apply_gear_action(r,unit_handles[0],r->gear.record.generation,
   _extraction_terminal_deploy_one,NONE,NONE),"Deployment started")&&
   r->phase==_extraction_deployed&&r->gear.record.count==1&&r->gear.record.reserved_count==1&&
   !memcmp(id,r->gear.record.items[0].id,sizeof(id))&&control_updates[0]==1&&
   units[0].unit.weapon_object_indices[0]!=NONE&&units[0].unit.weapon_object_indices[1]==NONE&&
   weapon_get(units[0].unit.weapon_object_indices[0])->weapon.magazines[0].rounds_loaded==3,
   "one-weapon deploy did not preserve the second weapon and the issued magazine");
 } else if(!strcmp(case_name,"gear-bank-ammo")) {
  touch(0,0);pickup(0,1);escape(0);
  struct extraction_run *r=run(0);
  struct extraction_terminal_view view={0};
  players[0].action_result=_player_action_result_touch_device;
  players[0].action_object_index=control_handles[2];
  unsigned long generation=r->gear.record.generation,credits=r->gear.record.credits;
#define AMMO_ACTION(action) extraction_terminal_apply(player_handles[0],unit_handles[0],control_handles[2],generation,action,0,NONE)
  CHECK(extraction_terminal_read(player_handles[0],unit_handles[0],control_handles[2],&view)&&
   view.items[0].can_bank_ammo&&!view.items[0].can_refill_ammo,"bank not offered at HQ");
  fail_write=TRUE;
  CHECK(strstr(AMMO_ACTION(_extraction_terminal_bank_ammo),"No spare")&&r->gear.record.generation==generation&&
   !r->gear.record.ammo_count&&r->gear.record.items[0].equipment.rounds_reserve[0]==63,"save failure lost rounds");
  fail_write=FALSE;
  CHECK(strstr(AMMO_ACTION(_extraction_terminal_bank_ammo),"banked"),"bank failed");
  CHECK(strstr(AMMO_ACTION(_extraction_terminal_refill_ammo),"changed"),"stale refill");
  CHECK(extraction_terminal_read(player_handles[0],unit_handles[0],control_handles[2],&view)&&
   view.items[0].loose_rounds==63&&view.items[0].loaded==7&&!view.items[0].spare&&
   !view.items[0].can_bank_ammo&&view.items[0].can_refill_ammo,"ammo readback");
  generation=r->gear.record.generation;
  CHECK(strstr(AMMO_ACTION(_extraction_terminal_refill_ammo),"refilled")&&!r->gear.record.ammo_count&&
   r->gear.record.credits==credits,"reserve refill");
  generation=r->gear.record.generation;
  AMMO_ACTION(_extraction_terminal_withdraw);
  a=units[0].unit.weapon_object_indices[0];
  CHECK(a!=NONE&&weapon_get(a)->weapon.magazines[0].rounds_loaded==7&&weapon_get(a)->weapon.magazines[0].rounds_total==63,"native reissue lost ammo");
#undef AMMO_ACTION
 } else if(!strcmp(case_name,"gear-bank-sale")) {
  touch(0,0);pickup(0,1);escape(0);
  CHECK(run(0)->gear.record.count==1&&run(0)->gear.record.items[0].recovered,"escape did not supply a sellable weapon");
  units[0].unit.control_flags=FLAG(_unit_control_crouch_modifier_bit);
  input_queues[0].latched_control_flags=FLAG(_unit_control_integrated_light_bit);touch(2,0);
  units[0].unit.control_flags=0;input_queues[0].latched_control_flags=0;touch(2,0);
  units[0].unit.control_flags=FLAG(_unit_control_crouch_modifier_bit);
  input_queues[0].latched_control_flags=FLAG(_unit_control_integrated_light_bit);touch(2,0);
  CHECK(run(0)->gear_sale_at&&run(0)->gear.record.credits==GEAR_EXTRACTION_CREDITS,"sale preview spent the weapon");
  touch(2,0);
  CHECK(run(0)->gear.record.count==1,"quick repeat bypassed sale confirmation delay");
  units[0].unit.control_flags=0;input_queues[0].latched_control_flags=0;touch(2,0);
  CHECK(!run(0)->gear_sale_at&&run(0)->gear.record.count==1,"cancelling removed gear");
  units[0].unit.control_flags=FLAG(_unit_control_crouch_modifier_bit);
  input_queues[0].latched_control_flags=FLAG(_unit_control_integrated_light_bit);touch(2,0);
  advance(31);touch(2,0);
  CHECK(!run(0)->gear.record.count&&run(0)->gear.record.credits==GEAR_EXTRACTION_CREDITS+GEAR_WEAPON_SALE_CREDITS,
   "confirmed terminal sale did not exchange exactly one weapon");
 } else if(!strcmp(case_name,"gear-bank")) {
  byte rifle[GEAR_ID_BYTES],pistol[GEAR_ID_BYTES];unsigned long generation;
  a=pickup(0,1);pickup(0,2);weapon_get(a)->weapon.magazines[0].rounds_loaded=3;
  units[0].unit.grenade_counts[1]=2;
  units[0].unit.control_flags=FLAG(_unit_control_crouch_modifier_bit);
  input_queues[0].latched_control_flags=FLAG(_unit_control_weapon_reload_bit);touch(2,0);
  CHECK(run(0)->gear_browser&&!run(0)->gear_page,"gear bank did not open from Loadout");
  input_queues[0].latched_control_flags=0;fail_write=TRUE;touch(2,0);
  CHECK(weapon_try_and_get(a)&&!run(0)->gear.record.count&&units[0].unit.grenade_counts[1]==2,
   "failed deposit removed live equipment");
  fail_write=FALSE;publish_failure=TRUE;touch(2,0);
  CHECK(!weapon_try_and_get(a)&&run(0)->gear.record.count==2&&run(0)->gear.pending&&
   !units[0].unit.grenade_counts[1]&&run(0)->gear.record.grenades[1]==2,
   "published deposit did not consume the exact carried inventory");
  publish_failure=FALSE;generation=run(0)->gear.record.generation;touch(2,0);
  CHECK(run(0)->gear.record.generation==generation&&!run(0)->gear.pending,"deposit retry duplicated equipment");
  memcpy(rifle,run(0)->gear.record.items[0].id,sizeof(rifle));
  memcpy(pistol,run(0)->gear.record.items[1].id,sizeof(pistol));
  units[0].unit.control_flags=0;touch(2,0);
  input_queues[0].latched_control_flags=FLAG(_unit_control_weapon_reload_bit);fail_write=TRUE;touch(2,0);
  CHECK(units[0].unit.weapon_object_indices[0]==NONE&&run(0)->gear.record.count==2,
   "failed withdrawal leaked its provisional weapon");
  fail_write=FALSE;touch(2,0);
  a=units[0].unit.weapon_object_indices[0];
  CHECK(a!=NONE&&weapon_get(a)->weapon.magazines[0].rounds_loaded==3&&
   run(0)->gear.record.count==1&&!memcmp(run(0)->gear.record.items[0].id,pistol,sizeof(pistol)),
   "weapon withdrawal changed ammunition or wrong bank entry");
  input_queues[0].latched_control_flags=0;
  touch(2,0);touch(2,0);touch(2,0); /* one weapon, frag, then plasma */
  input_queues[0].latched_control_flags=FLAG(_unit_control_weapon_reload_bit);touch(2,0);
  CHECK(units[0].unit.grenade_counts[1]==1&&run(0)->gear.record.grenades[1]==1,"grenade withdrawal did not conserve quantity");
  input_queues[0].latched_control_flags=0;touch(2,0);
  units[0].unit.control_flags=FLAG(_unit_control_crouch_modifier_bit);touch(2,0);
  CHECK(!weapon_try_and_get(a)&&run(0)->gear.record.count==2&&
   !memcmp(run(0)->gear.record.items[1].id,rifle,sizeof(rifle))&&run(0)->gear.record.grenades[1]==2,
   "redeposit changed weapon identity or grenade count");
  units[0].unit.control_flags=0;touch(2,0);touch(2,0);
  units[0].unit.control_flags=FLAG(_unit_control_crouch_modifier_bit);touch(2,0);
  CHECK(!memcmp(run(0)->gear.record.items[0].id,rifle,sizeof(rifle)),"highlighted weapon was not saved as first");
  units[0].unit.control_flags=0;extraction_reset();advance(1);touch(0,0);
  CHECK(run(0)->gear.record.reserved_count==2&&!memcmp(run(0)->gear.record.reserved[0].id,rifle,sizeof(rifle))&&
   weapon_get(units[0].unit.weapon_object_indices[0])->weapon.magazines[0].rounds_loaded==3,
   "new session did not deploy the saved selection and ammunition");
 } else if(!strcmp(case_name,"loadout-choice")) {
  struct game_modes_inventory chosen;
  unsigned long generation;
  touch(0,0);pickup(0,1);pickup(0,2);escape(0);
  touch(2,0);generation=run(0)->gear.record.generation;publish_failure=TRUE;touch(2,0);
  CHECK(run(0)->gear.pending && run(0)->blocked && run(0)->gear.record.generation==generation+1,
   "terminal forgot an uncertain saved choice");
  publish_failure=FALSE;touch(2,0);
  CHECK(!run(0)->gear.pending && !run(0)->blocked && run(0)->gear.record.generation==generation+1,
   "terminal retry advanced the pair again or retained its error");
  extraction_reset();advance(1);touch(2,0);
  CHECK(gear_loadout(&run(0)->gear,&chosen,TRUE) && chosen.weapon_count==2 &&
   !strcmp(chosen.weapons[0].tag_path,"weapons\\pistol\\pistol"),"reopened hub lost selected primary");
  touch(0,0);a=units[0].unit.weapon_object_indices[0];
  CHECK(weapon_get(a)->definition_index==2,"deployment ignored the saved primary");
  weapon_get(a)->weapon.magazines[0].rounds_loaded=3;escape(0);extraction_reset();advance(1);touch(0,0);
  CHECK(weapon_get(units[0].unit.weapon_object_indices[0])->definition_index==2 &&
   weapon_get(units[0].unit.weapon_object_indices[0])->weapon.magazines[0].rounds_loaded==3,
   "recovery/redeployment changed chosen primary or ammunition");
  escape(0);extraction_reset();enabled=FALSE;director=TRUE;
  firefight.enabled=firefight.gear=TRUE;firefight.phase=1;advance(1);
  CHECK(run(0)->phase==_extraction_deployed &&
   weapon_get(units[0].unit.weapon_object_indices[0])->definition_index==2 &&
   weapon_get(units[0].unit.weapon_object_indices[0])->weapon.magazines[0].rounds_loaded==3,
   "finite Survival did not reuse the same owner's saved Extraction choice");
 } else if(!strcmp(case_name,"loop")) {
  touch(0,0); touch(0,1); CHECK(run(0)->phase==_extraction_deployed && run(1)->phase==_extraction_deployed,"players not deployed");
  a=pickup(0,1); pickup(1,2); units[0].unit.grenade_counts[1]=2; escape(0); escape(1);
  CHECK(!weapon_try_and_get(a) && run(0)->gear.record.count==1 && run(1)->gear.record.count==1,"escape not consumed/owner isolated");
  touch(2,0); touch(0,0); CHECK(run(0)->gear.record.count==0 && run(0)->gear.record.reserved_count==1,"redeploy did not reserve");
  a=units[0].unit.weapon_object_indices[0]; CHECK(weapon_get(a)->weapon.magazines[0].rounds_loaded==7 &&
   weapon_get(a)->weapon.magazines[0].rounds_total==63 && weapon_get(a)->weapon.age==.25f && units[0].unit.grenade_counts[1]==2,"redeploy changed quantities");
  units[0].object.damage_flags=1; advance(1);
  CHECK(run(0)->phase==_extraction_lost && !run(0)->gear.record.reserved_count && !run(0)->gear.record.count && run(1)->gear.record.count==1,"death loss affected another stash");
  units[1].object.damage_flags=1;
  CHECK(extraction_respawn_after_loss() && respawns==1,"team wipe did not use hub respawn");
  units[1].object.damage_flags=0;
  extraction_reset(); advance(1); touch(2,1); CHECK(run(1)->gear.record.count==1,"successful remote stash not persistent");
  CHECK(local_notices && remote_notices,"missing player reports");
 } else if(!strcmp(case_name,"transfer")) {
  byte item_id[GEAR_ID_BYTES];
  touch(0,0); touch(0,1); pickup(0,1); escape(0);
  memcpy(item_id,run(0)->gear.record.items[0].id,sizeof(item_id));
  touch(0,0); a=units[0].unit.weapon_object_indices[0];
  /* A stale former owner's slot is never a salvage claim. */
  CHECK(unit_drop_weapon(unit_handles[0],a) && unit_add_weapon_to_inventory(unit_handles[1],a,0),"transfer failed");
  units[0].unit.weapon_object_indices[0]=a;
  { struct game_modes_inventory captured; CHECK(!game_modes_inventory_capture(player_handles[0],&captured),"stale owner recovered shared loot"); }
  units[0].unit.weapon_object_indices[0]=NONE; units[0].object.damage_flags=1; advance(1); escape(1);
  CHECK(run(1)->gear.record.count==1 && !run(0)->gear.record.count && !weapon_try_and_get(a) &&
   !memcmp(item_id,run(1)->gear.record.items[0].id,sizeof(item_id)),"shared loot banked twice or lost transfer identity");
 } else if(!strcmp(case_name,"disconnect")) {
  touch(0,1); pickup(1,2); escape(1); touch(0,1);
  CHECK(run(1)->gear.record.reserved_count==1,"remote gear not at risk");
  players[1].quit_out_of_game=TRUE; advance(1);
  CHECK(run(1)->player==NONE && !run(1)->gear.opened,"departed player retained stash lock");
  player_handles[1]=0x20001; units[1].unit.player_index=player_handles[1];
  players[1].quit_out_of_game=FALSE; advance(1); touch(2,1);
  CHECK(run(1)->player==0x20001 && run(1)->phase==_extraction_hub &&
   !run(1)->gear.record.count && !run(1)->gear.record.reserved_count,"recycled player inherited abandoned rewards");
 } else if(!strcmp(case_name,"grant-failure")||!strcmp(case_name,"shared-cache-failure")) {
  touch(0,0); pickup(0,1); pickup(0,2); escape(0);
  if(!strcmp(case_name,"shared-cache-failure")) {
   extraction_reset();map="rebuilt@ce";checksum++;shared_cache=TRUE;advance(1);
  }
  a=pickup(0,1); before=weapon_count;
  fail_allocate=2; touch(0,0);
  CHECK(run(0)->gear.record.count==2 && !run(0)->gear.record.reserved_count && units[0].unit.weapon_object_indices[0]==a,"allocation failure lost stash or carried gear");
  CHECK(!weapon_try_and_get(0x10020+before),"partial allocation survived refund");
  before=weapon_count; fail_attach=2; touch(0,0);
  CHECK(run(0)->gear.record.count==2 && !run(0)->gear.record.reserved_count && weapon_get(a)->object.parent_object_index==NONE,"failed grant destroyed carried loot");
  CHECK(!weapon_try_and_get(0x10020+before) && !weapon_try_and_get(0x10021+before),"partial attachment survived refund");
  touch(0,0); CHECK(run(0)->phase==_extraction_deployed && run(0)->gear.record.reserved_count==2,"grant retry failed");
 } else if(!strcmp(case_name,"restore")) {
  touch(0,0); a=pickup(0,1); escape(0); extraction_restored(); advance(1); touch(0,0);
  CHECK(extraction.suspended && !run(0)->gear.opened,"saved world reopened bank");
  extraction_reset(); advance(1); touch(2,0); CHECK(run(0)->gear.record.count==1,"fresh map lost escaped gear");
 } else if(!strcmp(case_name,"pending")) {
  touch(0,0); a=pickup(0,1); units[0].object.position.x=20; touch(1,0); advance(300);
  fail_write=TRUE; units[0].object.position.x=0; advance(1);
  CHECK(run(0)->phase==_extraction_ready && weapon_try_and_get(a),"failed escrow consumed gear");
  fail_write=FALSE; publish_failure=TRUE; advance(30);
  CHECK(run(0)->phase==_extraction_settling && !weapon_try_and_get(a),"published uncertain escrow not consumed");
  publish_failure=FALSE; advance(30); CHECK(run(0)->phase==_extraction_returned && run(0)->gear.record.count==1,"durable retry failed");
  advance(60); CHECK(run(0)->gear.record.count==1,"settlement replay duplicated gear");
 } else return 2;
 extraction_reset(); return 0;
}
