"""Production vehicle budgets, lifecycle, host authority and checkpoint restore."""
import re
import sys
from pathlib import Path
import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import build, read, run, mutated, CHECK_FAILED, function, enum_with, structure, constant

def generated(fault=None):
    source = re.sub(r'^#include.*\n', '', read('port/linux/game/coop_vehicles.c'), flags=re.M)
    if fault:
        source = mutated(source, *fault)
    riders = read('port/linux/game/coop_enemies.c')
    release = riders[riders.index('static struct coop_enemy_state'):riders.index('static long saved_rider_tick = NONE;') + len('static long saved_rider_tick = NONE;')]
    for anchor in ('RIDER_PROFILE_WORDS =', 'LOCAL_BATTLES_SIGNATURE =', '_coop_enemies_none,'):
        release += '\n' + enum_with(riders, anchor)
    release += '\n' + '\n'.join(function(riders, name) for name in (
        'coop_enemies_local_campaign', 'coop_enemies_set_battles', 'coop_enemies_on', 'coop_enemies_scale', 'coop_enemies_extra_count',
        'coop_enemies_copy_riders', 'coop_enemies_queue_write', 'coop_enemies_profile_write', 'coop_rider_handle_valid',
        'coop_enemies_profile_read', 'coop_enemies_checkpoint_saved', 'coop_enemies_restore_riders',
        'coop_enemies_local_checkpoint', 'coop_enemies_wait_for_bsp', 'coop_enemies_place_waiting',
        'coop_enemies_riding_vehicle', 'coop_enemies_rider_seated', 'coop_enemies_forget_vehicle', 'coop_enemies_riders_getting_out', 'coop_enemies_update'))
    network = read('port/linux/game/network_objects.c')
    end = network.index('} objects_client_unsteered_path[MAXIMUM_TRACKED_OBJECTS];')
    start = network.rindex('static struct', 0, end)
    path = network[start:end + len('} objects_client_unsteered_path[MAXIMUM_TRACKED_OBJECTS];')]
    path = f'#define MAXIMUM_OBJECT_PERIOD_TICKS {constant(network, "MAXIMUM_OBJECT_PERIOD_TICKS")}\n' + '\n'.join(
        re.search(r'^#define ' + name + r' .*$', network, re.M).group(0) for name in (
            'UNSTEERED_PATH_STEP', 'UNSTEERED_PATH_MAXIMUM_TICKS', 'UNSTEERED_PATH_LATE_TICKS')) + '\n' + path
    path += '\n' + '\n'.join(function(network, name) for name in (
        'distributed_client_note_unsteered_path', 'distributed_client_carry_unsteered_vehicles'))
    coop = read('port/linux/game/network_coop.c')
    end = coop.index('} host_sent_looks[MAXIMUM_OBJECTS_PER_MAP];')
    looks = coop[coop.rindex('static struct', 0, end):end + len('} host_sent_looks[MAXIMUM_OBJECTS_PER_MAP];')]
    looks += '\n' + enum_with(coop, '_coop_object_boarding_unspecified')
    looks += '\n' + enum_with(read('source/units/units.h'), 'CAMPAIGN_EXTRA_MARKER =')
    looks += '\n' + function(coop, 'client_apply_extra_idle')
    looks += '\n' + structure(coop, 'distributed_coop_object_look')
    looks += f'\n#define MAXIMUM_OBJECT_LOOKS_PER_MESSAGE {constant(coop, "MAXIMUM_OBJECT_LOOKS_PER_MESSAGE")}\n'
    looks += structure(coop, 'distributed_coop_object_looks_message') + '\n' + function(coop, 'host_send_object_looks')
    engine = read('source/game/game_engine.c')
    end = engine.index('} game_engine_vehicle_homes[MAXIMUM_VEHICLE_HOMES];')
    home_table = engine[engine.rindex('static struct', 0, end):end + len(
        '} game_engine_vehicle_homes[MAXIMUM_VEHICLE_HOMES];')]
    pool_end = engine.index('} extraction_match_pools;')
    pool_table = engine[engine.rindex('static struct', 0, pool_end):pool_end + len('} extraction_match_pools;')]
    regional_objects = engine[engine.index('static struct game_engine_regional_object\n'):
                              engine.index('static boolean game_engine_item_suspended(long object_index)\n{')]
    vehicle_respawn = '\n'.join([
        enum_with(engine, 'MAXIMUM_VEHICLE_HOMES ='), home_table,
        '#define MCC_SCENARIO_NETGAME_EQUIPMENT_MAXIMUM %d' % constant(
            read('port/linux/game/mcc_cache_format.h'), 'MCC_SCENARIO_NETGAME_EQUIPMENT_MAXIMUM'),
        enum_with(read('port/linux/game/extraction.h'), 'EXTRACTION_POOL_REGIONS_MAXIMUM'), pool_table,
        re.search(r'^#define VEHICLE_HOME_AWAY_SQUARED .+$', engine, re.M).group(0),
        *(function(engine, name) for name in (
            'game_engine_vehicle_empty', 'game_engine_vehicle_away', 'game_engine_vehicle_home_at_pad', 'game_engine_vehicle_home_bsp',
            'game_engine_vehicle_home_on_pad', 'game_engine_vehicle_home_track', 'game_engine_vehicle_home_bind',
            'game_engine_vehicle_home_add', 'game_engine_extraction_keeps_vehicle_wreck',
            'game_engine_register_regional_vehicle_home',
            'game_engine_vehicle_home_follow', 'game_engine_vehicle_home_current',
            'game_engine_place_extraction_vehicles',
            'game_engine_update_vehicle_respawn')),
    ])
    cheats = read('source/game/cheats.c')
    forge_state = cheats[cheats.index('static long forge_selection'):cheats.index('void cheats_forge_reset')]
    return (('unit_flags.inc', enum_with(read('source/units/units.h'), '_unit_not_enterable_by_player_bit')),
            ('under_test.inc', source),
            ('path.inc', path),
            ('home_respawn.inc', function(read('source/scenario/scenario.c'), 'scenario_uses_regional_gameplay') +
             '\n' + vehicle_respawn),
            ('regional_items.inc', enum_with(engine, 'REGIONAL_STATIC_OBJECT_TYPES') + '\n' +
             regional_objects +
             '\n'.join(function(engine, name) for name in (
                 'game_engine_item_suspended', 'game_engine_record_regional_object',
                 'game_engine_object_recorded_bsp', 'game_engine_park_regional_root',
                 'game_engine_connect_regional_item', 'game_engine_connect_regional_vehicle'))),
            ('looks.inc', looks),
            ('clone.inc', forge_state +
                '\n'.join(function(read('source/physics/physics.c'), name) for name in (
                    'physics_placement_clear', 'physics_placement_lift', 'physics_resting_placement')) + '\n' + '\n'.join(
                function(cheats, name) for name in (
                    'cheats_forge_reset', 'forge_has_remote_players', 'forge_placeable_object_get',
                    'forge_unit_aim_collision', 'forge_aim_collision', 'forge_target_from_hit', 'cheat_forge_target',
                    'cheats_console_objects_limit', 'forge_layout_copy', 'cheats_forge_budget',
                    'forge_layout_scale', 'forge_copy_scale_supported', 'forge_create_copy', 'forge_clone_at_position',
                    'cheat_forge_clone', 'cheat_forge_clone_at',
                    'cheat_forge_pick', 'forge_space_occupied', 'forge_aim_placement', 'forge_place_copy', 'cheat_forge_place',
                    'forge_editable_children', 'forge_editable_copy_authorized', 'cheats_forge_keep_item', 'forge_editable_copy',
                    'forge_phase_exit_clear', 'forge_move_copy', 'forge_remember_transform', 'forge_commit_transform',
                    'forge_move_selected_copy', 'cheat_forge_move_selected', 'forge_settle_turned_vehicle',
                    'forge_yaw', 'forge_rotate_copy', 'cheat_forge_rotate_selected', 'cheat_forge_turn_selected',
                    'forge_restore_transform', 'cheat_forge_undo_move', 'cheat_forge_redo_move', 'forge_remove_copy',
                    'cheat_forge_undo', 'cheat_forge_remove_selected', 'cheats_forge_catalog_select')) +
                '\n' + structure(cheats, 'forge_sidecar_placement') + '\n' + function(cheats, 'forge_sidecar_restore')),
            ('rider_types.inc', enum_with(riders, 'MAXIMUM_KEPT_RIDERS =') + '\n' +
             structure(riders, 'coop_riding_vehicle') + '\n' + structure(riders, 'coop_kept_rider') + '\n' +
             structure(riders, 'coop_waiting_extra') + '\n' +
             structure(read('source/ai/ai_scenario_definitions.h'), 'actor_starting_location')),
            ('rider_release.inc', release))


