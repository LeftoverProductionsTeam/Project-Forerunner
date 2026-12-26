"""OpenCE 8428d8369f (Guven) death hints in the existing unit and damage flags."""
import re
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import build, enum_with, function, read, run  # noqa: E402


def generated():
    network = read("port/linux/game/network_distributed.c")
    damage = read("port/linux/game/network_damage.c")
    enums = "\n".join((
        enum_with(network, "_distributed_unit_alive_bit ="),
        enum_with(damage, "_damage_event_player_effect,"),
        enum_with(damage, "_damage_event_friendly_fire_bit ="),
        enum_with(read("source/game/game.h"), "_game_connection_local = 0"),
    ))
    # Keep the production flag assignments and the death setter/getter calls
    # together. The rest of the snapshot and impact simulation is unrelated.
    write = function(network, "distributed_state_from_player")
    receive = function(network, "distributed_handle_unit_state")
    blow = function(damage, "network_damage_aftermath")
    replay = function(damage, "network_damage_handle_events")
    code = "\n".join((
        re.search(r"^static struct distributed_death\n.*?^\} distributed_deaths\[MAXIMUM_TRACKED_PLAYERS\];$",
                  network, re.M | re.S).group(),
        *(function(network, name) for name in (
            "network_distributed_player_killed", "network_distributed_player_killed_by_biped",
            "network_distributed_death_silent", "distributed_set_death", "distributed_get_death")),
        "static void state_write(struct distributed_unit_state *state, short player_index, long unit_index)\n{",
        write[write.index("state->killing_player_index = NO_PLAYER;"):],
        "static void state_read(struct distributed_unit_state const *state)\n{",
        "boolean alive = TEST_FLAG(state->flags, _distributed_unit_alive_bit);",
        receive[receive.index("if (state->player_index < MAXIMUM_TRACKED_PLAYERS)"):
                receive.index("unit_index = distributed_living_unit(player);")], "}",
        "static void blow_write(struct distributed_damage_event *event, long victim_player_index)\n{",
        blow[blow.index("boolean friendly_fire = FALSE;"):blow.index("if (event->player_index != NO_PLAYER)")], "}",
        "static void blow_read(struct distributed_damage_event const *event, struct unit_datum *unit)\n{",
        re.search(r"distributed_set_death\([^;]+;", replay).group(), "}",
    ))
    return (("enums.inc", enums), ("under_test.inc", code))


@pytest.mark.parametrize("case", ["actor", "blow", "blow-lost", "vehicle", "player", "alive", "next-life", "silent"])
def test_death_flags(case):
    status, output = run(build("kill_feed_deaths", generated()), case)
    assert status == 0, output
