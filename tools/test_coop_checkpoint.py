"""Checkpoint gameplay must not replace the host's live session membership."""
from pathlib import Path
import subprocess

import pytest

from harness import function, mutated, structure
from test_coop_checkpoint_recovery import define_value
from test_hud_button_style import run_c

ROOT = Path(__file__).resolve().parents[1]


def _paired_campaign_walks(samples, paired, resumed):
    import math
    # Reject a large jump such as a teleport out of the cryotube.
    moving = set()
    for first, second in zip(paired, paired[1:]):
        if min(first) < max(resumed) or any(not 25 <= b - a <= 35 for a, b in zip(first, second)):
            continue
        for i in (0, 1):
            points = [[samples[j][pair[j]]["players"][i]["position"][:2]
                       for j in range(2)] for pair in (first, second)]
            if (all(math.dist(*p) < 0.6 for p in points)
                    and all(0.25 < math.dist(*path) < 4 for path in zip(*points))):
                moving.add(i)
    return moving


def test_campaign_walk_requires_agreement_after_control_returns():
    """Reject a cutscene reposition, frozen guest, stale motion or unmatched timestamps."""
    from copy import deepcopy

    def sample(x):
        return {"players": {i: {"position": (x, i, 0)} for i in (0, 1)}}

    host = {30: sample(0), 60: sample(50), 90: sample(51)}
    guest = deepcopy(host)
    paired = [(30, 30), (60, 60), (90, 90)]
    assert _paired_campaign_walks((host, guest), paired[:2], [30, 30]) == set()
    assert _paired_campaign_walks((host, guest), paired, [60, 60]) == {0, 1}
    assert _paired_campaign_walks((host, guest), paired, [60, 90]) == set()
    assert _paired_campaign_walks((host, guest), paired[::2], [30, 30]) == set()
    guest[90]["players"][1]["position"] = (50, 1, 0)
    assert _paired_campaign_walks((host, guest), paired, [60, 60]) == {0}
    guest[90]["players"][0]["position"] = (49, 0, 0)
    assert _paired_campaign_walks((host, guest), paired, [60, 60]) == set()


def _campaign_seats(log):
    import re
    return {(int(t), int(p)): (vehicle, int(seat)) for t, p, vehicle, seat in
            re.findall(r"network test: seated (\d+) (\d+) ([0-9a-f]{8}) seat (\d+)", log)}


def _paired_evacuation(host, guest, boarded):
    """The pickup must be one vehicle with both riders, after the last boarding cue."""
    paired = []
    for (tick, slot), (vehicle, seat) in host.items():
        if slot or tick < boarded or guest.get((tick, slot)) != (vehicle, seat):
            continue
        other = host.get((tick, 1))
        if other and other[0] == vehicle and other[1] != seat and guest.get((tick, 1)) == other:
            paired.append((tick, vehicle, seat, other[1]))
    return paired


def _paired_pilots(host, guest, boarded):
    # Both peers must report the same pilots in distinct driver seats.
    matches = []
    for (tick, slot), first in host.items():
        if tick < boarded or slot != 0 or first[1] != 0:
            continue
        second = host.get((tick, 1))
        if not second or second[1] != 0 or second[0] == first[0]:
            continue
        if guest.get((tick, 0)) == first and guest.get((tick, 1)) == second:
            matches.append((tick, first[0], second[0]))
    return matches


def test_pilots_require_two_distinct_aircraft_and_matching_drivers():
    host = {(90, 0): ("e6040003", 0), (90, 1): ("e6050004", 0)}
    assert _paired_pilots(host, host, 90) == [(90, "e6040003", "e6050004")]
    assert not _paired_pilots(host, host, 91)
    assert not _paired_pilots(host, {(90, 0): host[90, 0]}, 90)
    assert not _paired_pilots(host, {(90, 1): host[90, 0], (90, 0): host[90, 1]}, 90)
    for invalid in (host[90, 0], ("e6050004", 1)):
        seats = {**host, (90, 1): invalid}
        assert not _paired_pilots(seats, seats, 90)


def test_evacuation_requires_both_players_on_the_same_ship():
    seats = {(30, 0): ("e6040003", 1), (30, 1): ("e6040003", 2)}
    assert _paired_evacuation(seats, seats, 29) == [(30, "e6040003", 1, 2)]
    assert not _paired_evacuation(seats, seats, 31)
    assert not _paired_evacuation(seats, {(30, 0): seats[30, 0]}, 29)
    for wrong in (("e6040003", 1), ("e6030001", 2)):
        invalid = {**seats, (30, 1): wrong}
        assert not _paired_evacuation(invalid, invalid, 29)
        assert not _paired_evacuation(seats, invalid, 29)


def _campaign_handoff(net, logs, debug, processes, profile, frames, startup_frames, level):
    """Use the map's own win script. No variant rotation, game_won or next-level command."""
    import re
    import time
    from forerunner_playtest import complete_native_frame

    finale = level == "d40"
    deadline = time.monotonic() + (450 if finale else 240 if level == "b30" else 200)
    following, credit, last_cue = {
        "a50": ("b30", 2, "device_set_position hangar_door_b 1"),
        "b30": ("b40", 3, 'vehicle_load_magic extraction_pelican "p-riderrf" (unit (list_get (players) 1))'),
        "b40": ("c10", 4, "device_set_position control_door_d 1"),
        "c20": ("c40", 6, "object_teleport (unit (list_get (players) 1)) chief_index_walk_base"),
        "c40": ("d20", 7, "object_teleport (unit (list_get (players) 0)) chief_extraction_base"),
        "d20": ("d40", 8, 'vehicle_load_magic ending_banshee1 "" (unit (list_get (players) 0))'),
        "d40": ("a10", 9, "object_teleport (unit (list_get (players) 0)) flood1_hangar_base_r"),
    }[level]
    moved = approach = False
    headings = []
    control_start = None
    extraction = []
    intro_vote = None
    finish = flags = None
    resumed = None
    last_input = 0
    landed = False
    paired = []
    flight = []
    while time.monotonic() < deadline and all(p.poll() is None for p in processes):
        time.sleep(.5)
        ticks = [net.latest_tick(log) or 0 for log in logs]
        if level == "b30" and finish is None:
            # Skip the map-room shot when it becomes skippable, then
            # walk through the entrance volume to call the extraction.
            if intro_vote is None and min(ticks) >= 46 * 30 and debug[0].exists():
                if "the cutscene can be skipped" in debug[0].read_text(errors="replace"):
                    intro_vote = ticks
                    for log in logs:
                        (log.parent / "input").write_text("a")
            if not moved and min(ticks) >= 60 * 30:
                for log in logs:
                    (log.parent / "input").write_text("hold:S " * 9)
                moved = True
        if (finale or level in ("c20", "c40", "d20")) and intro_vote is None:
            # Do not let the ending overlap the opening cinematic.
            # Otherwise the vote rewinds into the opening checkpoint.
            if min(ticks) >= 90 and debug[0].exists() and "the cutscene can be skipped" in debug[0].read_text(errors="replace"):
                intro_vote = ticks
                for log in logs:
                    (log.parent / "input").write_text("a")
            continue
        if finish is None:
            host_log = logs[0].read_text(errors="replace")
            cue = re.search(r"cue at tick (\d+):\s+\(" + re.escape(last_cue) + r"\)", host_log)
            if level == "d20" and not approach:
                mark = re.search(r"cue at tick (\d+):.*?1\)\) waypoint4", host_log)
                if mark and min(ticks) >= int(mark[1]) + 12:
                    trace = debug[0].read_text(errors="replace")
                    assert "couldn't teleport player" not in trace, trace[-500:]
                    assert "skipping the cutscene (2 of 2 voted)" in trace
                    # Pass the crate on opposite sides to start the landing script.
                    for log, side in zip(logs, ("D", "A")):
                        (log.parent / "input").write_text(f"hold:{side} " + "hold:S " * 5)
                    approach = True
            if level == "c20" and not approach:
                first = re.search(r"cue at tick (\d+):.*?chief_index_walk_base", host_log)
                if first and min(ticks) >= int(first[1]) + 12:
                    for log in logs:
                        (log.parent / "input").write_text("hold:W " * 2)
                    approach = True
            if level in ("c20", "c40") and cue and not moved and min(ticks) >= int(cue[1]) + 12:
                trace = debug[0].read_text(errors="replace")
                assert "couldn't teleport player" not in trace, (level, ticks, trace[-500:])
                assert "skipping the cutscene (2 of 2 voted)" in trace
                if level == "c20":
                    assert approach
                else:
                    # Check the two opposite flag headings before the BSP
                    # switch. Body rotation alone does not prove local aim.
                    mark = re.search(r"cue at tick (\d+):.*?player1_start", host_log)
                    assert mark
                    snapshots = [net.parse_log(log)[0] for log in logs]
                    for h, g in net.pair_ticks(*snapshots):
                        if int(mark[1]) + 24 <= min(h, g) and max(h, g) < int(mark[1]) + 90:
                            views = (snapshots[0][h], snapshots[1][g])
                            headings.append((h, g, [tuple(row["players"][i].get("aim", (None,))[0]
                                                          for i in (0, 1)) for row in views]))
                    assert any(a == b and a in ((-90, 90), (90, -90)) for _, _, (a, b) in headings), headings
                # The script addresses players by roster order. Either one
                # must be able to walk forward into the final trigger.
                for log in logs:
                    (log.parent / "input").write_text("hold:W " * 2)
                moved = True
            if not cue or min(ticks) < int(cue[1]) + 240:
                continue
            if finale:
                trace = debug[0].read_text(errors="replace")
                assert "skipping the cutscene (2 of 2 voted)" in trace
                # Both players occupy the X70 pause flags while
                # the stock script runs. Do not vote through a different scene.
                snapshots = [net.parse_log(log)[0] for log in logs]
                if not all(any(t >= int(cue[1]) and set(row["players"]) == {0, 1} and
                                   all(1055 < p["position"][0] < 1057 for p in row["players"].values())
                               for t, row in data.items()) for data in snapshots):
                    continue
            elif level == "d20":
                assert approach
                seats = [_campaign_seats(log.read_text(errors="replace")) for log in logs]
                extraction = _paired_pilots(*seats, int(cue[1]))
                assert len(extraction) >= 3, ([list(s.items())[-6:] for s in seats], host_log[-600:])
            elif level != "c20":
                if level == "c40":
                    assert debug[0].read_text(errors="replace").count("the cutscene can be skipped") >= 2, (
                        "third generator never activated", ticks, host_log[-800:])
                for log in logs:
                    (log.parent / "input").write_text("a")
            if level == "b30":
                seats = [_campaign_seats(log.read_text(errors="replace")) for log in logs]
                assert intro_vote and debug[0].read_text(errors="replace").count("skipping the cutscene (2 of 2 voted)") >= 1
                extraction = _paired_evacuation(*seats, int(cue[1]))
                assert extraction, (intro_vote, [list(s.items())[-6:] for s in seats])
            finish = ticks
        if flags is None:
            # Win64 player_profile_file_block starts with player_profile, then the checksum.
            # Twelve UTF-16 name units and two shorts precede the ten mission masks.
            saved = profile.read_bytes()[28:38]
            if not any(saved):
                continue
            if level in ("c20", "c40"):
                assert moved and intro_vote
            flags = saved
            expected = bytearray(10)
            expected[credit] = 2
            assert flags == expected, list(flags)
            if finale:
                startup_frames.update(frames.glob("*.bmp"))
                for log in logs:
                    (log.parent / "input").write_text("a")
        # A new clock, precache or flying camera alone is insufficient.
        if (min(ticks) < 90 or (not resumed and max(ticks) >= min(finish)) or
                not all(f"levels\\{following}\\{following}" in f.read_text(errors="replace").lower() for f in debug)):
            continue
        # Remember the clock reset for every destination. A long insertion
        # can overtake the previous mission's tick before both units appear.
        skip_insertion = level in ("c20", "d20")
        if skip_insertion:
            _, marker, scene = debug[0].read_text(errors="replace").lower().rpartition(
                fr"precaching map 'levels\{following}\{following}'")
            if not marker:
                continue
        if not resumed:
            if skip_insertion:
                # Safe insertion flags can look like a playable pair.
                # Wait for this map's vote prompt, then skip on both machines.
                if "the cutscene can be skipped" not in scene:
                    continue
                for log in logs:
                    (log.parent / "input").write_text("a")
            resumed = ticks
        if skip_insertion and "skipping the cutscene (2 of 2 voted)" not in scene:
            continue
        if skip_insertion and control_start is None:
            # Neither the cinematic's standing bipeds nor the vote itself
            # count as control of the new mission.
            control_start = ticks
        if level == "d20" and min(ticks) >= last_input + 90:
            last_input = min(ticks)
            for log in logs:
                (log.parent / "input").write_text("hold:W hold:D" if last_input % 180 < 90 else "hold:S hold:A")
        if finale:
            # A10 can start unarmed. Check actual movement on
            # both machines after input instead of requiring a starting gun.
            if min(ticks) >= last_input + 90 or max(ticks) < last_input:
                last_input = min(ticks)
                for log in logs:
                    (log.parent / "input").write_text("a hold:W hold:D" if last_input % 180 < 90 else "a hold:S hold:A")
        samples = []
        for log in logs:
            rows, _, errors = net.parse_log(log)
            assert not errors, errors[:2]
            samples.append(rows)
        paired = []
        for h, g in net.pair_ticks(*samples):
            views = (samples[0][h], samples[1][g])
            if ({s["local"] for s in views} == {0, 1} and all(
                    s["playing"] and set(s["players"]) == {0, 1} and
                    all(p["alive"] and p["body"] > 0 and (finale or p["weapons"]) and not p["riding"]
                        for p in s["players"].values()) for s in views)):
                paired.append((h, g))
        if level == "a50":
            # parse_log retains only the new level. Require both players
            # aboard two different aircraft before accepting a beach spawn.
            flight = [(h, g) for h, g in net.pair_ticks(*samples)
                      if all(set(row["players"]) == {0, 1} and row["playing"]
                             and all(p["alive"] and p["riding"] for p in row["players"].values())
                             for row in (samples[0][h], samples[1][g]))]
            if len(flight) < 3:
                continue
            paired = [(h, g) for h, g in paired if h > flight[-1][0] and g > flight[-1][1]]
        if skip_insertion:
            paired = [(h, g) for h, g in paired if min(h, g) > max(control_start)]
        if not paired:
            continue
        if finale or level == "d20":
            moving = _paired_campaign_walks(samples, paired, control_start or resumed)
            if moving != {0, 1}:
                continue
        if not landed:
            startup_frames.update(frames.glob("*.bmp"))
            landed = True
        if len(paired) >= 3 and any(complete_native_frame(p) for p in set(frames.glob("*.bmp")) - startup_frames):
            result = {"completion": list(flags), "paired": paired, "last": ticks}
            if level == "b30":
                result.update(extraction=extraction[-4:], map_vote=intro_vote)
            if level == "a50":
                seats = [_campaign_seats(log.read_text(errors="replace")) for log in logs]
                expected = [seats[0][flight[0][0], i] for i in (0, 1)]
                assert expected[0][0] != expected[1][0], expected
                for h, g in flight:
                    for i in (0, 1):
                        assert seats[0].get((h, i)) == seats[1].get((g, i)) == expected[i], (h, g, i, expected)
                result.update(flight=(flight[0], flight[-1], len(flight)), seats=expected)
            if finale:
                result.update(intro_vote=intro_vote, escape=finish, returned=resumed, moving=sorted(moving))
            elif level == "d20":
                result.update(banshees=extraction[-3:], intro_vote=intro_vote, destination=resumed,
                              after_vote=control_start, moving=sorted(moving))
            else:
                result["index_check" if level == "c20" else "vote"] = finish
                if level in ("c20", "c40"):
                    result.update(intro_vote=intro_vote, destination=resumed)
                if headings:
                    result.update(headings=headings)
            return result
    raise AssertionError((level + " handoff timed out", finish, list(profile.read_bytes()[28:38]), paired, flight[-3:],
                          [f.read_text(errors="replace")[-650:] for f in logs + debug]))


def _check_beach_recovery(data, tick, rewind, logs, players):
    """One saved Ghost pad, two dead players, one replacement on each machine."""
    from collections import defaultdict
    import math
    import struct
    from item_sync_check import ITEM

    # FRCOOP02 appends the native home table after the variable rider section.
    saved_tick, count = struct.unpack_from("<ii", data)
    assert saved_tick == tick and 0 < count <= 256
    stride, remainder = divmod(len(data) - 8, count)
    assert not remainder and stride >= 36
    rows = [struct.unpack_from("<iII5h2x3f", data, 8 + i * stride) for i in range(count)]
    # Stock B30 scenario vehicle 21 is beach_ghost_3. It settled before saving.
    home, = (row for row in rows if row[0] == 21)
    assert home[3:5] == (0, 15), home
    original = home[1] & 0xffff
    dead, driving, replaced = [], [], []
    for log, samples in zip(logs, players):
        dead.append({t for t, row in samples.items() if tick < t < rewind and set(row["players"]) == {0, 1}
                     and all(not p["alive"] for p in row["players"].values())})
        driving.append({(t, i) for t, row in samples.items() if t > rewind
                        for i, player in row["players"].items() if player.get("riding")})
        ghosts = defaultdict(dict)
        with log.open(errors="replace") as stream:
            for line in stream:
                item = ITEM.search(line.rstrip())
                if item and item[8] == r"vehicles\ghost\ghost":
                    ghosts[int(item[1])][int(item[2])] = tuple(map(float, item.group(3, 4, 5)))
        origin = home[-3:]
        assert any(rewind < t and original in units and math.dist(units[original], origin) < 0.25
                   for t, units in ghosts.items()), (original, origin)
        replaced.append({(t, idx) for t, units in ghosts.items()
                         if t > rewind and len(units) == 2 and original in units
                         and math.dist(units[original], origin) > 5
                         for idx, pos in units.items() if idx != original and math.dist(pos, origin) < 0.25})
    deaths, rides, copies = set.intersection(*dead), set.intersection(*driving), set.intersection(*replaced)
    assert deaths and rides and len(copies) >= 3 and len({idx for _, idx in copies}) == 1, (dead, driving, replaced)
    return dict(dead=sorted(deaths), riding=min(rides), replacement=min(copies), samples=len(copies))


def _check_spirit_drop(checkpoint, host, guest, tick, rewinds, initial, recovery=None):
    """Match B30's saved Spirit manifest to new live unit handles on each timeline."""
    from collections import Counter
    import struct

    with checkpoint.open("rb") as stream:
        signature, _, _, extra, saved_tick = struct.unpack("<8s4i", stream.read(24))
        assert signature == b"FRCOOP02" and tick == saved_tick and 0 < extra <= 65536
        stream.seek(-extra, 2)
        data = stream.read(extra)
    words, vehicles, pending, ship, releasing, released, delay, seats = struct.unpack_from("<8I", data)
    assert vehicles == releasing == 1 and seats == 8 and released and pending
    offset = 8 + seats * 2
    assert words == offset + pending * 4 and words * 4 <= extra
    expected = Counter()
    for i in range(pending):
        vehicle, _, encounter, squad = struct.unpack_from("<4I", data, 4 * (offset + i * 4))
        assert vehicle == ship
        expected[encounter & 0xffff, squad & 0x7fff] += 1

    # Network clocks continue across rewinds. Count handles afresh each time.
    # A casualty during deployment must not hide a missing or duplicate actor.
    starts = [tick, *rewinds]
    for start, end in zip(starts, starts[1:] + [min(max(host), max(guest))]):
        assert start < end and initial
        arrived = {}
        seen = set()
        for now, sample in host.items():
            if start < now <= end:
                for unit, (team, encounter, squad) in sample.squads.items():
                    if team == 3 and unit not in initial:
                        arrived.setdefault(unit, (encounter, squad))
        for now, sample in guest.items():
            if start < now <= end:
                seen.update(sample.actors)
        assert Counter(arrived.values()) == expected, (start, end, expected, Counter(arrived.values()))
        assert not arrived.keys() - seen, (start, arrived.keys() - seen)
    result = dict(starts=starts, released=released, pending=pending, delay=delay)
    if recovery:
        result["recovery"] = _check_beach_recovery(data[words * 4:], tick, rewinds[0], *recovery)
    return result


def _host_rules_source():
    source = (ROOT / "port/linux/game/coop_enemies.c").read_text()
    return r'''
enum { HOST_BATTLES_SIGNATURE=0x46434231 };
enum { _coop_enemies_none, _coop_enemies_per_player, _coop_enemies_multiplier };
enum { COOP_ENEMIES_MINIMUM_PERCENT=25, COOP_ENEMIES_MAXIMUM_PERCENT=200,
       COOP_ENEMIES_MINIMUM_MULTIPLIER=2, COOP_ENEMIES_MAXIMUM_MULTIPLIER=32 };
''' + function(source, "coop_enemies_host_checkpoint_valid") + "\n"


def test_host_campaign_scaling_checkpoint(tmp_path):
    """Keep lobby preferences separate from restored campaign rules."""
    source = (ROOT / "port/linux/game/coop_enemies.c").read_text()
    run_c(tmp_path, r"""
#include <assert.h>
#define TRUE 1
#define FALSE 0
typedef int boolean;
static int host=1;
static boolean coop_enemies_host(void) { return host; }
static struct { int enabled; } firefight;
static struct { short mode,percent,multiplier; } coop_enemies;
""" + _host_rules_source() + function(source, "coop_enemies_host_checkpoint") + r"""
int main(void) {
    long h[7]={0,0,0,0,42,43,44};
    int mode;
    coop_enemies.mode=1;
    assert(coop_enemies_host_checkpoint(h,1) && coop_enemies.mode==1);
    for (mode=0;mode<=2;mode++) {
        coop_enemies.mode=mode; coop_enemies.percent=125; coop_enemies.multiplier=3;
        assert(coop_enemies_host_checkpoint(h,0));
        coop_enemies.mode=2-mode; coop_enemies.percent=25; coop_enemies.multiplier=2;
        assert(coop_enemies_host_checkpoint(h,1));
        assert(coop_enemies.mode==mode && coop_enemies.percent==125 && coop_enemies.multiplier==3);
        assert(h[4]==42 && h[5]==43 && h[6]==44);
    }
    coop_enemies.percent=201;
    assert(!coop_enemies_host_checkpoint(h,0));
    assert(h[1]==2 && h[2]==125 && h[3]==3 && h[4]==42);
    host=0; coop_enemies.mode=0;
    assert(coop_enemies_host_checkpoint(h,1) && !coop_enemies.mode);
    host=1; firefight.enabled=1;
    assert(coop_enemies_host_checkpoint(h,1) && !coop_enemies.mode);
    firefight.enabled=0;
    h[1]=3; assert(!coop_enemies_host_checkpoint(h,1));
    h[1]=1; h[2]=24; assert(!coop_enemies_host_checkpoint(h,1));
    h[2]=200; h[3]=33; assert(!coop_enemies_host_checkpoint(h,1));
    h[3]=32; assert(coop_enemies_host_checkpoint(h,1) && coop_enemies.mode==1);
    return 0;
}
""")


def _check_hangar_return(host, guest, tick, change, rewind, saved, net, *, combat=False):
    """Stock A50. Co-op clocks continue across a rewind. Compare full salted unit IDs."""
    import math

    def check_window(start, end, bsp, expected, cleared=()):
        samples = []
        for now, peer_tick in net.pair_ticks(host, guest):
            if not start <= now < end:
                continue
            row, other = host[now], guest[peer_tick]
            assert row.bsp == other.bsp == bsp, (now, row.bsp, other.bsp, bsp)
            groups = {key: {unit for unit, squad in row.squads.items() if squad == key}
                      for key in expected}
            assert {key: len(units) for key, units in groups.items()} == expected, (now, groups)
            ids = set.union(*groups.values())
            for peer in (row, other):
                assert ids <= peer.actors.keys(), (now, peer_tick, ids - peer.actors.keys())
                positions = {tuple(peer.actors[unit]["position"]) for unit in ids}
                assert len(positions) == len(ids), (now, bsp, ids, positions)
            assert not set(cleared).intersection(row.actors.keys() | other.actors.keys()), (now, cleared)
            for unit in ids:
                a, b = row.actors[unit], other.actors[unit]
                assert a["definition"] == b["definition"] and not (a["dead"] or b["dead"]), (now, unit)
                assert math.dist(a["position"], b["position"]) < 0.5, (now, unit, a, b)
            samples.append(ids)
        assert len(samples) >= 3 and all(ids == samples[0] for ids in samples), (start, end, samples)
        return samples[0]

    keep = (3, 7, 15) if combat else (3, 28, 0)
    erase, late = (3, 29, 0), (3, 27, 0)
    if not saved:
        early = check_window(tick - 105, tick - 75, 2, {keep: 4, erase: 6})
        saved["kept"] = check_window(tick - 30, tick, 2, {keep: 4, erase: 0})
        assert saved["kept"] < early
        saved["cleared"] = early - saved["kept"]
    assert tick < change < rewind
    # Client teardown can lead the host by the two-tick pairing tolerance.
    # Compare a full second before that boundary, then check the first
    # shared post-rewind BSP as well as the settled encounter below.
    new = check_window(rewind - 33, rewind - 3, 3, {late: 4})
    first = next((t, k) for t, k in net.pair_ticks(host, guest)
                 if rewind < min(t, k) <= rewind + 6 and host[t].bsp == guest[k].bsp == 2)
    for peer in (host[first[0]], guest[first[1]]):
        assert new.isdisjoint(peer.actors), (first, new.intersection(peer.actors))
    restored = check_window(rewind + 60, rewind + 120, 2, {keep: 4, erase: 0, late: 0},
                            saved["cleared"] | new)
    assert restored == saved["kept"]
    return dict(hangar=len(restored), erased=len(saved["cleared"]), control=len(new), revert=rewind)


def _check_hangar_combat(traces, timeline, saved, fire, net, actors):
    """Only count the saved troops, never a different squad or a despawn."""
    from dataclasses import replace

    windows = []
    for rows in traces:
        window = {}
        for tick, state in rows.items():
            if tick < fire - 6:
                continue
            assert state.bsp == 2 and saved["cleared"].isdisjoint(state.actors), (tick, state.bsp)
            window[tick] = replace(state, actors={i: a for i, a in state.actors.items() if i in saved["kept"]})
        windows.append(window)
    matched = [(a, b) for a, b in net.pair_ticks(*timeline) if min(a, b) >= fire]
    assert len(matched) >= 10, matched
    spent = set()
    for a, b in matched:
        for slot in (0, 1):
            pair = [timeline[i][tick]["players"][slot] for i, tick in enumerate((a, b))]
            if all(p["alive"] and any(tag == "85e" and ammo < 68 for tag, ammo in p["weapons"]) for p in pair):
                spent.add(slot)
    report = actors.compare(*windows, minimum_snapshots=120, require_damage=True)
    stats = report["stats"]
    origins = {i: u["position"] for i, u in next(iter(windows[0].values())).actors.items()}
    diagnostic = (spent, origins, timeline[0][matched[0][0]]["players"], stats,
                  report["problems"], report["divergences"][:4])
    assert spent and report["verdict"] == "PASS" and stats["deaths"]["common"] and stats["damaged_units"]["common"], diagnostic
    return dict(fire=fire, shots_by=sorted(spent), stats=stats)


