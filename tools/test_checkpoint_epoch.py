"""Exercise the production dispatcher up to its handlers across world boundaries."""
from pathlib import Path

import pytest
from harness import enum_with, function, structure
from test_hud_button_style import run_c

ROOT = Path(__file__).resolve().parents[1]


def generated(checkpoint_reset=None):
    source = (ROOT / "port/linux/game/network_distributed.c").read_text()
    header = (ROOT / "port/linux/game/network_distributed.h").read_text()
    enum_start = header.index("enum\n{")
    kinds = header[enum_start:header.index("\n};", enum_start) + 3]
    # (port, this fork: the dispatcher is ChupathingyCE's static distributed_handle_message,
    # which network_distributed_handle_message calls as it is when the wire layout has no
    # header bytes of its own, as a game of the fork's 43 has none)
    dispatch = function(source, "distributed_handle_message")
    # Preserve all real framing, batch recursion, source, epoch and stale checks.
    # Only the final gameplay handlers are replaced by observable deliveries.
    # Keep both host policies and the real decoder for their two words.
    policy = dispatch[dispatch.rindex("case _distributed_message_shield_look:"):]
    dispatch = (dispatch[:dispatch.rindex("\tswitch (header.type)")] + "\tswitch (header.type) {\n" +
                policy[:policy.index("case _distributed_message_shield_effects:")] +
                "default: delivered[header.type]++; break;\n}\n}\n")
    prefix = r'''
#include <assert.h>
#include <string.h>
#include <limits.h>
typedef unsigned char byte;
typedef unsigned short word, message_header;
typedef int boolean;
typedef float real;
#define TRUE 1
#define FALSE 0
#define NONE -1
#define csmemcpy memcpy
#define csmemcmp memcmp
#define csmemset memset
#define HALO_PORT_MAXIMUM_NETWORK_MACHINES 4
#define MAXIMUM_SENDERS 5
#define HOST_SENDER 4
#define DATAGRAM_MAXIMUM_SIZE 1200
#define DISTRIBUTED_TIME_WINDOW_TICKS 450
#define DISTRIBUTED_UNIT_STATE_MINIMUM_SIZE 1
#define DISTRIBUTED_RELAYED_ACTION_MINIMUM_SIZE 1
#define _game_connection_network_client 1
#define _game_connection_network_server 2
#define _error_silent 0
struct distributed_player_statistics {byte data;};
struct distributed_regional_position {byte data[16];};
struct distributed_player_ping {byte data;};
struct distributed_structure_bsp {byte data;};
struct distributed_pickup {byte data;};
struct distributed_player_input {byte data;};
struct distributed_client_identity {byte data;};
struct distributed_client_build {byte data;};
static int connection=1, unreliable, in_game=1, mcc=1, resets, clock_notes;
static int delivered[256];
static int distributed_handling_batch, distributed_handling_stream_message;
static unsigned long distributed_checkpoint_epoch, distributed_host_epoch;
static boolean distributed_checkpoint_synchronized;
static boolean distributed_identity_sent=1, distributed_build_sent=1;
static long distributed_host_time=NONE;
static unsigned long distributed_host_time_received;
static struct {int received,sent;} distributed_statistics;
static struct {unsigned long heard;} distributed_round_trips[4];
static int game_connection(void){return connection;}
static int game_in_progress(void){return in_game;}
static int mcc_cache_tags_loaded(void){return mcc;}
static int network_connection_last_read_was_unreliable(void){return unreliable;}
static unsigned long system_milliseconds(void){return 1000;}
static void distributed_restore_checkpoint(void){resets++;}
static void network_objects_discard_client_effects(void){}
static void network_damage_new_game(void){}
static void distributed_note_client_clock(long m,long t){(void)m;(void)t;clock_notes++;}
static int distributed_machine_clock_fast(long m){(void)m;return 0;}
static void error(int level,char const *fmt,...){(void)level;(void)fmt;}
#define network_riding_map_handles_message(m,s) 0
#define network_aim_assist_handles_message(m,s) 0
#define network_shield_effects_handles_message(m,s) 0
#define network_voice_handles_message(m,s) 0
#define map_share_handles_message(m,s) 0
#define mcc_share_game_handles_message(m,s) 0
#define mcc_admission_handles_message(m,s) 0
#define mcc_load_network_handles_message(m,s) 0
#define network_map_vote_handles_message(m,s) 0
#define network_riding_map_handle_message(m,p,s) ((void)0)
#define network_aim_assist_handle_message(m,p,s) ((void)0)
#define network_shield_effects_handle_message(m,p,s) ((void)0)
#define network_voice_handle_message(m,p,s) ((void)0)
#define map_share_handle_message(m,p,s,r) ((void)0)
#define mcc_share_game_handle_message(m,p,s,r) ((void)0)
#define mcc_admission_handle_message(m,p,s,r) ((void)0)
#define mcc_load_network_handle_message(m,p,s,r) ((void)0)
#define network_map_vote_handle_message(m,p,s,r) ((void)0)
'''
    import re
    sizes = sorted(set(re.findall(r"\b(\w+_entry_size)\(", dispatch)))
    prefix += "\n".join(f"#define {name}(...) 1" for name in sizes) + "\n"
    code = prefix + kinds + structure(header, "distributed_message_header")
    code += source[source.index("static boolean client_allows_shield_look"):
                   source.index("static short distributed_shield_look_sent")]
    code += "typedef struct {real x, y, z;} real_point3d;\n"
    code += structure(header, "distributed_vector")
    code += structure(source, "distributed_hijack")
    code += function(source, "distributed_hijack_valid")
    code += "\n#define network_coop_active() 1\n#define vehicle_hijack_enabled() 1\n"
    for name in ("distributed_forge_pose", "distributed_forge_edit", "distributed_structure_bsp_message"):
        code += structure(source, name)
    code += r'''
static long distributed_sender_times[MAXIMUM_SENDERS];
static long distributed_received_times[MAXIMUM_SENDERS][NUMBER_OF_DISTRIBUTED_MESSAGES];
'''
    # (port, this fork: MCC's kinds in mcc_network_messages.h, the senders' tick
    # window by network_rules.c, and ChupathingyCE's wire layout, whose epoch kind (its
    # chupa-43a facts) a game of the fork's 43 has none of)
    rules = (ROOT / "port/linux/game/network_rules.h").read_text()
    code += enum_with((ROOT / "port/linux/game/mcc_network_messages.h").read_text(),
                      "_distributed_message_mcc_grenades") + "\n"
    for name in ("NETWORK_RULES_HEADER_SIZE", "NETWORK_RULES_AIM_ASSIST_SIZE"):
        code += re.search(r"^#define " + name + r" .*$", rules, re.M).group(0) + "\n"
    code += "#include <stdint.h>\n"
    code += function((ROOT / "port/linux/game/network_rules.c").read_text(), "network_rules_stamp_window")
    code += r'''
struct network_rules_layout {int epoch_kind;};
static struct network_rules_layout const *distributed_wire_layout(void){static struct network_rules_layout layout;return &layout;}
static int network_objects_client_synchronized(void){return 1;}
static int network_objects_waiting_to_retry(void){return 0;}
static int distributed_legacy_host(void){return 0;}
static int network_regional_independent_bsp_ready(void){return 0;}
static int network_rules_client_takes_unsynchronized(int type,int stream,int batch){(void)type;(void)stream;(void)batch;return 1;}
'''
    code += checkpoint_reset or "static void distributed_reset_checkpoint_state(boolean receive){(void)receive;}\n"
    for name in ("distributed_advance_checkpoint", "distributed_message_epoch_valid",
                 "distributed_message_time_bounded", "distributed_message_stale"):
        code += function(source, name)
    code += function(source, "distributed_kind_known")
    code += r'''
static int unknown_kinds;
static void distributed_unknown_kind(long m,byte t){(void)m;(void)t;unknown_kinds++;}
'''
    code += dispatch + "\n#undef network_coop_active\n#undef vehicle_hijack_enabled\n"
    code += r'''
static void network_distributed_handle_message(long machine_index,word const *message,word size)
{distributed_handle_message(machine_index,message,size);}
'''
    code += r'''
static void send(long machine,byte type,unsigned long epoch,long time,byte count,word size){
 union {word alignment;byte bytes[128];} message;
 struct distributed_message_header h;
 assert(size<=sizeof(message));memset(&message,0,sizeof(message));memset(&h,0,sizeof(h));
 h.type=type;h.count=count;h.checkpoint_epoch=epoch;h.game_time=time;
 memcpy(message.bytes,&h,sizeof(h));network_distributed_handle_message(machine,(word *)message.bytes,size);
}
static void batch(byte type,unsigned long epoch,long time){
 union {word alignment;byte bytes[128];} message;
 struct distributed_message_header outer,inner;word length;
 memset(&message,0,sizeof(message));memset(&outer,0,sizeof(outer));memset(&inner,0,sizeof(inner));
 outer.type=_distributed_message_batch;outer.checkpoint_epoch=epoch;outer.game_time=time;
 inner.type=type;inner.checkpoint_epoch=epoch;inner.game_time=time;
 length=sizeof(inner)-sizeof(message_header);
 memcpy(message.bytes,&outer,sizeof(outer));memcpy(message.bytes+sizeof(outer),&length,sizeof(length));
 memcpy(message.bytes+sizeof(outer)+sizeof(length),(byte *)&inner+sizeof(message_header),length);
 network_distributed_handle_message(NONE,(word *)message.bytes,sizeof(outer)+sizeof(length)+length);
}
static void setup(void){
 memset(distributed_sender_times,255,sizeof(distributed_sender_times));
 memset(distributed_received_times,255,sizeof(distributed_received_times));
}
'''
    return code


