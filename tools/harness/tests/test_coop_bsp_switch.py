"""Real BSP load/recovery and player reconnect code; cache IO and physics are fixture boundaries."""
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import CHECK_FAILED, build, constant, enum_with, function, mutated, read, run, structure


def test_vehicle_rescue_option():
    """Keep the host control, shipped layout and capability declaration together."""
    from xml.etree import ElementTree
    import port_settings

    key = 'main_menu.multiplayer_type_select.server_settings.xml'
    xml = '\n'.join(port_settings.multiplayer_files()[key])
    assert xml.splitlines() == read('port/assets/menus/ce/' + key).splitlines()
    widgets = {w.get('name'): w for w in ElementTree.fromstring(xml).iter('widget')}
    base = 'main_menu/multiplayer_type_select/server_settings/coop_options/'
    rows = widgets[base + 'coop_options_menu'].findall('child')
    assert sum(r.get('widget') == base + 'op_coop_vehicle_rescue' for r in rows) == 1
    bottom = 0
    for row in rows:
        if row.get('widget') == base + 'coop_options_button_bar':
            continue
        y = int(row.get('y'))
        assert y >= bottom
        bottom = y + int(widgets[row.get('widget')].get('height'))
    assert bottom <= int(widgets[base + 'coop_options_help'].get('top'))
    assert '"network.coop_vehicle_rescue", _config_boolean, "false"' in read('port/linux/src/port_config.c')
    assert '"network.coop_vehicle_rescue", { "true", "false" }' in read('port/linux/game/menu_functions.c')
    assert '"network.coop_vehicle_rescue", "CE campaign host only, default false' in read('port/linux/src/server_mode.c')


