#!/usr/bin/env python3
"""Replays of movement tricks, so a change that breaks one fails a test.

The game plays as retail Xbox Halo, tricks included: grenade jumps, crouch
jumps and the like are part of it, and a change to the physics, the units
or the damage that stops one is a regression. Each trick here is a short
script of player actions played back through the input-replay check
(port/linux/game/determinism_check.c, tools/test_determinism.py):

1. record: a Slayer game on an Xbox map, hosted by the automated network
   test with two split screen players and no input at all, to get the
   game's ticks (the recording's format and timing are the build's). The
   network test's players spawn with no grenades, so its scripted kill
   (debug.network_test_kill) has the first kill the second, which gives the
   first two of each kind;
2. the trick's actions are written over the first player's in that recording
   (look down, throw a grenade at the feet, jump on a given tick, ...);
3. replay: the same game played from the edited recording, the player's
   unit position, velocity and vitality logged after every tick
   (debug.determinism_positions);
4. the trick's check: the outcome on those ticks (how high the player got,
   that they lived).

Each trick runs against a control (the same script without its key input,
a plain jump instead of a grenade jump), so the check measures the trick's
effect, not a spawn point's height.

    python3 tools/test_tricks.py --binary build/linux/halo --maps ~/halo/maps
    python3 tools/test_tricks.py --binary build/linux/halo --maps ~/halo/maps \\
        --trick grenade_jump --trace

The copies host a system link game: on a machine where another program has
the system link port (UDP 2302 on every address, a dedicated server), the
host cannot make its server and the run stops at its time limit. Run the
test in a network namespace of its own there:

    unshare -rn sh -c "ip link set lo up && python3 tools/test_tricks.py ..."

Needs a Linux (or macOS) build and the stock Xbox maps (NTSC). CI has no
maps, so under pytest the tricks are skipped unless HALO_DETERMINISM_BINARY
and HALO_DETERMINISM_MAPS name a build and a maps folder, as for
tools/test_determinism.py.

Adding a trick: write a script (a function of the tick since the player
settled and the recording's action, returning the action to play) and a
check of the logged positions, and add both to TRICKS. --trace prints the
player's height, speed and vitality tick by tick, to find the ticks a new
script needs (when a grenade lands, when it goes off).
"""
import argparse
import math
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import test_determinism  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

DEFAULT_MAP = "bloodgulch"
# ticks of each run: the player given grenades and settled, the trick
TICKS = 450
SEED = 1
# the scripted kill's period (seconds): each one gives the first player
# their grenades again
KILL_SECONDS = 3
# ticks after the player first has grenades before a script starts (any
# weapon picked up readied, the player standing still)
SETTLE_TICKS = 45

# units.h: the unit control flags a player action carries
CROUCH = 1 << 0
JUMP = 1 << 1
THROW_GRENADE = 1 << 13

# struct player_action (players.h): control flags, facing (yaw, pitch),
# throttle (i, j), primary trigger, desired weapon, grenade, zoom, pad
ACTION = struct.Struct("<Lfffffhhhh")
assert ACTION.size == 0x20


def read_recording(path):
    """Returns (header, long size, ticks): ticks are [tick, dequeued,
    [[player, action list]]]. The format's longs are the build's (4 bytes
    on a 32-bit build, 8 on a 64-bit Linux build)."""
    with open(path, "rb") as file:
        data = file.read()
    if data[:5] != b"HDET1":
        raise RuntimeError(f"{path} is no recording")
    long_size = 8 if struct.unpack_from("<Q", data, 8)[0] == ACTION.size else 4
    integer = "<q" if long_size == 8 else "<l"
    header_size = 8 + 3 * long_size
    header = data[:header_size]
    offset = header_size
    ticks = []
    while offset + 3 * long_size <= len(data):
        tick, dequeued, count = (struct.unpack_from(integer, data, offset + index * long_size)[0]
            for index in range(3))
        offset += 3 * long_size
        actions = []
        # (struct determinism_action: the player's index, then the action,
        # padded to the long's alignment)
        entry = long_size + ACTION.size
        entry += (-entry) % long_size
        for _ in range(count):
            player = struct.unpack_from(integer, data, offset)[0]
            actions.append([player, list(ACTION.unpack_from(data, offset + long_size))])
            offset += entry
        ticks.append([tick, dequeued, actions])
    return header, long_size, ticks


