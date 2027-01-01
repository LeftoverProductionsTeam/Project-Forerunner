#!/usr/bin/env python3
"""Compare opt-in native AI readback; empty or cinematic-only logs cannot pass.

This checks actual replicated unit state, not AI decisions on the client (only
the host runs AI). A pass is bounded snapshot agreement, not campaign completion;
the native launcher must also verify process exits and its private debug logs.
"""
import argparse
from dataclasses import dataclass, field
import json
import math
from pathlib import Path
import re
import sys

HANDLE = re.compile(r"[0-9a-fA-F]{8}")


@dataclass
class Snapshot:
    tick: int
    actors: dict = field(default_factory=dict)
    cinematic: bool = False
    bsp: int = -1
    # Local campaign only. Full unit handle -> (team, encounter, squad).
    squads: dict = field(default_factory=dict)
    # Host/local only. Never treat a steering waypoint as the script's goal.
    orders: dict = field(default_factory=dict)
    navigation: dict = field(default_factory=dict)


def _point(fields, label):
    start = fields.index(label) + 1
    point = tuple(float(x) for x in fields[start:start + 3])
    if len(point) != 3 or not all(map(math.isfinite, point)):
        raise ValueError(f"invalid AI {label}")
    return point


def _order(fields):
    trace = {}
    if len(fields) > 20:
        if fields[20::2] != ["timeslice", "refreshed", "thwarted", "complete"] or (
                len(fields) != 28 or any(flag not in ("0", "1") for flag in fields[21::2])):
            raise ValueError("invalid AI movement flags")
        trace = {key: flag == "1" for key, flag in zip(fields[20::2], fields[21::2])}
        fields = fields[:20]
    if len(fields) != 20 or fields[2:12:2] != ["list", "command", "finished", "destination", "surface"] or (
            fields[12] != "point" or fields[16] != "radius" or fields[18] != "explicit"):
        raise ValueError("invalid AI order layout")
    radius = float(fields[17])
    if not math.isfinite(radius) or radius <= 0 or any(fields[i] not in ("0", "1") for i in (7, 9, 19)):
        raise ValueError("invalid AI order radius or flags")
    point = _point(fields, "point")
    return dict(list_index=int(fields[3]), command=int(fields[5]), finished=fields[7] == "1",
                surface=int(fields[11]), point=point if fields[9] == "1" else None,
                radius=radius, explicit=fields[19] == "1", **trace)


def _navigation(fields):
    path = fields[fields.index("path") + 1].split("/")
    if len(path) != 3 or path[0] not in ("0", "1"):
        raise ValueError("invalid AI path")
    state = {key: int(fields[fields.index(key) + 1])
             for key in ("active", "dormant", "action", "moving", "destination", "arrived")}
    return dict(state, path_valid=path[0] == "1", step=int(path[1]), steps=int(path[2]),
                target=_point(fields, "target"), throttle=_point(fields, "throttle"))


def parse_log(path, role, *, controls=False, through_tick=None):
    """Peer comparisons require a single timeline, even after a checkpoint."""
    snapshots = {}
    for snapshot in _snapshots(path, role, controls=controls, through_tick=through_tick):
        if snapshot.tick in snapshots:
            raise ValueError(f"{path}: repeated tick {snapshot.tick}")
        snapshots[snapshot.tick] = snapshot
    if through_tick is not None and max(snapshots, default=-1) < through_tick:
        raise ValueError(f"{path}: actor capture ended before tick {through_tick}")
    return snapshots


def local_campaign_snapshots(path):
    """Yield (attempt, snapshot) in capture order. A rewind starts a new
    timeline but is not by itself proof that a checkpoint restored correctly.
    """
    attempt, last = 0, -1
    for snapshot in _snapshots(path, "local", controls=True):
        if snapshot.tick == last:
            raise ValueError(f"{path}: repeated tick {last} without a rewind")
        if snapshot.tick < last:
            attempt += 1
        last = snapshot.tick
        yield attempt, snapshot


def _snapshots(path, role, *, controls=False, through_tick=None):
    with Path(path).open(encoding="utf-8", errors="replace") as stream:
        yield from _read_snapshots(stream, path, role, controls, through_tick)


