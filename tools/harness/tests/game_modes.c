#include "harness.h"
#include <wchar.h>
#include "enums.inc"
/* OpenCE's gametypes (port/linux/game/game_modes.c, infection.c, gun_game.c):
a gametype's options kept in range, the modes each game engine and teams
allow, Infection's round result and the state a client takes, and Gun Game's
list of weapons. */
typedef unsigned short word;
#define VALID_INDEX(index, count) ((index) >= 0 && (index) < (count))
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define NUMBEROF(array) ((long)(sizeof(array) / sizeof((array)[0])))
#define csmemset memset
#define HALO_PORT_MAXIMUM_NETWORK_PLAYERS 4
#define INFECTION_MAXIMUM_SCORE 1000000
#include "structures.inc"

/* Gun Game's world: the map's weapons, the host or a client, the draw */
static struct game_variant_options options;
static boolean map_has[NUMBER_OF_LOADOUT_WEAPONS];
static boolean client;
static short draws;
static struct {
 byte levels[8]; short level_count;
 long equipped_unit[HALO_PORT_MAXIMUM_NETWORK_PLAYERS];
 short equipped_level[HALO_PORT_MAXIMUM_NETWORK_PLAYERS];
 boolean equipping;
 struct {
  boolean (*initialize_for_new_map)(void);
  void (*player_update_each_tick)(long);
  long (*get_player_score)(long,short);
  void (*player_killed_player)(long,long,long,boolean);
 } slayer;
} gun_game;
static struct game_variant_options const *game_variant_options_get(void){return &options;}
static long game_engine_loadout_weapon_definition(byte weapon){return map_has[weapon]?100+weapon:NONE;}
static boolean network_game_distributed_client(void){return client;}
/* (the draw: the first of the range each time, so each weapon from the last
swaps with the first) */
static short local_random_range(short lower,short upper){draws++;(void)upper;return lower;}
/* Hardcore's world: a killer's unit, the host or a client */
enum { _object_dead_bit = 0, _object_shield_depleted_bit, _object_shield_charging_bit };
#define SET_FLAG(flags, bit, value) ((value) ? ((flags) |= FLAG(bit)) : ((flags) &= ~FLAG(bit)))
struct network_player { word name[12]; byte machine_index,controller_index,player_list_index; };
struct player_datum { long unit_index,team_index,multiplayer_special; boolean quit_out_of_game; real speed_multiplier; long dead_unit_index; struct network_player network_player_data; };
/* Keep native Slayer kill accounting and Gun Game's callbacks together.
 * No speed effects or kill-in-order targets in this fixture. */
#define PIN(value,lo,hi) MIN(MAX(value,lo),hi)
enum get_score_type { _get_score_individual, _get_score_team };
static int endings;
#define extraction_owns_map() FALSE
static struct { long postgame_state; } game_engine_globals;
#define game_engine_end_game() (game_engine_globals.postgame_state=1,++endings)
#define game_engine TRUE
static long engine_type=game_engine_slayer,mode_written;
static boolean infection_mode=TRUE;
#define game_engine_get_type() engine_type
#define infection_enabled() infection_mode
#define game_engine_bomb_read_network_state(...) 0
#define game_engine_bomb_write_network_state(...) mode_written
#define network_game_get_number_of_games_played() 3
#define csmemcpy memcpy
static boolean game_engine_network_state_read;
struct data_iterator { long datum_index; };
#define data_iterator_new(it,data) ((it)->datum_index=NONE)
#define data_iterator_next(it) (++(it)->datum_index<2)
#define game_engine_ctf_read_network_state(...) 0
#define game_engine_ctf_write_network_state(...) mode_written
#define game_engine_slayer_read_network_state(...) 0
#define game_engine_slayer_write_network_state(...) mode_written
#define game_engine_king_read_network_state(...) 0
#define game_engine_king_write_network_state(...) mode_written
#define game_engine_oddball_read_network_state(...) 0
#define game_engine_oddball_write_network_state(...) mode_written
#define game_engine_race_read_network_state(...) 0
#define game_engine_race_write_network_state(...) mode_written

