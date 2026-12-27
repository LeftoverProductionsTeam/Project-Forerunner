"""Campaign endings queue menu return and keep playable stock and pack credits.

Adapted from chestahh, OpenCE PR #964, AGPL-3.0-or-later
https://github.com/OpenCommunityEdition/OpenCE/pull/964
https://github.com/OpenCommunityEdition/OpenCE/commit/0597c7d0527b1dff4bf65402ecd756aecd2654d3
"""

import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import build, function, read, run  # noqa: E402


@pytest.mark.parametrize("case", [
    "xbox", "ce", "mcc", "advance", "scripted", "playlist", "coop",
    "coop-scripted", "dedicated", "dedicated-scripted",
    "credits", "pack", "decoder-failure", "intro", "replaced",
])
def test_campaign_credits(case):
    main = read("source/main/main.c")
    code = "\n".join((
        function(main, "main_script_map_name_clear"),
        function(main, "main_goto_main_menu"),
        function(main, "main_set_map_name"),
        function(main, "main_disallow_persistent_storage"),
        function(read("port/linux/game/mcc_main.c"), "mcc_main_map_completed"),
        function(read("source/interface/attract_mode.c"), "game_end_credits_start"),
        function(main, "main_roll_credits"),
        function(main, "main_menu_load"),
        function(read("source/interface/ui_widget.c"), "ui_set_next_level"),
        function(main, "main_won_map_private"),
    ))
    status, output = run(build("campaign_credits", (("under_test.inc", code),)), case)
    assert status == 0, output
