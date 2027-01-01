"""Exercise the native vehicle rule resolver shared by direct play and hosted rotations."""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import function, read, structure
from test_hud_button_style import run_c


def test_vehicle_rule_precedence(tmp_path):
    source = read("port/linux/game/server_gametypes.c")
    for builder in ("server_gametype_from_text", "server_gametype_build"):
        body = function(source, builder)
        assert body.rindex("server_gametype_apply_rules(") < body.index("server_vehicle_rules_finish(")
    run_c(tmp_path, r"""
#include <assert.h>
#include <string.h>
typedef unsigned char byte;
typedef int boolean;
enum { NONE = -1, FALSE = 0, TRUE = 1, NUMBER_OF_VARIANT_VEHICLES = 6,
       VARIANT_VEHICLE_SET_PC = 254, VARIANT_VEHICLE_SET_CUSTOM = 255 };
struct game_variant { struct { long vehicle_set; } universal_variant; };
struct game_variant_options { byte vehicle_set[2], vehicle_counts[2][6]; };
""" + structure(source, "server_vehicle_rules") + "\n" + function(source, "server_vehicle_rule") +
          "\n" + function(source, "server_vehicle_rules_finish") + r"""
#define apply(key, value) server_vehicle_rule(&rules, key, value, &variant, &options)
#define finish(red, blue) do { \
    server_vehicle_rules_finish(&rules, &variant, &options); \
    assert(options.vehicle_set[0] == (red) && options.vehicle_set[1] == (blue)); \
} while (0)
int main(void) {
    struct game_variant variant = {{1}};
    struct game_variant_options options = {{2, 3}, {{0}}};
    struct server_vehicle_rules empty = {NONE, FALSE, FALSE}, rules = empty;
    finish(2, 3); /* Untouched saved profile. */
    options.vehicle_set[0] = options.vehicle_set[1] = 1; /* SWAT starts with none. */
    apply("vehicle_set", 2);
    finish(2, 2);
    rules = empty;
    apply("team_vehicles", 0);
    apply("vehicle_set", 3);
    apply("ghosts", 2);
    finish(3, 3);
    rules = empty;
    apply("vehicle_set", 3);
    apply("team_vehicles", 0);
    finish(3, 3);
    rules = empty;
    apply("vehicle_set", 1);
    apply("warthogs", 2);
    finish(255, 255);
    assert(variant.universal_variant.vehicle_set == 0);
    assert(options.vehicle_counts[0][0] == 2 && options.vehicle_counts[1][0] == 2);
    rules = empty;
    apply("team_vehicles", 1);
    apply("ghosts", 0);
    apply("vehicle_set", 1);
    finish(254, 254);
    rules = empty;
    apply("team_vehicles", 1); /* file */
    apply("team_vehicles", 2); /* rotation */
    finish(255, 255);
    assert(variant.universal_variant.vehicle_set == 0);
    return 0;
}
""")