def _read_snapshots(stream, path, role, controls, through_tick=None):
    pending = {}
    complete = False
    for number, line in enumerate(stream, 1):
        if "EXCEPTION halt" in line or "EXCEPTION_ACCESS_VIOLATION" in line:
            raise ValueError(f"{path}:{number}: native engine exception")
        # A managed stop may split a later sample. Only bound a requested
        # window after its closing summary, still rejecting engine exceptions.
        if complete:
            continue
        actor = "network test: actor " in line
        summary = "network test: actors " in line
        control = controls and "network test: ai control " in line
        order = controls and "network test: ai order " in line
        if not actor and not summary and not control and not order:
            continue
        try:
            if control or order:
                marker = "network test: ai order " if order else "network test: ai control "
                fields = line.split(marker, 1)[1].split()
                sample = pending.get(int(fields[0]))
                if sample is None or not HANDLE.fullmatch(fields[1]):
                    raise ValueError("orphan campaign AI control")
                unit = int(fields[1], 16)
                if unit not in sample.actors or unit in sample.squads:
                    raise ValueError("missing or repeated campaign unit")
                if order:
                    if unit in sample.orders:
                        raise ValueError("duplicate AI order")
                    sample.orders[unit] = _order(fields)
                    continue
                if "path" in fields or unit in sample.orders:
                    sample.navigation[unit] = _navigation(fields)
                sample.squads[unit] = tuple(int(fields[fields.index(key) + 1])
                                             for key in ("actor_team", "encounter", "squad"))
                continue
            parts = line.split("network test: actor" + ("s " if summary else " "), 1)[1].split()
            tick = int(parts[0])
            if tick < 0 or parts[1] != role:
                raise ValueError("unexpected role or negative tick")
            if controls and pending and tick not in pending:
                raise ValueError("campaign tick changed before snapshot ended")
            snapshot = pending.setdefault(tick, Snapshot(tick))
            if actor:
                if len(parts) != 13 or not all(HANDLE.fullmatch(parts[i]) for i in (2, 3, 10)):
                    raise ValueError("invalid actor fields or full network handle")
                values = [float(value) for value in parts[4:9]]
                if not all(math.isfinite(value) for value in values):
                    raise ValueError("non-finite unit state")
                if parts[9] not in ("0", "1") or parts[12] not in ("0", "1"):
                    raise ValueError("invalid dead/tracked flag")
                identity = int(parts[2], 16)
                if identity in snapshot.actors:
                    raise ValueError("duplicate unit handle")
                snapshot.actors[identity] = {
                    "definition": int(parts[3], 16), "position": values[:3],
                    "body": values[3], "shield": values[4], "dead": int(parts[9]),
                    "parent": int(parts[10], 16), "seat": int(parts[11]), "tracked": int(parts[12])}
            else:
                if len(parts) != 7 or parts[3] != "cinematic" or parts[4] not in ("0", "1") or parts[5] != "bsp":
                    raise ValueError("invalid snapshot terminator")
                if int(parts[2]) != len(snapshot.actors):
                    raise ValueError("snapshot count differs from actual records")
                snapshot.cinematic, snapshot.bsp = parts[4] == "1", int(parts[6])
                if snapshot.orders.keys() - snapshot.navigation.keys():
                    raise ValueError("AI order without matching control")
                del pending[tick]
                complete = through_tick is not None and tick >= through_tick
                yield snapshot
        except (ValueError, IndexError) as error:
            raise ValueError(f"{path}:{number}: {error}") from error
    if pending:
        raise ValueError(f"{path}: unterminated actor snapshots at ticks {sorted(pending)}")