def test_hangar_combat_requires_recovered_death_and_spent_ammo():
    """Neither an unrelated casualty nor a local-only hit qualifies the recovery."""
    import forerunner_actor_check as actors
    import net_compare as net

    def run(fault):
        traces, players = [], []
        for guest in (False, True):
            trace, samples = {}, {}
            for tick in range(294, 721, 3):
                units = {}
                for handle in ("a0000001", "b0000002"):
                    killed = tick >= 360 and (handle == "b0000002" or
                                              (fault != "unrelated" and not (guest and fault == "lag")))
                    units[handle] = dict(position=(min(tick, 360) / 10, 0., 0.), definition="grunt",
                                         tracked=not killed, dead=killed, parent=None, seat=-1,
                                         body=0. if killed else 1., shield=0.)
                trace[tick] = actors.Snapshot(tick, units, bsp=2)
                if tick % 30 == 0:
                    ammo = 68 if tick < 360 or (guest and fault == "ammo") else 67
                    samples[tick] = {"players": {slot: dict(weapons=[("85e", ammo)], alive=True)
                                                 for slot in (0, 1)}}
            traces.append(trace)
            players.append(samples)
        return _check_hangar_combat(traces, players, dict(kept={"a0000001"}, cleared=set()), 300, net, actors)

    assert run(None)["stats"]["deaths"]["common"] == 1
    for fault in ("unrelated", "lag", "ammo"):
        with pytest.raises(AssertionError):
            run(fault)


def _check_hangar_active(host, guest, wake, saved, net):
    """After Continue and the second rewind, verify live movement of the original units on both peers."""
    pairs = [(a, b) for a, b in net.pair_ticks(host, guest) if min(a, b) >= wake]
    assert len(pairs) >= 40 and pairs[-1][0] - pairs[0][0] >= 120, (wake, pairs)
    origins = {}
    moved = set()
    peak = 0
    for a, b in pairs:
        left, right = host[a], guest[b]
        assert left.bsp == right.bsp == 2
        assert saved["cleared"].isdisjoint(left.actors.keys() | right.actors.keys())
        for unit in saved["kept"]:
            x, y = left.actors[unit], right.actors[unit]
            assert x["definition"] == y["definition"] and not (x["dead"] or y["dead"])
            start = origins.setdefault(unit, (x["position"], y["position"]))
            distance = net.distance(x["position"], y["position"])
            peak = max(peak, distance)
            assert distance < .5, (a, b, unit, distance)
            if min(net.distance(pos[:2], state["position"][:2]) for pos, state in zip(start, (x, y))) > .5:
                moved.add(unit)
    assert moved, (wake, pairs[-1], origins, {unit: host[pairs[-1][0]].actors[unit]["position"] for unit in origins})
    return dict(wake=wake, last=pairs[-1], samples=len(pairs), moved=len(moved), max_error=peak)


def _ce_continue_map(directory, name):
    """Only stage a named CE campaign and its banks, never the whole map library."""
    import re
    import struct
    if not re.fullmatch(r"[A-Za-z0-9_-]{1,31}", name) or name.lower() in ("bitmaps", "sounds", "loc", "ui"):
        raise ValueError("Expected a campaign cache stem")
    cache = directory / (name + ".map")
    with cache.open("rb") as source:
        h = source.read(2048)
    if (len(h) != 2048 or h[:4] != b"daeh" or h[-4:] != b"toof" or
            struct.unpack_from("<I", h, 4)[0] != 609 or struct.unpack_from("<H", h, 96)[0] != 0):
        raise ValueError("Expected a CE609 campaign")
    return cache


def _check_ce_continue(log, name, continuing):
    import re
    wire = name + "@ce"
    active = re.findall(r"co-op: host profile saves enabled for ([^\r\n]+)", log)
    assert active and all(value.strip().casefold() == wire.casefold() for value in active), active
    assert ("co-op: continued host checkpoint at tick " in log) == continuing
    assert "co-op: checkpoint unavailable" not in log


def test_ce_continue_selection(tmp_path):
    h = bytearray(2048)
    h[:8], h[-4:] = b"daeh\x61\x02\x00\x00", b"toof"
    cache = tmp_path / "example.map"
    cache.write_bytes(h)
    assert _ce_continue_map(tmp_path, "example") == cache
    h[96] = 1
    cache.write_bytes(h)
    for invalid in ("example", "../example", "loc", "example:coop"):
        with pytest.raises(ValueError):
            _ce_continue_map(tmp_path, invalid)
    active = "co-op: host profile saves enabled for Example@ce\n"
    resume = "co-op: continued host checkpoint at tick 180\n"
    _check_ce_continue(active, "example", False)
    _check_ce_continue(resume + active, "example", True)
    for invalid in (active, resume, resume + active + "co-op: checkpoint unavailable",
                    resume + active.replace("Example", "Example2")):
        with pytest.raises(AssertionError):
            _check_ce_continue(invalid, "example", True)


def run_host_continue(work, executable, data_root, net, *, ce_map=None, ce_simulation=False, scaled=False, multiple=False, ending=False,
                      guest_credit=False, ending_level="b40", dropship=False, hangar=False, late_hangar=False, live_hangar=False, combat_hangar=False, airborne=False):
    """Private Win64 listen-host save/restart or stock mission ending inside net_compare.qa_batch."""
    from contextlib import ExitStack
    from forerunner_playtest import complete_native_frame
    import hashlib
    import re
    import shutil
    import time
    from types import SimpleNamespace

    fixture = ROOT / "playtest-data" / "saves"

    root = Path(work).resolve() / "host-continue"
    assert fixture.resolve() not in root.parents
    root.mkdir()
    host = net.prepare_copy(root, "host", executable, data_root)
    guest = net.prepare_copy(root, "guest", executable, data_root)
    if not fixture.exists():
        # Adapted from Leftover Production's Guilty Spark campaignTestPlayer,
        # scripts/test-workspace-lifecycle-native.mjs, 0b35cf533a3f762d49cb85c77282b9d75e16d0bf.
        # Let native Settings create a real player in a disposable save root.
        fixture = root / "player"
        fixture.mkdir()
        options = SimpleNamespace(start=8, skip=0, seconds=30, events=False, window=not ce_simulation, display=None)
        env = net.copy_environment(host, "127.0.0.1", "127.0.0.1", "", 0, options, ())
        for key in list(env):
            if key.startswith("HALO_NETWORK_TEST"):
                del env[key]
        env.update(HALO_SAVE_ROOT=str(fixture), HALO_LOG_ROOT=str(fixture),
                   HALO_MENU_OPEN="chupathingy/main_menu", HALO_TEST_INPUT="menu:wait",
                   HALO_EXIT_AFTER="12", HALO_RENDERER="d3d11", HALO_WINDOW_SIZE="640x480",
                   HALO_DISPLAY_MODE="windowed", HALO_MAX_FPS="30", HALO_VR="0", HALO_NO_AUDIO="1")
        if ce_simulation:
            assert env["HALO_NULL_RENDERER"] == "1"
            env.pop("HALO_RENDERER", None)
        with (fixture / "profile.log").open("wb") as output:
            net.run_owned(host["command"], cwd=host["folder"], env=env, timeout=32, check=True,
                          operation="gameplay", stdout=output, stderr=subprocess.STDOUT)
        players = list((fixture / "u/UDATA").glob("*/blam.sav"))
        assert len(players) == 1, list(fixture.rglob("*"))[:20]
        player = players[0].parent
        assert re.fullmatch(r"[a-fA-F0-9]{12}", player.name)
        with (fixture / "z/lastprof.txt").open("xb") as pointer:
            pointer.write(("u:\\UDATA\\" + player.name + "\\").encode("ascii").ljust(256, b"\0"))
        # Protect an occupied solo slot even when Settings created no campaign image.
        if not (player / "savegame.bin").exists():
            (player / "savegame.bin").write_bytes(b"isolated solo save sentinel")
    last = fixture / "z" / "lastprof.txt"
    profile = re.fullmatch(rb"(?i)u:\\UDATA\\([a-z0-9]{12})\\?", last.read_bytes().split(b"\0", 1)[0])
    assert profile, f"Expected the isolated test profile in {last}"
    relative = Path("u", "UDATA", profile[1].decode("ascii"))
    # Neither launch receives a link to any profile, previous host image, credentials or cache.
    assert not guest_credit or ending
    for machine in (host, guest) if guest_credit else (host,):
        for file in (Path("z/lastprof.txt"), relative / "SaveMeta.xbx", relative / "blam.sav", relative / "savegame.bin"):
            target = machine["saves"] / file
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(fixture / file, target)
    solo = host["saves"] / relative / "savegame.bin"
    checkpoint = solo.with_name("coop-ce.bin" if ce_map else "coop-host.bin")
    if ce_map:
        assert not (ending or scaled or hangar or dropship or airborne)
        from forerunner_build import file_checksum
        cache_hash = file_checksum(_ce_continue_map(data_root / "maps_ce", ce_map))
        for machine in (host, guest):
            assert file_checksum(_ce_continue_map(machine["data"] / "maps_ce", ce_map)) == cache_hash
    if multiple:
        # Distinct save folders with identical player data. The remembered
        # directory, never display-name matching or list order, owns Continue.
        other_profile = solo.parent.with_name("000000000001")
        other_profile.mkdir()
        for name in ("SaveMeta.xbx", "blam.sav", "savegame.bin"):
            shutil.copyfile(solo.parent / name, other_profile / name)
        untouched = {f.name: hashlib.sha256(f.read_bytes()).digest() for f in other_profile.iterdir()}
    solo_hash = hashlib.sha256(solo.read_bytes()).hexdigest()
    frames = root / "guest-frames"
    frames.mkdir()
    startup_frames = set()

    def text(path):
        return path.read_text(encoding="utf-8", errors="replace") if path.is_file() else ""

    mission = fr"levels\{ending_level}\{ending_level}" if ending else r"levels\b30\b30"
    if ce_map:
        mission = ce_map + "@ce"
    finale = ending and ending_level == "d40"
    if ending_level != "b40":
        assert guest_credit and ending
    hangar_saved = {}
    seats = {}
    late = net.prepare_copy(root, "late", executable, data_root) if late_hangar else None
    if hangar:
        mission = r"levels\a50\a50"
    profile_file = solo.with_name("blam.sav")
    if ending:
        assert not scaled and not multiple
        assert profile_file.stat().st_size == 512 and not any(profile_file.read_bytes()[28:38])

    if guest_credit:
        guest_file = guest["saves"] / relative / "blam.sav"
        assert not guest_file.samefile(profile_file)
        assert guest_file.read_bytes() == profile_file.read_bytes()

    initial = set()

    # The hallway squad is behind solid structure from both test flags.
    # Use A50's actual first-floor defenders for the shooting case.
    encounter = "hangar_cov_first_floor" if combat_hangar else "hangar_lefthall_cov"
    squad = "grunts_y" if combat_hangar else "grunts_a"
    flags = ("hangar_teleport_flag", "player1_extract_base")
    if combat_hangar and late_hangar:
        flags = flags[::-1]

    def launch(continuing):
        phase = "continue" if continuing else "save"
        # Use the checkpoint's simulation clock. Allow the section revert,
        # restored ammo check and live encounter order before the first shot.
        combat = combat_hangar and continuing
        fire_tick = saved["tick"] + 15 * net.TICKS_PER_SECOND if combat else None
        host_ip, guest_ip = "127.0.0.215", "127.0.0.216"
        late_ip = "127.0.0.217"
        late_log = None
        peers = guest_ip + "," + late_ip if continuing and late else guest_ip
        logs, debug, processes = [], [], []
        with ExitStack() as cleanup:
            for copy, address, peer, action in ((host, host_ip, peers, f"host:{mission}:coop"),
                                                (guest, guest_ip, host_ip, "join")):
                render = not ce_simulation and (ending or continuing) and copy is guest
                options = SimpleNamespace(start=8, skip=0, seconds=90, events=False, window=render, display=None)
                folder = copy["folder"] / phase
                folder.mkdir()
                logs.append(folder / "out.txt")
                debug.append(folder / "debug.txt")
                env = net.copy_environment(copy, address, peer, action, 0, options, ())
                env.pop("HALO_TEST_INPUT", None)
                env.update(HALO_LOG_ROOT=str(folder), HALO_NO_AUDIO="1", HALO_VR="0",
                           HALO_NET_ONLINE="0", HALO_NET_COOP_PUBLIC="0", HALO_NETWORK_TEST_PUBLIC="0")
                if ending:
                    env["HALO_TEST_INPUT_FILE"] = str(folder / "input")
                    env["HALO_EXIT_AFTER"] = "475" if finale else "260" if ending_level == "b30" else "240"
                if scaled:
                    env["HALO_NETWORK_TEST_ACTORS"] = "0.1" if dropship or hangar else "1"
                if airborne or (ending and ending_level in ("a50", "b30", "d20")):
                    env["HALO_NETWORK_TEST_ACTORS"] = "0.2"
                if combat and (not late_hangar or copy is guest):
                    env.update(HALO_NETWORK_TEST_AIM_AI="1", HALO_NETWORK_TEST_AIM_AI_TICK=str(fire_tick))
                if dropship and continuing:
                    env["HALO_NETWORK_TEST_ITEMS"] = "1"
                if copy is host:
                    if ce_map:
                        # Restart at the Normal default. Only the saved profile can restore Heroic.
                        env["HALO_NETWORK_TEST_COOP_HEROIC"] = "0" if continuing else "1"
                    if dropship:
                        # Two players at 200% allow one replacement. AI stays at static 2x.
                        env.update(HALO_NET_COOP_VEHICLES="per_player", HALO_NET_COOP_ENEMIES="200")
                    if scaled:
                        env.update(HALO_NET_COOP_ENEMIES_MODE="multiplier",
                                   HALO_NET_COOP_ENEMIES_MULTIPLIER="2" if dropship or hangar else "3")
                    env.update(HALO_NETWORK_TEST_PROFILE="1", HALO_NETWORK_TEST_CUE_PLAYERS="2")
                    if airborne:
                        if continuing:
                            env["HALO_NETWORK_TEST_COOP_CONTINUE"] = "1"
                        else:
                            env["HALO_NETWORK_TEST_CUES"] = "20 (game_save_totally_unsafe)"
                    elif hangar:
                        # Freeze through population and rollback checks, then exercise the restored squad separately.
                        if continuing:
                            env["HALO_NETWORK_TEST_COOP_CONTINUE"] = "1"
                            env["HALO_NET_COOP_ENEMIES_MODE"] = "none"
                        setup = "" if continuing else (
                            "42 (ai false)|43 (switch_bsp 2)|"
                            f"44 (object_teleport (unit (list_get (players) 0)) {flags[0]})|"
                            f"44 (object_teleport (unit (list_get (players) 1)) {flags[1]})|"
                            f"45 (ai_place {encounter}/{squad})|45 (ai_place hangar_righthall_cov/grunts_a)|"
                            "48 (ai_erase hangar_righthall_cov)|50 (game_save_totally_unsafe)|")
                        t = 5 if continuing else 53
                        env["HALO_NETWORK_TEST_CUES"] = setup + (
                            f"{t-1} (ai false)|{t} (switch_bsp 3)|"
                            f"{t+1} (object_teleport (unit (list_get (players) 0)) prison_player0_teleport)|"
                            f"{t+1} (object_teleport (unit (list_get (players) 1)) prison_player1_teleport)|"
                            f"{t+2} (ai_place control_prison_hall_cov/jackals_s)|{t+5} (game_revert)")
                        if live_hangar and continuing:
                            # This stock squad waits for an encounter order. Drive the
                            # native encounter, never the individual unit transforms.
                            env["HALO_NETWORK_TEST_CUES"] += (
                                f"|{t+10} (ai true)|{t+10} (ai_force_active {encounter} true)"
                                f"|{t+10} (ai_magically_see_players {encounter})"
                                f"|{t+10} (ai_attack {encounter})")
                    elif ending and ending_level == "d20":
                        # Stage the last hangar. The native script creates,
                        # flies and unloads both ships and boards the second pilot.
                        env["HALO_NETWORK_TEST_CUES"] = (
                            "5 (if (not (volume_test_objects enc7_2 (players))) (object_cannot_take_damage (players)))|"
                            "7 (if (not (volume_test_objects enc7_2 (players))) (switch_bsp 3))|"
                            "8 (wake enc7_2)|9 (object_teleport (unit (list_get (players) 0)) waypoint4)|"
                            "9.5 (object_teleport (unit (list_get (players) 1)) waypoint4)|"
                            '50 (vehicle_load_magic ending_banshee1 "" (unit (list_get (players) 0)))')
                    elif ending and ending_level == "c20":
                        # Approach the finale volume for the stock, unskippable
                        # Index extraction. Separate their approaches at the walkway.
                        env["HALO_NETWORK_TEST_CUES"] = (
                            "1 (if (not (volume_test_objects finale (players))) (object_cannot_take_damage (players)))|"
                            "5 (if (not (volume_test_objects finale (players))) (switch_bsp 3))|"
                            "6 (wake enc7_10)|7 (object_teleport (unit (list_get (players) 0)) chief_index_walk_base)|"
                            "11 (object_teleport (unit (list_get (players) 1)) chief_index_walk_base)")
                    elif ending and ending_level == "c40":
                        env["HALO_NETWORK_TEST_CUES"] = (
                            "1 (if (not (volume_test_objects pulse_3_trigger (players))) (object_cannot_take_damage (players)))|"
                            "2 (object_set_facing (unit (list_get (players) 0)) chief_walk_cheat)|"
                            "3 (object_set_facing (unit (list_get (players) 1)) player1_start)|"
                            "6 (if (not (volume_test_objects pulse_3_trigger (players))) (switch_bsp 5))|"
                            "7 (wake end)|8 (object_teleport (unit (list_get (players) 1)) player1_extract_base)|"
                            "9 (object_teleport (unit (list_get (players) 0)) chief_extraction_base)")
                    elif ending and ending_level == "b30":
                        # Stock map control and objective script place the
                        # extraction Pelican. Only stage the walk and boarding.
                        env["HALO_NETWORK_TEST_CUES"] = (
                            "43 (wake obj_shafta_goal)|"
                            "44 (device_group_set_immediate map_position 1)|"
                            "58 (if global_shafta_switched (object_cannot_take_damage (players)))|"
                            # The skipped return corridor contains bsp1,0.
                            "59 (if global_shafta_switched (switch_bsp 0))|"
                            "59 (object_teleport (unit (list_get (players) 0)) shafta_entrance_flag)|"
                            "59 (object_teleport (unit (list_get (players) 1)) shafta_inv_cship_flag)|"
                            # Allow the entrance trigger, counterattack and
                            # 818 ticks of extraction_pelican_1 before boarding.
                            '111 (vehicle_load_magic extraction_pelican "p-riderlf" (unit (list_get (players) 0)))|'
                            '115 (vehicle_load_magic extraction_pelican "p-riderrf" (unit (list_get (players) 1)))')
                    elif ending and ending_level == "a50":
                        # Begin at the return to the hangar. Exercise the stock
                        # switch wait and cinematic, never issue a level change.
                        # Bind cues to A50 names because B30 restarts the clock.
                        env["HALO_NETWORK_TEST_CUES"] = (
                            "42 (if (not (volume_test_objects gravity_trigger (players))) (switch_bsp 2))|"
                            "43 (object_teleport (unit (list_get (players) 0)) hangar_teleport_flag)|"
                            "43 (object_teleport (unit (list_get (players) 1)) player1_extract_base)|"
                            "44 (wake game_win_script)|"
                            "52 (device_set_position hangar_door_b 1)")
                    elif finale:
                        # Stage the Maw's escape with time left. Let the stock script
                        # test grand_finale and run its own cinematic and completion.
                        env["HALO_NETWORK_TEST_CUES"] = (
                            # Cues re-arm on any clock reset. Bind each expression
                            # to a D40 name so it cannot affect a later map.
                            "22 (if (not (volume_test_objects grand_finale (players))) (switch_bsp 7))|"
                            "24 (if (not (volume_test_objects grand_finale (players))) (hud_set_timer_time 3 0))|"
                            "25 (wake test_for_endgame)|"
                            "26 (object_teleport (unit (list_get (players) 1)) enc7_7_R8)|"
                            "28 (object_teleport (unit (list_get (players) 0)) flood1_hangar_base_r)")
                    elif ending:
                        # Cues count from both players having units, after the insertion.
                        env["HALO_NETWORK_TEST_CUES"] = (
                            "9 (switch_bsp 2)|11 (object_teleport (unit (list_get (players) 0)) player0_extraction_safe)|"
                            "11.5 (object_teleport (unit (list_get (players) 1)) player1_extraction_safe)|"
                            "13 (device_set_power control_door_d 1)|14 (device_set_position control_door_d 1)")
                    elif continuing:
                        env["HALO_NETWORK_TEST_COOP_CONTINUE"] = "1"
                        if dropship:
                            # No explicit revert here. The private host must recognize the
                            # restored roster, rewind on a wipe and still own the saved pad.
                            env["HALO_NETWORK_TEST_CUES"] = (
                                '5 (unit_kill (unit (list_get (players) 1)))|5 (unit_kill (unit (list_get (players) 0)))|'
                                '14 (vehicle_load_magic beach_ghost_3 "" (players))|'
                                '16 (object_teleport beach_ghost_3 temp_pelican_flag)')
                    elif dropship:
                        env["HALO_NETWORK_TEST_CUES"] = (
                            '38 (object_create_anew beach_ghost_3)|39 (object_create_anew lid_cship)|40 (vehicle_load_magic lid_cship "cd-passenger" '
                            '(ai_actors beach_lz))|43 (object_teleport lid_cship beach_lz_banshee_flag)|'
                            '44 (unit_open lid_cship)|46 (vehicle_unload lid_cship "cd-passenger")|'
                            '49 (game_save_totally_unsafe)|54 (game_revert)|59 (game_revert)')
                    else:
                        # The stock intro may be holding its skippable checkpoint. Respect
                        # that lock and require a later actual write after the two-player cue.
                        delay = 52 if scaled else 5
                        env["HALO_NETWORK_TEST_CUES"] = (f"{delay} (game_save_no_timeout)|"
                                                         f"{delay + 25} (game_save_totally_unsafe)")
                elif guest_credit:
                    env["HALO_NETWORK_TEST_PROFILE"] = "1"
                else:
                    env["HALO_NETWORK_TEST_NAME"] = "Guest"
                if render:
                    env.pop("SDL_VIDEO_DRIVER", None)
                    env.update(HALO_RENDERER="vulkan", HALO_DISPLAY_MODE="windowed", HALO_FULLSCREEN="0",
                               HALO_WINDOW_SIZE="640x480", HALO_MAX_FPS="30", HALO_NO_VSYNC="1",
                               HALO_SCREENSHOT_DIR=str(frames), HALO_SCREENSHOT_EVERY="90", HALO_SCREENSHOT_LIMIT="155" if finale else "90" if ending and ending_level == "b30" else "65" if ending else "20")
                output = cleanup.enter_context(logs[-1].open("w", encoding="utf-8"))
                process = net.start(copy["command"], cwd=copy["folder"], env=env, stdout=output,
                                    stderr=subprocess.STDOUT, stdin=subprocess.DEVNULL)
                cleanup.callback(net.stop, process)
                processes.append(process)
                if copy is host:
                    # Give the returning host time to register first. At save
                    # the guest can enter while the host profile is loading.
                    time.sleep((4 if continuing else 0) if live_hangar or airborne else 1)

            if ending:
                result = _campaign_handoff(net, logs, debug, processes, profile_file, frames, startup_frames, ending_level)
                if guest_credit:
                    assert "network test: guest profile selected" in text(logs[1])
                return result
            marker = r"co-op: " + ("continued" if continuing else "saved") + r" host checkpoint at tick (\d+)"
            baseline = None
            deadline = time.monotonic() + 120
            ticks = []
            while time.monotonic() < deadline and all(p.poll() is None for p in processes):
                time.sleep(.5)
                ticks = [net.latest_tick(log) for log in logs]
                if None in ticks:
                    continue
                if baseline is None:
                    host_log = text(debug[0])
                    refusal = re.search(r"(?:co-op: session checkpoints only|network test: host (?:profile unavailable|has no readable))[^\n]*", host_log)
                    assert not refusal, refusal[0]
                    writes = re.findall(marker, host_log)
                    if not writes or not checkpoint.is_file() or not checkpoint.stat().st_size:
                        continue
                    if not continuing:
                        command = "game_save_totally_unsafe" if dropship or hangar or airborne else "game_save_no_timeout"
                        cue = re.search(rf"network test: cue at tick (\d+):\s+\({command}\)", text(logs[0]))
                        if not cue or int(writes[-1]) < int(cue[1]):
                            continue
                    else:
                        # Periodic screenshots also run in the lobby and loading screens.
                        # Only consider frames submitted after both peers reached gameplay.
                        startup_frames.update(frames.glob("*.bmp"))
                    if dropship or hangar:
                        # Continue itself logs a zero-tick clock adjustment. It is not a wipe.
                        rewinds = re.findall(r"co-op: reverted ([1-9]\d*) ticks, clock kept at (\d+)", host_log)
                        expected = 1 if continuing or hangar else 2
                        if len(rewinds) < expected:
                            continue
                        assert len(rewinds) == expected, rewinds
                        assert all(int(now) - int(delta) == int(writes[-1]) for delta, now in rewinds)
                    baseline = int(rewinds[-1][1]) if dropship or hangar else max(ticks)
                # Leave time for boarding, clearing the pad and replicated replacement samples.
                seconds = 30 if airborne and continuing else 16 if dropship and continuing else 10 if scaled else 5
                until = fire_tick + 15 * net.TICKS_PER_SECOND if combat else baseline + seconds * net.TICKS_PER_SECOND
                if min(ticks) >= until:
                    break
            else:
                # Dense actor traces push the checkpoint events well outside the tail.
                events = [line[:220] for path in (logs[0], debug[0]) for line in text(path).splitlines()
                          if any(term in line for term in ("network test: cue", "co-op: reverted",
                                 "host checkpoint", "co-op: session checkpoints only"))]
                details = "\n".join(f"{path}\n{text(path)[-300:]}" for path in logs + debug)
                raise AssertionError(f"Co-op {phase} did not reach paired gameplay with {marker}\n"
                                     f"checkpoint={checkpoint.is_file()} baseline={baseline} ticks={ticks}\n"
                                     + "\n".join(events[-18:]) + "\n" + details)

            if continuing and late:
                # Admit a new machine only after the section rewind has settled.
                cutoff = min(ticks)
                late_log = late["folder"] / "out.txt"
                opts = SimpleNamespace(start=8, skip=0, seconds=90, events=False, window=False, display=None)
                env = net.copy_environment(late, late_ip, host_ip, "direct:" + host_ip + ":5150", 7, opts, ())
                env.pop("HALO_TEST_INPUT", None)
                env.update(HALO_LOG_ROOT=str(late["folder"]), HALO_NO_AUDIO="1", HALO_VR="0",
                           HALO_NET_ONLINE="0", HALO_NET_COOP_PUBLIC="0", HALO_NETWORK_TEST_PUBLIC="0",
                           HALO_NETWORK_TEST_ACTORS="0.1", HALO_NETWORK_TEST_NAME="Late")
                output = cleanup.enter_context(late_log.open("w", encoding="utf-8"))
                proc = net.start(late["command"], cwd=late["folder"], env=env, stdout=output,
                                 stderr=subprocess.STDOUT, stdin=subprocess.DEVNULL)
                cleanup.callback(net.stop, proc)
                first = None
                while time.monotonic() < deadline and all(p.poll() is None for p in [*processes, proc]):
                    time.sleep(.5)
                    now = net.latest_tick(late_log)
                    if now is None or now <= cutoff:
                        continue
                    first = first or now
                    if now >= first + 7 * net.TICKS_PER_SECOND:
                        break
                else:
                    raise AssertionError(f"A50 late guest after {cutoff}: {text(late_log)[-1200:]}")

        writes = re.findall(marker, text(debug[0]))
        assert writes and not re.search(marker, text(debug[1])), (phase, writes)
        assert checkpoint.stat().st_size > 0 and not list(guest["saves"].rglob(checkpoint.name))
        if ce_map:
            _check_ce_continue(text(debug[0]), ce_map, continuing)
            if continuing:
                selected = re.findall(r"network test: host Continue on (.+?) difficulty (\d+)", text(logs[0]))
                assert selected and all(d == "2" for _, d in selected), selected
            assert not any(list(machine["saves"].rglob("coop-host.bin")) for machine in (host, guest))
        assert hashlib.sha256(solo.read_bytes()).hexdigest() == solo_hash, f"Solo save changed during {phase}"
        if multiple:
            catalog = (host["saves"] / "z/saved/hdmu.map").read_bytes()
            rows = [catalog[i:i+256].split(b"\0", 1)[0].lower().rstrip(b"\\")
                    for i in range(0, len(catalog), 0x206)]
            for directory in (other_profile, solo.parent):
                assert b"u:\\udata\\" + directory.name.lower().encode() + b"\\blam.sav" in rows, rows[:5]
            assert {f.name: hashlib.sha256(f.read_bytes()).digest() for f in other_profile.iterdir()} == untouched
        samples, timeline = [], []
        for log in logs:
            ticks, _, errors = net.parse_log(log)
            timeline.append(ticks)
            assert not errors, errors[:2]
            samples.append({tick: row for tick, row in ticks.items()
                            if tick > baseline and (not late_log or tick <= cutoff)})
        divergences, figures = net.compare_pair(*samples, net.TOLERANCES, 0)
        assert not divergences, (phase, divergences[:3])
        # Lobby admission order can assign either player index to the host.
        # Require distinct stable ownership throughout each process pair.
        roles = [{row.get("local") for row in peer.values()} for peer in samples]
        assert all(len(ids) == 1 for ids in roles) and set.union(*roles) == {0, 1}, (phase, roles)
        paired = [(h, g) for h, g in net.pair_ticks(*samples)
                  if all(s["playing"] and set(s["players"]) == {0, 1} and
                      all(p["alive"] for p in s["players"].values()) for s in (samples[0][h], samples[1][g]))]
        assert len(paired) >= 3, (phase, baseline, paired, figures,
                                  [[(tick, row.get("local"), sorted(row["players"])) for tick, row in peer.items()]
                                   for peer in samples])
        result = {"tick": int(writes[-1]), "paired": len(paired), "last": paired[-1],
                  "position_max": figures["position_max"], "bytes": checkpoint.stat().st_size}
        if airborne:
            result["host_slot"] = next(iter(roles[0]))
            observed = [_campaign_seats(text(log)) for log in logs]
            flight = [(h, g) for h, g in paired if result["tick"] + 60 <= h < result["tick"] + 360]
            assert len(flight) >= 3, (phase, paired, result)
            if not continuing:
                for slot in (0, 1):
                    seats[slot == result["host_slot"]] = observed[0][flight[0][0], slot]
                assert len({v for v, _ in seats.values()}) == 2
            for h, g in flight:
                for slot in (0, 1):
                    expected = seats[slot == result["host_slot"]]
                    assert observed[0].get((h, slot)) == observed[1].get((g, slot)) == expected, (
                        phase, h, g, slot, expected, observed[0].get((h, slot)), observed[1].get((g, slot)))
            result["flight"] = (len(flight), seats)
            if continuing:
                foot = [(h, g) for h, g in paired if h >= result["tick"] + 600 and
                        all(not samples[i][now]["players"][slot]["riding"]
                            for i, now in enumerate((h, g)) for slot in (0, 1))]
                assert len(foot) >= 3, (phase, foot, result)
                result["on_foot"] = foot[0]
        if scaled:
            import forerunner_actor_check as actors
            # Leave headroom beyond the requested actor window before stopping.
            through = baseline + 9 * net.TICKS_PER_SECOND + 3 if live_hangar else None
            if combat:
                through = min(net.latest_tick(log) for log in [*logs, late_log]) - 15 if late_log else fire_tick + 14 * net.TICKS_PER_SECOND
            traces = [actors.parse_log(log, role, controls=(dropship or hangar) and role == "host",
                                       through_tick=through)
                      for log, role in zip(logs, ("host", "client"))]
            if hangar:
                # The stock A50 issue is 64 reserve plus four loaded, above pickup capacity.
                # A low host count must not pass merely because the guest matches it.
                ammo_pairs = [(h, g) for h, g in paired if not combat or max(h, g) < fire_tick]
                assert len(ammo_pairs) >= 3, (phase, ammo_pairs)
                for h, g in ammo_pairs[-3:]:
                    for sample in (samples[0][h], samples[1][g]):
                        for player in sample["players"].values():
                            assert ("85e", 68) in player["weapons"], (phase, h, g, player)
                change = re.search(r"network test: cue at tick (\d+):\s+\(switch_bsp 3\)", text(logs[0]))
                assert change, phase
                result["sniper_rounds"] = 68
                result["host_slot"] = next(iter(roles[0]))
                result["hangar"] = _check_hangar_return(*traces, result["tick"], int(change[1]),
                                                        baseline, hangar_saved, net, combat=combat_hangar)
                if late_log:
                    assert not list(late["saves"].rglob("coop-host.bin"))
                    late_rows, _, errors = net.parse_log(late_log)
                    assert not errors, errors[:2]
                    third = actors.parse_log(late_log, "client", through_tick=through)
                    # A corpse can be collected before a new client arrives.
                    # Its saved handle must never be living again on any peer.
                    casualties = set()
                    if combat:
                        for tick, row in traces[0].items():
                            if fire_tick <= tick <= cutoff:
                                casualties.update(i for i in hangar_saved["kept"] if i in row.actors and row.actors[i]["dead"])
                        assert casualties, (fire_tick, cutoff)
                    joined = [*timeline, late_rows]
                    snapshots = [*traces, third]
                    pairs = [dict(net.pair_ticks(timeline[0], peer)) for peer in joined[1:]]
                    matched = sorted(set(pairs[0]) & set(pairs[1]))
                    assert len(matched) >= 4 and matched[-4] > cutoff, matched
                    for h in matched[-4:]:
                        ticks = [h, pairs[0][h], pairs[1][h]]
                        rows = [peer[tick] for peer, tick in zip(joined, ticks)]
                        assert {row["local"] for row in rows} == {0, 1, 2}, ticks
                        for row in rows:
                            assert row["playing"] and set(row["players"]) == {0, 1, 2}, (ticks, row)
                            for slot, player in row["players"].items():
                                assert player["alive"], (ticks, player)
                                assert sorted(player["weapons"]) == sorted(rows[0]["players"][slot]["weapons"]), (ticks, rows)
                                if not combat or slot == rows[2]["local"]:
                                    assert ("85e", 68) in player["weapons"], (ticks, player)
                    for peer in snapshots[1:]:
                        together = [(a, b) for a, b in net.pair_ticks(traces[0], peer) if a >= matched[-4]]
                        assert len(together) >= 15, len(together)
                        for a, b in together:
                            host_row, other = traces[0][a], peer[b]
                            assert host_row.bsp == other.bsp == 2, (a, b, other.bsp)
                            for row in (host_row, other):
                                assert hangar_saved["kept"] - casualties <= row.actors.keys(), (a, b, row.actors.keys())
                                assert hangar_saved["cleared"].isdisjoint(row.actors), (a, b)
                                for unit in casualties.intersection(row.actors):
                                    assert row.actors[unit]["dead"], (a, b, unit, row.actors[unit])
                            for unit in hangar_saved["kept"] - casualties:
                                x, y = host_row.actors[unit], other.actors[unit]
                                assert x["definition"] == y["definition"] and not (x["dead"] or y["dead"])
                                assert net.distance(x["position"], y["position"]) < .5, (a, b, unit)
                    result["late"] = dict(after=cutoff, first=first, last=matched[-1], checks=len(together),
                                          casualties=len(casualties))
                if live_hangar and continuing:
                    wake = re.search(r"network test: cue at tick (\d+):\s+\(ai true\)", text(logs[0]))
                    assert wake and int(wake[1]) >= baseline + 120, (baseline, wake)
                    for command in ("ai_force_active", "ai_magically_see_players", "ai_attack"):
                        assert re.search(rf"cue at tick {wake[1]}:\s+\({command} {encounter}", text(logs[0]))
                    if combat:
                        assert abs(int(wake[1]) - fire_tick) <= 2, (wake[1], fire_tick)
                        combat_window = [{k: v for k, v in rows.items() if k <= fire_tick + 14 * net.TICKS_PER_SECOND}
                                         for rows in traces]
                        result["combat"] = _check_hangar_combat(combat_window, samples, hangar_saved, fire_tick, net, actors)
                        if late_log:
                            assert result["combat"]["shots_by"] == [next(iter(roles[1]))], result
                    else:
                        result["active"] = _check_hangar_active(*traces, int(wake[1]), hangar_saved, net)
                    result["start_moves"] = re.findall(r"Continue restored start from slot (\d+) to (\d+) in BSP (\d+)",
                                                       text(debug[0]))
                return result
            if dropship:
                if not continuing:
                    before = max(k for k in traces[0] if k <= result["tick"])
                    initial.update(traces[0][before].actors)
                clocks = [int(now) for _, now in rewinds]
                result["drop"] = _check_spirit_drop(checkpoint, *traces, result["tick"], clocks, initial,
                                                    (logs, timeline) if continuing else None)
            windows = [{k: v for k, v in rows.items() if baseline < k <= paired[-1][0] + 2} for rows in traces]
            result["actors"] = actors.compare(*windows, require_damage=True)
        return result

    saved = launch(False)
    if ending:
        assert hashlib.sha256(solo.read_bytes()).hexdigest() == solo_hash
        assert list(profile_file.read_bytes()[28:38]) == saved["completion"]
        if guest_credit:
            saved["guest_completion"] = list(guest_file.read_bytes()[28:38])
            assert saved["guest_completion"] == saved["completion"], saved
            assert hashlib.sha256(guest_file.with_name("savegame.bin").read_bytes()).hexdigest() == solo_hash
        frame = next(p for p in sorted(set(frames.glob("*.bmp")) - startup_frames, reverse=True)
                     if complete_native_frame(p))
        return {"ending": saved, "guest_frame": str(frame), "work": str(root)}
    resumed = launch(True)
    if ce_map:
        resumed["ce_map_sha256"] = cache_hash
    assert resumed["tick"] == saved["tick"], (saved, resumed)
    if airborne:
        assert saved["host_slot"] != resumed["host_slot"], ("lobby order unchanged", saved, resumed)
    if live_hangar and saved["host_slot"] != resumed["host_slot"]:
        assert sorted(resumed["start_moves"]) == [("0", "1", "2"), ("1", "0", "2")], resumed
    if scaled and not hangar:
        for phase in (saved, resumed):
            comparison = phase["actors"]
            assert comparison["verdict"] == "PASS", (comparison["stats"], comparison["problems"],
                                                     comparison["divergences"][:3])
    if ce_simulation:
        assert ce_map and not ending and not any(frames.glob("*.bmp"))
        return {"save": saved, "continue": resumed, "solo_sha256": solo_hash,
                "rendered": False, "work": str(root)}
    captures = sorted(set(frames.glob("*.bmp")) - startup_frames, key=lambda path: path.stat().st_mtime_ns,
                      reverse=True)
    # The last job may have stopped mid-write. Never credit a truncated or black BMP.
    frame = next((path for path in captures if complete_native_frame(path)), None)
    assert frame, f"No complete visible guest frame after Continue ({len(captures)} candidate frames)"
    return {"save": saved, "continue": resumed, "solo_sha256": solo_hash,
            "guest_frame": str(frame), "work": str(root)}


