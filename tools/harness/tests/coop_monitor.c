#include "harness.h"
#include <stdarg.h>
#include <math.h>
#define NONE (-1)
#define PIN(v,l,h) ((v)<(l)?(l):((v)>(h)?(h):(v)))
#define MAX(a,b) ((a)>(b)?(a):(b))
#define VALID_INDEX(i,n) ((i)>=0&&(i)<(n))
#define COOP_ENEMIES_SPREAD_SPOTS 90
#define BIT_VECTOR_SIZE_IN_LONGS(n) (((n)+31)/32)
#define SET_FLAG(v,n,b) ((b)?((v)|=1UL<<(n)):((v)&=~(1UL<<(n))))
#define csmemset memset
#define TAG_BLOCK_GET_ELEMENT(b,i,t) (&((t *)(b)->address)[i])
enum {_game_difficulty_level_easy,_game_difficulty_level_normal,_game_difficulty_level_hard,_game_difficulty_level_impossible};
enum {_unique_leader_type_normal,_unique_leader_type_random,_unique_leader_type_sergeant_johnson,_unique_leader_type_sergeant_lehto,_unique_leader_type_none};
struct block {short count;void *address;};
struct tag_reference {long index;};
struct actor_starting_location {real_point3d position;short actor_variant_index;};
struct squad_definition {char *name;short actor_palette_index,min_count,max_count,platoon_index,unique_leader_type,major_upgrade;struct block starting_locations;};
struct platoon_definition {char *name;};
struct firing_position_definition {real_point3d position;};
struct encounter_definition {char *name;struct block squads,platoons,firing_positions;};
struct encounter_datum {short unique_leader_count,original_count;};
struct actor_variant_definition {struct tag_reference actor_reference,major_upgrade_reference;};
struct actor_definition {short type;};
struct scenario {struct block ai_encounters,ai_actor_palette,structure_bsp_references;};
static struct actor_starting_location locations[2];
static struct squad_definition squads[2];
static struct encounter_definition encounters[1];
static struct tag_reference palette[4];
static struct actor_variant_definition variants[4];
static struct actor_definition definitions[4];
static struct scenario scenario;
static struct encounter_datum encounter;
static struct {int ai_initialized_for_map;} globals={1},*ai_globals=&globals;
static struct {int print_placement;} ai_debug;
static int extra=3,extra_queries,placed[4],upgrade_choice;
static real_point3d last_position;
static struct scenario *global_scenario_get(void){return &scenario;}
static struct encounter_datum *encounter_get(long i){(void)i;return &encounter;}
static struct encounter_definition *encounter_get_definition(long i){(void)i;return encounters;}
static struct actor_variant_definition *actor_variant_definition_get(long i){CHECK(VALID_INDEX(i,4),"variant index");return &variants[i];}
static struct actor_definition *actor_definition_get(long i){CHECK(VALID_INDEX(i,4),"actor index");return &definitions[i];}
static short encounter_get_actor_starting_location(long e,short s,int spawning){(void)e;(void)s;(void)spawning;return 0;}
static int game_time_get(void){return 1;}
static int coop_enemies_spread_position(real_point3d const *p,short n,long *taken,real_point3d *out){(void)n;(void)taken;*out=*p;out->x+=1;return 1;}
static int coop_enemies_fallback_position(real_point3d const *p,short n,real_point3d *out){(void)n;*out=*p;return 1;}
static int crowded;
static int coop_enemies_extra_location(long e,short s,short start,short n,struct actor_variant_definition const *variant,struct actor_starting_location *out){
 (void)e;(void)s;(void)n;(void)variant;
 if(crowded)return FALSE;
 *out=locations[start];out->position.x+=1;return TRUE;
}
static void ai_get_major_upgrade_chance(short choice,int *upgrade,int *random,float *chance){(void)choice;*upgrade=upgrade_choice;*random=0;*chance=0;}
static int ai_consider_major_upgrade(long e,short s,float c){(void)e;(void)s;(void)c;return 0;}
static int extras_placed;
static long actor_place_squad_member(long v,long e,long s,struct actor_starting_location *p,int upgrade,short initial,boolean scaled){extras_placed+=scaled;(void)e;(void)s;(void)initial;if(upgrade)v=variants[v].major_upgrade_reference.index;placed[v]++;last_position=p->position;return 1;}
static int game_difficulty_level_get(void){return _game_difficulty_level_normal;}
static void console_printf(int b,char const *fmt,...){(void)b;(void)fmt;}
static void error(int kind,char const *fmt,...){(void)kind;(void)fmt;}
#define _error_silent 0
static void match_vassert(char const *f,int line,int condition,void *p){(void)f;(void)line;(void)p;CHECK(condition,"assertion");}
static int random_range(int a,int b){(void)b;return a;}
static void encounter_update_status(long i){(void)i;}
static void encounters_test_activation(void){}
static short coop_enemies_extra_count(long e,short n){(void)e;extra_queries++;return extra*n;}
static short squad_get_actor_type(struct squad_definition *s);
enum {_actor_action_obey=2,_swarm_component_obey_bit=1};
enum {_object_type_biped=1,_unit_state_idle=2,_unit_state_turn_left,_unit_state_turn_right,_animation_base};
struct animation {short type,frame_count;};
static struct animation loop={_animation_base,31};
static struct animation_graph {struct block animations;} graph_fixture={{1,&loop}};
#define animation_graph_definition_get(i) (&graph_fixture)
struct unit_datum {
 struct {long actor_index,swarm_actor_index,player_index;unsigned short campaign_extra_marker;struct {short state;} animation;} unit;
 struct {short type;long parent_object_index;
  struct {long animation_graph_index;struct {short index,frame_index;} state;} animation;
 } object;
};
struct actor_datum {
 struct {int swarm,swarm_cache_index,squad_index;} meta;
 struct {int action,last_command_list_time;
  struct {struct {int command_list_index,simple_control,complex_control;} obey;} action_data;
 } state;
};
struct swarm_datum {int unit_count,unit_indices[2],component_indices[2];};
struct swarm_component_datum {int flags,obey;};
static struct unit_datum members[2];
static struct actor_datum actors[2];
static struct swarm_datum swarm_data={2,{0,1},{0,1}};
static struct swarm_component_datum components[2]={{2,1},{2,3}};
static long object_list_get_first(long count,long *ref){(void)count;return *ref=0;}
static long object_list_get_next(long count,long *ref){return ++*ref<count?*ref:NONE;}
static struct unit_datum *unit_try_and_get(long i){return &members[i];}
static struct actor_datum *actor_get(long i){return &actors[i];}
static struct swarm_datum *swarm_get(long i){(void)i;return &swarm_data;}
static struct swarm_component_datum *swarm_component_get(long i){return &components[i];}
static short ai_scripting_command_list_status_internal(long a,long u,int c,int *s,int *x){
 (void)a;(void)u;(void)c;(void)x;return (short)*s;
}
struct location {short cluster_index;};
static int regional,waiting,alive=1;
static short global_structure_bsp_index;
static int scenario_uses_regional_gameplay(struct scenario *s){(void)s;return regional;}
static void scenario_location_from_point(struct location *l,real_point3d const *p){
 l->cluster_index=p->x==10&&!global_structure_bsp_index?NONE:0;
}
static void coop_enemies_wait_for_bsp(long e,short s,short n){
 CHECK(e==0&&s==0&&n==1+2*waiting,"deferred wrong start");waiting++;
}
struct encounter_actor_iterator {int next;};
static struct encounter_datum *encounter_try_and_get(long i){return i==0?&encounter:NULL;}
static void encounter_actor_iterator_new(struct encounter_actor_iterator *it,long i){(void)i;it->next=alive;}
static struct actor_datum *encounter_actor_iterator_next(struct encounter_actor_iterator *it){
 if(!it->next)return NULL;
 it->next=0;return &actors[0];
}
#include "under_test.inc"
static short squad_get_actor_type(struct squad_definition *s){return definitions[variants[palette[s->actor_palette_index].index].actor_reference.index].type;}

