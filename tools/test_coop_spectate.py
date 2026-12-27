"""Network co-op spectating (port/linux/game/coop_spectate.c): a dead player
sees their own body for the first 3 seconds of each death, as the retail
dead camera shows it, before watching a teammate. The timing helper is
compiled from the source with the build machine's C compiler."""
import os
import re
import shutil
import subprocess
import tempfile
from pathlib import Path

import pytest
from test_hud_button_style import run_c

ROOT = Path(__file__).resolve().parent.parent
SPECTATE_C = ROOT / "port/linux/game/coop_spectate.c"


def _block(text, start_marker):
    start = text.index(start_marker)
    end = text.index("\n}", start) + 3
    return text[start:end]


PRELUDE = """
#include <assert.h>
#include <stdio.h>
typedef int boolean;
#define TRUE 1
#define FALSE 0
#define NONE (-1)
#define TICKS_PER_SECOND 30
"""

MAIN = r"""
int main(void)
{
	struct coop_spectate_death death = { NONE, NONE };
	long tick;

	/* no body yet (still joining): spectate at once */
	assert(!showing_own_body(&death, NONE, 0));
	/* a death at tick 100: the body for 90 ticks, then a teammate */
	for (tick = 100; tick < 190; tick++)
		assert(showing_own_body(&death, 5, tick));
	assert(!showing_own_body(&death, 5, 190));
	assert(!showing_own_body(&death, 5, 5000));
	/* the next death has a new body: the body again */
	assert(showing_own_body(&death, 9, 6000));
	assert(showing_own_body(&death, 9, 6089));
	assert(!showing_own_body(&death, 9, 6090));
	/* a new game's clock (behind the start) is a new death */
	assert(showing_own_body(&death, 9, 10));
	assert(!showing_own_body(&death, 9, 100));
	puts("PASS");
	return 0;
}
"""


def _unit():
    text = SPECTATE_C.read_text()
    ticks = re.search(r"#define SPECTATE_DEATH_TICKS .*", text).group(0)
    return "\n".join([
        PRELUDE,
        ticks,
        _block(text, "struct coop_spectate_death\n{"),
        _block(text, "static boolean showing_own_body("),
        MAIN,
    ])


def test_own_body_first():
    cc = shutil.which(os.environ.get("CC", "cc")) or shutil.which("clang") or shutil.which("gcc")
    if not cc:
        pytest.skip("no C compiler")
    with tempfile.TemporaryDirectory(prefix="halo-coop-spectate-") as temp:
        source = Path(temp) / "spectate.c"
        exe = Path(temp) / "spectate"
        source.write_text(_unit())
        subprocess.run([cc, "-std=c11", "-Wall", "-Werror", str(source), "-o", str(exe)], check=True)
        result = subprocess.run([str(exe)], check=True, capture_output=True, text=True)
        assert "PASS" in result.stdout