def check_takeover(host, guest):
    import re

    def local(log):
        slots = set(re.findall(r"network test: tick 1[34]\d\d .*? \| local ([01]) camera", log))
        assert len(slots) == 1, ("Missing or changing player identity", slots)
        return slots.pop()

    slot = local(guest)
    assert slot != local(host)
    stage = re.search(r"FHJ1 staged driver ([0-9a-f]+) vehicle ([0-9a-f]+) seat (\d+)", host)
    assert stage, "The host did not seat an enemy driver"
    rider, vehicle, seat = stage.groups()
    leap = re.search(r"hijack: player [0-9a-f]+'s unit ([0-9a-f]+) leaps at seat " + seat +
                     r" of vehicle 0*" + vehicle.lstrip("0") + r", ridden by unit 0*" + rider.lstrip("0") + r" \(an AI's\)", host)
    assert leap, "The host did not accept a takeover of the staged AI"
    assert re.search(r"network test: body 129\d " + slot + " 0*" + leap.group(1) + " ", host), "Wrong player initiated takeover"
    ejection = "hijack: unit " + rider + " thrown out of vehicle " + vehicle
    thrown = [line for line in host.splitlines() if ejection in line]
    assert thrown and all("no room clear" not in line for line in thrown), thrown
    assert "hijack: vault of unit " + leap.group(1) + " from " in guest, "Guest did not start its vault"
    assert "hijack: unit " + leap.group(1) + "'s called off" not in guest, "Guest cancelled a successful takeover"
    assert ejection not in guest, "Guest repeated the host's AI ejection"
    for role, log in (("host", host), ("guest", guest)):
        samples = re.findall(r"network test: seated (\d+) " + slot + r" ([0-9a-f]+) seat (\d+)", log)
        last = [(int(t), v, s) for t, v, s in samples if int(t) >= 1440]
        assert len(last) >= 2 and last[-1][0] > last[-2][0], (role, last)
        assert all(v == vehicle and s == seat for _, v, s in last), (role, last)


def check_tank_hit(host, guest, *, lethal=False):
    """A local hatch sound alone does not establish host damage or rider retention."""
    import re
    stage = re.search(r"FHJ1 staged driver (\w+) vehicle (\w+) seat (\d+)", host)
    assert stage
    rider, vehicle, seat = stage.groups()
    assert f"FHJ1 setup {vehicle}" in host
    leap = re.search(fr"unit (\w+) leaps at seat {seat} of vehicle {vehicle}, ridden by unit {rider}", host)
    assert leap
    unit = leap.group(1)
    assert f"vault of unit {unit}" in guest
    assert f"unit {unit} beats on the hatch of vehicle {vehicle}" in guest
    data = {}
    for role, log in (("host", host), ("client", guest)):
        samples = {}
        for line in log.splitlines():
            if "network test: actor " not in line:
                continue
            t, side, actor, _, x, y, z, body, shield, dead, parent, place, tracked = line.split("network test: actor ", 1)[1].split()
            if actor == rider and side == role and parent == vehicle and place == seat and dead == "0":
                samples[int(t)] = float(body) + float(shield)
        before = [v for t,v in samples.items() if 1230 <= t <= 1260]
        after = [v for t,v in samples.items() if 1290 <= t <= 1350]
        assert before and after and min(after) < min(before) - 0.1, (role, samples)
        data[role] = (min(before), min(after))
    assert abs(data["host"][1] - data["client"][1]) < 0.01, data
    if lethal:
        slot = re.findall(r"\| local ([01]) camera", guest)[-1]
        assert re.search(fr"network test: body 123\d {slot} {unit} ", host)
        for role, log in (("host", host), ("client", guest)):
            deaths = re.findall(fr"network test: actor (\d+) {role} {rider} \w+ (?:\S+ ){{5}}1 ffffffff -1 ", log)
            assert deaths, role
            dead = min(map(int, deaths))
            assert 1290 < dead < 1680, (role, dead)
            seated = re.findall(fr"network test: seated (\d+) {slot} {vehicle} seat {seat}\b", log)
            assert len({int(t) for t in seated if dead <= int(t) < 1680}) >= 2, (role, seated)
            assert f"unit {rider} thrown out" not in log
        assert f"unit {unit} takes seat {seat} of vehicle {vehicle}" in host
    else:
        assert f"unit {unit}'s ride on vehicle {vehicle} is over: the jacker jumped off" in host
    return dict(driver=rider, vehicle=vehicle, boarder=unit, vitality=data)


def check_boarding_revert(host, guest):
    """The checkpoint predates seat entry. AI is idle until tick 1561."""
    import re
    stage = re.search(r"FHJ1 staged driver (\w+) vehicle (\w+) seat (\d+)", host)
    assert stage
    rider, vehicle, seat = stage.groups()
    leap = re.search(fr"unit (\w+) leaps at seat {seat} of vehicle {vehicle}, ridden by unit {rider}", host)
    assert leap and f"unit {leap[1]} beats on the hatch of vehicle {vehicle}" in guest
    revert = re.search(r"co-op: reverted (\d+) ticks, clock kept at (\d+)", host)
    assert revert and int(revert[2]) - int(revert[1]) < 1200 < int(revert[2]) < 1350
    recovered = {}
    for role, log in (("host", host), ("client", guest)):
        states = {}
        for line in log.splitlines():
            if "network test: actor " not in line:
                continue
            t, side, actor, _, x, y, z, body, shield, dead, parent, place, tracked = line.split("network test: actor ", 1)[1].split()
            if side == role and actor == rider:
                states[int(t)] = (parent, place, dead, float(body), float(x), float(y), float(z))
        assert any(s[:3] == (vehicle, seat, "0") and s[3] < 0.95
                   for t,s in states.items() if 1260 <= t < int(revert[2])), (role, states.get(1290))
        restored = {t:s for t,s in states.items() if 1350 <= t < 1560}
        assert len(restored) >= 5 and all(s[:3] == ("ffffffff", "-1", "0") and s[3] >= 0.99
                                          for s in restored.values()), (role, restored)
        recovered[role] = restored
    common = recovered["host"].keys() & recovered["client"].keys()
    assert len(common) >= 4
    drift = max(abs(a-b) for t in common for a,b in zip(recovered["host"][t][4:], recovered["client"][t][4:]))
    assert drift < 0.1, drift
    return dict(driver=rider, vehicle=vehicle, samples=sorted(common), max_axis_drift=drift)


def run_hostile_driver(work, exe, data, net, *, tank=0, revert=False, lossy=False):
    from types import SimpleNamespace
    from forerunner_playtest import complete_native_frame

    host, guest = (net.prepare_copy(work, name, exe, data) for name in ("host", "guest"))
    frames = work / "frames"
    frames.mkdir()
    args = SimpleNamespace(start=8, skip=0, seconds=58 if tank == 2 else 49 if tank else 50, timeout=32, events=False,
                           variant="coop", window=True, display=None, address_base="127.0.0.215")
    shared = ["HALO_VEHICLE_HIJACK=1", f"HALO_NETWORK_TEST_VEHICLE={-40 if tank else -43}",
              f"HALO_NETWORK_TEST_BOARDING_TANK={int(tank)}", "HALO_NETWORK_TEST_ACTORS=1",
              "HALO_NO_AUDIO=1", "HALO_VR=0", "HALO_NET_COOP_PUBLIC=0", "HALO_NETWORK_TEST_PUBLIC=0"]
    # Stop unrelated gunfire after the insertion so driver vitality
    # measures the hatch hit, then resume AI after the jump.
    if lossy:
        shared += ["HALO_NETWORK_LATENCY=50", "HALO_NETWORK_LOSS=15"]
    if revert:
        shared += ["HALO_NETWORK_TEST_CUES=37 (ai false)|39 (game_save_totally_unsafe)|43 (game_revert)|52 (ai true)"]
    elif tank:
        shared += [f"HALO_NETWORK_TEST_CUES=37 (ai false)|{56 if tank == 2 else 46} (ai true)"]
    logs = work / "logs"
    server, client, exits = net.play(
        logs, host, guest, r"levels\b40\b40" if tank else r"levels\b30\b30", args,
        shared + ["HALO_NULL_RENDERER=1", "SDL_VIDEO_DRIVER=dummy", "HALO_TEST_INPUT=", f"HALO_LOG_ROOT={host['folder']}"],
        shared + (["HALO_TEST_INPUT=look:7"] if tank else []) + ["HALO_NETWORK_TEST=direct:127.0.0.215:5150", "HALO_NETWORK_TEST_NAME=Guest",
                  "HALO_RENDERER=vulkan", "HALO_DISPLAY_MODE=windowed", "HALO_FULLSCREEN=0",
                  "HALO_WINDOW_SIZE=640x480", "HALO_MAX_FPS=30", "HALO_NO_VSYNC=1",
                  f"HALO_LOG_ROOT={guest['folder']}", f"HALO_SCREENSHOT_DIR={frames}",
                  "HALO_SCREENSHOT_EVERY=90", "HALO_SCREENSHOT_LIMIT=35"], (7, 7))
    assert not any(code is not None for code in exits), exits
    ticks = [net.latest_tick(path) or 0 for path in (server, client)]
    assert min(ticks) >= (1740 if tank == 2 else 1470 if tank else 1500), ticks

    def trace(path, peer):
        return "\n".join(p.read_text(errors="replace") for p in
                         (path, peer["folder"] / "debug.txt", path.with_suffix(".debug.txt")) if p.is_file())

    if tank:
        h, g = trace(server, host), trace(client, guest)
        try:
            if lossy:
                for log in (h, g):
                    assert "network: receiving 50 ms late, losing 15% of datagrams" in log
            print(check_boarding_revert(h, g) if revert else check_tank_hit(h, g, lethal=tank == 2))
        except AssertionError:
            for log in (h, g):
                print([l[:165] for l in log.splitlines() if "hijack:" in l or "cue at tick" in l or "FHJ1 staged" in l][-10:])
            raise
    else:
        check_takeover(trace(server, host), trace(client, guest))
    frame = max(frames.glob("*.bmp"), key=lambda p: p.stat().st_mtime_ns)
    assert complete_native_frame(frame)
    return dict(guest_frame=str(frame), ticks=ticks, work=str(work))