@pytest.mark.parametrize("case", ["barrier", "late_packets", "ready", "batch", "clock", "rollover"])
def test_epoch_dispatch(tmp_path, case):
    cases = {
        "barrier": r'''
 int i;unsigned long epoch;
 for(i=0;i<sizeof(struct distributed_message_header);i++)
  send(NONE,_distributed_message_checkpoint,1,100,0,i);
 assert(!resets);
 unreliable=1;send(NONE,_distributed_message_checkpoint,1,100,0,12);assert(!resets);unreliable=0;
 send(NONE,_distributed_message_checkpoint,0,100,0,12);
 send(NONE,_distributed_message_checkpoint,1,100,1,12);
 send(NONE,_distributed_message_checkpoint,1,100,0,13);
 assert(!resets);
 connection=2;distributed_handling_stream_message=1;
 send(0,_distributed_message_checkpoint,1,100,0,12);assert(!resets);
 connection=1;distributed_handling_stream_message=0;
 send(NONE,_distributed_message_checkpoint,1,100,0,12);
 assert(resets==1 && distributed_checkpoint_epoch==1);
 assert(!distributed_identity_sent && !distributed_build_sent);
 send(NONE,_distributed_message_checkpoint,1,101,0,12);assert(resets==1);
 send(NONE,_distributed_message_checkpoint,2,101,0,12);assert(resets==2);
 for(epoch=0;epoch<3;epoch++)send(NONE,_distributed_message_checkpoint,epoch,102,0,12);
 assert(resets==2 && distributed_checkpoint_epoch==2);
''',
        "late_packets": r'''
 int i;byte types[]={_distributed_message_damage_events,_distributed_message_object_changes,
 _distributed_message_unit_states,_distributed_message_inventories,_distributed_message_object_states,
 _distributed_message_actor_states,_distributed_message_damage_animations,_distributed_message_coop_events,
 _distributed_message_mcc_grenades,_distributed_message_mcc_object_names};
 send(NONE,_distributed_message_checkpoint,1,100,0,12);
 send(NONE,_distributed_message_objects_synchronized,1,100,0,12);
 for(i=0;i<sizeof(types);i++)send(NONE,types[i],1,100,1,13);
 send(NONE,_distributed_message_checkpoint,2,100,0,12); /* Same host tick, new world. */
 send(NONE,_distributed_message_objects_synchronized,2,100,0,12);
 for(i=0;i<sizeof(types);i++){
  assert(delivered[types[i]]==1);
  send(NONE,types[i],1,101,1,13); /* Old world, newer timestamp. */
  unreliable=1;send(NONE,types[i],1,100,1,13);unreliable=0;
  assert(delivered[types[i]]==1);
  send(NONE,types[i],2,101,1,13);assert(delivered[types[i]]==2);
 }
''',
        "ready": r'''
 connection=2;distributed_checkpoint_epoch=4;
 send(0,_distributed_message_client_ready,0,100,0,12);assert(!delivered[_distributed_message_client_ready]);
 distributed_handling_stream_message=1;
 send(0,_distributed_message_client_ready,0,100,0,12);
 send(0,_distributed_message_client_ready,1,100,1,12);
 assert(delivered[_distributed_message_client_ready]==2 && !resets);
 assert(!clock_notes && distributed_sender_times[0]==NONE);
 send(0,_distributed_message_client_ready,4,100,2,12);
 send(0,_distributed_message_client_ready,4,100,0,13);
 send(4,_distributed_message_client_ready,4,100,0,12);
 assert(delivered[_distributed_message_client_ready]==2);
 send(0,_distributed_message_hit_reports,3,101,1,13);
 send(0,_distributed_message_player_inputs,3,101,1,13);
 assert(!delivered[_distributed_message_hit_reports] && !delivered[_distributed_message_player_inputs]);
 send(0,_distributed_message_hit_reports,4,101,1,13);assert(delivered[_distributed_message_hit_reports]==1);
''',
        "batch": r'''
 batch(_distributed_message_checkpoint,2,100);assert(!resets);
 batch(_distributed_message_damage_events,2,100);assert(!delivered[_distributed_message_damage_events]);
 send(NONE,_distributed_message_checkpoint,2,100,0,12);
 send(NONE,_distributed_message_object_changes,2,100,1,13);
 assert(delivered[_distributed_message_object_changes]==1);
 unreliable=1;send(NONE,_distributed_message_inventories,2,100,1,13);unreliable=0;
 assert(!delivered[_distributed_message_inventories]);
 send(NONE,_distributed_message_inventories,2,100,1,13);
 assert(delivered[_distributed_message_inventories]==1);
 batch(_distributed_message_damage_events,1,101);assert(!delivered[_distributed_message_damage_events]);
 batch(_distributed_message_damage_events,2,101);assert(!delivered[_distributed_message_damage_events]);
 batch(_distributed_message_objects_synchronized,2,101);assert(!distributed_checkpoint_synchronized);
 unreliable=1;send(NONE,_distributed_message_objects_synchronized,2,101,0,12);
 assert(!distributed_checkpoint_synchronized);unreliable=0;
 send(NONE,_distributed_message_objects_synchronized,2,101,1,12);
 send(NONE,_distributed_message_objects_synchronized,2,101,0,13);assert(!distributed_checkpoint_synchronized);
 send(NONE,_distributed_message_objects_synchronized,2,101,0,12);
 unreliable=1;send(NONE,_distributed_message_object_changes,2,101,1,13);unreliable=0;
 assert(delivered[_distributed_message_object_changes]==1);
 batch(_distributed_message_damage_events,2,101);assert(delivered[_distributed_message_damage_events]==1);
 batch(_distributed_message_checkpoint,3,102);assert(resets==1 && distributed_checkpoint_epoch==2);
''',
        "clock": r'''
 send(NONE,_distributed_message_damage_events,3,LONG_MAX,0,12);
 assert(distributed_host_time==NONE && distributed_sender_times[HOST_SENDER]==NONE);
 send(NONE,_distributed_message_checkpoint,2,100,0,12);
 send(NONE,_distributed_message_objects_synchronized,2,100,0,12);
 send(NONE,_distributed_message_unit_states,2,100,0,12);
 send(NONE,_distributed_message_unit_states,1,LONG_MAX,0,12);
 assert(distributed_host_time==100 && distributed_sender_times[HOST_SENDER]==100);
 send(NONE,_distributed_message_unit_states,2,101,0,12);
 assert(delivered[_distributed_message_unit_states]==2);
 send(NONE,_distributed_message_unit_states,2,100,0,12);
 assert(delivered[_distributed_message_unit_states]==2); /* Ordinary stale checks retained. */
''',
        "rollover": r'''
 distributed_host_epoch=ULONG_MAX-1;distributed_advance_checkpoint();assert(distributed_checkpoint_epoch==ULONG_MAX);
 distributed_advance_checkpoint();assert(distributed_checkpoint_epoch==1);
 distributed_checkpoint_epoch=ULONG_MAX;
 send(NONE,_distributed_message_checkpoint,1,100,0,12);assert(resets==1 && distributed_checkpoint_epoch==1);
 send(NONE,_distributed_message_checkpoint,ULONG_MAX,101,0,12);assert(resets==1);
''',
    }
    run_c(tmp_path, generated() + "\nint main(void){setup();\n" + cases[case] + "\nreturn 0;}\n")