def _spectator_unit(fault=None):
    text = SPECTATE_C.read_text()
    names = ('static long spectate_player_unit(', 'static long next_living_player(',
             'static boolean next_pressed(', 'static boolean showing_own_body(',
             'void coop_spectate_reset(', 'long coop_spectate_unit(', 'boolean coop_spectate_eyes(', 'boolean coop_spectate_nothing_to_watch(',
             'void coop_spectate_draw(')
    code = _block((ROOT / 'source/game/game_allegiance.c').read_text(),
                  'boolean game_solo_teams_are_friendly(') + '\n'
    code += '\n'.join(_block(text, name) for name in names)
    if fault == 'wrap':
        code = code.replace('return first;', 'return first == after ? NONE : first;')
    elif fault == 'departure':
        code = code.replace('player->quit_out_of_game || ', '')
    elif fault == 'ownership':
        code = code.replace('unit->unit.player_index == player_index &&', 'TRUE &&')
    elif fault == 'faction':
        code = code.replace('game_solo_teams_are_friendly(viewer->team_index, unit->object.owner_team_index) &&', 'TRUE &&')
    elif fault == 'host-fallback':
        code = code.replace('if (!game_solo_teams_are_friendly(player->team_index, team))', 'if (FALSE)')
    elif fault == 'mutual':
        code = code.replace(' && !game_team_is_enemy((short)second, (short)first)', '')
    elif fault == 'team-wrap':
        code = code.replace('game_solo_teams_are_friendly(long first, long second)', 'game_solo_teams_are_friendly(short first, short second)')
    return PRELUDE + r'''
#include <string.h>
#include <wchar.h>
#include <stdarg.h>
#define MAXIMUM_LOCAL_PLAYERS 4
#define MAXIMUM_GAMEPADS 4
#define FIRST_GAMEPAD_ANALOG_BUTTON 0
#define _gamepad_analog_button_a 0
#define _object_mask_biped 1
#define _object_dead_bit 2
#define TEST_FLAG(value,bit) ((value)&(1UL<<(bit)))
#define NUMBEROF(value) (sizeof(value)/sizeof((value)[0]))
#define SPECTATE_DEATH_TICKS (3*TICKS_PER_SECOND)
#define NUMBER_OF_SOLO_CAMPAIGN_TEAMS 10
struct player_datum {long unit_index,dead_unit_index,team_index;boolean quit_out_of_game;
 struct {short controller_index;} network_player_data;wchar_t name[12];struct {short deaths;} statistics;};
struct unit_datum {struct {long damage_flags,parent_object_index;short owner_team_index;} object;struct {long player_index;} unit;};
struct data_iterator {short next;long datum_index;};
struct gamepad_state {unsigned char buttons[16];};
struct coop_spectate_death {long dead_unit_index,dead_since;};
static struct player_datum players[3];static struct unit_datum units[3];
static long handles[3]={0x10000,0x10001,0x10002},bodies[3]={0x10010,0x10011,0x10012};
static long locals[4]={0x10000,NONE,NONE,NONE},tick=100;
static long coop_spectate_watched[4]={NONE,NONE,NONE,NONE};
static struct coop_spectate_death coop_spectate_deaths[4];
static void *player_data;static struct gamepad_state pad[4];static unsigned char jump[4];
static int draws,joining,waiting,recovering,labels;static wchar_t named[12];
static boolean betrayed;
static boolean game_team_is_enemy(short viewer,short target) {
 assert(viewer>=0&&viewer<10&&target>=0&&target<10);
 return (viewer==3)!=(target==3) || (betrayed&&viewer==2&&target==1);
}
static struct player_datum *player_try_and_get(long h) {int i;for(i=0;i<3;i++)if(handles[i]==h)return &players[i];return NULL;}
static struct player_datum *player_get(long h) {struct player_datum *p=player_try_and_get(h);assert(p);return p;}
static long local_player_get_player_index(short local) {assert(local>=0&&local<4);return locals[local];}
static void *object_try_and_get_and_verify_type(long h,long mask) {int i;assert(mask==_object_mask_biped);for(i=0;i<3;i++)if(bodies[i]==h)return &units[i];return NULL;}
static void data_iterator_new(struct data_iterator *it,void *data) {(void)data;it->next=0;}
static void *data_iterator_next(struct data_iterator *it) {if(it->next>=3)return NULL;it->datum_index=handles[it->next];return &players[it->next++];}
static struct gamepad_state const *input_get_gamepad_state(short controller) {return &pad[controller];}
static unsigned char input_abstraction_port_accept(short controller) {return jump[controller];}
static long game_time_get(void) {return tick;}
#define unit_get(i) ((struct unit_datum *)object_try_and_get_and_verify_type(i,_object_mask_biped))
#define csstrcmp strcmp
static int in_coop=1;
static boolean coop_spectating(void){return in_coop;}
static char const *view="xbox";
static char const *config_string(char const *key){assert(!strcmp(key,"display.death_camera"));return view;}
static boolean players_coop_waiting_to_start(long player) {(void)player;return FALSE;}
static void draw_bottom_text(wchar_t const *text) {
 draws++;if(!wcscmp(text,L"JOINING THE GAME"))joining++;
 if(!wcscmp(text,L"WAITING FOR A TEAMMATE"))waiting++;
 if(!wcscmp(text,L"WAITING FOR TEAM RECOVERY"))recovering++;
}
static int usnprintf(wchar_t *out,size_t count,wchar_t const *format,...) {
 va_list args;wchar_t const *name;va_start(args,format);name=va_arg(args,wchar_t const *);
 wcsncpy(named,name,11);named[11]=0;va_end(args);labels++;wcsncpy(out,L"SPECTATING",count);return 0;
}
''' + code + r'''
int main(void) {
 int i;
 for(i=0;i<3;i++) {
  players[i].unit_index=bodies[i];players[i].dead_unit_index=NONE;units[i].unit.player_index=handles[i];
  players[i].team_index=1;units[i].object.owner_team_index=1;
  players[i].network_player_data.controller_index=(short)i;players[i].name[0]=(wchar_t)('A'+i);
 }
 players[0].unit_index=NONE;players[2].unit_index=NONE;
 /* The sole survivor remains selected, including each new next press. */
 assert(coop_spectate_unit(0)==bodies[1]);
 units[1].object.parent_object_index=NONE;
 assert(!coop_spectate_eyes(0,bodies[1]));
 view="coop_eyes";assert(coop_spectate_eyes(0,bodies[1]));
 assert(!coop_spectate_eyes(1,bodies[1])&&!coop_spectate_eyes(0,bodies[2]));
 in_coop=0;assert(!coop_spectate_eyes(0,bodies[1]));in_coop=1;
 units[1].object.parent_object_index=23;assert(!coop_spectate_eyes(0,bodies[1]));
 units[1].object.parent_object_index=NONE;
 units[1].object.owner_team_index=3;assert(!coop_spectate_eyes(0,bodies[1]));
 units[1].object.owner_team_index=1;
 players[0].dead_unit_index=bodies[1];assert(!coop_spectate_eyes(0,bodies[1]));
 players[0].dead_unit_index=NONE;
 pad[0].buttons[0]=1;assert(coop_spectate_unit(0)==bodies[1]);
 assert(coop_spectate_unit(0)==bodies[1]);pad[0].buttons[0]=0;coop_spectate_unit(0);
 /* The next key is edge-triggered and wraps through two survivors. */
 players[2].unit_index=bodies[2];jump[0]=1;assert(coop_spectate_unit(0)==bodies[2]);
 assert(coop_spectate_unit(0)==bodies[2]);jump[0]=0;coop_spectate_unit(0);
 jump[0]=1;assert(coop_spectate_unit(0)==bodies[1]);jump[0]=0;coop_spectate_unit(0);
 /* Departure, a stale body, death and changed ownership retarget immediately. */
 players[1].quit_out_of_game=TRUE;assert(coop_spectate_unit(0)==bodies[2]);
 players[2].unit_index+=0x10000;assert(coop_spectate_unit(0)==NONE);
 assert(coop_spectate_nothing_to_watch(0));coop_spectate_draw(0);assert(joining==1&&!labels);
 players[2].unit_index=bodies[2];units[2].object.damage_flags=1UL<<_object_dead_bit;
 assert(coop_spectate_unit(0)==NONE);units[2].object.damage_flags=0;
 units[2].unit.player_index=handles[1];assert(coop_spectate_unit(0)==NONE);
 units[2].unit.player_index=handles[2];assert(coop_spectate_unit(0)==bodies[2]);
 coop_spectate_draw(0);assert(labels==1&&!wcscmp(named,L"C"));
 /* The draw may run after departure but before the next camera selection. */
 players[2].quit_out_of_game=TRUE;coop_spectate_draw(0);assert(labels==1&&joining==2);
 /* Exhausted survivors wait for recovery, not an initial network join. */
 players[0].statistics.deaths=1;coop_spectate_draw(0);
 assert(recovering==1&&joining==2&&labels==1);
 players[0].statistics.deaths=0;
 players[2].quit_out_of_game=FALSE;handles[2]+=0x10000;units[2].unit.player_index=handles[2];
 assert(coop_spectate_unit(0)==bodies[2]);
 /* The native own-body delay is retained for each death; respawn restores play. */
 players[0].dead_unit_index=bodies[0];assert(coop_spectate_unit(0)==NONE);tick+=89;
 assert(coop_spectate_unit(0)==NONE);tick++;assert(coop_spectate_unit(0)==bodies[2]);
 players[0].unit_index=bodies[0];assert(coop_spectate_unit(0)==NONE);
 i=draws;coop_spectate_draw(0);assert(draws==i);
 /* OpenCE 2d3751469d. A checkpoint restores the same unit, retaining
    the host's later clock. Each local viewer needs a fresh body delay. */
 for(i=1;i<MAXIMUM_LOCAL_PLAYERS;i++){
  coop_spectate_watched[i]=handles[2];
  coop_spectate_deaths[i]=coop_spectate_deaths[0];
 }
 coop_spectate_reset();
 for(i=0;i<MAXIMUM_LOCAL_PLAYERS;i++){
  assert(coop_spectate_watched[i]==NONE && coop_spectate_deaths[i].dead_unit_index==NONE);
 }
 players[0].unit_index=NONE;tick++;
 assert(coop_spectate_unit(0)==NONE);tick+=89;
 assert(coop_spectate_unit(0)==NONE);tick++;assert(coop_spectate_unit(0)==bodies[2]);
 /* Opposing factions never enter the view or HUD, including live changes. */
 players[0].unit_index=NONE;players[0].dead_unit_index=NONE;
 players[1].quit_out_of_game=FALSE;units[1].object.owner_team_index=3;players[1].team_index=3;
 coop_spectate_watched[0]=handles[1];assert(coop_spectate_unit(0)==bodies[2]);
 jump[0]=1;assert(coop_spectate_unit(0)==bodies[2]);jump[0]=0;coop_spectate_unit(0);
 units[2].object.owner_team_index=3;players[2].team_index=3;
 i=labels;coop_spectate_draw(0);assert(labels==i&&waiting==1);
 assert(coop_spectate_unit(0)==NONE&&!coop_spectate_nothing_to_watch(0));
 /* A dead enemy still must not expose the host's fallback camera. */
 players[1].unit_index=NONE;players[2].unit_index=NONE;
 assert(!coop_spectate_nothing_to_watch(0));
 /* The body's native team wins while player metadata catches up. */
 players[1].team_index=1;players[2].quit_out_of_game=TRUE;players[1].unit_index=bodies[1];
 assert(!coop_spectate_nothing_to_watch(0));
 /* The viewer changing allegiance retargets; asymmetric hostility refuses. */
 players[0].team_index=3;assert(coop_spectate_unit(0)==bodies[1]);
 players[0].team_index=1;players[1].team_index=2;units[1].object.owner_team_index=2;
 betrayed=TRUE;assert(coop_spectate_unit(0)==NONE&&!coop_spectate_nothing_to_watch(0));betrayed=FALSE;
 assert(coop_spectate_unit(0)==bodies[1]);
 /* Unknown/native teams are refused before narrowing long player metadata. */
 players[0].team_index=0x10001;assert(coop_spectate_unit(0)==NONE&&!coop_spectate_nothing_to_watch(0));
 players[0].team_index=1;units[1].object.owner_team_index=-1;
 assert(coop_spectate_unit(0)==NONE&&!coop_spectate_nothing_to_watch(0));
 units[1].object.owner_team_index=10;
 assert(coop_spectate_unit(0)==NONE&&!coop_spectate_nothing_to_watch(0));
 units[1].object.owner_team_index=1;players[1].team_index=1;
 assert(coop_spectate_unit(0)==bodies[1]);
 players[0].unit_index=bodies[0];i=draws;
 /* Missing/recycled local handles and invalid split-screen slots are safe. */
 locals[0]+=0x10000;assert(coop_spectate_unit(0)==NONE&&!coop_spectate_nothing_to_watch(0));
 coop_spectate_draw(0);assert(draws==i);
 assert(coop_spectate_unit(-1)==NONE&&coop_spectate_unit(4)==NONE);
 assert(!coop_spectate_nothing_to_watch(-1)&&!coop_spectate_nothing_to_watch(4));
 coop_spectate_draw(-1);coop_spectate_draw(4);assert(draws==i);
 puts("PASS: connected native spectator selection, ownership, input, body delay and HUD");return 0;
}
'''


