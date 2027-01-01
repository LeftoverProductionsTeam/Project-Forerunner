"""Native actor readback samples real world units; it does not validate gameplay."""
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import CHECK_FAILED, build, enum_with, function, mutated, read, run  # noqa: E402

ACTORS = 'port/linux/game/network_actors.c'
TEST = 'port/linux/game/network_test.c'
CASES = ['motion-period', 'host-control', 'host-world', 'client-world', 'remember-death', 'deleted-reused',
         'players-duplicates', 'capacity-priority', 'local-reset', 'disabled',
         'cadence-rewind', 'cadence-delayed', 'interval-bounds', 'plane-waypoint-position', 'plane-waypoint-turn',
         'ground-command-authored-floor', 'ground-command-default-radius', 'ground-command-surface', 'ground-command-sequence', 'ground-command-passby', 'ground-command-recovery', 'ground-command-arrival', 'ground-command-facing', 'plane-landing-arrival', 'plane-landing-heading', 'plane-grounded-command-facing', 'plane-grounded-command-halt',
         'plane-parked-look', 'plane-parked-rest',
         'scripted-actor-team']
CONTROLS = {
    'pitched-patrol': ('if (ground_stop || (!actor->state.flying && actor->input.vehicle_index == NONE))',
                       'if (ground_stop)', 'ground-command-facing'),
    'skip-authored-floor': ('destination_point->surface_index == NONE || !complex_control->destination_radius_valid',
                            'destination_point->surface_index == NONE', 'ground-command-authored-floor'),
    'stale-patrol': ('if (actor->control.path.path.valid && !actor->control.path.at_destination && !actor->control.movement_complete)',
                     'if (actor->control.path.path.valid)', 'ground-command-recovery'),
    'skip-rejected-patrol': ('if (!result && unit_index == actor->meta.unit_index && action_obey_ground_route(actor, complex_control))',
                             'if (FALSE)', 'ground-command-sequence'),
    'client-ai-state': ('if ((host || local) && actor_data && unit->unit.actor_index != NONE)',
                        'if (actor_data && unit->unit.actor_index != NONE)', 'host-control'),
    'stale-ai-owner': ('if (actor && actor->meta.unit_index == units[index])',
                       'if (actor)', 'host-control'),
    'stale-position': ('unit->object.position.x,', '0.0,', 'host-world'),
    'parked-look-steers': ('*facing = heading;',
                           '/* keep the look override */', 'plane-parked-look'),
    'grounded-halt-keeps-flight-path': (
        'actor->control.moving &&\n\t\t(actor->state.action != _actor_action_obey || actor->control.path.destination_orders.keep_moving ||\n'
        '\t\t !actor_move_plane_grounded(actor)))', 'actor->control.moving)', 'plane-grounded-command-halt'),
    'powered-seat-wakes-parked-plane': ('actor_move_plane_is_parked(vehicle_plane_ai_pilot(vehicle_index, vehicle), vehicle_index)',
                                      'FALSE', 'plane-parked-rest'),
    'wrong-table': ('boolean host = connection == _game_connection_network_server;',
                    'boolean host = TRUE;', 'client-world'),
    'lost-salt': (
        'now, role, (unsigned long)units[index], (unsigned long)unit->definition_index,',
        'now, role, (unsigned long)DATUM_INDEX_TO_ABSOLUTE_INDEX(units[index]), (unsigned long)unit->definition_index,',
        'host-world'),
    'no-corpse-readback': ('index < logged_actor_count;', 'index < 0;', 'remember-death'),
    'includes-player': ('unit->unit.player_index != NONE', 'FALSE', 'players-duplicates'),
    'reduced-capacity': ('*count >= MAXIMUM_NETWORK_ACTORS', '*count >= MAXIMUM_NETWORK_ACTORS - 1', 'capacity-priority'),
    'stale-map': ('logged_actor_count = 0;', '/* no reset */', 'local-reset'),
    'default-enabled': ('if (!(network_test.actors_interval > 0.0f))', 'if (FALSE)', 'disabled'),
    'no-cadence': ('now / interval == network_test.actors_logged_time / interval',
                   '(now / interval == network_test.actors_logged_time / interval && FALSE)', 'cadence-rewind'),
    'shifted-cadence': ('now / interval == network_test.actors_logged_time / interval',
                        'now - network_test.actors_logged_time < interval', 'cadence-delayed'),
}


def patrol_commands():
    """Keep native dispatch and the route atoms. Omit unrelated combat and animation dependencies."""
    import re
    src = read('source/ai/action_obey.c')
    yield '#define error(...) ((void)0)'
    yield enum_with(read('source/ai/actions.h'), '_obey_metadata_commands_finished_bit')
    yield enum_with(read('source/ai/ai_scenario_definitions.h'), '_ai_atom_go_to_modifier_stop_at_point')
    for phase in ('begin', 'perform', 'end'):
        body = function(src, 'action_obey_command_' + phase)
        if phase == 'begin':
            body = body[:body.index('struct actor_definition *')] + body[body.index('struct ai_command_list_definition *'):]
        start = body.index('\t\tcase ')
        stop = body.index('\n\t\t}', start)
        cases = re.split(r'(?m)(?=^\t\tcase )', body[start:stop])
        selected = ''.join(c for c in cases if c.strip() and c.split(':')[0].strip() in {
            'case _ai_atom_pause', 'case _ai_atom_set_radius', 'case _ai_atom_go_to', 'case _ai_atom_go_to_and_face',
            'case _ai_atom_look_object' if phase == 'perform' else '', 'case _ai_atom_teleport' if phase == 'perform' else ''})
        tail = body[stop:]
        if phase == 'begin':
            tail = tail[:tail.index('if (ai_debug.print_command_lists)')] + '}\n\treturn result;\n}'
        yield body[:start] + selected + tail
    yield function(src, 'action_obey_individual_perform')
    update = function(src, 'action_obey_individual_update')
    yield update[:update.index('if (TEST_FLAG')] + '}'
    yield '#undef error'


