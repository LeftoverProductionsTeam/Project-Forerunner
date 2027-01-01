"""Negative controls for native actor evidence; these are tool tests, not gameplay."""
import copy
import json
import subprocess
import sys
from pathlib import Path

import pytest

import forerunner_actor_check as check


def records(role="host", *, moving=True, damage=False, cinematic=False):
    lines = []
    for index in range(7):
        body = 1.0 if not damage or index < 3 else 0.5
        dead = int(damage and index >= 5)
        lines.append(f"native: network test: actor {index * 30} {role} 80010002 80020003 "
                     f"{index * 0.2 if moving else 0} 2 3 {body} 0 {dead} ffffffff -1 1")
        lines.append(f"native: network test: actors {index * 30} {role} 1 cinematic {int(cinematic)} bsp 0")
    return "\n".join(lines) + "\n"


def test_bounded_actor_capture_requires_complete_window(tmp_path):
    path = tmp_path / "host.log"
    truncated = records().rsplit("native: network test: actors 180", 1)[0]
    path.write_text(truncated, encoding="utf8")
    assert list(check.parse_log(path, "host", through_tick=150)) == list(range(0, 151, 30))
    for end in (None, 180):
        with pytest.raises(ValueError, match="unterminated"):
            check.parse_log(path, "host", through_tick=end)
    path.write_text(records(), encoding="utf8")
    with pytest.raises(ValueError, match="ended before"):
        check.parse_log(path, "host", through_tick=210)
    path.write_text(truncated + "EXCEPTION halt\n", encoding="utf8")
    with pytest.raises(ValueError, match="engine exception"):
        check.parse_log(path, "host", through_tick=150)


def logs(tmp_path, host=None, client=None):
    paths = tmp_path / "host.log", tmp_path / "client.log"
    paths[0].write_text(records() if host is None else host, encoding="utf-8")
    paths[1].write_text(records("client") if client is None else client, encoding="utf-8")
    return paths


def compare_paths(paths, **options):
    return check.compare(check.parse_log(paths[0], "host"), check.parse_log(paths[1], "client"), **options)


def test_patrol_order_and_navigation_are_distinct(tmp_path):
    order = ("network test: ai order 30 80010002 list 1 command 3 finished 0 destination 1 "
             "surface 5 point -3 7 0.1 radius 0.300 explicit 1")
    control = ("network test: ai control 30 80010002 active 1 dormant 0 action 11 default 2 squad 0 "
               "moving 0 destination 1 arrived 1 path 0/0/0 distance 4 target -3.75 3 0 driver -1 "
               "throttle 0 0 0 facing 1 0 0 actor_team 1 body_team 1 encounter 0")
    rows = records("local", moving=False).splitlines()
    path = tmp_path / "route.log"

    def capture(*lines):
        path.write_text("\n".join(rows[:3] + list(lines) + rows[3:]), encoding="utf8")
        return list(check.local_campaign_snapshots(path))

    samples = capture(order, control)
    unit = 0x80010002
    snapshot = samples[1][1]
    assert snapshot.orders[unit]["point"] == (-3, 7, .1)
    assert snapshot.orders[unit]["command"] == 3
    assert snapshot.navigation[unit]["target"] == (-3.75, 3, 0)
    assert not snapshot.navigation[unit]["path_valid"] and snapshot.navigation[unit]["arrived"]
    assert not samples[2][1].orders
    assert not capture(control)[1][1].orders  # older runtimes did not emit orders
    assert "refreshed" not in snapshot.orders[unit]
    detailed = order + " timeslice 1 refreshed 0 thwarted 1 complete 0"
    flags = capture(detailed, control)[1][1].orders[unit]
    assert flags["timeslice"] and flags["thwarted"]
    assert not flags["refreshed"] and not flags["complete"]
    for bad in [(detailed[:-2], control), (detailed[:-1] + "2", control), (order,), (order, order, control), (order.replace("0.300", "nan"), control),
                (order.replace("80010002", "80020002"), control), (order, control.replace("0/0/0", "1/0"))]:
        with pytest.raises(ValueError):
            capture(*bad)