def write_recording(path, header, long_size, ticks):
    integer = "<q" if long_size == 8 else "<l"
    entry_pad = (-(long_size + ACTION.size)) % long_size
    with open(path, "wb") as file:
        file.write(header)
        for tick, dequeued, actions in ticks:
            for value in (tick, dequeued, len(actions)):
                file.write(struct.pack(integer, value))
            for player, action in actions:
                file.write(struct.pack(integer, player))
                file.write(ACTION.pack(*action))
                file.write(b"\0" * entry_pad)


def read_positions(path, player=0):
    """Returns {tick: (x, y, z, vx, vy, vz, body, shield, frags, plasmas)}
    of a player's unit in the run's last game (the ticks start again at a
    game's start: the first are the lobby's, on the menus' map)."""
    positions = {}
    last = None
    with open(path) as file:
        for line in file:
            fields = line.split()
            if len(fields) == 13 and int(fields[1]) == player:
                tick = int(fields[0])
                if last is not None and tick <= last:
                    positions = {}
                last = tick
                positions[tick] = tuple(float(value) for value in fields[3:])
    return positions


def look_down(action):
    """The action, facing straight down (its yaw kept)."""
    action[2] = -1.5
    return action


def stand(tick, action):
    """The control: a plain jump, on the tick the grenade jump's comes."""
    action = look_down(action)
    action[0] = JUMP if tick in GRENADE_JUMP_TICKS else 0
    return action


# a grenade jump: a frag thrown at the feet, looking straight down, and a
# jump as it goes off (the jump's ticks found with --trace)
GRENADE_THROW_TICK = 10
GRENADE_JUMP_TICKS = (52, 53)


def grenade_jump(tick, action):
    action = look_down(action)
    action[0] = 0
    if GRENADE_THROW_TICK <= tick < GRENADE_THROW_TICK + 3:
        action[0] |= THROW_GRENADE
    if tick in GRENADE_JUMP_TICKS:
        action[0] |= JUMP
    # (frag grenades)
    action[7] = 0
    return action


def peak_rise(positions, start):
    """How far above its height at the script's start the unit got, and
    whether it was alive throughout."""
    base = positions[start][2]
    ticks = [tick for tick in positions if tick >= start]
    peak = max(positions[tick][2] for tick in ticks) - base
    alive = all(positions[tick][6] > 0.0 for tick in ticks) and max(ticks) >= max(positions) - 1
    return peak, alive


def check_grenade_jump(trick, control, start):
    """The grenade throws the player more than twice as high as a plain
    jump (1.66 world units against 0.65 on Blood Gulch's spawn point, a
    blast of a frag at the feet as the jump leaves the ground), and they
    live."""
    problems = []
    trick_rise, trick_alive = peak_rise(trick, start)
    control_rise, _ = peak_rise(control, start)
    if not trick_rise > 2.0 * control_rise:
        problems.append(f"grenade_jump: rose {trick_rise:.3f} world units, a plain jump {control_rise:.3f}")
    if not trick_alive:
        problems.append("grenade_jump: the player died")
    return problems, f"rose {trick_rise:.3f} world units (a plain jump {control_rise:.3f})"


TRICKS = {
    "grenade_jump": (grenade_jump, stand, check_grenade_jump),
}


def play(binary, maps, work, name, mode, inputs, game_map, bot=False):
    """One run: a split screen game of two (the second player stands
    still), where the host's scripted kill (debug.network_test_kill) gives
    the first player two grenades of each kind at the start: the network
    test's players spawn with none."""
    positions = os.path.join(os.path.abspath(work), name, "positions.txt")
    test_determinism.play(binary, maps, work, name, mode, inputs, game_map, TICKS, SEED, local_players=2,
        bot=bot, extra_env={"HALO_DETERMINISM_POSITIONS": positions, "HALO_NETWORK_TEST_KILL": str(KILL_SECONDS)})
    return read_positions(positions)