def compare(host, client, *, position=1.0, vitality=0.15, persist=3, minimum_snapshots=5,
            tick_slop=2, require_damage=False):
    result = {"schema": "forerunner.native-actors/1", "verdict": "ERROR", "problems": [],
              "divergences": [], "limits": {"position": position, "vitality": vitality,
                  "persist": persist, "minimum_snapshots": minimum_snapshots, "tick_slop": tick_slop,
                  "corpse_body": "nonpositive body values equivalent only when both units are dead"},
              "stats": {"compared_snapshots": 0, "compared_units": 0, "position_max": 0.0,
                        "same_parent_position_max": 0.0, "attachment_mismatch_samples": 0,
                        "normalized_corpse_body_samples": 0, "raw_corpse_body_difference_max": 0.0}}
    available = []
    client_index = {}
    for index, (tick, sample) in enumerate(sorted(client.items())):
        if not sample.cinematic:
            available.append(tick)
            client_index[tick] = index
    cursor = 0
    runs, reported = {}, set()
    previous = None
    moved, damaged, deaths, living = ({"host": set(), "client": set()} for _ in range(4))

    def mismatch(key, tick, detail):
        runs[key] = runs.get(key, 0) + 1
        if runs[key] >= persist and key not in reported:
            result["divergences"].append({"tick": tick, "unit": key[0], "field": key[1], "detail": detail})
            reported.add(key)

    def observe(role, identity, state, old):
        if not state["dead"] and state["tracked"]:
            living[role].add(identity)
        if old and old["tracked"] and old["definition"] == state["definition"]:
            # Seat transforms and world positions are different coordinate frames.
            if (not old["dead"] and not state["dead"] and state["tracked"]
                    and old["parent"] == state["parent"] and old["seat"] == state["seat"]):
                if math.dist(old["position"], state["position"]) > 0.05:
                    moved[role].add(identity)
            if not old["dead"] and (state["tracked"] or state["dead"]) and (
                    state["body"] < old["body"] - 0.00002 or
                    state["shield"] < old["shield"] - 0.00002):
                damaged[role].add(identity)
            if not old["dead"] and state["dead"]:
                deaths[role].add(identity)

    for tick, source in sorted(host.items()):
        if source.cinematic:
            previous = None
            continue
        # Compare in simulation order. Revisiting an earlier client tick
        # after an exact match can turn healing into apparent damage.
        # The nearer sample wins, with ties going to the earlier tick.
        while (cursor + 1 < len(available) and
               abs(available[cursor + 1] - tick) < abs(available[cursor] - tick)):
            cursor += 1
        if cursor == len(available) or abs(available[cursor] - tick) > tick_slop:
            previous = None
            mismatch((None, "snapshot"), tick, "client has no nearby non-cinematic snapshot")
            continue
        client_tick = available[cursor]
        target = client[client_tick]
        cursor += 1
        runs[(None, "snapshot")] = 0
        if source.bsp != target.bsp:
            previous = None
            mismatch((None, "bsp"), tick, f"host {source.bsp}, client {target.bsp}")
            continue
        runs[(None, "bsp")] = 0
        # Require adjacent paired observations for transitions. Never bridge
        # a missing actor, interrupted comparison, cinematic or region change.
        prior = previous
        previous = (source, target, client_index[client_tick])
        if prior and (prior[0].bsp != source.bsp or prior[2] + 1 != client_index[client_tick]):
            prior = None
        result["stats"]["compared_snapshots"] += 1
        bad = set()
        for identity in source.actors.keys() | target.actors.keys():
            if identity not in source.actors or identity not in target.actors:
                key = (identity, "membership")
                bad.add(key)
                mismatch(key, tick, "missing from host" if identity not in source.actors else "missing from client")
                continue
            left, right = source.actors[identity], target.actors[identity]
            result["stats"]["compared_units"] += 1
            paired = prior and identity in prior[0].actors and identity in prior[1].actors
            observe("host", identity, left, prior[0].actors[identity] if paired else None)
            observe("client", identity, right, prior[1].actors[identity] if paired else None)
            distance = math.dist(left["position"], right["position"])
            result["stats"]["position_max"] = max(result["stats"]["position_max"], distance)
            differences = {name: left[name] != right[name] for name in ("definition", "dead", "parent", "seat")}
            # A rider uses parent-local coordinates. Keep the raw maximum and
            # every divergence check, but distinguish dismounts from spatial drift.
            if differences["parent"] or differences["seat"]:
                result["stats"]["attachment_mismatch_samples"] += 1
            if not differences["parent"]:
                result["stats"]["same_parent_position_max"] = max(
                    result["stats"]["same_parent_position_max"], distance)
            differences["position"] = distance > position
            differences.update({name: abs(left[name] - right[name]) > vitality for name in ("body", "shield")})
            # Dead units leave network_actors' control table. The kill replay
            # uses body zero; host damage may retain negative overkill, and
            # distributed_vitality_pack clamps negative values to zero. Keep
            # positive bodies and every live/dead disagreement fully checked.
            if left["dead"] and right["dead"] and left["body"] <= 0 and right["body"] <= 0:
                raw = abs(left["body"] - right["body"])
                if raw:
                    result["stats"]["normalized_corpse_body_samples"] += 1
                    result["stats"]["raw_corpse_body_difference_max"] = max(
                        result["stats"]["raw_corpse_body_difference_max"], raw)
                differences["body"] = False
            for name, differs in differences.items():
                if differs:
                    key = (identity, name)
                    bad.add(key)
                    mismatch(key, tick, f"host {left.get(name)}, client {right.get(name)}")
        for key in list(runs):
            if key[0] is not None and key not in bad:
                runs[key] = 0

    for name, evidence in (("live_units", living), ("moved_units", moved),
                           ("damaged_units", damaged), ("deaths", deaths)):
        result["stats"][name] = {role: len(units) for role, units in evidence.items()}
        result["stats"][name]["common"] = len(evidence["host"] & evidence["client"])
    if result["stats"]["compared_snapshots"] < minimum_snapshots:
        result["problems"].append("insufficient non-cinematic common snapshots")
    if not result["stats"]["live_units"]["common"]:
        result["problems"].append("no common live tracked AI units")
    if not result["stats"]["moved_units"]["common"]:
        result["problems"].append("no common tracked AI movement observed")
    if require_damage and not (result["stats"]["damaged_units"]["common"] or result["stats"]["deaths"]["common"]):
        result["problems"].append("no common damage or death transition observed")
    result["verdict"] = "FAIL" if result["divergences"] else "ERROR" if result["problems"] else "PASS"
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("host", type=Path)
    parser.add_argument("client", type=Path)
    parser.add_argument("--require-damage", action="store_true", help="also require observed damage/death on both peers")
    parser.add_argument("--json", type=Path)
    args = parser.parse_args()
    try:
        result = compare(parse_log(args.host, "host"), parse_log(args.client, "client"),
                         require_damage=args.require_damage)
    except (ValueError, OSError) as error:
        result = {"schema": "forerunner.native-actors/1", "verdict": "ERROR", "problems": [str(error)]}
    encoded = json.dumps(result, indent=2) + "\n"
    if args.json:
        args.json.write_text(encoded, encoding="utf-8")
    print(encoded, end="")
    return {"PASS": 0, "FAIL": 1, "ERROR": 2}[result["verdict"]]


if __name__ == "__main__":
    sys.exit(main())
