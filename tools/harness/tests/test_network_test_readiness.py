"""Debug launches use the game's real start and authoritative player APIs."""
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import CHECK_FAILED, build, function, mutated, read, run  # noqa: E402

TEST = 'port/linux/game/network_test.c'
MANAGER = 'source/networking/network_server_manager.c'
CLIENT = 'source/networking/network_client_manager.c'
CASES = ['host-delay', 'host-immediate', 'host-reset', 'host-local-solo', 'host-local-acknowledgement',
         'menu-regional-admission', 'client-transition', 'client-readiness', 'client-membership']
CONTROLS = {
    'host-too-early': ('client && network_game_client_get_state(client, NULL) == 2 &&', 'client &&', 'host-immediate'),
    'unpaused': ('network_game_server_pause_countdown(server, TRUE);',
                 'network_game_server_pause_countdown(server, FALSE);', 'host-delay'),
    'no-profile-gate': (' ||\n\t\tfilesystem_check_thread_is_active()', '', 'client-readiness'),
    'write-is-ack': ('network_test.player_added = all_added;',
                     'network_test.player_added = TRUE;', 'client-transition'),
    'menu-only': ('if (state != 2 && state != 3)', 'if (state != 2)', 'client-transition'),
    'host-unacknowledged': ('network_test_host_local_players_ready()', 'TRUE', 'host-local-acknowledgement'),
    'solo-before-add': ('!network_test.local && network_test.local_players <= 1',
                        'network_test.local_players <= 1', 'host-local-solo'),
}


def generated(control=None):
    test, manager, client = read(TEST), read(MANAGER), read(CLIENT)
    code = '\n'.join((function(client, 'network_game_client_has_local_player'),
                       function(manager, 'network_game_server_pause_countdown'),
                       function(manager, 'network_game_server_port_start_sent'),
                       function(test, 'network_test_join_players'),
                       function(test, 'network_test_host_local_players_ready'),
                       function(test, 'network_test_start_host_if_ready')))
    if control:
        before, after, _ = CONTROLS[control]
        code = mutated(code, before, after)
    return (('under_test.inc', code),)


@pytest.mark.parametrize('case', CASES)
def test_case(case):
    status, output = run(build('network_test_readiness', generated()), case)
    assert status == 0, output


@pytest.mark.parametrize('control', CONTROLS)
def test_negative_control(control):
    status, output = run(build('network_test_readiness', generated(control)), CONTROLS[control][2])
    assert status == CHECK_FAILED, f'{control} was not caught: {output}'


def test_update_calls_before_the_menu_gate():
    update = function(read(TEST), 'network_test_update')
    assert update.index('network_test_join_players(seconds);') < update.index('if (!main_menu_loaded')
    # Both the initial setup and the running setup timer enforce the start setting.
    assert update.count('network_test_start_host_if_ready();') == 2
    assert 'network_game_server_pause_countdown(global_network_game_server_get(), TRUE);' in update


def test_local_lobby_reads_selected_rules_on_first_frame():
    update = function(read(TEST), 'network_test_update')
    local = update[update.index('/* as Multiplayer > Split Screen'):update.index('platform_log("network test: a local game')]
    assert local.index('create_global_network_game_client()') < local.index('network_test_select_game(map);')
    assert local.index('network_test_select_game(map);') < local.index('ui_widget_load_by_name_or_tag(')
    select = function(read(TEST), 'network_test_select_game')
    assert select.index('gametype_files_read_game(') < select.index('network_game_server_change_game_variant(')
    assert select.index('network_game_server_change_game_variant(') < select.index('network_test.map_set = TRUE;')
    assert 'network_test_select_game(path);' in update
    assert update.index('network_test_setup_host(map);') < update.index('network_test_start_host_if_ready();')


@pytest.mark.parametrize('case, expected', [
    ('lan-private', 0), ('lan-public', 0), ('lan-mcc', 0), ('lan-no-client', 2), ('lan-no-server', 2),
    ('rotate', 0), ('long-rotation', 0), ('rotation-limits', 0), ('override', 0),
    ('classic', 0), ('mcc', 0), ('reject-map', 2),
    ('reject-coop', 2), ('missing', 2), ('invalid', 2),
])
def test_host_selection(case, expected):
    source = read(TEST)
    code = '\n'.join(function(source, name) for name in
                     ('network_test_rotation', 'network_test_map', 'network_test_map_path',
                      'network_test_variant', 'network_test_select_game', 'network_test_setup_host'))
    status, output = run(build('network_test_rules', (('under_test.inc', code),)), case)
    assert status == expected, output
    if case == 'override':
        assert 'game 1 score override 50 -> 5' in output
    if case == 'long-rotation':
        assert 'score override' not in output


def test_membership_query_available_to_native_builds():
    source = read(CLIENT)
    query = source.index('boolean network_game_client_has_local_player(')
    browser_start = source.rfind('#ifdef HALO_BROWSER', 0, query)
    assert browser_start < source.rfind('#endif', 0, query)
