"""Local and network campaign boarding. Exercise the real tick and control paths with synthetic seats."""
from pathlib import Path
from xml.etree import ElementTree

import port_settings
from test_hud_button_style import run_c

ROOT = Path(__file__).resolve().parents[1]
GAME = ROOT / "port/linux/game"


def test_profile():
    name, lines = next((k, v) for k, v in port_settings.settings_files().items()
                       if k.endswith(".gameplay_settings.xml"))
    text = (ROOT / "port/assets/menus/ce" / name).read_text()
    assert text == "\n".join(lines)
    spinner, = ElementTree.fromstring(text).findall(".//widget[@setting='game.vehicle_hijack']")
    assert spinner.get("values") == "true|false"
    assert '"game.vehicle_hijack", _config_boolean, "false"' in (GAME.parent / "src/port_config.c").read_text()


def test_private_boarding_offer(tmp_path):
    from harness import function
    offer = function((GAME / "network_test.c").read_text(), "network_test_boarding_offer")
    peer = (GAME.parent / "src/delta_peer_game.c").read_text()
    for role, hosting in (("host", 1), ("client", 0)):
        session = peer.split(f"delta_game.role = _role_{role};", 1)[1].split("#endif", 1)[0]
        assert f"delta_game.peer.local.vehicle_hijack = network_test_boarding_offer({hosting});" in session
    run_c(tmp_path, """
#include <assert.h>
#include <string.h>
enum { _network_test_host, _network_test_join, browse };
static struct {
    int checked, public_game, mode, local;
    const char *variant_name;
    struct { unsigned ipv4; } direct;
} network_test;
static int enabled;
static int config_boolean(const char *key) {
    assert(!strcmp(key,"game.vehicle_hijack")); return enabled;
}
""" + offer + """
int main(void) {
    network_test.variant_name="coop";
    assert(!network_test_boarding_offer(1));
    network_test.checked=1;
    assert(!network_test_boarding_offer(1));
    enabled=1;
    assert(network_test_boarding_offer(1) && !network_test_boarding_offer(0));
    network_test.public_game=1; assert(!network_test_boarding_offer(1));
    network_test.public_game=0; network_test.local=1; assert(!network_test_boarding_offer(1));
    network_test.local=0; network_test.variant_name="slayer"; assert(!network_test_boarding_offer(1));
    network_test.mode=_network_test_join; assert(!network_test_boarding_offer(0));
    network_test.direct.ipv4=0x7f000001;
    assert(network_test_boarding_offer(0) && !network_test_boarding_offer(1));
    network_test.mode=browse; assert(!network_test_boarding_offer(0));
    return 0;
}
""")