def generated(fault=None):
    players = read('source/game/players.c')
    reconnect = function(players, 'players_reconnect_to_structure_bsp')
    tick_rate = constant(read('source/cseries/cseries.h'), 'TICKS_PER_SECOND')
    rescue_timeout = next(line for line in players.splitlines() if line.startswith('#define COOP_STRANDED_TICKS '))
    rescue = f'#define TICKS_PER_SECOND {tick_rate}\n{rescue_timeout}\n' + function(players, 'players_coop_rescue_stranded')
    if fault == 'destination':
        reconnect = mutated(reconnect,
                            'bsp_switch->destination_structure_bsp_index != global_structure_bsp_index',
                            'FALSE')
    object_source = read('source/objects/objects.c')
    objects = '\n'.join(function(object_source, name) for name in (
        'object_pvs_clear', 'objects_clear_activating_cluster', 'objects_disconnect_from_structure_bsp'))
    if fault == 'activation':
        objects = mutated(objects, '\t\tobject_pvs_clear();', '\t\t;')
    mcc_cache = read('port/linux/game/mcc_cache.c')
    cache = read('source/cache/cache_files.c')
    cache_header = read('source/cache/cache_files.h')
    bsp_limits = [('MCC_SCENARIO_NETGAME_EQUIPMENT_MAXIMUM', 'port/linux/game/mcc_cache_format.h'),
                  ('MAXIMUM_SURFACES_PER_STRUCTURE', 'source/render/render.h')]
    bsp_verifier = function(read('source/structures/structure_bsp_definitions.c'), 'structure_bsp_port_verify')
    breakables = read('source/physics/breakable_surfaces.c')
    breakables_header = read('source/physics/breakable_surfaces.h')
    coop = read('port/linux/game/network_coop.c')
    network = read('port/linux/game/network_distributed.c')
    damage = read('port/linux/game/network_damage.c')
    return (
        ('device_groups.inc', structure(coop, 'distributed_coop_device_group') + '\n' +
                              coop[coop.index('#define MAXIMUM_DEVICE_GROUPS_PER_MESSAGE'):coop.index('/* one bit per scenario object name')] +
                              coop[coop.index('/* host: each device group as last sent'):coop.index('} host_devices;')+len('} host_devices;')]),
        ('group_send.inc', function(coop, 'host_send_device_groups')),
        ('device_states.inc', coop[coop.index('struct distributed_coop_device_state\n'):
                                   coop.index('/* host: the structure BSP each client')]),
        ('device_send.inc', function(coop, 'device_state_connected') + '\n' + function(coop, 'host_send_device_states')),
        ('scene_edits.inc', coop[coop.index('static struct', coop.index('/* host: where each scenery')):
                                 coop.index('/* host: how each object looked')]),
        ('bsp_capacity.inc', enum_with(read('source/structures/structures.h'), 'MAXIMUM_CLUSTERS_PER_STRUCTURE')),
        ('mcc_bsp.inc', structure(read('port/linux/game/mcc_cache_format.h'), 'mcc_cache_bsp') + '\n' +
         '\n'.join(function(mcc_cache, name) for name in
                   ('mcc_runtime_linked_bsp_limit', 'mcc_cache_bsp_reference', 'mcc_cache_bsp_header_fits', 'mcc_cache_runtime_bsps_checked', 'mcc_cache_bsp_reference_checked',
                    'mcc_cache_bsp_resident_address', 'mcc_cache_bsp_bit', 'mcc_cache_bsp_pinned', 'mcc_cache_bsp_in_use',
                    'mcc_cache_bsp_set_active', 'mcc_cache_has_simulation_bsp_holds', 'mcc_cache_bsp_keep_two_neighbors', 'mcc_cache_bsp_retained_slot',
                    'mcc_cache_bsp_overlap_end', 'mcc_cache_bsp_overlap_held_end', 'mcc_cache_bsp_address_with_neighbors', 'mcc_cache_bsp_prepare_address',
                    'mcc_cache_bsp_release', 'mcc_cache_remove_retained_slot', 'mcc_cache_bsp_set_in_use',
                    'mcc_cache_bsp_resident_structure', 'mcc_cache_bsp_retained_structure', 'mcc_cache_bsp_load', 'mcc_cache_bsp_retain',
                    'mcc_cache_bsp_discard_prepared', 'mcc_cache_bsp_visible', 'mcc_cache_bsp_preview', 'mcc_cache_bsp_unload')) + '\n' +
         enum_with(cache_header, '_scenario_bsp_prepare_deferred') + '\n' +
         structure(cache_header, 'scenario_bsp_prepared') + '\n' +
         function(read('source/scenario/scenario.c'), 'scenario_uses_regional_gameplay') + '\n' +
         '\n'.join(function(cache, name) for name in ('scenario_structure_bsp_reference_is_valid',
             'scenario_structure_bsp_prepare', 'scenario_structure_bsp_activate_prepared',
             'cache_files_unbind_mcc_bsp', 'scenario_structure_bsp_retain'))),
        ('object_cluster_keys.inc', structure(read('source/structures/cluster_partitions.h'), 'cluster_partition') + '\n' +
         '\n'.join(function(read('source/structures/cluster_partitions.c'), name) for name in (
            'cluster_partition_key', 'cluster_partition_local_cluster', 'cluster_partition_get_first_reference',
            'cluster_partition_get_next_cluster', 'cluster_partition_get_first_cluster',
            'cluster_partition_reference_bsp',
            'cluster_partition_get_next_datum_in_bsp', 'cluster_partition_get_next_datum',
            'cluster_partition_get_first_datum_in_bsp', 'cluster_partition_get_first_datum'))),
        ('regional_object_search.inc',
         '\n'.join(function(read('source/structures/structures.c'), name) for name in (
             'structure_clusters_in_sphere_recursive', 'structure_bsp_clusters_in_sphere')) + '\n' +
         '\n'.join(function(read('source/objects/objects.c'), name) for name in (
             'objects_in_bsp_clusters', 'objects_in_bsp_sphere'))),
        ('bsp_limits.inc', '\n'.join(f'#define {name} {constant(read(path), name)}' for name, path in bsp_limits) +
         '\n' + bsp_verifier.replace('structure_bsp_port_verify', 'native_bsp_limits', 1)),
        ('surface_breaks.inc',
         enum_with(breakables_header, 'MAXIMUM_BREAKABLE_SURFACES_PER_MAP') + '\n' +
         structure(breakables_header, 'structure_breakable_surface') + '\n' +
         structure(breakables_header, 'breakable_surface_datum') + '\n' +
         structure(breakables, 'breakable_surface_globals') + '\n' +
         structure(coop, 'distributed_coop_event') + '\n' +
         'static struct breakable_surface_globals surface_state, *globals = &surface_state;\n' +
         'static struct distributed_coop_event sent_surfaces[16];\n' +
         'static struct distributed_coop_event *event_new(byte kind)\n'
         '{ CHECK(kind == _coop_event_surface_broken && surface_events < 16, "invalid fracture event");'
         ' CHECK(coop_events.count < MAXIMUM_QUEUED_EVENTS, "fracture refresh exceeded shared event capacity");'
         ' coop_events.count++; return &sent_surfaces[surface_events++]; }\n' +
         function(read('source/scenario/scenario.c'), 'scenario_structure_bsp_try_and_get') + '\n' +
         '\n'.join(function(breakables, name) for name in (
             'breakable_surface_indices_valid', 'breakable_surface_extant_in_bsp', 'breakable_surface_flags_in_bsp',
             'breakable_surface_port_break')) + '\n' +
         '\n'.join(function(coop, name) for name in (
             'network_coop_note_surface_broken', 'host_send_broken_surfaces')) + '\n' +
         '\n'.join(function(breakables, name) for name in (
             'breakable_surface_finish_fracture', 'breakable_surface_damage_in_bsp',
             'breakable_surface_damage_area_of_effect_in_bsp'))),
        ('regional_area_damage.inc', f"#define MAXIMUM_AREA_OF_EFFECT_NESTING {constant(read('source/objects/damage.c'), 'MAXIMUM_AREA_OF_EFFECT_NESTING')}" + '\n' +
         function(read('source/objects/damage.c'), 'area_of_effect_cause_damage_in_bsp')),
        ('regional_room.inc', function(coop, 'network_regional_bsp_room_ready')),
        ('bsp_terrain.inc', '\n'.join(function(read('source/physics/collisions.c'), name) for name in (
            'collision_vector_bsp_flags', 'collision_structure_bsp_line_clear'))),
        ('objects.inc', objects),
        ('item_structure_support.inc', '\n'.join(function(read('source/items/items.c'), name)
            for name in ('item_rested_surface_index', 'item_rested_surface', 'item_recheck_support'))),
        ('bsp_activation.inc', function(read('source/objects/objects.c'), 'objects_update_cluster_activation')),
        ('object_reconnect.inc', function(read('source/objects/objects.c'), 'object_reconnect_to_map_internal')),
        ('switch_type.inc', structure(read('source/scenario/scenario_definitions.h'), 'scenario_bsp_switch_trigger_volume')),
        ('regional_start.inc', '\n'.join(function(players, name) for name in
            ('player_starting_location_in_bsp', 'player_starting_location_in_active_bsp'))),
        ('regional_scenery.inc', function(read('source/objects/object_types.c'), 'object_placement_active_in_bsp')),
        ('regional_equipment.inc', enum_with(read('source/game/game_engine.c'), 'REGIONAL_STATIC_OBJECT_TYPES') +
         '\n' + '\n'.join(function(read('source/game/game_engine.c'), name) for name in
            ('game_engine_equipment_item_at_pad', 'game_engine_stocked_equipment_home',
             'game_engine_equipment_item_parked', 'game_engine_vehicle_empty',
             'game_engine_set_regional_object_bsp', 'game_engine_record_regional_object',
             'game_engine_object_recorded_bsp',
             'game_engine_object_parked', 'game_engine_object_parked_for_unit',
             'game_engine_item_respawn_seconds', 'game_engine_update_item_spawn_in_bsp', 'game_engine_update_item_spawn')) + '\n' +
         function(read('source/objects/objects.c'), 'object_simulation_is_parked') + '\n' +
         function(read('source/objects/objects.c'), 'object_transfer_regional_projectile')),
        ('world_effects.inc', enum_with(read('source/effects/effects.c'), '_effect_port_fixed_bsp_bit') + '\n' +
         '\n'.join(function(read('source/effects/effects.c'), name) for name in (
             'effect_fixed_bsp', 'effect_fixed_bsp_is_current', 'effect_bind_world_bsp'))),
        ('regional_action.inc', function(players, 'player_action_target_in_region')),
        ('regional_trigger.inc', function(read('source/scenario/scenario.c'), 'scenario_trigger_volume_test_object')),
        ('projectile_seam.inc',
         function(read('source/math/real_math.c'), 'vector_clip_to_rectangle3d') + '\n' +
         function(read('source/scenario/scenario.c'), 'scenario_trigger_volume_clip_segment') + '\n' +
         function(read('source/items/projectiles.c'), 'projectile_target_in_region') + '\n' +
         function(read('source/items/projectiles.c'), 'projectile_trace_seam_ray') + '\n' +
         function(read('source/items/projectiles.c'), 'projectile_trace_resident_seam') + '\n' +
         function(read('source/items/projectiles.c'), 'projectile_trace_seam_edges')),
        ('device_touch.inc', function(read('source/devices/devices.c'), 'device_touched')),
        ('netgame_flags.inc', enum_with(read('source/scenario/scenario_definitions.h'),
             '_netgame_flag_teleporter_source') + '\n' +
         '\n'.join(function(read('source/game/game_engine.c'), name)
            for name in ('find_netgame_flags_in_structure', 'find_netgame_flags', 'game_engine_find_teleporter'))),
        ('vehicle_rescue.inc', '\n'.join(function(players, name) for name in (
            'players_coop_own_vehicle', 'players_coop_vehicle_fits', 'players_coop_bring_vehicle', 'players_extraction_deployment_commit'))),
        ('players.inc', structure(read('source/game/players.h'), 'players_bsp_crossing_clearance') + '\n' +
         '\n'.join(function(players, name) for name in (
            'players_coop_live_body', 'player_teleport_with_policy', 'player_teleport', 'players_coop_teleport_stacked', 'is_player_in_trigger',
            'player_teleport_on_bsp_switch', 'players_cancel_bsp_switch_gather',
            'players_regional_crossing_active', 'player_in_bsp_switch_volume', 'players_coop_bsp_switch_trigger',
            'continuous_bsp_route_contains', 'player_bsp_continuous_route_contains', 'players_position_crosses_bsp_route',
            'player_bsp_crossing_root',
            'players_occupied_regional_bsps', 'players_update_regional_bsp_holds', 'players_coop_pending_continuous_bsp_switch', 'player_root_bsp_contacts',
            'player_root_destination_blocker',
            'players_capture_bsp_crossing_clearance', 'player_root_bsp_crossing_failure', 'players_continuous_bsp_crossing_valid',
            'players_coop_can_activate_structure_bsp',
            'players_vehicle_has_living_rider', 'players_coop_vehicle_passenger_crossing_bsp')) + '\n' + reconnect + '\n' + rescue),
        ('region_location.inc', '\n'.join(function(read('source/scenario/scenario.c'), name) for name in
            ('scenario_location_in_bsp_tree', 'scenario_location_from_point_in_structure',
             'scenario_structure_bsp_contains_point',
             'scenario_structure_bsp_contains_placement'))),
        ('loader.inc', function(read('source/scenario/scenario.c'), 'scenario_switch_structure_bsp')),
        ('scripted_bsp.inc', function(read('source/hs/hs.c'), 'scenario_switch_structure_bsp_evaluate')),
        ('queue_bsp_switch.inc', '\n'.join(function(players, name) for name in
            ('player_report_regional_crossing', 'player_transfer_regional_root', 'player_queue_structure_bsp_switch'))),
        ('coop_admission.inc', '\n'.join(line for line in players.splitlines() if line.startswith(
            ('#define COOP_BSP_SWITCH_SETTLE_TICKS ', '#define COOP_BSP_SWITCH_WAIT_TICKS '))) + '\n' +
            '\n'.join(function(players, name) for name in ('players_coop_bsp_switch_ready',
                'players_coop_host_alive', 'players_coop_queue_bsp_switch'))),
        ('queue_regional_bsp_switch.inc', function(players, 'players_queue_regional_bsp_switch')),
        ('majority_bsp_vote.inc', '\n'.join(function(players, name) for name in
            ('players_coop_bsp_switch_majority', 'players_coop_finish_bsp_switch'))),
        ('bsp_wire.inc', enum_with(network, 'DISTRIBUTED_INDEPENDENT_BSP_HANDOFF') + '\n' +
            structure(network, 'distributed_structure_bsp')),
        ('bsp_receive.inc', network[network.index('struct distributed_regional_position\n'):network.index('struct distributed_statistics_message\n')] +
            '\n'.join(function(read('source/main/main.c'), name) for name in
            ('main_switch_structure_bsp', 'main_sync_structure_bsp', 'main_switch_to_structure_bsp_private')) +
            '\n' + structure(network, 'distributed_structure_bsp_message') +
            '\n' + '\n'.join(function(network, name) for name in
                            ('distributed_point_valid', 'distributed_bsp_world_ready', 'distributed_can_apply_bsp_snapshot',
                             'distributed_handle_regional_positions', 'distributed_handle_inventory_snapshot',
                             'distributed_handle_actor_states', 'distributed_handle_bsp_world_snapshot',
                             'distributed_handle_structure_bsp', 'distributed_handle_unit_states',
                             'distributed_queue_bsp_handoff', 'distributed_send_structure_bsp_ack',
                             'distributed_combat_sample_matches_bsp',
                             'distributed_machine_replication_bsp', 'distributed_machine_replication_bsp_matches',
                             'distributed_hit_report_matches_structure_bsp', 'distributed_handle_structure_bsp_ack',
                             'distributed_machine_replication_bsp_acknowledged', 'distributed_send_independent_structure_bsp',
                             'distributed_send_structure_bsp'))),
        ('bsp_object_lifecycle.inc', function(network, 'distributed_send_all_statistics') + '\n' +
            function(network, 'distributed_finish_client_ready') + '\n' +
            function(network, 'distributed_handle_client_ready') + '\n' + '\n'.join(
            function(read('port/linux/game/network_objects.c'), name) for name in
            ('distributed_flush_regional_changes', 'distributed_host_send_regional_objects'))),
        ('bsp_sight.inc', structure(damage, 'distributed_sight_context') + '\n' +
            '\n'.join(function(damage, name) for name in ('distributed_sight_trace',
                'distributed_report_terrain_clear', 'distributed_report_sight_clear', 'distributed_sight_test'))),
        ('bsp_damage_owner.inc', '\n'.join(function(coop, name) for name in (
            'network_coop_player_authoritative_bsp', 'network_coop_acknowledge_player_bsp',
            'network_coop_player_has_structure_bsp')).replace(
                'network_coop_player_authoritative_bsp', 'runtime_network_coop_player_authoritative_bsp').replace(
                'network_coop_player_has_structure_bsp', 'runtime_network_coop_player_has_structure_bsp')),
        ('bsp_damage_delivery.inc', '\n'.join(function(damage, name) for name in (
            'distributed_regional_damage_event_goes_to', 'distributed_send_kill_batch', 'distributed_send_kills_reliably'))),
        ('bsp_damage_history.inc', '\n'.join(structure(damage, name) for name in (
            'damage_sight', 'damage_history_tick', 'damage_trail_point', 'damage_bsp_visit')) + '\n' +
         'static struct damage_history_tick damage_history[TARGET_HISTORY_TICKS];\n' +
         'static struct damage_trail_point damage_trails[MAXIMUM_TRACKED_PLAYERS][PLAYER_TRAIL_POINTS];\n' +
         'static struct damage_bsp_visit damage_bsp_visits[MAXIMUM_TRACKED_PLAYERS];\n' +
         'static struct {long time;} damage_fire_origins[MAXIMUM_TRACKED_PLAYERS];\n' +
         function(damage, 'distributed_note_damage_visit') + '\n' +
         function(damage, 'distributed_player_damage_sample_matches_bsp') + '\n' +
         function(damage, 'distributed_sight_at')),
        ('bsp_actor_controls.inc', '\n'.join(function(read('port/linux/game/network_actors.c'), name)
            for name in ('client_actor_release', 'network_actors_client_bsp_changed'))),
        ('bsp_world_state.inc', '\n'.join(function(read('port/linux/game/network_objects.c'), name) for name in
            ('objects_client_reset_own_vehicle_history', 'network_objects_client_bsp_changed')) + '\n' +
         '\n'.join(function(read('port/linux/game/network_coop.c'), name) for name in
                  ('network_coop_expect_player_bsp', 'network_coop_note_player_structure_bsp', 'network_coop_clear_structure_bsp_acknowledgments'))),
    )