@pytest.mark.parametrize('case', ['cinematic', 'gameplay', 'noncoop', 'stale', 'stop', 'teleport'])
def test_unsteered_path(case):
    status, output = run(build('coop_vehicles', generated()), 'path-' + case)
    assert status == 0, output


def test_cinematic_path_negative_control():
    files = tuple((name, mutated(text, 'cinematic = network_coop_active() && cinematic_in_progress();',
                                'cinematic = FALSE;')) if name == 'path.inc' else (name, text)
                  for name, text in generated())
    status, output = run(build('coop_vehicles', files), 'path-cinematic')
    assert status == CHECK_FAILED, output


@pytest.mark.parametrize('case', ['compiled-regional-home', 'untagged-first-activation'])
def test_mcc_compiled_regional_vehicle_home(case):
    status, output = run(build('coop_vehicles', generated()), case)
    assert status == 0, output


def test_mcc_regional_drop_recovers():
    status, output = run(build('coop_vehicles', generated()), 'regional-drop-recovers')
    assert status == 0, output


def test_mcc_extraction_vehicle_issued_once():
    status, output = run(build('coop_vehicles', generated()), 'extraction-vehicle-once')
    assert status == 0, output


def test_mcc_regional_vehicle_respawn():
    status, output = run(build('coop_vehicles', generated()), 'regional-respawn')
    assert status == 0, output


