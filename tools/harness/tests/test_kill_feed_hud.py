"""OpenCE 0d2a97cb8f (chestahh) busy HUD cases, with Forerunner's tinted names."""
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import build, constant, function, read, run, structure  # noqa: E402


@pytest.mark.parametrize("players", [32, 64, 128])
def test_busy_hud(players):
    hud = read("source/interface/hud_messaging.c")
    limits = hud + read("source/interface/hud_messaging.h")
    code = [f"#define {name} {constant(limits, name)}" for name in (
        "NUMBER_OF_HUD_MESSAGES_PER_DATUM", "NUMBER_OF_HUD_MESSAGING_DATUMS", "HUD_MESSAGE_TEXT_CAPACITY")]
    code.append(structure(hud, "hud_message_definition"))
    native = [function(read("source/text/unicode.c"), "ustrncpy_terminated")]
    native.extend(function(hud, name) for name in (
        "find_free_hud_message", "hud_print_message_tinted", "hud_print_message", "hud_add_item_message",
        "hud_print_kill_feed_message"))
    files = (("messages.inc", "\n".join(code)), ("under_test.inc", "\n".join(native)))
    status, output = run(build("kill_feed_hud", files), str(players))
    assert status == 0, output
