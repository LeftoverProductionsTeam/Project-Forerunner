"""Compile the native Conquest transition and group publication code."""
from pathlib import Path
import os
import shutil
import subprocess

import pytest
from harness import function


def test_conquest_outputs(tmp_path):
    cc = shutil.which("clang")
    if not cc:
        pytest.skip("clang required")
    src = (Path(__file__).resolve().parents[1] / "source/game/game_engine_king.c").read_text()
    engine = (Path(__file__).resolve().parents[1] / "source/game/game_engine.c").read_text()
    code = r'''
#include <stdlib.h>
/* Report failures without opening a Windows CRT dialog. */
#define assert(x) do { if (!(x)) { fprintf(stderr,"%s\n",#x); exit(1); } } while (0)
#include <stdio.h>
#include <wchar.h>
#include <string.h>
#define NONE -1
#define TRUE 1
#define MAXIMUM_HILLS_AT_ONCE 5
#define CONQUEST_STARTING_TICKETS 100
#define CONQUEST_CAPTURE_TIME 150
typedef float real;
typedef int boolean;
static int king_hill_count = 2, writes, lookups, errors;
typedef unsigned char byte;
#define FALSE 0
#define NUMBEROF(a) (sizeof(a)/sizeof((a)[0]))
#define VALID_INDEX(i,n) ((i)>=0 && (i)<(n))
#define csmemcpy memcpy
#define csmemset memset
#define king_hill_uncontrolled 0
#define find_hill(h) assert(0)
#define king_client_score_sounds(...) assert(0)
#define game_engine_play_multiplayer_sound(...) assert(0)
static struct king_hill {long hill_id, hill_previous_controller, hill_state;} king_hills[5]={{17},{9}};
static struct king_globals {long score[2], score_tick[2], hill_id, hill_timer;} king_globals;
static void king_hills_to_globals(void){king_globals.hill_id=king_hills[0].hill_id;}
static boolean conquest_active=TRUE;
static long conquest_next_bleed;
#define CONQUEST_BLEED_INTERVAL 90
#define MIN(a,b) ((a)<(b)?(a):(b))
#define TEST_FLAG(f,b) ((f)&(1u<<(b)))
#define _object_dead_bit 0
#define king_hill_contested 1
#define king_hill_controlled_red 2
#define king_hill_controlled_blue 3
#define usnprintf swprintf
struct data_iterator { long datum_index; };
static struct player_datum {long team_index,unit_index;boolean quit_out_of_game;} player_data[2]={{0,0,0},{1,1,0}};
static struct unit_datum {struct {long damage_flags;} object;} units[2];
static long occupied[2]={NONE,NONE},ended;
#define game_engine_can_score() (!ended)
#define game_engine_end_game() (++ended)
#define data_iterator_new(i,d) ((i)->datum_index=NONE)
static struct player_datum *data_iterator_next(struct data_iterator *it){
    return ++it->datum_index<2 ? &player_data[it->datum_index] : NULL;
}
#define unit_get(i) (&units[i])
static int player_inside_this_hill(long player,struct king_hill const *hill){
    return occupied[player]==hill-king_hills;
}
static float values[9];
static short conquest_locks[5], conquest_awards[2];
static boolean conquest_award_high[2], conquest_locks_bound;
static long conquest_award_count[2], conquest_award_tick[2] = {-1,-1};
static short conquest_lock_state[5];
static long conquest_unlock_tick[5] = {-1,-1,-1,-1,-1};
static int test_tick, test_client;
#define game_time_get() test_tick
#define game_connection() test_client
#define _game_connection_network_client 1
#define error(...) errors++
static boolean device_group_find_named(const char *name,short *group) {
    const char *names[]={"gs_hill_17_red","gs_hill_17_blue","gs_hill_17_contested","gs_tickets_red","gs_tickets_blue","gs_hill_17_red_progress","gs_hill_17_blue_progress","gs_hill_17_locked"};
    lookups++;
    *group=NONE;
    for(int i=0;i<8;i++) if(!strcmp(name,names[i])) *group=i;
    return strcmp(name,"gs_hill_9_blue") != 0;
}
static float device_group_get_value(short i){assert(i>=0 && i<9);return values[i];}
static void device_group_set_actual_value(short i,float v){values[i]=v;writes++;}
''' + src[src.index("struct king_extra_hills_network_state\n"):src.index("\n};",src.index("struct conquest_network_state\n"))+3] + r'''
static struct conquest_network_state conquest;
''' + src[src.index("static struct\n{\n\tshort owner["):src.index("static short conquest_group")] + "\n".join(
        function(src, name) for name in ("conquest_group", "conquest_write", "conquest_publish",
                                        "game_engine_king_test_sample", "conquest_score_objectives", "conquest_update_zone", "conquest_lock_group", "conquest_score_zone",
                                        "conquest_update", "conquest_zone_message", "game_engine_king_write_network_state",
                                        "game_engine_king_read_network_state")) + r'''
enum {game_engine_ctf, game_engine_slayer, game_engine_oddball, game_engine_king, game_engine_race};
static struct {long postgame_state;} game_engine_globals;
#define game_engine 1
#define game_engine_get_type() game_engine_king
#define game_engine_ctf_write_network_state(a,b) 0
#define infection_enabled() 0
#define infection_write_network_state(a,b) 0
#define game_engine_slayer_write_network_state(a,b) 0
#define game_engine_oddball_write_network_state(a,b) 0
#define game_engine_race_write_network_state(a,b) 0
''' + function(engine, "game_engine_write_network_state") + r'''
static void hold(int occupants) {
    for(int i=0;i<CONQUEST_CAPTURE_TIME;i++) {
        conquest_update_zone(&conquest.zones[0],occupants);
        conquest_publish();
    }
}
int main(void) {
    conquest.zones[0].owner = conquest.zones[0].contender = NONE;
    conquest_publish();
    assert(errors==1 && lookups==12 && writes==2 && values[3]==1 && values[4]==1);
    for(int i=0;i<75;i++) conquest_update_zone(&conquest.zones[0],1);
    conquest_publish();
    assert(values[5]==.5f && !values[6]);
    hold(3);
    assert(values[5]==.5f && values[2]);
    conquest_update_zone(&conquest.zones[0],0);
    conquest_publish();
    assert(values[5]<.5f && values[5]>0 && !values[2]);
    hold(1);
    assert(values[0]==1 && values[1]==0 && !values[5]);
    hold(3);
    assert(values[0]==1 && values[2]==1 && !values[6]);
    conquest_update_zone(&conquest.zones[0],2);
    conquest_publish();
    assert(values[6]>0 && values[0]);
    for(int i=1;i<150;i++) conquest_update_zone(&conquest.zones[0],2);
    conquest_publish();
    assert(!values[6] && !values[0] && !values[1] && !values[2]);
    hold(2);
    assert(values[1]==1 && lookups==12);
    conquest_awards[0]=7;
    conquest_awards[1]=NONE;
    values[7]=.5f;
    king_globals.score[0]=23;
    test_tick=41;
    conquest_score_objectives();
    conquest_score_objectives();
    assert(king_globals.score[0]==24 && !king_globals.score[1]);
    assert(conquest_award_count[0]==1 && conquest_award_tick[0]==41);
    values[7]=0;conquest_score_objectives();
    values[7]=1;conquest_score_objectives();
    assert(king_globals.score[0]==25);
    values[7]=0;
    king_globals.score[1]=100;
    conquest_awards[1]=7;
    values[7]=1;conquest_score_objectives();
    assert(king_globals.score[1]==100 && king_globals.score[0]==25);
    values[7]=0;
    conquest_publish();
    assert(values[3]==0 && values[4]==.75f);
    /* Pass a real King payload through the production writer and reader.
       An undersized send must never advertise a partial Conquest state. */
    byte wire[sizeof(king_globals)+sizeof(struct king_extra_hills_network_state)+sizeof(conquest)];
    king_hills_to_globals();
    conquest.zones[1].owner=conquest.zones[1].contender=NONE;
    for(int i=0;i<75;i++) conquest_update_zone(&conquest.zones[0],1);
    conquest_update_zone(&conquest.zones[0],3);
    for(long size=0;size<(long)sizeof(wire);size++)
        assert(game_engine_king_write_network_state(wire,size)==0);
    byte packet[sizeof(long)+sizeof(wire)];
    for(long size=0;size<(long)sizeof(packet);size++)
        assert(game_engine_write_network_state(packet,size)==0);
    assert(game_engine_write_network_state(packet,sizeof(packet))==sizeof(packet));
    memcpy(wire,packet+sizeof(long),sizeof(wire));
    memset(&conquest,0,sizeof(conquest));
    memset(&king_globals,0,sizeof(king_globals));
    memset(values,0,sizeof(values));
    conquest_outputs.bound=0;
    writes=0;
    assert(!game_engine_king_read_network_state(wire,sizeof(wire)-1,TRUE));
    king_hills[1].hill_id=12;
    assert(!game_engine_king_read_network_state(wire,sizeof(wire),TRUE));
    assert(!writes && !king_globals.score[0] && !conquest_outputs.bound);
    king_hills[1].hill_id=9;
    assert(game_engine_king_read_network_state(wire,sizeof(wire),TRUE));
    assert(writes==4 && values[1]==1 && values[2]==1 && values[4]==.75f && values[5]==.5f);
    assert(game_engine_king_read_network_state(wire,sizeof(wire),FALSE));
    assert(writes==4);
    long controlled[2]={0};
    conquest_locks[0]=conquest_lock_group(17);
    conquest_locks[1]=conquest_lock_group(9);
    assert(conquest_locks[0]==7 && conquest_locks[1]==NONE);
    values[7]=.5f;
    conquest_score_zone(0,1,controlled);
    assert(!controlled[1] && conquest.zones[0].progress==75 && !conquest.zones[0].contested);
    conquest_score_zone(0,3,controlled);
    assert(conquest.zones[0].contested && !controlled[1]);
    conquest_score_zone(1,2,controlled);
    assert(conquest.zones[1].progress==1);
    values[7]=0;
    conquest_score_zone(0,1,controlled);
    assert(controlled[1]==1 && conquest.zones[0].progress==76);
    char sample[256];
    conquest_locks_bound=TRUE;
    assert(game_engine_king_test_sample(0,sample,sizeof(sample)));
    assert(strstr(sample,"locked=0 unlock_tick=41") && strstr(sample,"awards=2,0"));
    assert(!game_engine_king_test_sample(-1,sample,sizeof(sample)));
    assert(!game_engine_king_test_sample(2,sample,sizeof(sample)));
    assert(!game_engine_king_test_sample(0,sample,12));
    test_tick=151; values[7]=0; conquest_score_objectives();
    king_globals.score[0]=0; king_globals.score[1]=0;
    conquest_awards[0]=NONE; values[7]=1;
    conquest_score_objectives(); conquest_score_objectives();
    assert(game_engine_king_test_sample(0,sample,sizeof(sample)));
    assert(strstr(sample,"tickets=99,100") && strstr(sample,"awards=2,1 award_ticks=41,151"));
    test_client=1;
    assert(game_engine_king_test_sample(0,sample,sizeof(sample)));
    assert(strstr(sample,"tickets=99,100") && !strstr(sample,"locked=") && !strstr(sample,"awards="));
    /* Two-stage Blue breach contract. Stand in only for Spark's script
       writing separate lock and score groups after the first capture. */
    test_client=0;
    memset(&conquest,0,sizeof(conquest));
    for(int i=0;i<2;i++) conquest.zones[i].owner=conquest.zones[i].contender=NONE;
    conquest_locks[0]=NONE; conquest_locks[1]=7;
    conquest_awards[1]=8;
    values[7]=1; values[8]=0;
    conquest_score_objectives();
    king_globals.score[1]=6;
    conquest_publish();
    assert(!values[1]);
    for(test_tick=200;test_tick<200+CONQUEST_CAPTURE_TIME;test_tick++) {
        conquest_score_zone(0,2,controlled);
        conquest_score_zone(1,2,controlled);
        conquest_publish();
        assert(!conquest.zones[1].progress && conquest.zones[1].owner==NONE);
    }
    assert(values[1]==1);
    values[7]=0; values[8]=1;
    conquest_score_zone(1,2,controlled);
    conquest_score_objectives();
    assert(conquest_unlock_tick[1]==test_tick && conquest.zones[1].progress==1);
    assert(conquest_award_tick[1]==test_tick && king_globals.score[1]==7);
    for(int i=1;i<CONQUEST_CAPTURE_TIME;i++) {
        test_tick++;
        conquest_score_zone(1,2,controlled);
        conquest_score_objectives();
    }
    assert(conquest.zones[1].owner==1 && king_globals.score[1]==7);
    assert(game_engine_write_network_state(packet,sizeof(packet))==sizeof(packet));
    memcpy(wire,packet+sizeof(long),sizeof(wire));
    test_client=1;
    memset(&conquest,0,sizeof(conquest));
    memset(&king_globals,0,sizeof(king_globals));
    assert(game_engine_king_read_network_state(wire,sizeof(wire),TRUE));
    assert(game_engine_king_read_network_state(wire,sizeof(wire),FALSE));
    assert(conquest.zones[0].owner==1 && conquest.zones[1].owner==1);
    assert(king_globals.score[1]==7);
    /* Run the host update through a complete match. The lock must travel
       with the initial snapshot even when the guest has no local script. */
    memset(&conquest,0,sizeof(conquest));
    for(int i=0;i<2;i++) conquest.zones[i].owner=conquest.zones[i].contender=NONE;
    memset(king_globals.score,0,sizeof(king_globals.score));
    test_client=0;
    test_tick=1;
    occupied[1]=1;
    values[7]=1;values[8]=0;
    conquest_update();
    wchar_t status[64];
    conquest_zone_message(1,1,status,64);
    assert(!wcscmp(status,L"Territory locked") && !conquest.zones[1].progress);
    assert(game_engine_king_write_network_state(wire,sizeof(wire))==sizeof(wire));
    struct king_globals snapshot;
    memcpy(&snapshot,wire,sizeof(snapshot));
    snapshot.hill_timer=-4;
    memcpy(wire,&snapshot,sizeof(snapshot));
    assert(!game_engine_king_read_network_state(wire,sizeof(wire),FALSE));
    assert(game_engine_king_write_network_state(wire,sizeof(wire))==sizeof(wire));
    test_client=1;
    king_globals.hill_timer=0;
    values[7]=0;
    assert(game_engine_king_read_network_state(wire,sizeof(wire),TRUE));
    conquest_update();
    conquest_zone_message(1,1,status,64);
    assert(!wcscmp(status,L"Territory locked"));
    test_client=0;
    for(test_tick=2;test_tick<=76;test_tick++) conquest_update();
    assert(conquest.zones[1].progress==75);
    occupied[0]=1;
    conquest_update();
    conquest_zone_message(1,0,status,64);
    assert(!wcscmp(status,L"Territory contested"));
    occupied[1]=NONE;
    test_tick++;
    conquest_update();
    conquest_zone_message(1,0,status,64);
    assert(!wcscmp(status,L"Clearing enemy progress") && conquest.zones[1].progress==74);
    occupied[1]=1;
    units[0].object.damage_flags=1;
    for(;test_tick<10000 && !ended;test_tick++) conquest_update();
    assert(ended==1 && king_globals.score[1]==100 && !king_globals.score[0]);
    assert(!values[3] && values[4]==1);
    assert(game_engine_king_write_network_state(wire,sizeof(wire))==sizeof(wire));
    test_client=1;
    memset(&king_globals,0,sizeof(king_globals));
    assert(game_engine_king_read_network_state(wire,sizeof(wire),FALSE));
    conquest_zone_message(1,1,status,64);
    assert(!wcscmp(status,L"Territory held") && king_globals.score[1]==100);
    conquest_active=FALSE;
    king_globals.hill_timer=1800;
    assert(game_engine_king_write_network_state(wire,sizeof(king_globals))==sizeof(king_globals));
    memcpy(&snapshot,wire,sizeof(snapshot));
    assert(snapshot.hill_timer==1800);
}
'''
    source = tmp_path / "signals.c"
    binary = tmp_path / ("signals.exe" if os.name == "nt" else "signals")
    source.write_text(code)
    subprocess.run([cc, "-std=c11", str(source), "-o", str(binary)], check=True, timeout=15)
    subprocess.run([str(binary)], check=True, timeout=10)
