"""Network co-op's kills and deaths, for the scoreboard."""

import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import build, function, read, run  # noqa: E402


@pytest.mark.parametrize("case", ["enemy", "not-counted", "elsewhere", "revert", "late-spawn", "reused-slot", "replaced-at-restore"])
def test_coop_statistics(case):
    coop = read("port/linux/game/network_coop.c")
    end = "} reverting_statistics[HALO_PORT_MAXIMUM_NETWORK_PLAYERS];"
    start = coop.rindex("static struct\n", 0, coop.index(end))
    pending_end = "static short pending_spawn_count;"
    pending_start = coop.rindex("static struct\n", 0, coop.index(pending_end))
    code = "\n".join((function(coop, "network_coop_record_kill"),
                      coop[pending_start:coop.index(pending_end) + len(pending_end)],
                      coop[start:coop.index(end) + len(end)], function(coop, "coop_rebind_statistics"),
                      function(coop, "coop_finish_spawn_deaths"),
                      function(coop, "network_coop_reverting"), function(coop, "coop_restore_statistics")))
    status, output = run(build("coop_statistics", (("under_test.inc", code),)), case)
    assert status == 0, output


def test_revert_is_bracketed():
    revert = function(read("source/main/main.c"), "main_coop_host_revert")
    assert revert.index("network_coop_reverting();") < revert.index("game_state_revert();")
    coop = read("port/linux/game/network_coop.c")
    assert "coop_restore_statistics();" in function(coop, "network_coop_reverted")
    assert "coop_finish_spawn_deaths(FALSE);" in function(coop, "network_coop_host_tick")
