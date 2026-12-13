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
    code = r'''
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define NONE -1
#define TRUE 1
#define MAXIMUM_HILLS_AT_ONCE 5
#define CONQUEST_STARTING_TICKETS 100
#define CONQUEST_CAPTURE_TIME 150
typedef float real;
typedef int boolean;
static int king_hill_count = 2, writes, lookups, errors;
static struct {long hill_id;} king_hills[]={{17},{9}};
static struct {int score[2];} king_globals;
static float values[7];
#define error(...) errors++
static boolean device_group_find_named(const char *name,short *group) {
    const char *names[]={"gs_hill_17_red","gs_hill_17_blue","gs_hill_17_contested","gs_tickets_red","gs_tickets_blue","gs_hill_17_red_progress","gs_hill_17_blue_progress"};
    lookups++;
    *group=NONE;
    for(int i=0;i<7;i++) if(!strcmp(name,names[i])) *group=i;
    return strcmp(name,"gs_hill_9_blue") != 0;
}
static float device_group_get_value(short i){assert(i>=0 && i<7);return values[i];}
static void device_group_set_actual_value(short i,float v){values[i]=v;writes++;}
''' + src[src.index("struct conquest_zone\n"):src.index("\n};",src.index("struct conquest_network_state\n"))+3] + r'''
static struct conquest_network_state conquest;
''' + src[src.index("static struct\n{\n\tshort owner["):src.index("static short conquest_group")] + "\n".join(
        function(src, name) for name in ("conquest_group", "conquest_write", "conquest_publish",
                                        "conquest_update_zone")) + r'''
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
    king_globals.score[0]=25;
    king_globals.score[1]=100;
    conquest_publish();
    assert(values[3]==0 && values[4]==.75f);
    /* Apply the same state to a fresh peer, then publish it unchanged. */
    memset(values,0,sizeof(values));
    conquest_outputs.bound=0;
    writes=0;
    conquest_publish();
    conquest_publish();
    assert(writes==2 && values[1]==1 && values[4]==.75f);
}
'''
    source = tmp_path / "signals.c"
    binary = tmp_path / ("signals.exe" if os.name == "nt" else "signals")
    source.write_text(code)
    subprocess.run([cc, "-std=c11", str(source), "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)
