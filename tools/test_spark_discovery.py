"""The compiled engine's read-only Spark discovery, with no game data or display.

Set FORERUNNER_TEST_EXECUTABLE to the exact binary under test. Every case runs
an independent runtime copy; these checks do not claim live editing or gameplay.
"""
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys

import pytest


@pytest.fixture
def runtime(tmp_path):
    value = os.environ.get("FORERUNNER_TEST_EXECUTABLE")
    if not value:
        pytest.skip("set FORERUNNER_TEST_EXECUTABLE to a compiled engine")
    original = Path(value).resolve()
    assert original.is_file(), original
    folder = tmp_path / "private runtime with spaces"
    folder.mkdir()
    executable = folder / original.name
    shutil.copy2(original, executable)
    for library in original.parent.glob("*.dll"):
        shutil.copy2(library, folder / library.name)
    return folder, executable


def discovery_snapshot(folder):
    # Catch same-content rewrites without retaining two full copies of every DLL and map.
    snapshot = {}
    for path in folder.rglob("*"):
        key = path.relative_to(folder)
        if path.is_dir():
            snapshot[key] = None
            continue
        info = path.stat()
        digest = hashlib.sha256()
        with path.open("rb") as stream:
            for chunk in iter(lambda: stream.read(256 * 1024), b""):
                digest.update(chunk)
        snapshot[key] = info.st_ino, info.st_mtime_ns, digest.digest()
    return snapshot