#define match_vassert(...) ((void)0)
#define game_engine_clear_goal_position(...) ((void)0)
#define game_engine_set_goal_position(...) ((void)0)
#define game_engine_man_out(i) FALSE
static struct player_datum players[4];
static struct { long team_score[2],individual_score[2]; } slayer_globals;
static struct { struct { struct { boolean kill_in_order,no_kill_penalty,no_death_bonus; } slayer; } game_engine_variant; struct {short score_to_win;} universal_variant; } match;
static boolean melee;
static boolean game_modes_killed_by_melee(void){return melee;}
static struct player_datum *player_get(long i){return &players[i];}
static long score_of(long i,short mode){(void)mode;return slayer_globals.individual_score[i];}
#define game_engine_get_variant() (&match)
#define update_speed_for_score(victim,killer) ((void)0)
#define find_next_target(killer) ((void)0)
struct unit_datum { struct { real body_vitality, shield_vitality, maximum_shield_vitality; long damage_flags; } object;
 struct {
  long weapon_object_indices[4];
  short current_weapon_index, desired_weapon_index, grenade_throw_state;
 } unit;
};
static struct player_datum killer_player = { 7 };
static struct unit_datum killer_unit;
static boolean hardcore=TRUE;
static boolean game_modes_hardcore(void){return hardcore;}
static boolean infection_fixture;
static struct player_datum *player_try_and_get(long index){if(infection_fixture&&VALID_INDEX(index,4))return &players[index];return index==1?&killer_player:NULL;}
static struct unit_datum *unit_try_and_get(long index){return index==7?&killer_unit:NULL;}
/* Simulate only object storage and the inventory insertion boundary. */
#define MAXIMUM_WEAPONS_PER_UNIT 4
enum { _unit_grenade_throw_idle=0 };
struct object_placement_data { long definition; };
static int creates,deletes;
static boolean reject;
struct weapon_magazine_definition {short rounds_loaded_maximum,rounds_total_maximum;};
struct weapon_definition {
 struct {struct {short count;struct weapon_magazine_definition entries[2];} magazines;} weapon;
};
struct weapon_datum {
 struct {long owner_player_index,parent_object_index;} object;
 long definition_index;
 struct {real age; struct {short rounds_loaded,rounds_total;} magazines[2];} weapon;
};
static struct weapon_definition weapon_def;
static struct weapon_datum held;
#define TAG_BLOCK_GET_ELEMENT(block, i, type) (&(block)->entries[i])
static struct unit_datum *unit_get(long index){return unit_try_and_get(index);}
static struct weapon_datum *weapon_try_and_get(long index){return index==held.definition_index||index==91?&held:NULL;}
static struct weapon_definition *weapon_definition_get(long index){(void)index;return &weapon_def;}
static void object_delete(long index){(void)index;deletes++;}
static void object_placement_data_new(struct object_placement_data *p,long def,long owner){
 (void)owner;p->definition=def;
}
static long object_new(struct object_placement_data *p){
 creates++;
 memset(&held,0,sizeof(held));
 held.object.parent_object_index=NONE;
 held.definition_index=p->definition;
 held.weapon.magazines[0].rounds_loaded=weapon_def.weapon.magazines.entries[0].rounds_loaded_maximum;
 return p->definition;
}
static boolean gun_game_allow_pick_up(long unit_index,long weapon_index);
static boolean unit_add_weapon_to_inventory(long index,long weapon,short mode){
 if(reject||mode!=2||!gun_game_allow_pick_up(index,weapon))return FALSE;
 killer_unit.unit.weapon_object_indices[0]=weapon;
 /* Native replace selects a desired slot before the draw animation completes. */
 killer_unit.unit.desired_weapon_index=0;
 return TRUE;
}
static struct { boolean objectives_bound; short last_human,survivors_safe;
 struct distributed_infection_state state;
 long participant[4],equipped_unit[4],killed_unit[4];
 struct {void (*player_added)(long);} slayer;
} infection;
#define infection_delete_skull(slot) ((void)0)
#define infection_reconcile_player(index) ((void)0)
static float inputs[2];
#define platform_log(...) ((void)0)
static boolean device_group_find_named(char const *name,short *id) {*id=!strcmp(name,"gs_inf_last_human");return TRUE;}
static float device_group_get_value(short id) {return inputs[id];}
static void device_group_set_actual_value(short id,float v) {inputs[id]=v;}
#include "under_test.inc"

static void wounded_killer(real body,real shield)
{
 memset(&killer_unit,0,sizeof(killer_unit));
 killer_unit.object.body_vitality=body;killer_unit.object.shield_vitality=shield;
 killer_unit.object.maximum_shield_vitality=1.0f;
 SET_FLAG(killer_unit.object.damage_flags,_object_shield_depleted_bit,TRUE);
 hardcore=TRUE;client=FALSE;
}

static void map_with_every_weapon(void)
{
 for(int weapon=0;weapon<NUMBER_OF_LOADOUT_WEAPONS;weapon++) map_has[weapon]=weapon>=_loadout_weapon_assault_rifle;
}

static struct distributed_infection_state valid_state(void)
{
 struct distributed_infection_state state;
 memset(&state,0,sizeof(state));
 state.game_number=3;state.revision=5;state.phase=_distributed_infection_active;state.winner=NONE;
 state.players[0].identity=11;state.players[0].role=_distributed_infection_role_human;state.players[0].score=2;
 state.players[1].identity=12;state.players[1].role=_distributed_infection_role_zombie;
 return state;
}

