/* Actual pursuit over bounded native-world adapters. This is not played AI. */
#include "harness.h"
#include <limits.h>
#include "types.inc"
#define SHORT_MAX SHRT_MAX
#define MAX(a,b) ((a)>(b)?(a):(b))
#define NUMBEROF(a) (sizeof(a)/sizeof((a)[0]))
#define VALID_INDEX(i,n) ((unsigned)(i)<(unsigned)(n))
#define TICKS_PER_SECOND 30
#define platform_log(...) ((void)0)

struct unit_datum {
 long definition_index;
 struct { real_point3d position; long parent_object_index; unsigned long damage_flags; short owner_team_index, type;long flags;struct {float k;} up; } object;
 struct { long actor_index,swarm_actor_index,player_index;unsigned long flags;short feign_death_timer,parent_seat_index; } unit;
};
struct actor_datum {
 struct { boolean active,swarm,encounterless,force_active;long variant_definition_index;short team_index;long next_actor_index; } meta;
 struct { boolean defending; } external_orders;
 struct { boolean currently_defending,forced_to_charge; } emotions;
 struct { short artificial_combat_status; } state;
 struct { long target_prop_index;short target_type; } target;
 struct { struct { struct { boolean valid; } path; } path; } control;
};
struct prop_datum { short state;long parent_prop_index;boolean enemy,ally,preferred_target;short ineffability; };
struct player_datum { short team_index;long unit_index;boolean quit_out_of_game;struct {short kills[1];} statistics;
 short local_player_index;struct {short machine_index,controller_index;} network_player_data; };
struct data_iterator { short next;long datum_index; };
static struct unit_datum self,units[2];
static struct actor_datum actor, drop[64];
static struct prop_datum props[2];
static struct player_datum players[2];
static long const handles[2]={0x20010,0x20011};
static long owners[2]={0x10000,0x10001};
static void *player_data;
static long requested=NONE;
static int requests,moves,effects;
static struct unit_datum children[96];
static long child_handles[96];
static int child_count;
static boolean ship_missing;

static int roster_scans;
static void data_iterator_new(struct data_iterator *it,void *data) {roster_scans++;it->next=0;}
static void *data_iterator_next(struct data_iterator *it) {
 short index=it->next++;
 if(index>=2)return NULL;
 it->datum_index=owners[index];return &players[index];
}
static struct unit_datum *unit_get(long handle) {
 short index;
 if(handle==0x20000)return ship_missing?NULL:&self;
 for(index=0;index<2;index++)if(handle==handles[index])return &units[index];
 for(index=0;index<child_count;index++)if(handle==child_handles[index])return &children[index];
 return NULL;
}
static void *object_try_and_get_and_verify_type(long handle,long mask) {return unit_get(handle);}
#define HALO_PORT_MAXIMUM_NETWORK_PLAYERS 2
static void object_get_origin(long handle,real_point3d *position) {
 struct unit_datum *unit=unit_get(handle);
 *position=unit->object.position;
 if(unit->object.parent_object_index==0x30001)position->x+=100.f;
}
static struct actor_datum *actor_get(long handle) {if(VALID_INDEX(handle,64))return &drop[handle];CHECK(handle==0x30000,"invalid actor");return &actor;}
/* Native hostility is directional; body ownership and the AI's team differ. */
static boolean game_team_is_enemy(short ours,short theirs) {
 return (ours==2&&theirs!=2&&theirs!=3)||(ours==_game_team_player&&theirs==_game_team_covenant);
}
static real distance_squared3d(real_point3d const *a,real_point3d const *b) {
 real x=a->x-b->x,y=a->y-b->y,z=a->z-b->z;return x*x+y*y+z*z;
}
static long prop_get_base_by_unit_index(long ai,long target,boolean create,boolean update) {
 requests++;requested=target;return target==handles[0]?10:11;
}
static struct prop_datum *prop_try_and_get(long handle) {return handle==10?&props[0]:handle==11?&props[1]:NULL;}
static void actor_handle_unit_effect(long ai,long prop,short effect) {CHECK(effect==3,"wrong native sight effect");effects++;}
static void actor_move_to_prop(long ai,long prop,real radius) {moves++;}
static void actor_move_to_point(long ai,real_point3d const *point,long a,long b) {moves++;}
#include "under_test.inc"

static struct {
 boolean enabled,script_owner_checked,scripted_extras;short phase,unit_count,lives,waves_per_round,rounds_per_set;long wave,wave_limit,score,deadline,next_spawn;
 long respawn_players[2];
 short active_limit,spawn_interval,queued,dispatched,points_per_kill;
 short initial_enemies,wave_growth;
 short team,leader,leader_every,mix,source_count,origin_mode,retry_origin;
 struct firefight_source sources[4],flood_starts[4];
 short flood_start_count;
 boolean require_airlift;
 boolean spawn_blocked;
 char spawn_encounter[32];
 real_point3d origin;
 real facing;
 long spawn_start;
 short spawn_bsp;
 struct firefight_drop drop[2];
 boolean victory;
 long wipe_deadline,status_deadline;
 char last_status[128];
 long units[FIREFIGHT_MAX_TRACKED_ENEMIES],last_damage_player[FIREFIGHT_MAX_TRACKED_ENEMIES];
 boolean killed[FIREFIGHT_MAX_TRACKED_ENEMIES];
} firefight;
struct tag_block {long count;void *data;};
struct unit_definition {struct {struct tag_block seats;unsigned long flags;struct {long index;} spawned_actor_variant;short spawn_actor_upper_bound;} unit;};
static struct unit_definition definitions[2];
static int wakes,notices,garbage_releases;
static long garbage_unit;
static boolean garbage_value;
static boolean coop_enemies_firefight_active(void) {return firefight.enabled&&firefight.phase!=0;}
static struct unit_definition *unit_definition_get(long definition) {return &definitions[definition];}
static long clock_tick=100;
static long game_time_get(void) {return clock_tick;}
static void firefight_notice(char const *text) {notices++;}
static void firefight_wake_unit(long unit,long ai,short team) {
 CHECK(unit_get(unit)&&ai==0x30000&&team==_game_team_covenant,"invalid native child activation");wakes++;
}
static struct player_datum *player_try_and_get(long player) {
 for(int i=0;i<2;i++)if(player==owners[i])return &players[i];return NULL;
}
static void object_set_garbage(long unit,boolean value) {garbage_unit=unit;garbage_value=value;if(value)garbage_releases++;}
static boolean block_spawn;
static int placement_case,shuttle,created;
static long board_shuttle(short n);
static boolean firefight_place_biped(long unit,real_point3d const *spot,real_point3d const *players,short count);
static long firefight_spawn(short n) {
 if(shuttle)return board_shuttle(n);
 if(placement_case){
  real_point3d players[2]={{0,0,0},{10,0,0}},spot={5,0,0};
  return firefight_place_biped(0x20000,&spot,players,2)?0x20000:NONE;
 }
 if(block_spawn){firefight.spawn_blocked=TRUE;return NONE;}return n==4?NONE:100+n;}
static int riders,hover,playing,departed,unloaded,deleted,full_threads,attempts;
static short missing_leg;
enum {_unit_seat_driver_bit=2, _unit_seat_gunner_bit=3,
      _scenario_object_placement_not_automatic_bit=0, VEHICLE_DEFINITION_TAG=1};
