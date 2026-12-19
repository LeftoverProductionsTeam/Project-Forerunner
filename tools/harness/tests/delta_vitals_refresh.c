/* Exercise the production scheduler with a deliberately small packet limit. */
#include "harness.h"
typedef unsigned short word;
typedef unsigned long delta_u32;
#define MAXIMUM_TRACKED_OBJECTS 8192
#define DELTA_WIRE_MAXIMUM_UNIT_VITALS 48
#define NUMBEROF(a) (sizeof(a)/sizeof((a)[0]))
#define TICKS_PER_SECOND 30
#define _object_mask_unit 1
#include "types.inc"
static struct delta_host_vital delta_host_vitals[MAXIMUM_TRACKED_OBJECTS];
static long delta_host_vitals_time=NONE,delta_host_vitals_refresh_time=NONE,delta_host_vitals_cursor;
struct delta_wire_unit_vital {delta_u32 object;word body,shield;byte flags,medical;};
struct delta_wire_unit_vitals {short count;struct delta_wire_unit_vital entries[DELTA_WIRE_MAXIMUM_UNIT_VITALS];};
struct object_iterator {long index;};
static long tick,live=8,packets,checks,received[128],hits[128];
static word shield=DELTA_VITALITY_FULL;
static long game_time_get(void){return tick;}
static void object_iterator_new(struct object_iterator *it,int mask,int flags){it->index=0;}
static int object_iterator_next(struct object_iterator *it){return ++it->index<=live;}
static boolean distributed_object_networked(long id){checks++;return id>0&&id<=live;}
static boolean delta_unit_carried(long id){return id==2;}
static struct {struct {short type;} object;} obj;
#define object_get(x) (&obj)
static void delta_medical_stamp(struct delta_wire_unit_vitals *m){}
static void delta_vital_from_unit(long id,struct delta_wire_unit_vital *v)
{
 *v=(struct delta_wire_unit_vital){id,100,id==1?shield:0,0,0};
}
static void delta_peer_game_send_unit_vitals(long machine,struct delta_wire_unit_vitals *m)
{
 packets++;
 for(int i=0;i<m->count;i++){
  long id=m->entries[i].object;
  CHECK(id>0&&id<=live&&id!=2,"stale or carried unit %ld",id);
  CHECK(!received[id]++,"duplicate unit %ld in tick %ld",id,tick);
  hits[id]++;
 }
}
#include "under_test.inc"
static void step(long time)
{
 tick=time;packets=checks=0;memset(received,0,sizeof(received));
 delta_host_send_vitals(FALSE);
 CHECK(checks==live,"extra eligibility probes %ld",checks-live);
}
int main(int argc,char **argv)
{
 const char *case_name=argv[1];
 for(int i=0;i<MAXIMUM_TRACKED_OBJECTS;i++)delta_host_vitals[i].object_index=NONE;
 CASE("join"){
  step(0);CHECK(packets==1&&hits[8]==1,"new units");
  step(1);CHECK(!packets,"idle packet");
  live=0;step(15);CHECK(!packets,"removed objects refreshed");
  return 0;
 }
 CASE("repeat"){
  step(0);shield=0;step(15);step(16);step(17);step(18);step(19);
  CHECK(hits[1]==4&&hits[3]==2,"lost critical retries or idle refresh");
  return 0;
 }
 CASE("rotation"){
  live=81;step(0);step(15);step(30);step(45);
  for(int i=1;i<=live;i++)if(i!=2)CHECK(hits[i]>=2,"starved %d",i);
  return 0;
 }
 CASE("full"){
  live=97;step(0);CHECK(packets==2,"additional datagram after full burst");return 0;
 }
 return 2;
}
