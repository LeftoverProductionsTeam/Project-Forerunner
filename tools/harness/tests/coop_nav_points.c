/* Real HUD activation/clearing and co-op cache/replay against bounded viewers. */
#include "harness.h"
#define MAXIMUM_LOCAL_PLAYERS 4
#define MAXIMUM_NUMBER_OF_LOCAL_PLAYERS 4
#define VALID_INDEX(i,n) ((i)>=0&&(i)<(n))
#define _object_mask_all 1
#define _object_dead_bit 0
#ifndef TEST_FLAG
#define TEST_FLAG(x,b) ((x)&(1u<<(b)))
#endif
#define _object_mask_unit 2
#define _object_mask_item 4
#define csmemset memset
#define NUMBEROF(a) (sizeof(a)/sizeof((a)[0]))
#define HALO_PORT_MAXIMUM_NETWORK_MACHINES 2
#define MAXIMUM_TRACKED_PLAYERS HALO_PORT_MAXIMUM_NETWORK_PLAYERS
#define MAXIMUM_LOCAL_PLAYERS 4
#define _error_silent 0
#include "types.inc"
struct tag_block {long count;void *address;};
struct player_datum {short local_player_index;long team_index,unit_index;boolean quit_out_of_game;};
static struct player_datum players[3]={{0,1,0x10010,FALSE},{1,3,0x10011,FALSE},{NONE,2,0x10012,FALSE}};
static long player_handles[3]={0x10000,0x10001,0x10002};
static struct hud_nav_point_player_datum views[MAXIMUM_LOCAL_PLAYERS];
static struct {struct {struct tag_block arrows;} waypoint;} hud_definition;
static struct object_datum {long definition_index;struct {short name_index; unsigned damage_flags;} object;} object={0x4001,{NONE}};
static boolean stale,deleted,item_replica;
static int role=1,sent;
static struct scenario {struct tag_block cutscene_flags;} scenario_state;
static struct coop_script_hud host_hud_state,checkpoint_hud_state;
static struct coop_checkpoint_players checkpoint_players;
static struct {boolean refresh,joined;long machines[2];short machine_count;boolean objective_pending;
	boolean objective_waiting[HALO_PORT_MAXIMUM_NETWORK_MACHINES];} host_resend;
enum {_coop_event_hud,_coop_event_nav_point,_coop_event_reverted};
enum {_coop_hud_objective};
struct distributed_coop_event {byte type;short value;long target,object_index;real reals[1];short name_index;long definition_index;};
static struct distributed_coop_event events[MAXIMUM_QUEUED_EVENTS];
static int queue_used,queue_limit=MAXIMUM_QUEUED_EVENTS;
static struct {struct {long player,team;boolean seen;} nav_players[MAXIMUM_LOCAL_PLAYERS];} coop_presentation;
struct data_iterator {int slot;long datum_index;};
static void *player_data;
static void data_iterator_new(struct data_iterator *iterator,void *data){(void)data;iterator->slot=NONE;}
static void *data_iterator_next(struct data_iterator *iterator){int i=++iterator->slot;if(i==3)return NULL;iterator->datum_index=player_handles[i];return &players[i];}
static struct player_datum *player_try_and_get(long index)
{int i;for(i=0;i<3;i++)if(player_handles[i]==index)return &players[i];return NULL;}
static struct player_datum *player_get(long index)
{struct player_datum *p=player_try_and_get(index);CHECK(p,"invalid native player");return p;}
static short local_player_get_next(short previous){return previous<1?(short)(previous+1):NONE;}
static long local_player_get_player_index(short local){return player_handles[local]+(stale&&local==0?0x10000:0);}
static struct hud_nav_point_player_datum *get_nav_point_datum(short local)
{CHECK(VALID_INDEX(local,MAXIMUM_LOCAL_PLAYERS),"out of bounds local HUD");return &views[local];}
static struct {int count;long audience[MAXIMUM_QUEUED_EVENTS];} coop_events;
static boolean coop_host(void){return role==1;}
static boolean coop_game(void){return role==1 || role==2;}
static boolean network_regional_independent_bsp_ready(void){return role==3||role==4;}
static long reconnect_machine=NONE;
static long distributed_player_machine(short index){return index==2?1:index==0?reconnect_machine:NONE;}
static boolean coop_client(void){return role==2;}
static struct distributed_coop_event *event_new(byte kind)
{struct distributed_coop_event *e;if((role!=1&&role!=3)||queue_used==queue_limit)return NULL;if(kind==_coop_event_nav_point)sent++;
 e=&events[queue_used++];coop_events.count=queue_used;memset(e,0,sizeof(*e));e->name_index=NONE;e->definition_index=NONE;return e;}
#define global_scenario_get() (&scenario_state)
#define hud_globals (&hud_definition)
static void *object_try_and_get_and_verify_type(long index,int mask)
{int i;for(i=0;i<3;i++)if(index==players[i].unit_index)return &object;
 if(mask==_object_mask_all&&index==0x1234002a&&!deleted)return &object;
 if(mask==_object_mask_all&&index>=0x9100&&index<0x9100+MAXIMUM_NAV_POINTS)return &object;
 return mask!=_object_mask_unit&&(mask!=_object_mask_item||item_replica)&&!deleted&&index==0x9001?&object:NULL;}