def test_local_campaign_rewind_keeps_squad_counts_separate(tmp_path):
    capture = records("local").splitlines()
    control = "network test: ai control 30 80010002 active 1 squad 2 actor_team 3 body_team 3 encounter 16"
    capture.insert(3, control)
    path = tmp_path / "campaign.log"
    path.write_text("\n".join(capture + capture[2:]), encoding="utf-8")
    samples = list(check.local_campaign_snapshots(path))
    assert [(attempt, frame.squads) for attempt, frame in samples if frame.tick == 30] == [
        (0, {0x80010002: (3, 16, 2)}), (1, {0x80010002: (3, 16, 2)})]
    with pytest.raises(ValueError, match="repeated tick"):
        check.parse_log(path, "local")
    for invalid in ([control], capture[:4] + capture[3:], capture[:4] + capture[5:],
                    capture[:5] + capture[2:]):
        path.write_text("\n".join(invalid), encoding="utf-8")
        with pytest.raises(ValueError):
            list(check.local_campaign_snapshots(path))


def test_dismount_still_checks_parent_and_raw_position(tmp_path):
    client = records("client").replace("0.0 2 3", "76.0 2 3").replace("ffffffff -1", "80030001 4", 1)
    result = compare_paths(logs(tmp_path, client=client))
    assert result["stats"]["position_max"] == 76
    assert result["stats"]["same_parent_position_max"] == 0
    assert result["stats"]["attachment_mismatch_samples"] == 1
    client = client.replace("ffffffff -1", "80030001 4")
    assert compare_paths(logs(tmp_path, client=client))["divergences"]


@pytest.mark.parametrize("boundary", ["parent", "seat", "bsp", "definition", "missing", "cinematic"])
def test_discontinuous_coordinates_do_not_prove_movement(tmp_path, boundary):
    paths = logs(tmp_path, records(moving=False), records("client", moving=False))
    host, client = (check.parse_log(path, role) for path, role in zip(paths, ("host", "client")))
    unit = 0x80010002
    for peer in (host, client):
        for tick, snap in peer.items():
            actor = snap.actors[unit]
            if boundary == "seat":
                actor.update(parent=0x80030001, seat=int(tick >= 90))
            if tick == 60 and boundary == "missing":
                snap.actors.clear()
            if tick == 60 and boundary == "cinematic":
                snap.cinematic = True
            if tick < 90:
                continue
            actor["position"][0] = 25
            if boundary == "parent":
                actor.update(parent=0x80030001, seat=0)
            elif boundary == "bsp":
                snap.bsp = 1
            elif boundary == "definition":
                actor.update(definition=0x80020004, body=0.5)
    result = check.compare(host, client)
    assert result["verdict"] == "ERROR"
    assert result["stats"]["moved_units"]["common"] == 0
    assert result["stats"]["damaged_units"]["common"] == 0
    for peer in (host, client):
        peer[180].actors[unit]["position"][0] += 0.25
    assert check.compare(host, client)["verdict"] == "PASS"


def test_skipped_client_region_cannot_prove_a_transition(tmp_path):
    paths = logs(tmp_path, records(moving=False), records("client", moving=False))
    host, client = (check.parse_log(path, role) for path, role in zip(paths, ("host", "client")))
    unit = 0x80010002
    client[75] = copy.deepcopy(client[60])
    client[75].tick = 75
    client[75].bsp = 1
    for peer in (host, client):
        for tick in (90, 120, 150, 180):
            actor = peer[tick].actors[unit]
            actor["position"][0] = 25
            actor["body"] = .5
    result = check.compare(host, client, require_damage=True)
    assert result["verdict"] == "ERROR"
    for metric in ("moved_units", "damaged_units"):
        assert result["stats"][metric] == {"host": 0, "client": 0, "common": 0}
    del client[75]
    assert check.compare(host, client, require_damage=True)["verdict"] == "PASS"