def test_camera_detachment(tmp_path):
    """Sample between removal of a seat, its parent and the next control tick."""
    units = (ROOT / "source/units/units.c").read_text()
    director = (ROOT / "source/camera/director.c").read_text()
    control = (ROOT / "source/game/player_control.c").read_text()
    run_c(tmp_path, PRELUDE + r'''
typedef int director_perspective;
typedef struct { float x; } real_point3d;
struct object_marker { struct { real_point3d position; } matrix; };
struct camera { char marker_name[8]; };
struct unit_seat { char marker_name[8]; struct camera camera; int flags; };
struct unit_definition {
    struct { struct { int count; } seats; struct camera camera; } unit;
};
struct unit_datum {
    long definition_index;
    struct { int parent_object_index, type, damage_flags; real_point3d position; } object;
    struct { int gunner_object_index, parent_seat_index; struct { int state; } animation; } unit;
};
#define object_datum unit_datum
struct player_control { long unit_index; };
struct player_control_unit_camera_info {
    long unit_index, seat_index; struct camera *camera; real_point3d position;
};
static struct unit_datum rider, vehicle;
static struct unit_definition def;
static struct unit_seat seat;
static struct player_control ctl;
static struct unit_datum *unit_try_and_get(long i) {
    return i == 1 ? &rider : i == 2 ? &vehicle : NULL;
}
#define unit_get(i) (assert(unit_try_and_get(i)),unit_try_and_get(i))
#define object_try_and_get unit_try_and_get
#define vehicle_try_and_get(i) ((i)==2 ? unit_try_and_get(i) : NULL)
#define unit_definition_get(i) (&def)
#define TAG_BLOCK_GET_ELEMENT(b,i,t) (assert((i)==0 && (b)->count==1),&seat)
#define TEST_FLAG(mask,bit) ((mask)&(1<<(bit)))
enum { _object_type_biped, _object_type_vehicle, _object_mask_unit=3,
       _unit_state_entering_seat, _unit_state_exiting_seat, _director_perspective_third_person };
enum { _unit_seat_third_person_on_enter_bit, _unit_seat_third_person_camera_bit, _object_dead_bit };
#define match_assert(f,l,c) assert(c)
#define mcc_camera_weapon_following(i) (assert(unit_try_and_get(i)),0)
#define stubbs_mode_active() 0
#define stubbs_player_camera_following(i,p) 0
#define player_control_get(i) (&ctl)
#define mcc_seat_camera(i) ((void)0)
#define biped_get_sight_position(i,a,b,c,d,p) ((p)->x=5)
#define object_get_marker_by_name(i,name,m,n) ((m)->matrix.position.x=(*(name)=='h'?6:7))
''' + _block(units, "struct unit_seat *unit_camera_seat(")
        + _block(units, "void unit_get_camera_position(")
        + _block(director, "short director_desired_perspective(")
        + _block(control, "void player_control_get_unit_camera_info(") + r'''
int main(void) {
    struct player_control_unit_camera_info info;
    director_perspective p;
    real_point3d pos;
    ctl.unit_index = 99;
    player_control_get_unit_camera_info(0, &info);
    assert(!info.camera && info.unit_index==NONE && info.seat_index==NONE);
    assert(!director_desired_perspective(99,&p) && p==0 && ctl.unit_index==99);
    ctl.unit_index = 1;
    rider.object.position.x=8;
    rider.object.parent_object_index=2;
    vehicle.object.parent_object_index=NONE;
    vehicle.object.type=_object_type_vehicle;
    vehicle.object.position.x=9;
    vehicle.unit.gunner_object_index=1;
    def.unit.seats.count=1;
    seat.flags=3;
    seat.camera.marker_name[0]='s';
    rider.unit.animation.state=_unit_state_exiting_seat;
    assert(director_desired_perspective(1,&p) && p==3);
    player_control_get_unit_camera_info(0,&info);
    assert(info.camera==&seat.camera && info.unit_index==2 && info.position.x==7);
    unit_get_camera_position(2,&pos);
    assert(pos.x==7);
    rider.unit.parent_seat_index=1;
    assert(!director_desired_perspective(1,&p) && !p);
    player_control_get_unit_camera_info(0,&info);
    assert(info.camera==&def.unit.camera && info.position.x==9 && info.seat_index==NONE);
    rider.unit.parent_seat_index=NONE;
    unit_get_camera_position(2,&pos);
    assert(pos.x==6);
    rider.object.parent_object_index=99;
    player_control_get_unit_camera_info(0,&info);
    assert(info.position.x==8 && info.unit_index==1);
    assert(!director_desired_perspective(1,&p) && !p);
    rider.object.parent_object_index=NONE;
    player_control_get_unit_camera_info(0,&info);
    assert(info.position.x==5 && info.camera==&def.unit.camera);
    return 0;
}
''')