def script_recording(base, path, script, start):
    """The base recording with player 0's actions from tick `start` on
    played by `script` (of the tick since `start` and the action)."""
    header, long_size, ticks = base
    edited = []
    # (the last game's ticks: where the ticks start again)
    game = max([0] + [index for index in range(1, len(ticks)) if ticks[index][0] <= ticks[index - 1][0]])
    for index, (tick, dequeued, actions) in enumerate(ticks):
        actions = [[player, list(action)] for player, action in actions]
        if index >= game and tick >= start:
            for entry in actions:
                if entry[0] == 0:
                    entry[1] = script(tick - start, entry[1])
        edited.append([tick, dequeued, actions])
    write_recording(path, header, long_size, edited)


def run_tricks(binary, maps, work, names, game_map=DEFAULT_MAP, trace=False):
    """Plays each trick and its control. Returns (problems, results)."""
    os.makedirs(work, exist_ok=True)
    base_path = os.path.join(os.path.abspath(work), "base.bin")
    idle = play(binary, maps, work, "base", "record", base_path, game_map)
    armed = [tick for tick in sorted(idle) if idle[tick][8] > 0]
    if not armed or armed[0] + SETTLE_TICKS + 200 > max(idle):
        return ["base: the player had no grenades in time for a trick"], []
    start = armed[0] + SETTLE_TICKS
    base = read_recording(base_path)
    problems = []
    results = []
    for name in names:
        script, control_script, check = TRICKS[name]
        runs = {}
        for label, run_script in ((name, script), (f"{name}-control", control_script)):
            path = os.path.join(os.path.abspath(work), f"{label}.bin")
            script_recording(base, path, run_script, start)
            runs[label] = play(binary, maps, work, label, "replay", path, game_map)
            if trace:
                for tick in sorted(runs[label]):
                    if tick >= start:
                        x, y, z, vx, vy, vz, body, shield, frags, plasmas = runs[label][tick]
                        print(f"{label} {tick - start:4d} z={z:9.4f} vz={vz:8.4f} "
                            f"speed={math.sqrt(vx * vx + vy * vy + vz * vz):7.4f} body={body:.3f} shield={shield:.3f} "
                            f"grenades={frags:.0f}/{plasmas:.0f}")
        if start not in runs[name] or start not in runs[f"{name}-control"]:
            problems.append(f"{name}: the player had no unit at tick {start}")
            continue
        trick_problems, result = check(runs[name], runs[f"{name}-control"], start)
        problems += trick_problems
        results.append(f"{name}: {result}")
    return problems, results


def test_native_lockout_view(tmp_path):
    _native_lockout_route(tmp_path, "1")


def test_native_lockout_burst(tmp_path):
    _native_lockout_route(tmp_path, "burst")


def test_native_lockout_combat(tmp_path):
    _native_lockout_route(tmp_path, "combat")


def test_native_lockout_defeat(tmp_path):
    _native_lockout_route(tmp_path, "defeat")


def test_native_lockout_match(tmp_path):
    _native_lockout_route(tmp_path, "match")