def actor_delivery_source():
    source = (ROOT / "port/linux/game/network_actors.c").read_text()
    code = r"""
#include <assert.h>
#include <string.h>
#define csmemset memset
#define game_connection() _game_connection_network_server
#define unit_get_facing_vector(i,v) ((void)0)
#define unit_get_aiming_vector(i,v) ((void)0)
#define unit_get_looking_vector(i,v) ((void)0)
typedef unsigned char byte, boolean;
typedef unsigned short word;
enum { FALSE=0, TRUE=1, NONE=-1, MAXIMUM_NETWORK_ACTORS=5,
       IMPULSE_REPEAT_TICKS=3, _game_connection_network_server, _unit_state_idle,
       HALO_PORT_MAXIMUM_NETWORK_MACHINES=2, MAXIMUM_ENTRIES_PER_MESSAGE=2,
       NO_IMPULSE=0, ONE_SHOT_CONTROL_FLAGS=1, _distributed_message_actor_states=1 };
#define DATAGRAM_ENTRIES(t) 2
#define TEST_FLAG(v,f) 0
#define DATUM_INDEX_TO_ABSOLUTE_INDEX(i) (i)
#define actor_unit_valid(i) 1
#define game_time_get() 1
#define network_regional_independent_bsp_ready() 1
#define object_get_regional_bsp(i) ((i)==4)
#define distributed_machine_replication_bsp_matches(m,b) ((m)==(b))
#define network_objects_send_period(m,p) 4
#define actor_motion_period(p,v) (p)
enum { _distributed_message_actor_damage=2, _distributed_to_clients=3 };
struct damage_network_state { int current_shield_damage, recent_shield_damage, current_body_damage, recent_body_damage; };
struct distributed_actor_damage_message {
    long header;
    struct { long unit_index; int current_shield_damage, recent_shield_damage, current_body_damage, recent_body_damage; } units[2];
};
static int recent, guest_recent, damage_packets, lose_clear;
static void damage_get_network_state(long id, struct damage_network_state *d){
    memset(d,0,sizeof(*d)); d->recent_body_damage=recent;
}
#define distributed_vitality_pack(x) (x)
static void distributed_send(struct distributed_actor_damage_message *m,int type,int count,int size,int destination){
    assert(type==_distributed_message_actor_damage && destination==_distributed_to_clients);
    assert(count==1 && m->units[0].unit_index==1);
    damage_packets++;
    if (!m->units[0].recent_body_damage && lose_clear) { lose_clear--; return; }
    guest_recent=m->units[0].recent_body_damage;
}
static struct host_actor { long unit_index; int noted,state_change_sends,damage_clear_sends,
 impulse_sends,speech_sends,user_animation_sends,sent_control_flags;
 struct { int animation_state; } control; } host_actors[5];
static struct unit_datum { struct {long parent_object_index; int vitality;} object;
 struct {short parent_seat_index; long actor_index,swarm_actor_index;} unit; } body;
#define unit_get(i) (&body)
#define unit_try_and_get(i) ((i)==NONE ? NULL : &body)
struct distributed_actor_state { long unit_index,impulse,speech_sound,user_animation_graph,control_flags,body_vitality,primary_trigger; };
struct distributed_actor_state_message { long header; struct distributed_actor_state states[2]; };
static int host_actor_count, client_actor_count, logged_actor_count, received[2], dropped;
static boolean host_checkpoint_pending;
struct object_iterator {long index;};
#define _object_mask_unit 1
#define _object_mask_biped 2
#define object_iterator_new(it,mask,flags) ((it)->index=0)
static void *object_iterator_next(struct object_iterator *it){
    return ++it->index<=4 ? &body : 0;
}
static struct host_actor *host_actor_for(long id){
    int i;
    for (i=0;i<host_actor_count;i++)
        if (host_actors[i].unit_index==id) return &host_actors[i];
    assert(host_actor_count<5);
    host_actors[host_actor_count]=(struct host_actor){id};
    return &host_actors[host_actor_count++];
}
static int persistent_fire;
static void actor_state_from_unit(struct host_actor *a,struct distributed_actor_state *s){
    *s=(struct distributed_actor_state){a->unit_index,0,NONE,NONE,persistent_fire,body.object.vitality,persistent_fire};
}
static int distributed_client_machines(long *ids,int cap){ids[0]=0;ids[1]=1;return 2;}
static int reject_next, baseline_vitality;
static boolean distributed_send_to_machine_reliably(long m,void *ptr,byte type,short count,word size){
    int i;
    struct distributed_actor_state_message *msg=ptr;
    assert(type==1 && count>0 && count<=2 && size==sizeof(msg->header)+count*sizeof(msg->states[0]));
    if(reject_next){
        reject_next=0;
        msg->states[0].unit_index=NONE;
        return FALSE;
    }
    for(i=0;i<count;i++){
        int mask=1<<msg->states[i].unit_index;
        baseline_vitality=msg->states[i].body_vitality;
        assert(!msg->states[i].control_flags && !msg->states[i].primary_trigger);
        assert(!(received[m]&mask)); received[m]|=mask;
    }
    return TRUE;
}
static int allow_datagrams,guest_vitality,delivered;
static void distributed_send_to_machine(long m,void *ptr,byte type,short count,word size){
    struct distributed_actor_state_message *msg=ptr;
    if (!allow_datagrams) {dropped+=count;return;}
    assert(m==0 && count==1 && msg->states[0].unit_index==1);
    guest_vitality=msg->states[0].body_vitality;
    delivered++;
}
"""
    for name in ("host_send_damage", "network_actors_new_game", "actor_idle_control", "network_actors_note_state_change",
                 "actor_send_batch", "network_actors_send_baseline",
                 "network_actors_note_seat_transition", "network_actors_host_reverted", "network_actors_host_tick"):
        code += "\n" + function(source, name)
    return code