def query(runtime, *arguments, option="--spark-capabilities"):
    folder, executable = runtime
    before = discovery_snapshot(folder)
    environment = {k: v for k, v in os.environ.items() if not k.startswith("HALO_")}
    environment.update(HALO_LOG_ROOT=str(folder), HALO_DATA_ROOT=str(folder / "missing-data"), HALO_SAVE_ROOT=str(folder / "unused-saves"),
                       HALO_NET_ONLINE="false", HALO_UPDATE_AUTO="false", HALO_CRASH_REPORTS="no",
                       HALO_DISCORD_APPLICATION="", SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy")
    result = subprocess.run([str(executable), option, *arguments], cwd=folder,
                            env=environment, capture_output=True, text=True, timeout=15,
                            creationflags=subprocess.CREATE_NO_WINDOW if os.name == "nt" else 0)
    after = discovery_snapshot(folder)
    changed = sorted(str(k) for k in before.keys() | after.keys() if k not in before or k not in after or before[k] != after[k])
    assert not changed, f"discovery modified files or directories: {changed}"
    return result


def test_native_discovery_without_game_data(runtime):
    result = query(runtime, "1")
    assert result.returncode == 0, result.stderr
    reply = json.loads(result.stdout)
    assert reply["schema"] == "spark-forerunner.runtime-capabilities"
    assert reply["contract_version"] == 1 and reply["engine"] == "Forerunner"
    assert reply["simulation_hz"] == 30
    # The accepted authenticated 44/45 bridge advertises 45 and retains layout 44.
    assert reply["network"] == {"advertised_version": 45, "native_layout_version": 44}
    assert reply["operations"] == ["runtime.discover"]
    assert reply["build"]["commit"] not in ("", "unknown")
    if reply["build"]["architecture"] == "x64" and "startup_map" in reply:
        targets = {target["cache_version"]: target for target in reply["map_targets"]}
        assert targets[609] == {
            "cache_version": 609, "tag_space_bytes": 23 * 1024 * 1024, "max_sky_references": 8,
            "max_scenario_bsps": 16, "bsp_membership_bits": 16,
            "invader_engine": "gbx-custom", "default": True,
        }
        feature = "maps.mcc13_tag_space_64m.v1"
        assert {feature, "maps.mcc13_sky_slots_16.v1", "maps.mcc13_shared_sound_permutations.v1"} <= set(reply["native_features"])
        assert "playtest.regional_positions.v1" in reply["native_features"]
        assert targets[13] == {
            "cache_version": 13, "tag_space_bytes": 64 * 1024 * 1024, "max_netgame_flags": 4096,
            "max_player_starts": 1536, "max_netgame_equipment": 1024, "max_sky_references": 16,
            "max_scenario_bsps": 16, "bsp_membership_bits": 16,
            "invader_engine": "mcc-cea", "required_feature": feature, "default": False,
        }
    assert {"OpenCE", "ChupathingyCE", "FractumSeraph/OpenCE"} <= set(reply["upstream_projects"])


@pytest.mark.parametrize("version", [(), ("2",), ("0",), ("01",), ("invalid",)])
def test_unsupported_discovery_version_is_explicit_and_read_only(runtime, version):
    result = query(runtime, *version)
    assert result.returncode == 3 and not result.stdout
    assert "supported Spark contract version is 1" in result.stderr


def test_spark_pair_uses_catalog_validation_without_launching(runtime):
    import hashlib

    folder, executable = runtime
    if "--spark-check-map" not in json.loads(query(runtime, "1").stdout)["process_entrypoints"]:
        pytest.skip("desktop pair check unavailable")
    # Only a header and receipt. This checks admission, never tag loading.
    cache = folder / "Creator Test \u96ea.map"
    header = bytearray(2048)
    header[:8] = b"daeh" + (13).to_bytes(4, "little")
    cache.write_bytes(header)
    mode = {"schemaVersion": 1, "cacheVersion": 13, "scenarioType": 0,
            "fileName": cache.name, "cacheSha256": hashlib.sha256(header).hexdigest(),
            "scenarioPath": "levels/test", "mode": "firefight", "requiredResourceBanks": [],
            "requiredNativeFeatures": [], "runtimeSettings": {"network.firefight_encounter": False}}
    sidecar = cache.with_suffix(".spark-mode.json")

    def check(expected, reason="", custom=None):
        before = set(folder.rglob("*"))
        result = subprocess.run([str(executable), "--spark-check-map", str(cache)], cwd=folder,
                                env={k: v for k, v in os.environ.items() if not k.startswith("HALO_")},
                                capture_output=True, text=True, timeout=15)
        assert set(folder.rglob("*")) == before
        assert result.returncode == expected, result.stderr
        if expected:
            assert not result.stdout and reason in result.stderr
            if reason != "Missing matching":
                assert "Missing matching" not in result.stderr
        else:
            reply = {"mode": mode["mode"], "cacheVersion": 13, "scenarioType": mode["scenarioType"]}
            if custom:
                reply.update(mode=custom, runtimeMode=mode["mode"])
            assert json.loads(result.stdout) == reply

    check(3, "Missing matching")
    sidecar.write_bytes(b"{")
    check(3, "syntax")
    sidecar.write_bytes(json.dumps(mode).encode().ljust(32767))
    check(0)
    sidecar.write_bytes(json.dumps(mode).encode().ljust(32768))
    check(3, "32767 bytes")
    sidecar.write_text(json.dumps(mode))
    check(0)
    sidecar.write_text(json.dumps(dict(mode, requiredMapFunctions=["ai_place", "sleep_until"])))
    check(0)
    for invalid in ("ai_place", ["forge_place"], [12]):
        sidecar.write_text(json.dumps(dict(mode, requiredMapFunctions=invalid)))
        check(3, "requiredMapFunctions")
    for field in ("rules", "events", "actions", "conditions"):
        sidecar.write_text(json.dumps(dict(mode, **{field: []})))
        check(3, "Compile events")
    # Include the header, two complete stream chunks and a final short read.
    large = header + bytes(2 * 32768 + 13)
    cache.write_bytes(large)
    sidecar.write_text(json.dumps(dict(mode, cacheSha256=hashlib.sha256(large).hexdigest())))
    check(0)
    for offset in (42, 32768, len(large) - 1):
        changed = large.copy()
        changed[offset] ^= 1
        cache.write_bytes(changed)
        check(3, "map mismatch")
    cache.write_bytes(header)
    custom = dict(mode, mode="pat.Relay-01", runtimeMode="firefight",
                  requiredNativeFeatures=["mode.identity.v1"],
                  requiredMapFunctions=["sleep_until", "volume_test_objects", "vehicle_hover"])
    sidecar.write_text(json.dumps(custom))
    check(0, custom=custom["mode"])
    for mutation, message in [
        ({"mode": "../test"}, "distinct mode ID"),
        ({"mode": "campaign"}, "distinct mode ID"),
        ({"runtimeMode": "unknown"}, "Expected runtimeMode"),
        ({"requiredNativeFeatures": []}, "mode.identity.v1"),
        ({"requiredMapFunctions": ["forge_place"]}, "requiredMapFunctions"),
        ({"events": []}, "Compile events"),
        ({"runtimeSettings": {}}, "mode settings"),
    ]:
        sidecar.write_text(json.dumps(dict(custom, **mutation)))
        check(3, message)
    for key in ("extractionSupplySchemaVersion", "extractionSupply", "extractionSupplyOffers"):
        sidecar.write_text(json.dumps(dict(mode, **{key: 1})))
        check(3, "Fixed supply catalog")
    sidecar.write_text(json.dumps(dict(mode, requiredNativeFeatures=["campaign.firefight_airlift.v1"])))
    check(3, "native requirement")
    sidecar.write_text(json.dumps(dict(mode, requiredNativeFeatures=["hud.scripted_nav_64.v1"])))
    check(0)
    mode.update(mode="campaign", runtimeSettings={})
    sidecar.write_text(json.dumps(dict(mode, requiredNativeFeatures=["campaign.firefight_airlift.v1",
                                                                  "campaign.firefight_objectives.v1"])))
    check(0)
    sidecar.write_text(json.dumps(dict(mode, requiredNativeFeatures=["mode.survival_score.v1"])))
    check(3, "Survival scoring requires multiplayer Slayer")
    sidecar.write_text(json.dumps(dict(mode, requiredNativeFeatures=["campaign.firefight_objectives.v1"])))
    check(0)
    sidecar.write_text(json.dumps(dict(mode, requiredNativeFeatures=["mode.conquest_awards.v1"])))
    check(3, "Conquest outputs require multiplayer")
    sidecar.write_text(json.dumps(mode))
    check(0)
    sidecar.write_text(json.dumps(dict(mode, requiredNativeFeatures=["extraction.hq_arrival.v1"])))
    check(3, "native requirement")
    sidecar.write_text(json.dumps(dict(mode, runtimeSettings={"unknown": True})))
    check(3, "mode settings")
    sidecar.write_text(json.dumps(mode))
    cache.write_bytes(header + b"changed")
    check(3, "map mismatch")

    sidecar.write_text(json.dumps(dict(mode, requiredNativeFeatures=["mode.conquest_outputs.v1"])))
    cache.write_bytes(header)
    check(3, "Conquest outputs require multiplayer")
    sidecar.write_text(json.dumps(dict(mode, requiredNativeFeatures=["mode.conquest_progress.v1"])))
    check(3, "Conquest outputs require multiplayer")
    sidecar.write_text(json.dumps(dict(mode, requiredNativeFeatures=["mode.conquest_locks.v1"])))
    check(3, "Conquest outputs require multiplayer")
    header[0x60] = 1
    cache.write_bytes(header)
    mode.update(mode="multiplayer", scenarioType=1, cacheSha256=hashlib.sha256(header).hexdigest())
    sidecar.write_text(json.dumps(dict(mode, mode="pat.territories", runtimeMode="multiplayer",
                                      requiredNativeFeatures=["mode.identity.v1", "mode.conquest_outputs.v1", "mode.conquest_progress.v1",
                                                              "mode.conquest_locks.v1", "mode.conquest_awards.v1"],
                                      requiredMapFunctions=["device_group_get", "sleep_until", "ai_place"])))
    check(0, custom="pat.territories")
    sidecar.write_text(json.dumps(dict(mode, mode="pat.horde", runtimeMode="multiplayer",
                                      requiredNativeFeatures=["mode.identity.v1", "mode.survival_score.v1"])))
    check(0, custom="pat.horde")
    sidecar.write_text(json.dumps(dict(mode, mode="pat.rescue", runtimeMode="multiplayer",
                                      requiredNativeFeatures=["mode.identity.v1", "mode.infection_objectives.v1"])))
    check(0, custom="pat.rescue")
    route = dict(faction="unsc", bsp=0, route=0, zone=3, approach=1, release=2, departure=3,
                 cargo=4, successGroup=10, abortGroup=11, position=[7.5, 8, 5])
    offer = {"faction": "unsc", "class": "vehi", "tagPath": "vehicles/warthog/mp_warthog",
             "price": 37, "tagId": 0xe1234567}
    mode.update(mode="extraction", scenarioType=1, cacheSha256=hashlib.sha256(header).hexdigest(),
                requiredNativeFeatures=["extraction.megaworld.v1"],
                runtimeSettings={"game.extraction": True, "network.firefight_encounter": False},
                extractionSupplySchemaVersion=1, extractionSupply=[route], extractionSupplyOffers=[offer])
    sidecar.write_text(json.dumps(mode))
    check(0)
    ticket = dict(faction="unsc", destination="West Ridge", price=37)
    priced = dict(mode, extractionPassengerFares=[ticket, dict(ticket, faction="cov", price=15)])
    sidecar.write_text(json.dumps(priced))
    check(3, "Passenger fares require")
    priced["requiredNativeFeatures"] = mode["requiredNativeFeatures"] + ["extraction.passenger_fares.v1"]
    sidecar.write_text(json.dumps(priced))
    check(0)
    for rows, reason in [([], "one or two"), ([ticket, ticket], "per faction"),
                         ([dict(ticket, faction="other")], "per faction"),
                         ([dict(ticket, price=0)], "Passenger price"),
                         ([dict(ticket, price=12.5)], "Passenger price"),
                         ([dict(ticket, destination="")], "destination"),
                         ([dict(ticket, destination="A" * 32)], "destination")]:
        sidecar.write_text(json.dumps(dict(priced, extractionPassengerFares=rows)))
        check(3, reason)
    mode["requiredNativeFeatures"].append("extraction.supply.v1")
    sidecar.write_text(json.dumps({k: v for k, v in mode.items() if not k.startswith("extractionSupply")}))
    check(3, "Missing required Spark supply")
    for change, reason in [({"price": 1.5}, "price"), ({"price": 0}, "price"),
                           ({"faction": "cov"}, "matching route"), ({"tagPath": "../item"}, "path")]:
        sidecar.write_text(json.dumps(dict(mode, extractionSupplyOffers=[dict(offer, **change)])))
        check(3, reason)
    sidecar.write_text(json.dumps(dict(mode, extractionSupplyOffers=[offer, offer])))
    check(3, "Duplicate supply offer")
    sidecar.write_text(json.dumps(dict(mode, extractionSupply=[route, dict(route, faction="cov")],
                                       extractionSupplyOffers=[offer, dict(offer, faction="cov", price=50)])))
    check(0)


def check_ark_campaign_routes(component):
    party = component["direct_campaign_players"]
    selected = party["selected_route"]
    assert selected in ("nightly", party["component"])
    route = component if selected == "nightly" else component[selected]
    assert party["route_verified"] is route["package_verified"]
    companion_ready = party["route_verified"] and selected == party["component"]
    assert party["package_allows_split_screen"] is companion_ready
    for feature, flag in (("local_difficulty", "package_allows_difficulty"), ("solo_restart", "package_allows_restart")):
        details = component[feature]
        assert details["selected_route"] == selected
        assert details["route_verified"] is party["route_verified"]
        assert details[flag] is companion_ready
    files = component["direct_mcc_files"]
    assert files["shared_verified"] is ("shared_problem" not in files)
    assert isinstance(files["level_verified"], bool)
    assert not files["level_verified"] or files["shared_verified"]
    assert isinstance(files["campaign_verified"], bool)
    assert not files["campaign_verified"] or files["shared_verified"]
    if files.get("shared_problem") == "installation":
        assert "selected_root" not in files and "nested_maps" not in files
    else:
        assert files["selected_root"] in [*files["ark_relative_roots"], "steam"]
        assert isinstance(files["nested_maps"], bool)
        assert files["selected_root"] != "steam" or not files["nested_maps"]
    if not files["shared_verified"]:
        assert files["shared_problem"] in ("installation", "shared.map")
        assert all(row["file_problem"] == files["shared_problem"]
                   for row in component["mcc_campaign"] + component.get("offline_firefight_arenas", []))
    # Steam assets can be present even when the companion is absent.
    for row in component["mcc_campaign"]:
        assert row["files_verified"] is ("file_problem" not in row)
        limit = row["max_local_players"]
        if not party["route_verified"]:
            limit = 0
        elif selected == "nightly":
            limit = 0 if row.get("requires_offline_component") else 1
        assert row["package_player_limit"] == limit
        selected_count = party["selected_players"]
        ready = row["files_verified"] and selected_count in ("1", "2", "3", "4") and int(selected_count) <= limit
        assert row["selection_ready"] is ready
        assert ready is ("selection_problem" not in row)
        if not ready:
            assert row["selection_problem"]
    for arena in component.get("offline_firefight_arenas", []):
        assert arena["files_verified"] is ("file_problem" not in arena)
        allowed = party["route_verified"] and (
            selected == "offline_component" or not arena.get("requires_offline_component")
        )
        assert arena["package_allows_start"] is allowed


def _check_ce_resume(resume):
    ce = resume["custom_edition"]
    assert ce["map"] == "basename@ce" and "Continue Checkpoint" in ce["entry"]
    assert ce["experimental"] is True and ce["live_edit"] is False
    assert "coop-ce.bin" in ce["serialization"] and "coop-host.bin" in resume["serialization"]
    assert "split screen" in ce["excludes"] and "spawn count" in resume["validation"]


def test_host_continue_build_variants(tmp_path):
    compiler = shutil.which("clang")
    if not compiler:
        pytest.skip("requires clang")
    src = Path(__file__).resolve().parents[1] / "port/linux/src"
    mode = (src / "server_mode.c").read_text()
    start = mode.rindex("#if", 0, mode.index('server_json_object_begin(&json, "host_coop_continue")'))
    stop = mode.index('server_json_object_begin(&json, "dedicated_coop_rotation")', start)
    program = tmp_path / "resume.c"
    program.write_text('''#include <stdio.h>
#include "server_json.h"
#define TRUE 1
#define FALSE 0
int main(void) {
    struct server_json json;
    server_json_begin(&json);
    server_json_object_begin(&json, NULL);
''' + mode[start:stop] + '''
    server_json_object_end(&json);
    if (json.failed || json.depth) return 1;
    puts(server_json_text(&json));
    server_json_free(&json);
    return 0;
}
''')
    exe = tmp_path / "resume.exe"
    for flags in ([], ["-DHALO_CUSTOM_EDITION"], ["-DHALO_CUSTOM_EDITION", "-DHALO_SERVER"]):
        subprocess.run([compiler, *flags, "-I", src, program, src / "server_json.c", "-o", exe],
                       cwd=tmp_path, check=True, timeout=30)
        catalog = json.loads(subprocess.check_output([exe], cwd=tmp_path, timeout=5))
        if not flags:
            assert "custom_edition" not in catalog["host_coop_continue"]
        elif len(flags) == 1:
            _check_ce_resume(catalog["host_coop_continue"])
        else:
            assert not catalog


def test_authoring_catalog_matches_native_contract(runtime):
    from spark_runtime import discover

    folder, executable = runtime
    features = json.loads(query(runtime, "1").stdout)
    if "--halo2-check-map" in features["process_entrypoints"]:
        games = {entry["id"]: entry for entry in features["game_runtimes"]}
        assert games["halo2"]["support"] == "inspection_only"
        modes = {name: row["native_mode"] for name, row in games.items() if "native_mode" in row}
        expected = {"halo2": "halo2_mcc", "halo3": "halo3_mcc", "halo3odst": "halo3odst"}
        assert modes == (expected if "--mode" in features["process_entrypoints"] else {})
        assert games["halo2"]["check_map"] == "--halo2-check-map"
        assert games["halo1"]["check_map"] == "--spark-check-map"
        assert games["stubbs"]["support"] == "experimental_pack"
        stubbs = games["stubbs"]
        assert stubbs["ui_header_supported"] is ("file_problem" not in stubbs)
        if not stubbs["ui_header_supported"]:
            assert "maps_stubbs" in stubbs["file_problem"]
        reach = games["reach"]
        assert type(reach["mcc_marker_present"]) is bool
        assert reach == {"id": "reach", "support": "reserved",
                         "mcc_marker": "haloreach/maps/shared.map",
                         "mcc_marker_present": reach["mcc_marker_present"]}
        for args in [("--mode=reach",), ("--mode", "HaloReach"), ("--mode=maps_haloreach",)]:
            refused = query(runtime, *args[1:], option=args[0])
            assert refused.returncode != 0 and "No playable runtime" in refused.stderr
        if "compatibility_components" in features:
            components = features["compatibility_components"]
            assert {c["mode"] for c in components} == {"halo2", "halo3", "halo3odst", "s"}
            variants = {c["mode"]: (c["mode_mcc"], c["mode_disc"], c["disc_setup"])
                        for c in components if "mode_disc" in c}
            assert variants == {"halo2": ("halo2_mcc", "halo2_xbox", "--setup"),
                                "halo3": ("halo3_mcc", "halo3_xbox360", "--setup")}
            for component in components:
                for package in (component, component.get("offline_component"), component.get("preview_component")):
                    if package is None:
                        continue
                    assert type(package["package_verified"]) is bool
                    if package["package_verified"]:
                        assert component["package_verified"] and "package_problem" not in package
                    else:
                        assert package["package_problem"].startswith("Ark/")
                        if not component["package_verified"]:
                            assert package["package_problem"] == component["package_problem"]
                assert not component["native_compile"] and not component["live_edit"]
                assert component["support"] == "experimental_external"
                mode = component["mode"]
                if mode == "s":
                    assert component["ui_cache_present"] is ("ui_cache_path" in component)
                    assert component["ui_cache_present"] is ("file_problem" not in component)
                    if component["ui_cache_present"]:
                        assert component["ui_cache_path"] in {
                            f"Ark/assets_shadowrun{suffix}/maps/ui.map" for suffix in ("", "_2005", "_r6")
                        }
                else:
                    assert "ui_cache_present" not in component
                if mode in ("halo3", "halo3odst"):
                    files = component["direct_mcc_files"]
                    roots = files["ark_relative_roots"]
                    assert roots[0] == ("maps_halo3_mcc" if mode == "halo3" else "maps_halo3odst")
                    assert len(roots) == len(set(roots)) == (7 if mode == "halo3" else 3)
                    if "steam_fallback" in files:
                        assert files["steam_fallback"] == mode + "/maps"
                    assert files.get("alpha_site_info") == ("info/sc130.mapinfo" if mode == "halo3odst" else None)
                else:
                    assert "direct_mcc_files" not in component
                if component["mode"] in ("halo2", "halo3"):
                    route = component["selected_route"]
                    assert route in ("nightly", "preview_component") or (mode == "halo2" and route == "stable_component")
                    package = component if route == "nightly" else component[route]
                    assert component["route_verified"] is package["package_verified"]
                    if mode == "halo3":
                        assert route == component["direct_campaign_players"]["selected_route"]
                    if mode == "halo2" and "campaign_menu" in component:
                        menu = component["campaign_menu"]
                        assert menu["mode"] == component["mode_mcc"]
                        assert menu["resume_action"] == "RESUME"
                        if "mission_choices" in menu:
                            assert menu["mission_selector_route"] == "stable_component"
                            assert menu["mission_selector_setting"] == "launcher.halo2_all_levels"
                            choices = menu["mission_choices"]
                            assert len(choices) == len({m["scenario"] for m in choices}) == 15
                            assert choices[2]["scenario"] == "01b_spacestation"
                            assert choices[2]["title"] == "Cairo Station"
                            assert all(type(m.get("steam_header_matches", False)) is bool for m in choices)
                        assert not menu["direct_mission"] and not menu["live_edit"]
                    assert component["experimental_join_action"] == f"JOIN {component['title'].upper()} BY IP"
                    assert component["join_input"] == "clipboard_ipv4_or_hostname_with_port"
                    preview = component["preview_component"]
                    odm = next(c["offline_component"] for c in components if c["mode"] == "halo3odst")
                    assert preview["setting"] == "launcher.ark_preview"
                    assert preview["default"] is False and not preview["live_edit"]
                    assert preview["profile"] == "Ark/preview/" + component["mode"]
                    assert preview["notices"] == "Ark/odst/THIRD-PARTY-NOTICES.txt"
                    assert type(preview["patch_level"]) is int and preview["patch_level"] >= 65
                    for pin in ("path", "revision", "sha256", "notices_sha256", "patch_level"):
                        assert preview[pin] == odm[pin]
                    import re
                    # Read the last stamp actually included in the advertised component.
                    # Staged Preview patches can carry a newer, incompatible generation.
                    stamps = []
                    for patch in sorted((Path(__file__).parent / "ark-patches").glob("*.patch")):
                        if int(patch.name[:4]) <= preview["patch_level"]:
                            stamps.extend(re.findall(r"(?m)^\+#define H2_NET_BUILD_STAMP (\d+)$",
                                                     patch.read_text(encoding="utf8")))
                    assert stamps and preview["network_build_stamp"] == int(stamps[-1])
                    rendering = preview["dedicated_rendering"]
                    assert rendering["scope"] == "dedicated_server"
                    assert rendering["environment"] == "HALO_H2_HEADLESS"
                    assert rendering["default"] is True and rendering["live_edit"] is False
                    assert all(rendering[key] for key in ("validation", "readback", "reload"))
                    if component["mode"] == "halo3" and preview["patch_level"] >= 66:
                        assert "Clients retain full textures" in rendering["model_textures"]
                    else:
                        assert "model_textures" not in rendering
                    if component["mode"] == "halo2":
                        patch = (Path(__file__).parent / "ark-patches/0053-h2-crossset.patch").read_text(encoding="utf8")
                        allowlist = patch.split("delta_content_halo2_measured[]", 1)[1].split("};", 1)[0]
                        maps = re.findall(r'"([a-z_]+)"', allowlist)
                        assert len(set(maps)) == 12 and preview["xbox_mcc_multiplayer_maps"] == maps
                        option = preview["vehicle_physics"]
                        assert (option["setting"], option["environment"], option["off"], option["on"]) == (
                            "launcher.halo2_rukus", "HALO_H2_PHYSICS_ENGINE", "classic", "rukus")
                    else:
                        assert "xbox_mcc_multiplayer_maps" not in preview
                        option = preview["menus"]
                        assert (option["setting"], option["environment"], option["off"], option["on"]) == (
                            "launcher.halo3_basic_menus", "HALO_H3_MENUS", "xbox360", "mcc")
                    assert option["default"] is False
                    host = component["preview_component"]["host_rules"]
                    assert not host["live_edit"] and "host" in host["authority"]
                    assert [host["lobby_timeout"][k] for k in ("min", "default", "max")] == [0, 30, 3600]
                    if component["mode"] == "halo2":
                        assert host["hit_line_of_sight_halo2"]["default"] is False
                    else:
                        assert "hit_line_of_sight_halo2" not in host
                else:
                    assert "preview_component" not in component
                    assert "selected_route" not in component and "route_verified" not in component
                    assert "experimental_join_action" not in component and "join_input" not in component
                if component["mode"] in ("halo3", "halo3odst"):
                    check_ark_campaign_routes(component)
                    party = component["direct_campaign_players"]
                    assert party["setting"] == "launcher.ark_campaign_players"
                    assert party["environment"] == "HALO_H3_COOP_PLAYERS"
                    assert not party["network"] and not party["live_edit"]
                    assert party["default"] == 1 and party["max_local_players"] == 4
                    assert party["component"] == ("offline_component" if component["mode"] == "halo3odst" else "preview_component")
                    assert component[party["component"]]["sha256"]
                    restart = component["solo_restart"]
                    assert restart["component"] == party["component"]
                    assert restart["revision"] == component[party["component"]]["revision"]
                    assert not restart["live_edit"] and not restart["checkpoint"]
                    assert "halo3_profile.txt" in restart["serialization"]
                    for row in component["mcc_campaign"]:
                        assert row["max_local_players"] == (1 if row["scenario"] in ("005_intro", "130_epilogue") else 4)
                        assert row["playable"] is (row["scenario"] not in ("005_intro", "130_epilogue"))
                    difficulty = component["local_difficulty"]
                    assert difficulty["setting"] == "launcher.ark_local_difficulty"
                    assert difficulty["default"] == "normal"
                    assert difficulty["values"] == "easy|normal|heroic|legendary"
                    assert not difficulty["live_edit"] and not difficulty["network"]
                    assert difficulty["environment"] == "HALO_H3_LOCAL_DIFFICULTY"
                    assert difficulty["component"] == party["component"]
                    assert difficulty["revision"] == restart["revision"]
                    assert difficulty["solo_firefight"] is (component["mode"] == "halo3odst")
                    assert difficulty["environment_values"] == dict(easy="0", normal="1", heroic="2", legendary="3")
                    assert "Nightly" in difficulty["validation"] and "Restart Solo" in difficulty["readback"]
                    frame = component["frame_lighting"]
                    if "picture_setting" in frame:
                        assert frame["picture_setting"] == "launcher.halo3_picture"
                        assert frame["picture_default"] == "classic"
                        assert frame["picture_values"] == "classic|native|super"
                    assert frame["bloom_setting"] == "launcher.halo3_bloom" and frame["bloom_default"] == "original"
                    assert frame["bloom_values"] == "original|half|off"
                    assert frame["exposure_setting"] == "launcher.halo3_exposure" and frame["exposure_default"] == "auto"
                    assert frame["exposure_values"] == "auto|level"
                    sight = component["reticle"]
                    odst = component["mode"] == "halo3odst"
                    assert sight["setting"] == ("launcher.odst_flat_visor" if odst else "launcher.halo3_center_reticle")
                    assert sight.get("visor_environment") == ("HALO_H3_HUD_WARP" if odst else None)
                    assert sight["default"] is False and sight["environment"] == "HALO_H3_RETICLE"
                    assert "unzoomed" in sight["scope"] and "LiveLink" in sight["reload"]
                else:
                    assert "frame_lighting" not in component
                    assert "reticle" not in component and "direct_campaign_players" not in component
                    assert "solo_restart" not in component
                if component["mode"] == "halo3":
                    assert component["mission_environment"] == "HALO_H3_START_MISSION"
                    missions = {m["scenario"]: m["title"] for m in component["mcc_campaign"]}
                    assert len(missions) == 11 and missions["010_jungle"] == "Sierra 117"
                    assert all(Path(name).name == name and name[0].isdigit() for name in missions)
                elif component["mode"] == "halo3odst":
                    assert component["mission_environment"] == "HALO_H3_START_MISSION"
                    assert [(m["scenario"], m["title"]) for m in component["mcc_campaign"]] == [
                        ("sc100", "Tayari Plaza"), ("sc110", "Uplift Reserve"), ("sc120", "Kizingo Blvd."),
                        ("sc130", "ONI Alpha Site"), ("sc140", "NMPD HQ"), ("sc150", "Kikowani Stn."),
                        ("l200", "Data Hive"), ("l300", "Coastal Highway"), ("h100", "Mombasa Streets"),
                    ]
                else:
                    assert "mcc_campaign" not in component and "mission_environment" not in component
                if component["mode"] == "halo3odst":
                    lobby = component["offline_campaign_lobby"]
                    assert lobby["requires_offline_component"] and lobby["max_local_players"] == 4
                    assert not lobby["network"] and not lobby["live_edit"]
                    assert "solo" in lobby["entry"] and "A or Start" in lobby["join"]
                    corrected = component["offline_component"]
                    assert corrected["path"] == "Ark/forerunner-odst.exe" and not corrected["network"]
                    assert corrected["notices"] == "Ark/odst/THIRD-PARTY-NOTICES.txt"
                    assert corrected["sdl_sha256"] == component["sdl_sha256"]
                    assert len(bytes.fromhex(corrected["sha256"])) == 32
                    assert corrected["sha256"] != component["sha256"]
                    assert component["offline_lives_setting"] == "launcher.odst_firefight_lives"
                    firefight = component["offline_firefight"]
                    assert firefight["patch_level"] == corrected["patch_level"]
                    assert firefight["patch_level"] >= 10 and firefight["requires_offline_component"]
                    assert not firefight["network"] and not firefight["live_edit"]
                    assert firefight["activation"] == "HALO_H3_SURVIVAL=1"
                    assert firefight["lives_environment"] == "HALO_H3_SURVIVAL_LIVES"
                    assert [firefight["lives_" + key] for key in ("min", "default", "max")] == [0, 7, 10]
                    assert firefight["arena_source"] == "offline_firefight_arenas"
                    assert firefight["mission_environment"] == "HALO_H3_START_MISSION"
                    assert firefight["insertion_environment"] == "HALO_H3_INSERTION"
                    assert firefight["insertion_field"] == "start_insertion"
                    arenas = component[firefight["arena_source"]]
                    starts = {(row["scenario"], row[firefight["insertion_field"]]) for row in arenas}
                    assert len(starts) == 10 and all(start >= 0 for _, start in starts)
                    assert len(arenas) == 10
                    assert [a["title"] for a in arenas if a.get("requires_offline_component")] == ["Alpha Site"]
                    assert {a["title"]: a["required_mapinfo"] for a in arenas if "required_mapinfo" in a} == {
                        "Alpha Site": "info/sc130.mapinfo"}
                    assert [m["scenario"] for m in component["mcc_campaign"]
                            if m.get("requires_offline_component")] == ["sc130"]
                    assert {a["title"]: a["start_insertion"] for a in arenas} == {
                        "Crater": 4, "Lost Platoon": 4, "Rally Point": 5,
                        "Security Zone": 4, "Alpha Site": 5, "Windward": 5,
                        "Chasm Ten": 6, "Last Exit": 7, "Crater (Night)": 7, "Rally (Night)": 8}
                    assert {(a["scenario"], a["insertion"]): a["title"] for a in arenas} == {
                        ("sc100", -1): "Crater", ("sc110", -1): "Lost Platoon",
                        ("sc120", -1): "Rally Point", ("sc130", -1): "Security Zone",
                        ("sc130", 5): "Alpha Site", ("sc140", -1): "Windward",
                        ("l200", -1): "Chasm Ten", ("l300", -1): "Last Exit",
                        ("h100", -1): "Crater (Night)", ("h100", 8): "Rally (Night)"}
                else:
                    assert "offline_lives_setting" not in component and "offline_firefight_arenas" not in component
                assert component.get("experimental_menu_setting") == (
                    "launcher.halo2_extended_menu" if component["mode"] == "halo2" else None)
                h2 = component["mode"] == "halo2"
                if h2:
                    present = component["steam_mcc_support_files_present"]
                    assert type(present) is bool
                    assert present == ("steam_mcc_support_problem" not in component)
                    if not present:
                        assert component["steam_mcc_support_problem"] in {
                            "installation", "shared.map", "mainmenu.map", "single_player_shared.map", "textures.dat"}
                else:
                    assert "steam_mcc_support_files_present" not in component
                    assert "steam_mcc_support_problem" not in component
                assert component.get("campaign_levels_setting") == ("launcher.halo2_all_levels" if h2 else None)
                assert component.get("campaign_levels_environment") == ("HALO_H2_ALL_LEVELS" if h2 else None)
                assert component.get("graphics_overrides") == ({
                    "launcher.halo2_shadows": "HALO_H2_SHADOWS",
                    "launcher.halo2_materials": "HALO_H2_MATERIALS",
                } if h2 else None)
                renderer = component["renderer"]
                assert renderer["setting"] == "launcher.ark_renderer"
                assert renderer["default"] == "ark_default"
                assert renderer["environment"] == "HALO_RENDERER"
                assert renderer["backends"] == {"vulkan": "bgfx", "d3d11": "d3d11", "d3d12": "d3d12", "gl": "gl", "bgfx-gl": "bgfx-gl"}
                assert not renderer["live_edit"] and "debug.txt" in renderer["readback"]
                assert "display.renderer" not in component["session_preferences"]
                assert component["share_setting"] == "launcher.share_ark_settings"
                shared = set(component["session_preferences"])
                assert {"display.max_fps", "audio.volume", "input.gyro_aim", "input.gyro_deadzone"} <= shared
                assert {"display.anisotropic_filtering", "display.vrr", "audio.channels", "audio.resampler"} <= shared
                assert {"display.interpolation", "display.high_res_text", "display.high_res_hud",
                        "audio.hrtf", "audio.reverb", "audio.doppler"} <= shared
                assert "on, off or auto" in component["session_preference_rules"]
                assert all(k.startswith(("display.", "audio.", "input.")) for k in shared)
                assert len(component["sha256"]) == len(component["sdl_sha256"]) == 64
    if "--spark-authoring" not in features["process_entrypoints"]:
        pytest.skip("authoring catalog unavailable on this build")
    config = folder / "config.toml"
    config.write_text('# PRIVATE_MARKER\n[display]\nmax_fps = 73\n')
    result = query(runtime, "1", "--config", str(config), option="--spark-authoring")
    assert result.returncode == 0 and "PRIVATE_MARKER" not in result.stdout
    catalog = json.loads(result.stdout)
    assert catalog == discover(executable, authoring=True)
    assert query(runtime, "2", option="--spark-authoring").returncode == 3

    def indexed(key):
        items = {item["name"]: item for item in catalog[key]}
        assert len(items) == len(catalog[key])
        return items

    settings = indexed("runtime_settings")
    if os.name == "nt" and features["build"]["architecture"] == "x64":
        tracing = catalog["world_tracing"]
        assert (tracing["game"], tracing["setting"], tracing["environment"]) == (
            "halo1", "display.world_tracing", "HALO_WORLD_TRACING")
        assert tracing["default"] == "off" and tracing["values"] == "off|ray|path"
        assert isinstance(tracing["rgb_mask_binding_compiled"], bool) and tracing["live_edit"] is False
        assert isinstance(tracing["specular_tint_binding_compiled"], bool)
        assert isinstance(tracing["layer_gloss_binding_compiled"], bool)
        assert "base alpha stays coverage" in tracing["layer_gloss"]
        assert "layer gloss unavailable" in tracing["readback"] and "Rebuild" in tracing["reload"]
        assert "senv" in tracing["formats"] and "provider support" in tracing["readback"]
        link = catalog["live_link"]
        camera = catalog["camera_recording"]
        for key in ("local_forge", "private_lan_forge", "campaign"):
            assert link[key] in features["native_features"]
        assert link["operation"].startswith("Position only")
        armor = catalog["player_armor"]
        assert armor["runtime"] == "halo1"
        assert settings["network.direct_ip_host"]["default_text"] == "false"
        players = settings["launcher.ark_campaign_players"]
        assert players["default_text"].strip('"') == "1" and players["choices"] == ["1", "2", "3", "4"]
        lives = settings["launcher.odst_firefight_lives"]
        assert lives["default_text"].strip('"') == "7"
        assert lives["choices"] == [str(n) for n in range(11)]
        view = settings["display.online_games_view"]
        assert view["default_text"].strip('"') == "public"
        assert view["choices"] == ["all", "public", "chupathingy", "opence", "pinned"]
        assert armor["regions"] == {f"display.armor_{part}": f"fr_{part}"
                                    for part in ("helmet", "shoulders", "chest")}
        for key in ("display.armor_finish", *armor["regions"]):
            assert settings[key]["default_text"].strip('"') == "classic"
            assert settings[key]["choices"] == ["classic", "scout", "recon", "commando"]
        editor = catalog["forge_editor"]
        for name in ("requires", "guest_rotation", "guest_placements", "physics"):
            assert editor[name] in features["native_features"]
        assert editor["host_yaw_steps_degrees"] == [5, 15, 45, 90]
        assert editor["guest_yaw_step_degrees"] == 90
        assert (camera["objects_record"], camera["object_bytes"], camera["removed_record"]) == (10, 32, 11)
        assert (camera["player_pose_record"], camera["player_pose_bytes"]) == (12, 28)
        assert camera["requires"] in features["native_features"]
        assert (camera["pose_record"], camera["pose_bytes"], camera["cut_bytes"]) == (20, 44, 4)
        assert (camera["region_record"], camera["region_bytes"]) == (21, 6)
        assert camera["setting"] in indexed("runtime_settings")
        assert camera["player_view_setting"] in indexed("runtime_settings")
        assert "checkpoint rewind" in camera["solo_campaign"] and "BSP" in camera["solo_campaign"]
        assert "guest" in camera["private_segments"] and "HREC" in camera["private_segments"]
        assert camera["take_folder"] == "recordings/exports"
        assert camera["take_export"] == "Camera Review > Export take"
        assert camera["audio_record"] == 23
        assert camera["loose_weapon_record"] == 24
        assert camera["projectile_record"] == 25
        assert camera["audio_setting"] in indexed("runtime_settings")
        assert camera["actor_record"] == 22
        assert camera["actor_setting"] in indexed("runtime_settings")
        assert camera["requires"] not in indexed("map_requirements")
    forms = catalog["infection_forms"]
    assert (forms["game"], forms["mode"], forms["live_edit"]) == ("halo1", "infection", False)
    assert (forms["display"], forms["environment"]) == ("display.infection_forms", "HALO_INFECTION_FORMS")
    assert forms["values"].split("|") == [forms["default"], "human", "elite"]
    assert forms["default"] == "classic" and "Local display only" in forms["authority"]
    assert forms["human"] == r"characters\floodcombat_human\floodcombat_human"
    assert forms["elite"] == r"characters\floodcombat elite\floodcombat elite"
    assert "renamed graph" in forms["formats"] and "infection: requested" in forms["readback"]
    form_setting = settings[forms["display"]]
    assert form_setting["default_text"].strip('"') == forms["default"]
    assert form_setting["choices"] == forms["values"].split("|")
    shield = catalog["shield_look"]
    assert (shield["game"], shield["display"], shield["default"]) == ("halo1", "display.shield_look", "classic")
    assert (shield["enhanced"], shield["arms"]) == ("classic_with_sprinkles", "display.viewmodel_shield")
    assert (shield["host"], shield["host_default"]) == ("network.allow_shield_look", False)
    assert "113" in shield["wire"] and "LiveLink" in shield["reload"]
    picture = catalog["desktop_picture"]
    grain = picture["dithering"]
    assert (grain["setting"], grain["environment"]) == ("display.dithering", "HALO_DITHERING")
    assert grain["default"] is False and "OpenGL" in grain["backend"]
    assert picture["game"] == "halo1" and picture["live_edit"] is False
    assert (picture["setting"], picture["environment"]) == ("display.gamma", "HALO_GAMMA")
    assert (picture["min"], picture["default"], picture["max"]) == (0.5, 1.0, 2.0)
    assert float(settings[picture["setting"]]["default_text"]) == picture["default"]
    assert all(name in picture["formats"] for name in ("Vulkan", "D3D11", "OpenGL"))
    assert "config.toml" in picture["serialization"] and "lightmaps" in picture["behavior"]
    if sys.platform in ("win32", "linux", "darwin"):
        resume = catalog["host_coop_continue"]
        assert resume["game"] == "halo1" and resume["live_edit"] is False
        assert "coop-host.bin" in resume["serialization"] and "Listen host" in resume["authority"]
        assert "Continue" in resume["entry"] and "map checksum" in resume["validation"]
        assert "debug.txt" in resume["readback"] and "difficulty" in resume["default"]
        if "custom_edition" in resume:
            _check_ce_resume(resume)
    rotation = catalog["dedicated_coop_rotation"]
    assert "scripted campaign win" in rotation["completion"]
    assert rotation["game"] == "halo1" and rotation["setting"] == "server.rotation"
    assert rotation["difficulty"] == ["easy", "normal", "hard", "impossible"]
    assert rotation["default"] == "normal" and rotation["default_setting"] == "server.coop_difficulty"
    assert not rotation["live_edit"] and "rules.difficulty" in rotation["readback"]
    session = catalog["network_session"]
    assert session["game"] == "halo1" and session["live_edit"] is False
    assert "System Link" in session["formats"] and "config.toml" in session["serialization"]
    for name, default in (("online", True), ("lobby_timeout", 30)):
        field = session[name]
        assert field["setting"] == "network." + name
        assert field["environment"] == "HALO_NET_" + name.upper()
        assert field["default"] == default
        assert settings[field["setting"]]["default_text"] == str(default).lower()
    assert (session["lobby_timeout"]["min"], session["lobby_timeout"]["max"]) == (0, 3600)
    listing = catalog["internet_host_listing"]
    assert listing["game"] == "halo1" and listing["live_edit"] is False
    assert listing["coop"] == "network.coop_public" and listing["coop_default"] is False
    assert listing["competitive"] == "network.host_public" and listing["competitive_default"] is True
    inspect = catalog["weapon_inspect"]
    assert (inspect["game"], inspect["binding"], inspect["default"]) == ("halo1", "controls.inspect", "I")
    assert not inspect["live_edit"] and "posing" in inspect["validation"]
    hud = catalog["multiplayer_hud"]
    assert (hud["game"], hud["display"], hud["display_default"]) == ("halo1", "display.kill_feed", False)
    assert (hud["host"], hud["host_default"]) == ("network.kill_feed", True)
    assert "114" in hud["wire"] and "LiveLink" in hud["reload"]
    names = hud["teammate_names"]
    assert (names["binding"], names["default"]) == ("controls.teammate_names", "Alt+H")
    assert (names["filter"], names["host"]) == ("display.player_names", "network.allow_player_names")
    assert "restart" in names["reload"] and "locally" in names["scope"]
    ui = indexed("runtime_settings")
    assert ui[names["binding"]]["default_text"].strip('"') == names["default"]
    assert ui[shield["display"]]["choices"] == [shield["default"], shield["enhanced"]]
    assert ui[shield["host"]]["default_text"] == "false"
    assert catalog["custom_mode"]["requires"] == "mode.identity.v1"
    assert "multiplayer" in catalog["custom_mode"]["runtimeMode"]
    assert "+force_team_spawns=true" in catalog["custom_mode"]["team_spawns"]
    entry = catalog["custom_mode"]["enemy_vehicle_entry"]
    assert entry["default"] is False and entry["live_edit"] is False
    assert "[vehicles] enemy_vehicle_entry" in entry["gametype"]
    assert "+enemy_vehicle_entry=true" in entry["rotation"]
    assert "enemy_vehicle_entry_override_gametype" in entry["override"]
    assert "/api/gametypes" in catalog["custom_mode"]["server_rules"]
    if "host_presets" in catalog["custom_mode"]:
        presets = catalog["custom_mode"]["host_presets"]
        bases = {item["name"]: item for item in presets["bases"]}
        assert len(bases) == len(presets["bases"]) >= 36 and not presets["live_edit"]
        assert bases["gun_game"]["fixed_teams"] and not bases["gun_game"]["teams"]
        assert bases["infection"]["fixed_teams"] and bases["infection"]["teams"]
        assert bases["grifball"]["requires_delta_bomb"]
        if "desktop_file_max_bytes" in presets:
            assert presets["desktop_file_max_bytes"] == 4095
            assert bases["team_king"]["dedicated_file"] and bases["infection"]["dedicated_file"]
            assert not bases["bomb"]["dedicated_file"]
        if "profile_fields" in presets:
            profile = {f["key"]: f for f in presets["profile_fields"]}
            assert len(profile) == len(presets["profile_fields"]) >= 64
            assert profile["score_limit"]["minimum"] == 1
            assert "minutes" in profile["score_limit"]["unit"]
            assert [k for k, v in bases.items() if v["score_from_weapon_ladder"]] == ["gun_game"]
            for field in profile.values():
                assert field["default"] is None and field["label"]
                assert field["engine"] == "all" or any(
                    base["engine"] == field["engine"] for base in bases.values())
                if field["type"] == "choice":
                    assert field["choices"]
        if "dedicated" in presets:
            dedicated = presets["dedicated"]
            assert dedicated["max_rules"] == 48
            assert set(dedicated["builtin"]) == {k for k, v in bases.items() if v["dedicated_file"]}
            fields = dedicated["schema"]["fields"]
            assert len({f["key"] for f in fields}) == len(fields) >= 64
            score = next(f for f in fields if f["key"] == "score_to_win")
            assert "minutes" in score["description"] and "no limit" not in score["description"]
            for field in fields:
                assert field["description"] and field["default"] is None
                assert field["engine"] in ("all", field["table"])
                assert field["type"] in ("integer", "choice", "boolean")
                if field["type"] == "integer":
                    assert field["min"] <= field["max"]
                if field["type"] == "choice":
                    assert field["choices"]
        rules = {item["key"]: item for item in presets["rules"]}
        assert rules["slayer.gun_game_order"]["choices"] == ["strongest_first", "weakest_first", "random"]
        assert rules["slayer.infection_countdown"]["default"] == 10
        assert rules["options.force_team_spawns"]["requires_teams"]
        for key, low, high, default in (
            ("initial_zombies", 1, 16, 1), ("zombie_speed", 100, 200, 150),
            ("skull_damage", 100, 250, 200), ("respawn_time", 1, 30, 5),
            ("countdown", 0, 30, 10),
        ):
            rule = rules["slayer.infection_" + key]
            assert rule["base"] == "infection" and rule["type"] == "integer"
            assert (rule["minimum"], rule["maximum"], rule["default"]) == (low, high, default)
        assert rules["slayer.infection_zombie_shields"]["default"] is True
        assert rules["slayer.gun_game_order"]["default"] == "strongest_first"
        assert rules["slayer.gun_game_melee_demotes"]["default"] is True
        assert rules["options.force_team_spawns"]["default"] is False
    if "gametype_file" in catalog["custom_mode"]:
        rules = catalog["custom_mode"]["gametype_file"]
        assert "ignores ASCII case" in rules and "rejects ambiguous filenames" in rules
        assert "local:<map>:file:<name>" in rules and "host:<map>:file:<name>" in rules
        assert "gametypes/<name>.toml" in rules and "HALO_SAVE_ROOT" in rules
        if "gametype_rotation" in catalog["custom_mode"]:
            rotation = catalog["custom_mode"]["gametype_rotation"]
            assert rotation["launch"] == "HALO_NETWORK_TEST=host:<map>+<map>:file:<name>,file:<name>"
            assert rotation["stem_bytes"] == 31 and rotation["path_bytes"] == 127
            assert rotation["live_edit"] is False
            assert "HALO_NETWORK_TEST_SCORE" in rotation["rules"]
        if os.name == "nt":
            assert catalog["custom_mode"]["opence_file_bases"].split("|") == [
                "swat", "infection", "gun_game", "hardcore", "hardcore_ctf", "hardcore_oddball", "hardcore_king"]
            assert "Direct play and Create Game" in catalog["custom_mode"]["opence_file_limits"]
        legacy = catalog["custom_mode"]["legacy_gametype_import"]
        assert legacy["source"] == "HALO_SAVE_ROOT/gametypes/<folder>/blam.lst"
        assert legacy["source_read_only"] is True and legacy["max_bytes"] == 8192
        assert legacy["output"] == "HALO_SAVE_ROOT/gametypes/<name>.toml"
        assert "checksum" in legacy["validation"] and "Create Game" in legacy["activation"]
        assert "host" in legacy["hosting"]
    functions = indexed("map_functions")
    assert "forge_place" not in functions
    assert functions["vehicle_hover"]["parameters"] == ["vehicle", "boolean"]
    assert functions["volume_test_objects"]["returns"] == "boolean"
    assert functions["sleep_until"]["min_args"] == 1 and functions["sleep_until"]["max_args"] == 3
    assert all(isinstance(f["download_allowed"], bool) for f in functions.values())
    requirements = indexed("map_requirements")
    assert requirements.keys() <= set(features["native_features"])
    assert requirements["extraction.regional_pools.v2"]["scope"] == "regional_extraction"
    assert requirements["extraction.supply.v1"]["scope"] == "regional_extraction"
    assert requirements["extraction.passenger_fares.v1"]["scope"] == "regional_extraction"
    assert catalog["extractionPassengerFares"]["requires"] == "extraction.passenger_fares.v1"
    banks = catalog["mcc_inherited_banks"]
    assert banks["requires"] == "maps.mcc13_inherited_banks.v1"
    assert banks["requires"] in features["native_features"] and banks["requires"] in indexed("map_requirements")
    assert "companion" in banks["source"] and "shared bank" in banks["validation"]
    sound = catalog["mcc_shared_sounds"]
    assert sound["requires"] == "maps.mcc13_shared_sound_permutations.v1"
    assert sound["requires"] in indexed("map_requirements")
    assert "MCC13" in sound["source"] and "sounds.map" in sound["validation"]
    assert "runtime log" in sound["readback"]
    assert catalog["regional_positions"]["requires"] == "playtest.regional_positions.v1"
    icons = catalog["medal_icons"]
    assert (icons["game"], icons["version"]) == ("halo1", 1)
    assert icons["source"] == "mods/<folder>/assets/medals/<key>.png"
    assert icons["manifest"] == "mod.toml" and "No LiveLink" in icons["reload"]
    assert (icons["max_side"], icons["max_bytes"]) == (4096, 16 * 1024 * 1024)
    medals = json.loads((Path(__file__).resolve().parents[1] / "port/assets/medals/medals.json").read_text(encoding="utf-8"))
    assert icons["keys"] == [row["key"] for row in medals["medals"]]
    variations = catalog["sound_variations"]
    assert variations["game"] == "halo1" and variations["max_permutations_per_range"] == 256
    assert "Linked starts" in variations["source"] and "No LiveLink" in variations["reload"]
    coop = catalog["campaign_coop"]
    assert "not mode sidecar overrides" in coop["scope"]
    assert "matching players and machines" in coop["network.coop_team_wipe"]
    assert "regroup" in coop["network.coop_team_wipe"]
    assert "AI-only waits" in coop["network.coop_script_adaptations"]
    assert "default false" in coop["network.coop_vehicle_rescue"]
    assert "host only" in coop["network.coop_vehicle_rescue"]
    for option in ("game.vehicle_emp", "game.vehicle_hijack"):
        assert "default false" in coop[option] and "Local CE campaign only" in coop[option]
    assert "four seconds" in coop["game.vehicle_emp"]
    assert "off (default), 2x, 3x" in coop["campaign.bigger_battles"]
    assert "network.coop_enemies_mode" in coop["campaign.bigger_battles"]
    assert "per body" in coop["game.revive"]
    assert "default 5" in coop["game.revive_seconds"]
    assert "default 30" in coop["game.revive_bleed_seconds"]
    for option in ("network.coop_allied_weapon_exchange", "display.on_foot_third_person",
                   "display.passenger_third_person", "game.ragdolls"):
        assert coop[option].startswith("Off by default")
    markers = catalog["scripted_nav_points"]
    assert markers["requires"] == "hud.scripted_nav_64.v1"
    assert markers["requires"] in features["native_features"]
    from harness import constant, read
    assert markers["per_viewer"] == constant(read("source/interface/hud.h"), "HALO_PORT_MAXIMUM_NAV_POINTS")
    assert "coop_eyes" in coop["display.death_camera"]
    assert markers["coop_replay_per_tick"] == constant(read("port/linux/game/network_coop.c"), "NAV_POINT_REFRESHES_PER_TICK")
    skulls = catalog["campaign_skulls"]
    assert skulls["prefix"] == "debug_ice_cream_flavor_status_"
    assert {"mythic", "catch", "black_eye", "thunderstorm"} <= set(skulls["names"])
    assert "force_coop" not in skulls["names"]
    outputs = catalog["custom_mode"]["conquest_outputs"]
    assert outputs["progress_requires"] == "mode.conquest_progress.v1"
    assert outputs["award_requires"] == "mode.conquest_awards.v1"
    assert catalog["custom_mode"]["infection_objectives"]["requires"] == "mode.infection_objectives.v1"
    assert catalog["custom_mode"]["survival_score"]["requires"] == "mode.survival_score.v1"
    assert catalog["firefight_host"]["objectives_require"] == "campaign.firefight_objectives.v1"
    host = catalog["firefight_host"]
    assert "8 hostile UNSC" in host["selection"]
    airlift = host["airlift"]
    assert airlift["requires"] == "campaign.firefight_airlift.v1"
    assert requirements[airlift["requires"]]["scope"] == "campaign"
    assert airlift["setting"] == "network.firefight_require_airlift"
    assert (airlift["unsc"], airlift["covenant"]) == ("ff_pelican", "ff_spirit")
    assert requirements[outputs["lock_requires"]]["scope"] == "multiplayer"
    assert "gs_hill_<id>_locked" in outputs["lock_input"]
    assert "gs_hill_<id>_blue_progress" in outputs["progress_groups"]
    assert requirements[outputs["requires"]]["scope"] == "multiplayer"
    assert "gs_hill_<id>_red" in outputs["groups"]
    assert settings["display.max_fps"]["default_text"] != "73"
    assert settings["display.scoreboard_stats"]["default_text"] == "false"
    assert "co-op" in settings["display.scoreboard_stats"]["help"].lower()
    if "launcher.halo2_extended_menu" in settings:
        for key in ("launcher.ark_preview", "launcher.halo2_rukus", "launcher.halo3_basic_menus"):
            assert settings[key]["default_text"] == "false"
        assert settings["launcher.halo2_all_levels"]["default_text"] == "true"
        assert settings["launcher.halo3_center_reticle"]["default_text"] == "false"
        assert settings["launcher.odst_flat_visor"]["default_text"] == "false"
        renderer = settings["launcher.ark_renderer"]
        assert renderer["default_text"] == "ark_default"
        assert renderer["choices"] == ["ark_default", "vulkan", "d3d11", "d3d12", "gl", "bgfx-gl"]
        for key in ("launcher.halo2_materials", "launcher.halo2_shadows"):
            assert settings[key]["default_text"] == "ark_default"
            assert settings[key]["choices"] == ["ark_default", "full", "cheap"] + (["off"] if key.endswith("_shadows") else [])
    if "display.frames_in_flight" in settings:
        assert settings["display.menu_max_fps"]["default_text"] == "0"
        assert "lobby" in settings["display.menu_max_fps"]["help"]
    if "network.workshop_url" in settings:
        assert settings["network.workshop_downloads"]["choices"] == ["ask", "always", "never"]
        assert settings["network.workshop_downloads_limit_mb"]["default_text"] == "1024"
    if "vr.height" in settings:
        assert settings["vr.height"]["choices"] == ["standing", "real_size", "seated"]
        assert settings["vr.standing_trim"]["default_text"] == "0.0"
        assert settings["vr.readout_size"]["default_text"] == "1.25"
        assert settings["vr.waypoint_size"]["default_text"] == "0.45"
    assert any(item.get("choices") for item in settings.values())


@pytest.mark.skipif(os.name != "nt", reason="Windows companion")
def test_ark_recovery_checks_installed_runtime(tmp_path, monkeypatch):
    from zipfile import ZipFile
    import forerunner_playtest as fp
    import spark_runtime

    current = tmp_path / "Latest"
    kit = current / "maps/bloodgulch.map"
    kit.parent.mkdir(parents=True)
    kit.write_bytes(b"daeh\x05\0\0\0" + bytes(4096))
    (current / fp.GAME_EXE).write_bytes(b"runtime")
    archive = tmp_path / "nightly.zip"
    pins = {}
    with ZipFile(archive, "w") as package:
        for name, key in fp.ARK_FILES.items():
            payload = name.encode()
            package.writestr(Path(name).name, payload)
            pins[key] = hashlib.sha256(payload).hexdigest()
        package.writestr("brokers.txt", "fixture")
        package.writestr("recomplauncher.json", "{}")
    monkeypatch.setattr(fp, "ARK_ARCHIVE_SHA256", fp.file_checksum(archive))
    component = dict(provider="ChupathingyCE", path="Ark/chupathingy.exe", revision="test", **pins)
    catalog = {"compatibility_components": [dict(component, mode=m) for m in ("halo2", "halo3", "halo3odst")]}
    def discover(path):
        assert path == current / fp.GAME_EXE
        return catalog
    monkeypatch.setattr(spark_runtime, "discover", discover)
    calls = []
    monkeypatch.setattr(fp, "require_idle_playtest", calls.append)
    for entry in catalog["compatibility_components"]:
        entry["sha256"] = "0" * 64
    with pytest.raises(ValueError, match="does not match"):
        fp.install_ark(current, archive)
    assert not (current / "Ark").exists() and not list(current.glob(".ark-stage-*"))
    for entry in catalog["compatibility_components"]:
        entry["sha256"] = pins["sha256"]
    def change_runtime(path):
        calls.append(path)
        if len(calls) == 2:
            (current / fp.GAME_EXE).write_bytes(b"replacement")
    calls.clear()
    monkeypatch.setattr(fp, "require_idle_playtest", change_runtime)
    with pytest.raises(ValueError, match="changed during Ark recovery"):
        fp.install_ark(current, archive)
    assert not (current / "Ark").exists() and not list(current.glob(".ark-stage-*"))
    assert (current / fp.GAME_EXE).read_bytes() == b"replacement"
    calls.clear()
    monkeypatch.setattr(fp, "require_idle_playtest", calls.append)
    dest = fp.install_ark(current, archive)
    assert calls == [current, current]
    assert fp.installed_ark(current, catalog)["status"] == "verified"
    assert (dest / "assets_halo/maps/bloodgulch.map").read_bytes() == kit.read_bytes()
    assert (dest / "saves").is_dir() and (dest / "cache").is_dir()


def test_ark_package_readback(tmp_path):
    from forerunner_playtest import installed_ark, file_checksum

    ark = tmp_path / "Ark"
    assert installed_ark(tmp_path, {}) == {"status": "unsupported"}
    entry = dict(provider="ChupathingyCE", path="Ark/chupathingy.exe", mode="halo3", revision="test")
    catalog = {"compatibility_components": [entry]}
    assert installed_ark(tmp_path, catalog)["status"] == "absent"
    ark.mkdir()
    for name in ("chupathingy.exe", "SDL3.dll", "LICENSE.txt", "THIRD-PARTY-NOTICES.txt"):
        (ark / name).write_text(name)
    entry.update(sha256=file_checksum(ark / "chupathingy.exe"), sdl_sha256=file_checksum(ark / "SDL3.dll"))
    catalog["compatibility_components"].append(dict(entry, mode="halo3odst"))
    result = installed_ark(tmp_path, catalog)
    assert result["status"] == "verified" and result["modes"] == ["halo3", "halo3odst"]
    assert not result["documentationVerified"]
    for mode in catalog["compatibility_components"]:
        mode.update(license_sha256=file_checksum(ark / "LICENSE.txt"),
                    notices_sha256=file_checksum(ark / "THIRD-PARTY-NOTICES.txt"))
    assert installed_ark(tmp_path, catalog)["documentationVerified"]
    newer = [dict(c, legacy_revision=c["revision"], legacy_sha256=c["sha256"],
                  legacy_notices_sha256=c["notices_sha256"], revision="new",
                  sha256="a" * 64, notices_sha256="b" * 64) for c in catalog["compatibility_components"]]
    candidate = {"compatibility_components": newer}
    old = installed_ark(tmp_path, candidate)
    assert old["status"] == "verified" and old["expectedRevision"] == "test"
    for c in newer:
        c["legacy_notices_sha256"] = "c" * 64
    assert installed_ark(tmp_path, candidate)["status"] != "verified"
    incomplete = entry.pop("notices_sha256")
    with pytest.raises(ValueError, match="Incomplete Ark license"):
        installed_ark(tmp_path, catalog)
    entry["notices_sha256"] = incomplete
    for name in ("LICENSE.txt", "THIRD-PARTY-NOTICES.txt"):
        (ark / name).write_text("wrong package")
        result = installed_ark(tmp_path, catalog)
        assert result["status"] == "mismatch" and not result["documentationVerified"]
        (ark / name).write_text(name)
    alternate = ark / "forerunner-odst.exe"
    catalog["compatibility_components"][1]["offline_component"] = dict(
        path="Ark/forerunner-odst.exe", sdl_sha256=entry["sdl_sha256"], sha256=entry["sha256"])
    assert "odst_sha256" not in installed_ark(tmp_path, catalog)
    alternate.write_text("untrusted")
    assert installed_ark(tmp_path, catalog)["status"] == "mismatch"
    (ark / "odst").mkdir()
    (ark / "odst/THIRD-PARTY-NOTICES.txt").write_text("notices")
    catalog["compatibility_components"][1]["offline_component"]["notices_sha256"] = file_checksum(
        ark / "odst/THIRD-PARTY-NOTICES.txt")
    alternate.unlink()
    assert installed_ark(tmp_path, catalog)["status"] == "mismatch"
    alternate.write_text("chupathingy.exe")
    result = installed_ark(tmp_path, catalog)
    assert result["status"] == "verified" and result["odst_sha256"] == entry["sha256"]
    offline = catalog["compatibility_components"][1]["offline_component"]
    offline["revision"] = "preview"
    entry["preview_component"] = dict(offline, notices="Ark/odst/THIRD-PARTY-NOTICES.txt")
    assert installed_ark(tmp_path, catalog)["status"] == "verified"
    # Older catalogs omit patch_level on both titles. New ones must agree.
    firefight = catalog["compatibility_components"][1]["offline_firefight"] = {"patch_level": 12}
    assert installed_ark(tmp_path, catalog)["status"] == "verified"
    offline["patch_level"] = entry["preview_component"]["patch_level"] = 28
    with pytest.raises(ValueError, match="offline patch level"):
        installed_ark(tmp_path, catalog)
    firefight["patch_level"] = 28
    assert installed_ark(tmp_path, catalog)["status"] == "verified"
    for key in ("notices", "revision", "path", "sha256", "notices_sha256", "patch_level"):
        preview = entry["preview_component"]
        original = preview[key]
        preview[key] = "wrong"
        with pytest.raises(ValueError, match="Inconsistent Ark Preview"):
            installed_ark(tmp_path, catalog)
        preview[key] = original
    (ark / "SDL3.dll").write_text("changed")
    (ark / "LICENSE.txt").unlink()
    result = installed_ark(tmp_path, catalog)
    assert result["status"] == "mismatch" and len(result["issues"]) == 2
    assert result["sdl_sha256"] != entry["sdl_sha256"]
    catalog["compatibility_components"][1]["revision"] = "other"
    with pytest.raises(ValueError, match="Inconsistent Ark"):
        installed_ark(tmp_path, catalog)


@pytest.mark.skipif(os.name != "nt", reason="Windows-only Ark installer")
def test_offline_component_install_requires_both_pins_and_preserves_profiles(tmp_path, monkeypatch):
    import forerunner_playtest as fp
    import spark_runtime

    current = tmp_path / "Latest"
    ark = current / "Ark"
    ark.mkdir(parents=True)
    kit = tmp_path / "kit"
    kit.mkdir()
    for name in ("chupathingy.exe", "SDL3.dll", "LICENSE.txt", "THIRD-PARTY-NOTICES.txt", "config.toml"):
        (ark / name).write_text(name)
    exe = kit / "forerunner-odst.exe"
    notices = kit / "THIRD-PARTY-NOTICES.txt"
    exe.write_text("patched")
    notices.write_text("notice")
    dll = fp.file_checksum(ark / "SDL3.dll")
    catalog = {"compatibility_components": [dict(
        mode="halo3odst", path="Ark/chupathingy.exe", provider="ChupathingyCE", revision="test",
        sha256=fp.file_checksum(ark / "chupathingy.exe"), sdl_sha256=dll,
        offline_component=dict(path="Ark/forerunner-odst.exe", sdl_sha256=dll,
                               sha256=fp.file_checksum(exe), notices_sha256=fp.file_checksum(notices)))]}
    monkeypatch.setattr(spark_runtime, "discover", lambda path: catalog)
    monkeypatch.setattr(fp, "require_idle_playtest", lambda path: None)
    for target in (exe, notices):
        original = target.read_bytes()
        target.write_text("wrong")
        with pytest.raises(ValueError, match="does not match"):
            fp.install_ark_odst(current, kit)
        assert not (ark / "odst").exists() and not (ark / exe.name).exists()
        target.write_bytes(original)
    assert fp.install_ark_odst(current, kit) == ark / exe.name
    assert fp.installed_ark(current, catalog)["status"] == "verified"
    save = ark / "odst/saves/test"
    save.write_text("keep")
    with pytest.raises(ValueError, match="existing"):
        fp.install_ark_odst(current, kit)
    assert save.read_text() == "keep" and (ark / "config.toml").read_text() == "config.toml"


@pytest.mark.skipif(os.name != "nt", reason="Windows-only ODST co-promotion")
def test_odst_update_arguments(monkeypatch):
    import sys
    import forerunner_playtest as fp
    calls = []
    monkeypatch.setattr(fp, "update_windows64", lambda root, ninja, **options: calls.append((ninja, options)))
    monkeypatch.setattr(sys, "argv", ["playtest", "--update-windows64", "ninja.exe", "--install-ark-odst", "kit"])
    fp.main()
    assert len(calls) == 1 and str(calls[0][0]) == "ninja.exe" and calls[0][1] == {"odst_payload": Path("kit")}
    sys.argv.append("--verify-windows64")
    with pytest.raises(SystemExit):
        fp.main()
    assert len(calls) == 1


@pytest.mark.skipif(os.name != "nt", reason="Windows-only ODST co-promotion")
@pytest.mark.parametrize("case", ["update", "unchanged", "missing", "old_exe", "old_notices", "new_exe",
                                  "new_notices", "license", "dll", "during_smoke", "locked",
                                  "base_only", "base_mismatch", "base_changed", "companion_changed",
                                  "orphan_notices", "profile_only", "companion_added"])
def test_odst_runtime_update_is_one_transaction(tmp_path, monkeypatch, case):
    from contextlib import nullcontext
    import forerunner_playtest as fp
    import mcc_native_smoke
    import net_compare
    import spark_runtime

    current, kit = tmp_path / "Latest", tmp_path / "kit"
    candidate = tmp_path / "build/windows64/halo.exe"
    candidate.parent.mkdir(parents=True)
    candidate.write_bytes(b"new runtime")
    kit.mkdir()
    for name in ("maps/ui.map", "SDL3.dll", "config.toml", fp.MAP_INDEX, "halo.exe", fp.GAME_EXE,
                 "Ark/chupathingy.exe", "Ark/SDL3.dll", "Ark/LICENSE.txt", "Ark/THIRD-PARTY-NOTICES.txt",
                 "Ark/config.toml", "Ark/odst/config.toml", "Ark/odst/cache/data", "Ark/odst/saves/profile",
                 *fp.ODST_FILES):
        path = current / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(b"old runtime" if name in ("halo.exe", fp.GAME_EXE) else name.encode())
    exe, notices = (current / name for name in fp.ODST_FILES)
    new_exe, new_notices = kit / exe.name, kit / notices.name
    new_exe.write_bytes(b"new child")
    new_notices.write_bytes(b"new notices")
    source = ("a" * 40, "verified")
    dll = fp.file_checksum(current / "Ark/SDL3.dll")

    def catalog(binary, license_file):
        offline = dict(path=fp.ODST_FILES[0], sdl_sha256=dll, sha256=fp.file_checksum(binary),
                       notices_sha256=fp.file_checksum(license_file))
        return dict(build=dict(commit=source[0][:10]), compatibility_components=[dict(
            path="Ark/chupathingy.exe", mode="halo3odst", revision="ark", provider="ChupathingyCE",
            sha256=fp.file_checksum(current / "Ark/chupathingy.exe"), sdl_sha256=dll, offline_component=offline)])

    old = catalog(exe, notices)
    no_payload = case in ("unchanged", "missing", "companion_changed", "orphan_notices",
                          "base_only", "base_mismatch", "base_changed", "profile_only", "companion_added")
    new = old if no_payload and case != "missing" else catalog(new_exe, new_notices)
    success = case in ("update", "unchanged", "base_only", "profile_only")
    if case in ("base_only", "base_mismatch", "base_changed", "profile_only", "companion_added"):
        exe.unlink()
        notices.unlink()
    if case == "profile_only":
        for name in ("chupathingy.exe", "SDL3.dll", "LICENSE.txt", "THIRD-PARTY-NOTICES.txt"):
            (current / "Ark" / name).unlink()
    if case == "orphan_notices":
        exe.unlink()
    if case == "base_mismatch":
        new = dict(old, compatibility_components=[dict(old["compatibility_components"][0], sha256="0" * 64)])
    monkeypatch.setattr(spark_runtime, "discover", lambda path: old if path == current / fp.GAME_EXE else new)
    monkeypatch.setattr(fp, "update_source", lambda root: source)
    monkeypatch.setattr(fp, "require_idle_playtest", lambda path: None)
    monkeypatch.setattr(fp, "installed_acceptance_maps", lambda path: [])
    monkeypatch.setattr(fp, "validate_installed_pairs", lambda *args: {})
    monkeypatch.setattr(fp, "scratch_admission", lambda *args: nullcontext())
    monkeypatch.setattr(net_compare, "qa_batch", lambda *args: nullcontext())
    monkeypatch.delenv("FORERUNNER_OPENREMIX_SHA256", raising=False)
    bad = {"old_exe": exe, "old_notices": notices, "new_exe": new_exe, "new_notices": new_notices,
           "license": current / "Ark/LICENSE.txt", "dll": current / "Ark/SDL3.dll"}
    if case in bad:
        bad[case].write_bytes(b"" if case == "license" else b"wrong pin")
    expected = {p: p.read_bytes() for p in current.rglob("*") if p.is_file()}

    def smoke(args):
        if case in ("during_smoke", "base_changed", "companion_changed", "companion_added"):
            changed = current / "Ark/SDL3.dll" if case == "base_changed" else exe
            expected[changed] = b"changed while validating"
            changed.write_bytes(expected[changed])
        return 0

    monkeypatch.setattr(mcc_native_smoke, "run_smoke", smoke)
    if case == "locked":
        replace = os.replace

        def locked(src, dst):
            if dst == current / fp.GAME_EXE:
                assert exe.read_bytes() == new_exe.read_bytes() and notices.read_bytes() == new_notices.read_bytes()
                raise PermissionError("locked")
            replace(src, dst)

        monkeypatch.setattr(os, "replace", locked)
    if success:
        expected[current / fp.GAME_EXE] = expected[current / "halo.exe"] = candidate.read_bytes()
        if case == "update":
            expected[exe], expected[notices] = new_exe.read_bytes(), new_notices.read_bytes()
        check = nullcontext()
    else:
        check = pytest.raises(PermissionError if case == "locked" else ValueError)
    with check:
        fp.verify_and_install_windows64(tmp_path, source=source,
                                      odst_payload=None if no_payload else kit)
    if success:
        import third_party_notices as credits
        expected[current / "LICENSE.txt"] = (fp.ROOT / "LICENSE").read_bytes()
        text = (current / credits.NAME).read_bytes()
        assert source[0].encode() in text and b"Copyright (c) 2015, Ben Vanik." in text
        assert b"OpenRemix Win64 supplemental dependency notices" not in text
        expected[current / credits.NAME] = text
    assert expected == {p: p.read_bytes() for p in current.rglob("*") if p.is_file()}
    assert not (tmp_path / "build/playtest-promotion").exists()


def test_installed_acceptance_maps(tmp_path):
    from forerunner_playtest import installed_acceptance_maps

    folder = tmp_path / "mcc_maps"
    folder.mkdir()
    assert installed_acceptance_maps(tmp_path) == ["megaworld_19_playtest", "zombie_apocalypse_restored"]
    for suffix in (".map", ".spark-mode.json"):
        pair = [folder / (name + suffix) for name in
                ("megaworld_19_extraction_supply", "zombie_apocalypse_enhanced_kit")]
        for path in pair:
            path.touch()
        # Even a lone sidecar or a lone map must reach the missing-file guard.
        assert installed_acceptance_maps(tmp_path) == [
            "megaworld_19_extraction_supply", "zombie_apocalypse_restored", "zombie_apocalypse_enhanced_kit"]
        for path in pair:
            path.unlink()


def test_playtest_replacement_scope_and_recovery(tmp_path, monkeypatch):
    import forerunner_playtest as p

    current, build = tmp_path / "Latest", tmp_path / "build"
    stage = build / "stage"
    for folder in (stage, current):
        (folder / "mcc_maps").mkdir(parents=True)
    untouched = current / "mcc_maps/owner.map"
    untouched.write_bytes(b"original map")
    (current / "mcc_maps/owner.notes").write_bytes(b"owner notes")
    names = ["halo.exe", "forerunner.exe", "SDL3.dll", "config.toml", "mcc_maps/edited.map"]
    for name in names:
        (current / name).write_bytes(b"original")
    pins = {}
    for name in ("halo.exe", "mcc_maps/edited.map", "mcc_maps/new.map"):
        (stage / name).write_bytes(b"replacement")
        pins[name] = p.file_checksum(stage / name)
    checksum = p.file_checksum
    calls = []
    monkeypatch.setattr(p, "require_idle_playtest", lambda path: calls.append(path))

    with pytest.raises(ValueError, match="Only Latest"):
        p.install_payload(tmp_path, build, tmp_path / "Previous", stage, pins)
    assert not (tmp_path / "Previous").exists()
    assert not (build / "playtest-promotion").exists()

    def checksum_after_replace(path):
        assert path.name != untouched.name
        if path == current / p.GAME_EXE and path.read_bytes() == b"replacement":
            return "0" * 64
        return checksum(path)

    monkeypatch.setattr(p, "file_checksum", checksum_after_replace)
    with pytest.raises(ValueError, match="Post-install verification"):
        p.install_payload(tmp_path, build, current, stage, pins)
    assert calls == [current, current]
    assert all((current / name).read_bytes() == b"original" for name in names)
    assert not (current / "mcc_maps/new.map").exists()
    assert untouched.read_bytes() == b"original map"
    assert not (build / "playtest-promotion").exists()

    def start_during_backup(path):
        if (build / "playtest-promotion/rollback" / p.RECEIPT).is_file():
            raise RuntimeError("Latest is running")

    monkeypatch.setattr(p, "require_idle_playtest", start_during_backup)
    with pytest.raises(RuntimeError, match="Latest is running"):
        p.install_payload(tmp_path, build, current, stage, pins)
    assert all((current / name).read_bytes() == b"original" for name in names)
    assert not (build / "playtest-promotion").exists()


@pytest.mark.parametrize("when", ["before", "during", "new_map"])
def test_promotion_preserves_late_owner_files(tmp_path, monkeypatch, when):
    import forerunner_playtest as p

    current, build = tmp_path / "Latest", tmp_path / "build"
    stage = build / "stage"
    for folder in (current, stage):
        (folder / "mcc_maps").mkdir(parents=True)
    for name in ("halo.exe", p.GAME_EXE, "SDL3.dll", "config.toml"):
        (current / name).write_bytes(b"original")
    extra = "mcc_maps/new.map" if when == "new_map" else p.MAP_INDEX
    pins = {}
    for name in ("halo.exe", extra):
        (stage / name).write_bytes(b"candidate")
        pins[name] = p.file_checksum(stage / name)
    if when == "before":
        (current / extra).write_bytes(b"owner")

    def after_backup(folder):
        if when != "before" and (build / "playtest-promotion/rollback" / p.RECEIPT).exists():
            (folder / extra).write_bytes(b"owner")

    monkeypatch.setattr(p, "require_idle_playtest", after_backup)
    if when == "new_map":
        with pytest.raises(ValueError, match="New file appeared"):
            p.install_payload(tmp_path, build, current, stage, pins)
    else:
        p.install_payload(tmp_path, build, current, stage, pins)
    assert (current / extra).read_bytes() == b"owner"
    assert (current / p.GAME_EXE).read_bytes() == (current / "halo.exe").read_bytes() == (
        b"original" if when == "new_map" else b"candidate")
    assert (current / "config.toml").read_bytes() == b"original"


def test_promotion_restores_unlocked_files_after_rollback_conflict(tmp_path, monkeypatch):
    import forerunner_playtest as p

    current, build = tmp_path / "Latest", tmp_path / "build"
    stage = build / "stage"
    current.mkdir()
    stage.mkdir(parents=True)
    for name in ("halo.exe", p.GAME_EXE, "SDL3.dll", "config.toml"):
        (current / name).write_bytes(b"original")
    pins = {}
    for name in ("halo.exe", "SDL3.dll"):
        (stage / name).write_bytes(b"candidate")
        pins[name] = p.file_checksum(stage / name)
    monkeypatch.setattr(p, "require_idle_playtest", lambda path: None)
    replace = os.replace

    def conflict(src, dest):
        if dest.name == p.GAME_EXE:
            owner = tmp_path / "other.dll"
            owner.write_bytes(b"other installation")
            replace(owner, current / "SDL3.dll")
            raise PermissionError("locked")
        replace(src, dest)

    monkeypatch.setattr(os, "replace", conflict)
    with pytest.raises(RuntimeError, match="SDL3.dll: destination changed"):
        p.install_payload(tmp_path, build, current, stage, pins)
    assert (current / "SDL3.dll").read_bytes() == b"other installation"
    assert (current / "halo.exe").read_bytes() == (current / p.GAME_EXE).read_bytes() == b"original"
    p.check_rollback(build / "playtest-promotion/rollback")


def test_windows_playtest_executable_names(tmp_path, monkeypatch):
    import stat
    import forerunner_playtest as p

    current, build = tmp_path / "Latest", tmp_path / "build"
    stage = build / "stage"
    current.mkdir()
    stage.mkdir(parents=True)
    for name in ("halo.exe", "SDL3.dll", "config.toml"):
        (current / name).write_bytes(b"original")
    monkeypatch.setattr(p, "require_idle_playtest", lambda *args: None)

    def install(data):
        binary = stage / "halo.exe"
        binary.write_bytes(data)
        p.install_payload(tmp_path, build, current, stage, {"halo.exe": p.file_checksum(binary)})

    install(b"first")
    install(b"second")
    replace = os.replace

    notice = current / "THIRD-PARTY-NOTICES.txt"
    candidate = stage / notice.name
    notice.write_bytes(b"previous")
    candidate.write_bytes(b"updated")
    license_file = current / "LICENSE.txt"
    license_source = stage / license_file.name
    license_source.write_bytes(b"license")
    plan = {license_file: (license_source, None, p.file_checksum(license_source)),
            notice: (candidate, p.file_checksum(notice), p.file_checksum(candidate))}

    def fail_notice(src, dest):
        if dest == notice:
            assert (current / "forerunner.exe").read_bytes() == b"third"
            raise PermissionError("notice locked")
        replace(src, dest)

    with monkeypatch.context() as patch:
        patch.setattr(os, "replace", fail_notice)
        binary = stage / "halo.exe"
        binary.write_bytes(b"third")
        with pytest.raises(PermissionError, match="notice locked"):
            p.install_payload(tmp_path, build, current, stage, {"halo.exe": p.file_checksum(binary)},
                              staged_notices=plan)
    assert not license_file.exists()
    assert notice.read_bytes() == b"previous"
    assert all((current / name).read_bytes() == b"second" for name in ("halo.exe", "forerunner.exe"))

    def locked(src, dest):
        if dest.name == "forerunner.exe":
            raise PermissionError("locked")
        replace(src, dest)

    with monkeypatch.context() as patch:
        patch.setattr(os, "replace", locked)
        with pytest.raises(PermissionError, match="locked"):
            install(b"failed")
    game, legacy = current / "forerunner.exe", current / "halo.exe"
    assert game.read_bytes() == legacy.read_bytes() == b"second"
    assert (current / "config.toml").read_bytes() == b"original"
    if os.name == "nt":
        assert legacy.stat().st_file_attributes & stat.FILE_ATTRIBUTE_HIDDEN
        assert not game.stat().st_file_attributes & stat.FILE_ATTRIBUTE_HIDDEN


def test_ce_frame_window(tmp_path):
    from forerunner_playtest import lighting_frame_stats

    path = tmp_path / "frames.csv"
    path.write_text("frame\t0\t700\tui\nframe\t10\t120\tLongest@ce\nframe\t14\t500\tlongest@ce\n"
                    "frame\t15\t30\tlongest@ce\nframe\t16\t40\tlongest@ce\nframe\t17\t800\tui\n")
    stats = lighting_frame_stats(path, "longest")
    assert stats["frames"] == 2 and stats["worst_ms"] == 40 and stats["mean_ms"] == 35
    assert lighting_frame_stats(path, "prisoner") is None


def _lighting_export(tmp_path):
    import forerunner_playtest as p

    for name in (p.GAME_EXE, "SDL3.dll", "maps/ui.map", "maps_ce/bitmaps.map",
                 "maps_ce/loc.map", "maps_ce/sounds.map"):
        target = tmp_path / "Latest" / name
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(name.encode())
    cache = tmp_path / "longest.map"
    header = bytearray(2048)
    header[:8] = b"daeh" + (609).to_bytes(4, "little")
    header[-4:] = b"toof"
    return cache, header


@pytest.mark.parametrize("change", ["scenario", "sidecar"])
def test_lighting_rejects_export_change_before_profile(tmp_path, monkeypatch, change):
    from contextlib import nullcontext
    import forerunner_playtest as p
    import net_compare
    import spark_runtime

    (tmp_path / "build").mkdir()
    cache, header = _lighting_export(tmp_path)
    header[96] = 1
    cache.write_bytes(header)
    checksum = p.file_checksum

    def pin(source):
        if source == cache and change == "scenario":
            header[96] = 0
            cache.write_bytes(header)
        return checksum(source)

    def discover(*args, **kwargs):
        if change == "sidecar":
            cache.with_suffix(".spark-mode.json").write_text("{}")
        return {"process_entrypoints": ["--spark-check-map"], "build": {"commit": "12345678"}}

    monkeypatch.setattr(p, "file_checksum", pin)
    monkeypatch.setattr(spark_runtime, "discover", discover)
    monkeypatch.setattr(net_compare, "qa_batch", lambda *args: nullcontext())
    monkeypatch.setattr(p, "scratch_admission", lambda *args: nullcontext())
    monkeypatch.setattr(net_compare, "run_owned", lambda *args, **kw: pytest.fail("mixed export launched"))
    with pytest.raises(ValueError, match="CE609 multiplayer|mode appeared"):
        p.launch_spark_map(tmp_path, cache, lighting=True, installed=True)
    assert not (tmp_path / "playtest-data").exists()
    assert not list((tmp_path / "build").iterdir())


def test_standalone_ce_lighting_only(tmp_path, monkeypatch):
    import forerunner_playtest as p
    import spark_runtime

    cache, header = _lighting_export(tmp_path)
    cache.write_bytes(header)
    mode = cache.with_suffix(".spark-mode.json")
    runs = []
    monkeypatch.setattr(p, "run_private_pair", lambda *args, **kwargs: runs.append(args))
    monkeypatch.setattr(spark_runtime, "discover", lambda *args, **kwargs: {
        "process_entrypoints": ["--spark-check-map"], "build": {"commit": "12345678"}})
    with pytest.raises(ValueError, match="CE609 multiplayer"):
        p.launch_spark_map(tmp_path, cache, lighting=True, installed=True)
    header[96] = 1
    cache.write_bytes(header)
    with pytest.raises(ValueError, match="matching mode"):
        p.launch_spark_map(tmp_path, cache, installed=True)
    with pytest.raises(ValueError, match="matching mode"):
        p.launch_spark_map(tmp_path, mode, lighting=True, installed=True)
    p.launch_spark_map(tmp_path, cache, lighting=True, installed=True)
    _, inputs, sources, pins, report, *_ = runs[0]
    assert inputs["map"] == "maps_ce/longest.map" and pins["map"] == p.file_checksum(cache)
    assert all("mode" not in value for value in (inputs, sources, pins, report))
    mode.write_text("broken")
    with pytest.raises(ValueError, match="Invalid Spark mode"):
        p.launch_spark_map(tmp_path, cache, lighting=True, installed=True)
    assert len(runs) == 1

    mode.unlink()
    dev = tmp_path / "build/windows64"
    dev.mkdir(parents=True)
    for name in ("halo.exe", "SDL3.dll", *p.OPENREMIX_FILES):
        (dev / name).write_bytes(name.encode())
    p.launch_spark_map(tmp_path, cache, renderer="vulkan", lighting=True)
    for name in p.OPENREMIX_FILES:
        assert runs[-1][1][name] == name
        assert runs[-1][3][name] == p.file_checksum(dev / name)
    (dev / p.OPENREMIX_FILES[-1]).unlink()
    with pytest.raises(ValueError, match="Missing or linked"):
        p.launch_spark_map(tmp_path, cache, renderer="vulkan", lighting=True)
    p.launch_spark_map(tmp_path, cache, renderer="gl", lighting=True)
    assert p.OPENREMIX_FILES[0] not in runs[-1][1]


def test_filtered_provider_private_only():
    import forerunner_playtest as p
    import third_party_notices as notices

    pins = {"remix.dll": p.PRIVATE_FILTERED_PROVIDER, **notices.OPENREMIX_0014_DOCUMENTS}
    p.verify_openremix_notices(pins)
    for name in notices.OPENREMIX_0014_DOCUMENTS:
        with pytest.raises(ValueError, match="0015 notice mismatch"):
            p.verify_openremix_notices({**pins, name: "0" * 64})
    with pytest.raises(ValueError, match="pending rendered acceptance"):
        p.verify_openremix_notices(pins, promotion=True)


def test_private_trace_selection_and_staging(tmp_path, monkeypatch):
    from contextlib import nullcontext
    from types import SimpleNamespace
    import forerunner_playtest as p
    import net_compare
    import spark_runtime
    import third_party_notices

    latest = tmp_path / "Latest"
    dev = tmp_path / "build/windows64"
    candidate = p.built_openremix_files(tmp_path / "build")
    for folder, names in ((latest, (p.GAME_EXE, "SDL3.dll", "maps/ui.map", "maps_ce/bitmaps.map",
                                    "maps_ce/loc.map", "maps_ce/sounds.map", *p.OPENREMIX_FILES)),
                          (dev, ("halo.exe", "SDL3.dll", *p.OPENREMIX_FILES))):
        for name in names:
            target = folder / name
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes((folder.name + name).encode())
    for name, target in candidate.items():
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(("trial" + name).encode())
    approved = p.file_checksum(latest / "remix.dll")
    monkeypatch.setattr(third_party_notices, "OPENREMIX_WIN64_SHA256", approved)
    monkeypatch.setattr(spark_runtime, "discover", lambda *args, **kwargs: {
        "process_entrypoints": ["--spark-check-map"], "build": {"commit": "12345678"}})
    monkeypatch.setattr(net_compare, "qa_batch", lambda root, op: nullcontext(SimpleNamespace(compact=True)))
    monkeypatch.setattr(p, "record_playtest_result", lambda *args, **kwargs: None)
    launches = []

    def inspect(command, *, cwd, env, operation, **options):
        report = json.loads((Path(env["HALO_LOG_ROOT"]) / "launch.json").read_text())
        for name in p.OPENREMIX_FILES:
            assert p.file_checksum(cwd / name) == report[name]["sha256"]
        assert report.get("requireRgbMasks", False) == (env.get("HALO_WORLD_TRACING") == "ray")
        assert report.get("requireSpecularTints", False) == (env.get("HALO_WORLD_TRACING") == "ray")
        if report.get("materialViews"):
            assert env["HALO_FRAME_HITCHES"] == "67" and "HALO_TEST_INPUT" not in env
            assert all(name in env["HALO_NETWORK_TEST_CUES"] for name in report["materialViews"])
        else:
            assert "HALO_FRAME_HITCHES" not in env
        launches.append((operation, env.get("HALO_WORLD_TRACING"), report["remix.dll"]["sha256"],
                         (cwd / p.OPENREMIX_FILES[1]).read_bytes()))
        return SimpleNamespace(returncode=0)

    monkeypatch.setattr(net_compare, "run_owned", inspect)
    monkeypatch.setenv("HALO_WORLD_TRACING", "path")
    header = bytearray(2048)
    header[:8] = b"daeh" + (609).to_bytes(4, "little")
    header[-4:] = b"toof"
    header[96] = 1
    cache = tmp_path / "trial.map"
    cache.write_bytes(header)
    args = (tmp_path, cache, "vulkan", True)
    trial = p.file_checksum(candidate["remix.dll"])
    p.launch_spark_map(*args)
    p.launch_spark_map(*args, installed=True, world_tracing="path")
    with pytest.raises(ValueError, match="requires --world-tracing"):
        p.launch_spark_map(*args, require_rgb_masks=True)
    with pytest.raises(ValueError, match="requires --world-tracing"):
        p.launch_spark_map(*args, require_specular_tints=True)
    p.launch_spark_map(*args, provider_sha=trial, world_tracing="ray", require_rgb_masks=True,
                       require_specular_tints=True, material_views=True)
    with pytest.raises(ValueError, match="SHA-256 mismatch"):
        p.launch_spark_map(*args, provider_sha=approved, world_tracing="ray")
    with pytest.raises(ValueError, match="development tracing"):
        p.launch_spark_map(*args, installed=True, provider_sha=trial, world_tracing="ray")
    with pytest.raises(ValueError, match="vulkan"):
        p.launch_spark_map(tmp_path, cache, "gl", True, world_tracing="ray")
    (latest / "remix.dll").write_bytes(b"changed")
    with pytest.raises(ValueError, match="SHA-256 mismatch"):
        p.launch_spark_map(*args)
    assert launches == [("lighting vulkan", None, approved, b"LatestOpenRemix-LICENSE.txt"),
                        ("lighting tracing", "path", approved, b"LatestOpenRemix-LICENSE.txt"),
                        ("lighting tracing", "ray", trial, b"trialOpenRemix-LICENSE.txt")]
    isolated = tmp_path / "build/qa-remix-test"
    isolated.mkdir()
    for name in ("halo.exe", "SDL3.dll", *p.OPENREMIX_FILES):
        (isolated / name).write_bytes(("isolated" + name).encode())
    pin = p.file_checksum(isolated / "remix.dll")
    with pytest.raises(ValueError, match="isolated"):
        p.launch_spark_map(*args, private_tracing_build=dev, provider_sha=pin, world_tracing="path")
    with pytest.raises(ValueError, match="SHA-256 mismatch"):
        p.launch_spark_map(*args, private_tracing_build=isolated, provider_sha=trial, world_tracing="path")
    p.launch_spark_map(*args, private_tracing_build=isolated, provider_sha=pin, world_tracing="path")
    assert launches[-1] == ("lighting tracing", "path", pin, b"isolatedOpenRemix-LICENSE.txt")
    # A promoted provider must also work for later unpinned development
    # captures. A neighboring private build must never silently replace it.
    monkeypatch.setattr(third_party_notices, "OPENREMIX_0014_SHA256", pin)
    monkeypatch.setattr(third_party_notices, "OPENREMIX_0014_DOCUMENTS",
                        {name: p.file_checksum(isolated / name) for name in p.OPENREMIX_FILES[1:]})
    (latest / "remix.dll").write_bytes((isolated / "remix.dll").read_bytes())
    with pytest.raises(ValueError, match="notice mismatch"):
        p.launch_spark_map(*args, world_tracing="path")
    for name in p.OPENREMIX_FILES[1:]:
        (latest / name).write_bytes((isolated / name).read_bytes())
    p.launch_spark_map(*args, world_tracing="path")
    assert launches[-1] == ("lighting tracing", "path", pin, b"isolatedOpenRemix-LICENSE.txt")


def test_material_views_require_both_positions_in_order(tmp_path, monkeypatch):
    import forerunner_playtest as p
    import struct

    monkeypatch.setattr(p, "lighting_frame_stats", lambda *args: {"frames": 1500})
    frame = struct.pack("<2sI4xIIiiHHII16x", b"BM", 62, 54, 40, 2, -1, 1, 32, 0, 8) + bytes(range(8))
    (tmp_path / "frame00600.bmp").write_bytes(frame)
    second_frame = tmp_path / "frame01500.bmp"

    def check(first, second, middle=-4.6):
        for index in (1020, 1080, 1140):
            (tmp_path / f"frame{index:05d}.bmp").write_bytes(frame)
        (tmp_path / "runtime.log").write_text("renderer=bgfx-vulkan\n" + "".join(
            f"network test: tick {tick} player 0: | local 0 camera ({x} 18.2 -1.3)\n"
            f"bgfx: screenshot {tmp_path}/frame{index:05d}.bmp\n"
            for tick, x, index in ((360, first, 600), (810, -4.1, 1020),
                                   (870, middle, 1080), (930, -5.1, 1140), (1200, second, 1500))))
        p.record_playtest_result(tmp_path, tmp_path, "vulkan", False, 0,
                                 standalone=True, material_views=True)

    with pytest.raises(RuntimeError, match="invalid qa_grazing"):
        check(-3.7, -5.5)
    second_frame.write_bytes(frame)
    for pair in ((-5.5, -3.7), (-3.7, -3.7), (0, -5.5)):
        with pytest.raises(RuntimeError, match="Missing fixed material camera"):
            check(*pair)
    with pytest.raises(RuntimeError, match="ordered material camera sweep"):
        check(-3.7, -5.5, -3.9)
    check(-3.7, -5.5)


def test_trace_receipt_requires_matching_composite(tmp_path, monkeypatch):
    import forerunner_playtest as p

    import struct
    frame = struct.pack("<2sI4xIIiiHHII16x", b"BM", 62, 54, 40, 2, -1, 1, 32, 0, 8)
    (tmp_path / "frame00001.bmp").write_bytes(frame + bytes(range(8)))
    monkeypatch.setattr(p, "lighting_receipt", lambda stage: {"scene": "# Forerunner BSP 2 map trial@ce"})
    (tmp_path / "debug.txt").write_text("Custom Edition map trial@ce: 12 tags, 2 model parts (loaded)\n")
    done = "OpenRemix preview: live BSP composited before the HUD at 640x480 (2 BSP coverage draws)\n"
    start = "OpenRemix preview: trial@ce BSP 2 uses 1 indirect bounces at 1 samples per pixel\n"

    def check(trace, mode="path", *, masks=False, tints=False):
        (tmp_path / "runtime.log").write_text("renderer=bgfx-vulkan\n" + trace)
        p.record_playtest_result(tmp_path, tmp_path, "vulkan", True, 0, expected_ce="trial",
                                 world_tracing=mode, require_rgb_masks=masks, require_specular_tints=tints)

    for trace in ("", start, done + start, start + start.replace("trial", "other") + done,
                  start + done.replace("640x480", "0x480"), start + done.replace("2 BSP", "0 BSP"),
                  start + "OpenRemix preview: continuing with the native raster view\n" + done,
                  start.replace("BSP 2", "BSP 0") + done, start.replace("1 indirect", "0 indirect") + done):
        with pytest.raises(RuntimeError, match="No path composite"):
            check(trace)
    check(start + done)
    check(start.replace("1 indirect", "2 indirect") + done)
    check(start.replace("1 indirect", "0 indirect") + done, "ray")

    upload = "OpenRemix preview: native RGB reflection masks 3/3 uploaded for TRIAL@ce BSP 2 (repeated mask)\n"
    fallback = upload.replace("repeated mask", "provider lacks RGB masks, using gloss only")
    for middle in ("", fallback, upload + fallback, upload.replace("3/3", "0/0"),
                   upload.replace("3/3", "2/3"), upload.replace("TRIAL", "OTHER"),
                   upload.replace("BSP 2", "BSP 3"), upload + start):
        with pytest.raises(RuntimeError, match="No complete RGB mask"):
            check(start + middle + done, masks=True)
    for trace in (upload + start + done, start + done + upload,
                  start + upload + done.replace("2 BSP", "0 BSP"),
                  start.replace("1 indirect", "0 indirect") + upload + done + start + done):
        with pytest.raises(RuntimeError, match="No complete RGB mask"):
            check(trace, masks=True)
    check(start + upload + done, masks=True)
    result = json.loads((tmp_path / "result.json").read_text())
    assert result["rgbMaskComposites"] == [["trial@ce", 2, 1, 3]]
    check(start.replace("1 indirect", "0 indirect") + upload + done, "ray", masks=True)

    tint = "OpenRemix preview: native specular tints on 7 materials for trial@ce BSP 2 (view dependent)\n"
    scalar = tint.replace("view dependent", "provider lacks tint binding, scalar finish only")
    for middle in ("", scalar, tint + scalar, tint.replace("7 materials", "0 materials"),
                   tint.replace("trial", "other"), tint.replace("BSP 2", "BSP 0"), tint + start):
        with pytest.raises(RuntimeError, match="No view-dependent specular tint"):
            check(start + middle + done, tints=True)
    check(start + tint + done, tints=True)
    with pytest.raises(RuntimeError, match="together in one BSP visit"):
        check(start + upload + done + start + tint + done, masks=True, tints=True)
    check(start + upload + tint + done, masks=True, tints=True)
    result = json.loads((tmp_path / "result.json").read_text())
    assert result["specularTintComposites"] == [["trial@ce", 2, 1, 7]]
    assert result["tracedMaterialComposites"] == [["trial@ce", 2, 1, 3, 7]]
    assert tint.split(": ", 1)[1].strip() in result["traceEvents"]


def test_vulkan_receipt_distinguishes_trace_from_native_fallback(tmp_path):
    import forerunner_playtest as p
    events = ["native irradiance in 9 of 9 opaque BSP sections",
              "native RGB reflection masks 3/3 uploaded for trial BSP 0 (repeated mask)",
              "native RGB reflection masks 0/3 uploaded for trial BSP 1 (provider lacks RGB masks, using gloss only)",
              "live BSP composited before the HUD at 640x480",
              "trial BSP 1 section 0 lightmap page 1 unavailable; keeping native rendering"]
    (tmp_path / "runtime.log").write_text("renderer=bgfx-vulkan\n" + "".join(
        f"OpenRemix preview: {event}\n" for event in events))
    p.record_playtest_result(tmp_path, tmp_path, "vulkan", False, 0)
    assert json.loads((tmp_path / "result.json").read_text())["traceEvents"] == events


def test_installed_export_uses_primary_and_paired_libraries(tmp_path, monkeypatch):
    import forerunner_playtest as p
    import spark_runtime

    current = tmp_path / "Latest"
    for name in (p.GAME_EXE, "SDL3.dll", "maps/ui.map", *p.OPENXR_FILES, *p.OPENREMIX_FILES):
        target = current / name
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(name.encode())
    cache = tmp_path / "test.map"
    cache.write_bytes(b"data")
    mode = cache.with_suffix(".spark-mode.json")
    mode.write_text(json.dumps({"fileName": cache.name, "cacheSha256": p.file_checksum(cache),
                                "requiredNativeFeatures": ["mode.identity.v1"]}))

    def discover(exe, required_features):
        assert exe == current / p.GAME_EXE
        assert required_features == ["mode.identity.v1"]
        return {"process_entrypoints": ["--spark-check-map"], "build": {"commit": "11223344"}}

    monkeypatch.setattr(spark_runtime, "discover", discover)
    runs = []
    monkeypatch.setattr(p, "run_private_pair", lambda *args, **kw: runs.append(args))
    p.launch_spark_map(tmp_path, mode, installed=True)
    _, inputs, sources, pins, report, *_ = runs[0]
    assert inputs["runtime"] == p.GAME_EXE
    assert report["runtimeRevision"] == "11223344"
    assert sources["map"] == cache and pins["mode"] == p.file_checksum(mode)
    for name in (*p.OPENXR_FILES, *p.OPENREMIX_FILES):
        assert sources[name] == current / name and inputs[name] == name
    (current / "OpenRemix-LICENSE.txt").unlink()
    with pytest.raises(ValueError, match="OpenRemix-LICENSE"):
        p.launch_spark_map(tmp_path, cache, installed=True)
    assert len(runs) == 1


def test_installed_identity_refuses_split_versions(tmp_path):
    import forerunner_playtest as p

    current = tmp_path / "Latest"
    current.mkdir()
    for name in (p.GAME_EXE, "halo.exe", "SDL3.dll"):
        (current / name).write_bytes(name.encode())
    with pytest.raises(ValueError, match="versions differ"):
        p.check_installed(tmp_path)


@pytest.mark.skipif(os.name != "nt", reason="Windows playtest")
def test_update_refuses_running_game_without_closing_it(tmp_path, monkeypatch):
    import forerunner_playtest as p

    def running(command, **options):
        assert "Previous" not in command[-1]
        assert "CloseMainWindow" not in command[-1] and "Stop-Process" not in command[-1]
        assert options["env"]["FORERUNNER_CURRENT_EXE"] == str(tmp_path / "halo.exe")
        assert options["env"]["FORERUNNER_ARK_EXE"] == str(tmp_path / "Ark/chupathingy.exe")
        assert "$env:FORERUNNER_ARK_EXE" in command[-1] and "chupathingy" in command[-1]
        return p.subprocess.CompletedProcess(command, 2)

    monkeypatch.setattr(p.subprocess, "run", running)
    with pytest.raises(RuntimeError, match="Save and exit"):
        p.require_idle_playtest(tmp_path)


def test_update_source_covers_server_and_new_inputs(tmp_path, monkeypatch):
    import forerunner_build as build
    from forerunner_playtest import update_source

    import third_party_notices as notices
    credit = tmp_path / "CONTRIBUTORS.md"
    license_file = tmp_path / "LICENSE"
    credit.write_bytes(b"developer")
    license_file.write_bytes(b"license\\n")
    monkeypatch.setattr(notices, "inputs", lambda: [notices.ROOT / credit.name])
    changes = {"server": b"original", "new": b""}

    def git(root, *args):
        if args[0] == "rev-parse":
            return b"1" * 40
        assert "server" in args and "tools" in args
        return changes["server"] if args[0] == "diff" else changes["new"]

    monkeypatch.setattr(build, "git", git)
    original = update_source(tmp_path)
    changes["server"] = b"changed"
    server = update_source(tmp_path)
    assert original != server
    patch = tmp_path / "new input.patch"
    patch.write_bytes(b"one")
    changes["new"] = b"new input.patch\0"
    first = update_source(tmp_path)
    patch.write_bytes(b"two")
    assert first != server and first != update_source(tmp_path)
    changes["new"] = b""
    assert update_source(tmp_path) == server
    credit.write_bytes(b"changed developer")
    revised = update_source(tmp_path)
    assert revised != server
    license_file.write_bytes(b"license\\r\\n")
    assert update_source(tmp_path) != revised
    credit.unlink()
    with pytest.raises(ValueError, match="missing build input"):
        update_source(tmp_path)


def test_native_pair_admission_refuses_partial_or_wrong_family(tmp_path, monkeypatch):
    import forerunner_playtest as p

    folder = tmp_path / "mcc_maps"
    folder.mkdir()
    name = "megaworld_19_extraction_supply"
    cache = folder / (name + ".map")
    cache.write_bytes(b"cache")
    exe = tmp_path / p.GAME_EXE
    with pytest.raises(ValueError, match="matching Spark pair"):
        p.validate_installed_pairs(exe, tmp_path, [name])
    sidecar = cache.with_suffix(".spark-mode.json")
    sidecar.write_bytes(b"mode")

    def admission(command, **kwargs):
        assert command == [str(exe), "--spark-check-map", str(cache)]
        return p.subprocess.CompletedProcess(command, 0, b'{"mode":"firefight"}')

    monkeypatch.setattr(p.subprocess, "run", admission)
    with pytest.raises(ValueError, match="expected extraction"):
        p.validate_installed_pairs(exe, tmp_path, [name])


@pytest.mark.parametrize("change", ["mode", "map", "selection", "SDL3.dll", "maps/ui.map", "none", "provider", "wrong_provider",
                                    "revision", "edits", "stale", "pinned",
                                    "tint", "tint_bad_notice", "tint_old_client"])
def test_update_binds_smoke_to_installed_content(tmp_path, monkeypatch, change):
    from contextlib import nullcontext
    import forerunner_playtest as p
    import mcc_native_smoke
    import net_compare

    current = tmp_path / "Latest"
    build = tmp_path / "build/windows64"
    build.mkdir(parents=True)
    (build / "halo.exe").write_bytes(b"candidate")
    for name in ("maps/ui.map", "SDL3.dll", p.MAP_INDEX):
        target = current / name
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(b"existing")
    folder = current / "mcc_maps"
    folder.mkdir()
    monkeypatch.delenv("FORERUNNER_OPENREMIX_SHA256", raising=False)
    if change in ("provider", "wrong_provider"):
        provider = build.parent / "openremix-win64"
        checkout = provider / "OpenRemix-13c3a1001be4d5eb40a8037c136ca6efca8461eb"
        dll = provider / "output/src/native/remix.dll"
        dll.parent.mkdir(parents=True)
        dll.write_bytes(b"provider")
        checkout.mkdir()
        (checkout / "LICENSE").write_bytes(b"license")
        (checkout / "ThirdPartyLicenses.txt").write_bytes(b"notices")
        monkeypatch.setenv("FORERUNNER_OPENREMIX_SHA256", p.file_checksum(dll))
        if change == "wrong_provider":
            dll.write_bytes(b"unexpected")
    if change.startswith("tint"):
        import third_party_notices as notices
        isolated = build.parent / "qa-remix-0014"
        isolated.mkdir()
        for name in p.OPENREMIX_FILES:
            (isolated / name).write_bytes(name.encode())
        assert p.built_openremix_files(build.parent)["remix.dll"].parent != isolated
        pin = p.file_checksum(isolated / "remix.dll")
        monkeypatch.setenv("FORERUNNER_OPENREMIX_SHA256", pin)
        monkeypatch.setattr(notices, "OPENREMIX_0014_SHA256", pin)
        monkeypatch.setattr(notices, "OPENREMIX_0014_DOCUMENTS",
                            {name: p.file_checksum(isolated / name) for name in p.OPENREMIX_FILES[1:]})
        if change == "tint_bad_notice":
            (isolated / "OpenRemix-LICENSE.txt").write_bytes(b"changed")
    names = p.installed_acceptance_maps(current)
    for name in names:
        for suffix in (".map", ".spark-mode.json"):
            (folder / (name + suffix)).write_bytes(name.encode())

    import spark_runtime
    source = ("a" * 40, "initial")
    current_source = [source]
    monkeypatch.setattr(p, "update_source", lambda root: current_source[0])
    monkeypatch.setattr(spark_runtime, "discover", lambda exe, authoring=False: {
        "world_tracing": {"specular_tint_binding_compiled": change != "tint_old_client",
                          "rgb_mask_binding_compiled": True}} if authoring else {
        "build": {"commit": ("b" if change == "stale" else "a") * 8}})

    def smoke(args):
        assert args.maps == names
        assert change != "stale"
        if change == "revision":
            current_source[0] = ("b" * 40, "initial")
        if change == "edits":
            current_source[0] = (source[0], "modified")
        if change in ("map", "mode"):
            suffix = ".map" if change == "map" else ".spark-mode.json"
            (folder / (names[0] + suffix)).write_bytes(b"new export")
        if change == "selection":
            (folder / "megaworld_19_extraction_supply.map").write_bytes(b"new candidate")
        if change in ("SDL3.dll", "maps/ui.map"):
            (current / change).write_bytes(b"untested dependency")
        return 0

    def admit(command, **options):
        family = "zombieSurvival" if "restored" in command[-1] else "extraction"
        return p.subprocess.CompletedProcess(command, 0, json.dumps({"mode": family}).encode())

    promotions = []
    monkeypatch.setattr(net_compare, "qa_batch", lambda *args: nullcontext())
    monkeypatch.setattr(p, "scratch_admission", lambda *args: nullcontext())
    monkeypatch.setattr(p, "require_idle_playtest", lambda *args: None)
    monkeypatch.setattr(p.subprocess, "run", admit)
    monkeypatch.setattr(mcc_native_smoke, "run_smoke", smoke)
    monkeypatch.setattr(p, "promote", lambda *args, **kwargs: promotions.append((*args, kwargs)))
    if change in ("none", "provider", "pinned", "tint"):
        p.verify_and_install_windows64(tmp_path, source=source if change in ("pinned", "tint") else None)
        assert len(promotions) == 1
        expected = {"halo.exe", *p.OPENREMIX_FILES} if change in ("provider", "tint") else {"halo.exe"}
        assert set(promotions[0][2]) == expected
        assert bool(promotions[0][3].get("staged_notices")) == (change in ("pinned", "tint"))
    elif change.startswith("tint"):
        with pytest.raises(ValueError, match="notice mismatch" if change == "tint_bad_notice" else "specular tint"):
            p.verify_and_install_windows64(tmp_path, source=source)
        assert not promotions
    elif change in ("stale", "revision", "edits"):
        with pytest.raises(ValueError, match="source revision differ|Source changed"):
            p.verify_and_install_windows64(tmp_path, source=source)
        assert not promotions
    elif change == "wrong_provider":
        with pytest.raises(ValueError, match="Staged OpenRemix"):
            p.verify_and_install_windows64(tmp_path)
        assert not promotions
    else:
        with pytest.raises(ValueError, match="content changed"):
            p.verify_and_install_windows64(tmp_path)
        assert not promotions
    assert not list(build.parent.glob("update-latest-*"))


def test_owner_export_pins_runtime_without_requiring_default_map(tmp_path, monkeypatch):
    import forerunner_playtest as p
    import spark_runtime

    manifest = tmp_path / "pins.json"
    pins = {"runtimeRevision": "a" * 40, "sparkRevision": "b" * 40}
    for key in ("runtime", "sdl", "ui", "openxr_loader.dll"):
        src = tmp_path / key
        src.write_bytes(key.encode())
        pins[key] = {"path": key, "sha256": p.file_checksum(src)}
    manifest.write_text(json.dumps(pins))
    cache = tmp_path / "My Test.map"
    cache.write_bytes(b"first export")
    mode = cache.with_suffix(".spark-mode.json")
    run = []
    monkeypatch.setattr(p, "run_private_pair", lambda *a, **kw: run.append((a, kw)))
    monkeypatch.setattr(spark_runtime, "discover", lambda exe, **kw: {
        "process_entrypoints": ["--spark-check-map"], "build": {"commit": "aaaaaaaa"}})
    with pytest.raises(ValueError, match="Missing .*My Test"):
        p.launch_private_extraction(tmp_path, manifest, cache)
    mode.write_text("{")
    with pytest.raises(ValueError, match="Invalid Spark mode file"):
        p.launch_private_extraction(tmp_path, manifest, mode)
    mode.write_text(json.dumps({"fileName": cache.name, "mode": "zombieSurvival", "cacheVersion": 13,
                                "cacheSha256": p.file_checksum(cache), "requiredNativeFeatures": []}))
    p.launch_private_extraction(tmp_path, manifest, mode)
    args, options = run[0]
    assert args[2]["runtime"] == tmp_path / "runtime"
    assert args[1]["runtime"] == "forerunner.exe"
    assert args[2]["map"] == cache and args[2]["mode"] == mode
    assert args[4]["runtimeRevision"] == pins["runtimeRevision"]
    assert not options["pinned_trial"] and "sparkRevision" not in args[4]
    cache.write_bytes(b"another export")
    with pytest.raises(ValueError, match="Re-export the matching mode"):
        p.launch_private_extraction(tmp_path, manifest, cache)
    (tmp_path / "openxr_loader.dll").write_bytes(b"changed")
    with pytest.raises(ValueError, match="changed private openxr_loader.dll"):
        p.launch_private_extraction(tmp_path, manifest, cache)
    assert len(run) == 1


def test_ce_load_requires_selected_tag_table(tmp_path):
    from forerunner_playtest import record_playtest_result

    (tmp_path / "runtime.log").write_text("renderer=gl\n")
    debug = tmp_path / "debug.txt"
    debug.write_text("Custom Edition map trial@ce: checked (2 ms)\n"
                     "Custom Edition map other@ce: 421 tags, 23 model parts (123 bytes of model data)\n")
    with pytest.raises(RuntimeError, match="No native CE tag load"):
        record_playtest_result(tmp_path, tmp_path, "gl", False, 0, expected_ce="trial")
    assert json.loads((tmp_path / "result.json").read_text())["problems"]
    debug.write_text("12.12.26 01:16:20  Custom Edition map trial@ce: 421 tags, 23 model parts (123 bytes of model data)\n")
    record_playtest_result(tmp_path, tmp_path, "gl", False, 0, expected_ce="trial")
    assert json.loads((tmp_path / "result.json").read_text())["selectedCeTagsLoaded"]


def test_multipage_capture_identifies_failed_page(tmp_path):
    from forerunner_playtest import lighting_receipt

    scene = "# Forerunner BSP 0 map prisoner@ce\n# camera 1 2 3\n"
    for page in (0, 1, 1):
        scene += f"# material permutation 0 lightmap abcd1234 {page} diffuse ffffffff -1 alpha_test 0\n"
    (tmp_path / "lighting.obj").write_text(scene)
    image = bytes.fromhex("000002000000000000000000010001002028") + bytes(4)
    (tmp_path / "lighting.obj-abcd1234-0.tga").write_bytes(image)
    second = tmp_path / "lighting.obj-abcd1234-1.tga"
    missing = lighting_receipt(tmp_path)
    assert "abcd1234-1 (missing file)" in missing["error"]
    assert "abcd1234-0" not in missing["error"]
    second.write_bytes(image[:-1])
    assert "abcd1234-1 (invalid or incomplete" in lighting_receipt(tmp_path)["error"]
    second.write_bytes(image[:-1] + b"\xff")
    result = lighting_receipt(tmp_path)
    assert "error" not in result
    first, last = result["pages"]
    assert first == missing["pages"][0]
    assert last["materialReferences"] == 2 and last["rgba8Sha256"] != first["rgba8Sha256"]


def test_private_load_requires_exact_native_mcc_identity(tmp_path):
    from forerunner_playtest import record_playtest_result

    log = tmp_path / "runtime.log"
    log.write_text("renderer=gl\nmcc: loaded mcc_maps\\other\\trial (123 tags, 456 bytes of runtime tags)\n"
                   "mcc: loaded mcc_maps\\trial (0 tags, 0 bytes of runtime tags)\n"
                   "mcc: loaded mcc_maps\\trial (")
    with pytest.raises(RuntimeError, match="No native load recorded"):
        record_playtest_result(tmp_path, tmp_path, "gl", False, 0, "trial")
    log.write_text("renderer=gl\nmcc: loaded MCC_MAPS/Trial (123 tags, 456 bytes of runtime tags)\n")
    record_playtest_result(tmp_path, tmp_path, "gl", False, 0, "trial")


def test_private_renderer_fallback_and_page_evidence(tmp_path):
    import hashlib
    from forerunner_playtest import record_playtest_result

    log = tmp_path / "runtime.log"
    log.write_text("renderer=bgfx-vulkan\nchupathingyce: renderer=gl\n")
    with pytest.raises(RuntimeError, match="observed gl"):
        record_playtest_result(tmp_path, tmp_path, "vulkan", False, 0)
    assert json.loads((tmp_path / "result.json").read_text())["rendererActual"] == "gl"
    with pytest.raises(RuntimeError, match="No native load recorded"):
        record_playtest_result(tmp_path, tmp_path, "gl", False, 0, "trial")
    log.write_text("renderer=gl\nchupathingyce: mcc: loaded mcc_maps\\trial (123 tags, 456 bytes of runtime tags)\n")
    record_playtest_result(tmp_path, tmp_path, "gl", False, 0, "trial")
    assert json.loads((tmp_path / "result.json").read_text())["selectedMccLoaded"] is True

    with pytest.raises(RuntimeError, match="No gameplay BSP"):
        record_playtest_result(tmp_path, tmp_path, "gl", True, 0)
    (tmp_path / "lighting.obj").write_text(
        "# Forerunner BSP 3 map test\n# camera 1 2 3\n"
        "# material permutation 0 lightmap abcd1234 1 diffuse ffffffff -1 alpha_test 0\n"
        "# material permutation 1 lightmap abcd1234 1 diffuse ffffffff -1 alpha_test 0\n")
    import struct
    frame = tmp_path / "window00001.bmp"
    bmp = struct.pack("<2sI4xIIiiHHII16x", b"BM", 62, 54, 40, 2, -1, 1, 32, 0, 8)
    frame.write_bytes(bmp + bytes(7))
    page = tmp_path / "lighting.obj-abcd1234-1.tga"
    header = bytearray(18)
    header[2], header[12], header[14], header[16] = 2, 2, 1, 32
    page.write_bytes(header)
    with pytest.raises(RuntimeError, match="Incomplete page"):
        record_playtest_result(tmp_path, tmp_path, "gl", True, 0)
    # Reject an incorrect origin rather than silently comparing flipped rows.
    page.write_bytes(header + bytes(8))
    with pytest.raises(RuntimeError, match="Incomplete page"):
        record_playtest_result(tmp_path, tmp_path, "gl", True, 0)
    header[17] = 0x28
    page.write_bytes(header + bytes(range(8)))
    with pytest.raises(RuntimeError, match="No complete native frame"):
        record_playtest_result(tmp_path, tmp_path, "gl", True, 0)
    frame.write_bytes(bmp + bytes([0, 0, 0, 255]) * 2)
    with pytest.raises(RuntimeError, match="visible RGB"):
        record_playtest_result(tmp_path, tmp_path, "gl", True, 0)
    assert json.loads((tmp_path / "result.json").read_text())["lighting"]["blackFrames"] == [frame.name]
    frame.write_bytes(bmp + bytes(6) + bytes([1, 255]))
    record_playtest_result(tmp_path, tmp_path, "gl", True, 0)
    entry, = json.loads((tmp_path / "result.json").read_text())["lighting"]["pages"]
    assert entry["rgba8Sha256"] == hashlib.sha256(bytes([2, 1, 0, 3, 6, 5, 4, 7])).hexdigest()
    assert entry["tgaSha256"] == hashlib.sha256(page.read_bytes()).hexdigest()
    assert entry["materialReferences"] == 2 and entry["width"] == 2 and len(entry["tgaSha256"]) == 64
    # A launcher can visit another map before loading the selected one.
    with pytest.raises(RuntimeError, match="Captured BSP belongs to"):
        record_playtest_result(tmp_path, tmp_path, "gl", True, 0, expected_mcc="trial")
    scene = tmp_path / "lighting.obj"
    scene.write_text(scene.read_text().replace("map test", "map Trial"))
    record_playtest_result(tmp_path, tmp_path, "gl", True, 0, expected_mcc="trial")
    scene.write_text(scene.read_text().replace("map Trial", "map Trial@ce"))
    debug = tmp_path / "debug.txt"
    debug.write_text("Custom Edition map trial@ce: 421 tags, 23 model parts (123 bytes)\n")
    record_playtest_result(tmp_path, tmp_path, "gl", True, 0, expected_ce="trial")
    with log.open("a") as output:
        output.write("Path tracing scene capture: trial@ce BSP 3, 3 vertices, 1 triangles (incomplete capture)\n")
    with pytest.raises(RuntimeError, match="Incomplete BSP capture"):
        record_playtest_result(tmp_path, tmp_path, "gl", True, 0, expected_ce="trial")


@pytest.mark.parametrize("option,argument", [
    ("--spark-capabilities", "1"),
    ("--spark-authoring", "1"),
    ("--spark-check-map", "missing.map"),
    ("--spark-check-campaign", "missing-campaign"),
    ("--halo2-check-map", "missing.map"),
    ("--halo3-check-map", "missing.map"),
])
def test_discovery_preserves_existing_configuration(runtime, option, argument):
    folder, _ = runtime
    config = folder / "config.toml"
    config.write_text('# owner configuration\n[display]\nmax_fps = 73\n', encoding="utf-8")
    for name in ("debug.txt", "halo.log"):
        (folder / name).write_bytes(b"existing diagnostic history\n")
    result = query(runtime, argument, "--config", str(config), option=option)
    if argument == "1":
        assert result.returncode == 0, result.stderr
        document = json.loads(result.stdout)
        assert document
        if option == "--spark-capabilities":
            assert document["contract_version"] == 1
    else:
        assert result.returncode and not result.stdout and result.stderr


def test_discovery_does_not_start_requested_server(runtime):
    result = query(runtime, "1", "--server")
    assert result.returncode == 0, result.stderr
    assert json.loads(result.stdout)["operations"] == ["runtime.discover"]


def test_reference_client_negotiates_supported_operation(runtime):
    from spark_runtime import discover

    _, executable = runtime
    assert discover(executable, ["runtime.discover"])["contract_version"] == 1


def test_reference_client_requires_native_squad_features(runtime):
    from spark_runtime import discover

    _, executable = runtime
    reply = discover(executable, required_features=["extraction.squad_objectives.v1", "extraction.squad_notices.v1", "extraction.squad_radio.v1"])
    assert "extraction.squad_objectives.v1" in reply["native_features"]
    assert "extraction.squad_notices.v1" in reply["native_features"]
    assert "extraction.squad_radio.v1" in reply["native_features"]


@pytest.mark.parametrize("feature", ["character.biped_hands.v1", "extraction.pelican_return_pad.v1", "extraction.squad_begin.v1", "extraction.mission_text.v1"])
def test_reference_client_discovers_native_feature(runtime, feature):
    from spark_runtime import discover

    _, executable = runtime
    reply = discover(executable, required_features=[feature])
    assert feature in reply["native_features"]


def test_reference_client_refuses_unknown_native_feature(runtime):
    from spark_runtime import RuntimeContractError, discover

    _, executable = runtime
    with pytest.raises(RuntimeContractError, match="unsupported required native feature.*extraction.squad_objectives.v2"):
        discover(executable, required_features=["extraction.squad_objectives.v2"])


def test_reference_client_refuses_unimplemented_editing(runtime):
    from spark_runtime import RuntimeContractError, discover

    folder, executable = runtime
    before = {p.relative_to(folder): p.read_bytes() for p in folder.iterdir()}
    with pytest.raises(RuntimeContractError, match="unsupported required operation.*world.object.create"):
        discover(executable, ["world.object.create"])
    assert before == {p.relative_to(folder): p.read_bytes() for p in folder.iterdir()}


def _ordered_campaign(folder):
    import struct
    folder.mkdir()
    (folder / "ModInfo.json").write_text(json.dumps({"Engine": "Halo1", "GameModContents": {"HasCampaign": True}}))
    manifest = folder / "CampaignInfo.json"
    manifest.write_text(json.dumps({"CampaignMaps": ["mission-2.json", "mission-1.json"]}))
    for number, name in enumerate(("first", "second"), 1):
        (folder / f"mission-{number}.json").write_text(json.dumps({
            "ScenarioFile": name, "Title": {"Neutral": name}, "CampaignMapKind": "Default"}))
        header = bytearray(2048 + 40)
        struct.pack_into("<4sII4xII", header, 0, b"daeh", 13, len(header), 2048, 40)
        header[32:32 + len(name)] = name.encode()
        header[2044:2048] = b"toof"
        (folder / f"{name}.map").write_bytes(header)
    return manifest


@pytest.mark.parametrize("changed", ["runtime", "mode", "campaign", "chapter", "bank-name"])
def test_private_staging_rejects_mixed_exports(tmp_path, monkeypatch, changed):
    monkeypatch.setenv("LOCALAPPDATA", str(tmp_path))
    from contextlib import nullcontext
    import forerunner_playtest as p
    import spark_runtime

    current = tmp_path / "Latest"
    (tmp_path / "build").mkdir()
    for name in (p.GAME_EXE, "SDL3.dll", "maps/ui.map", "maps_ce/bitmaps.map", "maps_ce/loc.map", "maps_ce/sounds.map"):
        target = current / name
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(name.encode())
    if changed in ("campaign", "chapter"):
        selected = _ordered_campaign(tmp_path / "night_shift")
        replace = selected if changed == "campaign" else selected.parent / "first.map"
    else:
        selected = tmp_path / ("Bitmaps.map" if changed == "bank-name" else "custom.map")
        selected.write_bytes(b"map data")
        mode = selected.with_suffix(".spark-mode.json")
        mode.write_text(json.dumps({"fileName": selected.name, "cacheSha256": p.file_checksum(selected),
                                    "cacheVersion": 609, "requiredNativeFeatures": []}))
        replace = current / p.GAME_EXE if changed == "runtime" else mode

    def discover(exe, required_features):
        if changed != "bank-name":
            replace.write_bytes(replace.read_bytes() + b" ")
        return {"process_entrypoints": ["--spark-check-map", "--spark-check-campaign"],
                "build": {"commit": "12345678"}}

    monkeypatch.setattr(spark_runtime, "discover", discover)
    monkeypatch.setattr(p, "scratch_admission", lambda *args: nullcontext())
    monkeypatch.setattr(p.subprocess, "run", lambda *a, **kw: pytest.fail("mixed inputs reached native validation"))
    with pytest.raises(ValueError, match="changed during staging|reserved CE resource"):
        p.launch_spark_map(tmp_path, selected, installed=True)
    assert not list((tmp_path / "build").iterdir())
    assert not (tmp_path / "playtest-data").exists()


@pytest.mark.skipif(os.name != "nt", reason="Windows shared playtest lease")
@pytest.mark.parametrize("fail", [False, True])
def test_interactive_playtest_lease(tmp_path, monkeypatch, fail):
    import forerunner_playtest as p

    monkeypatch.setenv("LOCALAPPDATA", str(tmp_path))
    (tmp_path / "build").mkdir()
    lock = tmp_path / "Spark-Forerunner-intensive-v1.lock"
    cache = tmp_path / "custom.map"
    mode = tmp_path / "custom.spark-mode.json"
    cache.write_bytes(b"map")
    mode.write_bytes(b"mode")
    sources = {"map": cache, "mode": mode}
    pins = {k: p.file_checksum(v) for k, v in sources.items()}
    pins["runtime"] = "a" * 64

    def launch():
        p.run_private_pair(tmp_path, {k: v.name for k, v in sources.items()}, sources, pins,
                           {"runtimeRevision": "abc123"})

    def run(args, **kw):
        # Windows delete-on-close handles need not allow a second reader.
        assert lock.exists()
        if "--spark-check-map" in args:
            return subprocess.CompletedProcess(args, 0, b'{"mode":"slayer","cacheVersion":13,"scenarioType":1}', b"")
        assert "timeout" not in kw
        if fail:
            raise OSError("launch failed")
        kw["stdout"].write(b"renderer=gl\nmcc: loaded mcc_maps\\custom (5 tags)\n")
        return subprocess.CompletedProcess(args, 0)

    monkeypatch.setattr(p.subprocess, "run", run)
    lock.write_bytes(b"foreign")
    with pytest.raises(OSError, match="exclusively reserve"):
        launch()
    assert lock.read_bytes() == b"foreign"
    assert not (tmp_path / "playtest-data").exists()
    lock.unlink()
    if fail:
        with pytest.raises(OSError, match="launch failed"):
            launch()
    else:
        launch()
    assert not lock.exists()
    assert not (tmp_path / ".forerunner-storage.lock").exists()
    assert not list((tmp_path / "build").iterdir())


def test_ordered_campaign_private_launch(tmp_path, monkeypatch):
    import forerunner_playtest as p
    import spark_runtime

    manifest = _ordered_campaign(tmp_path / "night_shift")
    current = tmp_path / "Latest"
    (current / "maps").mkdir(parents=True)
    for name in (p.GAME_EXE, "SDL3.dll", "maps/ui.map"):
        (current / name).write_bytes(b"test")
    monkeypatch.setattr(spark_runtime, "discover", lambda *a, **kw: {
        "process_entrypoints": ["--spark-check-map", "--spark-check-campaign"], "build": {"commit": "12345678"}})
    runs = []
    monkeypatch.setattr(p, "run_private_pair", lambda *a, **kw: runs.append(a))
    p.launch_spark_map(tmp_path, manifest, installed=True)
    _, inputs, sources, pins, receipt, *_ = runs[0]
    assert inputs["map"] == "mcc_maps/night_shift/second.map"
    assert inputs["chapter2"] == "mcc_maps/night_shift/first.map"
    assert receipt["chapterOrder"] == ["second", "first"] and "mode" not in sources
    assert pins["chapter2"] == p.file_checksum(sources["chapter2"])
    sources["chapter2"].write_bytes(b"changed")
    p.launch_spark_map(tmp_path, manifest, installed=True)
    assert runs[1][4]["campaignSha256"] != receipt["campaignSha256"]
    sources["map"].with_suffix(".spark-mode.json").write_text("{}")
    with pytest.raises(ValueError, match="Cannot ignore"):
        p.launch_spark_map(tmp_path, manifest, installed=True)
    manifest.write_text(json.dumps({"CampaignMaps": ["../other.json", "mission-1.json"]}))
    with pytest.raises(ValueError, match="Chapter 1"):
        p.launch_spark_map(tmp_path, manifest, installed=True)
    log = tmp_path / "runtime.log"
    log.write_text("renderer=gl\nmcc: loaded mcc_maps\\other\\second (10 tags)\n")
    with pytest.raises(RuntimeError, match="No native load"):
        p.record_playtest_result(tmp_path, tmp_path, "gl", False, 0, campaign=["second"], package="night_shift")
    log.write_text("renderer=gl\nmcc: loaded mcc_maps\\night_shift\\second (10 tags)\n"
                   "mcc: loaded mcc_maps\\night_shift\\first (10 tags)\n")
    p.record_playtest_result(tmp_path, tmp_path, "gl", False, 0, campaign=["second", "first"], package="night_shift")
    assert json.loads((tmp_path / "result.json").read_text())["campaignLoads"] == ["second", "first"]


def test_campaign_stage_metadata(tmp_path):
    import forerunner_playtest as p
    manifest = _ordered_campaign(tmp_path / "night_shift")
    def read():
        return p.spark_campaign_inputs(manifest, {}, {}, {})
    for filename, key, invalid in (
        ("ModInfo.json", "Engine", ["Halo2", None]),
        ("ModInfo.json", "GameModContents", [None, {}, {"HasCampaign": 1}, {"HasCampaign": False}]),
        ("mission-1.json", "CampaignMapKind", ["Survival", "Default2", None, 1]),
    ):
        path = manifest.parent / filename
        original = path.read_text()
        for value in invalid:
            path.write_text(json.dumps({**json.loads(original), key: value}))
            with pytest.raises(ValueError, match=key):
                read()
        path.write_text(original)
    for value in ({"CampaignMapKind": "dEfAuLt"}, {}):
        path.write_text(json.dumps({"ScenarioFile": "first", **value}))
        assert read() == ["second", "first"]


def test_campaign_load_order_with_recovery(tmp_path):
    import forerunner_playtest as p

    def observe(*names):
        (tmp_path / "runtime.log").write_text("renderer=gl\n" + "".join(
            f"mcc: loaded mcc_maps/night_shift/{name} (10 tags)\n" for name in names))
        p.record_playtest_result(tmp_path, tmp_path, "gl", False, 0,
                                 campaign=["second", "first", "last"], package="night_shift")
        return json.loads((tmp_path / "result.json").read_text())

    with pytest.raises(RuntimeError, match="No native load"):
        observe()
    with pytest.raises(RuntimeError, match="Campaign opened first instead of second"):
        observe("first", "second")
    partial = observe("second", "second")
    assert not partial["campaignSequenceLoaded"] and partial["campaignNextExpected"] == "first"
    skipped = observe("second", "last", "first")
    assert not skipped["campaignSequenceLoaded"] and skipped["campaignNextExpected"] == "first"
    restarted = observe("second", "first", "last", "second")
    assert not restarted["campaignSequenceLoaded"] and restarted["campaignOrderMismatch"] == "second"
    assert skipped["campaignOrderedLoads"] == ["second"]
    assert skipped["campaignOrderMismatch"] == "last"
    resumed = observe("Second", "second", "first", "first", "last")
    assert resumed["campaignOrderedLoads"] == ["second", "first", "last"]
    assert "campaignOrderMismatch" not in resumed
    assert len(resumed["campaignLoads"]) == 5
    assert resumed["campaignSequenceLoaded"] and "campaignNextExpected" not in resumed


def test_ordered_campaign_native_admission(runtime):
    folder, _ = runtime
    assert "--spark-check-campaign" in json.loads(query(runtime, "1").stdout)["process_entrypoints"]
    package = folder / "night_shift"
    _ordered_campaign(package)
    result = query(runtime, package.name, option="--spark-check-campaign")
    assert result.returncode == 0, result.stderr
    assert json.loads(result.stdout)["chapters"] == ["second", "first"]
    manifest = package / "CampaignInfo.json"
    original = manifest.read_bytes()
    for entry, reason in (("missing.json", "missing or unreadable"), ("mission-2.json", "repeats chapter 1"),
                          ("../outside.json", "invalid mission metadata path")):
        manifest.write_text(json.dumps({"CampaignMaps": ["mission-2.json", entry]}))
        result = query(runtime, package.name, option="--spark-check-campaign")
        assert result.returncode and not result.stdout and "Chapter 2" in result.stderr and reason in result.stderr
    manifest.write_bytes(original)
    with (package / "first.map").open("r+b") as cache:
        cache.seek(96)
        cache.write(b"\1")
    result = query(runtime, package.name, option="--spark-check-campaign")
    assert result.returncode and "Chapter 2" in result.stderr and "MCC13 solo" in result.stderr
    (package / "first.map").unlink()
    result = query(runtime, package.name, option="--spark-check-campaign")
    assert result.returncode and "Chapter 2" in result.stderr and "first.map" in result.stderr


@pytest.mark.skipif(os.name != "nt", reason="Windows updater reservation lifetime")
@pytest.mark.parametrize("case", ["before", "split", "complete", "owner", "edited", "backup", "unknown", "busy", "retry", "relink", "foreign_link", "relink_swap", "restored", "peer_swap", "late_target", "late_peer", "notice",
                                  "final_exe", "final_sdl", "final_license"])
def test_interrupted_executable_pair(tmp_path, monkeypatch, case):
    import sys
    import forerunner_playtest as p

    current = tmp_path / "Latest"
    stage = tmp_path / "build/stage"
    work = tmp_path / "build/playtest-promotion"
    current.mkdir()
    stage.mkdir(parents=True)
    for name in ("halo.exe", p.GAME_EXE, "SDL3.dll", "config.toml"):
        (current / name).write_bytes(b"original")
    (stage / "halo.exe").write_bytes(b"new build")
    # Terminate without exception unwinding, using real Windows hard links,
    # replacements and the updater's temporary storage reservation.
    script = """
import os, sys
from pathlib import Path
import forerunner_playtest as p
import forerunner_build as b
root = Path.cwd()
stage = root / "build/stage"
b._latest.owner = True
p.require_idle_playtest = lambda path: None
plan = {}
if sys.argv[1] == "notice":
    for name in ("LICENSE.txt", "THIRD-PARTY-NOTICES.txt"):
        target, source = root / "Latest" / name, stage / name
        if name != "LICENSE.txt":
            target.write_bytes(b"old credits")
        source.write_bytes(b"new " + name.encode())
        plan[target] = source, p.file_checksum(target) if target.exists() else None, p.file_checksum(source)
replace = os.replace
def interrupt(src, dest):
    if sys.argv[1] == "notice":
        if dest.name == "THIRD-PARTY-NOTICES.txt":
            os._exit(77)
        return replace(src, dest)
    if sys.argv[1] == "before":
        os._exit(77)
    replace(src, dest)
    if sys.argv[1] != "complete" or dest.name == p.GAME_EXE:
        os._exit(77)
os.replace = interrupt
p.promote(root, stage, {"halo.exe": p.file_checksum(stage / "halo.exe")}, staged_notices=plan)
"""
    env = dict(os.environ, PYTHONPATH=str(Path(p.__file__).resolve().parent))
    interruption = "notice" if case.startswith("final_") else case
    assert subprocess.run([sys.executable, "-B", "-c", script, interruption], env=env, cwd=tmp_path,
                          timeout=15).returncode == 77
    assert not (tmp_path / ".forerunner-storage.lock").exists()
    (current / "config.toml").write_bytes(b"owner preferences")
    alias = current / "halo.exe"
    if interruption == "notice":
        for name in ("LICENSE.txt", "THIRD-PARTY-NOTICES.txt"):
            (stage / name).unlink()
    if case.startswith("final_"):
        changed = current / {"final_exe": p.GAME_EXE, "final_sdl": "SDL3.dll", "final_license": "LICENSE.txt"}[case]
        publish = p._recover_notices

        def swap_after_publication(*args):
            publish(*args)
            owner = tmp_path / "owner.tmp"
            owner.write_bytes(changed.read_bytes())
            os.replace(owner, changed)

        monkeypatch.setattr(p, "_recover_notices", swap_after_publication)
        monkeypatch.setattr(p, "require_idle_playtest", lambda path: None)
        with pytest.raises(ValueError, match="interrupted installation"):
            p.recover_executables(tmp_path)
        assert (work / "executables.json").is_file()
        p.check_rollback(work / "rollback")
        assert (current / "config.toml").read_bytes() == b"owner preferences"
        return
    if case == "owner":
        # Same bytes, different owner-controlled file.
        copy = tmp_path / "owner.exe"
        copy.write_bytes(alias.read_bytes())
        os.replace(copy, alias)
    elif case == "edited":
        with alias.open("r+b") as stream:  # hidden compatibility executable
            stream.write(b"another build")
    elif case in ("relink", "relink_swap"):
        os.link(work / "rollback/halo.exe", work / "replacement/halo.exe")
    elif case == "restored":
        restore = work / "replacement/halo.exe"
        os.link(work / "rollback/halo.exe", restore)
        os.replace(restore, alias)
    elif case == "foreign_link":
        # Same original bytes, wrong file identity.
        os.link(work / "rollback/SDL3.dll", work / "replacement/halo.exe")
    elif case == "backup":
        (work / "rollback/halo.exe").write_bytes(b"damaged")
    elif case == "unknown":
        (work / "replacement/owner.txt").write_bytes(b"keep me")

    def idle(path):
        if case == "peer_swap":
            copy = tmp_path / "owner.exe"
            copy.write_bytes(b"owner replacement")
            os.replace(copy, current / p.GAME_EXE)
        if case == "relink_swap":
            restore = work / "replacement/halo.exe"
            restore.unlink()
            os.link(work / "rollback/SDL3.dll", restore)
        if case == "busy":
            raise RuntimeError("Latest is running")

    monkeypatch.setattr(p, "require_idle_playtest", idle)
    if case in ("late_target", "late_peer"):
        link = os.link
        changed = alias if case == "late_target" else current / p.GAME_EXE

        def change_during_restore(src, dest):
            link(src, dest)
            owner = tmp_path / "owner.exe"
            owner.write_bytes(changed.read_bytes())
            os.replace(owner, changed)

        monkeypatch.setattr(os, "link", change_during_restore)
    if case == "retry":
        def locked(src, dest):
            raise PermissionError("sharing violation")

        with monkeypatch.context() as patch:
            patch.setattr(os, "replace", locked)
            with pytest.raises(PermissionError, match="sharing violation"):
                p.recover_executables(tmp_path)
    if case in ("before", "split", "complete", "retry", "relink", "restored", "notice"):
        p.recover_executables(tmp_path)
        if case == "notice":
            for name in ("LICENSE.txt", "THIRD-PARTY-NOTICES.txt"):
                assert (current / name).read_bytes() == b"new " + name.encode()
        expected = b"new build" if case in ("complete", "notice") else b"original"
        assert alias.read_bytes() == (current / p.GAME_EXE).read_bytes() == expected
        assert not work.exists()
    else:
        before = {f: (f.stat().st_ino, f.read_bytes()) for f in tmp_path.rglob("*") if f.is_file()}
        with pytest.raises((ValueError, RuntimeError)):
            p.recover_executables(tmp_path)
        if case in ("late_target", "late_peer"):
            assert changed.stat().st_ino != before[changed][0]
            before[changed] = changed.stat().st_ino, before[changed][1]
        if case == "peer_swap":
            peer = current / p.GAME_EXE
            before[peer] = peer.stat().st_ino, b"owner replacement"
        if case == "relink_swap":
            before[work / "replacement/halo.exe"] = before[work / "rollback/SDL3.dll"]
        assert before == {f: (f.stat().st_ino, f.read_bytes()) for f in tmp_path.rglob("*") if f.is_file()}
    assert (current / "config.toml").read_bytes() == b"owner preferences"


@pytest.mark.parametrize("game,mission", [("halo3", "010_jungle"), ("halo3odst", "sc100")])
def test_native_gen3_scenario(runtime, game, mission):
    root = os.environ.get("FORERUNNER_TEST_MCC")
    if not root:
        pytest.skip("set FORERUNNER_TEST_MCC to the MCC installation")
    path = Path(root) / game / "maps" / (mission + ".map")
    features = json.loads(query(runtime, "1").stdout)
    entry = next(item for item in features["game_runtimes"] if item["id"] == game)
    assert entry["support"] == "inspection_only"
    result = query(runtime, str(path), option=entry["check_map"])
    assert result.returncode == 0, result.stderr
    assert mission in result.stdout.lower() and "BSPs" in result.stdout
