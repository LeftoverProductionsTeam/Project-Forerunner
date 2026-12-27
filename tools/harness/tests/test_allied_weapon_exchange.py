"""Exercise the campaign offer and the two-weapon transfer with native functions."""
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import build, function, read, run


@pytest.mark.parametrize('case', [
    'enabled', 'same-type', 'disabled', 'client', 'enemy', 'space', 'wall', 'incompatible',
    'seated', 'busy', 'duplicate', 'managed', 'region', 'human-player', 'stale',
    'competitive', 'cutscene', 'empty', 'spent', 'objective', 'poses', 'replica', 'no-pose', 'second-magazine',
])
def test_allied_weapon_exchange(case):
    units = read('source/units/units.c')
    players = read('source/game/players.c')
    functions = '\n'.join(function(units, name) for name in (
        'unit_exchange_class_label', 'unit_exchange_animation_label', 'unit_exchange_label',
        'unit_can_use_weapon_for_seat', 'unit_can_use_weapon', 'unit_weapon_tradeable',
        'unit_store_weapon_in_slot', 'unit_can_exchange_held_weapons',
        'unit_exchange_held_weapons',
    ))
    functions += '\n' + '\n'.join(function(players, name) for name in (
        'player_allied_weapon_offer', 'player_handle_weapon_swap',
    ))
    status, output = run(build('allied_weapon_exchange', (('exchange.inc', functions),)), case)
    assert status == 0, output


def test_exchange_profile():
    from xml.etree import ElementTree
    import port_settings

    name, lines = next((k, v) for k, v in port_settings.settings_files().items()
                       if k.endswith(".gameplay_settings.xml"))
    menu = read('port/assets/menus/ce/' + name)
    assert menu == '\n'.join(lines)
    widget, = ElementTree.fromstring(menu).findall(".//widget[@setting='network.coop_allied_weapon_exchange']")
    assert widget.get("values") == "true|false"
    assert '"network.coop_allied_weapon_exchange", _config_boolean, "false"' in read('port/linux/src/port_config.c')