def test_spectator_weapon_and_aim(tmp_path):
    from harness import function
    director = (ROOT / "source/camera/director.c").read_text()
    weapons = (ROOT / "source/interface/first_person_weapons.c").read_text()
    run_c(tmp_path, r'''
#include <assert.h>
#include <math.h>
#include <stddef.h>
typedef float real;
typedef int boolean;
enum {NONE=-1,MAXIMUM_NUMBER_OF_LOCAL_PLAYERS=4,_director_perspective_first_person=1};
typedef struct {real i,j,k;} real_vector3d;
struct observer_command {real_vector3d forward,up;};
static real_vector3d spectator_forward[4];
static real dot_product3d(real_vector3d *a,real_vector3d *b){return a->i*b->i+a->j*b->j+a->k*b->k;}
static real normalize3d(real_vector3d *p){
 real n=sqrt(dot_product3d(p,p));if(n){p->i/=n;p->j/=n;p->k/=n;}return n;
}
static void observer_up_from_forward(real_vector3d *p,real_vector3d *up){up->k=1;}
static long eyes[]={7,NONE,7,8};
static int valid=1,events[4];
static long director_spectator_eyes(short i){return eyes[i];}
static boolean coop_spectate_eyes(short i,long t){return valid&&eyes[i]==t;}
static struct {struct {int current_zoom_level;} unit;} actor={{NONE}};
#define unit_get(i) (assert((i)==7),&actor)
static int director_get_perspective(short i){return i==1;}
static int player_control_get_zoom_level(short i){assert(i==1);return NONE;}
struct first_person_weapon {long unit_index,weapon_index;};
static struct first_person_weapon views[]={{7,42},{7,42},{7,42},{8,43}};
static struct first_person_weapon *first_person_weapon_get(short i){return &views[i];}
static void first_person_weapon_message(short i,short m){assert(m==5);events[i]++;}
''' + function(director, 'spectator_ease_aim') + '\n'.join(function(weapons, name) for name in
          ('first_person_view_unit', 'first_person_view_visible', 'spectator_weapon_message')) + r'''
int main(void){
 struct observer_command cmd={{1,0,0},{0,0,1}};
 spectator_ease_aim(0,NONE,7,.01f,&cmd);
 cmd.forward.i=0;cmd.forward.j=1;
 spectator_ease_aim(0,7,7,.06f,&cmd);
 assert(cmd.forward.i>.49f&&cmd.forward.i<.52f&&cmd.forward.j>.85f);
 assert(fabs(dot_product3d(&cmd.forward,&cmd.forward)-1)<.0001f);
 cmd.forward.i=-1;cmd.forward.j=0;
 spectator_ease_aim(0,7,8,.01f,&cmd);assert(cmd.forward.i==-1);
 cmd.forward.i=1;spectator_ease_aim(0,8,8,.01f,&cmd);assert(cmd.forward.i==1);
 assert(first_person_view_unit(0,NONE)==7&&first_person_view_unit(0,12)==12);
 assert(first_person_view_visible(0,7)&&first_person_view_visible(1,7));
 actor.unit.current_zoom_level=0;assert(!first_person_view_visible(0,7));
 spectator_weapon_message(7,NONE,5);
 spectator_weapon_message(NONE,42,5);
 views[2].weapon_index=44;spectator_weapon_message(NONE,42,5);
 valid=0;spectator_weapon_message(7,NONE,5);
 assert(first_person_view_unit(0,NONE)==NONE&&!first_person_view_visible(0,7));
 assert(events[0]==3&&events[1]==0&&events[2]==2&&events[3]==0);
 return 0;
}
''')