def run_boarding_session(work, exe, data, net, *, historical=False, interrupt=False):
    """Exercise guest departure during a vault or legacy late join after takeover."""
    from contextlib import ExitStack
    import re
    import time
    from types import SimpleNamespace
    from forerunner_playtest import complete_native_frame

    from forerunner_build import file_checksum

    late_exe = exe
    if historical:
        import os
        fixture = os.environ.get("FORERUNNER_HISTORICAL_PEER")
        if not fixture or not Path(fixture).is_absolute() or not Path(fixture).is_file():
            raise ValueError("Historical QA requires FORERUNNER_HISTORICAL_PEER pointing to the pinned pre-FHJ1 executable")
        late_exe = Path(fixture)
    late_sha = file_checksum(late_exe)
    if historical:
        assert late_sha == "20b7a857cf9ae3f6e63f9981efb777a75395919b961510de49f6dcf7ffa2bfcb", (
            "Expected the pinned pre-FHJ1 peer executable", late_sha)
    copies = [net.prepare_copy(work, role, late_exe if role == "late" else exe, data)
              for role in (("host", "guest") if interrupt else ("host", "guest", "late"))]
    if not interrupt:
        assert file_checksum(copies[2]["executable"]) == late_sha
    frames = work / "frames"
    frames.mkdir()
    logs = [copy["folder"] / "out.txt" for copy in copies]
    start = time.monotonic()
    with ExitStack() as cleanup:
        def launch(i, stack):
            copy = copies[i]
            options = SimpleNamespace(start=8, skip=0, seconds=170, events=False, window=i == 1, display=None)
            # Both client addresses need announcements (Milenko, ChupathingyCE
            # 5243ce922c, tools/crossplay_test.py).
            host = "127.0.0.215"
            action = "direct:" + host + ":5150" if i else r"host:levels\b30\b30:coop"
            if i == 2 and historical:
                # The pre-FHJ1 test client only supports discovery on its private loopback link.
                action = "join"
            env = net.copy_environment(copy, f"127.0.0.{215+i}", host if i else "127.0.0.216,127.0.0.217", action, 7, options, ())
            env.update(HALO_LOG_ROOT=str(copy["folder"]), HALO_NO_AUDIO="1", HALO_VR="0", HALO_NET_ONLINE="0",
                       HALO_NET_COOP_PUBLIC="0", HALO_NETWORK_TEST_PUBLIC="0", HALO_NETWORK_TEST_ACTORS="1",
                       HALO_NETWORK_TEST_BOARDING_LEAVE="1" if interrupt and i == 1 else "0",
                       HALO_VEHICLE_HIJACK="0" if i == 2 else "1", HALO_NETWORK_TEST_VEHICLE="-43")
            if i:
                env["HALO_NETWORK_TEST_NAME"] = "Guest" if i == 1 else "Late"
            if i == 1:
                env.update(HALO_TEST_INPUT="look:7", HALO_RENDERER="vulkan", HALO_DISPLAY_MODE="windowed",
                           HALO_FULLSCREEN="0", HALO_WINDOW_SIZE="640x480", HALO_MAX_FPS="30", HALO_NO_VSYNC="1",
                           HALO_SCREENSHOT_DIR=str(frames), HALO_SCREENSHOT_EVERY="120", HALO_SCREENSHOT_LIMIT="40")
            else:
                env.pop("HALO_TEST_INPUT", None)
            out = stack.enter_context(logs[i].open("wb"))
            proc = net.start(copy["command"], cwd=copy["folder"], env=env, stdout=out,
                             stderr=subprocess.STDOUT, stdin=subprocess.DEVNULL)
            stack.callback(net.stop, proc)
            return proc

        def read(i):
            return logs[i].read_text(errors="replace")

        def trace(i):
            return read(i) + "\n" + (copies[i]["folder"] / "debug.txt").read_text(errors="replace")

        def wait_for(label, processes, predicate):
            while time.monotonic() - start < 170 and all(p.poll() is None for p in processes):
                if predicate():
                    return
                time.sleep(1)
            for i in range(len(processes)):
                lines = read(i).splitlines()
                print(i, [l[:180] for l in lines if re.search("FHJ1|failed|join|seated", l, re.I)][-10:])
            raise AssertionError(label)

        host = launch(0, cleanup)
        time.sleep(1)
        guest = launch(1, cleanup)
        pair = [host, guest]
        if interrupt:
            wait_for("vault departure", [host], lambda: (net.latest_tick(logs[0]) or 0) >= 1500)
            log = trace(0)
            guest_log = read(1)
            leave = re.search(r"FHJ1 leave during vault (\d+) unit (\w+)", guest_log)
            stage = re.search(r"FHJ1 staged driver (\w+) vehicle (\w+) seat (\d+)", log)
            events = [line[:180] for line in log.splitlines() if "hijack:" in line or "FHJ1" in line][-16:]
            assert leave and stage, events
            tick, unit = leave.groups()
            rider, vehicle, seat = stage.groups()
            assert f"unit {unit} leaps at seat {seat} of vehicle {vehicle}, ridden by unit {rider}" in log, events
            assert f"unit {rider} thrown out of vehicle {vehicle}" not in log, events
            assert re.search(r"FHJ1 room 14\d\d players 1 ", log), events
            retained = sorted({int(t) for t in re.findall(fr"FHJ1 retained (\d+) vehicle {vehicle} driver {rider}\b", log)})
            assert len(retained) >= 2 and min(retained) > int(tick), events
            frame = max(frames.glob("*.bmp"), key=lambda p: p.stat().st_mtime_ns)
            assert complete_native_frame(frame)
            return dict(guest_frame=str(frame), leave_tick=tick, unit=unit, driver=rider,
                        vehicle=vehicle, retained=retained, work=str(work))
        wait_for("initial takeover", pair, lambda: min(net.latest_tick(p) or 0 for p in logs[:2]) >= 1500)
        check_takeover(trace(0), trace(1))
        slot = re.findall(r"\| local ([01]) camera", read(1))[-1]
        vehicle, seat = re.search(r"FHJ1 staged driver \w+ vehicle (\w+) seat (\d+)", read(0)).groups()

        def samples(i, after, players, enabled):
            log = read(i)
            occupied = set(re.findall(fr"network test: seated (\d+) {slot} {vehicle} seat {seat}\b", log))
            if historical and i == 2:
                # This client predates the rule trace. Both current peers must still
                # report the downgrade. Require the old client to see the exact rider.
                return sorted(int(t) for t in occupied if int(t) > after)
            return [int(t) for t in re.findall(fr"FHJ1 room (\d+) players {players} enabled {enabled}\b", log)
                    if int(t) > after and t in occupied]

        assert all(samples(i, 1400, 2, 1) for i in range(2))
        # Terminate only this QA job to exercise the actual lost connection path.
        with ExitStack() as late_cleanup:
            late = launch(2, late_cleanup)
            wait_for("third peer seat recovery and rule downgrade", pair + [late],
                     lambda: all(len(samples(i, 1500, 3, 0)) >= 3 for i in range(3)))
            joined = [samples(i, 1500, 3, 0)[-1] for i in range(3)]
            assert re.search(r"\| local 2 camera", read(2))
        wait_for("departure and rule recovery", pair,
                 lambda: all(len(samples(i, joined[i], 2, 1)) >= 3 for i in range(2)))
        recovered = [samples(i, joined[i], 2, 1)[-1] for i in range(2)]
        # Reuse the same private profile and endpoint with fresh process output.
        logs[2] = copies[2]["folder"] / "rejoin.txt"
        returning = launch(2, cleanup)
        wait_for("returning peer seat and rule recovery", pair + [returning],
                 lambda: all(len(samples(i, max(recovered), 3, 0)) >= 3 for i in range(3)))
        rejoined = [samples(i, max(recovered), 3, 0)[-1] for i in range(3)]
        assert re.search(r"\| local (?![01] )\d+ camera", read(2))
    frame = max(frames.glob("*.bmp"), key=lambda p: p.stat().st_mtime_ns)
    assert complete_native_frame(frame)
    return dict(guest_frame=str(frame), guest=slot, vehicle=vehicle, seat=seat, joined=joined,
                recovered=recovered, rejoined=rejoined, late_sha=late_sha, work=str(work))


def test_windows_campaign_sessions():
    """Opt-in integrated run. One slot, private profiles, one disposable mission fixture at a time.

    FORERUNNER_TEST_COOP_PROFILES=1 also checks duplicate player names with FORERUNNER_TEST_COOP_CE.
    FORERUNNER_TEST_CE_SIMULATION=1 with FORERUNNER_TEST_COOP_CE tests restart without visual credit.
    FORERUNNER_TEST_COOP_HANDOFF=c20 checks the Index extraction, both profiles and C40.
    FORERUNNER_TEST_COOP_HANDOFF=d20 checks the two Banshee departures and D40.
    FORERUNNER_TEST_COOP_HANDOFF=c40 checks the last generator, both profiles and D20.
    FORERUNNER_TEST_COOP_ENDING=1 checks the assisted B40 ending and C10 listen-host handoff.
    FORERUNNER_TEST_COOP_GUEST_CREDIT=1 runs that ending with independent saved profiles on both peers.
    FORERUNNER_TEST_COOP_EVAC=1 checks the B30 map room, Pelican extraction and B40.
    FORERUNNER_TEST_COOP_RESCUE=1 checks the A50 hangar ending, both profiles and B30 insertion.
    FORERUNNER_TEST_COOP_FINALE=1 checks The Maw, both profiles and the return to A10.
    FORERUNNER_TEST_COOP_FLIGHT=1 checks B30 seat continuity through a process restart and beach landing.
    FORERUNNER_TEST_COOP_DROPSHIP=1 checks B30 mid-drop rewinds, Continue, a party wipe and a Ghost replacement.
    FORERUNNER_TEST_COOP_HANGAR=1 checks A50 scaled squads after a BSP change, rewind and Continue.
    FORERUNNER_TEST_COOP_HANGAR=live resumes enemy decisions after the second rewind.
    FORERUNNER_TEST_COOP_HANGAR=combat verifies ordinary gunfire against the recovered Grunts.
    FORERUNNER_TEST_COOP_HANGAR=combat-late checks guest fire and a third machine after the kills.
    FORERUNNER_TEST_COOP_HANGAR=late also joins a fresh third machine after restoring the hangar.
    FORERUNNER_TEST_COOP_SIX=1 selects only the six-guest dedicated campaign handoff.
    FORERUNNER_TEST_COOP_CE=be_native selects only the installed CE campaign save and paired restart.
    """
    import os
    import shutil
    import tempfile
    import time

    if os.name != "nt" or os.environ.get("FORERUNNER_TEST_COOP") != "1":
        pytest.skip("Set FORERUNNER_TEST_COOP=1 and FORERUNNER_TEST_EXECUTABLE for Windows campaign QA")
    import forerunner_build as build
    import net_compare as net
    from test_dedicated_server import run_coop_rotation

    exe = Path(os.environ["FORERUNNER_TEST_EXECUTABLE"]).resolve(strict=True)
    qa = ROOT / "playtest-data"
    assert qa.is_dir() and not build.linked_path(qa) and exe.is_file()
    boarding = os.environ.get("FORERUNNER_TEST_HIJACK")
    tank_phases = ("tank", "takeover", "restore", "restore-loss")
    hijack = boarding in ("1", "late", "historical", "interrupt", *tank_phases)
    six = os.environ.get("FORERUNNER_TEST_COOP_SIX") == "1"
    finale = os.environ.get("FORERUNNER_TEST_COOP_FINALE") == "1"
    rescue = os.environ.get("FORERUNNER_TEST_COOP_RESCUE") == "1"
    evac = os.environ.get("FORERUNNER_TEST_COOP_EVAC") == "1"
    handoff = os.environ.get("FORERUNNER_TEST_COOP_HANDOFF", "")
    destinations = {"c20": "c40", "c40": "d20", "d20": "d40"}
    assert not handoff or handoff in destinations, handoff
    assert sum((rescue, finale, evac, bool(handoff))) <= 1
    guest_credit = bool(handoff) or evac or rescue or finale or os.environ.get("FORERUNNER_TEST_COOP_GUEST_CREDIT") == "1"
    ending = guest_credit or os.environ.get("FORERUNNER_TEST_COOP_ENDING") == "1"
    airborne = os.environ.get("FORERUNNER_TEST_COOP_FLIGHT") == "1"
    dropship = os.environ.get("FORERUNNER_TEST_COOP_DROPSHIP") == "1"
    hangar_mode = os.environ.get("FORERUNNER_TEST_COOP_HANGAR")
    late_hangar = hangar_mode in ("late", "combat-late")
    combat_hangar = hangar_mode in ("combat", "combat-late")
    live_hangar = combat_hangar or hangar_mode == "live"
    hangar = live_hangar or late_hangar or hangar_mode == "1"
    reserve = 12 if six else 8 if late_hangar or boarding in ("late", "historical") else 6 if hijack or ending else 5
    ce_map = os.environ.get("FORERUNNER_TEST_COOP_CE")
    operation = "multiplayer" if hijack or six or ending or dropship or hangar or airborne or ce_map else "gameplay"
    ce_simulation = os.environ.get("FORERUNNER_TEST_CE_SIMULATION") == "1"
    if ce_simulation:
        assert ce_map and not (six or hijack or ending or dropship or hangar or airborne)
        operation = "headless multiplayer"
    if six:
        operation = "six-guest rotation"
    with net.qa_batch(qa, operation), build.scratch_admission(ROOT, reserve * build.GIB):
        binary = build.file_checksum(exe)
        phases = ("scaled",) if os.environ.get("FORERUNNER_TEST_COOP_SCALED") == "1" else ("rotation", "continue")
        if os.environ.get("FORERUNNER_TEST_COOP_PROFILES") == "1":
            phases = ("profiles",)
        if hijack:
            phases = ("hijack" if boarding == "1" else boarding,)
        if six:
            assert phases == ("rotation", "continue"), "select one campaign fixture at a time"
            phases = ("rotation",)
        if ending:
            assert phases == ("rotation", "continue"), "select one campaign fixture at a time"
            phases = ("ending",)
        if dropship:
            assert phases == ("rotation", "continue"), "select one campaign fixture at a time"
            phases = ("dropship",)
        if hangar:
            assert phases == ("rotation", "continue"), "select one campaign fixture at a time"
            phases = ("hangar",)
        if airborne:
            assert phases == ("rotation", "continue"), "select one campaign fixture at a time"
            phases = ("flight",)
        if ce_map:
            assert phases in (("rotation", "continue"), ("profiles",)), "select one campaign fixture at a time"
            label = "ce-simulation" if ce_simulation else "ce-continue"
            phases = (label + "-profiles" if phases == ("profiles",) else label,)
        for phase in phases:
            with tempfile.TemporaryDirectory(dir=qa, prefix="qa-coop-") as temp:
                work = Path(temp)
                maps = work / "fixture" / "maps"
                maps.mkdir(parents=True)
                names = {"rotation": ("ui", "b30", "a30"), "ending": ("ui", "b40", "c10"), "hangar": ("ui", "a50")}
                if ce_map:
                    names[phase] = ("ui",)
                    banks = ROOT / "Latest/maps_ce"
                    cache = _ce_continue_map(banks, ce_map)
                    dest = maps.parent / "maps_ce"
                    dest.mkdir()
                    for item in (cache, banks / "bitmaps.map", banks / "sounds.map", banks / "loc.map"):
                        shutil.copyfile(item, dest / item.name)
                if handoff:
                    names["ending"] = ("ui", handoff, destinations[handoff])
                if finale:
                    names["ending"] = ("ui", "d40", "a10")
                if evac:
                    names["ending"] = ("ui", "b30", "b40")
                if rescue:
                    names["ending"] = ("ui", "a50", "b30")
                for name in names.get(phase, ("ui", "b40" if phase in tank_phases else "b30")):
                    shutil.copyfile(ROOT / "Latest/maps" / (name + ".map"), maps / (name + ".map"))
                started = time.monotonic()
                if phase == "rotation":
                    result = run_coop_rotation(work, exe, maps.parent, net, scripted_win=True, six=six)
                else:
                    if phase in ("late", "historical", "interrupt"):
                        result = run_boarding_session(work, exe, maps.parent, net,
                                                      historical=phase == "historical", interrupt=phase == "interrupt")
                    elif phase in ("hijack", *tank_phases):
                        result = run_hostile_driver(work, exe, maps.parent, net,
                                                    tank=0 if phase == "hijack" else 1 if phase == "tank" else 2,
                                                    revert=phase in ("restore", "restore-loss"),
                                                    lossy=phase == "restore-loss")
                    else:
                        result = run_host_continue(work, exe, maps.parent, net, ce_map=ce_map, ce_simulation=ce_simulation, scaled=phase in ("scaled", "dropship", "hangar"),
                                                   dropship=dropship, hangar=hangar, late_hangar=late_hangar, live_hangar=live_hangar,
                                                   combat_hangar=combat_hangar, airborne=airborne,
                                                   multiple=phase in ("profiles", "ce-continue-profiles", "ce-simulation-profiles"), ending=ending, guest_credit=guest_credit, ending_level=names["ending"][1])
                    if not ce_simulation:
                        result["guest_frame_sha256"] = build.file_checksum(Path(result.pop("guest_frame")))
                    result.pop("work")
                assert build.file_checksum(exe) == binary
                print(phase, binary, result, "seconds", round(time.monotonic() - started, 2),
                      "staged bytes", build.scratch_usage(work))


def test_windows_host_save_writer(tmp_path):
    """Exercise the native writer, including contention with a second host on the same profile."""
    import hashlib
    import shutil
    import zlib as crc
    import sys
    from harness import structure

    if sys.platform != "win32" or not shutil.which("clang"):
        pytest.skip("Requires the Windows file and thread backends and clang")
    threads = (ROOT / "source/bungie_net/common/thread_win32.c").read_text()
    state = (ROOT / "source/saved games/game_state.c").read_text()
    header = (ROOT / "source/saved games/game_state.h").read_text()
    cache = (ROOT / "source/cache/cache_files.c").read_text()
    writer = state[state.index("enum { HOST_HOME_BYTES"):state.index("boolean game_state_port_coop_load(")]
    reader = function(state, "game_state_header_valid") + "\n" + function(state, "game_state_port_coop_load")
    src = r'''
#include <windows.h>
#include <assert.h>
#include <stdio.h>
#include <stddef.h>
#include "posix.h"
#include "zlib_prefixed.h"
#include "halo_port_capacity.h"
#define FLAG(n) (1u<<(n))
#define TEST_FLAG(v,n) ((v)&FLAG(n))
#define match_assert(file,line,cond) assert(cond)
#define csmemcpy memcpy
#define csmemset memset
#define error(...) ((void)0)
typedef unsigned short word;
enum { NONE=-1, GAME_STATE_SIZE=HALO_PORT_GAME_STATE_SIZE, NUMBER_OF_GAME_DIFFICULTY_LEVELS=4 };
''' + threads[threads.index("enum\n{"):threads.index("boolean create_mutex(")] + function(threads, "get_thread_from_pool") + \
        structure(header, "game_state_header") + r'''
#define HALO_CUSTOM_EDITION 1
#define CACHE_FILE_HEADER_SIGNATURE 'head'
#define CACHE_FILE_FOOTER_SIGNATURE 'foot'
#define CACHE_FILE_VERSION_IS_PC(v) ((v)==609||(v)==7)
enum { _map_family_custom_edition=1 };
static int map_family_parse(char const *wire,char *file,int size){
    assert(!_stricmp(wire,"custom@ce"));strcpy(file,"custom");return 1;
}
static int map_family_find(int family,char const *file,char *path,int size){
    assert(family==1&&!strcmp(file,"custom"));strcpy(path,"custom.map");return 1;
}
''' + structure(cache, "cache_file_header") + function(cache, "cache_files_ce_checkpoint_matches") + r'''
static void write_map(long checksum,int length){
    struct cache_file_header h={0};
    h.header_signature='head';h.footer_signature='foot';h.version=609;h.checksum=checksum;
    FILE *f=fopen("custom.map","wb");assert(f);
    assert(fwrite(&h,1,length,f)==length);assert(!fclose(f));
}
static byte image[GAME_STATE_SIZE];
static struct { struct game_state_header *header; byte *base_address; unsigned long allocation_size_checksum; }
    game_state_globals = {(void *)image, image, 7};
static int player_ui_get_active_player_profile_index(int p){return 0;}
static int player_ui_get_path_to_local_player_profile_directory(int p,char *out){strcpy(out,"u:\\");return 1;}
static void platform_translate_path(char const *in,char *out,long n){
    assert(!strncmp(in,"u:\\",3)&&strlen(in)<n);
    strcpy(out,".\\");strcat(out,in+3);
}
static FILE *profile_fopen(const char *path,const char *mode){
    char host[1024];
    platform_translate_path(path,host,sizeof(host));
    return fopen(host,mode);
}
#define fopen profile_fopen
static int main_get_solo_level_from_name(char const *name){return strcmp(name,"b30")?NONE:0;}
static int stubbs_mode_active(void){return 0;}
static long game_time_get(void){return 400;}
static long network_coop_guidance_size(void){return 4;}
static void *global_scenario_get(void){return 0;}
static int failed_home,failed_rider;
static long coop_vehicles_saved_homes(void *out,long n,void *base){
    if(failed_home==1)return NONE;
    memcpy(out,failed_home?"FAIL":"HOME",4);return 4;
}
static int coop_vehicles_saved_homes_valid(void const *p,long n,void const *base,long tick){
    return tick==400&&n==4&&!memcmp(p,"HOME",4);
}
static long coop_enemies_profile_write(void *out,long n,long tick){
    assert(tick==400&&n>=12);
    if(game_state_globals.header->difficulty!=3)return 0;
    const long queue[3]={3,0,0};
    memcpy(out,queue,sizeof(queue));return sizeof(queue);
}
static int stage,player_spawn_count=2,cache_checksum=17;
static char const *scenario="custom_scenario";
#define tag_get_name(i) scenario
#define csstrcmp strcmp
#define match_vassert(...) assert(0)
static int cache_files_get_checksum(void){return cache_checksum;}
static int game_difficulty_level_get(void){return 3;}
static int network_coop_guidance_valid(void const *p){return !memcmp(p,"GOAL",4);}
static void game_state_note_event(char const *e){assert(!stage);}
static void game_state_call_before_load_procs(void){assert(!stage);stage=1;}
/* Stand in for allocation-table validation and gameplay callbacks only.
   File I/O, CRCs, scenario, roster and cache checks use the engine code. */
static int game_state_image_validate(void *p,long n){
    assert(!stage&&p&&n==GAME_STATE_SIZE);return TRUE;
}
static int game_state_image_publish(void *p,long n){
    assert(stage==1&&n==GAME_STATE_SIZE);
    memcpy(image,p,n);stage=2;return TRUE;
}
static void network_coop_restore_guidance(void const *p){
    assert(stage==2&&network_coop_guidance_valid(p));stage=3;
}
static void coop_vehicles_saved_homes_load(void const *p,long n,void *base){
    assert(stage==3&&n==4&&!memcmp(p,"HOME",4));stage=4;
}
static long coop_enemies_profile_read(void const *p,long n,long tick,boolean apply){
    assert(tick==400&&(n==12||(!apply&&n==16))&&*(byte const *)p==3);
    if(failed_rider)return failed_rider==1?NONE:2;
    if(apply){assert(stage==4);stage=5;}
    return 12;
}
static void game_state_call_after_load_procs(void){assert(stage==5);stage=6;}
''' + _host_rules_source() + writer + reader + r'''
int main(int argc,char **argv){
    char name[256];short difficulty;int lock=-1;
    assert(argc==2);
    write_map(17,2048);
    if(!strcmp(argv[1],"damaged")){
        assert(game_state_port_coop_saved_game(name,&difficulty,"custom@ce",FALSE,NULL));
        assert(!game_state_port_coop_saved_game(name,&difficulty,"custom@ce",TRUE,NULL));
        assert(!name[0]&&!game_state_port_coop_load("custom@ce",NULL)&&!stage);
        assert(game_state_port_coop_saved_game(name,&difficulty,NULL,TRUE,NULL));
        return 0;
    }
    if(!strcmp(argv[1],"reopen")){
        char const *wire="Custom@CE";
        assert(game_state_port_coop_saved_game(name,&difficulty,wire,TRUE,NULL));
        assert(!strcmp(name,scenario)&&difficulty==3);
        write_map(18,2048);
        assert(!game_state_port_coop_saved_game(name,&difficulty,wire,FALSE,NULL)&&!name[0]);
        assert(!game_state_port_coop_saved_game(name,&difficulty,wire,TRUE,NULL));
        write_map(17,128);
        assert(!game_state_port_coop_saved_game(name,&difficulty,wire,TRUE,NULL));
        assert(DeleteFileA("custom.map"));
        assert(!game_state_port_coop_saved_game(name,&difficulty,wire,FALSE,NULL));
        write_map(17,2048);
        assert(game_state_port_coop_saved_game(name,&difficulty,wire,TRUE,NULL));
        assert(!game_state_port_coop_load("other@ce",NULL));
        assert(!game_state_port_coop_load(NULL,NULL));
        cache_checksum++;assert(!game_state_port_coop_load(wire,NULL));cache_checksum--;
        player_spawn_count--;assert(!game_state_port_coop_load(wire,NULL));player_spawn_count++;
        assert(!stage&&!image[GAME_STATE_SIZE-1]);
        unsigned long selected;
        assert(game_state_port_coop_saved_game(name,&difficulty,wire,TRUE,&selected));
        unsigned long replaced=selected^1;
        assert(!game_state_port_coop_load(wire,&replaced)&&!stage&&!image[GAME_STATE_SIZE-1]);
        assert(game_state_port_coop_load(wire,&selected)&&stage==6);
        assert(image[GAME_STATE_SIZE-1]==88&&!strcmp(game_state_globals.header->map_name,scenario));
        stage=0;scenario="b30";
        assert(game_state_port_coop_load(NULL,NULL)&&stage==6);
        assert(image[GAME_STATE_SIZE-1]==31&&!strcmp(game_state_globals.header->map_name,scenario));
        return 0;
    }
    game_state_globals.header->player_count=2;
    game_state_globals.header->cache_file_checksum=17;
    strcpy(game_state_globals.header->map_name,"b30");
    game_state_globals.header->allocation_size_checksum=7;
    game_state_globals.header->difficulty=atoi(argv[1]);
    game_state_globals.header->unused[0]=HOST_BATTLES_SIGNATURE;
    game_state_globals.header->unused[1]=2;
    game_state_globals.header->unused[2]=125;
    game_state_globals.header->unused[3]=3;
    if(!strcmp(argv[1],"2")){
        /* No lock contention yet. Invalid rules alone must preserve the first save. */
        game_state_globals.header->unused[3]=33;
        assert(!game_state_port_coop_store("GOAL",NULL));
        assert(!host_write.thread&&!host_write.record);
        assert(game_state_port_coop_saved_game(name,&difficulty,NULL,TRUE,NULL)&&difficulty==1);
        game_state_globals.header->unused[3]=3;
        lock=posix_gear_lock("coop-host.bin.lock");
    }
    if(!strcmp(argv[1],"3"))memset(&thread_globals,1,sizeof(thread_globals));
    if(argv[1][0]=='2'){
        for(failed_home=1;failed_home<=2;failed_home++){
            assert(!game_state_port_coop_store("GOAL",NULL));
            assert(!host_write.thread&&!host_write.record);
            assert(game_state_port_coop_saved_game(name,&difficulty,NULL,TRUE,NULL)&&difficulty==1);
        }
        failed_home=0;
    }
    image[GAME_STATE_SIZE-1]=31;
    assert(game_state_port_coop_store("GOAL",NULL));
    assert((host_write.thread!=NULL)==(argv[1][0]!='3'));
    image[GAME_STATE_SIZE-1]=88;
    assert(game_state_port_coop_flush(TRUE)==(argv[1][0]!='2'));
    assert(game_state_port_coop_flush(FALSE)); /* no repeated warning */
    assert(game_state_port_coop_saved_game(name,&difficulty,NULL,TRUE,NULL));
    assert(!host_write.thread&&!host_write.record&&!strcmp(name,"b30"));
    if(argv[1][0]=='2'){
        assert(lock>=0&&!host_write.written&&difficulty==1);
        posix_gear_unlock(lock);
    }else assert(host_write.written&&difficulty==atoi(argv[1]));
    strcpy(game_state_globals.header->map_name,"custom_scenario");
    assert(game_state_port_coop_store("GOAL","custom@ce"));
    assert(game_state_port_coop_saved_game(name,&difficulty,"custom@ce",TRUE,NULL));
    assert(!strcmp(name,"custom_scenario")&&difficulty==atoi(argv[1]));
    /* An unloadable replacement must never reach either writer path. */
    game_state_globals.header->difficulty=3;
    for(failed_rider=1;failed_rider<=2;failed_rider++){
        assert(!game_state_port_coop_store("GOAL","custom@ce"));
        assert(!host_write.thread&&!host_write.record);
    }
    failed_rider=0;
    game_state_globals.header->difficulty=0;
    assert(!game_state_port_coop_store("BAD!","custom@ce"));
    assert(!game_state_port_coop_store(NULL,"custom@ce"));
    game_state_globals.header->difficulty=NUMBER_OF_GAME_DIFFICULTY_LEVELS;
    assert(!game_state_port_coop_store("GOAL","custom@ce"));
    game_state_globals.header->difficulty=0;
    game_state_globals.header->map_name[0]=0;
    assert(!game_state_port_coop_store("GOAL","custom@ce"));
    strcpy(game_state_globals.header->map_name,"b30");
    game_state_globals.header->allocation_size_checksum ^= 1;
    assert(!game_state_port_coop_store("GOAL",NULL));
    game_state_globals.header->allocation_size_checksum ^= 1;
    assert(!host_write.thread&&!host_write.record);
    assert(game_state_port_coop_saved_game(name,&difficulty,"custom@ce",TRUE,NULL));
    assert(difficulty==atoi(argv[1]));
    assert(!game_state_port_coop_saved_game(name,&difficulty,"other@ce",TRUE,NULL));
    assert(game_state_port_coop_saved_game(name,&difficulty,NULL,TRUE,NULL)&&!strcmp(name,"b30"));
    return 0;
}
'''
    path = tmp_path / "save.c"
    path.write_text(src)
    exe = tmp_path / "save.exe"
    zlib = ROOT / "port/third_party/zlib"
    built = subprocess.run(["clang", "-std=gnu99", "-D_CRT_SECURE_NO_WARNINGS", "-DZ_PREFIX",
                            "-I", str(zlib), "-I", str(ROOT / "port/linux/src"),
                            "-iquote", str(ROOT / "port/linux/include"), str(path),
                            str(ROOT / "port/windows/src/win32_files.c"), str(zlib / "crc32.c"),
                            "-o", str(exe)], capture_output=True, text=True, timeout=30)
    assert built.returncode == 0, built.stderr
    previous = None
    for mode in ("1", "2", "3"):  # worker, conflicting writer, synchronous fallback
        subprocess.run([str(exe), mode], cwd=tmp_path, timeout=10, check=True)
        data = (tmp_path / "coop-host.bin").read_bytes()
        assert data.startswith(b"FRCOOP02" if mode == "3" else b"FRCOOP01")
        assert data.endswith(b"\x1fGOAL\x03" + bytes(11) + b"HOME" if mode == "3" else b"\x1fGOALHOME")
        image = int.from_bytes(data[8:12], "little")
        header = len(data) - image - (20 if mode == "3" else 8)
        assert crc.crc32(data[header:]) == int.from_bytes(data[header-8:header-4], "little")
        assert crc.crc32(data[:header-4]) == int.from_bytes(data[header-4:header], "little")
        digest = hashlib.sha256(data).hexdigest()
        assert (digest == previous) == (mode == "2")
        previous = digest
        del data
        assert not (tmp_path / "coop-host.bin.new").exists()
        assert not (tmp_path / "coop-ce.bin.new").exists()
    subprocess.run([str(exe), "reopen"], cwd=tmp_path, timeout=10, check=True)
    # Same length and valid header, but damage the final partial chunk.
    with (tmp_path / "coop-ce.bin").open("r+b") as saved:
        saved.seek(-1, 2)
        assert saved.read(1) == b"E"
        saved.seek(-1, 2)
        saved.write(b"X")
    subprocess.run([str(exe), "damaged"], cwd=tmp_path, timeout=10, check=True)