struct unit_seat {unsigned flags;char label[32];};
struct scenario_object_name {short runtime_object_type, runtime_scenario_datum_index;};
struct scenario_object_datum {short name_index, palette_entry_index, placement_flags;};
struct scenario_object_palette_entry {struct {long index;} reference;};
struct scenario {struct tag_block object_names,ai_encounters;};
struct encounter_definition {char name[32];short manual_structure_bsp_reference_index,runtime_structure_bsp_reference_index;struct tag_block squads;};
struct squad_definition {struct tag_block starting_locations;};
struct actor_starting_location {real_point3d position;real facing;};
struct location {short cluster_index;};
static short active_bsp=2;
static short global_structure_bsp_index_get(void){return active_bsp;}
static boolean valid_real_point3d(real_point3d const *p){return p->x>=0;}
static boolean valid_real(real v){return v>=0;}
static long scenario_leaf_index_from_point(real_point3d const *p){return p->x==11?NONE:0;}
static void scenario_location_from_point(struct location *loc,real_point3d const *p){loc->cluster_index=p->x==12?NONE:1;}
static struct scenario_object_name names[3]={{0},{_object_type_vehicle,0},{_object_type_vehicle,1}};
static struct scenario_object_datum placements[2]={{1,0,1},{2,0,1}};
static struct scenario_object_palette_entry entry={{1}};
static struct unit_seat seats[3]={{FLAG(_unit_seat_driver_bit)},{FLAG(_unit_seat_gunner_bit)},{0}};
static struct scenario fixture={{3,names},{0,NULL}};
static struct tag_block placement_block={2,placements},palette_block={1,&entry};
static boolean incompatible;
static short absent;
static struct scenario *global_scenario_get(void){return &fixture;}
static struct tag_block *scenario_get_object_type_scenario_datums(struct scenario *s,short type,long *size){
 *size=sizeof(*placements);return &placement_block;
}
static struct tag_block *scenario_get_object_type_scenario_palette(struct scenario *s,short type){return &palette_block;}
#define TAG_BLOCK_GET_ELEMENT(block,i,type) (((type *)(block)->data)+(i))
static void *tag_block_get_element_with_size(struct tag_block *b,long i,long n){return (char *)b->data+i*n;}
static char const *tag_get_name(long id);
static long tag_loaded(long type,char const *name){return 1;}
static boolean vehicle_definition_supports_hover(long id){return !incompatible;}
#define vehicle_definition_get unit_definition_get
#ifndef MIN
#define MIN(a,b) ((a)<(b)?(a):(b))
#endif
#ifndef PIN
#define PIN(n,a,b) MAX((a),MIN((b),(n)))
#endif
static short scenario_object_name_index_from_string(void *scenario,char const *name){
 short index=!strcmp(name,"ff_pelican")?1:!strcmp(name,"ff_spirit")?2:NONE;
 return index==absent?NONE:index;
}
static long object_index_from_name_index(short name){return name==2&&riders?0x20000:NONE;}
static short firefight_recording(char const *name){
 return !strcmp(name,"ff_pelican_in")?1:!strcmp(name,"ff_pelican_out")?2:
  !strcmp(name,"ff_spirit_in")?3:!strcmp(name,"ff_spirit_out")?4:NONE;
}
static boolean recorded_animation_can_play(short index){return index!=NONE&&index!=missing_leg;}
static boolean firefight_drop_has_riders(long ship){CHECK(!ship_missing,"checked seats on a lost ship");return riders;}
static void vehicle_hover(long ship,boolean value){hover=value;}
static boolean vehicle_is_hovering(long ship){return hover;}
static boolean recorded_animation_play_and_hover(long ship,short path){attempts++;if(full_threads)return FALSE;return playing=(path==(shuttle==1?1:3));}
static boolean recorded_animation_play(long ship,short path){attempts++;if(full_threads)return FALSE;return playing=departed=(path==(shuttle==1?2:4));}
static long recorded_animation_get_time_left(long ship){return 120;}
static boolean recorded_animation_has_thread(long ship){return playing;}
static int released;
static void unit_exit_seat_end(long rider){
 if(rider==handles[1])released++;
 if(rider==handles[0]){
  CHECK(!ship_missing&&units[0].unit.player_index==NONE,"unsafe wreck ejection");
  units[0].object.parent_object_index=NONE;units[0].unit.parent_seat_index=NONE;
  riders--;released++;
 }
}
static void unit_scripting_exit_vehicle(long rider){
 if(shuttle){
  struct unit_datum *body=unit_get(rider);
  CHECK(body->unit.parent_seat_index==2&&hover&&!playing,"unsafe shuttle exit");
  body->object.parent_object_index=body->unit.parent_seat_index=NONE;
  riders--;unloaded++;
 }else if(rider==handles[0])unloaded++;
}
static void object_delete(long ship){deleted++;}
static boolean biped_fix_position(long unit,long ignored,real_point3d const *spot,real_point3d *final,
 real radius,boolean below,boolean stationary,boolean multiplier){
 CHECK(unit==0x20000&&ignored==NONE&&!final&&radius==1&&below&&!stationary&&!multiplier,"placement flags");
 if(placement_case==1)return FALSE;
 self.object.position=*spot;
 if(placement_case==2)self.object.position.x=7;
 return TRUE;
}
static long object_new_by_name(short name){
 CHECK(name==shuttle&&created==deleted&&!riders,"overlapping or wrong aircraft");
 created++;return 0x20000;
}
static boolean vehicle_is_human_plane(long ship){return ship==0x20000;}
enum {_vehicle_seat_desire_not_driver,_vehicle_seat_desire_driver,_vehicle_seat_desire_gunner,_vehicle_seat_desire_passenger,NUMBER_OF_VEHICLE_SEAT_DESIRE_TYPES};
static boolean unit_seat_filled(long ship,short seat){return seat==2&&riders;}
#define csstrlen strlen
#define csstrcpy strcpy
#define strlwr(s) ((void)0)
#include "seats.inc"
#undef strlwr
#undef csstrcpy
#undef csstrlen
#include "children.inc"
static long board_shuttle(short n){
 short available[16],count=firefight_drop_seats(&firefight.drop[shuttle-1],shuttle-1,available);
 if(!count){firefight.spawn_blocked=TRUE;return NONE;}
 CHECK(n<2&&count==1&&available[0]==2&&!riders,"invalid passenger allocation");
 units[n].unit.player_index=NONE;
 units[n].unit.parent_seat_index=available[0];
 units[n].object.parent_object_index=0x20000;
 riders++;return handles[n];
}

static boolean fixture_server, fixture_multiplayer, fixture_coop, fixture_authored;
static int multiplayer_ends, coop_ends;
enum { _game_connection_local = 0, _game_connection_network_server = 1, _game_connection_network_client = 2, game_engine_slayer = 3 };
static boolean fixture_client;
static void *global_network_game_server_get(void) { return fixture_server ? &fixture_server : NULL; }
static short game_connection(void) { return fixture_client ? _game_connection_network_client : (fixture_server ? _game_connection_network_server : 0); }
static boolean game_engine_running(void) { return fixture_multiplayer; }
static struct game_variant {
 long game_engine_index;
 struct {struct {boolean kill_in_order;} slayer;} game_engine_variant;
} variant;
static long score;
static boolean game_engine_can_score(void) { return !multiplayer_ends; }
static struct game_variant *game_engine_get_variant(void) { return &variant; }
static int reads, directed;
static boolean ai_standard_zombie(long id) {reads++;return id==11;}
static struct {long first_encounterless_actor_index;} ai_state;
#define ai_globals (&ai_state)
static void coop_enemies_direct_pursuer(long index,boolean wake) {
 CHECK(!wake&&drop[index].meta.active&&drop[index].meta.variant_definition_index==11,"wrong actor");
 directed++;
}
#include "drop.inc"
#define HALO_GAME_BROWSER 1
#define DELTA_WIRE_PLAYER_ID_SIZE 16
#define _slayer_maximum_players 2
#define player_get player_try_and_get
#define csmemset memset
struct delta_peer_identity {unsigned char account[16];boolean bound;};
static struct delta_peer_identity proof;
static int identity_reads;
static boolean team_game;
static boolean game_engine_has_teams(void){return team_game;}
static long distributed_player_machine(short slot){return slot;}
static int delta_peer_game_player_identity(int machine,int controller,struct delta_peer_identity *id){
 if(controller!=1||machine<0)return 0;
 ++identity_reads;*id=proof;return 1;
}
static struct {long team_score[2],individual_score[2];} slayer_globals;
static void slayer_engine_adjust_score(long player,long change) {
 int slot=DATUM_INDEX_TO_ABSOLUTE_INDEX(player);
 slayer_globals.individual_score[slot]+=change;
 slayer_globals.team_score[players[slot].team_index]+=change;
 score+=change;
}
#include "recovery.inc"
#define _object_type_biped 1
static boolean custom_score;
#define _game_mode_none 0
static short mode_override;
static short game_modes_mode(void) {return mode_override;}
static short hs_find_script_by_name(char const *name) {return custom_score&&!strcmp(name,"gs_survival_score")?0:NONE;}
#ifdef _WIN32
#define csstrcasecmp _stricmp
#else
#include <strings.h>
#define csstrcasecmp strcasecmp
#endif
static char const *tag_get_name(long id) {
 switch(id) {
 case 12:return "mgm\\fonzie\\sparky\\tags\\zombies\\evolved zombie orig";
 case 13:return "mgm\\fonzie\\sparky\\tags\\alpha zombieorigshot";
 case 14:return "mgm\\fonzie\\sparky\\tags\\alpha zombieorig";
 case 15:return "mgm\\fonzie\\sparky\\tags\\zombies\\alpha zombieorig";
 default:return "unrelated\\zombie";
 }
}
#include "survival.inc"
static boolean network_coop_active(void) { return fixture_coop; }
static char const *coop_enemies_authored_round(void) { return fixture_authored ? "gs_firefight" : NULL; }
static void game_engine_end_game(void) { multiplayer_ends++; }
static void main_won_map(void) { coop_ends++; }
#include "authored_finish.inc"
enum { _coop_enemies_none = 0 };
static struct {short mode, local_service_scale;} coop_enemies;
static boolean coop_enemies_host(void) {return fixture_server;}
static boolean coop_enemies_local_campaign(void) {return !fixture_multiplayer;}
#include "extra_policy.inc"
static float hold_wave;
static int resupplies;
static boolean device_group_find_named(char const *name,short *out) {*out=!strcmp(name,"gs_ff_hold")?1:NONE;return TRUE;}
static float device_group_get_value(short group) {CHECK(group==1,"unexpected group");return hold_wave;}
static void device_group_set_actual_value(short group,float value) {CHECK(FALSE,"wrote absent output");}
static boolean firefight_prepare(void) {return TRUE;}
static boolean firefight_check_defeat(long now) {return FALSE;}
static void firefight_try_evacuation(long now) {}
static void firefight_equipment_reports(void) {}
static void firefight_resupply_players(void) {resupplies++;}
static boolean settlement_wait;
static boolean extraction_survival_settlement_pending(void) {return settlement_wait;}
#ifndef PIN
#define PIN(n,a,b) MAX((a),MIN((b),(n)))
#endif
#ifndef MIN
#define MIN(a,b) ((a)<(b)?(a):(b))
#endif
#ifndef csmemset
#define csmemset memset
#endif
#include "director.inc"