def test_eye_view_lens_uses_the_watched_weapon(tmp_path):
    from harness import function
    director = (ROOT / "source/camera/director.c").read_text()
    run_c(tmp_path, r'''
#include <assert.h>
typedef float real;
#define NONE (-1)
#define _pi 3.14159265f
#define DEGREES_TO_RADIANS(v) ((v)*(_pi/180.f))
struct unit_datum {long definition_index;struct {short current_weapon_index,current_zoom_level;} unit;};
static struct unit_datum target = {23,{2,1}};
static struct {struct {float camera_field_of_view;} unit;} definition={{1.2f}};
static long weapon=12;
#define unit_definition_get(i) (assert((i)==23),&definition)
#define unit_get(i) (assert((i)==7),&target)
static long unit_inventory_get_weapon(long i,short slot){assert(i==7&&slot==2);return weapon;}
static real weapon_get_field_of_view(long i,real f,short z){assert(i==12&&z==1);return f/4;}
''' + function(director, "spectator_eye_fov") + r'''
int main(void){
 assert(spectator_eye_fov(7)==0.3f);
 weapon=NONE;assert(spectator_eye_fov(7)==1.2f);
 definition.unit.camera_field_of_view=0;assert(spectator_eye_fov(7)==DEGREES_TO_RADIANS(70.f));
 definition.unit.camera_field_of_view=4;assert(spectator_eye_fov(7)==DEGREES_TO_RADIANS(70.f));
 return 0;
}
''')


