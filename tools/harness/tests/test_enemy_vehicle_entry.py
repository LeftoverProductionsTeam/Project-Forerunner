"""OpenCE join-word and per-round seat permissions on the native CE client."""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import build, enum_with, function, macro, read, run


def test_enemy_vehicle_entry():
    limits = read("port/linux/include/halo_port_limits.h")
    client = read("source/networking/network_client_manager.c")
    enums = "\n".join((
        macro(limits, "HALO_PORT_NETWORK_VERSION"),
        macro(limits, "HALO_PORT_ADVERTISED_VERSION_OFFSET"),
        macro(limits, "HALO_PORT_ADVERTISED_FLAGS_OFFSET"),
        macro(limits, "HALO_PORT_ADVERTISED_KIND_OFFSET"),
        macro(limits, "HALO_PORT_ADVERTISED_ENEMY_ENTRY_OFFSET"),
        macro(limits, "HALO_PORT_ADVERTISED_DISTRIBUTED_FLAG"),
        macro(limits, "HALO_PORT_ADVERTISED_IN_PROGRESS_FLAG"),
        macro(limits, "HALO_PORT_ADVERTISED_DEDICATED_FLAG"),
        macro(limits, "HALO_PORT_ADVERTISED_CAPABILITIES_FLAG"),
        macro(limits, "HALO_PORT_ADVERTISED_PREVIEW_FLAG"),
        macro(limits, "HALO_PORT_ADVERTISED_CUSTOM_EDITION_VEHICLES_FLAG"),
        macro(limits, "HALO_PORT_JOIN_CUSTOM_EDITION_VEHICLES"),
        macro(limits, "HALO_PORT_JOIN_ENEMY_ENTRY"),
        enum_with(read("source/game/game_engine.h"), "game_engine_none = 0"),
        enum_with(read("source/game/game.h"), "_game_connection_local = 0"),
        enum_with(read("source/networking/network_game_manager.h"), "_network_game_enemy_vehicle_entry_bit"),
        enum_with(read("source/objects/object_types.h"), "_object_mask_unit"),
    ))
    code = "\n".join(function(client, name) for name in (
        "network_game_client_advertised_game_is_valid", "network_game_client_in_game",
        "network_game_client_enemy_entry_offer", "network_game_client_initiate_join_game",
        "network_game_client_ce_vehicle_placement", "network_game_client_enemy_vehicle_entry"))
    code += "\n" + function(read("source/units/units.c"), "unit_can_enter_seat")
    peer = read("port/linux/src/delta_peer_game.c")
    assert "delta_peer_opence_offer(reserved, delta_peer_protocol());" in function(peer, "delta_peer_advertised_wire")
    code += "\n" + function(peer, "delta_peer_opence_offer")
    server = read("source/networking/network_server_message_handler.c")
    advertise = function(server, "network_game_server_handle_message_client_broadcast_game_search")
    marker = advertise[advertise.index("/* Offer only the feature"):advertise.index("/* (open to joins:")]
    request = function(client, "network_game_client_send_join_request")
    word = request[request.index("join_game_request.network_version ="):
                   request.index("network_game_generate_local_machine_name(")]
    status, output = run(build("enemy_vehicle_entry", (
        ("enums.inc", enums), ("under_test.inc", code), ("word.inc", word), ("marker.inc", marker))), "")
    assert status == 0, output


def test_enemy_entry_lifetime_and_raw_advertisement():
    client = read("source/networking/network_client_manager.c")
    advertised = function(client, "add_advertised_game")
    assert ("csmemcpy(network_game_client_advertised_versions[game_index].reserved,"
            in advertised and "sizeof(network_game_client_advertised_versions[game_index].reserved)" in advertised)
    reset = function(client, "network_game_client_reset")
    assert "network_game_client_enemy_entry_version = 0;" in reset
    retry = function(client, "network_game_client_rejected_by_game")
    assert (retry.index("same_host_version = network_game_client_enemy_entry_version;")
            < retry.index("network_game_client_reset(client, TRUE);")
            < retry.index("network_game_client_enemy_entry_version = same_host_version;")
            < retry.index("network_game_client_initiate_join_game("))


def test_enemy_entry_host_admission_and_rotation():
    limits = read("port/linux/include/halo_port_limits.h")
    manager = read("source/networking/network_server_manager.c")
    handler = read("source/networking/network_server_message_handler.c")
    start = function(manager, "network_game_server_start_network_game")
    join = function(handler, "network_game_server_handle_message_client_join_game_request")
    assert (start.index("network_game_port_enemy_vehicle_entry_start(&server->game)")
            < start.index("network_game_server_enemy_entry_waiting(server)")
            < start.index("network_game_server_send_game_settings_to_all_machines("))
    assert (join.index("network_rules_enemy_entry_join(")
            < join.index("network_game_server_accepts_enemy_entry(")
            < join.index("network_game_server_accept_client_machine_into_game(server, server_client_machine)")
            < join.index("network_game_server_settings_machine_joined(server, server_client_machine, enemy_entry, ce_vehicles)"))
    enums = "\n".join((
        macro(limits, "HALO_PORT_NETWORK_VERSION"), macro(limits, "HALO_PORT_JOIN_ENEMY_ENTRY"),
        macro(limits, "HALO_PORT_JOIN_CUSTOM_EDITION_VEHICLES"),
        enum_with(read("source/networking/network_game_manager.h"), "_network_game_enemy_vehicle_entry_bit"),
    ))
    code = handler[handler.index("static struct network_game_server_settings_machine\n"):
                   handler.index("/* the join mark of the join request")]
    code += "\n" + function(read("port/linux/game/network_rules.c"), "network_rules_enemy_entry_join")
    code += "\n" + "\n".join(function(handler, name) for name in (
        "network_game_server_settings_slot", "network_game_server_accepts_enemy_entry",
        "network_game_server_machine_enemy_entry", "network_game_server_ce_vehicles_start",
        "network_game_server_accepts_ce_vehicles", "network_game_server_settings_machine_joined"))
    code += "\n" + "\n".join(function(manager, name) for name in (
        "network_game_server_drop_machine", "network_game_server_enemy_entry_waiting"))
    status, output = run(build("enemy_vehicle_host", (("enums.inc", enums), ("under_test.inc", code))), "")
    assert status == 0, output