def test_ready_actor_baseline(tmp_path):
    run_c(tmp_path, actor_delivery_source() + r"""
int main(void){
    body.object.parent_object_index=NONE;
    body.object.vitality=7;
    persistent_fire=1;
    network_actors_send_baseline(0,NULL,0);
    assert(received[0]==14 && !received[1] && baseline_vitality==7 && !host_actor_count);
    body.object.vitality=5;
    network_actors_send_baseline(1,NULL,0);
    assert(received[1]==16 && baseline_vitality==5 && !host_actor_count);
    received[0]=0;
    {
        long arrivals[]={NONE,2,4};
        body.object.vitality=3;
        network_actors_send_baseline(0,arrivals,3);
        assert(received[0]==4 && baseline_vitality==3 && !host_actor_count);
        received[0]=0;
    }
    body.unit.actor_index=body.unit.swarm_actor_index=NONE;
    network_actors_send_baseline(0,NULL,0);
    assert(!received[0]);
    body.unit.swarm_actor_index=0;
    reject_next=1;
    network_actors_send_baseline(0,NULL,0);
    assert(received[0]==8 && host_actor_count==2);
    assert(host_actors[0].unit_index==1 && host_actors[1].unit_index==2);
    assert(host_actors[0].state_change_sends==IMPULSE_REPEAT_TICKS);
    return 0;
}
""")


def test_sleeping_actor_damage_clear(tmp_path):
    run_c(tmp_path, actor_delivery_source() + r"""
int main(void){
    int i;
    body.object.parent_object_index=NONE;
    allow_datagrams=1;
    recent=8;
    network_actors_note_state_change(1);
    for(i=0;i<4;i++) network_actors_host_tick();
    assert(delivered==3 && guest_recent==8 && damage_packets==4);
    recent=0; lose_clear=2;
    network_actors_host_tick(); network_actors_host_tick();
    assert(guest_recent==8 && !lose_clear);
    network_actors_host_tick(); network_actors_host_tick();
    assert(guest_recent==0 && damage_packets==7 && !host_actor_count && delivered==3);
    return 0;
}
""")


def test_idle_actor_damage_delivery(tmp_path):
    """No control, wrong distance phase, first update lost. The two retries carry current health."""
    run_c(tmp_path, actor_delivery_source() + r"""
int main(void){
    body.object.parent_object_index=NONE;
    body.object.vitality=7;
    guest_vitality=12;
    network_actors_note_state_change(1);
    network_actors_host_tick();
    assert(dropped==1 && guest_vitality==12);
    allow_datagrams=1;
    network_actors_host_tick();
    assert(delivered==1 && guest_vitality==7);
    network_actors_host_tick(); network_actors_host_tick();
    assert(delivered==2 && host_actor_count==0 && !received[0] && !received[1]);
    body.unit.actor_index=body.unit.swarm_actor_index=NONE;
    network_actors_note_state_change(1);
    assert(host_actor_count==0);
    return 0;
}
""")


def test_restored_actor_delivery(tmp_path):
    """Drop every datagram. Only the first restored tick should survive."""
    run_c(tmp_path, actor_delivery_source() + r"""
int main(void){
    body.object.parent_object_index=NONE;
    network_actors_host_reverted();
    network_actors_host_tick();
    assert(received[0]==14 && received[1]==16 && dropped==0);
    network_actors_host_tick(); network_actors_host_tick();
    assert(dropped==8);
    network_actors_new_game(); network_actors_host_reverted(); network_actors_new_game();
    network_actors_note_seat_transition(1); network_actors_host_tick();
    assert(dropped==9);
    return 0;
}
""")