#define DATUM_INDEX_NEW(index,salt) ((long)((index)|((salt)<<16)))
static struct object_header_datum {short identifier;} local_header={0x1234};
static int header_reads;
static struct object_header_datum *object_header_try_and_get(long slot) {
 header_reads++;
 return slot==42&&!deleted?&local_header:NULL;
}
static long object_index_from_name_index(short name){return name==7&&!deleted&&!item_replica?0x9001:NONE;}
static long player_index_from_unit_index(long unit)
{int i;for(i=0;i<3;i++)if(unit==players[i].unit_index)return player_handles[i];return NONE;}
static void error(int level,char const *text,...){(void)level;CHECK(!strncmp(text,"co-op: reverted",15)||!strncmp(text,"co-op: objective",16),"unexpected native HUD error: %s",text);}
static long machine_players[HALO_PORT_MAXIMUM_NETWORK_MACHINES][MAXIMUM_LOCAL_PLAYERS];
static long *machine_get_player_list(short machine){return machine_players[machine];}
static int client_devices,client_names_differing[1],host_player_structure_bsps[1],host_player_bsp_pending[1];
static struct {int offered,voters;} skip_vote;
static void skip_vote_clear(void){}
static int restored_audio;
int host_looping_sound_stop_count;
static void checkpoint_scripted_loops(boolean host){restored_audio+=host?1:-1;}
static void client_stop_script_sounds(void){}
static void client_cinematic_end(void){}
static void coop_spectate_reset(void){}
static void client_host_camera_set(boolean enabled){CHECK(!enabled,"recovery enabled the discarded camera");}
enum {_game_connection_network_client=1,_game_connection_network_server};
static short game_connection(void){return (role==2||role==4)?_game_connection_network_client:_game_connection_network_server;}
static long clock_time=1000;
static long game_time_get(void){return clock_time;}
static void game_time_set_distributed(long now){clock_time=now;}
static void update_queues_reset_and_fill_with_lies(void){}
static void game_state_port_restamp_revert_time(void){}
static void hs_runtime_port_shift_sleep_times(long ticks){}
static void network_distributed_checkpoint_boundary(void){}
static void coop_vehicles_checkpoint_saved(void){}
static void coop_enemies_checkpoint_saved(void){}
static void coop_enemies_reset(long tick){(void)tick;}
static void network_distributed_reverted(void){}
static void network_coop_note_nav_point(short kind,short nav,long target,long marker,real offset);
static boolean extraction_medical_checkpoint(long *units,long count){(void)units;(void)count;return FALSE;}
static boolean checkpoint_players_match(void){return FALSE;}
static boolean game_state_port_saved_game_valid(void){return TRUE;}
static void extraction_medical_resume(const long *p,const long *u,long count){(void)p;(void)u;(void)count;}
static int objective_clears;
static void scripted_hud_clear_objective(void){objective_clears++;}
static void coop_restore_statistics(void) {}
static void players_coop_restore_progress(boolean fresh) {(void)fresh;}
#include "under_test.inc"
typedef void (*object_deleted_proc)(long);
static int object_deletes,ai_deletes,player_deletes;
static void objects_fix_for_deleted_object(long index) {object_deletes++;}
static void ai_handle_deleted_object(long index) {ai_deletes++;}
static void players_handle_deleted_object(long index) {player_deletes++;}
#include "deleted.inc"
static int contains(short local,long marker)
{int i;for(i=0;i<HALO_PORT_MAXIMUM_NAV_POINTS;i++)if(views[local].nav_points[i].type!=NONE&&views[local].nav_points[i].reference_index==marker)return 1;return 0;}
int main(int argc,char **argv)
{
 char const *name=argc>1?argv[1]:"host";struct hud_nav_point_player_datum other;int i;
 memset(views,NONE,sizeof(views));scenario_state.cutscene_flags.count=3;hud_definition.waypoint.arrows.count=2;host_hud_state.objective=NONE;
 /* OpenCE #981 (chestahh, abefd81732bebcd9b940bf3f3b97a232442cfa66,
  * AGPL-3.0-or-later), adapted to our bounded queue and checkpoint cache. */
 if(!strncmp(name,"override-",9)){
  const char *which=name+9;
  long unit=players[0].unit_index,other_unit=players[1].unit_index;
  players[1].team_index=1;
  if(!strcmp(which,"during")){
   int private_count=0,shared_count=0,tick,j;
   for(i=0;i<16;i++)network_coop_note_nav_point(_coop_nav_point_team_flag,0,1,i,0);
   queue_used=0;host_resend.refresh=TRUE;host_send_hud_state();
   CHECK(queue_used==8,"first half of team batch lost");
   host_resend.refresh=FALSE;
   network_coop_note_nav_point(_coop_nav_point_unit_flag,1,unit,15,1.f);
   CHECK(queue_used==9&&events[8].type==_coop_nav_point_unit_flag&&events[8].target==unit&&events[8].value==1,
         "the private change did not reach its viewer");
   for(tick=0;tick<4;tick++){
    queue_used=0;host_send_hud_state();
    CHECK(queue_used<=8,"split marker exceeded tick budget");
    for(j=0;j<queue_used;j++)if(events[j].object_index==15){
     CHECK(events[j].type==_coop_nav_point_unit_flag,"shared arrow superseded a newer private change");
     if(events[j].target==unit&&events[j].value==1)private_count++;
     if(events[j].target==other_unit&&events[j].value==0)shared_count++;
    }
   }
   CHECK(shared_count==1&&!private_count&&!host_hud_state.nav_refresh_remaining,
         "update during the pass lost or repeated an unaffected viewer's arrow");
   return 0;
  }
  if(!strcmp(which,"busy")||!strcmp(which,"checkpoint")){
   players[2].team_index=1;
   network_coop_note_nav_point(_coop_nav_point_team_object,0,1,0x9001,.4f);
   queue_limit=1;
   network_coop_note_nav_point(_coop_nav_point_unit_object,NONE,unit,0x9001,0.f);
   queue_used=0;host_send_hud_state();
   CHECK(queue_used==1&&events[0].type==_coop_nav_point_unit_object&&events[0].target==other_unit&&
         events[0].value==0,"full queue lost first eligible viewer or revived a private cancellation");
   if(!strcmp(which,"checkpoint")){
    network_coop_checkpoint_saved();
    queue_used=0;network_coop_reverted(clock_time);
    queue_limit=MAXIMUM_QUEUED_EVENTS;queue_used=0;host_resend.refresh=TRUE;host_send_hud_state();
    CHECK(queue_used==2&&events[0].target==other_unit&&events[1].target==players[2].unit_index,
          "revert kept an old send cursor, lost a suppression or restored a pending cancellation");
    return 0;
   }
   queue_used=0;host_send_hud_state();
   CHECK(queue_used==1&&events[0].target==players[2].unit_index&&events[0].value==0,
         "retry did not resume at the first unsent viewer");
   queue_used=0;host_send_hud_state();
   CHECK(queue_used==1&&events[0].target==unit&&events[0].value==NONE,
         "full queue dropped a unit's removal of a team-only marker");
   return 0;
  }
  coop_refresh_nav_points();
  hud_activate_team_nav_point_with_flag(0,1,1,.25f);
  if(!strcmp(which,"order")){
   hud_unit_activate_nav_point_with_flag(1,unit,1,.5f);
   host_resend.refresh=TRUE;queue_used=0;host_send_hud_state();
   CHECK(queue_used==2&&events[0].type==_coop_nav_point_unit_flag&&events[0].target==other_unit&&
         events[0].value==0&&events[0].reals[0]==.25f&&events[1].target==unit&&
         events[1].value==1&&events[1].reals[0]==.5f,"replay replaced a player's chosen arrow or offset");
   hud_activate_team_nav_point_with_flag(0,1,1,1.f);
   queue_used=0;host_send_hud_state();
   CHECK(queue_used==1&&events[0].type==_coop_nav_point_team_flag&&events[0].reals[0]==1.f,
         "stale unit arrow overrode a later team change");
   hud_unit_activate_nav_point_with_flag(1,unit,1,.5f);
   hud_deactivate_team_nav_point_with_flag(1,1);
   queue_used=0;host_send_hud_state();
   CHECK(!queue_used&&!host_hud_state.nav_point_count,"team removal left a stale override");
   return 0;
  }
  hud_unit_deactivate_nav_point_with_flag(unit,1);
  if(!strcmp(which,"switch")){
   players[0].team_index=2;coop_refresh_nav_points();
   players[0].team_index=1;coop_refresh_nav_points();
   CHECK(!contains(0,1)&&contains(1,1),"team switch resurrected a hidden arrow or removed another player's");
   return 0;
  }
  queue_used=0;host_resend.refresh=TRUE;host_send_hud_state();
  CHECK(queue_used==1&&events[0].type==_coop_nav_point_unit_flag&&events[0].target==other_unit,
        "removed unit marker came back on refresh");
  players[0].unit_index+=0x10000;
  network_coop_note_nav_point(_coop_nav_point_unit_flag,0,players[0].unit_index,2,0);
  queue_used=0;host_send_hud_state();
  for(i=0;i<queue_used;i++)if(events[i].target==players[0].unit_index&&events[i].object_index==1)break;
  CHECK(queue_used==3&&i<queue_used,
        "replacement in a reused slot inherited the old body's suppression");
  return 0;
 }
 if(!strcmp(name,"queue-reconnect")){
  role=3;
  players[0].local_player_index=NONE;
  reconnect_machine=0;
  network_coop_note_nav_point(_coop_nav_point_unit_flag,0,players[0].unit_index,0,.2f);
  reconnect_machine=NONE;
  network_coop_note_nav_point(_coop_nav_point_unit_flag,NONE,players[0].unit_index,0,0.f);
  network_coop_note_nav_point(_coop_nav_point_unit_flag,1,players[2].unit_index,1,.3f);
  queue_used=0;host_resend.refresh=TRUE;host_send_hud_state();
  CHECK(queue_used==1&&coop_events.audience[0]==1&&events[0].target==players[2].unit_index,
        "unassigned viewer stalled an unrelated guest");
  reconnect_machine=0;queue_used=0;host_send_hud_state();
  CHECK(queue_used>=1&&coop_events.audience[0]==0&&events[0].value==NONE&&
        events[0].target==players[0].unit_index&&host_hud_state.nav_point_count==1,
        "reconnected viewer lost the queued cancellation");
  return 0;
 }
 if(!strncmp(name,"queue-",6)){
  long viewer=players[2].unit_index;
  boolean regional=!strcmp(name,"queue-regional");
  boolean replace=!strcmp(name,"queue-replace");
  short kind=regional?_coop_nav_point_unit_object:_coop_nav_point_team_flag;
  long target=regional?viewer:1, marker=regional?0x9001:1;
  role=regional?3:1;
  object.object.name_index=7;
  network_coop_note_nav_point(kind,0,target,marker,.35f);
  CHECK(queue_used==1,"initial marker missing");
  queue_limit=1;
  network_coop_note_nav_point(kind,NONE,target,marker,0.f);
  if(replace)network_coop_note_nav_point(kind,1,target,marker,.6f);
  if(!strcmp(name,"queue-revert")){
   network_coop_checkpoint_saved();network_coop_reverted(clock_time);
   CHECK(!host_hud_state.nav_point_count,"pending cancellation restored as a checkpoint marker");
   return 0;
  }
  host_send_hud_state();
  CHECK(queue_used==1,"retry bypassed event limit");
  queue_limit=MAXIMUM_QUEUED_EVENTS;
  host_send_hud_state();host_send_hud_state();
  CHECK(queue_used==2&&events[1].value==(replace?1:NONE)&&events[1].target==target&&
        events[1].object_index==marker,"congestion lost or reordered waypoint change");
  CHECK(host_hud_state.nav_point_count==(replace?1:0),"wrong retained marker count");
  CHECK(coop_events.audience[1]==(regional?1:NONE),"private cancellation broadcast");
  if(regional){
   role=4;players[1].unit_index=viewer;players[2].unit_index=NONE;
   client_apply_nav_point(&events[0]);
   CHECK(contains(1,marker)&&!contains(0,marker),"initial marker reached wrong player");
   client_apply_nav_point(&events[1]);
   CHECK(!contains(1,marker)&&!host_hud_state.nav_point_count,"remote marker survived cancellation");
  }
  return 0;
 }
 if(!strcmp(name,"regional-object")){
  long viewer=players[2].unit_index;
  object.object.name_index=7;
  role=3;
  network_coop_note_nav_point(_coop_nav_point_team_object,0,1,0x9001,.35f);
  CHECK(!queue_used&&!host_hud_state.nav_point_count,"regional match broadcast a team marker");
  network_coop_note_nav_point(_coop_nav_point_unit_object,0,viewer,0x9001,.35f);
  network_coop_note_nav_point(_coop_nav_point_unit_object,NONE,viewer,0x9001,.35f);
  CHECK(queue_used==2&&coop_events.audience[0]==1&&coop_events.audience[1]==1&&
        events[0].name_index==7&&events[0].target==viewer&&!host_hud_state.nav_point_count,
        "regional marker or cancellation lost the viewer or native identity");
  role=4;players[1].unit_index=viewer;players[2].unit_index=NONE;
  client_apply_nav_point(&events[0]);
  CHECK(contains(1,0x9001)&&!contains(0,0x9001),"regional marker reached the wrong local player");
  client_apply_nav_point(&events[1]);
  CHECK(!contains(1,0x9001)&&!host_hud_state.nav_point_count,"regional cancellation left a marker");
  return 0;
 }
 if(!strncmp(name,"checkpoint-",11)){
  if(!strcmp(name+11,"client")||!strcmp(name+11,"modern-client")){
   role=2;
   hud_unit_activate_nav_point_with_flag(0,players[0].unit_index,1,1.f);
   hud_unit_activate_nav_point_with_object(0,players[1].unit_index,0x9001,1.f);
   if(!strcmp(name+11,"modern-client"))network_coop_reset_recovery();else network_coop_checkpoint_reset();
   CHECK(restored_audio==-1,"guest retained obsolete checkpoint audio");
   CHECK(objective_clears==1&&!host_hud_state.nav_point_count&&!contains(0,1)&&!contains(1,0x9001),"checkpoint epoch retained discarded client guidance");
   hud_unit_activate_nav_point_with_flag(0,players[1].unit_index,2,1.f);
   CHECK(host_hud_state.nav_point_count==1&&contains(1,2)&&!contains(1,0x9001),"restored host guidance did not replace discarded markers");
  }else if(!strcmp(name+11,"roster")){
   network_coop_note_nav_point(_coop_nav_point_unit_flag,0,players[1].unit_index,1,1.f);
   network_coop_note_nav_point(_coop_nav_point_team_flag,0,3,2,1.f);
   network_coop_checkpoint_saved();
   players[1].unit_index+=0x10000;network_coop_reverted(clock_time);
   CHECK(restored_audio==1,"host did not rebuild checkpoint audio");
   CHECK(host_hud_state.nav_point_count==1&&host_hud_state.nav_points[0].kind==_coop_nav_point_team_flag,
         "restoration resurrected a departed viewer's binding or discarded a valid team flag");
  }else{
   host_hud_state.objective=1;
   network_coop_note_nav_point(_coop_nav_point_unit_flag,0,players[1].unit_index,1,1.f);
   network_coop_checkpoint_saved();
   host_hud_state.objective=2;
   network_coop_note_nav_point(_coop_nav_point_unit_flag,NONE,players[1].unit_index,1,0);
   network_coop_note_nav_point(_coop_nav_point_unit_object,0,players[1].unit_index,0x9001,1.f);
   host_hud_state.nav_refresh_next=host_hud_state.nav_refresh_remaining=1;
   network_coop_reverted(clock_time);
   CHECK(host_hud_state.objective==1&&host_hud_state.nav_point_count==1&&host_hud_state.nav_points[0].marker==1,
         "revert replayed the discarded timeline instead of checkpoint guidance");
   CHECK(!host_hud_state.nav_refresh_next&&!host_hud_state.nav_refresh_remaining,"revert retained a discarded replay cursor");
   queue_used=queue_limit=0;host_send_hud_state();
   CHECK(host_resend.objective_pending,"congestion lost restored objective");
   queue_limit=MAXIMUM_QUEUED_EVENTS;host_send_hud_state();host_send_hud_state();
   CHECK(queue_used==1&&events[0].type==_coop_hud_objective&&events[0].value==1,"missing or repeated recovered objective");
   host_resend.machines[0]=1;host_resend.machine_count=1;
   queue_used=queue_limit=0;network_coop_objective_ready(1);host_send_hud_state();
   queue_limit=MAXIMUM_QUEUED_EVENTS;host_send_hud_state();host_send_hud_state();
   CHECK(queue_used==1&&coop_events.audience[0]==1&&events[0].value==1,"READY retry lost its recipient");
   role=2;host_hud_state.objective=3;network_coop_checkpoint_saved();role=1;network_coop_reverted(clock_time);
   CHECK(host_hud_state.objective==1,"a client overwrote the host checkpoint guidance");
  }
  return 0;
 }
 if(!strncmp(name,"ordering-",9)){
  struct distributed_coop_event event={_coop_nav_point_team_object,0,3,0x9001,{1.f},NONE,NONE};
  role=2;
  if(!strcmp(name+9,"slot")){
   long wire=0x5678002a,tag=object.definition_index;
   CHECK(object_find(NONE,wire,tag,_object_mask_all)==0x1234002a&&header_reads==1,"different salt lost local handle");
   CHECK(object_find(NONE,wire,tag+1,_object_mask_all)==NONE,"wrong tag accepted");
   CHECK(object_find(NONE,wire,tag,_object_mask_unit)==NONE,"wrong type accepted");
   CHECK(object_find(NONE,wire+1,tag,_object_mask_all)==NONE,"different slot accepted");
   object.object.name_index=7;
   CHECK(object_find(NONE,wire,tag,_object_mask_all)==NONE,"named replacement accepted");
   deleted=TRUE;
   CHECK(object_find(NONE,wire,tag,_object_mask_all)==NONE,"empty slot accepted");
   return 0;
  }
  if(!strcmp(name+9,"named")){
   object.object.name_index=7;event.object_index=0xa001;event.name_index=7;event.definition_index=object.definition_index;
   client_apply_nav_point(&event);
   CHECK(host_hud_state.nav_point_count==1&&contains(1,0x9001),"named scenario guidance used the host's different local handle");
   event.value=NONE;client_apply_nav_point(&event);
   CHECK(!host_hud_state.nav_point_count&&!contains(1,0x9001),"named guidance deactivation did not use the local binding");
   event.value=0;deleted=TRUE;client_apply_nav_point(&event);
   CHECK(!host_hud_state.nav_point_count,"uncreated named marker was retained");
   deleted=FALSE;event.definition_index++;client_apply_nav_point(&event);
   CHECK(!host_hud_state.nav_point_count,"named guidance accepted a different definition");
   event.definition_index--;client_apply_nav_point(&event);
   CHECK(host_hud_state.nav_point_count==1&&contains(1,0x9001),"host replay did not restore named guidance after creation");
   role=1;queue_used=0;CHECK(send_nav_point(_coop_nav_point_unit_object,0,players[1].unit_index,0x9001,1.f),"named send failed");
   CHECK(events[0].name_index==7&&events[0].definition_index==object.definition_index,"named guidance omitted native identity metadata");
  }else if(!strcmp(name+9,"item")){
   item_replica=TRUE;event.name_index=7;event.definition_index=object.definition_index;
   event.object_index+=0x10000;client_apply_nav_point(&event);
   CHECK(!host_hud_state.nav_point_count,"named pickup marker accepted a stale salted handle");
   event.object_index=0x9001;event.definition_index++;client_apply_nav_point(&event);
   CHECK(!host_hud_state.nav_point_count,"named pickup marker accepted the wrong item tag");
   event.definition_index--;object.object.name_index=8;client_apply_nav_point(&event);
   CHECK(!host_hud_state.nav_point_count,"named pickup marker accepted a conflicting local name");
   object.object.name_index=NONE;client_apply_nav_point(&event);
   CHECK(host_hud_state.nav_point_count==1&&contains(1,0x9001)&&!contains(0,0x9001),
         "named replicated pickup marker did not reach only the intended faction");
   event.value=NONE;client_apply_nav_point(&event);
   CHECK(!host_hud_state.nav_point_count&&!contains(1,0x9001),"named pickup marker did not clear");
  }else if(!strcmp(name+9,"pending")){
   deleted=TRUE;client_apply_nav_point(&event);
   CHECK(!host_hud_state.nav_point_count&&!contains(1,0x9001),"an event before object creation retained an unreachable marker");
   deleted=FALSE;client_apply_nav_point(&event);
   CHECK(host_hud_state.nav_point_count==1&&contains(1,0x9001),"normal host replay did not restore guidance after replica creation");
  }else{
   client_apply_nav_point(&event);deleted=TRUE;event.value=NONE;client_apply_nav_point(&event);
   CHECK(!host_hud_state.nav_point_count&&!contains(1,0x9001),"deactivation required a still-existing marker object");
  }
  return 0;
 }
 if(!strncmp(name,"lifetime-",9)){
  char const *mode=name+9;long old=0x10010,fresh=0x20010;
  if(!strcmp(mode,"dead-revert")){
   role=2;network_coop_note_nav_point(_coop_nav_point_team_object,0,2,0x9001,0);
   network_coop_note_nav_point(_coop_nav_point_team_flag,0,2,1,0);
   object.object.damage_flags=1;role=1;host_resend.refresh=TRUE;queue_used=0;host_send_hud_state();
   CHECK(queue_used==1&&events[0].object_index==1&&host_hud_state.nav_point_count==2,"dead marker consumed a network event");
   object.object.damage_flags=0;queue_used=0;host_send_hud_state();
   CHECK(queue_used==2,"restored object lost its retained guidance");
   role=2;for(i=2;i<MAXIMUM_NAV_POINTS;i++)network_coop_note_nav_point(_coop_nav_point_team_flag,0,2,i,0);
   role=1;object.object.damage_flags=1;
   network_coop_note_nav_point(_coop_nav_point_team_flag,0,2,0,0);
   CHECK(host_hud_state.nav_point_count==MAXIMUM_NAV_POINTS&&host_hud_state.nav_points[0].kind==_coop_nav_point_team_flag,"full cache did not recycle dead marker");
   return 0;
  }
  if(!strcmp(mode,"progress")){
   boolean seen[24]={0};int unique=0,tick,j;
   role=2;for(i=0;i<24;i++)network_coop_note_nav_point(_coop_nav_point_team_object,0,2,0x9100+i,0);
   role=1;host_resend.refresh=TRUE;queue_used=0;host_send_hud_state();
   for(i=0;i<queue_used;i++)seen[events[i].object_index-0x9100]=TRUE;
   /* Deleting an already-sent entry swaps an unseen tail behind the cursor. */
   object_deleted_procs_call(0x9105);seen[5]=FALSE;host_resend.refresh=FALSE;
   for(tick=0;tick<8&&host_hud_state.nav_refresh_remaining;tick++){
    queue_used=0;host_send_hud_state();CHECK(queue_used<=8,"cleanup exceeded the existing replay budget");
    for(j=0;j<queue_used;j++){
     i=events[j].object_index-0x9100;CHECK(i!=5&&i>=0&&i<24,"deleted/invalid marker replayed");seen[i]=TRUE;
    }
   }
   for(i=0;i<24;i++)unique+=seen[i];
   CHECK(unique==23&&!host_hud_state.nav_refresh_remaining,"native deletion lost a moved tail's late-join guidance");return 0;
  }
  if(!strcmp(mode,"client"))role=2;
  if(!strcmp(mode,"ordinary"))role=0;
  if(!strcmp(mode,"host")||!strcmp(mode,"client")){
   /* Repeated native respawns exceed the replay cache without increasing it. */
   for(i=0;i<MAXIMUM_NAV_POINTS*2;i++){
    long body=0x30000+i;
    network_coop_note_nav_point(_coop_nav_point_unit_flag,0,body,0,0);
    CHECK(host_hud_state.nav_point_count==1,"native body replacement exhausted the retained guidance cache");
    object_deleted_procs_call(body);
   }
   network_coop_note_nav_point(_coop_nav_point_unit_flag,1,fresh,1,0);
   CHECK(host_hud_state.nav_point_count==1&&host_hud_state.nav_points[0].target==fresh,
         "fresh participant guidance was not retained after deletion");
   CHECK(object_deletes==MAXIMUM_NAV_POINTS*2&&ai_deletes==object_deletes&&player_deletes==object_deletes,
         "existing native deletion callbacks changed");
   return 0;
  }
  network_coop_note_nav_point(_coop_nav_point_team_flag,0,2,1,.5f);
  network_coop_note_nav_point(_coop_nav_point_unit_flag,0,old,0,.5f);
  network_coop_note_nav_point(_coop_nav_point_unit_flag,1,fresh,1,1.f);
  network_coop_note_nav_point(_coop_nav_point_team_object,0,2,old,0);
  network_coop_note_nav_point(_coop_nav_point_unit_object,1,fresh,old,0);
  if(!strcmp(mode,"ordinary")){
   object_deleted_procs_call(old);CHECK(!host_hud_state.nav_point_count&&object_deletes==1&&ai_deletes==1&&player_deletes==1,
                                      "ordinary native deletion acquired co-op state or skipped its original callbacks");return 0;
  }
  if(!strcmp(mode,"handles")){
   object_deleted_procs_call(NONE);object_deleted_procs_call(1);
   CHECK(host_hud_state.nav_point_count==5,"a flag index/NONE was treated as a full object handle");
  }
  host_resend.refresh=TRUE;queue_used=0;host_send_hud_state();
  object_deleted_procs_call(old);
  CHECK(host_hud_state.nav_point_count==2,"deleted viewer/target left stale replay entries");
  for(i=0;i<2;i++)CHECK((host_hud_state.nav_points[i].kind==_coop_nav_point_team_flag&&host_hud_state.nav_points[i].marker==1)||
                      (host_hud_state.nav_points[i].kind==_coop_nav_point_unit_flag&&host_hud_state.nav_points[i].target==fresh),
                      "native flags or the same slot's new full handle were discarded");
  if(!strcmp(mode,"replay")){
   queue_used=0;host_resend.refresh=TRUE;host_send_hud_state();
   CHECK(queue_used==2,"late join replay retained dead marker bindings");
   for(i=0;i<queue_used;i++)CHECK(events[i].target!=old&&events[i].object_index!=old,"a deleted object was replayed");
  }
  return 0;
 }
 if(!strcmp(name,"replay")||!strcmp(name,"congested")||!strcmp(name,"shrinking")||!strcmp(name,"removed")){
  int count=!strcmp(name,"replay")||!strcmp(name,"congested")?MAXIMUM_NAV_POINTS:24;
  int seen[MAXIMUM_NAV_POINTS]={0},tick,unique=0,j,expected=count;
  role=2;for(i=0;i<count;i++)network_coop_note_nav_point(_coop_nav_point_team_object,0,2,0x9100+i,0);
  role=1;if(!strcmp(name,"congested"))queue_limit=3;
  for(tick=0;tick<MAXIMUM_NAV_POINTS;tick++){
   if(tick==1&&(!strcmp(name,"shrinking")||!strcmp(name,"removed"))){
    expected=!strcmp(name,"removed")?0:2;
    for(i=expected;i<count;i++)network_coop_note_nav_point(_coop_nav_point_team_object,NONE,2,0x9100+i,0);
    memset(seen,0,sizeof(seen));unique=0;
   }
   queue_used=0;host_resend.refresh=tick==0||(!strcmp(name,"congested")&&tick%60==0);
   host_send_hud_state();
   CHECK(queue_used<=8,"marker replay monopolized the shared mission event queue");
   for(j=0;j<queue_used;j++){
    i=(int)(events[j].object_index-0x9100);
    CHECK(i>=0&&i<expected,"removed or invalid marker was replayed");
    if(!seen[i]){seen[i]=1;unique++;}
   }
   if(tick>0&&unique==expected)break;
  }
  CHECK(unique==expected,"busy event queue lost late squad guidance (%d/%d)",unique,expected);
  if(!strcmp(name,"removed"))CHECK(!host_hud_state.nav_refresh_remaining,"empty cache retained pending replay");
  return 0;
 }
 if(!strcmp(name,"script-batch")){
  int viewer,tick,j,seen[2][64]={{0}};
  CHECK(MAXIMUM_NUMBER_OF_NAV_POINTS==4 && HALO_PORT_MAXIMUM_NAV_POINTS==64,
        "authored markers changed the native save layout");
  CHECK(MAXIMUM_NAV_POINTS==(HALO_PORT_MAXIMUM_NETWORK_PLAYERS+NUMBER_OF_SOLO_CAMPAIGN_TEAMS)*64 &&
        MAXIMUM_NAV_POINTS<=32767,"co-op cache does not fit the viewer count and short cursor");
  /* A late joiner needs the same flag for two viewers with distinct priorities. */
  role=2;
  for(viewer=0;viewer<2;viewer++)
   for(i=0;i<64;i++)
    network_coop_note_nav_point(_coop_nav_point_unit_flag,0,players[viewer].unit_index,i,0);
  network_coop_note_nav_point(_coop_nav_point_unit_flag,1,players[1].unit_index,63,2.f);
  CHECK(host_hud_state.nav_point_count==128,"viewer keys merged or an update took another slot");
  scenario_state.cutscene_flags.count=65;
  for(tick=0;tick<16;tick++){
   role=1;queue_used=0;host_resend.refresh=tick==0;
   host_send_hud_state();
   CHECK(queue_used==8,"authored batch skipped or flooded a tick");
   role=2;
   for(j=0;j<queue_used;j++){
    viewer=events[j].target==players[0].unit_index?0:1;
    i=(int)events[j].object_index;
    CHECK(events[j].target==players[viewer].unit_index && i>=0 && i<64 && !seen[viewer][i],
          "duplicate or invalid viewer/marker");
    seen[viewer][i]=1;
    CHECK(events[j].value==(viewer==1 && i==63) && events[j].reals[0]==(viewer==1 && i==63?2.f:0.f),
          "updating one viewer affected the other");
    client_apply_nav_point(&events[j]);
   }
  }
  CHECK(!host_hud_state.nav_refresh_remaining,"authored batch failed to drain");
  for(viewer=0;viewer<2;viewer++){
   for(i=0;i<64;i++)CHECK(contains((short)viewer,i),"authored marker missing on viewer %d",viewer);
   for(i=0;i<4;i++)CHECK(views[viewer].nav_points[i].reference_index<4,"first four bypassed native slots");
  }
  hud_unit_deactivate_nav_point_with_flag(players[1].unit_index,63);
  CHECK(contains(0,63) && !contains(1,63),"late-slot removal leaked across viewers");
  hud_unit_activate_nav_point_with_flag(1,players[1].unit_index,64,1.f);
  CHECK(contains(1,64) && !contains(0,64),"late slot not reused privately");
  hud_clear_player_nav_points(player_handles[0]);
  for(i=0;i<64;i++)CHECK(!contains(0,i),"viewer clear left extra guidance");
  CHECK(contains(1,64),"viewer clear affected another player");
  return 0;
 }
 if(!strncmp(name,"squads-",7)){
  if(!strcmp(name,"squads-client"))role=2;
  for(i=0;i<12;i++){
   network_coop_note_nav_point(_coop_nav_point_unit_flag,0,0x10010+i,0,1.f);
   network_coop_note_nav_point(_coop_nav_point_unit_flag,1,0x10010+i,1,2.f);
  }
  CHECK(host_hud_state.nav_point_count==24,"two six-member squads lost native objective bindings (%d/24)",host_hud_state.nav_point_count);
  players[0].unit_index=0x1001b;coop_refresh_nav_points();players[0].team_index=3;coop_refresh_nav_points();
  CHECK(contains(0,0)&&contains(0,1),"the last squad member lost its own objective guidance");
  CHECK(!contains(1,0)&&!contains(1,1),"unit guidance leaked into an unrelated local viewer");
  CHECK(sent==(role==1?24:0),"client cache sent authoritative events");
  return 0;
 }
 if(!strcmp(name,"client"))role=2;
 if(!strcmp(name,"legacy"))role=0;
 hud_activate_team_nav_point_with_flag(0,2,0,.5f);
 hud_activate_team_nav_point_with_flag(1,3,1,1.f);
 if(!strcmp(name,"legacy")){CHECK(!host_hud_state.nav_point_count&&!sent,"ordinary native play acquired a co-op cache");return 0;}
 CHECK(host_hud_state.nav_point_count==2,"received host markers were not retained on the client");
 CHECK(sent==(role==1?2:0),"client cache sent authoritative events");
 coop_refresh_nav_points();CHECK(!contains(0,0)&&!contains(0,1)&&contains(1,1),"initial team guidance mismatch");
 players[0].team_index=2;coop_refresh_nav_points();
 CHECK(contains(0,0)&&!contains(0,1),"faction selection failed to show only its native marker");
 CHECK(!contains(1,0)&&contains(1,1),"one local viewer changed the other's faction guidance");
 if(!strcmp(name,"host")||!strcmp(name,"client"))return 0;
 other=views[1];
 if(!strcmp(name,"switch")){
  players[0].team_index=3;coop_refresh_nav_points();CHECK(!contains(0,0)&&contains(0,1),"old faction marker survived selection");
 }else if(!strcmp(name,"respawn")||!strcmp(name,"unit")){
  network_coop_note_nav_point(_coop_nav_point_unit_flag,0,players[0].unit_index,2,0);
  hud_activate_nav_point_with_flag(0,player_handles[0],2,0);
  players[0].unit_index=0x20010;coop_refresh_nav_points();
  CHECK(contains(0,0)&&contains(0,2),"same-team respawn changed native mission guidance");
  if(!strcmp(name,"unit")){
   network_coop_note_nav_point(_coop_nav_point_unit_flag,0,players[0].unit_index,2,0);
   players[0].unit_index=0x30010;players[0].unit_index=0x20010;players[0].team_index=3;coop_refresh_nav_points();
   CHECK(contains(0,2)&&contains(0,1)&&!contains(0,0),"current explicit unit marker was lost during team refresh");
  }
 }else if(!strcmp(name,"deactivate")){
  hud_deactivate_team_nav_point_with_flag(2,0);
  players[0].team_index=3;coop_refresh_nav_points();players[0].team_index=2;coop_refresh_nav_points();
  CHECK(!contains(0,0),"deactivated objective resurrected after faction changes");
 }else if(!strcmp(name,"stale")){
  struct hud_nav_point_player_datum before=views[0];stale=TRUE;players[0].team_index=3;coop_refresh_nav_points();
  CHECK(!memcmp(&before,&views[0],sizeof(before)),"stale local player handle changed a valid HUD");
 }else if(!strcmp(name,"deleted")){
  network_coop_note_nav_point(_coop_nav_point_team_object,0,2,0x9001,0);
  deleted=TRUE;players[0].team_index=3;coop_refresh_nav_points();players[0].team_index=2;coop_refresh_nav_points();CHECK(!contains(0,0x9001)&&contains(0,0),"deleted object replayed or suppressed valid guidance");
 }else if(!strcmp(name,"restore")){
  hud_activate_nav_point_with_flag(0,player_handles[0],2,0);
  memset(&coop_presentation,0,sizeof(coop_presentation));coop_refresh_nav_points();
  CHECK(contains(0,2),"recovery erased native checkpoint-restored guidance");
 }else if(!strcmp(name,"unchanged")){
  views[0].nav_points[0].reference_index=12345;views[0].nav_points[0].type=0;coop_refresh_nav_points();
  CHECK(contains(0,12345),"unchanged identity unnecessarily cleared the native HUD");
 }else if(!strcmp(name,"capacity")){
  for(i=0;i<MAXIMUM_NAV_POINTS+5;i++)network_coop_note_nav_point(_coop_nav_point_team_object,0,2,0x9100+i,0);
  CHECK(host_hud_state.nav_point_count==MAXIMUM_NAV_POINTS,"bounded marker cache overflowed");
 }else CHECK(FALSE,"unknown case %s",name);
 CHECK(!memcmp(&other,&views[1],sizeof(other)),"refresh rewrote an unrelated split-screen viewer");
 return 0;
}
