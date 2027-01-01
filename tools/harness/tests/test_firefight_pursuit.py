"""Faber-derived pursuit must not override native allegiance or body ownership."""
import pytest

from harness import CHECK_FAILED, build, constant, enum_with, function, mutated, read, run


def test_native_survival_credit():
    status, output = run(build('firefight_pursuit', generated()), 'survival')
    assert status == 0, output


@pytest.mark.parametrize('case', ['recovery', 'long-recovery', 'churn-recovery'])
def test_survival_score_recovery(case):
    status, output = run(build('firefight_pursuit', generated()), case)
    assert status == 0, output


def generated(fault=None):
    types = '\n'.join((
        enum_with(read('source/objects/objects.h'), '_object_on_ground_bit'),
        enum_with(read('source/objects/objects.h'), '_object_dead_bit'),
        enum_with(read('source/objects/object_types.h'), '_object_mask_biped'),
        enum_with(read('source/ai/props.h'), '_prop_state_uninspected_orphan'),
        enum_with(read('source/ai/actors.h'), '_actor_target_acknowledged_enemy'),
        enum_with(read('source/units/units.h'), '_unit_spawned_actors_bit'),
        enum_with(read('source/units/unit_definitions.h'), '_unit_is_destroyed_after_dying_bit'),
        enum_with(read('source/game/game.h'), 'NUMBER_OF_SOLO_CAMPAIGN_TEAMS'),
        enum_with(read('source/ai/actor_types.h'), '_actor_hunter'),
    ))
    slayer = read('source/game/game_engine_slayer.c')
    source = read('port/linux/game/coop_enemies.c')
    types += '\n' + source[source.index('struct firefight_drop'):source.index('static struct',source.index('struct firefight_source'))]
    types += '\n' + enum_with(source, 'ff_loading')
    types += '\n' + source[source.index('static char const *const firefight_flights'):source.index('static short firefight_flight_faction')]
    code = function(source, 'firefight_pursue')
    children = '\n'.join(function(source, name) for name in (
        'firefight_respawn_reserved', 'firefight_respawn_pending', 'firefight_wave_clear_ready',
        'firefight_spawn_pending', 'firefight_slot_available', 'coop_enemies_firefight_tracks_unit',
        'coop_enemies_firefight_track_spawned_unit', 'coop_enemies_firefight_enemy_damaged',
        'coop_enemies_firefight_enemy_died', 'coop_enemies_firefight_spawn_finished',
        'firefight_wave_label', 'firefight_wave_clear_seconds', 'firefight_format_status', 'firefight_matches', 'firefight_flight_faction', 'firefight_airframe',
        'firefight_airlift_available', 'firefight_population', 'firefight_spawn_pick', 'firefight_add_flood_start', 'firefight_next_origin', 'firefight_apply_source', 'firefight_missing_flight', 'firefight_player_positions', 'firefight_flood_clear', 'firefight_place_biped', 'firefight_drop_seats', 'firefight_begin_leg', 'firefight_drop_tick', 'firefight_drop_update', 'firefight_authored_origin', 'firefight_dispatch'))
    if fault:
        if fault[0] in code:
            code = mutated(code, *fault)
        else:
            children = mutated(children, *fault)
    return (('types.inc', types + '\n#define FIREFIGHT_MAX_TRACKED_ENEMIES ' +
             str(constant(source, 'FIREFIGHT_MAX_TRACKED_ENEMIES'))),
            ('drop.inc', function(read('source/ai/ai.c'), 'ai_update_zombie_pursuit')),
            ('recovery.inc', slayer[slayer.index('/* Host-only, outside the replicated globals.'):
                                   slayer.index('static void slayer_engine_dispose(')] +
             function(slayer, 'slayer_engine_initialize_for_new_map')),
            ('survival.inc', function(read('source/ai/ai.c'), 'ai_survival_carrier_variant') + '\n' +
             function(read('source/units/units.c'), 'unit_credit_survival_kill')),
            ('director.inc', source[source.index('enum\n{\n\tff_generator_lost'):source.index('static void firefight_update(void)')] + function(source, 'firefight_update')),
            ('under_test.inc', code), ('children.inc', children),
            ('seats.inc', function(read('source/units/units.c'), 'vehicle_scripting_find_available_seats')),
            ('extra_policy.inc', function(source, 'coop_enemies_on')),
            ('authored_finish.inc', function(read('source/hs/hs.c'), 'hs_sv_end_game')))


@pytest.mark.parametrize('case', ['drop', 'reused-final-slot', 'terminal-status', 'objective-round', 'scripted-scaling', 'selection', 'flight', 'pelican-shuttle', 'spirit-shuttle', 'flight-stability', 'flight-capacity', 'flight-selection', 'flight-recovery', 'settlement-inbound', 'settlement-flight', 'settlement-rider', 'settlement-stalled', 'region-return', 'mounted', 'flood-placement', 'flood-retry', 'mixed-flood-retry', 'duplicate-flood-start', 'dispatch', 'hostile', 'ally-nearest', 'allied', 'quit',
                                 'stale', 'dead', 'missing', 'switch', 'swarm', 'inactive'])
def test_pursuit(case):
    status, output = run(build('firefight_pursuit', generated()), case)
    assert status == 0, output


@pytest.mark.parametrize('case', ['dead', 'removed', 'inbound', 'unloading', 'occupied', 'paid', 'quit', 'crash', 'player', 'seat', 'detached'])
def test_flight_loss(case):
    status, output = run(build('firefight_pursuit', generated()), 'lost-' + case)
    assert status == 0, output


def test_allegiance_negative_control():
    status, output = run(build('firefight_pursuit', generated((
        '!game_team_is_enemy(actor->meta.team_index, candidate->object.owner_team_index)',
        'FALSE'))), 'switch')
    assert status == CHECK_FAILED, output


def test_ownership_negative_control():
    status, output = run(build('firefight_pursuit', generated((
        'candidate->unit.player_index != iterator.datum_index', 'FALSE'))), 'stale')
    assert status == CHECK_FAILED, output


@pytest.mark.parametrize('case', ['reclaim', 'pending', 'seated', 'parent', 'full', 'invalid', 'append', 'repeated', 'partial', 'collected'])
def test_native_children(case):
    status, output = run(build('firefight_pursuit', generated()), 'child-' + case)
    assert status == 0, output


@pytest.mark.parametrize('before,after,case', [
    ('firefight.units[index] != parent_index && firefight.killed[index] &&',
     'firefight.killed[index] &&', 'parent'),
    ('firefight_slot_available(index)', 'TRUE', 'pending'),
    ('firefight_slot_available(index)', 'TRUE', 'seated'),
])
def test_native_child_reuse_negative(before, after, case):
    status, output = run(build('firefight_pursuit', generated((before, after))), 'child-' + case)
    assert status == CHECK_FAILED, output


def test_authored_match_finish():
    status, output = run(build('firefight_pursuit', generated()), 'authored-finish')
    assert status == 0, output


def test_round_and_set_boundaries():
    status, output = run(build('firefight_pursuit', generated()), 'progression')
    assert status == 0, output
