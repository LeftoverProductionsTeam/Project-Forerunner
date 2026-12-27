"""Local campaign boarding. Exercise the real tick and control paths with synthetic seats."""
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
enum { _game_connection_local, _scenario_type_solo, _unit_control_jump_bit,
    _unit_control_use_equipment_bit, _unit_control_weapon_primary_trigger_bit,
    _unit_control_crouch_modifier_bit, _unit_control_action_bit, _unit_control_swap_weapons_bit,
    UNIT_CONTROL_PORT_ACTION_ONLY_BIT, _biped_airborne_bit };
static struct { int type; } map;
static int net, engine, stubbs, setting, extraction, now, strikes, throws, entries, valid;
#define game_connection() net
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
struct player_datum { long unit_index; };
struct player_action { int control_flags; struct { float i,j; } throttle; float primary_trigger; };
struct unit_datum { struct { long player_index; } unit; };
struct biped_datum { struct { int flags; } biped; };
static struct player_datum test_player={10};
static struct unit_datum owner={{4}};
#define player_get(i) (&test_player)
#define biped_try_and_get(i) ((struct biped_datum*)0)
#define vehicle_hijack_living_unit(i) (&owner)
#define vehicle_hijack_vehicle_kind(i) ((i)==30?_vehicle_hijack_kind_tank:_vehicle_hijack_kind_scout)
''' + src[src.index("struct vehicle_hijack_sequence\n"):src.index("/* ---------- prototypes")] +
    ''.join(function(n) for n in (
        "vehicle_hijack_enabled", "vehicle_hijack_seat_allowed", "vehicle_hijack_end",
        "vehicle_hijack_reset", "vehicle_hijack_ready", "vehicle_hijack_sequence_of_jacker",
        "vehicle_hijack_sequence_of_rider", "vehicle_hijack_unit_held", "vehicle_hijack_unit_carried",
        "vehicle_hijack_filter_action", "vehicle_hijack_seat_held", "vehicle_hijack_await_release",
        "vehicle_hijack_enemies_aboard_allowed")) + r'''
static int unit_enter_seat(long u,long v,short s) {
    assert(vehicle_hijack_enemies_aboard_allowed(u,v,s) && u==10 && v==20 && s==0);
    assert(!vehicle_hijack_enemies_aboard_allowed(u+1,v,s));
    assert(!vehicle_hijack_enemies_aboard_allowed(u,v+1,s));
    assert(!vehicle_hijack_enemies_aboard_allowed(u,v,s+1));
    entries++; return TRUE;
}
#define vehicle_hijack_launch(q) ((q)->landed=1)
#define vehicle_hijack_vault_place(q,a) ((void)0)
#define vehicle_hijack_holds(q,r) valid
#define vehicle_hijack_ride(q,a) assert(0)
#define vehicle_hijack_strike(q) (strikes++, (q)->struck=1)
#define vehicle_hijack_throw(q) (throws++)
''' + ''.join(function(n) for n in ("vehicle_hijack_enter", "vehicle_hijack_yank",
                                  "vehicle_hijack_begin", "vehicle_hijack_tick")) + r'''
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
    assert(vehicle_hijack_begin(10,11,20,0));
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
    vehicle_hijack_filter_action(4,&a); vehicle_hijack_tick();
    assert(!vehicle_hijack_globals.active);
    valid=0; assert(vehicle_hijack_begin(10,11,20,0)); vehicle_hijack_tick();
    assert(!vehicle_hijack_globals.active && entries==1);
    q=vehicle_hijack_begin(10,11,30,0); assert(q && q->boarding);
    now+=VEHICLE_HIJACK_VAULT_TICKS+1;
    vehicle_hijack_filter_action(4,&a);
    a.control_flags=(1<<_unit_control_use_equipment_bit)|(1<<UNIT_CONTROL_PORT_ACTION_ONLY_BIT);
    vehicle_hijack_filter_action(4,&a); assert(!q->beat_asked);
    a.control_flags=(1<<_unit_control_use_equipment_bit)|(1<<_unit_control_jump_bit);
    vehicle_hijack_filter_action(4,&a); assert(q->beat_asked && q->jumped);
    vehicle_hijack_reset(); assert(!vehicle_hijack_unit_held(10));
    return 0;
}
''')