def test_remembered_unit_only_proves_death_from_tracked_life(tmp_path):
    paths = logs(tmp_path)
    host, client = (check.parse_log(path, role) for path, role in zip(paths, ("host", "client")))
    unit = 0x80010002
    for peer in (host, client):
        for tick in (90, 120, 150, 180):
            peer[tick].actors[unit].update(tracked=False, body=.5, dead=tick >= 150)
    result = check.compare(host, client, require_damage=True)
    assert result["verdict"] == "ERROR"
    assert result["stats"]["deaths"]["common"] == result["stats"]["damaged_units"]["common"] == 0
    for peer in (host, client):
        peer[120].actors[unit]["tracked"] = True
    assert check.compare(host, client, require_damage=True)["stats"]["deaths"]["common"] == 1


def test_actual_evidence_levels_are_distinct(tmp_path):
    paths = logs(tmp_path)
    assert compare_paths(paths)["verdict"] == "PASS"
    assert compare_paths(paths, require_damage=True)["verdict"] == "ERROR"
    paths = logs(tmp_path, records(damage=True), records("client", damage=True))
    result = compare_paths(paths, require_damage=True)
    assert result["verdict"] == "PASS"
    assert result["stats"]["deaths"]["common"] == 1


@pytest.mark.parametrize("host,client,reason", [
    ("", "", "insufficient"),
    (records(cinematic=True), records("client", cinematic=True), "non-cinematic"),
    (records(moving=False), records("client", moving=False), "movement"),
    (records(), records("client", moving=False), "movement"),
])
def test_absent_or_stationary_evidence_cannot_pass(tmp_path, host, client, reason):
    result = compare_paths(logs(tmp_path, host, client))
    assert result["verdict"] == "ERROR"
    assert any(reason in problem for problem in result["problems"])


@pytest.mark.parametrize("mutate,field", [
    (lambda state: state.update(position=[20, 2, 3]), "position"),
    (lambda state: state.update(body=0), "body"),
    (lambda state: state.update(dead=1), "dead"),
    (lambda state: state.update(definition=123), "definition"),
    (lambda state: state.update(parent=123, seat=0), "parent"),
])
def test_persistent_real_state_disagreement_fails(tmp_path, mutate, field):
    paths = logs(tmp_path)
    host, client = check.parse_log(paths[0], "host"), check.parse_log(paths[1], "client")
    for snapshot in client.values():
        mutate(next(iter(snapshot.actors.values())))
    result = check.compare(host, client)
    assert result["verdict"] == "FAIL"
    assert any(item["field"] == field for item in result["divergences"])


def test_full_salted_handle_prevents_reused_slot_aliasing(tmp_path):
    paths = logs(tmp_path, client=records("client").replace("80010002", "80090002"))
    result = compare_paths(paths)
    assert result["verdict"] == "FAIL"
    assert result["stats"]["compared_units"] == 0


@pytest.mark.parametrize("bodies", [(-5.166667, 0), (0, -5.166667), (-2, -5)])
def test_nonpositive_overkill_is_equivalent_only_for_confirmed_corpses(tmp_path, bodies):
    paths = logs(tmp_path)
    host, client = check.parse_log(paths[0], "host"), check.parse_log(paths[1], "client")
    for source, body in ((host, bodies[0]), (client, bodies[1])):
        for tick, snapshot in source.items():
            if tick >= 90:
                next(iter(snapshot.actors.values())).update(body=body, dead=1)
    result = check.compare(host, client, require_damage=True)
    assert result["verdict"] == "PASS"
    assert result["stats"]["deaths"]["common"] == 1
    assert result["stats"]["normalized_corpse_body_samples"] == 4
    assert result["stats"]["raw_corpse_body_difference_max"] == abs(bodies[0] - bodies[1])


