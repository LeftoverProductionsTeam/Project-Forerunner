"""PC inspect uses the existing Halo weapon posing animation and keyboard profile."""
import re

from harness import function, read
from test_hud_button_style import run_c


def test_inspect_binding():
    header = read("port/linux/include/halo_keyboard.h")
    assert header.index("NUMBER_OF_HALO_KEYBOARD_FLAGS,") < header.index("HALO_KEYBOARD_INSPECT,")
    config = read("port/linux/src/port_config.c")
    assert r'"controls.inspect", _config_string, "\"I\"", "HALO_KEY_INSPECT"' in config
    for file, group, limit in (("menu_functions", 5, "CONTROL_ROWS"), ("controls_screen", 2, "KEY_ROWS")):
        code = read("port/linux/game/" + file + ".c")
        actions = re.findall(r'\{ "controls\.(\w+)", L?"[^"]+", ' + str(group) + r' \}', code)
        assert actions.count("inspect") == 1
        assert len(actions) <= int(re.search(limit + r"\s*(?:=\s*)?(\d+)", code).group(1))
    assert 'keyboard_action_down(&input, HALO_KEYBOARD_INSPECT)' in read("port/linux/src/xinput_sdl.c")


def test_inspect_lifecycle(tmp_path):
    keys = read("port/linux/src/xinput_sdl.c")
    weapons = read("source/interface/first_person_weapons.c")
    run_c(tmp_path, r"""
#include <assert.h>
typedef int boolean;
enum {NONE=-1,FALSE=0,TRUE=1,_first_person_weapon_state_idle,
      _first_person_weapon_state_posing, reload, firing};
#define HALO_OPENXR 1
#define pthread_mutex_lock(m) ((void)0)
#define pthread_mutex_unlock(m) ((void)0)
static int inspect_pending, inspect_down;
static long inspected_weapon[2]={NONE,NONE};
static int spectator=NONE, first_person=TRUE, tracked, starts, missing;
struct first_person_weapon {
    int state, visible, ticks_until_pose;
    long weapon_index, unit_index;
    float firing_push_back, firing_push_back_velocity;
};
static struct first_person_weapon v={_first_person_weapon_state_idle,1,50,3,10,0,0};
static struct {struct {long parent_object_index;} object;} owner={{NONE}};
#define unit_get(i) (&owner)
#define director_spectator_eyes(i) spectator
#define first_person_view_visible(local,unit) first_person
#define vr_render_hands_tracked() tracked
static void first_person_weapon_set_state(short local,short state,boolean reset) {
    assert(!local && reset);
    if(state==_first_person_weapon_state_posing){if(missing)return; starts++;}
    v.state=state;
}
""" + function(keys,"weapon_inspect_input_update") + "\n" +
          function(keys,"halo_weapon_inspect_consume") + "\n" +
          function(weapons,"first_person_weapon_inspect") + r"""
#define pose(pressed) first_person_weapon_inspect(0,&v,pressed,0)
int main(void) {
    weapon_inspect_input_update(1,0);
    weapon_inspect_input_update(1,1);
    assert(!halo_weapon_inspect_consume(0));
    weapon_inspect_input_update(0,1);
    weapon_inspect_input_update(1,1);
    assert(!halo_weapon_inspect_consume(1));
    assert(pose(halo_weapon_inspect_consume(0)) && !v.ticks_until_pose);
    weapon_inspect_input_update(1,1);
    assert(!halo_weapon_inspect_consume(0) && pose(0) && starts==1);
    assert(pose(1) && starts==2);
    v.state=reload;assert(!pose(1) && v.state==reload);
    v.state=firing;assert(!pose(1) && v.state==firing);
    v.state=_first_person_weapon_state_idle;
    missing=1;assert(!pose(1));missing=0;
    assert(pose(1));first_person=0;assert(!pose(0)&&v.state==_first_person_weapon_state_idle);
    first_person=1;spectator=3;assert(!pose(1));spectator=NONE;
    tracked=1;assert(!pose(1));tracked=0;
    owner.object.parent_object_index=7;assert(!pose(1));owner.object.parent_object_index=NONE;
    assert(!first_person_weapon_inspect(0,&v,1,1));
    assert(pose(1));v.weapon_index++;assert(!pose(0));
    v.state=_first_person_weapon_state_idle;
    assert(pose(1));v.firing_push_back=1;assert(!pose(0));
    weapon_inspect_input_update(0,1);weapon_inspect_input_update(1,1);
    weapon_inspect_input_update(1,0);assert(!halo_weapon_inspect_consume(0));
    return 0;
}
""")