def test_offline_host_checkpoint_record(tmp_path):
    """Bad disk data must fail before mutating the current campaign or its roster."""
    from harness import structure
    state = (ROOT / "source/saved games/game_state.c").read_text()
    header = (ROOT / "source/saved games/game_state.h").read_text()
    source = r'''
#include <assert.h>
#include <string.h>
#include <stdlib.h>
#include <stddef.h>
typedef unsigned char byte;
typedef unsigned long posix_ulong;
typedef int boolean;
enum { NONE=-1, TRUE=1, FALSE=0, GAME_STATE_SIZE=1024, HOST_HOME_BYTES=128,
       NUMBER_OF_GAME_DIFFICULTY_LEVELS=4 };
''' + structure(header, "game_state_header") + "\n" + structure(state, "host_save_header") + r'''
''' + _host_rules_source() + r'''
static struct { struct game_state_header *header; byte *base_address; unsigned long allocation_size_checksum; } game_state_globals;
static struct { struct host_save_header h; byte payload[GAME_STATE_SIZE+16+16]; } disk;
static long disk_bytes=sizeof(disk), before, after, restored, homes;
static int main_get_solo_level_from_name(const char *m){return strcmp(m,"b30")?NONE:0;}
static int game_difficulty_level_get(void){return 1;}
static int network_coop_guidance_size(void){return 16;}
static int network_coop_guidance_valid(void const *bytes){return ((byte const *)bytes)[0]==42;}
static void network_coop_restore_guidance(void const *bytes){assert(network_coop_guidance_valid(bytes));restored++;}
static void game_state_port_coop_flush(int wait){assert(wait);}
static int host_save_path(char *p,const char *ce){strcpy(p,ce?"coop-ce.bin":"coop-host.bin");return TRUE;}
static int posix_gear_read(const char *p,void *r,long cap,posix_ulong *size){
    assert(cap>=disk_bytes&&(!strcmp(p,"coop-host.bin")||!strcmp(p,"coop-ce.bin")));memcpy(r,&disk,disk_bytes);*size=disk_bytes;return 1;
}
static int game_state_header_valid(struct game_state_header *h,int halt){return !halt&&h->cache_file_checksum==17;}
static void game_state_note_event(char const *e){}
static void game_state_call_before_load_procs(void){before++;}
static void game_state_call_after_load_procs(void){after++;}
static void *global_scenario_get(void){return &disk;}
static int game_state_image_validate(void *bytes,long n){assert(before==after&&n==GAME_STATE_SIZE);return !((byte *)bytes)[819];}
static int game_state_image_publish(void *bytes,long n){assert(before==after+1&&n==GAME_STATE_SIZE&&!((byte *)bytes)[819]);return TRUE;}
static int passengers;
#define error(...) assert(0)
static long coop_enemies_profile_read(void const *p,long n,long tick,boolean apply){
    assert(tick==45);
    if(n<12||*(byte const *)p!=3)return NONE;
    if(apply){assert(n==12&&homes==2+passengers);passengers++;}
    return 12;
}
static int coop_vehicles_saved_homes_valid(void const *p,long n,void const *base,long tick){
    return tick==45&&base==&disk&&(n==4||n==16)&&((byte const *)p)[0]==21;
}
static void coop_vehicles_saved_homes_load(void const *p,long n,void const *base){
    assert(n==(homes?4:16)&&((byte const *)p)[0]==21&&base==&disk);homes++;
}
/* The guard must check both checksums. This harness supplies a deterministic
   byte sum in place of zlib, which is exercised by the full Windows test. */
static unsigned long crc32(unsigned long seed,const byte *bytes,unsigned long n){
    while(n--)seed+=*bytes++;return seed;
}
''' + "\n".join(function(state, name) for name in (
        "host_save_header_crc", "host_save_signature", "host_save_header_valid", "game_state_port_coop_load")) + r'''
static void seal(void){
    memcpy(disk.payload+12,&disk.h.game,sizeof(disk.h.game));
    disk.h.payload_crc=crc32(0,disk.payload,sizeof(disk.payload));
    disk.h.header_crc=host_save_header_crc(&disk.h);
}
int main(void){
    struct host_save_header *r=&disk.h;
    game_state_globals.base_address=disk.payload;
    game_state_globals.header=(void *)(disk.payload+12);
    game_state_globals.allocation_size_checksum=4;
    r->game.allocation_size_checksum=4;
    memcpy(r->signature,"FRCOOP01",8);
    strcpy(r->game.map_name,"b30");
    r->game.difficulty=1;r->game.cache_file_checksum=17;r->tick=45;
    r->image_bytes=GAME_STATE_SIZE;r->guidance_bytes=16;r->home_bytes=16;
    disk.payload[GAME_STATE_SIZE]=42;disk.payload[GAME_STATE_SIZE+16]=21;
    seal();assert(host_save_header_valid(r,disk_bytes,NULL));
    /* Even a checksummed record must not publish invalid scaling rules. */
    r->game.unused[0]=0x46434231;r->game.unused[1]=2;r->game.unused[2]=100;r->game.unused[3]=3;
    seal();assert(host_save_header_valid(r,disk_bytes,NULL));
    r->game.unused[3]=33;seal();assert(!game_state_port_coop_load(NULL,NULL));
    r->game.unused[3]=3;r->game.unused[2]=0;seal();assert(!game_state_port_coop_load(NULL,NULL));
    r->game.unused[2]=100;r->game.unused[1]=-1;seal();assert(!game_state_port_coop_load(NULL,NULL));
    assert(!before&&!after&&!restored&&!homes&&!passengers);
    memset(r->game.unused,0,sizeof(r->game.unused));seal();
    disk_bytes--;assert(!game_state_port_coop_load(NULL,NULL));disk_bytes++;
    disk.payload[820]++;assert(!game_state_port_coop_load(NULL,NULL));disk.payload[820]--;
    r->header_crc++;assert(!game_state_port_coop_load(NULL,NULL));seal();
    r->home_bytes=-1;seal();assert(!game_state_port_coop_load(NULL,NULL));r->home_bytes=16;
    r->game.difficulty=2;seal();assert(!game_state_port_coop_load(NULL,NULL));r->game.difficulty=1;
    r->game.cache_file_checksum++;seal();assert(!game_state_port_coop_load(NULL,NULL));r->game.cache_file_checksum--;
    r->game.allocation_size_checksum++;seal();assert(!game_state_port_coop_load(NULL,NULL));r->game.allocation_size_checksum--;
    disk.payload[GAME_STATE_SIZE]=0;seal();assert(!game_state_port_coop_load(NULL,NULL));
    disk.payload[GAME_STATE_SIZE]=42;seal();
    disk.payload[12]++;r->payload_crc=crc32(0,disk.payload,sizeof(disk.payload));r->header_crc=host_save_header_crc(r);
    assert(!game_state_port_coop_load(NULL,NULL));assert(!before&&!after&&!restored&&!homes);
    disk.payload[GAME_STATE_SIZE+16]=22;seal();assert(!game_state_port_coop_load(NULL,NULL));
    assert(!before&&!after&&!restored&&!homes);
    disk.payload[GAME_STATE_SIZE+16]=21;
    disk.payload[819]=1;seal();assert(!game_state_port_coop_load(NULL,NULL));
    assert(before==0&&after==0&&!restored&&!homes);
    disk.payload[819]=0;seal();
    /* A second, independently valid checkpoint for the same profile,
       mission and difficulty must not replace the selected lobby save. */
    unsigned long selected=r->header_crc;
    disk.payload[820]++;seal();
    assert(host_save_header_valid(r,disk_bytes,NULL)&&r->header_crc!=selected);
    assert(!game_state_port_coop_load(NULL,&selected)&&!before&&!after&&!restored&&!homes);
    selected=r->header_crc;
    assert(game_state_port_coop_load(NULL,&selected));
    assert(before==1&&after==1&&restored==1&&homes==1&&!passengers);
    r->signature[7]='2';seal();assert(!game_state_port_coop_load(NULL,NULL));
    assert(before==1&&after==1&&!passengers);
    r->home_bytes=8;seal();assert(!host_save_header_valid(r,disk_bytes-8,NULL));
    r->home_bytes=16;disk.payload[GAME_STATE_SIZE+16]=3;
    disk.payload[GAME_STATE_SIZE+28]=22;seal();assert(!game_state_port_coop_load(NULL,NULL));
    assert(before==1&&after==1&&restored==1&&homes==1&&!passengers);
    disk.payload[GAME_STATE_SIZE+28]=21;seal();assert(game_state_port_coop_load(NULL,NULL));
    assert(before==2&&after==2&&restored==2&&homes==2&&passengers==1);
    strcpy(r->game.map_name,"custom");
    host_save_signature(r->signature,"custom.ce");r->signature[7]='2';seal();
    assert(!game_state_port_coop_load(NULL,NULL)&&!game_state_port_coop_load("other@ce",NULL));
    assert(game_state_port_coop_load("custom.ce",NULL)&&passengers==2);return 0;
}
'''
    run_c(tmp_path, source)


def test_remembered_directory_before_profile_list(tmp_path):
    source = (ROOT / "source/saved games/saved_game_files.c").read_text()
    lookup = function(source, "saved_game_file_find_profile_index_for_directory_path")
    run_c(tmp_path, r'''
#include <assert.h>
#include <string.h>
typedef unsigned short word;
enum { NONE=-1, _memory_unit_hard_drive=0, _saved_game_file_type_player_profile=0 };
#define match_assert(a,b,c) assert(c)
#define csstrlen strlen
#define error(a,b) assert(0)
#define build_saved_game_file_index(t,u,i,r,v) (i)
static struct {int memory_units_dirty;} saved_game_files_globals={1};
struct enumerated_saved_game_file {char path[256];int type;};
static struct enumerated_saved_game_file files[]={
    {"u:\\UDATA\\ABCDE1\\blam.sav",0},
    {"u:\\UDATA\\ABCDE2\\blam.sav",0},
    {"z:\\saved\\playlists\\default_playlist\\03\\blam.lst",1}
};
static int general,map,scans,pos;
#define take_mutex(a,b) (++general)
#define release_mutex(a) (--general)
static void enumerate_memory_units(void){
    assert(general==1 && !map); scans++; saved_game_files_globals.memory_units_dirty=0;
}
static int saved_game_files_take_mapfile_mutex(void){assert(general && !map);return ++map;}
static void saved_game_files_release_mapfile_mutex(void){assert(map);map--;}
static int count_enumerated_profiles_in_mapfile(int u){return scans?3:0;}
static int enumerate_mapfile_start(int u){pos=0;return 1;}
static void enumerate_mapfile_end(int u){assert(map && general);}
static int enumerate_saved_game_file_from_mapfile(struct enumerated_saved_game_file *f){
    *f=files[pos++];return 1;
}
''' + lookup + r'''
#define find saved_game_file_find_profile_index_for_directory_path
int main(void){
    assert(find("U:\\udata\\abcde2\\",0)==1);
    assert(find("u:\\UDATA\\ABCDE1",0)==0);
    assert(find("u:\\UDATA\\ABCDE",0)==NONE);
    assert(find("u:\\UDATA\\",0)==NONE);
    assert(find("",0)==NONE);
    assert(find("u:\\UDATA\\ABCDE2",1)==NONE);
    assert(scans==1 && !general && !map);
    saved_game_files_globals.memory_units_dirty=1;
    assert(find("z:\\saved\\playlists\\default_playlist\\03\\",1)==2);
    assert(scans==2 && !general && !map);
    return 0;
}
''')


def test_network_continue_selected_mission(tmp_path):
    source = (ROOT / "port/linux/game/network_test.c").read_text()
    run_c(tmp_path, r'''
#include <assert.h>
#include <string.h>
#define HALO_CUSTOM_EDITION 1
#define platform_log(...) ((void)0)
typedef int boolean;
enum { NONE=-1, FALSE=0, TRUE=1, _map_family_custom_edition=1 };
struct network_game { struct {int game_engine_index;} variant; struct {const char *name;} map; short difficulty; };
struct network_game_server {struct network_game game; int locked;};
static int requests, applied, writes;
static struct network_game *network_game_server_get_game(struct network_game_server *s){return &s->game;}
static int mcc_level_name(const char *name){return !strcmp(name,"mcc");}
static int map_family_parse(const char *name,void *p,int n){return strstr(name,"@ce")!=NULL;}
static int main_get_solo_level_from_name(const char *name){return !strcmp(name,"a10")?0:!strcmp(name,"b30")?3:NONE;}
static int game_state_port_coop_saved_game(char *name,short *difficulty,const char *ce,int verify,unsigned long *id){
    *id=42;assert(verify); if(ce && strcmp(ce,"room@ce"))return FALSE;
    strcpy(name,ce?"room":"b30"); *difficulty=ce?3:2; return TRUE;
}
static void network_game_server_port_set_cooperative(struct network_game_server *s,short d){
    writes++;if(!s->locked)s->game.difficulty=d;
}
static void main_set_difficulty(short d){applied=d;}
static void network_coop_host_selected(int campaign,int resume,unsigned long id){assert(campaign&&resume&&id==42);requests++;}
''' + function(source, "network_test_continue_host") + r'''
int main(void){
    struct network_game_server s={0};
    assert(!network_test_continue_host(NULL));
    s.game.map.name="a10";assert(!network_test_continue_host(&s));
    s.game.map.name="other@ce";assert(!network_test_continue_host(&s));
    s.game.map.name="mcc";assert(!network_test_continue_host(&s));
    s.game.map.name="room@ce";s.game.variant.game_engine_index=1;
    assert(!network_test_continue_host(&s)&&!writes);
    s.game.variant.game_engine_index=0;s.locked=1;
    assert(!network_test_continue_host(&s)&&!requests&&!applied);
    s.locked=0;assert(network_test_continue_host(&s)&&applied==3&&s.game.difficulty==3);
    s.game.map.name="b30";assert(network_test_continue_host(&s)&&applied==2&&s.game.difficulty==2);
    assert(network_test_continue_host(&s)&&requests==3&&writes==3);
    return 0;
}
''')


def test_campaign_continue_picker(tmp_path):
    source = (ROOT / "port/linux/game/menu_functions.c").read_text()
    functions = "\n".join(function(source, name) for name in ("map_coop_read_checkpoint", "map_coop_checkpoint", "map_stock_level"))
    run_c(tmp_path, r'''
#include <assert.h>
#include <string.h>
typedef int boolean;
enum {NONE=-1, TRUE=1,FALSE=0,_ui_map_mode_unspecified=0, NUMBER_OF_GAME_DIFFICULTY_LEVELS=4};
static struct {int hosting,play_mode,saved_profile,saved_level,continuing;char saved_directory[256];unsigned long saved_checkpoint;} map_list;
static unsigned long disk_id;
static const char *directory="first";
static int player_ui_get_path_to_local_player_profile_directory(int slot,char *out){
    if(!directory)return 0;
    strcpy(out,directory);return 1;
}
static int forerunner_map_mode,forerunner_infection_chooser,stubbs,split,forge,special,profile,found,installed,reads;
static short saved_difficulty=2;
static int stubbs_mode_active(void){return stubbs;}
static int network_game_is_splitscreen_local(void){return split;}
static int network_game_forge_hosting(void){return forge;}
static int config_boolean(char const *key){return special;}
static int player_ui_get_active_player_profile_index(int slot){return profile;}
static int game_state_port_coop_saved_game(char *n,short *d,const char *ce,int verify,unsigned long *id){assert(!ce&&verify==map_list.continuing);
    *id=disk_id;reads++;strcpy(n,"b30");*d=saved_difficulty;return found;
}
static int main_get_solo_level_from_name(char const *n){return !strcmp(n,"b30")?4:NONE;}
static char const *main_get_solo_level_name(int level){assert(level==4);return "b30";}
static int cache_files_map_installed(char const *n){assert(!strcmp(n,"b30"));return installed;}
''' + functions + r'''
int main(void){
    short difficulty;
    int i;
    map_list.saved_profile=profile=7;
    found=installed=1;
    assert(map_coop_checkpoint(&difficulty)==NONE);
    map_list.hosting=1;
#define EXCLUDE(x) x=1; assert(map_coop_checkpoint(&difficulty)==NONE); x=0
    EXCLUDE(stubbs);EXCLUDE(split);EXCLUDE(forge);EXCLUDE(special);
    EXCLUDE(forerunner_map_mode);EXCLUDE(forerunner_infection_chooser);EXCLUDE(map_list.play_mode);
    profile=9;assert(map_coop_checkpoint(&difficulty)==NONE);profile=7;assert(!reads);
    found=0;assert(map_coop_checkpoint(&difficulty)==NONE);found=1;
    installed=0;assert(map_coop_checkpoint(&difficulty)==NONE);installed=1;
    saved_difficulty=4;assert(map_coop_checkpoint(&difficulty)==NONE);saved_difficulty=2;
    map_list.saved_level=map_coop_checkpoint(&difficulty);
    assert(map_list.saved_level==4&&difficulty==2&&map_stock_level(0)==4);
    i=reads;
    directory="other";assert(map_coop_checkpoint(&difficulty)==NONE);
    directory=NULL;assert(map_coop_checkpoint(&difficulty)==NONE);
    directory="";assert(map_coop_checkpoint(&difficulty)==NONE);
    assert(reads==i);
    directory="first";assert(map_coop_checkpoint(&difficulty)==4);
    map_list.continuing=1;
    disk_id=11;assert(map_coop_checkpoint(&difficulty)==NONE);
    disk_id=0;assert(map_coop_checkpoint(&difficulty)==4);
    map_list.continuing=0;disk_id=11;assert(map_coop_checkpoint(&difficulty)==4);
    assert(map_list.saved_checkpoint==11);
    for(i=0;i<10;i++)assert(map_stock_level(i+1)==i);
    map_list.saved_level=NONE;
    for(i=0;i<10;i++)assert(map_stock_level(i)==i);
    return 0;
}
''')


def test_host_difficulty_continue_and_fresh_start(tmp_path):
    menu = (ROOT / "port/linux/game/menu_functions.c").read_text()
    # Compile the same co-op branch used by left/right without the network
    # gametype editor or any unrelated rows.
    change = function(menu, "host_setup_change").split("case _host_row_game_type:", 1)[1]
    change = change[change.index("if (hosting_cooperative())"):change.index("return host_cycle_gametype(")]
    run_c(tmp_path, r'''
#include <assert.h>
#include <stddef.h>
#include <string.h>
typedef int boolean;
enum {NONE=-1,FALSE=0,TRUE=1,NUMBER_OF_GAME_DIFFICULTY_LEVELS=4};
#define PIN(n,a,b) ((n)<(a)?(a):((n)>(b)?(b):(n)))
struct network_game { struct { char name[16]; } map; short difficulty; };
static struct network_game game={{"b30"},3};
static struct { int saved_level, saved_difficulty, fresh_difficulty, continuing; char saved_ce[16]; } map_list;
static int map_coop_read_checkpoint(char *n,short *d,const char *ce){*d=1;return !strcmp(ce,"test@ce");}
#ifndef _WIN32
#include <strings.h>
#define _stricmp strcasecmp
#endif
static int selected=3, disk_level=4, disk_difficulty=1, failed;
static int hosting_cooperative(void){return TRUE;}
static short main_get_difficulty(void){return selected;}
static void main_set_difficulty(short value){selected=value;}
static void *global_network_game_server_get(void){return &game;}
static struct network_game const *network_game_server_get_game(void *p){return p;}
static void network_game_server_port_set_cooperative(void *p,short d){assert(p==&game);game.difficulty=d;}
static boolean game_cooperative(struct network_game const *p){return p==&game;}
static short main_get_solo_level_from_name(char const *n){return !strcmp(n,"b30")?4:2;}
static short map_coop_checkpoint(short *d){*d=disk_difficulty;return disk_level;}
static void display_error_text_deferred(wchar_t const *s,int i){failed++;}
static boolean campaign_fail(void){return FALSE;}
''' + function(menu,"map_coop_start_valid") + "\n" + function(menu, "host_step") + r'''
static int move(short direction){
''' + change + r'''
    return FALSE;
}
int main(void){
    map_list.saved_level=NONE;
    assert(move(0)&&!map_list.continuing&&game.difficulty==3);
    assert(move(1)&&!map_list.continuing&&game.difficulty==0);
    map_list.saved_level=4;map_list.saved_difficulty=1;
    assert(move(-1)&&map_list.continuing&&selected==1&&game.difficulty==1);
    assert(map_coop_start_valid()&&!failed);
    disk_difficulty=2;assert(!map_coop_start_valid()&&failed==1);disk_difficulty=1;
    disk_level=NONE;assert(!map_coop_start_valid()&&failed==2);disk_level=4;
    strcpy(game.map.name,"b40");assert(!map_coop_start_valid()&&failed==3);
    assert(move(1)&&!map_list.continuing&&game.difficulty==0);
    assert(move(1)&&!map_list.continuing&&game.difficulty==1);
    assert(map_coop_start_valid()&&failed==3);
    strcpy(game.map.name,"b30");assert(move(1)&&move(1)&&move(1)&&map_list.continuing);
    assert(move(-1)&&!map_list.continuing&&game.difficulty==3);
    map_list.saved_level=NONE;strcpy(map_list.saved_ce,"test@ce");
    strcpy(game.map.name,"TEST@CE");
    assert(move(-1)&&game.difficulty==2);
    assert(move(0)&&map_list.continuing&&game.difficulty==1&&map_coop_start_valid());
    assert(move(0)&&!map_list.continuing&&game.difficulty==2&&selected==2);
    assert(move(1)&&game.difficulty==3);
    assert(move(1)&&map_list.continuing&&map_coop_start_valid());
    strcpy(game.map.name,"other@ce");assert(!map_coop_start_valid());
    return 0;
}
''')


def test_continue_swapped_starts_scoped_to_saved_section(tmp_path):
    source = (ROOT / "source/game/players.c").read_text()
    run_c(tmp_path, r'''
#include <assert.h>
#include <string.h>
#define NONE (-1)
#define NUMBEROF(a) (sizeof(a)/sizeof(*a))
#define NETWORK_GAME_MAXIMUM_PLAYER_COUNT 4
#define DATUM_INDEX_TO_ABSOLUTE_INDEX(i) ((i)&65535)
#define csmemset memset
#define _object_mask_biped 1
#define _object_mask_vehicle 2
#define _object_dead_bit 0
#define TEST_FLAG(v,b) ((v)&(1<<(b)))
#define arctangent(y,x) (x)
#define error(...) ((void)0)
typedef int boolean;
struct point {float x;};
struct player_starting_location {struct point position; float facing;};
struct unit_datum {int definition_index; struct {short parent_seat_index;} unit;struct {int parent_object_index,damage_flags;struct point position; struct {float i,j;} forward;} object;};
struct player_datum {int quit_out_of_game,unit_index,team_index;struct {int deaths;} statistics;
 struct {int machine_index,controller_index;} network_player_data;};
struct data_iterator {int datum_index;};
static struct player_datum p[2];
static struct unit_datum saved[4];
static struct {struct {struct {int count;} seats;} unit;} definition;
static int occupied,refuse,entered,deleted;
#define unit_definition_get(i) (&definition)
#define object_get_origin(i,p) (*(p)=saved[i].object.position)
#define unit_seat_filled(v,s) (occupied)
#define network_player_detach_unit(i) (p[i].unit_index=NONE)
#define object_delete(i) (deleted++)
static int unit_enter_seat(long i,long v,short s){
 assert(v==3-(i-100) && s==1);
 entered++;
 return !refuse;
}
static int current_bsp=2,movie,spawns;
static struct player_datum *data_iterator_next(struct data_iterator *it){
 return ++it->datum_index<2 ? &p[it->datum_index] : 0;
}
#define data_iterator_new(it,data) ((it)->datum_index=-1)
#define global_structure_bsp_index_get() current_bsp
#define cinematic_in_progress() movie
#define object_try_and_get_and_verify_type(i,mask) (&saved[i])
#define players_coop_unit_grounded(i) 1
#define scenario_leaf_index_from_point(p) 1
#define player_position_switches_bsp(p) 0
static void player_spawn_at_location(long i,struct player_starting_location const *s){
 assert(p[i].unit_index==NONE && s->position.x==11-i && s->facing==3-i);
 p[i].unit_index=100+i;spawns++;
}
''' + function(source,"players_coop_continue_starts") + r'''
static int flying;
static void swap(void){
 int i;
 for(i=0;i<2;i++){
  saved[i].object.position.x=10+i;saved[i].object.forward.i=2+i;
  saved[i].object.parent_object_index=flying?2+i:NONE;
  saved[i].unit.parent_seat_index=1;
  p[i].network_player_data.machine_index=i;p[i].team_index=1;p[i].unit_index=i;
 }
 players_coop_continue_starts(1);
 for(i=0;i<2;i++){p[i].network_player_data.machine_index=1-i;p[i].unit_index=NONE;}
}
int main(void){
 swap();players_coop_continue_starts(0);assert(spawns==2);
 p[0].unit_index=p[1].unit_index=NONE;players_coop_continue_starts(0);assert(spawns==2);
 swap();current_bsp=3;players_coop_continue_starts(0);current_bsp=2;
 swap();p[0].unit_index=1;players_coop_continue_starts(0);
 swap();p[0].team_index=2;p[1].network_player_data.machine_index=3;players_coop_continue_starts(0);
 swap();p[0].network_player_data.controller_index=1;p[1].statistics.deaths=1;players_coop_continue_starts(0);
 assert(spawns==2);
 p[0].network_player_data.controller_index=p[1].statistics.deaths=0;
 movie=1;swap();players_coop_continue_starts(0);assert(spawns==2);
 flying=1;definition.unit.seats.count=1;
 swap();players_coop_continue_starts(0);assert(spawns==2);
 definition.unit.seats.count=2;occupied=1;
 swap();players_coop_continue_starts(0);assert(spawns==2);
 occupied=0;saved[2].object.damage_flags=saved[3].object.damage_flags=1;
 swap();players_coop_continue_starts(0);assert(spawns==2);
 saved[2].object.damage_flags=saved[3].object.damage_flags=0;refuse=1;
 swap();players_coop_continue_starts(0);assert(spawns==4 && entered==2 && deleted==2);
 assert(p[0].unit_index==NONE && p[1].unit_index==NONE);
 refuse=0;swap();players_coop_continue_starts(0);assert(spawns==6 && entered==4 && deleted==2);
 return 0;
}
''')