def test_initial_scripted_appearance():
    status, output = run(build('coop_vehicles', generated()), 'initial-appearance')
    assert status == 0, output


@pytest.mark.parametrize('case', ['copy', 'local', 'default', 'identity', 'stock-item', 'custom-item', 'budget', 'scenery-contact', 'ordinary', 'xbox', 'bounds', 'client',
                                 'permission', 'quota', 'scenery', 'attached', 'objective', 'allocation',
                                 'position', 'position-outside', 'position-nan', 'position-client'])
def test_native_scaled_clone(case):
    status, output = run(build('coop_vehicles', generated()), 'clone-' + case)
    assert status == 0, output


def test_forge_item_purge():
    status, output = run(build('coop_vehicles', generated()), 'forge-purge')
    assert status == 0, output


@pytest.mark.parametrize('case', ['latest', 'mounted', 'rider', 'foreign-weapon', 'owned-weapon',
                                 'objective-weapon', 'occupied', 'held', 'claimed', 'stale', 'pending-delete',
                                 'restore', 'client', 'permission'])
def test_forge_undo(case):
    status, output = run(build('coop_vehicles', generated()), 'undo-' + case)
    assert status == 0, output


@pytest.mark.parametrize('case', ['clear', 'vehicle-self', 'scenery-self', 'scenery-blocked', 'blocked',
                                 'scenery-phased', 'scenery-phased-blocked', 'scenery-overlap-edit', 'vehicle-overlap-edit',
                                 'original', 'occupied', 'client', 'undo'])
def test_forge_move_selected(case):
    status, output = run(build('coop_vehicles', generated()), 'move-' + case)
    assert status == 0, output