static void child_setup(void) {
 firefight.enabled=TRUE;firefight.phase=2;firefight.wave=1;firefight.lives=1;
 definitions[1].unit.flags=FLAG(_unit_is_destroyed_after_dying_bit);
 definitions[1].unit.spawned_actor_variant.index=10;definitions[1].unit.spawn_actor_upper_bound=4;
 child_count=96;
 for(int i=0;i<child_count;i++) {
  child_handles[i]=0x70000+i;children[i].unit.player_index=NONE;
  children[i].unit.actor_index=0x30000;children[i].unit.swarm_actor_index=NONE;
  children[i].object.owner_team_index=_game_team_covenant;
 }
 self.definition_index=1;self.unit.player_index=NONE;
 self.unit.actor_index=self.unit.swarm_actor_index=NONE;self.object.damage_flags=FLAG(_object_dead_bit);
 firefight.units[0]=0x20000;firefight.unit_count=FIREFIGHT_MAX_TRACKED_ENEMIES;
 for(int i=1;i<firefight.unit_count;i++)firefight.units[i]=child_handles[i-1];
 for(int i=0;i<firefight.unit_count;i++)firefight.last_damage_player[i]=NONE;
 firefight.last_damage_player[0]=owners[0];coop_enemies_firefight_enemy_died(0x20000);
 CHECK(firefight.killed[0]&&firefight.score==100&&!garbage_value,"carrier death not retained pending its burst");
}
static void child_kill(long unit,long owner) {
 struct unit_datum *body=unit_get(unit);
 coop_enemies_firefight_enemy_damaged(unit,owner);
 body->object.damage_flags=FLAG(_object_dead_bit);body->unit.actor_index=body->unit.swarm_actor_index=NONE;
 coop_enemies_firefight_enemy_died(unit);
}
static int native_children(char const *name) {
 long child=child_handles[31],retired;char status[128];short slot=5;
 if(!strcmp(name,"append"))firefight.unit_count=2;
 if(!strcmp(name,"reclaim")||!strcmp(name,"seated")||!strcmp(name,"pending")||!strcmp(name,"invalid")||!strcmp(name,"repeated")||
    !strcmp(name,"partial")||!strcmp(name,"collected"))
  child_kill(firefight.units[slot],owners[0]);
 retired=firefight.units[slot];
 if(!strcmp(name,"collected"))child_handles[slot-1]+=0x10000; /* same slot, new salted body */
 if(!strcmp(name,"seated")){
  firefight.drop[1].phase=ff_inbound;
  unit_get(retired)->object.parent_object_index=firefight.drop[1].ship=0x30001;
  CHECK(!firefight_slot_available(slot),"airborne casualty released before disembarking");
  slot=9;child_kill(firefight.units[slot],owners[0]);retired=firefight.units[slot];
 }
 if(!strcmp(name,"pending")) {
  unit_get(retired)->definition_index=1;
  slot=9;child_kill(firefight.units[slot],owners[0]);retired=firefight.units[slot];
 }
 if(!strcmp(name,"parent"))self.unit.flags|=FLAG(_unit_spawned_actors_bit);
 if(!strcmp(name,"invalid"))unit_get(child)->unit.player_index=owners[0];
 if(!strcmp(name,"full")||!strcmp(name,"parent")||!strcmp(name,"invalid")) {
  long before[FIREFIGHT_MAX_TRACKED_ENEMIES];memcpy(before,firefight.units,sizeof(before));
  CHECK(!coop_enemies_firefight_track_spawned_unit(0x20000,child)&&firefight.phase==4&&notices==1&&!wakes&&
        !memcmp(before,firefight.units,sizeof(before)),"invalid/capacity request displaced a live or spawning owner");
  self.unit.flags|=FLAG(_unit_spawned_actors_bit);
  coop_enemies_firefight_spawn_finished(child);
  CHECK(!garbage_releases,"an untracked child released a native corpse");
  coop_enemies_firefight_spawn_finished(0x20000);
  CHECK(garbage_unit==0x20000&&garbage_value&&garbage_releases==1,
        "failed native spawn left the carrier held after the round aborted");
  return 0;
 }
 CHECK(coop_enemies_firefight_track_spawned_unit(0x20000,child)&&firefight.phase==2,"completed dead slot refused a native child");
 if(!strcmp(name,"append"))slot=2;
 CHECK(firefight.units[slot]==child&&!firefight.killed[slot]&&firefight.last_damage_player[slot]==NONE&&wakes==1,
       "new child inherited a prior death/damager or used the wrong slot");
 CHECK(firefight.unit_count==(!strcmp(name,"append")?3:FIREFIGHT_MAX_TRACKED_ENEMIES)&&
       coop_enemies_firefight_tracks_unit(0x20000)&&coop_enemies_firefight_tracks_unit(child),"tracker or parent identity changed");
 CHECK(coop_enemies_firefight_track_spawned_unit(0x20000,child)&&wakes==1,"duplicate native child repeated activation");
 if(!strcmp(name,"partial")) {
  CHECK(!coop_enemies_firefight_track_spawned_unit(0x20000,NONE)&&firefight.phase==4&&notices==1&&
        firefight.units[0]==0x20000,"partial native creation lost its parent or failed to abort");
  self.unit.flags|=FLAG(_unit_spawned_actors_bit);
  coop_enemies_firefight_spawn_finished(0x20000);
  CHECK(garbage_unit==0x20000&&garbage_value&&garbage_releases==1,
        "partial native spawn left its completed carrier held");
  return 0;
 }
 if(strcmp(name,"append"))CHECK(!coop_enemies_firefight_tracks_unit(retired),"completed corpse remained tracked");
 if(!strcmp(name,"seated")){
  CHECK(firefight.units[5]!=child&&firefight.killed[5],"child displaced a passenger");
  unit_get(firefight.units[5])->object.parent_object_index=NONE;
  CHECK(firefight_slot_available(5),"disembarked casualty kept a slot");
  return 0;
 }
 if(!strcmp(name,"pending"))CHECK(firefight.units[5]!=child&&firefight.killed[5],"a carrier with an unfinished burst was displaced");
 if(!strcmp(name,"repeated")) {
  for(int i=32;i<96;i++) {
   child_kill(child,owners[1]);child=child_handles[i];
   CHECK(coop_enemies_firefight_track_spawned_unit(0x20000,child)&&firefight.units[slot]==child&&
         firefight.unit_count==FIREFIGHT_MAX_TRACKED_ENEMIES,"repeated offspring grew the tracker or lost ownership");
  }
  CHECK(players[1].statistics.kills[0]==64&&firefight.score==6600,"reclaimed children lost/duplicated native kill credit");
 }
 firefight_format_status(status,sizeof(status));
 CHECK(strstr(status,!strcmp(name,"append")?"enemies 2; carriers pending 1":
       !strcmp(name,"pending")?"enemies 30; carriers pending 2":"enemies 31; carriers pending 1"),"live/pending status counts are wrong");
 child_kill(child,owners[1]);coop_enemies_firefight_enemy_died(child);
 CHECK(players[1].statistics.kills[0]==(!strcmp(name,"repeated")?65:1),"a child death was credited twice");
 self.unit.flags|=FLAG(_unit_spawned_actors_bit);coop_enemies_firefight_spawn_finished(0x20000);
 CHECK(garbage_unit==0x20000&&garbage_value&&garbage_releases==1,"finished parent did not rejoin native garbage collection");
 return 0;
}

static void test_progression(void)
{
 static const struct {
  long wave,limit;
  short waves,rounds;
  long rest;
  char const *label;
 } cases[] = {
  {2, 3, 0, 0, 3, "wave 2/3"},
  {2, 0, 0, 0, 3, "wave 2/endless"},
  {1, 0, 2, 2, 3, "set 1 round 1 wave 1/2"},
  {2, 0, 2, 2, 5, "set 1 round 1 wave 2/2"},
  {3, 0, 2, 2, 3, "set 1 round 2 wave 1/2"},
  {4, 0, 2, 2, 7, "set 1 round 2 wave 2/2"},
  {5, 0, 2, 2, 3, "set 2 round 1 wave 1/2"},
  {3, 3, 2, 2, 3, "set 1 round 2 wave 1/2"},
  {4, 4, 2, 2, 3, "set 1 round 2 wave 2/2"},
  {4, 0, 2, 0, 5, "round 2 wave 2/2"},
  {LONG_MAX, 0, 1, 1, 7, NULL},
 };
 char label[64], status[128], expected[128];
 firefight.unit_count=0;
 firefight.phase=1;
 for (unsigned index=0;index<NUMBEROF(cases);index++) {
  firefight.wave=cases[index].wave;
  firefight.wave_limit=cases[index].limit;
  firefight.waves_per_round=cases[index].waves;
  firefight.rounds_per_set=cases[index].rounds;
  CHECK(firefight_wave_clear_seconds()==cases[index].rest,"wrong time between waves");
  firefight_wave_label(label,sizeof(label));
  if(cases[index].label)
   CHECK(!strcmp(label,cases[index].label),"wrong wave label");
  else {
   snprintf(expected,sizeof(expected),"set %ld round 1 wave 1/1",LONG_MAX);
   CHECK(!strcmp(label,expected),"endless ordinal overflow");
  }
  firefight_format_status(status,sizeof(status));
  snprintf(expected,sizeof(expected),"Firefight: %s preparing; enemies 0;",label);
  CHECK(!strncmp(status,expected,strlen(expected)),"ready peer gets wrong wave information");
 }
}