def test_continue_is_scoped_to_this_listen_host(tmp_path):
    families = (ROOT / "port/linux/game/map_families.c").read_text()
    table = families.index("static struct", families.index("/* ---------- globals"))
    table = families[table:families.index("};", table)+2]
    source = (ROOT / "port/linux/game/network_coop.c").read_text()
    run_c(tmp_path, r'''
#include <assert.h>
#include <stddef.h>
#include <string.h>
#define HALO_HOST_CAMPAIGN_SAVE
typedef int boolean;
enum {NONE=-1,TRUE=1,FALSE=0,_error_silent=2};
static unsigned long coop_selected_checkpoint;
static int coop_continue_requested,coop_allow_profile_save,coop_reading_profile;
static long coop_continue_profile=NONE;
static boolean coop_profile_claimed;
static boolean coop_restore_failed;
static char coop_profile_directory[256];
static const char *directory="profile-a";
static boolean player_ui_get_path_to_local_player_profile_directory(short slot,char *out){
    assert(!slot);
    if(!directory)return FALSE;
    strcpy(out,directory);
    return TRUE;
}
static int profile=1,host=1,dedicated,stubbs,extraction,firefight,authored,forge,local;
static int reading=1,loads,restores,notes,writes,errors;
struct network_game {struct {char name[16];} map;};
static struct network_game game={{"b30"}};
static int coop_host(void){return host;}
static int halo_server_mode(void){return dedicated;}
static int stubbs_mode_active(void){return stubbs;}
static int extraction_owns_map(void){return extraction;}
static int coop_enemies_firefight_active(void){return firefight;}
static int coop_enemies_authored_round(void){return authored;}
static int network_game_is_splitscreen_local(void){return local;}
static int network_game_forge_hosting(void){return forge;}
static struct network_game *network_game_get_game(void){return &game;}
static int main_get_solo_level_from_name(char const *n){return !strcmp(n,"b30")?4:NONE;}
static int player_ui_get_active_player_profile_index(int slot){return profile;}
#define HALO_CUSTOM_EDITION
#include <stdio.h>
#ifndef _WIN32
#include <strings.h>
#define _stricmp strcasecmp
#endif
enum {_map_family_xbox, _map_family_custom_edition, _map_family_md, _map_family_pc,
      _map_family_pack, NUMBER_OF_MAP_FAMILIES};
static int map_pack_id_valid(const char *s,long n){return n>0;}
static char coop_ce_checkpoint[16];
''' + table + "\n" + function(families,"map_family_parse") + r'''
static int scene_baseline;
static void host_send_device_groups(boolean named,boolean capture){
    assert(!named && capture && coop_reading_profile);
    if(scene_baseline==2)scene_baseline=3;
    else {assert(scene_baseline==4);scene_baseline=0;}
}
static void host_send_object_transforms(boolean capture){
    assert(capture && coop_reading_profile && !scene_baseline);scene_baseline=1;
}
static void host_send_device_states(boolean named,boolean capture){
    assert(!named && capture && coop_reading_profile && scene_baseline==1);scene_baseline=2;
}
static int game_state_port_coop_load(const char *ce,unsigned long const *expected){assert(coop_reading_profile&&expected&&*expected==coop_selected_checkpoint);
    assert(scene_baseline==3);scene_baseline=reading?4:0;
    assert(ce?!strcmp(ce,"test@ce"):strcmp(game.map.name,"test@ce"));loads++;return reading;}
static void players_coop_continue_starts(int capture){assert(!capture&&!coop_reading_profile&&restores==1&&!notes);}
static int game_time_get(void){return 132;}
static void network_coop_reverted(long tick){assert(tick==132&&!scene_baseline);restores++;}
static void players_coop_restore_progress(boolean fresh){assert(fresh&&restores==1&&!notes);}
static void players_note_checkpoint(void){assert(restores==1);notes++;}
static int change_on_save;
static void game_state_save(void){
    assert(!coop_allow_profile_save&&notes==1);writes++;
    if(change_on_save)directory="profile-b";
}
#include <wchar.h>
static wchar_t const *notice;
static void hud_print_message(int player,wchar_t const *text){assert(!player&&text[0]);notice=text;errors++;}
static void error(int kind,const char *format,...){}
''' + function(source,"coop_bind_profile") + "\n" + function(source,"coop_profile_matches") + "\n" + function(source,"network_coop_profile_can_credit") + "\n" + function(source,"network_coop_continue_request") + "\n" + function(source,"network_coop_host_selected") + "\n" + function(source,"network_coop_game_started") + r'''
int main(void){
#define START() network_coop_continue_request(TRUE); network_coop_game_started()
#define EXCLUDE(x) x=1; START(); assert(!coop_allow_profile_save&&!coop_continue_requested&&!loads); x=0
    EXCLUDE(dedicated);EXCLUDE(stubbs);EXCLUDE(firefight);EXCLUDE(extraction);EXCLUDE(authored);
    EXCLUDE(forge);EXCLUDE(local);
    host=0;START();assert(!coop_allow_profile_save&&!loads);host=1;
    assert(!errors);
    profile=NONE;START();assert(!coop_allow_profile_save&&!loads&&errors==1&&wcsstr(notice,L"host profile"));profile=1;
    strcpy(game.map.name,"custom");START();assert(!coop_allow_profile_save&&!loads&&errors==2&&wcsstr(notice,L"campaign map"));
    errors=0;
    strcpy(game.map.name,"b30");network_coop_continue_request(TRUE);profile=4;network_coop_game_started();
    assert(errors==1&&!coop_allow_profile_save&&!loads&&wcsstr(notice,L"host profile"));
    reading=0;START();assert(errors==2&&loads==1&&!coop_allow_profile_save&&!writes&&wcsstr(notice,L"map version"));
    /* After a rejected image the fallback session can still advance.
       An automatic restart must not silently unlock the saved slot. */
    network_coop_game_started();assert(!coop_allow_profile_save&&loads==1&&!writes);
    reading=1;START();assert(loads==2&&restores==1&&writes==1&&coop_allow_profile_save);
    assert(coop_continue_profile==4&&!coop_continue_requested&&coop_profile_matches());
    directory="profile-b";assert(!coop_profile_matches());
    assert(!network_coop_profile_can_credit(0)&&network_coop_profile_can_credit(1));
    host=0;assert(network_coop_profile_can_credit(0));host=1;
    network_coop_game_started();assert(!coop_allow_profile_save&&!network_coop_profile_can_credit(0));
    network_coop_game_started();assert(!coop_allow_profile_save&&!network_coop_profile_can_credit(0));
    directory="profile-a";network_coop_game_started();
    assert(coop_allow_profile_save&&network_coop_profile_can_credit(0));
    directory=NULL;assert(!coop_profile_matches());
    directory="profile-a";assert(coop_profile_matches());
    network_coop_continue_request(TRUE);directory="profile-b";network_coop_game_started();
    assert(errors==3&&!coop_allow_profile_save&&loads==2&&writes==1);
    directory=NULL;network_coop_game_started();assert(!coop_allow_profile_save);
    directory="profile-a";
    /* Returning to the original directory cannot authorize a fresh fallback. */
    network_coop_game_started();assert(loads==2&&writes==1&&!coop_allow_profile_save);
    network_coop_continue_request(TRUE);network_coop_continue_request(FALSE);
    network_coop_game_started();assert(loads==2&&writes==1);
    notes=restores=0;change_on_save=1;START();
    assert(loads==3&&writes==2&&!coop_allow_profile_save&&!coop_profile_matches());
    network_coop_continue_request(FALSE);network_coop_game_started();
    assert(coop_allow_profile_save&&network_coop_profile_can_credit(0)&&coop_profile_matches());
    notes=restores=0;change_on_save=0;
    strcpy(game.map.name,"test@pc");START();assert(!coop_allow_profile_save&&loads==3);
    strcpy(game.map.name,"test@cex");START();assert(!coop_allow_profile_save&&loads==3);
    strcpy(game.map.name,"test@ce");network_coop_game_started();
    assert(!coop_allow_profile_save&&loads==3);
    START();
    assert(loads==4&&coop_allow_profile_save&&!strcmp(coop_ce_checkpoint,"test@ce"));
    reading=0;START();assert(!coop_allow_profile_save&&loads==5);
    strcpy(game.map.name,"next@ce");network_coop_game_started();
    assert(!coop_allow_profile_save&&loads==5);
    strcpy(game.map.name,"test@ce");reading=1;
    /* A missing directory at selection cannot hand credit or the next
       mission's checkpoint to whoever later occupies the profile slot. */
    directory=NULL;START();
    directory="profile-b";network_coop_game_started();
    assert(!coop_allow_profile_save&&!network_coop_profile_can_credit(0)&&loads==5);
    network_coop_continue_request(FALSE);network_coop_game_started();
    assert(coop_allow_profile_save&&network_coop_profile_can_credit(0));
    network_coop_continue_request(FALSE);directory=NULL;network_coop_game_started();
    directory="profile-a";network_coop_game_started();
    assert(!coop_allow_profile_save&&!network_coop_profile_can_credit(0));
    network_coop_continue_request(FALSE);profile=NONE;network_coop_game_started();
    profile=1;network_coop_game_started();
    assert(!coop_allow_profile_save&&!network_coop_profile_can_credit(0));
    /* Fresh setup binds before entering the lobby, even if the local
       profile slot is later recycled under the same numeric index. */
    directory="profile-a";network_coop_host_selected(TRUE,FALSE,123);
    directory="profile-b";network_coop_game_started();
    assert(!coop_allow_profile_save&&!network_coop_profile_can_credit(0));
    strcpy(game.map.name,"b30");network_coop_game_started();
    assert(!coop_allow_profile_save&&!network_coop_profile_can_credit(0));
    network_coop_host_selected(TRUE,FALSE,123);network_coop_game_started();
    assert(coop_allow_profile_save&&network_coop_profile_can_credit(0)&&loads==5);
    profile=NONE;network_coop_host_selected(TRUE,FALSE,123);
    profile=1;network_coop_game_started();
    assert(!coop_allow_profile_save&&!network_coop_profile_can_credit(0));
    network_coop_host_selected(FALSE,TRUE,123);
    assert(!coop_continue_requested&&!coop_profile_claimed);
    local=1;network_coop_host_selected(TRUE,FALSE,123);assert(!coop_profile_claimed);
    local=0;network_coop_host_selected(TRUE,TRUE,123);
    assert(coop_continue_requested&&coop_profile_matches()&&coop_selected_checkpoint==123);
    return 0;
}
''')


def _faction_respawn_unit(fault=None):
    source = (ROOT / "source/game/players.c").read_text()
    actual = function((ROOT / "source/game/game_allegiance.c").read_text(),
                      "game_solo_teams_are_friendly")
    actual += "\n".join(function(source, name) for name in (
        "player_counts_for_wipe_recovery", "players_coop_live_body", "players_coop_teammate", "players_coop_unit_where", "players_coop_session_count",
        "players_coop_use_majority", "players_coop_near_count", "players_coop_respawn_unit",
        "players_coop_anchor_ready", "player_place_beside_other", "player_place_beside_teammate", "players_coop_respawn_beside",
        "players_respawn_network_coop", "players_checkpoint_position", "players_note_checkpoint",
        "players_coop_note_on_foot", "players_coop_room_to_spawn",
        "players_coop_regroup", "players_respawn_dead"))
    actual = (structure(source, "players_coop_progress") +
              "\nstatic struct players_coop_progress coop_progress, coop_checkpoint_progress;\n" +
              "\n".join(function(source, name) for name in (
                  "players_coop_restore_progress", "players_coop_regroup_enabled",
                  "players_coop_note_volume", "players_coop_ahead_of")) + "\n" +
              function((ROOT / "source/hs/hs_library_external.c").read_text(),
                       "hs_trigger_volume_test_objects") + "\n" + actual)
    if fault == "faction":
        actual = mutated(actual, "game_solo_teams_are_friendly(player->team_index, unit->object.owner_team_index)", "TRUE")
    elif fault == "batch":
        actual = actual.replace("tested[team]", "tested[0]").replace("safe_units[team]", "safe_units[0]")
    elif fault == "blocked-faction":
        actual = mutated(actual, "if (safe_unit_index == NONE)\n\t\t{\n\t\t\tresult = FALSE;\n\t\t\tcontinue;\n\t\t}",
                         "if (safe_unit_index == NONE) return FALSE;")
    elif fault == "ownership":
        actual = mutated(actual, "unit->unit.player_index == other_index &&", "TRUE &&")
    elif fault == "placement":
        actual = mutated(actual, "players_coop_teammate(player_index, other_index) && player_spawnable_beside(other)",
                         "other_index != player_index && player_spawnable_beside(other)")
    return r'''
#include <assert.h>
#include <string.h>
typedef int boolean;
typedef float real;
typedef struct {real x,y,z;} real_point3d;
#define TRUE 1
#define FALSE 0
#define NONE (-1)
#define FLAG(b) (1UL<<(b))
#define VALID_INDEX(i,n) ((i)>=0&&(i)<(n))
#define _object_mask_biped 1
enum {_object_dead_bit,_object_die_act_of_god_bit,_object_die_act_of_god_silent_bit,_object_die_act_of_god_no_statistics_bit};
#define NUMBER_OF_SOLO_CAMPAIGN_TEAMS 10
#define NETWORK_GAME_MAXIMUM_PLAYER_COUNT 16
#define COOP_MAJORITY_PLAYERS 5
#define COOP_MAJORITY_RADIUS 30.0f
#define COOP_RESPAWN_FALLBACK_TICKS 300
#define COOP_RESPAWN_CHECK_TICKS 15
#define COOP_LEVEL_START_TICKS 60
struct player_datum {long unit_index,team_index,local_player_index;boolean quit_out_of_game;struct {long deaths;} statistics;};
struct unit_datum {struct {real_point3d bounding_sphere_center;short owner_team_index;unsigned long damage_flags;} object;struct {long player_index;} unit;};
struct data_iterator {int next;long datum_index;};
static struct player_datum players[16];static struct unit_datum units[16];
static long handles[16],bodies[16],spawn_anchor[16],teleported_to[16],blocked_target=NONE;
static boolean safe[16],grounded[16],spawnable[16],hub,cinematic;
static int count,safe_checks,teleports,hub_spawns;
static long tick=1005,players_coop_spawn_beside_index=NONE;
#define DATUM_INDEX_TO_ABSOLUTE_INDEX(i) ((i)&65535)
#define csmemset memset
#define _game_connection_network_server 1
#define game_connection() 1
#define network_coop_active() TRUE
static short active_bsp=9;
#define global_structure_bsp_index_get() active_bsp
#define MAXIMUM_STRUCTURE_BSPS_PER_SCENARIO 16
#define MAXIMUM_TRIGGER_VOLUMES_PER_SCENARIO 256
#define BIT_VECTOR_SET_FLAG(bits,index,result) ((void)0)
#define error(level,format,index) assert(0)
static int tested;
static long object_list_get_first(long mask,long *ref){*ref=0;return count?bodies[0]:NONE;}
static long object_list_get_next(long mask,long *ref){++*ref;return *ref<count?bodies[*ref]:NONE;}
static int inside_mask;
static boolean scenario_trigger_volume_test_object(short volume,long object){
 tested++;return !!(inside_mask & (1<<(object&65535)));
}
#define scenario_uses_regional_gameplay(s) regional
#define coop_enemies_firefight_active() firefight
#define _object_mask_unit 1
#define coop_enemies_authored_round() FALSE
#define config_string(key) wipe_mode
static char const *wipe_mode = "regroup";
static boolean regional,firefight;
static struct {boolean all_dead;} globals,*players_globals=&globals;
#define COOP_DISEMBARK_TICKS 120
#define object_get_ultimate_parent(h) (h)
static struct {long spawnable_since[16],spawnable_owner[16],spawnable_body[16];
 long respawn_wait_since,ground_structure_bsp_index,ground_owner[16];
 boolean has_ground_position[16];real_point3d ground_positions[16];} players_coop_state;
static struct {boolean valid,has_position[16];long position_owner[16],structure_bsp_index;
 real_point3d positions[16];} players_checkpoint;
static void *player_data;
static struct player_datum *player_try_and_get(long h) {int i;for(i=0;i<count;i++)if(handles[i]==h)return &players[i];return NULL;}
static struct player_datum *player_get(long h) {struct player_datum *p=player_try_and_get(h);assert(p);return p;}
static struct unit_datum *object_try_and_get_and_verify_type(long h,int mask) {int i;assert(mask==1);for(i=0;i<count;i++)if(bodies[i]==h)return &units[i];return NULL;}
static struct unit_datum *object_get(long h) {struct unit_datum *u=object_try_and_get_and_verify_type(h,1);assert(u);return u;}
static void data_iterator_new(struct data_iterator *it,void *data) {(void)data;it->next=0;}
static struct player_datum *data_iterator_next(struct data_iterator *it) {if(it->next==count)return NULL;it->datum_index=handles[it->next];return &players[it->next++];}
static boolean game_team_is_enemy(short a,short b) {assert(a>=0&&a<10&&b>=0&&b<10);return (a==3)!=(b==3);}
static long game_time_get(void) {return tick;}
static boolean players_coop_unit_safe(long h) {safe_checks++;return safe[h&65535];}
static boolean players_coop_unit_grounded(long h) {return grounded[h&65535];}
static boolean players_coop_unit_spawnable(long h) {return spawnable[h&65535];}
static real distance_squared3d(real_point3d const *a,real_point3d const *b) {real x=a->x-b->x,y=a->y-b->y,z=a->z-b->z;return x*x+y*y+z*z;}
static long player_spawnable_beside(struct player_datum const *p) {return p->unit_index!=NONE&&spawnable[p->unit_index&65535]?p->unit_index:NONE;}
static boolean player_teleport_with_policy(long player,long anchor,real_point3d const *p,boolean coop_spawn) {
 assert(coop_spawn);
 int slot=(int)(player&65535);teleports++;teleported_to[slot]=anchor;
 if(anchor==blocked_target)return FALSE;object_get(players[slot].unit_index)->object.bounding_sphere_center=*p;return TRUE;
}
static boolean allocation_failed;
static void player_spawn(long h) {
 int i=(int)(h&65535);if(allocation_failed)return;spawn_anchor[i]=players_coop_spawn_beside_index;bodies[i]+=65536;
 players[i].unit_index=bodies[i];units[i].unit.player_index=h;units[i].object.owner_team_index=(short)players[i].team_index;
 units[i].object.damage_flags=0;
}
static int denied=NONE;
static boolean player_teleport(long player,long anchor,real_point3d const *position) {
 int i=player&65535;assert(anchor==NONE);
 if(i==denied)return FALSE;
 units[i].object.bounding_sphere_center=*position;return TRUE;
}
static boolean extraction_owns_map(void) {return hub;}
static void players_respawn_at_start(void) {int i;hub_spawns++;for(i=0;i<count;i++)if(players[i].unit_index==NONE&&!players[i].quit_out_of_game)player_spawn(handles[i]);}
static boolean cinematic_in_progress(void) {return cinematic;}
static boolean coop_enemies_firefight_can_spawn(long p) {(void)p;return TRUE;}
static boolean players_coop_waiting_to_start(long p) {(void)p;return FALSE;}
''' + actual + r'''
static void setup(int n) {
 int i;count=n;hub=cinematic=FALSE;safe_checks=teleports=hub_spawns=0;blocked_target=NONE;
 memset(players,0,sizeof(players));memset(units,0,sizeof(units));
 tick=1005;players_coop_state.respawn_wait_since=tick+1;players_coop_spawn_beside_index=NONE;
 for(i=0;i<n;i++){handles[i]=0x10000+i;bodies[i]=0x20000+i;players[i].unit_index=bodies[i];
  players[i].team_index=2;players[i].local_player_index=NONE;players[i].statistics.deaths=1;
  units[i].unit.player_index=handles[i];units[i].object.owner_team_index=2;
  units[i].object.bounding_sphere_center.x=(real)i;safe[i]=grounded[i]=spawnable[i]=TRUE;
  spawn_anchor[i]=teleported_to[i]=NONE;}
}
static void team(int i,int value) {players[i].team_index=value;units[i].object.owner_team_index=(short)value;}
int main(void) {
 int i;long anchor;
 setup(1);players_coop_note_on_foot();tick+=120;
 assert(players_coop_room_to_spawn());
 handles[0]+=65536;units[0].unit.player_index=handles[0];
 assert(!players_coop_room_to_spawn());
 players_coop_note_on_foot();tick+=119;assert(!players_coop_room_to_spawn());
 tick++;assert(players_coop_room_to_spawn());
 bodies[0]+=65536;players[0].unit_index=bodies[0];assert(!players_coop_room_to_spawn());
 players_coop_note_on_foot();tick+=120;assert(players_coop_room_to_spawn());
 units[0].object.damage_flags=FLAG(_object_die_act_of_god_bit);
 assert(!players_coop_room_to_spawn());players_note_checkpoint();assert(!players_checkpoint.valid);
 units[0].object.damage_flags=0;units[0].unit.player_index+=65536;
 players_note_checkpoint();assert(!players_checkpoint.valid);
 players_coop_note_on_foot();assert(!players_coop_room_to_spawn());
 memset(&players_coop_state,0,sizeof(players_coop_state));
 /* A ready ally must not authorize placement beside a newly arrived one. */
 setup(4);team(1,3);spawnable[0]=spawnable[3]=FALSE;
 players_coop_note_on_foot();tick+=120;spawnable[0]=spawnable[3]=TRUE;
 players_coop_note_on_foot();assert(players_coop_room_to_spawn());
 assert(player_place_beside_teammate(handles[3],TRUE)&&teleported_to[3]==bodies[2]);
 blocked_target=bodies[2];assert(!player_place_beside_teammate(handles[3],TRUE));
 assert(player_place_beside_teammate(handles[3],FALSE)&&teleported_to[3]==bodies[0]);
 active_bsp++;assert(!players_coop_room_to_spawn());active_bsp--;
 memset(&players_coop_state,0,sizeof(players_coop_state));
 /* ANY/ALL results remain native, even when a later object leads the team. */
 setup(3);players[0].local_player_index=0;wipe_mode="respawn";
 inside_mask=5;tested=0;assert(hs_trigger_volume_test_objects(1,0,FALSE)&&tested==1);
 wipe_mode="regroup";tested=0;assert(hs_trigger_volume_test_objects(1,0,FALSE)&&tested==3);
 assert(coop_progress.volume_rank[2]&&!coop_progress.volume_rank[1]);
 tick++;inside_mask=4;tested=0;assert(!hs_trigger_volume_test_objects(2,0,TRUE)&&tested==3);
 assert(players_coop_ahead_of(handles[2],handles[0]));
 tick++;players_coop_note_volume(1,bodies[0]); /* revisiting an older volume */
 assert(players_coop_ahead_of(handles[2],handles[0]));
 assert(!players_coop_ahead_of(handles[2]+65536,handles[0]));
 players_note_checkpoint();active_bsp=10;tick++;players_coop_note_volume(1,bodies[0]);
 assert(players_coop_ahead_of(handles[0],handles[2]));
 active_bsp=9;players_coop_restore_progress(FALSE);
 for(i=0;i<3;i++)players[i].unit_index=NONE;
 players_respawn_dead(TRUE);
 assert(teleported_to[0]==bodies[2]&&teleported_to[1]==bodies[2]);
 players_coop_restore_progress(TRUE);assert(players_coop_ahead_of(handles[0],handles[2]));
 /* A listen host in a later slot leads its own faction only. */
 setup(6);players[4].local_player_index=0;team(1,3);team(3,3);
 players_note_checkpoint();globals.all_dead=TRUE;
 for(i=0;i<6;i++)players[i].unit_index=NONE;
 players_respawn_dead(TRUE);
 assert(!globals.all_dead&&teleported_to[3]==bodies[1]);
 assert(teleported_to[0]==bodies[4]&&teleported_to[2]==bodies[4]&&teleported_to[5]==bodies[4]);
 /* A rejected host spot must not become a rally point. */
 setup(4);players[3].local_player_index=0;players_note_checkpoint();denied=3;
 for(i=0;i<4;i++)players[i].unit_index=NONE;
 players_respawn_dead(TRUE);denied=NONE;
 assert(teleported_to[3]==bodies[0]&&teleported_to[2]==bodies[0]);
 /* A survivor wins over the dead host. A blocked landing uses the player's own spot. */
 setup(3);players[0].local_player_index=0;players_note_checkpoint();
 players[0].unit_index=NONE;players_respawn_dead(TRUE);assert(teleported_to[0]==bodies[1]);
 setup(2);players_note_checkpoint();blocked_target=bodies[1];players[0].unit_index=NONE;
 units[0].object.bounding_sphere_center.x=99;players_respawn_dead(TRUE);
 assert(units[0].object.bounding_sphere_center.x==0);
 /* A replacement in the same absolute slot cannot inherit either position. */
 assert(!players_checkpoint_position(handles[0]+65536));
 players_checkpoint.structure_bsp_index=7;players_coop_state.ground_structure_bsp_index=9;
 players_coop_state.has_ground_position[0]=TRUE;players_coop_state.ground_owner[0]=handles[0];
 assert(players_checkpoint_position(handles[0])&&!players_checkpoint_position(handles[0]+65536));
 for(i=0;i<5;i++){
  setup(2);players_note_checkpoint();players[0].unit_index=players[1].unit_index=NONE;
  hub=i==0;regional=i==1;firefight=i==2;wipe_mode=i==3?"respawn":"regroup";
  players_respawn_dead(i!=4);assert(!teleports);
 }
 /* Failed wipe placement must retry while only stale bodies remain. */
 setup(2);firefight=TRUE;globals.all_dead=TRUE;allocation_failed=TRUE;
 players[0].unit_index=NONE;players[1].quit_out_of_game=TRUE;
 players_respawn_dead(TRUE);assert(globals.all_dead);
 players[1].quit_out_of_game=FALSE;units[1].object.damage_flags=FLAG(_object_dead_bit);
 players_respawn_dead(TRUE);assert(globals.all_dead);
 units[1].object.damage_flags=0;units[1].unit.player_index+=65536;
 players_respawn_dead(TRUE);assert(globals.all_dead);
 players[1].unit_index+=65536;
 players_respawn_dead(TRUE);assert(globals.all_dead);
 allocation_failed=FALSE;players_respawn_dead(TRUE);assert(!globals.all_dead);
 firefight=FALSE;assert(player_counts_for_wipe_recovery(handles[1],&players[1]));
 /* Mixed factions use independent anchors, reusing a search within each batch. */
 setup(6);players[0].unit_index=players[3].unit_index=players[5].unit_index=NONE;
 team(1,3);team(3,3);team(4,3);players[1].local_player_index=0;
 assert(players_respawn_network_coop(FALSE));
 assert(spawn_anchor[0]==bodies[2]&&spawn_anchor[5]==bodies[2]&&spawn_anchor[3]==bodies[1]);
 assert(safe_checks==2&&!players_coop_state.respawn_wait_since);
 /* One faction with no survivors cannot prevent another from returning. */
 setup(4);team(1,3);team(2,3);team(3,3);players[0].unit_index=players[3].unit_index=NONE;
 assert(!players_respawn_network_coop(FALSE));assert(players[0].unit_index==NONE&&players[3].unit_index!=NONE);
 /* Search/placement must reject stale ownership, death requests and teams. */
 setup(3);players[0].unit_index=NONE;players[1].quit_out_of_game=TRUE;
 units[2].unit.player_index=handles[1];assert(players_coop_respawn_unit(handles[0])==NONE);
 units[2].unit.player_index=handles[2];
 for(i=0;i<4;i++){units[2].object.damage_flags=FLAG(i);assert(players_coop_respawn_unit(handles[0])==NONE);}
 units[2].object.damage_flags=0;players[0].team_index=0x10002;
 assert(players_coop_respawn_unit(handles[0])==NONE);
 players[0].team_index=2;assert(players_coop_respawn_unit(handles[0])==bodies[2]);
 /* An unsafe ally waits; a safe enemy never bypasses the native delay. */
 setup(3);players[0].unit_index=NONE;team(1,3);safe[2]=FALSE;
 assert(players_coop_respawn_unit(handles[0])==NONE);tick+=COOP_RESPAWN_FALLBACK_TICKS;
 assert(players_coop_respawn_unit(handles[0])==bodies[2]);
 /* Majority choice considers only the requesting faction's roster/group. */
 setup(8);players[0].unit_index=NONE;team(7,3);players[7].local_player_index=0;
 units[4].object.bounding_sphere_center.x=100;units[5].object.bounding_sphere_center.x=101;
 units[6].object.bounding_sphere_center.x=300;safe[1]=FALSE;
 assert(players_coop_respawn_unit(handles[0])==bodies[2]);
 for(i=1;i<7;i++)safe[i]=FALSE;
 assert(players_coop_respawn_unit(handles[0])==NONE);tick+=COOP_RESPAWN_FALLBACK_TICKS;
 assert(players_coop_respawn_unit(handles[0])==bodies[1]);
 /* Failed placement retries friendly bodies, never a hostile nearest player. */
 setup(4);team(1,3);blocked_target=bodies[2];
 assert(!players_coop_respawn_beside(handles[0],bodies[1])&&!teleports);
 assert(players_coop_respawn_beside(handles[0],bodies[2])&&teleported_to[0]==bodies[3]);
 /* Stranded-player anchor searches use the same ownership/allegiance filter. */
 assert(players_coop_unit_where(handles[0],players_coop_unit_grounded)==bodies[2]);
 /* Classic allied co-op keeps host preference and one anchor search per batch. */
 setup(4);players[0].unit_index=players[3].unit_index=NONE;players[2].local_player_index=0;
 assert(players_respawn_network_coop(FALSE));anchor=bodies[2];
 assert(spawn_anchor[0]==anchor&&spawn_anchor[3]==anchor&&safe_checks==2);
 /* Extraction retains authored hub spawning without teammate anchoring. */
 setup(3);players[0].unit_index=NONE;team(1,3);hub=TRUE;
 assert(players_respawn_network_coop(FALSE)&&hub_spawns==1&&spawn_anchor[0]==NONE&&!safe_checks);
 return 0;
}
'''


