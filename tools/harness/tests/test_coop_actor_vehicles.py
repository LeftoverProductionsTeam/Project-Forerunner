# bnunu, OpenCE b05758da89 (AGPL-3.0)
# Grenade coverage adapted from Guven and chestahh, OpenCE #978 (AGPL-3.0).
"""A network game's client drives the host's recording-driven vehicles with the host's control, as its actors' bipeds."""
import re
import sys
from pathlib import Path
import pytest
sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import build, read, run, function, structure, mutated, CHECK_FAILED


def generated(fault=None):
    source = read('port/linux/game/network_actors.c')
    held = re.search(r'CONTROL_HELD_TICKS = [^,\n]+', source).group(0)
    held += ', ' + re.search(r'THROW_HELD_TICKS = [^,\n]+', source).group(0)
    drive = function(source, 'actor_unit_valid') + '\n' + function(source, 'client_actor_retired') + '\n' + \
        function(source, 'client_actor_release') + '\n' + \
        function(source, 'network_actors_drive')
    drive += '\n' + '\n'.join(function(source, name) for name in (
        'next_event_number', 'host_actor_for', 'client_actor_for', 'note_action',
        'actor_control_flags_for_send', 'actor_receive_control_flags',
        'network_actors_note_speech', 'network_actors_note_user_animation', 'network_actors_client_bsp_changed'))
    # Exercise validated snapshots when all control entries are live.
    # Omit animation decoding, which requires an available control slot.
    apply = function(source, 'actor_state_apply')
    drive += """
static boolean apply_at_capacity(struct incoming *state) {
    struct client_actor *actor;
    struct fake_unit *unit;
    struct vitality damage;
    boolean left_seat = FALSE;
""" + apply[apply.index('actor = client_actor_for('):apply.index('/* the control,')] + """
    return FALSE;
""" + apply[apply.index('apply_unit_state:'):apply.index('SET_FLAG(unit->unit.flags, _unit_active_camouflaged_bit')] + """
    return left_seat || TEST_FLAG(state->flags, _distributed_actor_rides_bit);
}
"""
    if fault == 'vehicles-skipped':
        # (as before: a vehicle neither marked nor driven)
        drive = mutated(drive, '\t\tif (!actor->driven)\n',
                        '\t\tif (object_get(actor->unit_index)->object.type == _object_type_vehicle)\n'
                        '\t\t\tcontinue;\n\t\tif (!actor->driven)\n')
    if fault == 'not-possessed':
        # (driven, but its idle driver's throttle taken over the recording's)
        drive = mutated(drive, 'unit_set_possessed(actor->unit_index, TRUE);', '(void)0;')
    if fault == 'kept-possessed':
        drive = mutated(drive, 'unit_set_possessed(actor->unit_index, FALSE);', '(void)0;')
    if fault == 'not-kept-active':
        # (a cutscene's vehicle far from the players left inactive: its rotors still)
        drive = mutated(drive, 'object_set_automatic_deactivation(actor->unit_index, FALSE);', '(void)0;')
    if fault == 'kept-active':
        drive = mutated(drive, 'object_set_automatic_deactivation(actor->unit_index, TRUE);', '(void)0;')
    if fault == 'driven-outside':
        # (out of the map, flown by itself from wherever it last was)
        drive = mutated(drive, 'if (vehicle && TEST_FLAG(object_get(actor->unit_index)->object.flags, '
                        '_object_outside_of_map_bit))', 'if (FALSE)')
    if fault == 'throw-held':
        drive = mutated(drive, '&& !actor->winding_up', '')
    if fault == 'throw-once':
        drive = mutated(drive, 'SET_FLAG(control.control_flags, _unit_control_throw_grenade_bit, actor->throw_time != NONE);',
                        '(void)0;')
    if fault == 'throw-kept':
        drive = mutated(drive, 'now - actor->throw_time >= THROW_HELD_TICKS', 'FALSE')
    if fault == 'throw-reordered':
        drive = mutated(drive, 'actor->throw_host_time == NONE ||', 'TRUE ||')
    if fault == 'throw-busy':
        drive = mutated(drive, 'unit_get(actor->unit_index)->unit.grenade_throw_state != _unit_grenade_throw_idle', 'FALSE')
    if fault == 'throw-handoff':
        drive = mutated(drive, 'if (actor->control_invalidated)\n\t\tactor->throw_time = NONE;', '(void)0;')
    repeat = re.search(r'IMPULSE_REPEAT_TICKS = [^,\n]+', source).group(0)
    return (('client_actor.inc', 'enum { ' + held + ', ' + repeat + ' };\n' +
             structure(source, 'host_actor') + '\n' + structure(source, 'client_actor')),
            ('drive.inc', drive))


@pytest.mark.parametrize('case', ['lookup', 'vehicle', 'biped', 'released', 'outside', 'leaves', 'replacement-capacity', 'state-capacity', 'expired-capacity', 'handoff-capacity', 'event-wrap',
                                  'throw-host', 'throw', 'throw-late', 'throw-busy', 'throw-handoff'])
def test_case(case):
    status, output = run(build('coop_actor_vehicles', generated()), case)
    assert status == 0, output


@pytest.mark.parametrize('fault,case', [('vehicles-skipped', 'vehicle'), ('not-possessed', 'vehicle'),
                                        ('kept-possessed', 'released'), ('not-kept-active', 'vehicle'),
                                        ('kept-active', 'released'), ('driven-outside', 'outside'),
                                        ('driven-outside', 'leaves'), ('throw-held', 'throw-host'),
                                        ('throw-once', 'throw'), ('throw-kept', 'throw-late'),
                                        ('throw-reordered', 'throw-late'), ('throw-busy', 'throw-busy'),
                                        ('throw-handoff', 'throw-handoff')])
def test_negative_control(fault, case):
    status, output = run(build('coop_actor_vehicles', generated(fault)), case)
    assert status == CHECK_FAILED, output