def test_local_boarding(tmp_path):
    src = (GAME / "vehicle_hijack.c").read_text()

    def function(name):
        i = src.index(name + ("(void)" if name == "vehicle_hijack_enabled" else "(\n"))
        return src[src.rfind("\n", 0, i):src.index("\n}", i)+3]

    run_c(tmp_path, r'''
#include <assert.h>
#include <string.h>
typedef int boolean;
typedef float real;
typedef struct { float x,y,z; } real_point3d, real_vector3d;
#define TRUE 1
#define FALSE 0
#define NONE (-1)
#define csmemset memset
#define TEST_FLAG(v,b) ((v)&(1<<(b)))
#define SET_FLAG(v,b,x) ((v)=(x)?((v)|(1<<(b))):((v)&~(1<<(b))))
#define error(...) ((void)0)
''' + (GAME / "vehicle_hijack.h").read_text() + r'''
enum { _game_connection_local, _game_connection_network_server, _game_connection_network_client, _scenario_type_solo, _unit_control_jump_bit,
    _unit_control_use_equipment_bit, _unit_control_weapon_primary_trigger_bit,
    _unit_control_crouch_modifier_bit, _unit_control_action_bit, _unit_control_swap_weapons_bit,
    UNIT_CONTROL_PORT_ACTION_ONLY_BIT, _biped_airborne_bit };
static struct { int type; } map;
static int net, engine, stubbs, setting, extraction, now, strikes, throws, entries, valid;
static int negotiated,local_unit,cancels,starts,replica_seats;
static int offered=0,occupant=11,ordinary,ordinary_calls;
#define vehicle_hijack_seat_offered(p,v) ((p)==4 && (v)==20 && vehicle_hijack_enabled()?offered:NONE)
#define vehicle_hijack_rider(v,s) (((v)==20 && !(s))?occupant:NONE)
#define game_connection() net
#define network_coop_active() (net==1 || net==2)
#define host_rules_vehicle_hijack() negotiated
#define distributed_hijack_send(j,r,v,s,c) ((void)(j),(void)(r),(void)(v),(void)(s),(c)?++cancels:++starts)
#define game_engine_running() engine
#define stubbs_mode_active() stubbs
#define config_boolean(key) (assert(!strcmp(key,"game.vehicle_hijack")),setting)
#define global_scenario_try_and_get() (&map)
#define global_scenario_get() (&map)
#define extraction_owns_map() extraction
static long game_time_get(void) { return now; }
#define MAXIMUM_VEHICLE_HIJACKS 2
#define MAXIMUM_THROWN_RIDERS 2
#define MAXIMUM_AWAITING_RELEASE 2
#define VEHICLE_HIJACK_THROWN_MINIMUM_TICKS 2
struct player_datum { long unit_index; int quit_out_of_game; long quit_out_of_game_time; };
struct player_action { int control_flags; struct { float i,j; } throttle; float primary_trigger; };
enum {_object_type_biped=1,_object_type_vehicle};
struct unit_datum {
 struct {long player_index;short parent_seat_index;} unit;
 struct {short type;long parent_object_index;} object;
 long definition_index;
};
struct biped_datum { struct { int flags; } biped; };
static struct player_datum test_player={10,0,NONE};
static struct unit_datum owner={{4,NONE},{_object_type_biped,NONE},0};
static struct unit_datum passenger={{5,0},{_object_type_biped,20},0};
static struct unit_datum vehicle={{NONE,NONE},{_object_type_vehicle,NONE},0};
static struct {struct {struct {int count;} seats;} unit;} def={{{2}}};
#define unit_definition_get(i) (&def)
#define player_get(i) (&test_player)
#define player_try_and_get(i) ((i)==4?&test_player:NULL)
#define object_try_and_get_and_verify_type(i,mask) vehicle_hijack_living_unit(i)
#define biped_try_and_get(i) ((struct biped_datum*)0)
static struct unit_datum *vehicle_hijack_living_unit(long i){
    return i==10?&owner:i==11?&passenger:i==20?&vehicle:NULL;
}
#define vehicle_hijack_unit_is_local(i) ((i)==local_unit)
#define vehicle_hijack_vehicle_kind(i) ((i)==30?_vehicle_hijack_kind_tank:_vehicle_hijack_kind_scout)
''' + src[src.index("struct vehicle_hijack_sequence\n"):src.index("/* ---------- prototypes")] +
    ''.join(function(n) for n in (
        "vehicle_hijack_enabled", "vehicle_hijack_seat_allowed", "vehicle_hijack_end",
        "vehicle_hijack_reset", "vehicle_hijack_ready", "vehicle_hijack_sequence_of_jacker",
        "vehicle_hijack_sequence_of_rider", "vehicle_hijack_unit_held", "vehicle_hijack_unit_carried",
        "vehicle_hijack_filter_action", "vehicle_hijack_seat_held", "vehicle_hijack_await_release",
        "vehicle_hijack_enemies_aboard_allowed","vehicle_hijack_involved","vehicle_hijack_cancel_remote")) + r'''
static int unit_enter_seat(long u,long v,short s) {
    if (ordinary) {
        assert(!vehicle_hijack_enemies_aboard_allowed(u,v,s));
        ordinary_calls++;
        return FALSE;
    }
    assert(vehicle_hijack_enemies_aboard_allowed(u,v,s) && u==10 && v==20 && s==0);
    assert(!vehicle_hijack_enemies_aboard_allowed(u+1,v,s));
    assert(!vehicle_hijack_enemies_aboard_allowed(u,v+1,s));
    assert(!vehicle_hijack_enemies_aboard_allowed(u,v,s+1));
    entries++; return TRUE;
}
static void network_objects_set_seat(long u,long v,short s) {
    assert(vehicle_hijack_enemies_aboard_allowed(u,v,s));
    replica_seats++;owner.object.parent_object_index=v;owner.unit.parent_seat_index=s;
}
#define vehicle_hijack_launch(q) ((q)->landed=1)
#define vehicle_hijack_vault_place(q,a) ((void)0)
#define vehicle_hijack_upright(v) valid
#define vehicle_hijack_ride(q,a) assert(0)
#define vehicle_hijack_strike(q) (strikes++, (q)->struck=1)
#define vehicle_hijack_throw(q) (throws++)
''' + ''.join(function(n) for n in ("vehicle_hijack_rider_seated", "vehicle_hijack_holds",
                                  "vehicle_hijack_enter", "vehicle_hijack_yank",
                                  "vehicle_hijack_begin", "vehicle_hijack_held", "vehicle_hijack_heard", "vehicle_hijack_apply_host_seat", "vehicle_hijack_tick")) + r'''
int main(void) {
    struct vehicle_hijack_seat_facts f = {1,1,1,_vehicle_hijack_kind_jeep,0,1,0,0,0};
    struct player_action a={0};
    struct vehicle_hijack_sequence *q;
    map.type=_scenario_type_solo;
    assert(!vehicle_hijack_enabled());
    setting=1; assert(vehicle_hijack_enabled());
    for (net=1;net<4;net++) assert(!vehicle_hijack_enabled());
    net=0; engine=1; assert(!vehicle_hijack_enabled());
    engine=0; stubbs=1; assert(!vehicle_hijack_enabled());
    stubbs=0; extraction=1; assert(!vehicle_hijack_enabled());
    extraction=0; map.type=0; assert(!vehicle_hijack_enabled());
    assert(vehicle_hijack_seat_allowed(&f));
    f.enemy=0; assert(!vehicle_hijack_seat_allowed(&f)); f.enemy=1;
    f.part=_vehicle_hijack_seat_passenger; assert(!vehicle_hijack_seat_allowed(&f));
    f.part=_vehicle_hijack_seat_gunner; assert(vehicle_hijack_seat_allowed(&f));
    f.kind=_vehicle_hijack_kind_scout; assert(!vehicle_hijack_seat_allowed(&f));
    f.part=0; f.speed=VEHICLE_HIJACK_MAXIMUM_SPEED; assert(vehicle_hijack_seat_allowed(&f));
    f.oncoming=1; assert(!vehicle_hijack_seat_allowed(&f));
    f.oncoming=0; f.kind=_vehicle_hijack_kind_flyer; f.ground_clearance=99;
    assert(!vehicle_hijack_seat_allowed(&f));
    f.speed=0; assert(vehicle_hijack_seat_allowed(&f));
    vehicle_hijack_reset(); valid=1;
    assert(vehicle_hijack_begin(10,11,20,0,TRUE));
    assert(vehicle_hijack_seat_held(20,11) && vehicle_hijack_unit_carried(10,20));
    assert(!vehicle_hijack_unit_carried(10,30));
    for(now=0;now<=VEHICLE_HIJACK_YANK_TICKS;now++) {
        vehicle_hijack_tick();
        assert(strikes==(now>=VEHICLE_HIJACK_STRIKE_TICKS));
        assert(entries==(now==VEHICLE_HIJACK_YANK_TICKS) && throws==entries);
    }
    assert(!vehicle_hijack_enemies_aboard_allowed(10,20,0) && !vehicle_hijack_unit_held(10));
    a.control_flags=(1<<_unit_control_action_bit)|(1<<_unit_control_swap_weapons_bit);
    vehicle_hijack_filter_action(4,&a); assert(!a.control_flags);
    a.control_flags=1<<_unit_control_swap_weapons_bit;
    vehicle_hijack_filter_action(4,&a); vehicle_hijack_tick();
    assert(!a.control_flags && vehicle_hijack_globals.active);
    vehicle_hijack_filter_action(4,&a); vehicle_hijack_tick();
    assert(!vehicle_hijack_globals.active);
    valid=0; assert(vehicle_hijack_begin(10,11,20,0,TRUE)); vehicle_hijack_tick();
    assert(!vehicle_hijack_globals.active && entries==1);
    q=vehicle_hijack_begin(10,11,30,0,TRUE); assert(q && q->boarding);
    now+=VEHICLE_HIJACK_VAULT_TICKS+1;
    vehicle_hijack_filter_action(4,&a);
    a.control_flags=(1<<_unit_control_use_equipment_bit)|(1<<UNIT_CONTROL_PORT_ACTION_ONLY_BIT);
    vehicle_hijack_filter_action(4,&a); assert(!q->beat_asked);
    a.control_flags=(1<<_unit_control_use_equipment_bit)|(1<<_unit_control_jump_bit);
    vehicle_hijack_filter_action(4,&a); assert(q->beat_asked && q->jumped);
    vehicle_hijack_reset(); assert(!vehicle_hijack_unit_held(10));
    map.type=_scenario_type_solo;valid=1;net=_game_connection_network_client;
    vehicle_hijack_heard(10,11,20,0,FALSE);assert(!vehicle_hijack_globals.active);
    assert(!vehicle_hijack_held(4,20,0));
    negotiated=1;setting=0;assert(vehicle_hijack_enabled());
    assert(vehicle_hijack_held(4,20,0));
    assert(!starts && !vehicle_hijack_globals.active);
    vehicle_hijack_heard(10,11,20,1,FALSE);assert(!vehicle_hijack_globals.active);
    vehicle_hijack_heard(10,11,20,0,FALSE);
    q=vehicle_hijack_sequence_of_jacker(10);assert(q&&!q->authority&&!q->landed);
    now++;vehicle_hijack_heard(10,11,20,0,FALSE);assert(q->start_time==now-1);
    vehicle_hijack_heard(10,11,20,1,TRUE);assert(vehicle_hijack_unit_held(10));
    vehicle_hijack_heard(10,11,20,0,TRUE);assert(!vehicle_hijack_unit_held(10));
    /* Early rider departure is not an authority grant. Continue the
       replica arc until either the seat arrives or its normal deadline. */
    local_unit=10;
    for(int attached=0;attached<=1;attached++){
        vehicle_hijack_reset();
        owner.object.parent_object_index=NONE;passenger.object.parent_object_index=20;
        vehicle_hijack_heard(10,11,20,0,FALSE);
        passenger.object.parent_object_index=NONE;
        now+=VEHICLE_HIJACK_YANK_TICKS-1;vehicle_hijack_tick();
        assert(vehicle_hijack_unit_held(10) && !replica_seats);
        if(attached){owner.object.parent_object_index=20;owner.unit.parent_seat_index=0;}
        else now++;
        vehicle_hijack_tick();
        assert(!vehicle_hijack_unit_held(10)&&!replica_seats&&throws==1);
        a.control_flags=1<<_unit_control_swap_weapons_bit;
        vehicle_hijack_filter_action(4,&a);assert(!a.control_flags);
    }
    /* An unexpected departure still cancels on the authoritative host. */
    vehicle_hijack_reset();net=_game_connection_network_server;owner.object.parent_object_index=NONE;
    assert(vehicle_hijack_begin(10,11,20,0,TRUE));
    vehicle_hijack_tick();assert(cancels==1&&!vehicle_hijack_unit_held(10));
    cancels=0;net=_game_connection_network_client;passenger.object.parent_object_index=20;
    for(local_unit=9;local_unit<=11;local_unit++){
        vehicle_hijack_reset();owner.object.parent_object_index=NONE;
        vehicle_hijack_heard(10,11,20,0,FALSE);
        q=vehicle_hijack_sequence_of_jacker(10);assert(q&&q->landed==(local_unit==10));
        now+=VEHICLE_HIJACK_YANK_TICKS;vehicle_hijack_tick();
        assert(throws==1+(local_unit==11)&&replica_seats==(local_unit>=10)&&entries==1);
        assert(!vehicle_hijack_enemies_aboard_allowed(10,20,0));
    }
    vehicle_hijack_apply_host_seat(10,20,0);
    assert(entries==2&&!vehicle_hijack_enemies_aboard_allowed(10,20,0));
    /* A late guest can receive the completed seat without any FHJ1 offer. */
    vehicle_hijack_reset(); negotiated=0;
    assert(!vehicle_hijack_enabled() && !vehicle_hijack_held(4,20,0));
    vehicle_hijack_apply_host_seat(10,20,0);
    assert(entries==3&&!vehicle_hijack_enemies_aboard_allowed(10,20,0));
    ordinary=1;
    engine=1;vehicle_hijack_apply_host_seat(10,20,0);engine=0;
    extraction=1;vehicle_hijack_apply_host_seat(10,20,0);extraction=0;
    stubbs=1;vehicle_hijack_apply_host_seat(10,20,0);stubbs=0;
    map.type=-1;vehicle_hijack_apply_host_seat(10,20,0);map.type=_scenario_type_solo;
    net=_game_connection_network_server;vehicle_hijack_apply_host_seat(10,20,0);
    net=_game_connection_local;vehicle_hijack_apply_host_seat(10,20,0);
    assert(ordinary_calls==6&&entries==3);
    ordinary=0;negotiated=1;
    net=_game_connection_network_server;vehicle_hijack_reset();
    owner.object.parent_object_index=NONE;
    offered=1;assert(!vehicle_hijack_held(4,20,0));
    offered=0;occupant=NONE;assert(!vehicle_hijack_held(4,20,0));
    assert(!starts && !vehicle_hijack_globals.active);
    occupant=11;assert(vehicle_hijack_held(4,20,0));
    assert(starts==1 && vehicle_hijack_sequence_of_jacker(10)->authority);
    vehicle_hijack_globals.awaiting_release[0]=99;
    negotiated=0;vehicle_hijack_tick();assert(cancels==1&&!vehicle_hijack_unit_held(10));
    assert(vehicle_hijack_globals.awaiting_release[0]==NONE&&!vehicle_hijack_globals.active);
    /* Co-op retains departed players for scoring and checkpoint recovery. */
    negotiated=1;assert(vehicle_hijack_held(4,20,0));
    vehicle_hijack_globals.awaiting_release[0]=4;
    test_player.quit_out_of_game_time=now+30;
    now+=VEHICLE_HIJACK_YANK_TICKS;vehicle_hijack_tick();
    assert(cancels==2&&!vehicle_hijack_globals.active&&entries==3);
    assert(vehicle_hijack_globals.awaiting_release[0]==NONE&&!vehicle_hijack_held(4,20,0));
    test_player.quit_out_of_game_time=NONE;
    assert(vehicle_hijack_held(4,20,0));
    vehicle_hijack_globals.awaiting_release[0]=4;
    test_player.quit_out_of_game=1;
    now+=VEHICLE_HIJACK_YANK_TICKS;vehicle_hijack_tick();
    assert(cancels==3&&!vehicle_hijack_globals.active&&entries==3);
    assert(vehicle_hijack_globals.awaiting_release[0]==NONE&&!vehicle_hijack_held(4,20,0));
    return 0;
}
''')