@pytest.mark.parametrize('case', [
    'regional-inventory-boundary',
    'host-superseded', 'regional-host-superseded', 'regional-late-join', 'regional-ready-retry', 'independent-bsp-delivery', 'independent-object-lifetimes', 'independent-arrival-retry', 'independent-combat-history', 'independent-combat-sight', 'independent-damage-delivery', 'host-refused-neighbor', 'host-snapshot-before-load', 'regional-snapshot-reorder', 'host-snapshot-after-rollback', 'host-actor-snapshot-boundary', 'host-object-snapshot-boundary', 'campaign-scene-edit', 'campaign-device-restore', 'campaign-group-restore', 'regional-hit-boundary', 'reference-refused', 'mcc-reference-refused', 'load-refused',
    'verify-refused', 'split-refused', 'reverse-refused',
    'mcc-map-geometry-preflight', 'mcc-neighbor-geometry', 'mcc-neighbor-visibility', 'mcc-neighbor-truncated', 'mcc-neighbor-range',
    'mcc-prepare-space-above', 'mcc-prepare-space-below', 'mcc-prepare-cold-crossing', 'mcc-prepare-cold-regional-clearance', 'mcc-prepare-cold-vehicle-clearance',
    'mcc-prepare-preview', 'mcc-prepare-listen-frame', 'mcc-prepare-occupied-preview', 'mcc-prepare-success', 'mcc-prepare-relocated', 'mcc-prepare-fractures', 'mcc-prepare-terrain-sight', 'mcc-prepare-crossing',
    'mcc-prepare-regional-crossing', 'mcc-prepare-three-regions', 'mcc-prepare-fourth-region', 'mcc-prepare-occupied-regions', 'mcc-prepare-evict', 'mcc-prepare-refused', 'mcc-prepare-limits', 'mcc-prepare-overlap',
    'scripted-selection', 'qualified-object-clusters', 'regional-local-room', 'regional-preview-admission', 'independent-host-crossing', 'duplicate-rider-crossing', 'shared-rider-crossing', 'pool-deployment', 'regional-source-ownership', 'regional-teleporters', 'regional-starts', 'regional-scenery', 'regional-equipment', 'regional-loose-objects', 'regional-bodies', 'regional-projectiles', 'regional-actions', 'regional-triggers', 'regional-devices', 'regional-environment', 'overlapping-coop-routes', 'majority-overlapping-routes', 'coop-admission', 'crossing-ownership',
    'forward', 'reverse', 'split-forward', 'same-vehicle', 'restore-refused', 'retry-refused',
    'connected-vehicles', 'connected-reverse', 'connected-foot', 'connected-offset-seats',
    'connected-stranded', 'connected-stranded-host', 'connected-unrelated', 'connected-ai-passenger',
    'connected-parallel-vehicles', 'connected-parallel-foot', 'connected-parallel-marked',
    'connected-parallel-other-destination', 'connected-parallel-other-source',
    'no-pending', 'negative-pending', 'past-end-pending', 'crossing-root-trigger',
    'activation-cluster', 'activation-object', 'activation-destination', 'item-rested-surface-bsp',
    'crowded-stranded', 'crowded-solid',
    'crowded-inside', 'crowded-operation', 'crowded-enemy', 'rescue-crowded', 'rescue-solid', 'rescue-replaced', 'rescue-owner', 'rescue-bsp',
    'rescue-quit', 'rescue-dead', 'rescue-foreign',
    'vehicle-rescue', 'vehicle-gather', 'vehicle-rollback', 'vehicle-blocked', 'vehicle-exclusions',
])
def test_bsp_reconnect(case):
    status, output = run(build('coop_bsp_switch', generated()), case)
    assert status == 0, output


def test_destination_negative_control():
    status, output = run(build('coop_bsp_switch', generated('destination')), 'load-refused')
    assert status == CHECK_FAILED, output


def test_stale_activation_negative_control():
    status, output = run(build('coop_bsp_switch', generated('activation')), 'activation-cluster')
    assert status == CHECK_FAILED, output