def _native_lockout_route(tmp_path, route):
    """Exercise the native world without a CE match or a child Ark runtime."""
    from pathlib import Path
    import re
    import subprocess
    import pytest
    import forerunner_build
    import net_compare

    binary = os.environ.get("HALO_DETERMINISM_BINARY")
    maps = os.environ.get("HALO_DETERMINISM_MAPS")
    if os.name != "nt" or not binary or not maps or os.environ.get("FORERUNNER_H2_WALK_CHECK") != "1":
        pytest.skip("requires Win64 Vulkan and installed MCC Halo 2")
    with net_compare.qa_batch(tmp_path, "gameplay"), \
            forerunner_build.scratch_admission(Path(ROOT), 700 * 1024**2):
        env = test_determinism.copy_environment(str(tmp_path / "view"), maps, test_determinism.loopback_address())
        env.update(FORERUNNER_H2_WALK_CHECK=route, FORERUNNER_H2_VIEW="lockout",
                   SDL_VIDEO_DRIVER="windows", HALO_RENDERER="vulkan", HALO_WINDOW_SIZE="960x540",
                   HALO_FULLSCREEN="false", HALO_MAX_FPS="60", HALO_EXIT_AFTER="54" if route=="match" else "18" if route in ("combat","defeat") else "11",
                   HALO_SCREENSHOT_DIR=str(tmp_path))
        command=[os.path.abspath(binary)]
        graph_map = os.environ.get("FORERUNNER_TEST_H3_GRAPH") if route == "match" else None
        if graph_map and os.environ.get("FORERUNNER_TEST_H3_MODEL") == "1":
            env["HALO_H3_MODELS"] = "1"
        if graph_map:
            env.update(HALO_H3_ANIMATION="1", HALO_H3_ANIMATION_MAP=graph_map)
        if route=="match":
            command.append("--setup")
            env.pop("FORERUNNER_H2_VIEW")
            env.pop("FORERUNNER_H2_TRAINING",None)
            env["HALO_LAUNCHER_TEST"]="focus:lockout,a,wait:500,quit"
        with (tmp_path / "view.log").open("wb") as log:
            net_compare.run_owned(command, cwd=tmp_path / "view/data", env=env,
                                  stdout=log, stderr=subprocess.STDOUT, timeout=75 if route=="match" else 35, check=True, operation="gameplay")
        output = (tmp_path / "view.log").read_text(errors="replace")
        if route=="match":
            assert "launcher: native Lockout practice selected" in output,[line for line in output.splitlines() if "launcher:" in line][-10:]
        assert "H2 view: submitted 960x540" in output and "invalid contacts" not in output,[line for line in output.splitlines() if "H2 view:" in line][-5:]
        if route == "match":
            animation=[line for line in output.splitlines() if "H2 graph:" in line or "H2 posed:" in line]
            if graph_map:
                animation.extend(line for line in output.splitlines() if "h3 animation:" in line)
                if env.get("HALO_H3_MODELS") == "1":
                    animation.extend(line for line in output.splitlines() if "H3 model" in line or "h3 spartan:" in line)
                    assert "H3 model: map red team" in output, animation[-8:]
                    assert re.search(r"H3 model: [1-9]\d* bound triangles, [1-9]\d* colour masked",output), animation[-8:]
                assert f"graph from {graph_map}:" in output and "Halo 3 unavailable" not in output, animation
            print(animation)
            assert set(re.findall(r"H2 posed: direction (-?[01]) ",output))=={"-1","0","1"},animation
            materials=re.search(r"H2 materials: (\d+) decoded (\d+) detailed (\d+) blended",output)
            assert materials and int(materials[1])>=int(materials[2])>0, materials
            print(materials[0])
            results=re.findall(r"H2 round: (\d-\d) tick (\d+)",output)
            assert results==[("1-0","392"),("1-1","413"),("2-1","392")],(results,[line for line in output.splitlines() if "H2 " in line][-10:])
            assert "H2 match complete: 2-1" in output
            assert output.count("H2 pickup: tick 101 row 0 ")==3
            assert output.count("H2 duel: tick 141 fired 1 hit 1 loaded 35 shield 64.000 body 45.000")==3
            for tick,expected in [(392,".B.."),(865,".BR."),(1317,"BBR.")]:
                data=(tmp_path/f"h2-view-{tick}.bmp").read_bytes()
                def scores(y):
                    result=""
                    for x in (437,461,499,523):
                        i=54+4*(y*960+x)
                        b,g,r=data[i:i+3]
                        result+="B" if b>r+100 else "R" if r>b+100 else "."
                    return result
                assert expected in (scores(32),scores(507)), (tick,scores(32),scores(507))
            print("Native Lockout match",results)
            return
        if route in ("combat", "defeat"):
            duel = re.findall(r"H2 duel: tick (\d+) fired 1 hit 1 loaded (\d+) shield ([\d.]+) body ([\d.]+)", output)
            assert len(duel) == (20 if route == "defeat" else 18), output[-2200:]
            assert duel[0] == ("141","35","64.000","45.000"), duel
            assert duel[17] == ("370","18","0.000","7.000"), duel
            if route == "defeat":
                assert "H2 pickup: tick 101 row 0 " in output and "H2 target: tick" not in output
                assert duel[-1] == ("413","16","0.000","0.000"), duel
                assert "H2 defeat: tick 413" in output and output.count("H2 duel:") == 20
                return
            assert "H2 defeat:" not in output and output.count("H2 duel:") == 18
        if route == "combat":
            assert "H2 pickup: tick 101 row 0 " in output
            assert "body 45.000 shield 70.000 delay 5.00 recharge 2.00 bullet 6.000" in output
            hits = re.findall(r"H2 target: tick (\d+) shield ([\d.]+) body ([\d.]+)", output)
            assert len(hits)==23 and hits[2]==("114","52.000","45.000"), hits
            assert "H2 recovery: tick 264 shield 52.000 body 45.000" in output
            assert "H2 recovery: tick 272 shield 61.333 body 45.000" in output
            assert "H2 recovery: tick 299 shield 70.000 body 45.000" in output
            assert hits[14]==("349","0.000","43.000") and hits[-1]==("392","0.000","0.000"), hits
            assert "H2 recovery: tick 429 shield 0.000 body 0.000" in output
            assert "H2 shot: 435 fired 1" in output and "invalid 1" not in output
            positions = {int(t): tuple(map(float,(x,y,z))) for t,x,y,z in re.findall(
                r"H2 strafe: tick (\d+) xyz ([-.\d]+) ([-.\d]+) ([-.\d]+)",output)}
            assert math.dist(positions[120],positions[137]) > .4
            assert math.dist(positions[300],positions[330]) > .65
            assert max(v[2] for v in positions.values())-min(v[2] for v in positions.values()) < .01
            # Fire into the old position, then track the moving capsule.
            assert all(f"H2 shot: {t} fired 1" in output for t in (138,140,142))
            assert not any(138<=int(t)<=142 for t,_,_ in hits)
            assert all(any(int(t)==tick for t,_,_ in hits) for tick in (300,315,330))
            # Compare both sides of the move, then death, with fixed aim in each pair.
            def crop(t, x):
                data=(tmp_path/f"h2-view-{t}.bmp").read_bytes()
                assert len(data)==54+960*540*4
                return [data[i:i+3] for y in range(150,385,3) for col in range(x,x+80,3)
                        for i in (54+4*(y*960+col),)]
            for first,last,columns in [(120,137,(160,440,620)),(380,429,(160,440))]:
                for x in columns:
                    before,after=crop(first,x),crop(last,x)
                    delta=sum(a!=b for a,b in zip(before,after))/len(before)
                    assert (delta<.02 if x==160 else delta>.35), (first,last,x,delta)
            print("Lockout battle rifle shield recovery, overflow and lethal hit:",hits[-1])
            return
        if route == "burst":
            assert re.search(r"H2 item: 0 .*\\battle_rifle\\battle_rifle ", output)
            assert "H2 pickup: tick 101 row 0 " in output
            records = re.findall(r"H2 shot: (\d+) fired (\d+) loaded (\d+) spare (\d+) reload (\d+) "
                                 r"added (\d+) hits (\d+) invalid (\d+)", output)
            # One tap, one long hold and another tap. Reload during the first
            # burst and right before the recovery boundary must be ignored.
            shots = [(int(r[0]), int(r[2])) for r in records if r[1]=="1"]
            assert shots == list(zip([110,112,114,140,142,144,201,203,205],range(35,26,-1))), records
            assert sum(int(r[6]) for r in records)==9 and all(r[7]=="0" for r in records), records
            assert [r[:6] for r in records if r[4]!="0" or r[5]!="0"] == [
                ("218","0","27","72","57","0"),("275","0","36","63","0","9")], records
            print("Lockout BR tap, hold, release and tap:", shots)
            return
        for tick, pitch in [(3, .44), (7, -.44), (11, 0)]:
            assert f"H2 view: look {tick} pitch {pitch:.4f}" in output, output[-1200:]
        assert re.search(r"H2 item: 7 .*\\needler\\needler ", output)
        pickups = re.findall(r"H2 pickup: tick (\d+) row (\d+) definition (\d+)", output)
        assert len(pickups) == 3 and pickups == [(str(t),"7",pickups[0][2]) for t in (164,181,251)], pickups
        assert re.findall(r"H2 drop: tick (\d+) row (\d+)", output) == [("172","7"),("245","7")]
        # A 90-round initial total includes the loaded magazine. The held
        # trigger cannot consume an extra shot while the reload is active.
        shots = re.findall(r"H2 shot: (\d+) fired (\d+) loaded (\d+) spare (\d+) reload (\d+) "
                           r"added (\d+) hits (\d+) invalid (\d+) z ([-.\d]+)", output)
        assert shots and all(row[7]=="0" for row in shots), shots
        assert [(int(t),int(loaded),int(spare)) for t,fired,loaded,spare,*_ in shots if fired=="1"] == [
            (188,29,60),(192,28,60),(196,27,60),(200,26,60),(203,25,60),(258,29,55)], shots
        assert [r[:6] for r in shots if r[4]!="0" or r[5]!="0"] == [
            ("209","0","25","60","30","0"),("239","0","30","55","0","5")], shots
        hits = [row for row in shots if row[6]!="0"]
        assert [int(row[0]) for row in hits] == [192,196,200,204,207,262], hits
        assert all(row[6]=="1" and abs(float(row[8])+8.370)<.01 for row in hits), hits
        def weapon_pixels(t):
            frame = (tmp_path / f"h2-view-{t}.bmp").read_bytes()
            assert len(frame) == 54 + 960*540*4
            return [frame[i:i+3] for y in range(16,524,4) for x in range(550,940,4)
                    for i in (54+4*(960*y+x),)]
        held = weapon_pixels(168)
        for t in (160, 176, 185, 224, 267):
            changed = sum(a != b for a,b in zip(held,weapon_pixels(t)))/len(held)
            assert (changed < .02 if t in (185,267) else changed > .06), (t,changed)
        # This route reaches the placed pillar after the open-ground walk.
        # A terrain-only collision path can pass all four camera checks.
        wall = re.search(r"H2 view: placed wall tick (\d+) at ([-.\d]+) ([-.\d]+)", output)
        assert wall and 119 <= int(wall[1]) <= 125, output[-1200:]
        assert math.dist((float(wall[2]), float(wall[3])), (5.3498, -1.7450)) < .05
        assert "75 placements" in output
        assert "65 lightmap pages, 12829 charted triangles" in output
        # The impact must be visible at the projected contact, even once
        # recoil has ended. Compare the same stationary camera after decay.
        def center(t):
            frame = (tmp_path / f"h2-view-{t}.bmp").read_bytes()
            return [sum(frame[i:i+3]) for y in range(258,282) for x in range(468,492)
                    for i in (54+4*(960*y+x),)]
        assert sum(a>b+50 for a,b in zip(center(262), center(267))) > 100
        frames = []
        points = []
        for tick, grounded in [(12, 1), (37, 0), (64, 1), (86, 1)]:
            hit = re.search(rf"H2 view: tick {tick} eye ([-.\d]+) ([-.\d]+) ([-.\d]+) grounded {grounded}", output)
            assert hit, output[-1000:]
            points.append(tuple(map(float, hit.groups())))
            bmp = (tmp_path / f"h2-view-{tick}.bmp").read_bytes()
            assert bmp[:2] == b"BM" and len(bmp) == 54 + 960*540*4
            # Sample central pixels, excluding the Guide and other edge overlays.
            frames.append([bmp[i:i+3] for y in range(100,440,4) for x in range(140,820,4)
                           for i in (54+4*(960*y+x),)])
        # Same grounded camera position, opposed pitch, then level again.
        for tick in (3, 7, 11):
            bmp = (tmp_path / f"h2-view-{tick}.bmp").read_bytes()
            samples = [bmp[i:i+3] for y in range(100,440,4) for x in range(140,820,4)
                       for i in (54+4*(960*y+x),)]
            delta = sum(a != b for a,b in zip(frames[0], samples))/len(samples)
            assert (delta < .05 if tick == 11 else delta > .3), (tick, delta)
        assert abs(points[1][2]-points[0][2]-1.082) < .01
        assert math.dist(points[0], points[2]) < .002
        assert abs(math.dist(points[2], points[3])-1) < .01
        changes = [sum(a != b for a,b in zip(frames[0],frame))/len(frame) for frame in frames[1:]]
        print("Lockout jump, landing, walk:", points, changes)
        assert changes[0] > .3 and changes[1] < .05 and changes[2] > .3