def test_boarding_checkpoint_boundaries(tmp_path):
    source = (ROOT / "port/linux/game/network_distributed.c").read_text()
    rules = (ROOT / "port/linux/game/network_rules.c").read_text()
    code = generated().replace("static void distributed_restore_checkpoint(void){resets++;}",
                               "static void distributed_restore_checkpoint(void);")
    code += r"""
#define _error_log 1
static uint32_t distributed_epoch;
static void vehicle_hijack_reset(void){resets++;}
static void network_objects_reverted(void){}
static void network_actors_new_game(void){}
static void network_coop_reset_recovery(void){}
static void network_coop_checkpoint_reset(void){}
static void network_objects_checkpoint_reset(boolean keep){assert(!keep);}
static void distributed_checkpoint_reset(boolean keep){assert(!keep);}
"""
    for name in ("network_rules_epoch_newer", "network_rules_boundary_taken"):
        code += function(rules, name)
    code += function(source, "distributed_restore_checkpoint")
    code += function(source, "distributed_handle_boundary")
    run_c(tmp_path, code + r"""
int main(void) {
    word boundary[NETWORK_RULES_HEADER_SIZE]={0};
    setup();
    send(NONE,_distributed_message_checkpoint,3,100,0,12);
    assert(resets==1);
    send(NONE,_distributed_message_checkpoint,3,101,0,12);
    send(NONE,_distributed_message_checkpoint,2,102,0,12);
    assert(resets==1);
    distributed_handle_boundary(NONE,boundary,NETWORK_RULES_HEADER_SIZE,3);
    assert(resets==2);
    distributed_handle_boundary(NONE,boundary,NETWORK_RULES_HEADER_SIZE,3);
    distributed_handle_boundary(1,boundary,NETWORK_RULES_HEADER_SIZE,4);
    unreliable=1;
    distributed_handle_boundary(NONE,boundary,NETWORK_RULES_HEADER_SIZE,4);
    assert(resets==2 && distributed_epoch==3);
    return 0;
}
""")


def test_optional_kill_feed_policy(tmp_path):
    """Kill Feed and Shield Look have opposite defaults but share host-only framing."""
    source = (ROOT / "port/linux/game/network_distributed.c").read_text()
    assert "distributed_reset_player_policies();" in function(source, "network_distributed_new_game")
    assert "distributed_reset_player_policies();" not in function(source, "distributed_reset_checkpoint_state")
    code = generated() + structure(source, "distributed_player_policy")
    code += source[source.index("static short distributed_shield_look_sent"):
                   source.index("static void distributed_reset_player_policies")]
    code += r'''
static boolean feed=TRUE, shield, coop, local_only;
static int calls[115], target[115], revision, reads;
static boolean network_coop_active(void){return coop;}
static boolean network_game_port_hosting_local(void){return local_only;}
static unsigned long config_changes(void){return revision;}
static int config_boolean(const char *key){
 if(!strcmp(key,"network.kill_feed"))return feed;
 assert(!strcmp(key,"network.allow_shield_look"));reads++;return shield;
}
#define _distributed_to_clients_reliably 1
static void distributed_send_to_machine_reliably(long machine,struct distributed_player_policy *p,int type,int count,word size){
 assert((type==113||type==114)&&count==1&&size==16&&p->reserved==0);
 assert(p->value==(type==113?shield:feed));
 calls[type]++;target[type]=machine;
}
static void distributed_send(struct distributed_player_policy *p,int type,int count,word size,int mode){
 assert(mode==_distributed_to_clients_reliably);
 distributed_send_to_machine_reliably(NONE,p,type,count,size);
}
'''
    for name in ("distributed_reset_player_policies", "network_shield_look_allowed", "network_kill_feed_allowed",
                 "distributed_tell_player_policy", "distributed_tell_player_policies"):
        code += function(source, name)
    code += r'''
static void receive_policy(int kind,word value){
 struct distributed_player_policy p={0};
 p.header.type=kind;p.header.count=1;p.header.checkpoint_epoch=distributed_checkpoint_epoch;p.header.game_time=101;p.value=value;
 network_distributed_handle_message(NONE,(word *)&p,sizeof(p));
}
static void rejected_policy(int kind){
 struct distributed_player_policy p={0};
 p.header.type=kind;p.header.count=1;p.header.checkpoint_epoch=2;p.header.game_time=100;
 /* Both policies are on here. No malformed or out-of-order OFF can change them. */
 send(NONE,kind,1,100,1,16);send(NONE,kind,2,100,1,15);send(NONE,kind,2,100,1,17);
 send(NONE,kind,2,100,2,16);send(0,kind,2,100,1,16);
 unreliable=1;send(NONE,kind,2,100,1,16);unreliable=0;
 distributed_handling_batch=1;send(NONE,kind,2,100,1,16);distributed_handling_batch=0;
 p.reserved=1;network_distributed_handle_message(NONE,(word *)&p,sizeof(p));
 assert(network_kill_feed_allowed()&&network_shield_look_allowed());
}
int main(void){
 setup();assert(!network_shield_look_allowed()&&network_kill_feed_allowed());
 connection=2;
 /* Split screen runs as a server but never takes a remote connection.
    Starting a real LAN server in the same process must still use its rules. */
 local_only=TRUE;assert(network_shield_look_allowed());
 distributed_tell_player_policies(NONE);distributed_tell_player_policies(1);
 assert(!calls[113]&&!reads&&distributed_shield_look_sent==NONE);
 local_only=FALSE;
 distributed_tell_player_policies(NONE);distributed_tell_player_policies(1);
 assert(!calls[113]&&!calls[114]&&!network_shield_look_allowed()&&reads==1);
 coop=TRUE;assert(network_shield_look_allowed());distributed_tell_player_policies(1);
 assert(!calls[113]&&!calls[114]);coop=FALSE;
 feed=FALSE;revision++;distributed_tell_player_policies(NONE);
 assert(calls[114]==1&&target[114]==NONE&&!calls[113]);
 shield=TRUE;revision++;distributed_tell_player_policies(NONE);
 assert(calls[113]==1&&target[113]==NONE&&calls[114]==1);
 distributed_tell_player_policies(2);
 assert(calls[113]==2&&target[113]==2&&calls[114]==2&&target[114]==2);
 /* Restore legacy values. Both changes must also survive a new snapshot. */
 feed=TRUE;shield=FALSE;revision++;distributed_tell_player_policies(NONE);
 assert(calls[113]==3&&target[113]==NONE&&calls[114]==3&&target[114]==NONE);
 distributed_tell_player_policies(2);distributed_tell_player_policies(NONE);
 assert(calls[113]==4&&target[113]==2&&calls[114]==4&&target[114]==2);
 distributed_reset_player_policies();distributed_tell_player_policies(2);
 assert(calls[113]==4&&calls[114]==4);
 connection=0;feed=FALSE;assert(network_kill_feed_allowed()&&network_shield_look_allowed());
 connection=1;distributed_checkpoint_epoch=2;distributed_checkpoint_synchronized=TRUE;
 assert(!distributed_kind_known(112)&&distributed_kind_known(113)&&distributed_kind_known(114));
 coop=TRUE;assert(network_shield_look_allowed());coop=FALSE;assert(!network_shield_look_allowed());
 receive_policy(113,1);rejected_policy(113);rejected_policy(114);
 receive_policy(114,0);assert(!network_kill_feed_allowed()&&network_shield_look_allowed());
 receive_policy(113,0);receive_policy(113,2);receive_policy(114,2);
 assert(!network_kill_feed_allowed()&&!network_shield_look_allowed());
 receive_policy(114,1);assert(network_kill_feed_allowed()&&!network_shield_look_allowed());
 receive_policy(113,1);receive_policy(114,0);
 assert(network_shield_look_allowed()&&!network_kill_feed_allowed());
 send(NONE,_distributed_message_checkpoint,3,101,0,12);
 assert(distributed_checkpoint_epoch==3&&!distributed_checkpoint_synchronized);
 receive_policy(113,0);receive_policy(114,1); /* races the snapshot */
 assert(network_shield_look_allowed()&&!network_kill_feed_allowed());
 send(NONE,_distributed_message_objects_synchronized,3,101,0,12);
 receive_policy(113,0);receive_policy(114,1);
 assert(!network_shield_look_allowed()&&network_kill_feed_allowed());
 receive_policy(113,1);receive_policy(114,0);
 assert(network_shield_look_allowed()&&!network_kill_feed_allowed());
 distributed_reset_player_policies();assert(!network_shield_look_allowed()&&network_kill_feed_allowed());
 distributed_tell_player_policies(1);assert(calls[113]==4&&calls[114]==4);
 return 0;
}
'''
    run_c(tmp_path,code)