def test_ce_placement_rules(tmp_path):
    source = read("source/game/game_engine.c")
    start = source.index("enum\n{", source.index("Forerunner: local games and explicit host grants"))
    end = source.index("#endif", start)
    header = read("source/game/game_engine.h")
    types = header[header.index("enum\n{\n\t_variant_vehicle_warthog"):]
    run_c(tmp_path, r"""
#include <assert.h>
#include <string.h>
typedef unsigned char byte;
typedef unsigned short word;
typedef int boolean;
#define csmemcpy memcpy
#define TEST_FLAG(n,b) (((n) >> (b)) & 1)
enum { NONE=-1,FALSE=0,TRUE=1,_game_connection_local=0,game_engine_slayer=1,
 game_engine_ctf,game_engine_king,game_engine_oddball };
enum { _game_engine_vehicles_default=0,_game_engine_vehicles_none,_game_engine_vehicles_warthog };
""" + types[:types.index("};")+2] + r"""
struct scenario_object_datum {short palette_entry_index; byte pad[86]; word team, flags; byte tail[28];};
struct scenario_object_palette_entry {struct {long index;} reference;};
struct tag_block {int count;void *data;};
struct scenario {struct tag_block vehicle_palette,vehicles;};
static struct scenario_object_datum rows[1024];
static int visits;
static struct scenario_object_palette_entry palette[7];
static struct scenario map={{7,palette},{10,rows}};
static struct scenario *global_scenario_get(void){return &map;}
#define TAG_BLOCK_GET_ELEMENT(block,i,t) (((t*)(block)->data)+(i))
#define tag_block_get_element_with_size(block,i,size) (++visits,(byte*)(block)->data+(i)*(size))
enum {_game_connection_network_server=2, _network_game_ce_vehicle_placement_bit=5};
static struct network_game_server {byte cooperative_flags;};
#define global_network_game_server_get() (&server_data)
static struct network_game_server server_data;
#define network_game_server_get_game(s) (s)
static int game_engine=1,ce=1,connection,grant,local_server,forge;
static boolean network_game_port_hosting_local(void){return local_server;}
static boolean network_game_forge_hosting(void){return forge;}
static boolean network_game_client_ce_vehicle_placement(void){return grant;}
static struct {short game_engine_index;struct {int vehicle_set,teams;} universal_variant;} global_variant;
struct game_variant_options {byte vehicle_set[2],vehicle_counts[2][6];};
static struct game_variant_options opts;
#define game_variant_options_get() (&opts)
#define game_connection() connection
boolean cache_file_tags_are_ce(void){return ce;}
static long game_engine_multiplayer_vehicle(short i){return i+10;}
""" + source[start:end] + r"""
#define allowed(i) game_engine_ce_vehicle_placement_allowed(&rows[i])
int main(void){
 int i;
 assert(sizeof(rows[0])==0x78);
 for(i=0;i<7;i++)palette[i].reference.index=10+i;
 for(i=0;i<10;i++){rows[i].flags=0x101;rows[i].team=i>=6;}
 global_variant.game_engine_index=game_engine_slayer;
 rows[0].flags=1;rows[1].flags=0x100;rows[2].palette_entry_index=6;
 assert(!allowed(0)&&!allowed(1)&&!allowed(2)&&allowed(3));
 connection=1;
 assert(!game_engine_ce_vehicle_rules()&&allowed(0)&&!allowed(1)&&allowed(2));
 grant=1;
 assert(!allowed(0)&&allowed(3));
 grant=0;
 connection=2;assert(allowed(0));
 local_server=1;
 assert(!allowed(0)&&!allowed(1)&&!allowed(2)&&allowed(3));
 forge=1;assert(allowed(0));
 forge=0;ce=0;assert(allowed(0));
 ce=1;local_server=0;assert(allowed(0));
 server_data.cooperative_flags=0x20;assert(!allowed(0)&&allowed(3));
 connection=0;
 opts.vehicle_set[0]=VARIANT_VEHICLE_SET_PC;
 assert(allowed(0)&&!allowed(1)&&allowed(2));
 opts.vehicle_set[0]=_game_engine_vehicles_warthog;
 assert(allowed(1)&&allowed(3)&&!allowed(4)&&allowed(6)&&allowed(7)&&!allowed(8));
 global_variant.universal_variant.teams=1;
 opts.vehicle_set[1]=_game_engine_vehicles_none;
 assert(allowed(5)&&!allowed(6));
 opts.vehicle_set[1]=VARIANT_VEHICLE_SET_CUSTOM;
 opts.vehicle_counts[1][_variant_vehicle_banshee]=1;
 rows[6].palette_entry_index=rows[7].palette_entry_index=3;
 assert(allowed(6)&&!allowed(7)&&!allowed(8));
 for(i=0;i<4;i++){
  global_variant.game_engine_index=game_engine_slayer+i;
  rows[6].flags=0x100<<i;assert(allowed(6));
  rows[6].flags=1<<i;assert(!allowed(6));
 }
 global_variant.game_engine_index=game_engine_slayer;
 opts.vehicle_set[0]=opts.vehicle_set[1]=_game_engine_vehicles_warthog;
 map.vehicles.count=1024;
 for(i=0;i<1024;i++){rows[i].flags=0x101;rows[i].team=i%2;rows[i].palette_entry_index=0;}
 visits=0;
 for(i=0;i<1024;i++)assert(allowed(i)==(i<8));
 assert(visits<=8192);
 global_variant.universal_variant.teams=0;
 visits=0;
 for(i=0;i<1024;i++)assert(allowed(i)==(i<4));
 assert(visits<=8192);
 opts.vehicle_set[0]=VARIANT_VEHICLE_SET_CUSTOM;
 for(int red=0;red<=10;red++){
  for(int blue=0;blue<=10;blue++){
   map.vehicles.count=red+blue;
   for(i=0;i<red+blue;i++)rows[i].team=i<blue;
   for(int quota=0;quota<=21;quota++){
    opts.vehicle_counts[0][_variant_vehicle_warthog]=quota;
    int taken[2]={0,0};
    for(int j=0;j<quota && j<red+blue;j++){
     int side=taken[0]>taken[1];
     if(taken[side]==(side?blue:red))side=1-side;
     taken[side]++;
    }
    visits=0;
    for(i=0;i<red+blue;i++)assert(allowed(i)==(i<blue?i<taken[1]:i-blue<taken[0]));
    if(!quota)assert(!visits);
   }
  }
 }
 global_variant.game_engine_index=99;assert(!game_engine_ce_vehicles_by_placement());
 global_variant.game_engine_index=game_engine_ctf;ce=0;assert(!game_engine_ce_vehicles_by_placement());
 return 0;
}
""")