def generated(control=None):
    actors, test = read(ACTORS), read(TEST)
    code = '\n'.join(function(actors, name) for name in
                     ('actor_motion_period', 'network_actors_new_game', 'actor_log_remember', 'network_actors_log_units'))
    code += '\n' + function(read('port/linux/game/network_objects.c'), 'network_objects_body_motion_applied')
    code += '\n' + function(read('port/linux/game/network_objects.c'), 'network_objects_note_actor_motion')
    live = function(actors, 'actor_state_apply')
    gate = live[live.index('boolean integrated ='):].split(';', 1)[0]
    # Replay the actual state admission and biped movement guard together.
    states = function(read('port/linux/game/network_objects.c'), 'network_objects_handle_states')
    start = states.rindex('if (object->object.type == _object_type_biped', 0, states.index('client_body_motion[slot]'))
    admission = states[start:states.index('/* (come to rest:', start)]
    biped = function(read('source/units/bipeds.c'), 'biped_update')
    start = biped.index('/* A replicated corpse')
    movement = biped[start:biped.index('biped_verify_object_vectors', start)]
    code += '''
static void trace_body_tick(long biped_index, long host_time, long flags, real y, real speed) {
    enum { _distributed_object_dead_bit=0, _distributed_object_at_rest_bit=1, _object_type_biped=1 };
    struct { long object_index, flags; } sample = {biped_index,flags}, *state=&sample;
    struct unit_datum *biped=unit_get(biped_index), *object=biped, *unit=biped;
    real blend_distance=1.f;
    int animation=0;
    (void)animation;
    if (!flags) {
        struct { struct distributed_vector velocity; } actor={{0,(short)(speed*1024),0}}, *state=&actor;
        ''' + gate + ''';
        network_objects_note_actor_motion(biped_index,integrated);
    }
    ''' + admission + '''
    (void)blend_distance;
    biped->object.position.y=y;
#define network_game_distributed_client() TRUE
#define biped_update_moving(id, anim) (biped->object.position.y += speed)
    ''' + movement + '''
#undef biped_update_moving
#undef network_game_distributed_client
}
'''
    code += '\n' + function(test, 'network_test_log_actors')
    code += '\n' + function(read('source/ai/actors.c'), 'actor_set_team')
    moving = read('source/ai/actor_moving.c')
    code += '\n' + enum_with(read('source/ai/actors.h'), '_actor_vehicle_driver_directional_flying')
    code = enum_with(read('source/ai/actors.h'), '_actor_action_obey') + '\n' + function(
        read('source/ai/actors.c'), 'actor_destination_tolerance') + '\n' + code
    ai_scenario = read('source/ai/ai_scenario_definitions.h')
    code += '\n' + enum_with(ai_scenario, '_ai_atom_pause = 0') + '\n' + enum_with(ai_scenario, '_ai_atom_wait_modifier_alerted')
    code += '\n' + '\n'.join(function(moving, name) for name in
                                  ('actor_move_plane_vehicle_definition', 'actor_move_plane_definition', 'actor_move_sample_plane_position',
                                   'actor_move_plane_approach_scale', 'actor_path_at_destination', 'actor_move_plane_stop_heading',
                                   'actor_move_plane_grounded', 'actor_move_plane_pilot_suspended', 'actor_move_plane_is_parked',
                                   'actor_move_plane_has_hold_order', 'actor_move_plane_parked_facing', 'actor_move_halt'))
    code += '\n' + '\n'.join(function(read('source/ai/action_obey.c'), name) for name in
                            ('action_obey_ce_ground_surface', 'action_obey_ground_route', 'action_obey_path_expired', 'action_obey_destination_facing'))
    code += '\n' + '\n'.join(patrol_commands())
    code += '\n' + enum_with(read('source/units/units.h'), '_unit_possessed_by_recording_bit')
    vehicles = read('source/units/vehicles.c')
    code += '\n' + '\n'.join(function(vehicles, name) for name in
                            ('vehicle_plane_ai_pilot', 'vehicle_plane_pilot_power', 'vehicle_controls_wake_physics'))
    if control:
        before, after, _ = CONTROLS[control]
        code = mutated(code, before, after)
    return (('under_test.inc', code),)


@pytest.mark.parametrize('case', CASES)
def test_case(case):
    status, output = run(build('network_actor_readback', generated()), case)
    assert status == 0, output


@pytest.mark.parametrize('control', CONTROLS)
def test_negative_control(control):
    status, output = run(build('network_actor_readback', generated(control)), CONTROLS[control][2])
    assert status == CHECK_FAILED, f'{control} was not caught: {output}'


def test_configuration_and_update_hook():
    source = read('port/linux/src/port_config.c')
    assert '"debug.network_test_actors", _config_real, "0.0", "HALO_NETWORK_TEST_ACTORS"' in source
    update = function(read(TEST), 'network_test_update')
    assert 'if (game_in_progress() && !main_menu_loaded)\n\t\tnetwork_test_log_actors();' in update