def test_hijack_stream(tmp_path):
    from harness import function, read, structure
    src = read("port/linux/game/network_distributed.c")
    run_c(tmp_path, r"""
#include <assert.h>
#include <string.h>
typedef int boolean;
typedef unsigned char byte;
typedef unsigned short word;
#define NONE (-1)
#define csmemcmp memcmp
struct distributed_message_header { unsigned char data[12]; };
""" + structure(src, "distributed_hijack") + "\n" + function(src, "distributed_hijack_valid") + r"""
int main(void) {
    struct distributed_hijack d={{'F','H','J','1'},0,0,0,10,11,20};
    word n=sizeof(struct distributed_message_header)+sizeof(d);
    assert(distributed_hijack_valid(NONE,1,1,n,&d));
    assert(!distributed_hijack_valid(1,1,1,n,&d));
    assert(!distributed_hijack_valid(NONE,0,1,n,&d));
    assert(!distributed_hijack_valid(NONE,1,2,n,&d));
    assert(!distributed_hijack_valid(NONE,1,1,n-1,&d));
    assert(!distributed_hijack_valid(NONE,1,1,n+1,&d));
    d.cancel=1;assert(distributed_hijack_valid(NONE,1,1,n,&d));
#define BAD(field,value) do {struct distributed_hijack bad=d;bad.field=value;assert(!distributed_hijack_valid(NONE,1,1,n,&bad));} while(0)
    BAD(seat,NONE);BAD(tag[3],'2');BAD(reserved,1);BAD(cancel,2);
    BAD(jacker,11);BAD(rider,20);BAD(vehicle,10);
    BAD(jacker,NONE);BAD(rider,NONE);BAD(vehicle,NONE);
    return 0;
}
""")