def test_camera_follows_drawn_teammate(tmp_path):
    from harness import function
    render = (ROOT / "port/linux/game/render_interpolation.c").read_text()
    run_c(tmp_path, r'''
#include <assert.h>
#include <stddef.h>
typedef int boolean;
typedef struct {float x,y,z;} real_point3d;
struct observer_result {real_point3d position; float fov;};
struct interpolated_camera {int valid;struct observer_result blended;};
struct player_datum {int quit_out_of_game,unit_index,dead_unit_index;};
struct unit_datum {struct {int player_index;} unit;
    struct {int damage_flags; real_point3d bounding_sphere_center;} object;};
enum {NONE=-1,FALSE=0,TRUE=1,_object_mask_biped=1,_object_dead_bit=0};
#define TEST_FLAG(v,n) ((v)&(1<<(n)))
static struct player_datum players[]={{0,NONE,6},{0,7,NONE}};
static struct unit_datum body={{1},{0,{5,10,15}}};
static int followed=7,draw=1;
static int player_control_get_unit_index(int i){return players[i].unit_index;}
static int director_get_followed_unit(int i){return followed;}
static int local_player_get_player_index(int i){return i;}
static struct player_datum *player_try_and_get(int i){return i>=0&&i<2?&players[i]:NULL;}
static struct unit_datum *object_try_and_get_and_verify_type(int i,int mask){return i==7?&body:NULL;}
static void *render_interpolation_object_node_matrices(int i){return draw?&body:NULL;}
static void render_interpolation_object_point(int i,real_point3d *p){
    assert(i==7&&p->x==5&&p->y==10&&p->z==15);
    p->x+=.5f;p->y-=2;p->z+=1;
}
''' + function(render, "render_interpolation_spectator") + r'''
int main(void){
    struct observer_result view={{1,2,3},70};
    struct interpolated_camera c={1};
    assert(render_interpolation_spectator(0,&view,&c));
    assert(!c.valid&&c.blended.position.x==1.5f&&c.blended.position.y==0&&c.blended.position.z==4);
    assert(view.position.x==1&&c.blended.fov==70&&body.object.bounding_sphere_center.x==5);
    c.valid=1;
    assert(!render_interpolation_spectator(1,&view,&c));
    draw=0;assert(!render_interpolation_spectator(0,&view,&c));draw=1;
    players[1].unit_index+=65536;assert(!render_interpolation_spectator(0,&view,&c));players[1].unit_index=7;
    body.object.damage_flags=1;assert(!render_interpolation_spectator(0,&view,&c));body.object.damage_flags=0;
    players[0].dead_unit_index=7;assert(!render_interpolation_spectator(0,&view,&c));
    followed=NONE;assert(!render_interpolation_spectator(0,&view,&c)&&c.valid);
    return 0;
}
''')


def test_spectator_selection_and_hud(tmp_path):
    run_c(tmp_path, _spectator_unit())


@pytest.mark.parametrize('fault', ['wrap', 'departure', 'ownership', 'faction', 'host-fallback', 'mutual', 'team-wrap'])
def test_spectator_negative_control(tmp_path, fault):
    with pytest.raises(subprocess.CalledProcessError):
        run_c(tmp_path, _spectator_unit(fault))


if __name__ == "__main__":
    test_own_body_first()
    print("PASS")