@pytest.mark.parametrize("left,right,field", [
    ({"body": -5, "dead": 0}, {"body": 0, "dead": 0}, "body"),
    ({"body": -5, "dead": 1}, {"body": 0, "dead": 0}, "dead"),
    ({"body": -5, "dead": 1}, {"body": 0.75, "dead": 1}, "body"),
    ({"body": -5, "dead": 1, "shield": 0.75}, {"body": 0, "dead": 1}, "shield"),
    ({"body": -5, "dead": 1, "parent": 123}, {"body": 0, "dead": 1}, "parent"),
    ({"body": -5, "dead": 1, "position": [20, 2, 3]}, {"body": 0, "dead": 1}, "position"),
])
def test_corpse_rule_preserves_live_body_death_and_other_state_checks(tmp_path, left, right, field):
    paths = logs(tmp_path)
    host, client = check.parse_log(paths[0], "host"), check.parse_log(paths[1], "client")
    for source, state in ((host, left), (client, right)):
        for tick, snapshot in source.items():
            if tick >= 60:
                next(iter(snapshot.actors.values())).update(state)
    result = check.compare(host, client)
    assert result["verdict"] == "FAIL"
    assert any(item["field"] == field for item in result["divergences"])


def test_missing_snapshots_or_bsp_disagreement_cannot_pass(tmp_path):
    paths = logs(tmp_path)
    host, client = check.parse_log(paths[0], "host"), check.parse_log(paths[1], "client")
    assert check.compare(host, {0: client[0]})["verdict"] == "FAIL"
    for snapshot in client.values():
        snapshot.bsp = 1
    assert check.compare(host, client)["verdict"] == "FAIL"


def test_client_healing_cannot_be_read_backwards_as_damage(tmp_path):
    paths = logs(tmp_path)
    host, client = check.parse_log(paths[0], "host"), check.parse_log(paths[1], "client")
    unit = next(iter(host[0].actors))
    # The client only heals at 10. Once host 10 matches it, host 11 must
    # never reuse the older injury at 9 as a new damage event.
    client[0].actors[unit]["body"] = 0.9
    host[30].actors[unit]["body"] = 0.9
    source = {10: host[0], 11: host[30], 40: host[60], 70: host[90]}
    peer = {10: client[30], 9: client[0], 40: client[60], 70: client[90]}
    result = check.compare(source, peer, minimum_snapshots=3, require_damage=True)
    assert result["stats"]["damaged_units"]["client"] == 0
    assert result["stats"]["compared_snapshots"] == 3
    assert result["problems"] == ["no common damage or death transition observed"]
    assert result["verdict"] == "ERROR"


def test_bounded_tick_alignment_and_transient_corrections(tmp_path):
    paths = logs(tmp_path)
    host, client = check.parse_log(paths[0], "host"), check.parse_log(paths[1], "client")
    shifted = {tick + 2: copy.deepcopy(snapshot) for tick, snapshot in client.items()}
    shifted[2].actors[next(iter(shifted[2].actors))]["position"] = [30, 2, 3]
    assert check.compare(host, shifted)["verdict"] == "PASS"
    assert check.compare(host, {tick + 3: snapshot for tick, snapshot in client.items()})["verdict"] == "FAIL"


@pytest.mark.parametrize("corrupt", [
    lambda text: text.rsplit("network test: actors", 1)[0],
    lambda text: text.replace("80010002", "0002"),
    lambda text: text.replace(" 2 3 ", " nan 3 "),
    lambda text: text.replace("1 cinematic", "2 cinematic"),
    lambda text: text + text,
    lambda text: text.replace("host", "client"),
    lambda text: text + "EXCEPTION halt in source/tag_files/tag_groups.c\n",
])
def test_malformed_truncated_or_replayed_evidence_refused(tmp_path, corrupt):
    path = tmp_path / "bad.log"
    path.write_text(corrupt(records()), encoding="utf-8")
    with pytest.raises(ValueError):
        check.parse_log(path, "host")


def test_cli_outputs_machine_readable_error_without_fake_success(tmp_path):
    paths = logs(tmp_path, "no actors\n", "no actors\n")
    output = tmp_path / "result.json"
    process = subprocess.run([sys.executable, str(Path(check.__file__)), *map(str, paths), "--json", str(output)],
                             capture_output=True, text=True)
    assert process.returncode == 2
    assert json.loads(output.read_text())["verdict"] == "ERROR"
