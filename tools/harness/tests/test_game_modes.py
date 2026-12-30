"""OpenCE's gametypes: options' defaults and range, Hardcore's restore of a killer, the modes a gametype allows,
Infection's round and state, Gun Game's weapons (port/linux/game/game_modes.c, infection.c, gun_game.c)."""
import re
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import CHECK_FAILED, build, constant, enum_with, function, mutated, read, run, structure


def generated(fault=None):
    engine = read('source/game/game_engine.h')
    network = read('port/linux/game/network_infection.h')
    enums = '\n'.join([
        enum_with(engine, 'game_engine_none = 0'), enum_with(engine, '_loadout_weapon_none = 0'),
        enum_with(engine, '_variant_vehicle_warthog = 0'), enum_with(engine, '_game_mode_none = 0'),
        enum_with(engine, '_gun_game_order_strongest_first = 0'),
        enum_with(network, '_distributed_infection_waiting = 0'),
        enum_with(network, '_distributed_infection_role_none = 0')]) + '\n'
    structures = '\n'.join([
        structure(engine, 'universal_variant'), 'union game_engine_variant { long data[6]; };',
        structure(engine, 'game_variant').replace('wchar_t', 'unsigned short'),
        structure(engine, 'game_variant_options'),
        structure(network, 'distributed_infection_player'), structure(network, 'distributed_infection_state')]) + '\n'
    modes = read('port/linux/game/game_modes.c')
    infection = read('port/linux/game/infection.c')
    gun_game = read('port/linux/game/gun_game.c')
    slayer = read('source/game/game_engine_slayer.c')
    defaults = re.search(r'/\* Infection\'s options when a gametype has none.*?\};', modes, re.S).group(0)
    order = re.search(r'static byte const gun_game_strongest_first\[\] =.*?\};', gun_game, re.S).group(0)
    code = '\n'.join([
        defaults, function(modes, 'game_modes_option'), function(modes, 'game_modes_options_default'),
        function(modes, 'game_modes_options_sanitize'), function(modes, 'game_modes_player_killed'),
        function(modes, 'game_modes_variant_mode'),
        *(f"#define {name} {constant(read('port/linux/game/game_modes.h'), name)}"
          for name in ('GAME_MODES_KIND_HARDCORE', 'GAME_MODES_KIND_EXTRACTION')),
        function(modes, 'game_modes_kind'), function(modes, 'game_modes_kind_name'),
        function(infection, 'infection_round_result'), function(infection, 'infection_objective_result'),
        function(infection, 'infection_state_valid'),
        *(function(infection, name) for name in (
            'infection_player_identity', 'infection_player', 'infection_player_added',
            'infection_player_killed_player', 'infection_finish', 'infection_get_player_score',
            'infection_did_player_win', 'infection_write_network_state', 'infection_read_network_state')),
        '#define HALO_GAME_BROWSER 1',
        *(function(read('source/game/game_engine.c'), 'game_engine_' + op + '_network_state')
          for op in ('write', 'read')), '#undef HALO_GAME_BROWSER', order,
        '#define GUN_GAME_MAXIMUM_LEVELS NUMBEROF(gun_game_strongest_first)',
        function(gun_game, 'gun_game_levels_build'),
        function(slayer, 'slayer_engine_adjust_score'), function(slayer, 'game_engine_slayer_adjust_score'),
        function(slayer, 'slayer_get_score'), function(slayer, 'slayer_player_update'),
        function(gun_game, 'gun_game_initialize_for_new_map'),
        function(slayer, 'slayer_engine_player_killed_player'),
        function(gun_game, 'gun_game_player_level'), function(gun_game, 'gun_game_player_killed_player'),
        function(gun_game, 'gun_game_weapon_empty'),
        *(function(gun_game, name) for name in ('gun_game_weapon_owned', 'gun_game_delete_weapons', 'gun_game_equip', 'gun_game_postspawn',
                                                'gun_game_player_update_each_tick', 'gun_game_allow_pick_up'))])
    if fault:
        code = mutated(code, *fault)
    return (('enums.inc', enums), ('structures.inc', structures), ('under_test.inc', code))


CASES = ['options_default', 'hardcore_restore', 'hardcore_no_restore', 'sanitize_defaults', 'sanitize_range',
         'sanitize_keeps', 'variant_mode', 'round_result', 'infection_finish', 'infection_wire', 'mode_envelope', 'state_valid', 'gun_game_order', 'gun_game_missing',
         'gun_game_random', 'gun_game_victory', 'gun_game_short_victory', 'gun_game_kills', 'gun_game_demotion', 'gun_game_inventory', 'gun_game_retry', 'gun_game_ammunition',
         'kind', 'kind_untrusted']


@pytest.mark.parametrize('case', CASES)
def test_case(case):
    status, output = run(build('game_modes', generated()), case)
    assert status == 0, output


@pytest.mark.parametrize('fault,case', [
    (('!= FALSE;\n\tcsmemset(options->reserved, 0,', '!= FALSE;\n\tcsmemset(options->reserved, 1,'), 'sanitize_range'),
    (('unit->object.shield_vitality < 1.0f', 'TRUE'), 'hardcore_restore'),
    (('friendly_fire ||\n', ''), 'hardcore_no_restore'),
    (('return variant->universal_variant.teams ? _game_mode_infection', 'return 1 ? _game_mode_infection'),
     'variant_mode'),
    (('if (!humans)\n\t\treturn 1;', 'if (!humans)\n\t\treturn NONE;'), 'round_result'),
    (('state->revision < revision ||', ''), 'state_valid'),
    (('player->reserved[0] || player->reserved[1] || player->reserved[2]', 'player->reserved[0]'), 'state_valid'),
    (('if (game_engine_loadout_weapon_definition(weapon) != NONE)', 'if (TRUE)'), 'gun_game_missing'),
    (('&& !network_game_distributed_client()', ''), 'gun_game_random'),
    (('game_variant_options_get()->gun_game_melee_demotes &&', ''), 'gun_game_demotion'),
    (('network_game_distributed_client() || !VALID_INDEX(slot,', '!VALID_INDEX(slot,'), 'gun_game_inventory'),
    (('|| weapon->weapon.magazines[magazine].rounds_total > 0', ''), 'gun_game_ammunition'),
    (('if (current == NONE && VALID_INDEX(unit->unit.desired_weapon_index, MAXIMUM_WEAPONS_PER_UNIT))',
      'if (FALSE)'), 'gun_game_inventory'),
    (('if (current != NONE && gun_game_weapon_owned(current,', 'if (current == NONE) return; if (gun_game_weapon_owned(current,'),
     'gun_game_retry'),
    (('weapon->object.owner_player_index == player_index &&', ''), 'gun_game_inventory'),
    (('weapon->object.parent_object_index == unit_index', 'TRUE'), 'gun_game_inventory'),
    (('score_to_win = gun_game.level_count;', 'score_to_win = GUN_GAME_MAXIMUM_LEVELS;'), 'gun_game_short_victory'),
    (('!network_game_distributed_client() && !extraction_owns_map()', '!extraction_owns_map()'), 'gun_game_victory'),
    (('game_engine_index == game_engine_slayer && mode > _game_mode_none', 'mode > _game_mode_none'),
     'kind_untrusted'),
    (('if (!hardcore || game_engine_index', 'if (game_engine_index'), 'kind_untrusted'),
])
def test_negative_control(fault, case):
    status, output = run(build('game_modes', generated(fault)), case)
    assert status == CHECK_FAILED, output