def test_faction_respawn_and_placement(tmp_path):
    run_c(tmp_path, _faction_respawn_unit())


@pytest.mark.parametrize("fault", ["faction", "batch", "blocked-faction", "ownership", "placement"])
def test_faction_respawn_negative_controls(tmp_path, fault):
    with pytest.raises(subprocess.CalledProcessError):
        run_c(tmp_path, _faction_respawn_unit(fault))


def test_host_checkpoint_sends_loaded_peers_fresh_objects(tmp_path):
    actual = function((ROOT / "port/linux/game/network_objects.c").read_text(),
                      "network_objects_host_reverted")
    run_c(tmp_path, r'''
#include <assert.h>
typedef int boolean;
#define TRUE 1
#define NONE -1
#define HALO_PORT_MAXIMUM_NETWORK_MACHINES 4
#define NUMBEROF(a) (sizeof(a)/sizeof((a)[0]))
#define _game_connection_network_server 2
static int connection=2,coop=1,calls;
static struct {long time;} objects_host_machines[4]={{55},{55},{NONE},{55}};
static int game_connection(void){return connection;}
static int network_coop_active(void){return coop;}
static short distributed_client_machines(long *ids,short size){
 assert(size==4);ids[0]=1;ids[1]=2;ids[2]=-1;ids[3]=4;return 4;
}
static void network_objects_client_asked(long machine,boolean again){
 assert(machine==1 && again && objects_host_machines[machine].time==NONE);
 objects_host_machines[machine].time=60;calls++;
}
''' + actual + r'''
int main(void){
 connection=1;network_objects_host_reverted();assert(!calls);
 connection=2;coop=0;network_objects_host_reverted();assert(!calls);
 coop=1;network_objects_host_reverted();assert(calls==1);
 assert(objects_host_machines[0].time==55 && objects_host_machines[3].time==55);
 assert(objects_host_machines[2].time==NONE); /* Still loading: normal ready handshake. */
 network_objects_host_reverted();assert(calls==2); /* Another host restore, even recently. */
 return 0;
}
''')


def test_restore_current_roster_and_machine_ownership(tmp_path):
    actual = function((ROOT / "port/linux/game/network_coop.c").read_text(),
                      "network_coop_restore_players")
    valid = function((ROOT / "source/networking/network_game_manager.c").read_text(),
                     "network_player_is_valid")
    run_c(tmp_path, r'''
#include <assert.h>
#include <string.h>
typedef int boolean;
typedef unsigned char byte;
#define TRUE 1
#define FALSE 0
#define NONE -1
#define MAXIMUM_LOCAL_PLAYERS 4
#define HALO_PORT_MAXIMUM_NETWORK_MACHINES 4
#define MAXIMUM_NETWORK_MACHINE_COUNT 4
#define HALO_PORT_MAXIMUM_NETWORK_PLAYERS 8
#define DATUM_INDEX_TO_ABSOLUTE_INDEX(i) ((i)&65535)
#define csmemset memset
#define csmemcpy memcpy
#define _error_silent 0
static int repaired_scores;
static void coop_rebind_statistics(long slot,long old,long current) {
 if(old!=NONE && current!=NONE && (old&65535)==slot && (current&65535)==slot) repaired_scores++;
}
struct network_player {short name[12];int machine_index,controller_index,player_list_index;};
struct player_datum {int identifier;short name[12];int local_player_index,unit_index,quit_out_of_game,quit_out_of_game_time;struct network_player network_player_data;};
struct network_game {struct network_player players[8];};
struct data_iterator {int datum_index,next;};
static struct player_datum players[8];
static struct {int valid;} data={1},*player_data=&data;
static struct network_game game;
static long machines[4][4],locals[4];
static int hosting=1,spawned,deleted,errors;
static int coop_host(void){return hosting;}
static struct network_game *network_game_get_game(void){return &game;}
static long *machine_get_player_list(int m){assert(m>=0 && m<4);return machines[m];}
static int network_game_player_is_local(struct network_player *p){return p->machine_index==0;}
static void local_player_set_player_index(int local,long index){
 if(locals[local]!=NONE)players[locals[local]&65535].local_player_index=NONE;
 locals[local]=index;if(index!=NONE)players[index&65535].local_player_index=local;
}
static void data_iterator_new(struct data_iterator *it,void *d){it->next=0;}
static struct player_datum *data_iterator_next(struct data_iterator *it){
 while(it->next<8){int i=it->next++;if(players[i].identifier){it->datum_index=(players[i].identifier<<16)|i;return &players[i];}}return 0;
}
static struct player_datum *distributed_player(short i){return players[i].identifier?&players[i]:0;}
static long distributed_player_from_byte(byte i){return (players[i].identifier<<16)|i;}
static void network_player_detach_unit(long i){players[i&65535].unit_index=NONE;}
#define HALO_HOST_CAMPAIGN_SAVE
static int coop_reading_profile=1,captures,releases;
static long released=NONE;
static void players_coop_continue_starts(int capture){assert(capture);captures++;}
static void unit_exit_seat_end_without_placement(long i){
 assert(coop_reading_profile && players[i-10].unit_index==NONE && released==NONE);
 released=i;releases++;
}
static void object_delete(long i){
 assert(i==11 || i==14 || i==15 || i==17);
 assert(released==(coop_reading_profile?i:NONE));
 released=NONE;deleted++;
}
static int network_game_spawn_player(struct network_player *n){
 struct player_datum *p=&players[n->player_list_index];int i;
 assert(!p->identifier || (p->quit_out_of_game && p->unit_index==NONE));
 memset(p,0,sizeof(*p));p->identifier=2;p->unit_index=NONE;p->local_player_index=NONE;
 p->network_player_data=*n;p->quit_out_of_game_time=NONE;spawned++;
 for(i=0;i<4;i++)if(machines[n->machine_index][i]==NONE){machines[n->machine_index][i]=distributed_player_from_byte((byte)n->player_list_index);return 1;}
 assert(0);return 0;
}
static void error(int level,const char *text,...){errors++;}
''' + valid + actual + r'''
int main(void){
 struct player_datum before[8];long old_machines[4][4];int i,m,c;
 memset(&game,255,sizeof(game));memset(machines,255,sizeof(machines));memset(locals,255,sizeof(locals));
 for(i=0;i<8;i++)if(i!=2 && i!=6){
  players[i].identifier=1;players[i].unit_index=10+i;players[i].local_player_index=NONE;
  players[i].network_player_data.machine_index=i==3?0:i==0?0:1;
  players[i].network_player_data.controller_index=i==3?1:0;
  players[i].network_player_data.player_list_index=i;
 }
 locals[0]=65536;locals[1]=65539;players[0].local_player_index=0;players[3].local_player_index=1;
 game.players[0]=players[0].network_player_data;game.players[3]=players[3].network_player_data;
 game.players[0].name[0]='H';game.players[3].name[0]='L';
 game.players[2].machine_index=2;game.players[2].controller_index=0;game.players[2].player_list_index=2;
 game.players[4].machine_index=3;game.players[4].controller_index=0;game.players[4].player_list_index=4;
 /* Invalid membership must not index machine/controller tables or claim a slot. */
 game.players[5].machine_index=4;game.players[5].controller_index=0;game.players[5].player_list_index=5;
 game.players[7].machine_index=1;game.players[7].controller_index=4;game.players[7].player_list_index=7;
 /* Live membership is not saved. Two local players occupy a machine in
    join order, not necessarily in controller order. */
 machines[0][0]=65539;machines[0][1]=65536;
 machines[1][0]=65537;machines[2][0]=131074;machines[3][0]=131076;
 memcpy(before,players,sizeof(players));memcpy(old_machines,machines,sizeof(machines));
 hosting=0;network_coop_restore_players();
 assert(!memcmp(before,players,sizeof(players)) && !memcmp(old_machines,machines,sizeof(machines)));
 hosting=1;player_data->valid=0;network_coop_restore_players();assert(!spawned && !deleted);
 player_data->valid=1;network_coop_restore_players();
 assert(spawned==2 && deleted==4 && !errors);
 assert(repaired_scores==2);
 assert(captures==1 && releases==4);
 coop_reading_profile=0;
 assert(players[0].unit_index==10 && players[3].unit_index==13);
 assert(players[0].name[0]=='H' && players[3].name[0]=='L');
 assert(locals[0]==65536 && locals[1]==65539 && locals[2]==NONE && locals[3]==NONE);
 assert(machines[0][0]==65539 && machines[0][1]==65536);
 assert(machines[2][0]==131074 && machines[3][0]==131076);
 assert(players[1].quit_out_of_game && players[1].unit_index==NONE);
 assert(players[2].network_player_data.machine_index==2 && !players[2].quit_out_of_game);
 assert(players[4].network_player_data.machine_index==3 && !players[4].quit_out_of_game);
 for(m=0;m<4;m++)for(c=0;c<4;c++)if(machines[m][c]!=NONE){
  struct player_datum *p=&players[machines[m][c]&65535];assert(!p->quit_out_of_game && p->network_player_data.machine_index==m);
 }
 network_coop_restore_players();assert(spawned==2 && deleted==4 && !errors);
 /* A guest reused the exact same machine, controller, name and slot.
    A manual load must not hand them the departed player's saved unit. */
 players[1]=before[1];game.players[1]=players[1].network_player_data;
 machines[1][0]=131073;
 network_coop_restore_players();
 assert(spawned==3 && deleted==5 && !errors);
 assert(players[1].unit_index==NONE && players[1].identifier==2 && machines[1][0]==131073);
 assert(players[0].unit_index==10 && players[3].unit_index==13);
 network_coop_restore_players();assert(spawned==3 && deleted==5 && !errors);
 assert(captures==1 && releases==4);
 return 0;
}
''')


def test_dead_client_units_request_bounded_authoritative_recreation(tmp_path):
    source = (ROOT / "port/linux/game/network_objects.c").read_text()
    actual = "\n".join(function(source, name) for name in (
        "distributed_client_request_objects", "network_objects_expect_live_unit",
        "distributed_client_reuses_object"))
    run_c(tmp_path, r'''
#include <assert.h>
typedef int boolean;
#define TRUE 1
#define FALSE 0
#define NONE -1
#define TEST_FLAG(v,b) ((v)&(1u<<(b)))
#define MIN(a,b) ((a)<(b)?(a):(b))
#define CLIENT_RETRY_MAXIMUM_TICKS 120
enum {_object_dead_bit=0,_distributed_object_dead_bit=1,_object_mask_unit=3};
struct object_datum {long definition_index;struct {int type;unsigned damage_flags;} object;};
struct distributed_object_change {long object_index,definition_index;unsigned flags;};
static struct object_datum object={7,{0,1}};
static int client=1,coop=1,known=1,now=10;
static int objects_client_failed_time=NONE,objects_client_ready_time=NONE;
static int objects_client_ready_interval,objects_client_retry_ticks=3;
static int objects_client_ask_again,objects_client_synchronized=1;
static int game_time_get(void){return now;}
static int network_game_distributed_client(void){return client;}
static int network_coop_active(void){return coop;}
static int network_objects_client_has(long id){return known && id==55;}
static struct object_datum *object_try_and_get_and_verify_type(long id,int mask){return id==55 && TEST_FLAG(mask,object.object.type)?&object:0;}
''' + actual + r'''
int main(void){
 struct distributed_object_change host={55,7,0};int i;
 client=0;network_objects_expect_live_unit(55);assert(!objects_client_ask_again);
 client=1;coop=0;network_objects_expect_live_unit(55);assert(!objects_client_ask_again);
 assert(distributed_client_reuses_object(55,&object,&host,TRUE));
 coop=1;known=0;network_objects_expect_live_unit(55);assert(!objects_client_ask_again);
 known=1;network_objects_expect_live_unit(NONE);assert(!objects_client_ask_again);
 object.object.damage_flags=0;network_objects_expect_live_unit(55);assert(!objects_client_ask_again);
 assert(distributed_client_reuses_object(55,&object,&host,TRUE));
 object.object.damage_flags=1;network_objects_expect_live_unit(55);
 assert(objects_client_ask_again && !objects_client_synchronized);
 assert(objects_client_failed_time==10 && objects_client_ready_interval==3 && objects_client_retry_ticks==6);
 assert(!distributed_client_reuses_object(55,&object,&host,TRUE));
 assert(distributed_client_reuses_object(55,&object,&host,FALSE)); /* This epoch's corpse stays dead. */
 now=11;network_objects_expect_live_unit(55);assert(objects_client_retry_ticks==6); /* One pending request. */
 host.flags=2;assert(distributed_client_reuses_object(55,&object,&host,TRUE)); /* Host still says dead. */
 assert(!distributed_client_reuses_object(54,&object,&host,TRUE));
 host.definition_index=8;assert(!distributed_client_reuses_object(55,&object,&host,TRUE));
 host.definition_index=7;host.flags=0;object.object.type=2;
 assert(distributed_client_reuses_object(55,&object,&host,TRUE)); /* Items are unaffected. */
 object.object.type=0;
 for(i=0;i<12;i++){now+=200;objects_client_ready_time=now;now++;network_objects_expect_live_unit(55);}
 assert(objects_client_retry_ticks==CLIENT_RETRY_MAXIMUM_TICKS);
 assert(objects_client_ready_interval<=CLIENT_RETRY_MAXIMUM_TICKS);
 return 0;
}
''')


def test_no_variant_fallback_prefers_free_start_in_active_bsp(tmp_path):
    source = (ROOT / "source/game/players.c").read_text()
    body = function(source, "find_best_starting_location_index")
    fallback = body[body.index("if (best_starting_location_index == NONE && !game_engine_running()"):]
    run_c(tmp_path, r"""
#include <assert.h>
#include <stddef.h>
#define NONE -1
#define TRUE 1
#define FALSE 0
#define PIN(n,a,b) (n)
#define real_random_range(a,b) 0.0f
#define game_engine_running() 0
#define extraction_owns_map() extraction
typedef int boolean;
typedef float real;
typedef struct {real x;} real_point3d;
struct player_starting_location {real_point3d position; int active;};
struct player_datum {long unit_index;};
struct data_iterator {int datum_index;};
static struct player_starting_location starts[] = {{{1},1}, {{5},0}, {{4},1}};
static struct player_datum players[] = {{0},{1}};
static int extraction;
#define data_iterator_new(it,data) ((it)->datum_index=-1)
#define data_iterator_next(it) (++(it)->datum_index < 2 ? &players[(it)->datum_index] : NULL)
#define player_get_starting_location(i) (&starts[i])
#define player_starting_location_in_active_bsp(s) ((s)->active)
static real_point3d *object_get_origin(long i,real_point3d *p){p->x=i?1.1f:4;return p;}
static real distance_squared3d(real_point3d *a,real_point3d *b){return (a->x-b->x)*(a->x-b->x);}
""" + next(line for line in source.splitlines() if line.startswith("#define STARTING_LOCATION_TAKEN_DISTANCE")) +
          "\n" + function(source, "starting_location_taken") + r"""
static long pick(long player_index) {
    short best_starting_location_index=NONE, starting_location_count=3, starting_location_index;
    struct player_starting_location *starting_location;
""" + fallback + r"""
int main(void){
    assert(pick(0)==2);
    starts[2].active=0;
    assert(pick(0)==0);
    starts[0].active=0;
    assert(pick(0)==NONE);
    starts[0].active=1;
    players[1].unit_index=NONE;
    assert(pick(0)==0);
    extraction=1;
    assert(pick(0)==NONE);
    return 0;
}
""")


def test_spawn_support_distinguishes_players_from_terrain(tmp_path):
    source = (ROOT / "source/units/bipeds.c").read_text()
    run_c(tmp_path, r'''
#include <assert.h>
#include <stddef.h>
#define NONE -1
#define TRUE 1
#define FALSE 0
#define FLAG(bit) (1u<<(bit))
typedef int boolean;
typedef float real;
typedef struct {real x,y,z;} real_point3d;
typedef struct {real x,y,z;} real_vector3d;
enum {_collision_test_front_facing_surfaces_bit,_collision_test_structure_bit,_collision_test_objects_bit};
enum {_collision_result_structure,_collision_result_object};
#define _collision_test_objects_all_types_flags 8u
struct biped_datum {struct {long player_index;} unit;};
struct collision_result {int type;long object_index;};
static struct biped_datum biped={{2}};
static int support;
static struct biped_datum *biped_try_and_get(long object) {return object==2?&biped:NULL;}
static boolean collision_test_vector(unsigned flags,real_point3d const *p,real_vector3d const *v,
    long ignore,struct collision_result *hit) {
    assert(ignore==9 && p->z>4.f && v->z<0.f && (flags&FLAG(_collision_test_structure_bit)));
    hit->type=support==1?_collision_result_structure:_collision_result_object;
    hit->object_index=support;
    return support!=0;
}
''' + function(source, "biped_spawn_over_player") + r'''
int main(void) {
    real_point3d point={1,2,4};
    for(support=0;support<=3;support++)
        assert(biped_spawn_over_player(9,&point,.2f)==(support==2));
    support=2;biped.unit.player_index=NONE;
    assert(!biped_spawn_over_player(9,&point,.2f));
    return 0;
}
''')


def test_recovery_retires_history_without_losing_object_ownership(tmp_path):
    source = (ROOT / "port/linux/game/network_objects.c").read_text()
    definitions = "\n".join(define_value(source, name) for name in (
        "HOST_OBJECTS_RESEND_TICKS", "CLIENT_READY_INTERVAL_TICKS", "CLIENT_RETRY_TICKS"))
    recovery = "\n".join(function(source, name) for name in (
        "objects_client_reset_own_vehicle_history", "network_objects_client_bsp_changed",
        "network_objects_reverted", "network_objects_machine_gone", "network_objects_new_game"))
    run_c(tmp_path, r'''
#include <assert.h>
#include <string.h>
#define NONE -1
#define TRUE 1
#define FALSE 0
#define TICKS_PER_SECOND 30
#define csmemset memset
/* Reduced world capacities; the actual recovery function is extracted. */
#define MAXIMUM_TRACKED_OBJECTS 3
#define MAXIMUM_TRACKED_PLAYERS 3
#define MAXIMUM_LOCAL_PLAYERS 2
#define OWN_VEHICLE_POSITION_TICKS 4
#define HALO_PORT_MAXIMUM_NETWORK_MACHINES 2
static long objects_host_told[3]={10,11,12},objects_client_has[3]={10,11,12};
static short objects_host_told_team[3]={1,1,1};
static int objects_client_checkpoint_pending[3];
static long objects_host_told_count=3,objects_host_resting_cursor=2;
static int objects_host_state_moving[3]={1,1,1};
static long objects_host_rest_times[3]={99,99,99};
/* (port, this fork: the object each tracked slot last told of, ChupathingyCE's) */
static long objects_host_last_objects[3]={10,11,12};
static struct {long checksum,weapons_checksum,time,carried_time,ammunition_time;} objects_host_inventories[3];
static struct {int count;} objects_host_viewers={2};
static struct {long time;} objects_host_machines[2]={{99},{88}};
static struct {long count;short structure_bsp_index;int refresh;} objects_host_regional[2]={{2,4,1},{1,7,1}};
static struct {int valid;long accepted_vehicle_index,ground_vehicle_index,rest_vehicle_index,pushed_vehicle_index;} objects_host_vehicle_predictions[3];
static struct {long object_index,time;} objects_client_dead[3];
static struct {long object_index,time;float interval;} objects_client_unsteered_path[3];
static struct {long object_index;} client_body_motion[3]={{11},{22},{33}};
static int host_damage_animation_count=3,client_damage_animations[3]={1,2,3};
static int objects_client_synchronized=1,objects_client_ready_time=77,objects_client_ready_interval=99;
static int objects_client_failed_time=66,objects_client_retry_ticks=99,objects_client_ask_again=1;
static int objects_client_local_allocation=1,objects_client_creating_index=-1,objects_client_creating,objects_client_deleting;
static int objects_client_new_object_count=3,objects_client_retried_inventory_count=3,objects_client_check_all;
static struct {int after_simulation;} objects_client_retried_inventories[3]={{1},{0},{1}};
static int objects_client_local_free_index=8,objects_client_object_count=3;
#define LOCAL_OBJECTS_FIRST_INDEX 8
static struct {long unit_index;} objects_client_own_inventories[2];
static struct {long unit_index;} objects_client_unit_grenades[3]={{10},{11},{12}};
static struct {long definition_index;} objects_client_picked_up_weapons[2];
static struct {long time,vehicle_index;} objects_client_own_vehicles[2][4];
static int mcc_resets;
static void mcc_network_new_game(void){mcc_resets++;}
''' + definitions + "\n" + recovery + r'''
int main(void){
 int i,j;
 memset(objects_host_vehicle_predictions,1,sizeof(objects_host_vehicle_predictions));
 memset(objects_host_inventories,1,sizeof(objects_host_inventories));
 memset(objects_client_dead,1,sizeof(objects_client_dead));
 memset(objects_client_unsteered_path,1,sizeof(objects_client_unsteered_path));
 network_objects_reverted();
 for(i=0;i<3;i++)assert(objects_client_unit_grenades[i].unit_index==NONE);
 assert(mcc_resets==1 && objects_host_told_count==3 && objects_client_local_allocation);
 assert(objects_host_machines[0].time==99 && objects_host_machines[1].time==88);
 assert(objects_host_regional[0].count==2 && objects_host_regional[0].structure_bsp_index==4 && objects_host_regional[0].refresh);
 assert(objects_host_regional[1].count==1 && objects_host_regional[1].structure_bsp_index==7 && objects_host_regional[1].refresh);
 for(i=0;i<3;i++){
  assert(objects_host_told[i]==10+i && objects_client_has[i]==10+i);
  assert(objects_client_checkpoint_pending[i]);
  assert(!objects_host_inventories[i].checksum && !objects_host_inventories[i].weapons_checksum);
  assert(objects_host_inventories[i].carried_time==NONE && objects_host_inventories[i].ammunition_time==NONE);
  assert(!objects_host_state_moving[i] && objects_host_rest_times[i]==NONE && objects_host_last_objects[i]==NONE);
  assert(objects_host_told_team[i]==1);
  assert(!objects_host_vehicle_predictions[i].valid && objects_host_vehicle_predictions[i].accepted_vehicle_index==NONE);
  assert(objects_host_vehicle_predictions[i].ground_vehicle_index==NONE && objects_host_vehicle_predictions[i].rest_vehicle_index==NONE);
  assert(objects_host_vehicle_predictions[i].pushed_vehicle_index==NONE);
  assert(client_body_motion[i].object_index==NONE);
  assert(objects_client_dead[i].object_index==NONE && objects_client_unsteered_path[i].object_index==NONE);
  assert(objects_client_unsteered_path[i].time==NONE && !objects_client_unsteered_path[i].interval);
  assert(!client_damage_animations[i]);
 }
 assert(!host_damage_animation_count && !objects_host_viewers.count && !objects_host_resting_cursor);
 assert(!objects_client_synchronized && objects_client_ready_time==NONE && objects_client_failed_time==NONE);
 assert(objects_client_ready_interval==CLIENT_READY_INTERVAL_TICKS && objects_client_retry_ticks==CLIENT_RETRY_TICKS);
 assert(!objects_client_ask_again && !objects_client_retried_inventory_count && !objects_client_new_object_count);
 assert(objects_client_check_all && objects_client_object_count==NONE);
 for(i=0;i<2;i++){
  assert(objects_client_own_inventories[i].unit_index==NONE && objects_client_picked_up_weapons[i].definition_index==NONE);
  for(j=0;j<4;j++)assert(objects_client_own_vehicles[i][j].time==NONE && objects_client_own_vehicles[i][j].vehicle_index==NONE);
 }
 network_objects_new_game();assert(mcc_resets==2 && !objects_host_told_count && !objects_client_local_allocation);
 for(i=0;i<3;i++)assert(objects_host_told[i]==NONE && objects_client_has[i]==NONE && objects_host_told_team[i]==NONE);
 for(i=0;i<2;i++){
  assert(objects_host_machines[i].time==NONE);
  assert(!objects_host_regional[i].count && !objects_host_regional[i].refresh);
  assert(objects_host_regional[i].structure_bsp_index==NONE);
 }
 return 0;
}
''')