def test_outgoing_snapshot_boundary(tmp_path):
    source = (ROOT / "port/linux/game/network_distributed.c").read_text()
    header = (ROOT / "port/linux/game/network_distributed.h").read_text()
    code = generated() + enum_with(header, "_distributed_to_clients")
    code += structure(source, "distributed_packer") + r'''
static int wire_calls;
static long game_time_get(void){return 100;}
static void build_message_header(message_header *h,word size,int type,int version){*h=size;(void)type;(void)version;}
static short distributed_client_machines(long *ids,short n){assert(n==4);ids[0]=1;return 1;}
static boolean distributed_batch_add(short sender,void const *message,word size,word entry){
 const struct distributed_message_header *h=message;
 (void)sender;(void)entry;assert(size>=12 && h->checkpoint_epoch==distributed_checkpoint_epoch);wire_calls++;return TRUE;
}
#define network_distributed_server_send_to_all_reliably(m,s) distributed_batch_add(0,m,s,0)
#define network_distributed_client_send_reliably(m,s) distributed_batch_add(HOST_SENDER,m,s,0)
#define network_distributed_server_send_to_machine_reliably(i,m,s) distributed_batch_add(i,m,s,0)
/* (port, this fork: a little-endian build's messages as they are, network_distributed.h;
the client's hold of ChupathingyCE's layouts with an epoch kind, none in the fork's 43; and
its routes to the transport, as they go with no header bytes of the layout's own) */
#define WIRE_MESSAGE(message, size) (message)
#define WIRE_MESSAGE_OUT(message, size)
static boolean distributed_held_back(byte type){(void)type;return FALSE;}
#define network_distributed_client_send(m,s) distributed_batch_add(HOST_SENDER,m,s,0)
#define network_distributed_server_send_to_machine(i,m,s) distributed_batch_add(i,m,s,0)
'''
    code += enum_with(source, "_distributed_wire_to_all_reliably")
    code += function(source, "distributed_wire_write")
    code += ("static boolean distributed_wire_send(short route,long machine_index,void *message,word size)"
             "{return distributed_wire_write(route,machine_index,message,size);}\n")
    for name in ("distributed_fill_header", "distributed_queue_client_ready", "distributed_entry_size", "distributed_send",
                 "distributed_send_to_machine", "distributed_send_to_machine_reliably",
                 "distributed_packer_flush"):
        code += function(source, name)
    code += r'''
int main(void){
 struct distributed_message_header message;
 struct distributed_packer packer;
 setup();memset(&message,0,sizeof(message));memset(&packer,0,sizeof(packer));
 distributed_checkpoint_epoch=2;
 distributed_send(&message,_distributed_message_hit_reports,0,sizeof(message),_distributed_to_host_reliably);
 distributed_send(&message,_distributed_message_player_inputs,0,sizeof(message),_distributed_to_host);
 assert(!wire_calls && !distributed_statistics.sent && !message.checkpoint_epoch);
 packer.sender=HOST_SENDER;packer.type=_distributed_message_player_prediction;
 packer.count=1;packer.prefix_size=4;packer.size=8;
 distributed_packer_flush(&packer);
 assert(!wire_calls && !packer.count && packer.size==4);
 distributed_send(&message,_distributed_message_client_ready,0,sizeof(message),_distributed_to_host_reliably);
 assert(wire_calls==1 && message.checkpoint_epoch==2);
 distributed_identity_sent=distributed_build_sent=TRUE;
 send(NONE,_distributed_message_objects_synchronized,2,100,0,12);
 assert(distributed_checkpoint_synchronized && !distributed_identity_sent && !distributed_build_sent);
 distributed_send(&message,_distributed_message_hit_reports,0,sizeof(message),_distributed_to_host_reliably);
 packer.count=1;packer.size=8;distributed_packer_flush(&packer);
 assert(wire_calls==3 && !packer.count && packer.size==4);
 connection=2;distributed_checkpoint_synchronized=FALSE;
 distributed_send_to_machine(1,&message,_distributed_message_unit_states,0,sizeof(message));
 distributed_send_to_machine_reliably(1,&message,_distributed_message_object_changes,0,sizeof(message));
 distributed_send(&message,_distributed_message_damage_events,0,sizeof(message),_distributed_to_clients);
 assert(wire_calls==6);
 connection=1;in_game=0;
 distributed_send(&message,_distributed_message_chat_up,0,sizeof(message),_distributed_to_host_reliably);
 assert(wire_calls==7);assert(distributed_queue_client_ready(TRUE)&&wire_calls==8);return 0;
}
'''
    run_c(tmp_path, code)