int main(int argc,char **argv)
{
 const char *case_name=argc>1?argv[1]:"";
 for(int i=0;i<4;i++){palette[i].index=i;variants[i].actor_reference.index=i;variants[i].major_upgrade_reference.index=NONE;definitions[i].type=_actor_sentinel;}
 definitions[1].type=_actor_monitor;definitions[2].type=_actor_grunt;
 for(int i=0;i<2;i++){locations[i].actor_variant_index=NONE;locations[i].position.x=10+i;squads[i].min_count=squads[i].max_count=1;squads[i].unique_leader_type=_unique_leader_type_none;squads[i].starting_locations=(struct block){1,&locations[i]};}
 encounters[0].name="fixture";encounters[0].squads=(struct block){1,squads};
 scenario.ai_encounters=(struct block){1,encounters};scenario.ai_actor_palette=(struct block){4,palette};
 CASE("monitor") {squads[0].actor_palette_index=1;encounter_create(0,NONE,NONE);CHECK(placed[1]==1&&!extra_queries,"Monitor squad must retain exactly its authored actor without scaling queries");}
 else CASE("idle") {
  struct unit_datum *u=members;
  real a=coop_enemies_facing_offset(4,2,1);
  CHECK(a==coop_enemies_facing_offset(65540,2,1)&&fabsf(a)<=FACING_VARIATION&&
        a!=coop_enemies_facing_offset(4,2,2),"facing used datum salt or ignored ordinal");
  u->object.type=_object_type_biped;u->object.parent_object_index=NONE;u->unit.player_index=NONE;
  u->object.animation.state.frame_index=NONE;
  unit_campaign_extra_idle(7,u);
  CHECK(u->object.animation.state.frame_index==NONE,"ordinary unit changed");
  u->unit.campaign_extra_marker=CAMPAIGN_EXTRA_MARKER;
  unit_campaign_extra_idle(7,u);
  short phase=u->object.animation.state.frame_index;
  CHECK(phase>=0&&phase<loop.frame_count,"bad idle frame");
  u->unit.campaign_extra_marker=CAMPAIGN_EXTRA_REPLICA;
  u->object.animation.state.frame_index=NONE;
  unit_campaign_extra_idle(65543,u);
  CHECK(phase==u->object.animation.state.frame_index,"peer salt changed phase");
  u->object.animation.state.frame_index=NONE;
  for(short state=_unit_state_idle;state<=_unit_state_turn_right;state++){
   u->unit.animation.state=state;unit_campaign_extra_idle(7,u);
   CHECK(u->object.animation.state.frame_index==NONE,"restarted turn or idle");
  }
  u->unit.animation.state=0;u->object.parent_object_index=1;unit_campaign_extra_idle(7,u);
  CHECK(u->object.animation.state.frame_index==NONE,"seated passenger varied");
  u->object.parent_object_index=NONE;loop.frame_count=1;unit_campaign_extra_idle(7,u);
  CHECK(u->object.animation.state.frame_index==NONE,"one-frame clip varied");
 }
 else CASE("spacing") {
  struct firing_position_definition spots[]={{{5,0,0}},{{2,0,0}},{{1,0,0}},{{3,0,0}},{{0,0,3}}};
  real_point3d origin={0,0,0},out;
  struct coop_size size={0.45f,1.7f};
  encounters[0].firing_positions=(struct block){5,spots};
  coop_enemies_stander_add(&origin,0.4f);
  CHECK(!coop_enemies_stander_near(&spots[2].position,0.15f),"small biped rejected");
  CHECK(coop_enemies_stander_near(&spots[2].position,size.radius),"wide biped overlapped");
  CHECK(coop_enemies_firing_position(encounters,&origin,&size,&out)&&out.x==3,"nearest free fallback lost");
  coop_enemies_stander_add(&out,size.radius);
  CHECK(coop_enemies_firing_position(encounters,&origin,&size,&out)&&out.x==5,"reused reserved start");
  coop_enemies_stander_add(&out,size.radius);
  CHECK(!coop_enemies_firing_position(encounters,&origin,&size,&out),"used blocked or wrong-floor start");
 }
 else CASE("wait") {
  scenario.structure_bsp_references.count=2;squads[0].starting_locations.count=2;
  encounter_create(0,NONE,NONE);
  CHECK(waiting==2&&placed[0]==2&&extras_placed==1,"authored or loaded start delayed");
  CHECK(!encounter_retry_extra(0,0,1)&&placed[0]==2,"placed on unavailable ground");
  CHECK(encounter_extra_squad_alive(0,0)&&!encounter_extra_squad_alive(0,1)&&
        !encounter_extra_squad_alive(1,0),"wrong encounter or squad");
  alive=0;CHECK(!encounter_extra_squad_alive(0,0),"empty squad considered alive");
  global_structure_bsp_index=1;
  CHECK(encounter_retry_extra(0,0,1)&&placed[0]==3&&extras_placed==2,"did not release at switch");
  global_structure_bsp_index=0;regional=1;
  CHECK(!encounter_extra_waits(squads,1),"camera BSP gated independent region");
 }
 else CASE("script") {
  members[0].unit.actor_index=0;members[1].unit.actor_index=1;
  members[1].unit.campaign_extra_marker=CAMPAIGN_EXTRA_MARKER;
  actors[0].state.last_command_list_time=NONE;
  actors[1].state.action=_actor_action_obey;
  actors[1].state.action_data.obey.simple_control=3;
  CHECK(!ai_scripting_command_list_status(2),"extra actor blocked authored command");
  actors[1].state.action=0;
  CHECK(!ai_scripting_command_list_status(2),"extra actor extended completion grace period");
  actors[0].state.last_command_list_time=0;
  CHECK(ai_scripting_command_list_status(2)==1,"authored completion grace period lost");
  members[0].unit.actor_index=members[1].unit.actor_index=NONE;
  members[0].unit.swarm_actor_index=members[1].unit.swarm_actor_index=0;
  actors[0].meta.swarm=TRUE;actors[0].state.action=_actor_action_obey;
  CHECK(ai_scripting_command_list_status(2)==1,"shared swarm excluded authored member or included extra");
  members[1].unit.campaign_extra_marker=0;
  CHECK(ai_scripting_command_list_status(2)==3,"ordinary swarm status changed");
 }
 else CASE("combat") {
  crowded=1;encounter_create(0,NONE,NONE);
  CHECK(placed[0]==1&&!extras_placed,"crowded start stacked extra enemies or lost authored actor");
  crowded=0;
  for(int i=0;i<4;i++){extras_placed=0;extra=i;memset(placed,0,sizeof(placed));encounter_create(0,NONE,NONE);CHECK(placed[0]==1+i&&extras_placed==i,"Sentinel scaling or extra identity changed");}}
 else CASE("mixed") {encounters[0].squads.count=2;squads[0].actor_palette_index=1;squads[1].actor_palette_index=2;encounter_create(0,NONE,NONE);CHECK(placed[1]==1&&placed[2]==4&&extra_queries==1,"Monitor exemption must not suppress combat squads in the same encounter");}
 else CASE("override") {locations[0].actor_variant_index=1;CHECK(!encounter_place_actor(0,0,0,FALSE,1)&&!placed[1],"starting-location override created an extra Monitor");}
 else CASE("upgrade") {variants[0].major_upgrade_reference.index=1;upgrade_choice=1;CHECK(!encounter_place_actor(0,0,0,FALSE,1)&&!placed[1],"major upgrade created an extra Monitor");upgrade_choice=0;CHECK(encounter_place_actor(0,0,0,FALSE,1)&&placed[0]==1,"unused major upgrade suppressed a Sentinel");}
 else CASE("original") {locations[0].actor_variant_index=1;CHECK(encounter_place_actor(0,0,0,TRUE,0)&&placed[1]==1&&last_position.x==10,"authored Monitor placement changed");}
 else CASE("inactive") {globals.ai_initialized_for_map=0;squads[0].actor_palette_index=1;encounter_create(0,NONE,NONE);CHECK(!placed[1]&&!extra_queries,"uninitialized AI placed actors");}
 else return 2;
 return 0;
}
