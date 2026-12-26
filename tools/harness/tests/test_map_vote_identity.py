"""CE ballot identity and legacy framing, using the real host and client paths."""
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import build, enum_with, function, read, run, structure  # noqa: E402


def generated():
    director = read("port/linux/game/server_director.c")
    families = read("port/linux/game/map_families.c")
    common = read("port/linux/game/network_distributed.h")
    vote = read("port/linux/game/network_map_vote.c")
    # As in OpenCE 5ed6e7088d's lobby_network harness, compile the actual
    # message layout and vote state machine against an isolated transport.
    code = "\n".join((
        function(director, "server_map_vote_name"),
        families[families.index("/* ---------- constants"):families.index("/* ---------- public code")],
        families[families.index("static char const *const reserved_pack_ids"):families.index("boolean map_family_pack_id(")],
        function(families, "map_family_parse"),
        function(families, "map_family_from_wire_name"),
        enum_with(common, "_distributed_message_player_prediction = 1"),
        structure(common, "distributed_message_header"),
        vote[vote.index("/* ---------- constants"):],
    ))
    return (("under_test.inc", code),)


@pytest.mark.parametrize("case", ["families", "bounds", "packets", "deadline", "roster"])
def test_map_vote_identity(case):
    status, output = run(build("map_vote_identity", generated()), case)
    assert status == 0, output