def test_coop_recovery_retires_queued_events_and_preserves_checkpoint_metadata(tmp_path):
    source = (ROOT / "port/linux/game/network_coop.c").read_text()
    actual = (function(source, "skip_vote_clear") + function(source, "network_coop_clear_structure_bsp_acknowledgments")
              + function(source, "network_coop_reset_recovery"))
    run_c(tmp_path, r'''
#include <assert.h>
#include <string.h>
#define FALSE 0
#define NONE -1
#define NUMBEROF(x) (sizeof(x)/sizeof((x)[0]))
#define csmemset memset
static struct {int cinematic_started,host_camera,buffered[4];} coop_presentation;
static struct {int count,applied_any,next_number,applied_number;} coop_events;
static int host_looping_sound_stop_count;
static int client_devices[4],client_names_differing[4],host_player_structure_bsps[4],host_player_bsp_pending[4];
static struct {int machine_count,joined,refresh;} host_resend;
static struct {int voted,votes,client_heard_times[4],client_vote_times[4],cooldown_until;} skip_vote;
/* Authoritative metadata and comparison baselines are not disposable queues. */
static int checkpoint_players=17,players_vitality=18,host_devices=19;
static int host_sent_transforms=20,host_sent_looks=21,host_sent_devices=22,host_hud_state=23;
static int client,stops,cinematics,cameras,nav_clears;
static int spectator_resets;
static void coop_spectate_reset(void){spectator_resets++;}
static int coop_client(void){return client;}
static void client_stop_script_sounds(void){stops++;}
static int loop_resets;
static void checkpoint_scripted_loops(int host){assert(!host);loop_resets++;}
static void client_cinematic_end(void){assert(coop_presentation.cinematic_started);cinematics++;}
static void client_host_camera_set(int enabled){assert(!enabled && coop_presentation.host_camera);cameras++;}
static void client_clear_nav_points(void){nav_clears++;}
''' + actual + r'''
int main(void){
 int phase,i;
 for(phase=0;phase<2;phase++){
  client=phase;memset(&coop_presentation,1,sizeof(coop_presentation));
  memset(&coop_events,1,sizeof(coop_events));memset(client_devices,1,sizeof(client_devices));
  memset(client_names_differing,1,sizeof(client_names_differing));memset(&host_resend,1,sizeof(host_resend));
  memset(&skip_vote,1,sizeof(skip_vote));skip_vote.cooldown_until=77;
  host_looping_sound_stop_count=2;
  memset(host_player_bsp_pending,1,sizeof(host_player_bsp_pending));
  network_coop_reset_recovery();
  assert(spectator_resets==phase+1);
  assert(!host_looping_sound_stop_count && loop_resets==phase);
  assert(!coop_events.count && !coop_events.applied_any && !coop_events.next_number && !coop_events.applied_number);
  assert(!coop_presentation.cinematic_started && !coop_presentation.host_camera && !coop_presentation.buffered[0]);
  assert(!host_resend.machine_count && !host_resend.joined && !host_resend.refresh);
  assert(!skip_vote.voted && !skip_vote.votes && skip_vote.cooldown_until==77);
  for(i=0;i<4;i++)assert(!client_devices[i] && !client_names_differing[i] && host_player_structure_bsps[i]==NONE && !host_player_bsp_pending[i] &&
   skip_vote.client_heard_times[i]==NONE && skip_vote.client_vote_times[i]==NONE);
  assert(checkpoint_players==17 && players_vitality==18 && host_devices==19 && host_sent_transforms==20 &&
   host_sent_looks==21 && host_sent_devices==22 && host_hud_state==23);
  assert(stops==phase && cinematics==phase && cameras==phase && nav_clears==phase);
 }
 return 0;
}
''')


@pytest.mark.parametrize("fault", [None, "damage", "object", "delete", "harmless"])
def test_delayed_effect_producers_follow_normal_deletion(tmp_path, fault):
    source = (ROOT / "source/effects/effects.c").read_text()
    actual = "\n".join(function(source, name) for name in (
        "effect_delete", "effect_part_is_regional_gameplay",
        "effect_definition_has_gameplay", "effects_discard_gameplay"))
    if fault in ("damage", "object"):
        token = "DAMAGE_EFFECT_DEFINITION_TAG" if fault == "damage" else "OBJECT_DEFINITION_TAG"
        actual = mutated(actual, "class_tag == " + token, "FALSE")
    elif fault == "delete":
        actual = mutated(actual, "\t\t\teffect_delete(effect_index);", "\t\t\t(void)effect_index;")
    elif fault == "harmless":
        actual = mutated(actual, "if (effect_definition_has_gameplay(definition,", "if (TRUE || effect_definition_has_gameplay(definition,")
    # Real effect deletion traverses linked locations and removes the datum.
    # Tag/data-array views are reduced fake-world boundaries, not ABI claims.
    code = r'''
#include <assert.h>
#include <string.h>
#define NONE -1
#define TRUE 1
#define FALSE 0
#define MIN(a,b) ((a)<(b)?(a):(b))
#define NUMBEROF(a) (sizeof(a)/sizeof((a)[0]))
#define TAG_BLOCK_GET_ELEMENT(block,index,type) (&((type *)(block)->elements)[index])
typedef int boolean;
typedef unsigned long tag;
enum {_effect_loop_bit=1};
#define TEST_FLAG(flags,bit) (((flags)&(1<<(bit)))!=0)
static boolean network_damage_vehicle_effect(long object,long owner,long effect){(void)object;(void)owner;(void)effect;return FALSE;}
struct data_array {int valid;};
struct effect_datum {struct {unsigned short flags;} header;long definition_index,object_index,owner_object_index;long location_datum_indices[2];};
struct effect_location_datum {long next_instance_location_index;};
struct effect_part_definition {unsigned long runtime_base_class_tag;struct {long index;} reference;};
struct block {long count;void *elements;};
struct effect_event_definition {struct block parts;};
struct effect_definition {struct block events;struct {long count;} locations;};
static struct data_array effects={1},locations={1},*effect_data=&effects,*effect_location_data=&locations;
static struct effect_datum datums[6];
static struct effect_location_datum location_datums[12];
static struct effect_definition definitions[6];
static struct effect_event_definition events[6][2];
static struct effect_part_definition parts[6][2];
static int alive[6],location_alive[12],deleted,deleted_locations;
static struct effect_datum *effect_try_and_get(long i){assert(i>=0 && i<6);return alive[i]?&datums[i]:0;}
#define effect_get effect_try_and_get
static struct effect_definition *effect_definition_get(long i){assert(i>=0 && i<6);return &definitions[i];}
static struct effect_location_datum *effect_location_get(long i){assert(i>=0 && i<12 && location_alive[i]);return &location_datums[i];}
static long data_next_index(struct data_array *data,long previous){long i;assert(data==effect_data);for(i=previous+1;i<6;i++)if(alive[i])return i;return NONE;}
static void datum_delete(struct data_array *data,long i){
 if(data==effect_data){assert(alive[i]);alive[i]=0;deleted++;}
 else{assert(data==effect_location_data && location_alive[i]);location_alive[i]=0;deleted_locations++;}
}
'''
    code += define_value((ROOT / "source/objects/object_definitions.h").read_text(), "OBJECT_DEFINITION_TAG") + "\n"
    code += define_value((ROOT / "source/objects/damage_effect_definitions.h").read_text(), "DAMAGE_EFFECT_DEFINITION_TAG") + "\n"
    code += actual + r'''
int main(void){
 int i,j;
 for(i=0;i<6;i++){
  alive[i]=1;datums[i].definition_index=i;datums[i].location_datum_indices[0]=i*2;datums[i].location_datum_indices[1]=NONE;
  definitions[i].locations.count=1;definitions[i].events.count=2;definitions[i].events.elements=events[i];
  for(j=0;j<2;j++){
   events[i][j].parts.count=1;events[i][j].parts.elements=&parts[i][j];parts[i][j].runtime_base_class_tag='snd!';parts[i][j].reference.index=1;
   location_alive[i*2+j]=1;location_datums[i*2+j].next_instance_location_index=j?NONE:i*2+1;
  }
 }
 /* A later event's damage, an object producer, a missing reference, harmless
    light/sound, and empty events/parts. Identity is irrelevant. */
 parts[0][1].runtime_base_class_tag=DAMAGE_EFFECT_DEFINITION_TAG;
 parts[1][0].runtime_base_class_tag=OBJECT_DEFINITION_TAG;
 parts[2][1].runtime_base_class_tag=DAMAGE_EFFECT_DEFINITION_TAG;parts[2][1].reference.index=NONE;
 parts[3][1].runtime_base_class_tag='ligh';definitions[4].events.count=0;
 events[5][0].parts.count=events[5][1].parts.count=0;
 effects.valid=0;effects_discard_gameplay();assert(!deleted && !deleted_locations);effects.valid=1;
 effects_discard_gameplay();
 if(!(deleted==2 && deleted_locations==4 && !alive[0] && !alive[1]))return 1;
 for(i=2;i<6;i++)assert(alive[i] && location_alive[i*2] && location_alive[i*2+1]);
 effects_discard_gameplay();assert(deleted==2 && deleted_locations==4);
 effect_data=0;effects_discard_gameplay();assert(deleted==2);
 return 0;
}
'''
    if fault:
        with pytest.raises(subprocess.CalledProcessError) as failure:
            run_c(tmp_path, code)
        assert failure.value.returncode == 1
    else:
        run_c(tmp_path, code)


def test_reused_machine_requires_snapshot_and_discards_private_retries(tmp_path):
    actual = "\n".join(function((ROOT / ("port/linux/game/network_" + part + ".c")).read_text(),
                                "network_" + part + "_machine_gone")
                       for part in ("objects", "coop", "distributed"))
    run_c(tmp_path, r'''
#include <assert.h>
#include <string.h>
#define HALO_PORT_MAXIMUM_NETWORK_MACHINES 4
#define NONE -1
#define FALSE 0
#define csmemset memset
static struct {int valid;} distributed_machines={1};
typedef unsigned char byte;
static byte distributed_vote_machines_told[1]={7}, distributed_sends[4][4]={{1},{1}};
static int distributed_client_identities[4]={3,4},distributed_client_builds[4]={5,6},distributed_client_build_known[4]={1,1};
static long distributed_machine_players[4][4]={{0},{4,5,6,7}};
static int distributed_checkpoint_retry[4]={1,1},distributed_game_state_retry[4]={1,1};
static int distributed_machine_ready[4]={1,1},distributed_machine_sent_bsp[4]={4,4},
 distributed_machine_bsp_ack[4]={1,1},distributed_forge_guests[4]={2,2};
static struct {long time;} objects_host_machines[4]={{22},{33}};
static struct {long count;int refresh,structure_bsp_index;} objects_host_regional[4]={{8,1,3},{9,1,4}};
static struct {int objective_waiting[4];short machine_count;long machines[4];} host_resend={{1,1},3,{0,1,3}};
static struct {short count;long audience[4];} coop_events={4,{NONE,1,0,1}};
''' + actual + r'''
int main(void){
 network_distributed_machine_gone(-1);network_distributed_machine_gone(4);
 assert(distributed_machines.valid && host_resend.machine_count==3);
 network_distributed_machine_gone(1);network_distributed_machine_gone(1);
 assert(distributed_checkpoint_retry[0]&&!distributed_checkpoint_retry[1]);
 assert(distributed_game_state_retry[0]&&!distributed_game_state_retry[1]);
 assert(!distributed_machines.valid && !distributed_machine_ready[1] && !distributed_machine_bsp_ack[1]);
 assert(!distributed_client_identities[1] && !distributed_client_builds[1] && !distributed_client_build_known[1]);
 assert(distributed_vote_machines_told[0]==5 && !distributed_sends[1][0] && distributed_sends[0][0]);
 assert(distributed_machine_sent_bsp[1]==NONE && !distributed_forge_guests[1]);
 assert(distributed_machine_players[1][0]==NONE && distributed_machine_players[1][3]==NONE);
 assert(objects_host_machines[1].time==NONE && !objects_host_regional[1].count);
 assert(!objects_host_regional[1].refresh && objects_host_regional[1].structure_bsp_index==NONE);
 assert(host_resend.machine_count==2 && host_resend.machines[1]==3 && !host_resend.objective_waiting[1]);
 assert(coop_events.count==4 && coop_events.audience[0]==NONE && coop_events.audience[2]==0);
 assert(coop_events.audience[1]>=4 && coop_events.audience[3]>=4);
 assert(host_resend.objective_waiting[0] && objects_host_machines[0].time==22 && objects_host_regional[0].count==8);
 return 0;
}
''')


def test_actor_viewer_period_survives_roster_compaction(tmp_path):
    source = (ROOT / "port/linux/game/network_objects.c").read_text()
    run_c(tmp_path, r'''
#include <assert.h>
#define HALO_PORT_MAXIMUM_NETWORK_MACHINES 128
typedef int real_point3d;
static struct {short count,numbers[128];long indices[128];} objects_host_viewers;
static short distributed_host_object_period(short slot,const real_point3d *p){return slot+2;}
''' + function(source, "network_objects_send_period") + r'''
int main(void){
 int i;
 objects_host_viewers.count=128;
 for(i=0;i<128;i++){
  int id=(i*37+3)%128;
  objects_host_viewers.indices[i]=id;
  objects_host_viewers.numbers[id]=i;
 }
 for(i=0;i<128;i++)assert(network_objects_send_period((i*37+3)%128,0)==i+2);
 objects_host_viewers.count=1;objects_host_viewers.indices[0]=127;objects_host_viewers.numbers[127]=0;
 assert(network_objects_send_period(127,0)==2);
 assert(network_objects_send_period(3,0)==1 && network_objects_send_period(40,0)==1);
 assert(network_objects_send_period(-1,0)==1 && network_objects_send_period(128,0)==1);
 return 0;
}
''')


def test_current_objective_for_newly_loaded_coop_machine(tmp_path):
    source = (ROOT / "port/linux/game/network_coop.c").read_text()
    actual = "\n".join(function(source, name) for name in (
        "network_coop_note_hud", "network_coop_objective_ready"))
    hud_source = (ROOT / "source/interface/hud_messaging.c").read_text()
    setter = "\n".join(function(hud_source, name) for name in (
        "scripted_hud_message", "scripted_hud_objective_valid", "scripted_hud_set_state_message", "scripted_hud_set_objective"))
    run_c(tmp_path, r'''
#include <assert.h>
#include <stddef.h>
typedef unsigned char byte;
#define NONE -1
#define error(...) ((void)0)
enum { _coop_event_hud, _coop_hud_objective, _coop_hud_checkpoint };
struct distributed_coop_event { byte type; short value, frame; };
static struct distributed_coop_event events[2];
static struct {short count; long audience[2];} coop_events;
#include <string.h>
#define csmemset memset
#define HALO_PORT_MAXIMUM_NETWORK_MACHINES 4
static struct {int objective_pending,objective_waiting[4];} host_resend;
static struct {short objective;} host_hud_state = {NONE};
static struct hud {int show_hud_help_text;} hud, *hud_scripted_globals = &hud;
static int host=1, full;
static int coop_host(void){return host;}
static struct distributed_coop_event *event_new(byte kind){
 if(!host || full)return NULL;
 assert(kind==_coop_event_hud && coop_events.count<2);
 return &events[coop_events.count++];
}
''' + actual + r'''
struct scenario {struct {long index;} hud_messages;} scenario;
typedef int boolean;
#define TRUE 1
#define FALSE 0
#define _coop_hud_help_text 4
#define _hud_message_type_icon 1
struct hud_state_message_definition { unsigned short element_count, element_start_index, text_start_index; };
struct hud_state_message_element { unsigned char type,data; };
struct hud_message_text_definition {
 struct {int count;struct hud_state_message_definition data[4];} messages;
 struct {int count;struct hud_state_message_element data[3];} elements;
 struct {long size;wchar_t chars[4];} text_data;
} bank={{4,{{1,0},{1,1},{1,3},{0,0}}},{3,{{0,2},{1,1},{0,2}}},{4*sizeof(wchar_t),{0x3bb,0,'X',0}}};
#define tag_data_get_pointer(b,o,n) (assert((o)+(n)<=(b)->size), (b)->chars+(o)/sizeof(wchar_t))
struct hud_color_definition {struct {struct {int up_ticks,fade_ticks;} objective;} custom;};
static struct {struct {struct hud_color_definition objective_color;} messaging;} globals;
static struct {struct {void *message;int uptime;} objective;void *help_message;} display;
#define hud_globals (&globals)
#define hud_messaging_globals (&display)
static struct scenario *global_scenario_get(void){return &scenario;}
static struct hud_message_text_definition *HUD_MESSAGE_TEXT_DEFINITION_GET(long i){assert(i==0);return &bank;}
#define _hud_message_type_text 0
#define TAG_BLOCK_GET_ELEMENT(b,i,t) (assert((i)>=0&&(i)<(b)->count),&(b)->data[i])
''' + setter + r'''
int main(void){
 network_coop_objective_ready(1);
 assert(!coop_events.count);
 full=1;
 scripted_hud_set_objective(0);
 full=0;
 scripted_hud_set_objective(-1);
 scripted_hud_set_objective(4);
 scripted_hud_set_objective(1);
 scripted_hud_set_objective(2);
 scripted_hud_set_objective(3);
 assert(scripted_hud_objective_valid(0)&&!scripted_hud_objective_valid(1));
 bank.text_data.chars[1]='x';
 assert(!scripted_hud_objective_valid(0));
 scripted_hud_set_objective(0);
 bank.text_data.chars[1]=0;
 bank.messages.data[3].element_count=3;
 hud.show_hud_help_text=1;
 bank.text_data.size--;
 scripted_hud_set_state_message(3);
 assert(!display.help_message&&!coop_events.count);
 bank.text_data.size++;
 assert(!scripted_hud_objective_valid(3));
 scripted_hud_set_state_message(3);
 assert(display.help_message==&bank.messages.data[3]&&coop_events.count==1&&events[0].type==_coop_hud_help_text);
 coop_events.count=0;
 scenario.hud_messages.index=NONE;
 scripted_hud_set_objective(0);
 assert(display.objective.message==&bank.messages.data[0]&&!coop_events.count);
 full=1;
 network_coop_objective_ready(1);
 assert(host_hud_state.objective==0 && !coop_events.count);
 assert(host_resend.objective_pending && host_resend.objective_waiting[1]);
 full=0;
 network_coop_note_hud(_coop_hud_checkpoint,1);
 host=0;
 network_coop_note_hud(_coop_hud_objective,9);
 network_coop_objective_ready(1);
 host=1;
 network_coop_objective_ready(NONE);
 assert(coop_events.count==1);
 network_coop_objective_ready(3);
 assert(coop_events.count==2 && coop_events.audience[1]==3);
 assert(events[1].type==_coop_hud_objective && events[1].value==0);
 return 0;
}
''')


def test_host_can_start_fresh_after_extraction_quarantine(tmp_path):
    ownership = function((ROOT / "port/linux/game/extraction.c").read_text(), "extraction_restart_required")
    handlers = (ROOT / "source/interface/ui_widget_event_handler_functions.c").read_text()
    actual = "\n".join(function(handlers, name) for name in (
        "pause_game_campaign_coop_host", "pause_game_restart_at_checkpoint", "pause_game_restart_level"))
    run_c(tmp_path, r'''
#include <assert.h>
#include <stddef.h>
typedef int boolean;
#define TRUE 1
#define FALSE 0
struct widget_instance;
struct event_record;
static struct {int suspended;} extraction;
static int host,operation,waves,authored,valid,rounds,loads;
static void *global_network_game_server_get(void){return host?&host:NULL;}
static int extraction_owns_map(void){return operation;}
static int coop_enemies_firefight_active(void){return waves;}
static int coop_enemies_authored_round(void){return authored;}
static int network_coop_active(void){return TRUE;}
static int game_state_port_saved_game_valid(void){return valid;}
static void network_game_server_port_cooperative_won(void *map,long credit){
 assert(!map && !credit);rounds++;
}
static void main_revert_map(void){loads++;}
static void main_reset_map(void){assert(0);}
''' + ownership + actual + r'''
int main(void){
 int state;
 for(state=0;state<64;state++){
  int campaign, fresh;
  host=state&1; operation=state&2; extraction.suspended=state&4;
  waves=state&8;authored=state&16;valid=state&32;
  campaign=host&&!operation&&!waves&&!authored;
  fresh=host&&(!operation||extraction.suspended)&&!waves&&!authored;
  loads=rounds=0;
  assert(pause_game_restart_at_checkpoint(NULL,NULL,NULL)==campaign);
  assert(loads==(campaign&&valid) && rounds==(campaign&&!valid));
  rounds=loads=0;
  assert(pause_game_restart_level(NULL,NULL,NULL)==fresh);
  assert(!loads && rounds==fresh && extraction.suspended==(state&4));
 }
 return 0;
}
''')


def test_pause_restart_actions_include_stock_confirmation(tmp_path):
    source = (ROOT / "port/linux/game/menu_tags.c").read_text()
    actual = function(source, "pause_widget_restarts")
    run_c(tmp_path, r'''
#include <assert.h>
#include <stddef.h>
typedef int boolean;
#define NONE -1
#define TRUE 1
#define FALSE 0
#define FLAG(bit) (1U << (bit))
#define TEST_FLAG(flags, bit) ((flags) & FLAG(bit))
#define UI_WIDGET_DEFINITION_TAG 'DeLa'
#define _event_handler_open_widget_bit 3
#define _event_handler_run_function_bit 7
struct tag_reference {long group_tag, index;};
struct ui_widget_event_handler_reference {unsigned long flags; short function; struct tag_reference widget_tag;};
#define _widget_type_column_list 3
struct ui_widget_child_reference {struct tag_reference widget_tag;};
struct ui_widget_definition {struct {long count; void const *address;} event_handlers, child_widgets; short type;};
static struct ui_widget_definition widgets[3];
static void const *xbox_pointer(void const *address){return address;}
static struct ui_widget_definition const *tag_get(long group, long index){
 assert(group==UI_WIDGET_DEFINITION_TAG && index>=0 && index<3);
 return &widgets[index];
}
''' + actual + r'''
int main(void){
 const long revert=11, restart=12;
 struct ui_widget_event_handler_reference direct={FLAG(_event_handler_run_function_bit),11,{0,NONE}};
 struct ui_widget_event_handler_reference open={FLAG(_event_handler_open_widget_bit),0,{UI_WIDGET_DEFINITION_TAG,0}};
 struct ui_widget_event_handler_reference confirm={FLAG(_event_handler_run_function_bit),12,{0,NONE}};
 struct ui_widget_event_handler_reference nested={FLAG(_event_handler_open_widget_bit),0,{UI_WIDGET_DEFINITION_TAG,1}};
 struct ui_widget_definition direct_row={{1,&direct},{0,NULL},0}, open_row={{1,&open},{0,NULL},0};
 struct ui_widget_child_reference parts[]={{{'bitm',9}},{{UI_WIDGET_DEFINITION_TAG,1}}};
 struct ui_widget_child_reference buttons[]={{{UI_WIDGET_DEFINITION_TAG,NONE}},{{UI_WIDGET_DEFINITION_TAG,2}}};

 widgets[0].event_handlers.count=1;
 widgets[0].event_handlers.address=&confirm;
 assert(pause_widget_restarts(&direct_row,revert,restart,TRUE));
 assert(pause_widget_restarts(&open_row,revert,restart,TRUE));
 assert(!pause_widget_restarts(&open_row,NONE,NONE,TRUE));
 confirm.function=10;
 assert(!pause_widget_restarts(&open_row,revert,restart,TRUE));
 open.widget_tag.group_tag='bitm';
 assert(!pause_widget_restarts(&open_row,revert,restart,TRUE));
 open.widget_tag.group_tag=UI_WIDGET_DEFINITION_TAG;
 widgets[0].event_handlers.address=&nested;
 widgets[1]=direct_row;
 assert(!pause_widget_restarts(&open_row,revert,restart,TRUE));

 /* CE fullscreen confirmation -> column list -> OK. No arbitrary link traversal. */
 widgets[0].child_widgets.count=2;
 widgets[0].child_widgets.address=parts;
 widgets[1].child_widgets.count=2;
 widgets[1].child_widgets.address=buttons;
 widgets[2]=direct_row;
 assert(!pause_widget_restarts(&open_row,revert,restart,TRUE));
 widgets[1].type=_widget_type_column_list;
 assert(pause_widget_restarts(&open_row,revert,restart,TRUE));
 assert(pause_widget_restarts(&open_row,revert,NONE,TRUE));
 direct.function=restart;
 assert(pause_widget_restarts(&open_row,revert,restart,TRUE));
 assert(!pause_widget_restarts(&open_row,revert,NONE,TRUE));
 direct.function=10;
 assert(!pause_widget_restarts(&open_row,revert,restart,TRUE));
 widgets[2]=open_row;
 assert(!pause_widget_restarts(&open_row,revert,restart,TRUE));
 return 0;
}
''')