def test_snapshot_completion_retires_predictions_but_keeps_receive_history(tmp_path):
    source = (ROOT / "port/linux/game/network_distributed.c").read_text()
    # Bounded fake storage for the real reset and dispatcher; the separate
    # lifecycle fixture owns actual object/inventory and damage-queue behavior.
    storage = r'''
#define MAXIMUM_TRACKED_PLAYERS 2
#define MAXIMUM_LOCAL_PLAYERS 2
#define OWN_POSITION_TICKS 4
static long distributed_last_sent_time;
static long distributed_locations[MAXIMUM_TRACKED_PLAYERS];
static struct {boolean valid;long dead_since;} distributed_deaths[2];
static int distributed_seat_disagreements[2];
static struct {long player;byte size;} distributed_avatar[MAXIMUM_TRACKED_PLAYERS];
static int distributed_forge_guests[HALO_PORT_MAXIMUM_NETWORK_MACHINES];
static struct {boolean valid;long taken_air_unit_index,taken_air_vehicle;} distributed_accepted[2];
static struct {boolean valid;long taken_host_time;} distributed_predictions[2];
static struct {long unit_index;} distributed_host_speeds[2];
static int distributed_input_facings[2],distributed_seen[2],distributed_viewers[2];
static int distributed_sends[2],distributed_host_states[2],distributed_host_actions[2];
static int distributed_sent_statistics[2],distributed_statistics_cursor,distributed_statistics_due;
static boolean distributed_game_state_retry[HALO_PORT_MAXIMUM_NETWORK_MACHINES];
static long distributed_game_state_checksum,distributed_game_state_time,distributed_host_update_number;
static long distributed_sent_structure_bsp_index,distributed_pickup_count;
static short distributed_host_structure_bsp_index;
static long distributed_host_structure_bsp_start, distributed_host_structure_bsp_offer;
static short distributed_machine_sent_bsp[HALO_PORT_MAXIMUM_NETWORK_MACHINES];
static boolean distributed_machine_bsp_ack[HALO_PORT_MAXIMUM_NETWORK_MACHINES];
static struct {boolean valid;} distributed_machines;
static struct {long flags,unit_index,vehicle_index,seat_index;} distributed_sent_units[2];
static long distributed_player_machines[2];
static struct {long taken_time[2],taken_host_time[2],input_time[2];} distributed_divergence;
static struct {long size,messages;} distributed_batches[MAXIMUM_SENDERS];
/* (port, this fork: the wire layout looked up again, and the epoch of
ChupathingyCE's layouts with one, after a checkpoint) */
static boolean distributed_layout_valid;
static unsigned long distributed_epoch;
static void distributed_layout_refresh(void){distributed_layout_valid=TRUE;}
static struct {long time,unit_index;} distributed_own_positions[2][4];
static int provisional_inputs;
static void update_queues_distributed_reset(void){provisional_inputs=0;}
'''
    code = generated(storage + function(source, "distributed_reset_checkpoint_state"))
    code += r'''
static void provisional(void){
 int i,j;
 provisional_inputs=3;distributed_last_sent_time=111;distributed_pickup_count=3;
 distributed_machines.valid=TRUE;
 for(i=0;i<2;i++){
  distributed_predictions[i].valid=TRUE;distributed_predictions[i].taken_host_time=111;
  distributed_avatar[i].player=99;distributed_avatar[i].size=4;
  distributed_host_states[i]=9;distributed_accepted[i].valid=TRUE;distributed_sends[i]=9;
  distributed_accepted[i].taken_air_unit_index=77;distributed_accepted[i].taken_air_vehicle=88;
  distributed_divergence.input_time[i]=111;distributed_sent_units[i].unit_index=77;
  for(j=0;j<4;j++){distributed_own_positions[i][j].time=111;distributed_own_positions[i][j].unit_index=77;}
 }
 for(i=0;i<MAXIMUM_SENDERS;i++)distributed_batches[i].size=17;
}
int main(void){
 int i,j;long received,sender;
 setup();send(NONE,_distributed_message_checkpoint,2,100,0,12);
 send(NONE,_distributed_message_inventories,2,100,1,13);
 assert(delivered[_distributed_message_inventories]==1);
 received=distributed_received_times[HOST_SENDER][_distributed_message_inventories];
 sender=distributed_sender_times[HOST_SENDER];assert(received==100);
 provisional();
 distributed_host_structure_bsp_index=1;
 distributed_host_structure_bsp_start=7;distributed_host_structure_bsp_offer=9;
 distributed_machine_sent_bsp[0]=1;distributed_machine_bsp_ack[0]=TRUE;
 send(NONE,_distributed_message_objects_synchronized,2,100,1,12);
 assert(!distributed_checkpoint_synchronized && provisional_inputs==3);
 send(NONE,_distributed_message_objects_synchronized,2,100,0,12);
 assert(distributed_checkpoint_synchronized && !provisional_inputs && !distributed_pickup_count);
 assert(distributed_last_sent_time==NONE && !distributed_machines.valid);
 for(i=0;i<2;i++)assert(!distributed_avatar[i].player&&!distributed_avatar[i].size);
 assert(distributed_host_structure_bsp_index==1);
 assert(distributed_host_structure_bsp_start==7 && distributed_host_structure_bsp_offer==9);
 assert(distributed_machine_sent_bsp[0]==NONE && !distributed_machine_bsp_ack[0]);
 for(i=0;i<2;i++){
  assert(!distributed_predictions[i].valid && distributed_predictions[i].taken_host_time==NONE);
  assert(!distributed_host_states[i] && !distributed_accepted[i].valid && !distributed_sends[i]);
  assert(distributed_accepted[i].taken_air_unit_index==NONE && distributed_accepted[i].taken_air_vehicle==NONE);
  assert(distributed_divergence.input_time[i]==NONE && distributed_sent_units[i].unit_index==NONE);
  for(j=0;j<4;j++)assert(distributed_own_positions[i][j].time==NONE && distributed_own_positions[i][j].unit_index==NONE);
 }
 for(i=0;i<MAXIMUM_SENDERS;i++)assert(!distributed_batches[i].size);
 assert(distributed_received_times[HOST_SENDER][_distributed_message_inventories]==received);
 assert(distributed_sender_times[HOST_SENDER]==sender);
 unreliable=1;send(NONE,_distributed_message_inventories,2,99,1,13);unreliable=0;
 assert(delivered[_distributed_message_inventories]==1); /* Snapshot remains newer. */
 send(NONE,_distributed_message_inventories,2,101,1,13);
 assert(delivered[_distributed_message_inventories]==2);
 provisional();send(NONE,_distributed_message_objects_synchronized,2,101,0,12);
 assert(provisional_inputs==3 && distributed_own_positions[0][0].time==111);
 assert(distributed_batches[HOST_SENDER].size==17); /* Duplicate marker preserves current work. */
 distributed_game_state_retry[1]=TRUE;
 distributed_reset_checkpoint_state(TRUE);
 assert(!distributed_game_state_retry[1]);
 assert(distributed_host_structure_bsp_index==NONE);
 assert(distributed_host_structure_bsp_start==NONE && distributed_host_structure_bsp_offer==NONE);
 for(i=0;i<MAXIMUM_SENDERS;i++){
  assert(distributed_sender_times[i]==NONE);
  for(j=0;j<NUMBER_OF_DISTRIBUTED_MESSAGES;j++)assert(distributed_received_times[i][j]==NONE);
 }
 return 0;
}
'''
    run_c(tmp_path, code)


