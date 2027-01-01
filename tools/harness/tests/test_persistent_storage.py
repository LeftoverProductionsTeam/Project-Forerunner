# Adapted from OpenCE #900, chestahh b626e9910b (AGPL-3.0).
"""Looking for a campaign save must leave saves from other builds intact."""

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import build, function, read, run  # noqa: E402


def test_persistent_storage():
    source = read("source/saved games/game_state_xbox.c")
    names = ("game_state_open_persistent_storage", "game_state_read_header_from_persistent_storage",
             "game_state_read_from_persistent_storage", "game_state_write_to_persistent_storage",
             "game_state_create_persistent_storage")
    code = "\n".join(function(source, name) for name in names)
    state = read("source/saved games/game_state.c")
    for name in ("game_state_restore_checkpoint", "game_state_try_and_load_from_persistent_storage",
                 "game_state_revert", "game_state_save_to_persistent_storage"):
        code += "\n" + function(state, name)
    status, output = run(build("persistent_storage", (("storage.inc", code),)), "profile")
    assert status == 0, output