def test_emp_profile():
    name, lines = next((k, v) for k, v in port_settings.settings_files().items()
                       if k.endswith(".gameplay_settings.xml"))
    screen = ElementTree.fromstring("\n".join(lines))
    spinner, = screen.findall(".//widget[@setting='game.vehicle_emp']")
    assert spinner.get("values") == "true|false"
    definitions = {widget.get("name"): widget for widget in screen.findall("widget")}
    rows = [row for row in screen.findall(".//child") if "/op_" in row.get("widget", "") and row.get("y")]
    assert any(row.get("widget").endswith("/op_vehicle_emp") for row in rows)
    assert max(int(row.get("y")) + int(definitions[row.get("widget")].get("height")) for row in rows) <= 350
    assert '"game.vehicle_emp", _config_boolean, "false"' in (GAME.parent / "src/port_config.c").read_text()


def test_emp_drive_power(tmp_path):
    from harness import function, read, structure
    src = read("source/units/vehicles.c")
    actual = structure(src, "vehicle_emp_state") + "\n"
    actual += "static struct vehicle_emp_state vehicle_emp[MAXIMUM_OBJECTS_PER_MAP];\n"
    actual += "\n".join(function(src, name) for name in ("vehicle_emp_reset", "vehicle_emp_hit", "vehicle_emp_apply"))
    run_c(tmp_path, r"""
#include <assert.h>
#include <stddef.h>
#include <string.h>
typedef int boolean;
enum {NONE=-1,FALSE=0,TRUE=1,_game_connection_local=0,_scenario_type_solo=1,
      _object_type_vehicle=2,_object_type_biped=3,_unit_control_crouch_modifier_bit=0,
      _unit_control_jump_bit=1,TICKS_PER_SECOND=30,MAXIMUM_OBJECTS_PER_MAP=8};
#define FLAG(i) (1UL<<(i))
#define csmemset memset
#define DATUM_INDEX_TO_ABSOLUTE_INDEX(i) ((i)&65535)
static int online,competitive,stubbs,extraction,enabled;
static unsigned long tick;
static struct {int type;} scenario={_scenario_type_solo};
static struct object_datum {struct {int type;} object;} target;
static struct unit_datum {struct {int throttle;unsigned long control_flags;float seat_power[2];} unit;} vehicle;
static long root=0x10002;
static const int zero=0;
#define global_zero_vector3d (&zero)
#define game_connection() online
#define game_engine_running() competitive
#define stubbs_mode_active() stubbs
#define extraction_owns_map() extraction
#define config_boolean(k) (assert(!strcmp(k,"game.vehicle_emp")),enabled)
#define global_scenario_try_and_get() (&scenario)
#define global_scenario_get() (&scenario)
#define object_try_and_get(i) ((i)==NONE?NULL:&target)
/* A macro returning root would read vehicle_emp_hit's uninitialized local
   of the same name instead of this fixture's simulated parent. */
static long object_get_ultimate_parent(long index) { (void)index; return root; }
#define vehicle_datum_try_and_get(i) ((i)==0x10002?&vehicle:NULL)
#define game_time_get() tick
""" + actual + r"""
static void check(long handle, int stalled) {
    vehicle.unit.throttle=1; vehicle.unit.control_flags=7;
    vehicle.unit.seat_power[0]=vehicle.unit.seat_power[1]=1.f;
    vehicle_emp_apply(handle,&vehicle);
    assert(vehicle.unit.throttle==!stalled && vehicle.unit.seat_power[0]==!stalled);
    assert(vehicle.unit.seat_power[1]==1.f && vehicle.unit.control_flags==(stalled?4:7));
}
int main(void) {
    target.object.type=_object_type_vehicle;
    vehicle_emp_hit(root);check(root,0);
    enabled=1;
#define EXCLUDE(flag) do {flag=1;vehicle_emp_hit(root);check(root,0);flag=0;} while(0)
    EXCLUDE(online);EXCLUDE(competitive);EXCLUDE(stubbs);EXCLUDE(extraction);
    scenario.type=0;vehicle_emp_hit(root);check(root,0);scenario.type=_scenario_type_solo;
    vehicle_emp_hit(root);check(root,1);
    tick=119;check(root,1);
    target.object.type=_object_type_biped;vehicle_emp_hit(1);
    tick=120;check(root,1);tick=238;check(root,1);tick=239;check(root,0);
    root=1;vehicle_emp_hit(1);root=0x10002;check(root,0);
    target.object.type=5;vehicle_emp_hit(1);check(root,0);
    target.object.type=_object_type_vehicle;
    vehicle_emp_hit(root);check(root+65536,0);
    vehicle_emp_hit(root);vehicle_emp_reset();check(root,0);
    vehicle_emp_hit(root);enabled=0;check(root,0);enabled=1;check(root,0);
    tick=0xfffffff0UL;vehicle_emp_hit(root);tick=3;check(root,1);
    return 0;
}
""")