def test_public_epoch_matches_the_active_native_header(tmp_path):
    source = (ROOT / "port/linux/game/network_distributed.c").read_text()
    code = """
#include <assert.h>
static unsigned int distributed_epoch, distributed_checkpoint_epoch;
static struct { int epoch_kind; } layout;
#define distributed_wire_layout() (&layout)
""" + function(source, "network_distributed_epoch") + """
int main(void) {
    distributed_epoch=0; distributed_checkpoint_epoch=7; layout.epoch_kind=0;
    assert(network_distributed_epoch()==7);
    distributed_epoch=8;
    assert(network_distributed_epoch()==7);
    layout.epoch_kind=250;
    assert(network_distributed_epoch()==8);
    distributed_epoch=0;
    assert(network_distributed_epoch()==0);
    return 0;
}
"""
    run_c(tmp_path, code)


def test_score_retry_is_per_guest(tmp_path):
    source = (ROOT / "port/linux/game/network_distributed.c").read_text()
    code = generated().replace("int epoch_kind;", "int epoch_kind,header_extra;")
    code += enum_with(source, "_distributed_wire_to_all_reliably") + r"""
#define MAXIMUM_GAME_STATE_SIZE 64
#define GAME_STATE_MINIMUM_TICKS 12
#define WIRE_MESSAGE(m,s) (m)
static long now,score,postgame,fail,attempts[4],last[4],distributed_game_state_time=NONE;
static long distributed_game_state_postgame;
static unsigned long distributed_game_state_checksum;
static boolean distributed_game_state_retry[4];
static long game_time_get(void){return now;}
static boolean distributed_held_back(byte type){return FALSE;}
static short distributed_client_machines(long *ids,short n){ids[0]=1;ids[1]=2;return 2;}
static long game_engine_write_network_state(byte *p,long n){
 memcpy(p,&postgame,4);memcpy(p+4,&score,4);return 8;
}
static boolean distributed_fill_header(void *m,byte t,short c,word size){
 assert(t==_distributed_message_game_state && size==sizeof(struct distributed_message_header)+8);
 memset(m,0,sizeof(struct distributed_message_header));((byte*)m)[2]=t;
 return TRUE;
}
#define MAXIMUM_MESSAGE_SIZE 4095
#define NETWORK_RULES_EPOCH_SIZE 4
#define NETWORK_RULES_BATCH_KIND 16
#define NETWORK_RULES_HEADER_EXTRA_LIMIT 8
#define distributed_epoch 42
#define network_rules_reliable_split(...) 0
#define distributed_kind_entry_size(...) 0
#define build_message_header(...) ((void)0)
#define error(...) assert(0)
#define network_distributed_client_send(...) FALSE
#define network_distributed_client_send_reliably(...) FALSE
#define network_distributed_server_send_to_all_reliably(...) FALSE
#define network_distributed_server_send_to_machine(...) FALSE
static boolean network_distributed_server_send_to_machine_reliably(long guest,void *m,word size){
 assert(guest==1||guest==2);
 assert(size==sizeof(struct distributed_message_header)+8+distributed_wire_layout()->header_extra);
 if(distributed_wire_layout()->epoch_kind)assert(((byte*)m)[NETWORK_RULES_HEADER_SIZE]==42);
 attempts[guest]++;
 if(guest==fail)return FALSE;
 memcpy(&last[guest],(byte*)m+size-4,4);return TRUE;
}
"""
    rules = (ROOT / "port/linux/game/network_rules.c").read_text()
    for name in ("rules_word", "rules_put_word", "rules_put_long", "rules_header_size", "network_rules_header_expand"):
        code += function(rules, name)
    code += function(source, "distributed_wire_write") + function(source, "distributed_wire_send")
    code += function(source, "distributed_checksum") + function(source, "distributed_send_game_state")
    code += r"""
int main(void){
 score=5;fail=2;distributed_send_game_state(NONE);
 assert(last[1]==5&&last[2]==0);
 now=6;fail=0;distributed_send_game_state(NONE);
 assert(attempts[1]==1&&attempts[2]==2&&last[2]==5);
 struct network_rules_layout *layout=(struct network_rules_layout*)distributed_wire_layout();
 layout->header_extra=4;layout->epoch_kind=1;
 now=12;fail=1;distributed_send_game_state(1);
 now=18;fail=0;distributed_send_game_state(NONE);
 assert(attempts[1]==3&&attempts[2]==2);
 now=24;fail=2;score=6;distributed_send_game_state(NONE);
 now=30;fail=0;score=7;postgame=1;distributed_send_game_state(NONE);
 assert(last[1]==7&&last[2]==7);
 now=36;distributed_send_game_state(NONE);
 assert(attempts[1]==5&&attempts[2]==4);
 return 0;
}
"""
    run_c(tmp_path, code)


def test_host_revert_retries_refused_boundaries(tmp_path):
    source = (ROOT / "port/linux/game/network_distributed.c").read_text()
    code = generated() + r"""
#define network_coop_active() TRUE
#define NUMBEROF(a) (sizeof(a)/sizeof((a)[0]))
static boolean distributed_checkpoint_retry[HALO_PORT_MAXIMUM_NETWORK_MACHINES];
static int refused, attempts[4], deliveries[4], snapshots;
static unsigned long last_epoch[4];
static short distributed_client_machines(long *ids,short n){
 assert(n==4);ids[0]=1;ids[1]=2;return 2;
}
static boolean distributed_send_to_machine_reliably(long m,void *p,byte t,short count,word size){
 assert((m==1||m==2)&&t==_distributed_message_checkpoint&&!count&&size==sizeof(struct distributed_message_header));
 attempts[m]++;
 if(m==refused)return FALSE;
 last_epoch[m]=distributed_checkpoint_epoch;
 deliveries[m]++;
 return TRUE;
}
static void network_objects_host_reverted(void){snapshots++;}
static void network_actors_host_reverted(void){}
"""
    for name in ("distributed_checkpoint_to_machine", "distributed_retry_checkpoints", "network_distributed_reverted"):
        code += function(source, name)
    run_c(tmp_path, code + r"""
int main(void){
 setup();connection=_game_connection_network_server;
 refused=2;network_distributed_reverted();
 assert(snapshots==1&&deliveries[1]==1&&!deliveries[2]);
 distributed_retry_checkpoints();
 assert(attempts[1]==1&&attempts[2]==2);
 network_distributed_reverted();
 refused=0;distributed_retry_checkpoints();distributed_retry_checkpoints();
 assert(deliveries[1]==2&&deliveries[2]==1&&last_epoch[2]==distributed_checkpoint_epoch);
 assert(attempts[1]==2&&attempts[2]==4);
 refused=1;network_distributed_reverted();
 refused=0;assert(distributed_checkpoint_to_machine(1));
 distributed_retry_checkpoints();
 assert(attempts[1]==4&&attempts[2]==5);
 return 0;
}
""")
