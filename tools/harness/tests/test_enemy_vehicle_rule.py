"""Enemy vehicle entry from variant selection to frozen host and client decisions."""
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import build, enum_with, function, read, run  # noqa: E402


@pytest.mark.parametrize("case", ["host-rounds", "excluded", "local-client"])
def test_enemy_vehicle_rule(case):
    coop = read("port/linux/game/network_coop.c")
    client = read("source/networking/network_client_manager.c")
    engine = read("source/game/game_engine.h")
    enums = "\n".join((
        enum_with(engine, "_game_variant_draw_object_in_motion_sensor_bit = 0"),
        enum_with(engine, "game_engine_none = 0"),
        enum_with(read("source/game/game.h"), "_game_connection_local = 0"),
        enum_with(read("source/networking/network_game_manager.h"), "_network_game_enemy_vehicle_entry_bit"),
        enum_with(client, "_network_game_client_state_searching,"),
    ))
    code = "\n".join((
        function(client, "network_game_client_in_game"),
        function(client, "network_game_client_enemy_vehicle_entry"),
        function(coop, "network_game_port_enemy_vehicle_entry_enabled"),
        function(coop, "network_game_port_enemy_vehicle_entry_start"),
        function(coop, "network_game_port_enemy_vehicle_entry"),
    ))
    status, output = run(build("enemy_vehicle_rule", (("enums.inc", enums), ("under_test.inc", code))), case)
    assert status == 0, output
