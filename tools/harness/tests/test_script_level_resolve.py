"""Scripted campaign destinations stay within their map family and MCC package."""
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import build, function, read, run


@pytest.mark.parametrize("case", ["mcc", "mcc-path", "mcc-foreign-path", "mcc-missing", "mcc-multiplayer",
                                  "ce", "ce-missing", "xbox", "empty", "long", "small-buffer", "transitions", "recover", "stock-credit"])
def test_destination(case):
    main = read("source/main/main.c")
    code = read("port/linux/src/campaign_levels.h")
    code += "\n" + function(read("port/linux/game/mcc_main.c"), "mcc_main_script_level_resolve")
    code += "\n" + function(main, "main_script_level_resolve")
    code += "\n" + function(main, "main_get_solo_level_from_name")
    for name in ("main_script_map_name_clear", "main_won_map", "main_script_map_name",
                 "main_lost_map", "main_reset_map", "main_revert_map"):
        code += "\n" + function(main, name)
    status, output = run(build("script_level_resolve", (("under_test.inc", code),)), case)
    assert status == 0, output
