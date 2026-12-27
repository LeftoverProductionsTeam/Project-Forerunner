"""Guven's OpenCE 8ea7a71ad6 teammate names, adapted for Forerunner's Win64 bindings."""
import re
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import CHECK_FAILED, build, enum_with, function, mutated, read, run  # noqa: E402


def generated(fault=None):
    hud = read("source/interface/hud.c")
    keys = read("port/linux/src/xinput_sdl.c")
    table = keys[keys.index("static const char *const binding_settings["):]
    code = table[:table.index("\n};") + 3] + "\n"
    code += "\n".join(function(keys, name) for name in (
        "same_name", "halo_input_from_name", "bindings_read", "keyboard_alt_down", "input_held",
        "binding_held", "keyboard_action_down", "keyboard_bound_actions"))
    code += "\n" + enum_with(hud, "_player_names_none") + "\n"
    code += hud[hud.index("static boolean teammate_names_hidden"):hud.index("void hud_teammate_names_input")]
    code += "\n".join(function(hud, name) for name in (
        "hud_player_names_setting", "hud_teammate_names_input", "hud_draw_player_names"))
    return (("under_test.inc", mutated(code, *fault) if fault else code),
            ("halo_keyboard.h", read("port/linux/include/halo_keyboard.h")))


@pytest.mark.parametrize("case", ["toggle", "settings", "rebind", "spectator"])
def test_case(case):
    status, output = run(build("hud_teammate_names", generated()), case)
    assert status == 0, output


@pytest.mark.parametrize("fault, case", [
    (("was_down = down != 0;", "was_down = FALSE;"), "toggle"),
    (("gameplay && down", "down"), "toggle"),
    (("!ally && setting == _player_names_allies", "teammate_names_hidden"), "toggle"),
    (("!host_rules_player_names()", "FALSE"), "settings"),
])
def test_negative_control(fault, case):
    status, output = run(build("hud_teammate_names", generated(fault)), case)
    assert status == CHECK_FAILED, output


def test_key_and_label():
    keys = read("port/linux/src/xinput_sdl.c")
    actions = enum_with(read("port/linux/include/halo_keyboard.h"), "HALO_KEYBOARD_MOVE_FORWARD")
    names = [name.lower() for name in re.findall(r"^\tHALO_KEYBOARD_(\w+)", actions, re.M)]
    table = re.search(r"binding_settings\[.*?\n\{(.*?)\n\};", keys, re.S).group(1)
    assert re.findall(r'"controls\.(\w+)"', table) == names
    assert "hud_teammate_names_input(keyboard_action_down(&input, HALO_KEYBOARD_TEAMMATE_NAMES), gameplay)" in keys
    config = read("port/linux/src/port_config.c")
    assert r'"controls.teammate_names", _config_string, "\"Alt+H\"", "HALO_KEY_TEAMMATE_NAMES"' in config
    assert r'"controls.delta", _config_string, "\"F3\""' in config
    menus = read("port/linux/game/menu_functions.c")
    controls = re.search(r"\} const controls\[\] =\n\{(.*?)\n\};", menus, re.S).group(1)
    actions = re.findall(r'\{ "controls\.(\w+)", L"([^"]+)", 2 \}', controls)
    assert ("teammate_names", "TEAMMATE NAMES") in actions
    assert len(actions) <= int(re.search(r"#define CONTROL_ROWS (\d+)", menus).group(1))