int main(int argc,char **argv) {
 definitions[1].unit.seats=(struct tag_block){3,seats};
 firefight.spawn_bsp=active_bsp;
 if(argc==2&&(!strcmp(argv[1],"settlement-inbound")||!strcmp(argv[1],"settlement-flight")||!strcmp(argv[1],"settlement-rider"))){
  boolean occupied=!strcmp(argv[1],"settlement-rider");
  struct firefight_drop *d=&firefight.drop[occupied?0:1];
  CHECK(firefight_bind_groups(),"fixture group bindings");
  firefight.enabled=TRUE;firefight.phase=4;firefight.wave=2;firefight.queued=3;
  firefight.victory=!occupied;firefight.deadline=100;settlement_wait=TRUE;
  *d=(struct firefight_drop){.phase=ff_unloading,.ship=0x20000,.outbound=4,.deadline=300};
  self.object.up.k=1;hover=1;clock_tick=95;riders=occupied;
  if(!strcmp(argv[1],"settlement-inbound")){
   d->phase=ff_inbound;d->deadline=clock_tick+TICKS_PER_SECOND+1;playing=1;
   firefight_update();
   CHECK(!departed&&!deleted&&d->phase==ff_inbound,"interrupted inbound flight");
   playing=0;clock_tick++;
  }
  firefight_update();
  CHECK(firefight.phase==4&&firefight.queued==3&&firefight.deadline==100,"outcome or roster changed");
  if(occupied){
   CHECK(!departed&&!deleted&&!unloaded,"end of match moved an occupied vehicle");
   riders=0;clock_tick++;firefight_update();
  }
  CHECK(departed&&d->phase==ff_outbound,"empty transport stranded during settlement");
  clock_tick+=119;firefight_update();
  CHECK(!deleted&&!coop_ends&&firefight.phase==4,"flight or settlement ended early");
  playing=0;clock_tick++;riders=occupied;firefight_update();
  if(occupied){
   CHECK(!deleted&&!notices&&!coop_ends,"late rider deleted or changed outcome");
   riders=0;clock_tick++;firefight_update();
  }
  CHECK(deleted==1&&!d->phase&&!coop_ends&&firefight.victory==!occupied,"outbound cleanup corrupted result");
  settlement_wait=FALSE;clock_tick++;firefight_update();firefight_update();
  CHECK(coop_ends==1&&deleted==1&&firefight.phase==5,"settlement or cleanup repeated");
  return 0;
 }
 if(argc==2&&!strcmp(argv[1],"settlement-stalled")){
  struct firefight_drop *d=&firefight.drop[0];
  CHECK(firefight_bind_groups(),"fixture group bindings");
  firefight.enabled=TRUE;firefight.phase=4;firefight.victory=TRUE;
  firefight.deadline=90;settlement_wait=TRUE;
  *d=(struct firefight_drop){.phase=ff_unloading,.ship=0x20000,.outbound=NONE,.deadline=125};
  self.object.up.k=1;hover=1;clock_tick=100;firefight_update();
  CHECK(!deleted&&!departed&&!coop_ends,"failed departure removed early");
  clock_tick=125;riders=1;firefight_update();
  CHECK(!deleted&&!unloaded,"removed occupied transport at timeout");
  riders=0;playing=1;hover=1;clock_tick++;firefight_update();
  CHECK(!deleted&&playing&&hover,"interrupted craft under active recording");
  playing=0;clock_tick++;firefight_update();firefight_update();
  CHECK(deleted==1&&!d->phase&&!coop_ends&&firefight.victory,"stranded craft or changed outcome");
  settlement_wait=FALSE;clock_tick++;firefight_update();
  CHECK(coop_ends==1&&deleted==1,"lobby return or cleanup repeated");
  return 0;
 }
 boolean away=argc==2&&!strcmp(argv[1],"region-return");
 if(away||(argc==2&&!strcmp(argv[1],"flight-recovery"))){
  struct firefight_drop *d=&firefight.drop[1];
  CHECK(firefight_bind_groups(),"fixture group bindings");
  firefight.enabled=TRUE;firefight.phase=2;firefight.wave=1;
  firefight.unit_count=1;firefight.units[0]=handles[0];firefight.active_limit=2;
  firefight.queued=1;
  if(away) active_bsp=3;
  else firefight.wipe_deadline=NONE;
  *d=(struct firefight_drop){.phase=ff_inbound,.ship=0x20000,.outbound=4,.deadline=130};
  self.object.up.k=1;units[0].object.parent_object_index=d->ship;
  units[0].unit.player_index=NONE;riders=1;hover=1;clock_tick=100;
  firefight_update();
  CHECK(unloaded==1&&d->phase==ff_unloading&&firefight.queued==1,"respawn wait stalled arrival or dispatched more actors");
  riders=0;units[0].object.parent_object_index=NONE;clock_tick++;
  firefight_update();
  CHECK(departed&&d->phase==ff_outbound&&!hover,"respawn wait stalled departure");
  clock_tick+=120;playing=0;
  firefight_update();
  CHECK(deleted==1&&!d->phase&&firefight.phase==2&&firefight.queued==1,"respawn wait lost aircraft cleanup or advanced wave");
  if(away){
   CHECK(!firefight.dispatched&&strstr(firefight.last_status,"Return"),"no directions to resume the wave");
   active_bsp=2;
  }
  firefight.wipe_deadline=0;clock_tick++;
  firefight_update();
  CHECK(!firefight.queued&&firefight.unit_count==2&&deleted==1,"recovery did not resume queued dispatch once");
  return 0;
 }
 if(argc==2&&!strncmp(argv[1],"lost-",5)){
  struct firefight_drop *d=&firefight.drop[1];
  boolean inbound=!strcmp(argv[1],"lost-inbound"),unloading=!strcmp(argv[1],"lost-unloading");
  boolean occupied=!strcmp(argv[1],"lost-occupied"),missing=!strcmp(argv[1],"lost-removed");
  boolean crash=!strcmp(argv[1],"lost-crash"),player=!strcmp(argv[1],"lost-player");
  boolean detached=!strcmp(argv[1],"lost-detached"),seat=!strcmp(argv[1],"lost-seat");
  missing=missing||detached;
  CHECK(firefight_bind_groups(),"fixture group bindings");
  firefight.enabled=TRUE;firefight.phase=2;firefight.wave=firefight.wave_limit=1;
  firefight.unit_count=firefight.dispatched=1;firefight.units[0]=handles[0];
  *d=(struct firefight_drop){.phase=ff_loading,.ship=0x20000,.inbound=3,.outbound=4};
  self.object.up.k=1;units[0].object.parent_object_index=d->ship;
  units[0].unit.player_index=NONE;riders=1;
  CHECK(firefight_drop_update(0)&&d->phase==ff_inbound,"no arrival");
  if(!inbound&&!crash&&!player&&!detached&&!seat){
   playing=0;hover=1;
   CHECK(firefight_drop_update(120)&&d->phase==ff_unloading&&unloaded==1,"no disembarkation");
   riders=0;units[0].object.parent_object_index=NONE;
   if(!unloading){
    CHECK(firefight_drop_update(121)&&d->phase==ff_outbound&&departed,"no verified departure");
    if(occupied)riders=1;
   }
  }
  if(player)units[0].unit.player_index=owners[0];
  if(seat)units[0].unit.parent_seat_index=NONE;
  if(detached){units[0].object.parent_object_index=NONE;riders=0;}
  if(missing||inbound)ship_missing=TRUE;
  else self.object.damage_flags=FLAG(_object_dead_bit);
  if(inbound||player||seat||occupied){
   CHECK(!firefight_drop_update(inbound?1:122)&&firefight.phase==4&&!firefight.victory&&notices==1,
         "unconfirmed transfer did not report failure");
   CHECK(!deleted&&!released,"removed an occupied or missing ship");
   return 0;
  }
  clock_tick=122;firefight_update();
  CHECK(released==crash&&!riders&&units[0].object.parent_object_index==NONE,"wrong wreck release");
  CHECK(!firefight.score,"transport destruction gave a free kill");
  CHECK(firefight.phase==2&&!d->phase&&deleted==!missing,"lost departure ended the wave or deleted a stale handle");
  CHECK(firefight.dispatched==1&&!firefight.queued&&firefight.unit_count==1&&firefight.units[0]==handles[0]
        &&!firefight.killed[0],"replaced or retired a deployed enemy");
  units[0].object.damage_flags=FLAG(_object_dead_bit);firefight.killed[0]=TRUE;
  clock_tick++;firefight_update();
  CHECK(firefight.phase==3&&deleted==!missing,"wave did not clear exactly once");
  /* The departing craft is gone, but a teammate still has a paid spawn. */
  if(!strcmp(argv[1],"lost-paid")||!strcmp(argv[1],"lost-quit")){
   firefight.respawn_players[1]=owners[1];
   clock_tick=firefight.deadline;firefight_update();
   CHECK(firefight.phase==3&&!firefight.victory&&deleted==1,"paid spawn cancelled or ship retired twice");
   if(!strcmp(argv[1],"lost-quit"))players[1].quit_out_of_game=TRUE;
   else firefight.respawn_players[1]=NONE;
  }
  clock_tick=firefight.deadline;firefight_update();
  CHECK(firefight.phase==4&&firefight.victory,"lost flight blocked final victory");
  return 0;
 }
 if(argc==2&&!strcmp(argv[1],"flight-selection")){
  firefight.team=_game_team_flood;firefight.require_airlift=TRUE;
  firefight.source_count=2;firefight.initial_enemies=1;firefight.wave_limit=2;
  firefight.sources[0].team=_game_team_flood;firefight.sources[1].team=_game_team_human;
  absent=1;
  CHECK(firefight_missing_flight()==NONE,"origin-only faction required");
  firefight.mix=1;
  CHECK(firefight_missing_flight()==NONE,"unused variant required");
  firefight.wave_growth=1;
  CHECK(firefight_missing_flight()==0,"later wave transport missed");
  firefight.wave_limit=0;
  CHECK(firefight_missing_flight()==0,"endless growth missed");
  firefight.wave_growth=0;firefight.leader=1;firefight.leader_every=999;
  CHECK(firefight_missing_flight()==0,"endless boss missed");
  firefight.wave_limit=2;
  CHECK(firefight_missing_flight()==NONE,"boss after victory required");
  firefight.leader_every=1;firefight.require_airlift=FALSE;
  CHECK(firefight_missing_flight()==NONE,"auto without craft denied");
  absent=0;placements[0].placement_flags=0;
  CHECK(firefight_missing_flight()==0,"automatic ship accepted");
  placements[0].placement_flags=1;incompatible=TRUE;
  CHECK(firefight_missing_flight()==0,"non-hover craft accepted");
  incompatible=FALSE;definitions[1].unit.seats.count=2;
  CHECK(firefight_missing_flight()==0,"crew-only ship accepted");
  definitions[1].unit.seats.count=3;
  CHECK(firefight_missing_flight()==NONE,"valid aircraft rejected");
  return 0;
 }
 if(argc==2&&!strcmp(argv[1],"flight-capacity")){
  struct firefight_drop blocked={.ship=0x20000,.phase=ff_loading,.deadline=30,.inbound=3};
  short available[16];
  ship_missing=TRUE;
  CHECK(firefight_drop_seats(&blocked,1,available)==-2&&!deleted,"lost craft offered seats");
  ship_missing=FALSE;
  self.object.damage_flags=1UL<<_object_dead_bit;
  CHECK(firefight_drop_seats(&blocked,1,available)==-2&&!deleted,"wreck offered seats");
  self.object.damage_flags=0;
  hover=riders=playing=1;
  CHECK(!firefight_drop_seats(&blocked,1,available)&&!deleted,"boarded during foreign flight");
  CHECK(firefight_drop_tick(&blocked,0)&&playing&&!attempts,"took over another recording");
  playing=0;full_threads=1;
  CHECK(firefight_drop_tick(&blocked,1)&&firefight_drop_tick(&blocked,16)&&attempts==2,"lost bounded retries");
  CHECK(!firefight_drop_tick(&blocked,30)&&hover&&riders&&!deleted&&attempts==2,"extended deadline or lost crew");
  riders=0;
  for(shuttle=1;shuttle<=2;shuttle++){
   struct firefight_drop *d=&firefight.drop[shuttle-1];
   self.definition_index=1;self.object.up.k=1;
   firefight.phase=2;firefight.queued=firefight.active_limit=1;
   firefight.unit_count=firefight.dispatched=firefight.next_spawn=0;
   attempts=created=deleted=unloaded=playing=departed=0;
   clock_tick=0;full_threads=1;
   CHECK(firefight_dispatch(0,0)&&firefight_drop_update(0)&&hover&&riders&&d->phase==ff_loading,"capacity aborted boarding");
   CHECK(firefight_drop_update(1)&&attempts==1,"busy retry every tick");
   full_threads=0;
   CHECK(firefight_drop_update(15)&&playing&&!hover&&created==1,"inbound did not resume");
   playing=0;hover=1;
   CHECK(firefight_drop_update(135)&&unloaded==1&&!riders,"missing unload");
   full_threads=1;
   CHECK(firefight_drop_update(136)&&hover&&d->phase==ff_unloading&&!deleted,"departure lost hover");
   CHECK(firefight_drop_update(137)&&attempts==3,"departure retry every tick");
   full_threads=0;
   CHECK(firefight_drop_update(151)&&departed&&!hover,"departure did not resume");
   playing=0;
   CHECK(firefight_drop_update(271)&&deleted==1&&!d->phase&&firefight.dispatched==1&&!firefight.queued&&firefight.phase==2,"quota or cleanup changed");
   /* Final exit just before the unload deadline, then one busy playback slot. */
   *d=(struct firefight_drop){.phase=ff_unloading,.ship=0x20000,.outbound=shuttle==1?2:4,.deadline=301};
   units[0].object.parent_object_index=d->ship;units[0].unit.parent_seat_index=2;
   hover=riders=1;departed=attempts=0;full_threads=1;
   CHECK(firefight_drop_update(300)&&!riders,"late passenger did not leave");
   CHECK(firefight_drop_update(301)&&hover&&attempts==1,"late exit lost departure retry");
   full_threads=0;
   CHECK(firefight_drop_update(316)&&departed&&attempts==2,"late exit did not depart");
   playing=0;
   CHECK(firefight_drop_update(436)&&deleted==2&&!d->phase&&firefight.phase==2,"late exit stranded aircraft");
  }
  return 0;
 }
 if(argc==2&&!strcmp(argv[1],"flight-stability")){
  for(int faction=0;faction<2;faction++){
   struct firefight_drop *d=&firefight.drop[faction];
   *d=(struct firefight_drop){.phase=ff_inbound,.ship=0x20000,.outbound=4,.deadline=150};
   playing=departed=unloaded=deleted=0;hover=riders=1;
   firefight.unit_count=1;firefight.units[0]=handles[0];
   units[0].object.parent_object_index=d->ship;units[0].unit.player_index=NONE;
   self.object.up.k=.94f;
   CHECK(firefight_drop_update(120)&&d->phase==ff_unloading&&!unloaded,"transient bank ended wave");
   CHECK(d->deadline==420&&!firefight_drop_tick(d,420)&&!unloaded&&!departed,"unsafe timeout");
   self.object.up.k=1;
   CHECK(firefight_drop_update(121)&&unloaded==1&&!departed,"stable unload missed");
   riders=0;units[0].object.parent_object_index=NONE;self.object.up.k=.94f;
   CHECK(firefight_drop_update(122)&&!departed&&!deleted,"unstable departure");
   self.object.up.k=1;
   CHECK(firefight_drop_update(123)&&departed&&!deleted,"stable departure missed");
   playing=0;
   CHECK(firefight_drop_update(243)&&!d->phase&&deleted==1,"cleanup missed");
  }
  return 0;
 }
 if(argc==2&&(!strcmp(argv[1],"pelican-shuttle")||!strcmp(argv[1],"spirit-shuttle"))){
  shuttle=argv[1][0]=='p'?1:2;
  self.definition_index=1;self.object.up.k=1;
  firefight.require_airlift=TRUE;
  firefight.queued=firefight.active_limit=2;
  firefight.spawn_interval=shuttle==1?0:2;
  struct firefight_drop *d=&firefight.drop[shuttle-1];
  for(int tick=0;tick<=511;tick++){
   if(tick==120||tick==390){playing=0;hover=1;}
   if(tick==241||tick==511)playing=0;
   CHECK(firefight_dispatch(tick,firefight.unit_count),"dispatch failed at %d",tick);
   CHECK(firefight_drop_update(tick),"flight failed at %d",tick);
   CHECK(firefight.dispatched==(tick<270?1:2)&&firefight.queued+firefight.dispatched==2,
         "wave quota changed at %d",tick);
   CHECK(created==(tick<270?1:2)&&deleted==(tick<241?0:tick<511?1:2),"airframe lifetime at %d",tick);
   CHECK(unloaded==(tick<120?0:tick<390?1:2),"wrong disembark tick %d",tick);
   if(!tick)CHECK(firefight.next_spawn==(shuttle==1?30:60),"seat retry or configured interval lost");
  }
  CHECK(!d->phase&&!riders&&firefight.unit_count==2&&firefight.units[0]==handles[0]&&
        firefight.units[1]==handles[1],"shuttle roster lost");
  return 0;
 }
 if(argc==2&&!strcmp(argv[1],"flight")){
  struct firefight_drop d={.phase=ff_loading,.ship=0x20000,.inbound=3,.outbound=4};
  CHECK(firefight_airlift_available(_game_team_human)&&firefight_airlift_available(_game_team_covenant),"valid flight denied");
  missing_leg=2;
  CHECK(!firefight_airlift_available(_game_team_human)&&firefight_airlift_available(_game_team_covenant),"missing departure");
  missing_leg=3;
  CHECK(!firefight_airlift_available(_game_team_covenant)&&firefight_airlift_available(_game_team_flood),"bad arrival");
  missing_leg=0;
  self.object.up.k=1;units[0].object.parent_object_index=d.ship;riders=1;
  CHECK(!firefight_airlift_available(_game_team_covenant),"commandeered Spirit");
  firefight.unit_count=2;firefight.units[0]=handles[0];firefight.units[1]=handles[1];
  units[0].unit.player_index=units[1].unit.player_index=NONE;
  units[1].object.parent_object_index=d.ship;units[1].object.damage_flags=FLAG(_object_dead_bit);
  firefight.killed[1]=TRUE;
  CHECK(firefight_drop_tick(&d,0)&&playing&&d.phase==ff_inbound,"no arrival");
  CHECK(firefight_drop_tick(&d,1)&&!unloaded,"unloaded before arrival");
  CHECK(!firefight_drop_tick(&d,150)&&!unloaded&&!deleted,"stuck arrival");
  playing=0;hover=1;
  CHECK(!firefight_drop_tick(&d,119)&&!unloaded&&!released,"interrupted approach");
  self.object.flags=FLAG(_object_on_ground_bit);
  CHECK(!firefight_drop_tick(&d,120)&&!unloaded,"grounded drop");
  self.object.flags=0;
  CHECK(firefight_drop_tick(&d,121)&&unloaded==1&&released==1&&!departed,"hover unload");
  CHECK(firefight_drop_tick(&d,122)&&unloaded==1&&!departed,"occupied departure");
  self.object.up.k=.7f;
  CHECK(firefight_drop_tick(&d,122)&&unloaded==1&&!departed,"banked unload");
  self.object.up.k=-1;
  CHECK(!firefight_drop_tick(&d,122)&&unloaded==1&&!departed,"inverted hover");
  self.object.up.k=1;riders=0;
  CHECK(firefight_drop_tick(&d,123)&&departed&&!hover,"missing departure");
  CHECK(firefight_drop_tick(&d,124)&&!deleted,"early deletion");
  CHECK(!firefight_drop_tick(&d,273)&&!deleted,"stuck departure");
  playing=0;riders=1;
  CHECK(!firefight_drop_tick(&d,243)&&!deleted,"occupied deletion");
  riders=0;
  CHECK(!firefight_drop_tick(&d,242)&&!deleted,"interrupted departure");
  CHECK(firefight_drop_tick(&d,244)&&!d.phase&&deleted==1,"missing cleanup");
  return 0;
 }
 if(argc==2&&!strcmp(argv[1],"drop")){
  int i;
  for(i=0;i<64;i++){
   drop[i].meta.force_active=drop[i].meta.active=TRUE;
   drop[i].meta.next_actor_index=i==63?NONE:i+1;
   drop[i].meta.variant_definition_index=11;
  }
  ai_update_zombie_pursuit();
  CHECK(reads==1&&directed==64,"identical variants rescanned or missed");
  drop[1].meta.active=FALSE;drop[3].meta.variant_definition_index=12;drop[9].meta.force_active=FALSE;
  directed=reads=0;ai_update_zombie_pursuit();
  CHECK(reads==3&&directed==61,"mixed actors or stale cache");
  return 0;
 }
 firefight.points_per_kill=100;
 if(argc==2&&!strcmp(argv[1],"scripted-scaling")){
  coop_enemies.mode=1;fixture_server=TRUE;
  CHECK(coop_enemies_on(),"ordinary co-op lost scaling");
  fixture_authored=TRUE;
  CHECK(!coop_enemies_on(),"scripted startup scaled before first tick");
  firefight.scripted_extras=TRUE;
  CHECK(coop_enemies_on(),"host could not opt into extra enemies");
  fixture_server=FALSE;fixture_client=TRUE;
  CHECK(!coop_enemies_on(),"guest gained authority");
  fixture_client=FALSE;
  CHECK(!coop_enemies_on(),"local authored wave gained host scaling");
  fixture_authored=FALSE;fixture_multiplayer=FALSE;
  CHECK(coop_enemies_on(),"ordinary local campaign lost scaling");
  fixture_server=TRUE;coop_enemies.mode=_coop_enemies_none;
  CHECK(!coop_enemies_on(),"disabled scaling became enabled");
  return 0;
 }
 if(argc==2&&(!strcmp(argv[1],"recovery")||!strcmp(argv[1],"long-recovery")||!strcmp(argv[1],"churn-recovery"))){
  fixture_multiplayer=fixture_server=TRUE;
  variant.game_engine_index=game_engine_slayer;
  self.unit.actor_index=0x30000;self.unit.player_index=NONE;
  actor.meta.encounterless=actor.meta.force_active=TRUE;
  actor.meta.variant_definition_index=11;actor.meta.team_index=2;
  for(int i=0;i<2;i++){
   players[i].local_player_index=NONE;players[i].team_index=i;
   players[i].network_player_data.machine_index=i;
   players[i].network_player_data.controller_index=1;
  }
  proof.bound=TRUE;proof.account[0]=5;clock_tick=30;
  if(!strcmp(argv[1],"churn-recovery")){
   for(int id=1;id<=9;id++){
    owners[1]+=0x10000;
    proof.account[0]=id;
    players[1].statistics.kills[0]=0;
    slayer_globals.individual_score[1]=slayer_globals.team_score[1]=0;
    for(int hit=0;hit<id;hit++)unit_credit_survival_kill(&self,owners[1]);
   }
   CHECK(survival_credit_count==9,"round history stopped at concurrent seats");
   players[1].quit_out_of_game=TRUE;
   survival_credit_update(owners[0],players,FALSE);
   CHECK(players[0].statistics.kills[0]==9&&!players[1].statistics.kills[0],"late account lost credit");
   proof.account[0]=1;
   survival_credit_update(owners[0],players,FALSE);
   CHECK(players[0].statistics.kills[0]==9,"same body claimed another account");
   owners[0]+=0x10000;
   players[0].statistics.kills[0]=0;
   slayer_globals.individual_score[0]=slayer_globals.team_score[0]=0;
   survival_credit_update(owners[0],players,FALSE);
   CHECK(players[0].statistics.kills[0]==1&&slayer_globals.individual_score[0]==1,"first account lost after growth");
   slayer_engine_initialize_for_new_map();
   CHECK(!survival_credit_count&&survival_credits==survival_initial&&survival_capacity==2,"round history leaked");
   return 0;
  }
  if(!strcmp(argv[1],"long-recovery")){
   players[1].statistics.kills[0]=6;
   slayer_globals.individual_score[1]=slayer_globals.team_score[1]=6;
   for(long k=0;k<SHORT_MAX+3L;k++)unit_credit_survival_kill(&self,owners[1]);
   CHECK(players[1].statistics.kills[0]==SHORT_MAX,"native kill counter wrapped");
   players[1].quit_out_of_game=TRUE;
   players[0].statistics.kills[0]=2;
   clock_tick=31; /* first update after joining, just missed the staggered retry */
   survival_credit_update(owners[0],players,FALSE);
   CHECK(slayer_globals.individual_score[0]==SHORT_MAX+3L&&slayer_globals.team_score[0]==SHORT_MAX+3L,
    "late proof lost points past the kill display limit");
   CHECK(players[1].statistics.kills[0]==6&&slayer_globals.individual_score[1]==6&&slayer_globals.team_score[1]==6,
    "transfer debited unrelated kills");
   CHECK(players[0].statistics.kills[0]==SHORT_MAX,"rejoin wrapped kills");
   identity_reads=0;
   for(clock_tick=32;clock_tick<=332;clock_tick++)survival_credit_update(owners[0],players,FALSE);
   CHECK(!identity_reads,"bound survivor repeatedly polled identity");
   proof.account[0]=8;
   unit_credit_survival_kill(&self,owners[0]);
   CHECK(identity_reads==1&&survival_credit_count==1&&survival_credits[0].points==SHORT_MAX+3L,
         "replacement proof gained transferable points");
   proof.account[0]=5;
   /* The unrelated kill remains on the current scoreboard only. */
   CHECK(slayer_globals.individual_score[0]==SHORT_MAX+4L,"lost local kill");
   players[0].quit_out_of_game=TRUE;players[1].quit_out_of_game=FALSE;
   unit_credit_survival_kill(&self,owners[1]);
   CHECK(players[0].statistics.kills[0]==2&&slayer_globals.individual_score[0]==1&&
    slayer_globals.individual_score[1]==SHORT_MAX+10L,"second transfer lost or duplicated credit");
   return 0;
  }
  for(int i=0;i<4;i++)unit_credit_survival_kill(&self,owners[1]);
  survival_credit_update(owners[0],players,FALSE);
  CHECK(!players[0].statistics.kills[0],"duplicate login copied live credit");
  players[1].quit_out_of_game=TRUE;
  proof.bound=FALSE;survival_credit_update(owners[0],players,FALSE);
  proof.bound=TRUE;proof.account[0]=6;survival_credit_update(owners[0],players,FALSE);
  proof.account[0]=5;players[0].network_player_data.machine_index=1;
  survival_credit_update(owners[0],players,FALSE);
  CHECK(!slayer_globals.individual_score[0],"unbound, wrong account or stale machine inherited score");
  players[0].network_player_data.machine_index=0;
  survival_credit_update(owners[0],players,FALSE);
  survival_credit_update(owners[0],players,FALSE);
  CHECK(players[0].statistics.kills[0]==4&&slayer_globals.individual_score[0]==4&&
   slayer_globals.team_score[0]==4&&!slayer_globals.team_score[1]&&!players[1].statistics.kills[0],
   "late proof did not move FFA points once");
  /* Same slot with a fresh salt, as seen on a dedicated restart. */
  owners[0]=0x20000;
  players[0].statistics.kills[0]=0;
  slayer_globals.individual_score[0]=slayer_globals.team_score[0]=0;
  proof.account[0]=8;
  survival_credit_update(owners[0],players,FALSE);
  CHECK(!players[0].statistics.kills[0],"replacement inherited quitter credit");
  proof.account[0]=5;
  survival_credit_update(owners[0],players,FALSE);
  CHECK(players[0].statistics.kills[0]==4&&slayer_globals.team_score[0]==4,"return to reused slot");
  slayer_engine_initialize_for_new_map();
  survival_credit_update(owners[0],players,FALSE);
  CHECK(!survival_credit_count&&!slayer_globals.individual_score[0],"carried points into next map");
  team_game=TRUE;players[1].quit_out_of_game=FALSE;
  players[0].statistics.kills[0]=0;
  unit_credit_survival_kill(&self,owners[1]);players[1].quit_out_of_game=TRUE;
  unit_credit_survival_kill(&self,owners[0]);
  CHECK(players[0].statistics.kills[0]==2&&slayer_globals.individual_score[0]==2&&
   slayer_globals.team_score[0]==1&&slayer_globals.team_score[1]==1,"team score duplicated on return");
  return 0;
 }
 if(argc==2&&!strcmp(argv[1],"survival")){
  fixture_multiplayer=fixture_server=TRUE;
  variant.game_engine_index=game_engine_slayer;
  self.unit.actor_index=0x30000;self.unit.player_index=NONE;
  actor.meta.encounterless=actor.meta.force_active=TRUE;
  actor.meta.variant_definition_index=11;actor.meta.team_index=2;
  players[1].team_index=0;
  unit_credit_survival_kill(&self,owners[1]);
  CHECK(score==1&&players[1].statistics.kills[0]==1,"host credit missing");
  unit_credit_survival_kill(&self,NONE);
  unit_credit_survival_kill(&self,0x7abc0034);
  fixture_client=TRUE;unit_credit_survival_kill(&self,owners[1]);fixture_client=FALSE;
  players[1].quit_out_of_game=TRUE;unit_credit_survival_kill(&self,owners[1]);players[1].quit_out_of_game=FALSE;
  players[1].team_index=2;unit_credit_survival_kill(&self,owners[1]);players[1].team_index=0;
  actor.meta.variant_definition_index=10;unit_credit_survival_kill(&self,owners[1]);actor.meta.variant_definition_index=11;
  self.unit.actor_index=NONE;unit_credit_survival_kill(&self,owners[1]);self.unit.actor_index=0x30000;
  multiplayer_ends=1;unit_credit_survival_kill(&self,owners[1]);multiplayer_ends=0;
  variant.game_engine_index=0;unit_credit_survival_kill(&self,owners[1]);
  CHECK(score==1&&players[1].statistics.kills[0]==1,"ineligible kill changed score");
  variant.game_engine_index=game_engine_slayer;
  self.object.type=_object_type_biped;custom_score=TRUE;
  unit_credit_survival_kill(&self,owners[1]);
  CHECK(score==2,"duplicate Standard credit");
  actor.meta.encounterless=actor.meta.force_active=FALSE;actor.meta.variant_definition_index=10;
  unit_credit_survival_kill(&self,owners[1]);
  CHECK(score==3&&players[1].statistics.kills[0]==3,"authored special credit");
  players[1].team_index=2;unit_credit_survival_kill(&self,owners[1]);players[1].team_index=0;
  self.object.type=0;unit_credit_survival_kill(&self,owners[1]);self.object.type=_object_type_biped;
  variant.game_engine_variant.slayer.kill_in_order=TRUE;unit_credit_survival_kill(&self,owners[1]);
  variant.game_engine_variant.slayer.kill_in_order=FALSE;
  fixture_client=TRUE;unit_credit_survival_kill(&self,owners[1]);fixture_client=FALSE;
  mode_override=1;unit_credit_survival_kill(&self,owners[1]);mode_override=0;
  custom_score=FALSE;unit_credit_survival_kill(&self,owners[1]);
  CHECK(score==3&&players[1].statistics.kills[0]==3,"unapproved custom credit");
  actor.meta.variant_definition_index=12;
  unit_credit_survival_kill(&self,owners[1]);
  actor.meta.encounterless=TRUE;
  mode_override=1;unit_credit_survival_kill(&self,owners[1]);mode_override=0;
  actor.meta.variant_definition_index=15;unit_credit_survival_kill(&self,owners[1]);
  CHECK(score==3,"scripted encounter, other mode or similar biped received credit");
  for(long id=12;id<=14;id++) {
   actor.meta.variant_definition_index=id;
   custom_score=id==14;
   unit_credit_survival_kill(&self,owners[1]);
   CHECK(score==id-8&&players[1].statistics.kills[0]==score,"carrier kill missing or doubled");
  }
  return 0;
 }
 if(argc==2&&!strcmp(argv[1],"selection")){
  CHECK(firefight_matches(1,_game_team_flood,_actor_infection_form),"mixed excludes flood");
  CHECK(firefight_matches(2,_game_team_covenant,_actor_grunt),"Covenant excludes grunt");
  CHECK(!firefight_matches(3,_game_team_covenant,_actor_grunt),"Flood includes Covenant");
  CHECK(firefight_matches(3,_game_team_flood,_actor_combat_form),"Flood excludes combat forms");
  CHECK(!firefight_matches(4,_game_team_covenant,_actor_elite),"grunt selection includes elites");
  CHECK(firefight_matches(5,_game_team_covenant,_actor_elite),"elite filter");
  CHECK(firefight_matches(6,_game_team_covenant,_actor_jackal),"jackal filter");
  CHECK(firefight_matches(7,_game_team_covenant,_actor_hunter),"hunter filter");
  CHECK(firefight_matches(8,_game_team_human,_actor_marine)&&!firefight_matches(8,_game_team_covenant,_actor_elite),"UNSC filter");
  return 0;
 }
 if(argc==2&&!strcmp(argv[1],"reused-final-slot")){
  child_setup();
  CHECK(firefight_bind_groups(),"fixture group bindings");
  firefight.wave_limit=1;firefight.active_limit=1;firefight.queued=1;
  self.unit.flags=FLAG(_unit_spawned_actors_bit);
  for(int i=1;i<firefight.unit_count;i++)child_kill(firefight.units[i],owners[0]);
  /* Native children have retired, and the last director spawn must reuse a slot. */
  child_handles[32]=100;
  firefight_update();
  CHECK(!firefight.queued&&firefight.units[0]==100&&!firefight.killed[0],"final actor did not take the free slot");
  CHECK(firefight.phase==2&&!firefight.victory,"victory with a live replacement");
  clock_tick+=300;firefight_update();
  CHECK(firefight.phase==2&&!coop_ends,"live replacement lost across intermission");
  long before=firefight.score;
  child_kill(100,owners[0]);firefight_update();
  CHECK(firefight.phase==3&&firefight.score==before+100,"last kill not counted");
  clock_tick=firefight.deadline;firefight_update();
  CHECK(firefight.victory&&firefight.phase==4,"actual last kill did not win");
  return 0;
 }
 if(argc==2&&!strcmp(argv[1],"terminal-status")){
  char status[128];
  firefight.phase=4;firefight.wave=1;firefight.queued=2;firefight.score=200;
  firefight_format_status(status,sizeof(status));
  CHECK(strstr(status,"finished")&&strstr(status,"score 200")&&!strstr(status,"incoming"),
        "late join received queued spawns after defeat");
  return 0;
 }
 if(argc==2&&!strcmp(argv[1],"objective-round")){
  fixture_authored=TRUE;firefight.enabled=TRUE;
  firefight_update();CHECK(!firefight.enabled&&!firefight_groups_bound,"competing director");
  fixture_authored=FALSE;firefight.script_owner_checked=FALSE;firefight.enabled=TRUE;
  child_count=2;child_handles[0]=100;child_handles[1]=101;
  firefight.wave_limit=2;firefight.initial_enemies=1;firefight.wave_growth=1;
  firefight.waves_per_round=1;firefight.rounds_per_set=2;firefight.active_limit=1;
  firefight_update();clock_tick=firefight.deadline+1;hold_wave=1;
  firefight_update();CHECK(firefight.phase==1&&!firefight.unit_count,"gate ignored");
  hold_wave=0;firefight_update();CHECK(firefight.phase==2&&firefight.unit_count==1,"opening");
  firefight.killed[0]=TRUE;firefight_update();CHECK(firefight.phase==3,"wave clear");
  clock_tick=firefight.deadline;firefight_update();CHECK(firefight.wave==2&&resupplies==1,"intermission");
  clock_tick=firefight.deadline;firefight_update();CHECK(firefight.queued==1&&firefight.unit_count==1,"limit");
  clock_tick=firefight.status_deadline;firefight_update();
  CHECK(strstr(firefight.last_status,"1 active, 1 incoming")&&firefight.phase==2,"missing queued wave status");
  {int before=notices;clock_tick=firefight.status_deadline;firefight_update();CHECK(notices==before,"repeated unchanged notice");}
  firefight.killed[0]=TRUE;firefight_update();CHECK(!firefight.queued&&firefight.unit_count==2,"growth");
  firefight.killed[1]=TRUE;firefight_update();CHECK(firefight.phase==3,"final clear");
  clock_tick=firefight.deadline;firefight_update();CHECK(firefight.victory&&firefight.phase==4,"victory");
  clock_tick=firefight.deadline;firefight_update();firefight_update();CHECK(coop_ends==1,"repeat finish");
  return 0;
 }
 if(argc==2&&!strcmp(argv[1],"mixed-flood-retry")){
  real_point3d origin={0};
  real facing=0;
  long tag=NONE;
  short team=NONE;
  firefight.sources[3].variant=37;
  firefight.sources[1].variant=19;
  firefight.sources[1].origin.x=22;
  firefight.sources[1].facing=2;
  firefight.mix=1;firefight.origin_mode=1;firefight.source_count=4;
  firefight.sources[0].team=_game_team_covenant;
  firefight.sources[1].team=firefight.sources[3].team=_game_team_flood;
  firefight.sources[2].team=_game_team_human;
  firefight.queued=2;firefight.dispatched=3;firefight.active_limit=1;block_spawn=TRUE;
  CHECK(firefight_dispatch(0,0)&&firefight.retry_origin==2&&firefight.queued==2,
        "blocked Flood failed to wrap past transport origin");
  firefight_apply_source(firefight_spawn_pick(firefight.dispatched,firefight.wave),&tag,&team,&origin,&facing);
  CHECK(tag==37&&team==_game_team_flood&&origin.x==22&&facing==2,"wrong retry actor or transform");
  CHECK(firefight_dispatch(29,0)&&firefight.retry_origin==2,"retry before cooldown");
  CHECK(firefight_dispatch(30,0)&&!firefight.retry_origin&&firefight.dispatched==3,"lost original source");
  CHECK(firefight_dispatch(60,0)&&firefight.retry_origin==2,"alternate source skipped");
  block_spawn=FALSE;
  CHECK(firefight_dispatch(90,0)&&!firefight.retry_origin&&firefight.units[0]==103&&firefight.queued==1,
        "retry changed enemy identity or quota");
  CHECK(!firefight_next_origin(2)&&!firefight_next_origin(0),"transport retry moved");
  firefight_apply_source(3,&tag,&team,&origin,&facing);
  CHECK(tag==37&&origin.x==0&&facing==0,"retry leaked into next spawn");
  firefight.sources[3].team=_game_team_human;
  CHECK(!firefight_next_origin(1),"lone Flood moved to transport");
  firefight.sources[3].team=_game_team_flood;
  firefight.origin_mode=2;
  CHECK(!firefight_next_origin(1),"fixed far origin moved");
  return 0;
 }
 if(argc==2&&!strcmp(argv[1],"duplicate-flood-start")){
  real_point3d origin={0},alternate={12,0,0};
  real facing=0;
  short team=_game_team_flood;
  long tag=19;
  firefight.source_count=1;firefight.origin_mode=1;firefight.mix=1;
  firefight.sources[0].variant=37;firefight.sources[0].team=firefight.team=team;
  firefight_add_flood_start(&alternate,2);
  firefight_add_flood_start(&alternate,3);
  CHECK(firefight.flood_start_count==1&&firefight_spawn_pick(1,1)==0,"duplicate changed composition");
  firefight.queued=1;firefight.active_limit=1;block_spawn=TRUE;
  CHECK(firefight_dispatch(0,0)&&firefight.retry_origin==1&&firefight.queued==1,"missing duplicate retry");
  firefight_apply_source(0,&tag,&team,&origin,&facing);
  CHECK(tag==37&&team==_game_team_flood&&origin.x==12&&facing==2,"mixed retry transform");
  CHECK(!firefight_next_origin(0),"mixed retry did not wrap");
  firefight.mix=0;tag=19;origin.x=0;firefight.retry_origin=0;
  CHECK(firefight_next_origin(NONE)==2,"default retried the same occupied start");
  firefight.retry_origin=firefight_next_origin(NONE);
  firefight_apply_source(NONE,&tag,&team,&origin,&facing);
  CHECK(tag==19&&origin.x==12&&!firefight_next_origin(NONE),"default retry changed actor or failed to wrap");
  firefight.retry_origin=0;firefight.spawn_encounter[0]='a';
  CHECK(!firefight_next_origin(0)&&!firefight_next_origin(NONE),"authored override lost");
  return 0;
 }
 if(argc==2&&!strcmp(argv[1],"flood-placement")){
  real_point3d spot={5,0,0};
  firefight.team=_game_team_flood;firefight.queued=1;firefight.active_limit=1;
  placement_case=1;
  CHECK(firefight_dispatch(0,0)&&deleted==1&&firefight.queued==1&&!firefight.unit_count,"blocked biped aborted wave");
  CHECK(firefight_dispatch(29,0)&&deleted==1,"premature retry");
  placement_case=2;
  CHECK(firefight_dispatch(30,0)&&deleted==2&&firefight.queued==1&&!firefight.dispatched,"guest exclusion after placement");
  placement_case=3;
  CHECK(firefight_dispatch(60,0)&&deleted==2&&!firefight.queued&&firefight.dispatched==1&&
        firefight.unit_count==1&&firefight.units[0]==0x20000,"safe placement lost quota");
  placement_case=1;
  CHECK(!firefight_place_biped(0x20000,&spot,NULL,0)&&!firefight.spawn_blocked&&deleted==3,"unrelated failure retried");
  return 0;
 }
 if(argc==2&&!strcmp(argv[1],"flood-retry")){
  real_point3d player={0,0,0};
  struct actor_starting_location starts[]={{{17,0,0},1},{{1,0,0},2},{{11,0,0},3},{{12,0,0},4},{{21,0,0},5}};
  struct squad_definition squads[]={{{4,starts}},{{1,starts+4}}};
  struct encounter_definition encounters[]={
   {"wave",NONE,2,{1,squads}},{"elsewhere",2,2,{1,squads}},
   {"wave",2,1,{1,squads}},{"wave",1,NONE,{1,squads}},{"wave",2,NONE,{1,squads+1}}};
  fixture.ai_encounters=(struct tag_block){5,encounters};
  strcpy(firefight.spawn_encounter,"wave");
  firefight.team=_game_team_flood;
  CHECK(firefight_authored_origin(&player)&&firefight.origin.x==1,"lost nearest authored start");
  firefight.queued=1;firefight.active_limit=1;block_spawn=TRUE;
  CHECK(firefight_dispatch(0,0)&&firefight.queued==1&&firefight.origin.x==21&&firefight.facing==5,
        "blocked Flood spawn did not advance to the next usable start");
  CHECK(firefight_dispatch(29,0)&&firefight.origin.x==21,"retried before the cooldown");
  CHECK(firefight_dispatch(30,0)&&firefight.origin.x==17&&firefight.queued==1,"did not wrap to first start");
  block_spawn=FALSE;
  active_bsp=1;
  CHECK(firefight_dispatch(60,0)&&firefight.queued==1&&!firefight.dispatched&&firefight.origin.x==17,
        "queued Flood spawned at stale coordinates after changing BSP");
  active_bsp=2;
  CHECK(firefight_dispatch(61,0)&&!firefight.queued&&firefight.unit_count==1&&firefight.dispatched==1,
        "retry lost or duplicated an enemy");
  return 0;
 }
 if(argc==2&&!strcmp(argv[1],"dispatch")){
  real_point3d players[2]={{0,0,0},{10,0,0}},spot={7,0,0};
  CHECK(!firefight_flood_clear(&spot,players,2),"guest exclusion lost");
  spot.x=3;CHECK(!firefight_flood_clear(&spot,players,2),"host exclusion lost");
  spot.x=4;CHECK(firefight_flood_clear(&spot,players,2),"safe ring rejected");
  firefight.queued=4; firefight.active_limit=2; firefight.spawn_interval=2;
  block_spawn=TRUE;
  CHECK(firefight_dispatch(0,0)&&firefight.queued==4&&!firefight.unit_count&&firefight.next_spawn==30,"blocked wave lost a slot");
  block_spawn=FALSE;firefight.next_spawn=0;
  CHECK(firefight_dispatch(0,0)&&firefight.unit_count==1&&firefight.queued==3,"first actor");
  CHECK(firefight_dispatch(59,1)&&firefight.unit_count==1,"early reinforcement");
  CHECK(firefight_dispatch(60,1)&&firefight.unit_count==2,"second actor");
  CHECK(firefight_dispatch(120,2)&&firefight.queued==2,"active limit ignored");
  firefight.spawn_interval=0;
  CHECK(firefight_dispatch(121,0)&&firefight.unit_count==4&&!firefight.queued,"empty field did not refill");
  CHECK(firefight.units[3]==103&&firefight.dispatched==4,"spawn sequence");
  firefight.queued=1;
  firefight.drop[0].phase=ff_loading;firefight.drop[1].phase=ff_inbound;
  firefight.drop[0].ship=0x20000;
  ship_missing=TRUE;
  CHECK(!firefight_dispatch(122,0)&&!deleted,"deleted missing craft");
  ship_missing=FALSE;playing=1;
  CHECK(!firefight_dispatch(122,0)&&!deleted,"deleted scripted craft");
  playing=0;self.object.damage_flags=1UL<<_object_dead_bit;
  CHECK(!firefight_dispatch(122,0)&&!deleted,"deleted wreck");
  self.object.damage_flags=0;
  CHECK(!firefight_dispatch(122,0)&&firefight.phase==4&&firefight.queued==1,"spawn failure counted");
  CHECK(deleted==1&&!firefight.drop[0].phase&&firefight.drop[1].phase==ff_inbound,"empty drop cleanup");
  return 0;
 }
 if(argc==2&&!strcmp(argv[1],"authored-finish")){
  fixture_coop=fixture_authored=TRUE;
  hs_sv_end_game();
  CHECK(!coop_ends&&!multiplayer_ends,"guest ended the host's match");
  fixture_server=TRUE;
  fixture_authored=FALSE;
  hs_sv_end_game();
  CHECK(!coop_ends,"ordinary campaign used the authored round exit");
  fixture_authored=TRUE;
  hs_sv_end_game();
  CHECK(coop_ends==1&&!multiplayer_ends,"authored co-op host did not schedule lobby return");
  fixture_multiplayer=TRUE;
  fixture_coop=FALSE;
  hs_sv_end_game();
  CHECK(coop_ends==1&&multiplayer_ends==1,"native competitive match did not end normally");
  return 0;
 }
 if(argc==2&&!strcmp(argv[1],"progression")){test_progression();return 0;}
 char const *name=argv[1];short i;long expected=handles[0];
 if(!strncmp(name,"child-",6)){child_setup();return native_children(name+6);}
 self.unit.actor_index=0x30000;self.unit.swarm_actor_index=NONE;
 self.object.owner_team_index=3;
 actor.meta.active=TRUE;actor.meta.team_index=2;actor.target.target_prop_index=NONE;
 actor.external_orders.defending=actor.emotions.currently_defending=TRUE;
 for(i=0;i<2;i++) {
  players[i].unit_index=handles[i];units[i].unit.player_index=owners[i];
  units[i].object.position.x=i?8.f:1.f;units[i].object.owner_team_index=i;
  props[i].state=_prop_state_acknowledged;props[i].parent_prop_index=NONE;
 }
 if(!strcmp(name,"mounted")){
  real_point3d positions[2],spot={102.f,0,0};
  units[0].object.parent_object_index=0x30001;
  CHECK(firefight_player_positions(positions)==2&&!firefight_flood_clear(&spot,positions,2),"guest seat exclusion");
  expected=handles[1];
 }
 else if(!strcmp(name,"ally-nearest")) {units[0].object.owner_team_index=2;expected=handles[1];}
 else if(!strcmp(name,"allied")) {units[0].object.owner_team_index=units[1].object.owner_team_index=2;expected=NONE;}
 else if(!strcmp(name,"quit")) {players[0].quit_out_of_game=TRUE;expected=handles[1];}
 else if(!strcmp(name,"stale")) {units[0].unit.player_index=owners[0]+0x10000;expected=handles[1];}
 else if(!strcmp(name,"dead")) {units[0].object.damage_flags=FLAG(_object_dead_bit);expected=handles[1];}
 else if(!strcmp(name,"missing")) {players[0].unit_index=NONE;expected=handles[1];}
 else if(!strcmp(name,"inactive")) {actor.meta.active=FALSE;expected=NONE;}
 else if(!strcmp(name,"swarm")) {
  actor.meta.swarm=TRUE;self.unit.actor_index=NONE;self.unit.swarm_actor_index=0x30000;
  units[0].object.owner_team_index=2;expected=handles[1];
 } else if(!strcmp(name,"switch")) {
  firefight_pursue(0x20000);CHECK(requested==handles[0]&&props[0].enemy,"initial hostile not pursued");
  /* Native ai_update_team_status owns reclassification; pursuit must keep it. */
  units[0].object.owner_team_index=2;props[0].enemy=FALSE;props[0].ally=TRUE;
  requested=NONE;requests=moves=effects=0;expected=handles[1];
 } else if(strcmp(name,"hostile"))return 2;
 firefight_pursue(0x20000);
 if(!strcmp(name,"inactive"))CHECK(!roster_scans,"inactive actor scanned the player roster");
 CHECK(requested==expected,"pursuit chose an allied, departed or unowned body");
 if(expected==NONE) {
  CHECK(!requests&&!moves&&!effects&&!actor.emotions.forced_to_charge,"no-target path forced combat");
 } else {
  struct prop_datum *chosen=&props[expected==handles[0]?0:1];
  CHECK(requests==1&&chosen->enemy&&!chosen->ally&&chosen->preferred_target&&
   actor.target.target_type==_actor_target_acknowledged_enemy,"hostile target lost native pursuit");
  if(!strcmp(name,"switch"))CHECK(!props[0].enemy&&props[0].ally,"pursuit reversed native alliance change");
 }
 return 0;
}