int main(int argc,char **argv)
{
 const char *case_name=argc>1?argv[1]:"";
 CASE("sanitize_defaults") {
  /* (a gametype saved before OpenCE's: every byte 0) */
  memset(&options,0,sizeof(options));
  game_modes_options_sanitize(&options);
  CHECK(options.mode==_game_mode_none&&!options.hardcore,"no mode");
  CHECK(options.infection_initial_zombies==1&&options.infection_zombie_speed==150&&
   options.infection_skull_damage==200&&options.infection_respawn_time==5,"Infection's defaults");
  CHECK(options.infection_countdown==0,"a countdown of 0 is one");
 } else CASE("options_default") {
  memset(&options,0xAA,sizeof(options));
  game_modes_options_default(&options);
  CHECK(options.mode==_game_mode_none&&!options.hardcore,"no mode, not Hardcore");
  CHECK(options.infection_countdown==10&&options.infection_zombie_shields&&options.gun_game_melee_demotes,
   "a countdown, zombies' shields, melee demotes");
  CHECK(options.time_limit==(short)0xAAAA,"the game type's own options left alone");
  game_modes_options_sanitize(&options);
  CHECK(options.infection_countdown==10&&options.infection_zombie_speed==150,"the defaults are in range");
 } else CASE("hardcore_restore") {
  wounded_killer(0.25f,0.0f);
  game_modes_player_killed(1,2,FALSE);
  CHECK(killer_unit.object.body_vitality==1.0f&&killer_unit.object.shield_vitality==1.0f,"health and shields restored");
  CHECK(!TEST_FLAG(killer_unit.object.damage_flags,_object_shield_depleted_bit),"the shields no longer depleted");
  wounded_killer(0.5f,2.0f);
  game_modes_player_killed(1,2,FALSE);
  CHECK(killer_unit.object.shield_vitality==2.0f,"an overshield kept");
 } else CASE("hardcore_no_restore") {
  wounded_killer(0.25f,0.0f);hardcore=FALSE;
  game_modes_player_killed(1,2,FALSE);
  CHECK(killer_unit.object.body_vitality==0.25f,"not Hardcore");
  wounded_killer(0.25f,0.0f);
  game_modes_player_killed(1,2,TRUE);
  CHECK(killer_unit.object.body_vitality==0.25f,"a betrayal");
  game_modes_player_killed(1,1,FALSE);
  CHECK(killer_unit.object.body_vitality==0.25f,"a suicide");
  game_modes_player_killed(NONE,2,FALSE);
  CHECK(killer_unit.object.body_vitality==0.25f,"no killer");
  client=TRUE;
  game_modes_player_killed(1,2,FALSE);
  CHECK(killer_unit.object.body_vitality==0.25f,"a client's copy of the kill");
  client=FALSE;
  SET_FLAG(killer_unit.object.damage_flags,_object_dead_bit,TRUE);
  game_modes_player_killed(1,2,FALSE);
  CHECK(killer_unit.object.body_vitality==0.25f,"a killer already dead");
 } else CASE("sanitize_range") {
  /* (another machine's, or a file's, out of range) */
  memset(&options,0xFF,sizeof(options));
  game_modes_options_sanitize(&options);
  CHECK(options.mode==_game_mode_none,"an unknown mode is none");
  CHECK(options.hardcore==TRUE&&options.infection_zombie_shields==TRUE&&options.gun_game_melee_demotes==TRUE,
   "booleans are 0 or 1");
  CHECK(options.infection_initial_zombies==1&&options.infection_zombie_speed==150&&options.infection_skull_damage==200&&
   options.infection_respawn_time==5&&options.infection_countdown==10,"out of range: the defaults");
  CHECK(options.gun_game_order==_gun_game_order_strongest_first,"an unknown order");
  for(int index=0;index<(int)sizeof(options.reserved);index++) CHECK(options.reserved[index]==0,"reserved cleared");
 } else CASE("sanitize_keeps") {
  memset(&options,0,sizeof(options));
  options.mode=_game_mode_infection;options.infection_initial_zombies=16;options.infection_zombie_speed=200;
  options.infection_skull_damage=100;options.infection_respawn_time=30;options.infection_countdown=30;
  options.gun_game_order=_gun_game_order_random;
  game_modes_options_sanitize(&options);
  CHECK(options.mode==_game_mode_infection&&options.infection_initial_zombies==16&&options.infection_zombie_speed==200&&
   options.infection_skull_damage==100&&options.infection_respawn_time==30&&options.infection_countdown==30&&
   options.gun_game_order==_gun_game_order_random,"values in range are kept");
 } else CASE("variant_mode") {
  struct game_variant variant;
  memset(&variant,0,sizeof(variant));memset(&options,0,sizeof(options));
  variant.game_engine_index=game_engine_slayer;
  options.mode=_game_mode_swat;
  CHECK(game_modes_variant_mode(&variant,&options)==_game_mode_swat,"SWAT, free for all");
  variant.universal_variant.teams=TRUE;
  CHECK(game_modes_variant_mode(&variant,&options)==_game_mode_swat,"SWAT, teams");
  options.mode=_game_mode_infection;
  CHECK(game_modes_variant_mode(&variant,&options)==_game_mode_infection,"Infection on teams");
  variant.universal_variant.teams=FALSE;
  CHECK(game_modes_variant_mode(&variant,&options)==_game_mode_none,"no Infection without teams");
  options.mode=_game_mode_gun_game;
  CHECK(game_modes_variant_mode(&variant,&options)==_game_mode_gun_game,"Gun Game, free for all");
  variant.universal_variant.teams=TRUE;
  CHECK(game_modes_variant_mode(&variant,&options)==_game_mode_none,"no Gun Game on teams");
  variant.universal_variant.teams=FALSE;variant.game_engine_index=game_engine_ctf;
  CHECK(game_modes_variant_mode(&variant,&options)==_game_mode_none,"Slayer's modes only");
  CHECK(game_modes_variant_mode(NULL,&options)==_game_mode_none&&game_modes_variant_mode(&variant,NULL)==_game_mode_none,
   "none without a gametype");
 } else CASE("round_result") {
  long limit=300*30;
  CHECK(infection_round_result(3,1,0,limit)==NONE,"humans and zombies left");
  CHECK(infection_objective_result(NONE,1)==NONE&&inputs[1]==1,"last survivor");
  inputs[0]=.49f;
  CHECK(infection_objective_result(NONE,2)==NONE&&!inputs[1],"early rescue");
  inputs[0]=.5f;
  CHECK(infection_objective_result(NONE,1)==0&&!inputs[1],"rescue");
  CHECK(infection_objective_result(1,0)==1&&infection_objective_result(2,0)==2,"rescued eliminated team");
  CHECK(infection_round_result(0,4,10,limit)==1,"no human left: the zombies");
  CHECK(infection_round_result(2,1,limit,limit)==0,"the time out: the humans");
  CHECK(infection_round_result(0,4,limit,limit)==1,"the last human turned as the time runs out: the zombies");
  CHECK(infection_round_result(2,1,limit*10,0)==NONE,"no time limit");
  CHECK(infection_round_result(3,0,10,limit)==0,"every zombie gone: the humans");
  CHECK(infection_round_result(0,0,10,limit)==2,"everyone gone: no one");
 } else CASE("infection_finish") {
  infection_fixture=TRUE;
  memset(infection.participant,0xff,sizeof(infection.participant));
  infection.state.winner=NONE;
  infection_player_added(0);
  infection.state.phase=_distributed_infection_active;
  infection_player_added(1);
  infection_player_killed_player(0,NONE,1,FALSE);
  infection_player_killed_player(0,NONE,1,FALSE);
  infection_player_added(0);
  CHECK(infection_get_player_score(0,_get_score_individual)==1,"duplicate death or join lost the kill");
  CHECK(infection_did_player_win(0)==NONE,"early win");
  infection_finish(infection_round_result(1,1,300,300));
  long revision=infection.state.revision;
  infection_finish(1);
  infection_player_added(2);
  CHECK(endings==1&&infection.state.revision==revision&&infection_did_player_win(2)==NONE,"late join changed result");
  client=TRUE;
  CHECK(infection_state_valid(&infection.state,0,revision)&&infection_did_player_win(0)==1&&
   infection_did_player_win(1)==0&&infection_get_player_score(0,_get_score_team)==1,"timeout result");
  players[0].network_player_data.name[0]='B';
  CHECK(infection_did_player_win(0)==NONE&&infection_get_player_score(0,_get_score_individual)==0,"slot reuse");
 } else CASE("mode_envelope") {
  /* Inject each writer result at the native dispatch boundary. */
  byte packet[2*sizeof(long)];
  infection_mode=FALSE;
  for(engine_type=game_engine_ctf;engine_type<=game_engine_bomb;engine_type++){
   mode_written=0;
   CHECK(!game_engine_write_network_state(packet,sizeof(packet)),"missing scores sent as postgame");
   mode_written=sizeof(long);
   CHECK(!game_engine_write_network_state(packet,sizeof(packet)-1),"oversized state");
   CHECK(game_engine_write_network_state(packet,sizeof(packet))==sizeof(packet),"exact fit");
  }
  engine_type=game_engine_stub;
  CHECK(game_engine_write_network_state(packet,sizeof(packet))==sizeof(long),"stateless mode");
 } else CASE("infection_wire") {
  byte live[sizeof(long)+sizeof(infection.state)],final[sizeof(live)];
  infection_fixture=TRUE;
  infection.state=valid_state();
  for(int i=0;i<2;i++){
   players[i].network_player_data.controller_index=i;
   infection.state.players[i].identity=infection_player_identity(i);
  }
  CHECK(game_engine_write_network_state(live,sizeof(live))==sizeof(live),"active snapshot");
  infection_finish(infection_round_result(1,1,300,300));
  CHECK(!game_engine_write_network_state(final,sizeof(final)-1),"partial result reported as sent");
  CHECK(game_engine_write_network_state(final,sizeof(final))==sizeof(final),"final snapshot");
  client=TRUE;
  for(int late=0;late<=1;late++){
   memset(&infection.state,0,sizeof(infection.state));
   infection.state.winner=NONE;
   game_engine_network_state_read=FALSE;
   game_engine_globals.postgame_state=endings=0;
   game_engine_read_network_state(final,sizeof(final)-1);
   CHECK(!game_engine_network_state_read&&!endings,"truncated result ended match");
   if(!late){
    game_engine_read_network_state(live,sizeof(live));
    CHECK(game_engine_network_state_read&&!endings&&infection_did_player_win(0)==NONE,"live result");
   }
   game_engine_read_network_state(final,sizeof(final));
   game_engine_read_network_state(live,sizeof(live));
   CHECK(endings==1&&infection_did_player_win(0)==1&&infection_did_player_win(1)==0,"stale result");
   game_engine_read_network_state(final,sizeof(final));
   CHECK(endings==1&&infection_get_player_score(0,_get_score_individual)==2,"repeated finish");
  }
 } else CASE("state_valid") {
  struct distributed_infection_state state=valid_state();
  CHECK(infection_state_valid(&state,3,5),"a state of the game, as new");
  CHECK(!infection_state_valid(&state,4,0),"another game's");
  CHECK(!infection_state_valid(&state,3,6),"older than the client's");
  state=valid_state();state.phase=_distributed_infection_finished+1;
  CHECK(!infection_state_valid(&state,3,0),"an unknown phase");
  state=valid_state();state.winner=1;
  CHECK(!infection_state_valid(&state,3,0),"a winner before the round is over");
  state.phase=_distributed_infection_finished;
  CHECK(infection_state_valid(&state,3,0),"a winner after");
  state.winner=2;
  CHECK(!infection_state_valid(&state,3,0),"no third side");
  state=valid_state();state.players[2].role=_distributed_infection_role_zombie+1;
  CHECK(!infection_state_valid(&state,3,0),"an unknown role");
  state=valid_state();state.players[2].role=_distributed_infection_role_human;
  CHECK(!infection_state_valid(&state,3,0),"a role with no player");
  state=valid_state();state.players[0].score=-1;
  CHECK(!infection_state_valid(&state,3,0),"a negative score");
  state=valid_state();state.players[0].score=INFECTION_MAXIMUM_SCORE+1;
  CHECK(!infection_state_valid(&state,3,0),"a score too large");
  state=valid_state();state.players[1].reserved[1]=1;
  CHECK(!infection_state_valid(&state,3,0),"reserved bytes set");
 } else if (!strcmp(case_name,"gun_game_inventory")||!strcmp(case_name,"gun_game_retry")||
            !strcmp(case_name,"gun_game_ammunition")) {
  weapon_def.weapon.magazines.count=1;
  weapon_def.weapon.magazines.entries[0].rounds_loaded_maximum=12;
  weapon_def.weapon.magazines.entries[0].rounds_total_maximum=120;
  map_with_every_weapon();
  options.gun_game_order=_gun_game_order_weakest_first;
  gun_game_levels_build();
  gun_game.slayer.get_player_score=score_of;
  gun_game.slayer.player_killed_player=slayer_engine_player_killed_player;
  players[1].team_index=1;
  players[0].unit_index=7;
  long *slots=killer_unit.unit.weapon_object_indices;
  held.object.parent_object_index=7;
  slots[0]=slots[1]=91;
  slots[2]=slots[3]=NONE;
  killer_unit.unit.desired_weapon_index=1;
  gun_game_postspawn(0);
  CHECK(creates==1&&deletes==1&&slots[0]==100+gun_game.levels[0]&&slots[1]==NONE,"replace shared slots once");
  CHECK(killer_unit.unit.desired_weapon_index==0&&!gun_game.equipping,"select replacement");
  CHECK(killer_unit.unit.current_weapon_index==NONE,"draw still pending");
  gun_game_player_update_each_tick(0);
  CHECK(creates==1&&deletes==1,"do not restart the draw with another weapon");
  killer_unit.unit.current_weapon_index=0;
  CHECK(gun_game_allow_pick_up(7,slots[0])&&!gun_game_allow_pick_up(7,91),"only ready held weapon");
  if (!strcmp(case_name,"gun_game_inventory")) {
   gun_game_player_killed_player(0,NONE,1,FALSE);
   client=TRUE;
   gun_game_player_update_each_tick(0);
   CHECK(creates==1&&deletes==1,"client may not replace inventory");
   client=FALSE;
   killer_unit.unit.grenade_throw_state=1;
   gun_game_player_update_each_tick(0);
   CHECK(creates==1&&deletes==1,"wait for grenade");
   killer_unit.unit.grenade_throw_state=_unit_grenade_throw_idle;
   gun_game_player_update_each_tick(0);
   gun_game_player_update_each_tick(0);
   CHECK(creates==2&&deletes==2&&slots[0]==100+gun_game.levels[1],"advance once after kill");
   gun_game_postspawn(0);
   gun_game_player_update_each_tick(0);
   CHECK(creates==3&&deletes==3&&slots[0]==100+gun_game.levels[1],"respawn once at earned level");
   slots[0]=NONE;
   gun_game_player_update_each_tick(0);
   CHECK(creates==4&&slots[0]==100+gun_game.levels[1],"empty desired slot must retry");
   slots[0]=92; /* Object removed before the desired slot cleared. */
   client=TRUE;
   gun_game_player_update_each_tick(0);
   CHECK(creates==4&&slots[0]==92,"client cannot repair a stale slot");
   client=FALSE;
   gun_game_player_update_each_tick(0);
   gun_game_player_update_each_tick(0);
   CHECK(creates==5&&deletes==3&&slots[0]==100+gun_game.levels[1],"repair stale draw once at earned level");
   /* A transferred weapon still exists but belongs to the other player.
    * Repair the slot without deleting that player's weapon. */
   int issued=creates,removed=deletes;
   held.object.owner_player_index=1;
   killer_unit.unit.current_weapon_index=0;
   gun_game_player_update_each_tick(0);
   CHECK(creates==issued+1&&deletes==removed,"deleted another player's weapon");
   held.object.parent_object_index=8;
   killer_unit.unit.current_weapon_index=0;
   gun_game_player_update_each_tick(0);
   CHECK(creates==issued+2&&deletes==removed,"deleted a different unit's weapon");
  } else if (!strcmp(case_name,"gun_game_ammunition")) {
   held.weapon.magazines[0].rounds_loaded=1;
   gun_game_player_update_each_tick(0);
   CHECK(creates==1&&held.weapon.magazines[0].rounds_loaded==1,"keep the last shot");
   held.weapon.magazines[0].rounds_loaded=0;
   held.weapon.magazines[0].rounds_total=1;
   gun_game_player_update_each_tick(0);
   CHECK(creates==1&&held.weapon.magazines[0].rounds_total==1,"reserve is reloadable");
   held.weapon.magazines[0].rounds_total=0;
   weapon_def.weapon.magazines.count=2;
   weapon_def.weapon.magazines.entries[1].rounds_loaded_maximum=2;
   held.weapon.magazines[1].rounds_loaded=2;
   gun_game_player_update_each_tick(0);
   CHECK(creates==1,"second magazine still has ammunition");
   held.weapon.magazines[1].rounds_loaded=0;
   client=TRUE;
   gun_game_player_update_each_tick(0);
   CHECK(creates==1&&deletes==1,"guest never refills");
   client=FALSE;
   gun_game_player_update_each_tick(0);
   gun_game_player_update_each_tick(0);
   CHECK(creates==2&&deletes==2&&held.weapon.magazines[0].rounds_loaded==12,"host replaces once with a full magazine");
   memset(&weapon_def,0,sizeof(weapon_def));
   weapon_def.weapon.magazines.count=1;
   held.weapon.age=0.99f;
   gun_game_player_update_each_tick(0);
   CHECK(creates==2,"battery with an empty magazine slot is still charged");
   held.weapon.age=1.0f;
   gun_game_player_update_each_tick(0);
   CHECK(creates==3&&deletes==3&&held.weapon.age==0.0f,"replace empty battery");
   weapon_def.weapon.magazines.count=0;
   gun_game_player_update_each_tick(0);
   CHECK(creates==3,"charged battery without magazine");
   held.weapon.age=1.0f;
   gun_game_player_update_each_tick(0);
   CHECK(creates==4&&deletes==4,"replace spent battery without magazine");
  } else {
   held.weapon.magazines[0].rounds_loaded=0;
   reject=TRUE;
   gun_game_player_update_each_tick(0);
   CHECK(creates==2&&deletes==3&&slots[0]==NONE&&!gun_game.equipping,"clean up rejected replacement");
   reject=FALSE;
   gun_game_player_update_each_tick(0);
   CHECK(creates==3&&deletes==3&&slots[0]==100+gun_game.levels[0],"retry empty hand");
  }
 } else if (!strcmp(case_name,"gun_game_victory")||!strcmp(case_name,"gun_game_short_victory")) {
  int levels=!strcmp(case_name,"gun_game_victory")?8:3;
  options.gun_game_order=_gun_game_order_strongest_first;
  for(int i=0;i<levels;i++)map_has[gun_game_strongest_first[i]]=TRUE;
  gun_game.slayer.get_player_score=score_of;
  gun_game.slayer.player_killed_player=slayer_engine_player_killed_player;
  gun_game.slayer.player_update_each_tick=slayer_player_update;
  match.universal_variant.score_to_win=50;
  CHECK(gun_game_initialize_for_new_map()&&match.universal_variant.score_to_win==levels,"wrong win target");
  players[0].unit_index=7;players[1].team_index=1;
  weapon_def.weapon.magazines.count=1;
  weapon_def.weapon.magazines.entries[0].rounds_loaded_maximum=12;
  for(int i=0;i<4;i++)killer_unit.unit.weapon_object_indices[i]=NONE;
  killer_unit.unit.current_weapon_index=killer_unit.unit.desired_weapon_index=NONE;
  gun_game_postspawn(0);
  for(int i=0;i<levels;i++) {
   CHECK(!endings&&creates==i+1&&killer_unit.unit.weapon_object_indices[0]==100+gun_game_strongest_first[i],
         "incorrect promotion before kill %d",i+1);
   killer_unit.unit.current_weapon_index=0;
   gun_game_player_killed_player(0,NONE,1,FALSE);
   client=TRUE;
   gun_game_player_update_each_tick(0);
   CHECK(!endings&&creates==i+1,"client ended match or granted a weapon");
   client=FALSE;
   gun_game_player_update_each_tick(0);
   CHECK(slayer_get_score(0,_get_score_team)==i+1&&endings==(i+1==levels),"victory at wrong score");
  }
  CHECK(creates==levels&&deletes==levels-1,"ladder advanced beyond final weapon");
 } else if (!strcmp(case_name,"gun_game_kills")||!strcmp(case_name,"gun_game_demotion")) {
  map_with_every_weapon();
  options.gun_game_order=_gun_game_order_weakest_first;
  gun_game_levels_build();
  gun_game.slayer.get_player_score=score_of;
  gun_game.slayer.player_killed_player=slayer_engine_player_killed_player;
  players[1].team_index=1;
  if (!strcmp(case_name,"gun_game_kills")) {
   for(int kill=0;kill<8;kill++) {
    CHECK(gun_game.levels[gun_game_player_level(0)]==gun_game_strongest_first[7-kill],"weapon at kill %d",kill);
    gun_game_player_killed_player(0,NONE,1,FALSE);
    client=TRUE;
    gun_game_player_killed_player(0,NONE,1,FALSE);
    client=FALSE;
    CHECK(score_of(0,0)==kill+1&&slayer_globals.team_score[0]==kill+1,"count kill once");
   }
   CHECK(gun_game_player_level(0)==7,"winning score stays within the weapon list");
  } else {
   gun_game_player_killed_player(1,NONE,0,FALSE);
   melee=TRUE;
   options.gun_game_melee_demotes=FALSE;
   gun_game_player_killed_player(0,NONE,1,FALSE);
   CHECK(gun_game_player_level(1)==1,"demotion disabled");
   options.gun_game_melee_demotes=TRUE;
   client=TRUE;
   gun_game_player_killed_player(0,NONE,1,FALSE);
   CHECK(gun_game_player_level(1)==1,"client must not demote");
   client=FALSE;
   gun_game_player_killed_player(0,NONE,1,FALSE);
   CHECK(score_of(1,0)==0&&slayer_globals.team_score[1]==0,"host demotes once");
   gun_game_player_killed_player(1,NONE,1,TRUE);
   CHECK(score_of(1,0)==0,"suicide at first level");
  }
 } else CASE("gun_game_order") {
  map_with_every_weapon();memset(&options,0,sizeof(options));
  options.gun_game_order=_gun_game_order_strongest_first;
  gun_game_levels_build();
  CHECK(gun_game.level_count==8,"every weapon: %d",gun_game.level_count);
  CHECK(gun_game.levels[0]==_loadout_weapon_rocket_launcher&&gun_game.levels[7]==_loadout_weapon_pistol,
   "the rocket launcher first, the pistol last");
  options.gun_game_order=_gun_game_order_weakest_first;
  gun_game_levels_build();
  CHECK(gun_game.levels[0]==_loadout_weapon_pistol&&gun_game.levels[7]==_loadout_weapon_rocket_launcher,
   "the pistol first");
 } else CASE("gun_game_missing") {
  map_with_every_weapon();memset(&options,0,sizeof(options));
  map_has[_loadout_weapon_shotgun]=FALSE;map_has[_loadout_weapon_needler]=FALSE;
  gun_game_levels_build();
  CHECK(gun_game.level_count==6,"the map's weapons only: %d",gun_game.level_count);
  for(int level=0;level<gun_game.level_count;level++)
   CHECK(gun_game.levels[level]!=_loadout_weapon_shotgun&&gun_game.levels[level]!=_loadout_weapon_needler,"none missing");
 } else CASE("gun_game_random") {
  map_with_every_weapon();memset(&options,0,sizeof(options));
  options.gun_game_order=_gun_game_order_random;draws=0;
  gun_game_levels_build();
  CHECK(draws==7&&gun_game.level_count==8,"the host draws the order");
  CHECK(gun_game.levels[0]!=_loadout_weapon_rocket_launcher,"in another order");
  client=TRUE;draws=0;
  gun_game_levels_build();
  CHECK(draws==0&&gun_game.level_count==8,"a client draws nothing, its list as long");
  client=FALSE;
 } else CASE("kind") {
  struct game_variant variant;
  memset(&variant,0,sizeof(variant));memset(&options,0,sizeof(options));
  variant.game_engine_index=game_engine_slayer;variant.universal_variant.teams=TRUE;
  CHECK(game_modes_kind(&variant,&options)==0,"a stock gametype has no kind");
  CHECK(game_modes_kind_name(game_engine_slayer,0,TRUE)==NULL,"named by its engine");
  options.mode=_game_mode_infection;options.hardcore=TRUE;
  CHECK(game_modes_kind(&variant,&options)==(_game_mode_infection|0x80),"Infection, Hardcore");
  CHECK(!wcscmp(game_modes_kind_name(game_engine_slayer,game_modes_kind(&variant,&options),FALSE),
   L"HARDCORE INFECTION"),"in full");
  CHECK(!wcscmp(game_modes_kind_name(game_engine_slayer,game_modes_kind(&variant,&options),TRUE),L"HC INFECTION"),
   "abbreviated");
  options.mode=_game_mode_gun_game;
  CHECK(game_modes_kind(&variant,&options)==0x80,"a mode the teams do not allow is none");
  variant.game_engine_index=game_engine_ctf;options.mode=_game_mode_none;
  CHECK(!wcscmp(game_modes_kind_name(game_engine_ctf,game_modes_kind(&variant,&options),TRUE),L"HC CTF"),"HC CTF");
  CHECK(!wcscmp(game_modes_kind_name(game_engine_slayer,_game_mode_swat,TRUE),L"SWAT"),"SWAT");
  CHECK(game_modes_kind_name(game_engine_slayer,GAME_MODES_KIND_EXTRACTION,TRUE) &&
        !wcscmp(game_modes_kind_name(game_engine_slayer,GAME_MODES_KIND_EXTRACTION,TRUE),L"Extraction") &&
        !wcscmp(game_modes_kind_name(game_engine_slayer,GAME_MODES_KIND_EXTRACTION,FALSE),L"EXTRACTION"),
        "regional Extraction fits the row and uses the full label in details");
 } else CASE("kind_untrusted") {
  CHECK(game_modes_kind_name(game_engine_ctf,_game_mode_swat,TRUE)==NULL,"a mode of CTF is none");
  CHECK(game_modes_kind_name(game_engine_ctf,GAME_MODES_KIND_EXTRACTION,TRUE)==NULL,
        "the Extraction label cannot override another engine");
  CHECK(!wcscmp(game_modes_kind_name(game_engine_oddball,_game_mode_infection|0x80,TRUE),L"HC ODDBALL"),
   "Hardcore kept, the mode not");
  CHECK(game_modes_kind_name(game_engine_slayer,0x7F,TRUE)==NULL,"a mode this build does not know");
  CHECK(game_modes_kind_name(game_engine_none,0x80,TRUE)==NULL,"no engine (co-op)");
  CHECK(game_modes_kind_name(99,0x80,TRUE)==NULL,"an engine this build does not know");
 } else return 2;
 return 0;
}