def test_ark_spartan_motion(tmp_path):
    """Same local Blood Gulch inputs, host executable and spawn with and without the Lockout tag."""
    import pytest
    import net_compare
    import forerunner_build

    binary = os.environ.get("HALO_DETERMINISM_BINARY")
    maps = os.environ.get("HALO_DETERMINISM_MAPS")
    h2 = os.environ.get("FORERUNNER_H2_MOVEMENT_MAPS")
    if os.name != "nt" or not binary or not maps or not h2:
        pytest.skip("needs Win64 Forerunner, CE maps and the MCC Halo 2 maps directory")
    idle = tmp_path / "idle"
    inputs = tmp_path / "jump"

    def run(name, recording=False, enabled=False, host=False):
        path = tmp_path / name / "positions"
        env = {"HALO_NETWORK_TEST": ("host:" if host else "local:") + DEFAULT_MAP + ":slayer",
               "HALO_DETERMINISM_POSITIONS": str(path)}
        if enabled:
            env["FORERUNNER_H2_MOVEMENT_MAPS"] = h2
            env["FORERUNNER_H2_CONTACTS"] = "1"
            env["HALO_H2_SPARTAN_MOTION"] = "true"
        test_determinism.play(binary, maps, str(tmp_path), name, "record" if recording else "replay",
                              str(idle if recording else inputs), DEFAULT_MAP, 210, SEED,
                              bot=False, extra_env=env)
        positions = read_positions(path)
        assert set(range(69, 180)).issubset(positions)
        return positions

    def jump(tick, action):
        action[0] = JUMP if tick in (0, 1) else 0
        return action

    from pathlib import Path
    with net_compare.qa_batch(tmp_path, "headless multiplayer"), \
            forerunner_build.scratch_admission(Path(ROOT), 700 * 1024**2):
        run("idle_run", recording=True)
        script_recording(read_recording(idle), inputs, jump, 70)
        classic = run("classic")
        spartan = run("spartan", enabled=True)
        server = run("server", enabled=True, host=True)
    for label, track in (("classic", classic), ("spartan", spartan), ("server", server)):
        rise, alive = peak_rise(track, 69)
        print(label, rise, track[69][:3], track[179][:3])
        assert alive and abs(track[179][2] - track[69][2]) < 0.001
        assert abs(rise - (1.086 if label == "spartan" else 0.653)) < 0.01
    # A wider capsule settles slightly higher or lower on sloped ground.
    assert max(abs(a-b) for a,b in zip(classic[69][:3], spartan[69][:3])) < 0.0002
    log = (tmp_path / "spartan/out.log").read_text(errors="replace")
    assert "H2 movement: Lockout bipd" in log
    assert "capsule standing 0.72500 crouching 0.50000 radius 0.17500" in log
    assert "Lockout surfaces 3162 starts 66 collected 66 landed 66 " in log
    assert "H2 movement:" not in (tmp_path / "server/out.log").read_text(errors="replace")