@pytest.mark.parametrize('case', ['vehicle', 'scenery', 'grounded'])
def test_forge_rotate_selected(case):
    status, output = run(build('coop_vehicles', generated()), 'rotate-' + case)
    assert status == 0, output


@pytest.mark.parametrize('case', ['loaded', 'rollback', 'preview'])
def test_forge_layout_boundary(case):
    status, output = run(build('coop_vehicles', generated()), 'layout-' + case)
    assert status == 0, output


@pytest.mark.parametrize('case', ['previous', 'original', 'occupied', 'stale', 'client', 'permission'])
def test_forge_remove_selected(case):
    status, output = run(build('coop_vehicles', generated()), 'remove-' + case)
    assert status == 0, output


@pytest.mark.parametrize('case', ['clear', 'empty', 'wall', 'object', 'occupied', 'obstructed', 'outside',
                                 'stale', 'restore', 'client'])
def test_forge_place(case):
    status, output = run(build('coop_vehicles', generated()), 'place-' + case)
    assert status == 0, output


@pytest.mark.parametrize('case', ['retry', 'seated', 'destroyed', 'authority', 'recycled', 'checkpoint', 'discard', 'profile', 'capacity', 'local', 'scaling', 'waiting', 'reboard'])
def test_dropship_rider_release(case):
    status, output = run(build('coop_vehicles', generated()), 'riders-' + case)
    assert status == 0, output


@pytest.mark.parametrize('before,after', [
    ('coop_enemies.riders[index] = coop_enemies.riders[--coop_enemies.rider_count];', '(void)coop_enemies.rider_count;'),
    ('if (now < vehicle->next_release_time)', 'if (FALSE)'),
])
def test_dropship_rider_release_negative(before, after):
    files = tuple((name, mutated(text, before, after)) if name == 'rider_release.inc' else (name, text)
                  for name, text in generated())
    status, output = run(build('coop_vehicles', files), 'riders-retry')
    assert status == CHECK_FAILED, output

@pytest.mark.parametrize('case', ['counts', 'authority', 'driving', 'delivery', 'chain', 'blocked', 'checkpoint', 'host-continue', 'recreated'])
def test_case(case):
    status, output = run(build('coop_vehicles', generated()), case)
    assert status == 0, output

@pytest.mark.parametrize('fault,case', [
    (('#define VEHICLE_SCALING_NUMERATOR 2', '#define VEHICLE_SCALING_NUMERATOR 3'), 'counts'),
    (('game_connection() == _game_connection_network_server', 'TRUE'), 'authority'),
    (('#define VEHICLE_CLEARANCE 1.15f', '#define VEHICLE_CLEARANCE 1.0f'), 'driving'),
    (('(home->radius + vehicle->object.bounding_sphere_radius)', '(home->radius)'), 'driving'),
    (('home->copies >= budget', '((void)budget, FALSE)'), 'chain'),
    (('!home->entered ||', 'FALSE ||'), 'driving'),
    (('vehicle->object.parent_object_index != NONE', 'FALSE'), 'delivery'),
    (('coop_vehicle_homes = saved_vehicles;', '(void)saved_vehicles;'), 'checkpoint'),
    (('|| !vehicles_home_clear(home)', '|| FALSE'), 'blocked'),
    (('!collision_model_test_sphere(&instance, &center, radius)', 'FALSE'), 'blocked'),
])
def test_negative_control(fault, case):
    status, output = run(build('coop_vehicles', generated(fault)), case)
    assert status == CHECK_FAILED, output

def test_local_campaign_menu():
    import port_settings
    from xml.etree import ElementTree
    name, lines = next((name, lines) for name, lines in port_settings.settings_files().items()
                       if name.endswith(".gameplay_settings.xml"))
    screen = ElementTree.fromstring("\n".join(lines))
    assert read('port/assets/menus/ce/' + name).splitlines() == "\n".join(lines).splitlines()
    spinner, = screen.findall(".//widget[@setting='campaign.bigger_battles']")
    assert spinner.get('values') == 'off|2x|3x'
    widgets = {w.get('name'): w for w in screen.findall('widget')}
    bounds = sorted((int(r.get('y')), int(r.get('y')) + int(widgets[r.get('widget')].get('height')))
                    for r in screen.findall('.//child') if '/op_' in r.get('widget', '') and r.get('y'))
    assert bounds[-1][1] <= 350 and all(a[1] <= b[0] for a, b in zip(bounds, bounds[1:]))
    config = read('port/linux/src/port_config.c')
    assert r'"campaign.bigger_battles", _config_string, "\"off\""' in config
    assert '"campaign.bigger_battles", { "off", "2x", "3x", NULL }' in config


