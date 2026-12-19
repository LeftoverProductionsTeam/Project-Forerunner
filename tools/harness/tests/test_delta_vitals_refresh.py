"""Exercise native host packet scheduling against sparse and busy unit tables."""
import pytest
from harness import build, enum_with, function, read, run, structure


@pytest.mark.parametrize("case", ["join", "repeat", "rotation", "full"])
def test_vital_schedule(case):
    src = read("port/linux/game/network_objects.c")
    types = enum_with(src, "DELTA_VITALS_REPEATS =") + "\n" + structure(src, "delta_host_vital")
    code = "\n".join(function(src, name) for name in ("delta_vital_urgent", "delta_host_send_vitals"))
    status, output = run(build("delta_vitals_refresh", (("types.inc", types), ("under_test.inc", code))), case)
    assert status == 0, output