def test_tricks(tmp_path):
    """pytest: every trick, when a build and maps are named (CI has no maps)."""
    import pytest

    binary = os.environ.get("HALO_DETERMINISM_BINARY")
    maps = os.environ.get("HALO_DETERMINISM_MAPS")
    if not binary or not maps or not os.path.exists(binary) or \
            not os.path.exists(os.path.join(maps, f"{DEFAULT_MAP}.map")):
        pytest.skip("no build or maps (HALO_DETERMINISM_BINARY, HALO_DETERMINISM_MAPS)")
    problems, _ = run_tricks(binary, maps, str(tmp_path), list(TRICKS))
    assert not problems, "\n".join(problems)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--binary", default=os.path.join(ROOT, "build", "linux", "halo"))
    parser.add_argument("--maps", required=True, help="a folder of the stock Xbox maps")
    parser.add_argument("--map", default=DEFAULT_MAP)
    parser.add_argument("--trick", action="append", choices=sorted(TRICKS), help="(default: all)")
    parser.add_argument("--trace", action="store_true", help="print each run's ticks")
    parser.add_argument("--work", default=os.path.join(ROOT, "build", "tricks"))
    args = parser.parse_args()
    if not os.path.exists(os.path.join(args.maps, f"{args.map}.map")):
        print(f"tricks: no {args.map}.map in {args.maps}: skipped")
        return 0
    try:
        problems, results = run_tricks(args.binary, args.maps, args.work, args.trick or list(TRICKS),
            args.map, args.trace)
    except RuntimeError as error:
        print(f"tricks: {error}")
        return 1
    for line in results + problems:
        print(f"tricks: {line}")
    if problems:
        print(f"tricks: FAILED (runs in {args.work})")
        return 1
    print("tricks: passed")
    return 0


if __name__ == "__main__":
    sys.exit(main())