def test_campaign_timeslices(tmp_path):
    from test_hud_button_style import run_c
    actors = read('source/ai/actors.c')
    service = actors[actors.index('enum\n{', actors.index('/* Scaled campaign service')):
                     actors.index('static boolean actor_get_timeslice(')]
    run_c(tmp_path, r'''
#include <assert.h>
typedef int boolean;
enum { FALSE, TRUE, _actor_action_charge, _charge_goal_melee, _charge_goal_melee_leaping,
       _charge_goal_vehicle_strafing, _charge_goal_vehicle_ramming };
static struct { short last_highest_service_timer,current_highest_service_timer; boolean time_given_this_frame; }
    state, *ai_globals=&state;
static struct actor_datum {
    struct { short service_timer; boolean timeslice; } meta;
    struct { short action; struct { struct { short goal; } charge; } action_data; } state;
} actors[64];
#define actor_get(i) (&actors[i])
static short budget;
#define coop_enemies_scale() budget
''' + service + function(actors, 'actor_get_timeslice') + r'''
static void tick(short n) {
    short i;
    state.last_highest_service_timer=state.current_highest_service_timer;
    state.current_highest_service_timer=0;
    state.time_given_this_frame=FALSE;
    actor_timeslices_begin();
    for(i=0;i<n;i++) actor_get_timeslice(i);
    actor_timeslices_end();
}
int main(void) {
    short i;
    budget=1;
    for(i=0;i<64;i++) actors[i].meta.service_timer=15;
    tick(64);
    assert(actors[0].meta.timeslice && !actors[1].meta.timeslice && state.current_highest_service_timer==16);
    budget=3;
    tick(64);
    assert(!actors[0].meta.timeslice && actors[1].meta.timeslice && actors[3].meta.timeslice);
    assert(!actors[4].meta.timeslice && state.current_highest_service_timer==17);
    tick(0);
    assert(state.current_highest_service_timer==0);
    budget=2;
    for(i=0;i<4;i++) actors[i].meta.service_timer=15;
    actors[3].meta.service_timer=29;
    tick(4);
    assert(state.current_highest_service_timer==16);
    tick(4);
    assert(actors[2].meta.timeslice && actors[3].meta.timeslice);
    tick(0);
    budget=32;
    for(i=0;i<64;i++) actors[i].meta.service_timer=15;
    tick(64);
    assert(actor_timeslices.given==32 && state.current_highest_service_timer==16);
    tick(64);
    for(i=0;i<64;i++) assert(actors[i].meta.timeslice==(i>=32));
    return 0;
}
''')


def test_menu():
    import port_settings
    rows = port_settings.COOP_SETUP_SCREENS[0][3]
    names = [row[0] for row in rows]
    assert names[names.index('coop_extra_pickups') + 1] == 'coop_extra_vehicles'
    assert names[names.index('coop_extra_vehicles') + 1] == 'coop_enemies_multiplier'
    row = rows[names.index('coop_extra_vehicles')]
    assert row[2] == ['PER PLAYER', 'STATIC MULTIPLIER', 'NONE']
    assert row[3][0].replace('\\n', ' ') == (
        "Vehicles respawn after being driven a short distance based on the number of players: "
        "by two thirds the value of 'Per Player' for each player past the first.")
    assert '"network.coop_vehicles", _config_string' in read('port/linux/src/port_config.c')
    assert 'coop_vehicles_register(result, scenario_object);' in read('source/objects/objects.c')
