"""net_compare.py's reading and judging of the network test's logs, on
logs written here (playing a game needs the retail maps: NETCODE.md)."""
import argparse
import ctypes
import os
import re
import signal
import subprocess
import sys
import time
from pathlib import Path
from types import SimpleNamespace

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parent))

import net_compare  # noqa: E402


def player(index, x, y=10.0, z=0.5, *, dead=False, kills=0, deaths=0, grenades="2/2", rounds=60, team=0, machine=0):
    if dead:
        return f" player {index}: dead s{kills} k{kills} d{deaths} f0 t{team} m{machine}"
    return (f" player {index}: ({x:.3f} {y:.3f} {z:.3f}) h1.00/1.00 g{grenades} w a51/-3 f55 l51/-3 as140/120 st4 "
            f"thr0.93 501:{rounds} 4e2:8 s{kills} k{kills} d{deaths} f0 t{team} m{machine}")


def line(tick, players, drift=(30, 0, 0.0, 0.0), local=0):
    return (f"halo-linux: network test: tick {tick}{''.join(players)} | items 12 (+0 -0 !0 x0) | playing to 25 | "
            f"sent 10 received 10 corrected 0 | hits 0 dealt 0 rejected 0 replayed 0 | local {local} camera "
            f"(1.0 2.0 3.0) respawn 0 | drift {drift[0]} {drift[1]} {drift[2]:.6f} {drift[3]:.6f}\n")


def test_latest_tick_dense_campaign(tmp_path):
    log = tmp_path / "host.txt"
    assert net_compare.latest_tick(log) is None
    trace = b"network test: actor 1472 host\n" * 10000
    log.write_bytes(line(1620, []).encode() + line(1472, []).encode() + trace + b"network test: tick 17")
    assert net_compare.latest_tick(log) == 1472
    # Split both the prefix and the number, then leave a malformed later marker.
    marker = b"network test: tick 1740 player 0: dead\n"
    for split in (6, marker.index(b"40")):
        tail = marker[split:] + b"network test: tick invalid\n"
        log.write_bytes(marker[:split] + tail.ljust(65536, b"x"))
        assert net_compare.latest_tick(log) == 1740
    log.write_bytes(trace)
    assert net_compare.latest_tick(log) is None


def write_logs(tmp_path, seconds=40, client_shift=0.0, drift=lambda second: (30, 0, 0.0, 0.0),
               client_player_1=None):
    host = tmp_path / "host.log"
    client = tmp_path / "client.log"
    with open(host, "w") as host_log, open(client, "w") as client_log:
        host_log.write("halo-linux: network test: player 0 is named Player\n")
        for second in range(1, seconds + 1):
            tick = second * net_compare.TICKS_PER_SECOND
            x = second * 2.0
            host_log.write(line(tick, [player(0, x), player(1, -x, machine=1)], drift(second), local=0))
            other = client_player_1(second) if client_player_1 else player(1, -x + client_shift, machine=1)
            client_log.write(line(tick, [player(0, x + client_shift), other], local=1))
    return host, client


def judge(host, client, **tolerances):
    arguments = argparse.Namespace(seconds=30, skip=3)
    merged = dict(net_compare.TOLERANCES)
    merged.update(tolerances)
    return net_compare.judge_run(host, client, arguments, merged)


def test_reads_a_line():
    players = net_compare.parse_players(player(0, 1.5) + player(1, 0, dead=True, deaths=2))
    assert players[0]["position"] == (1.5, 10.0, 0.5)
    assert players[0]["weapons"] == [("501", 60), ("4e2", 8)]
    assert players[0]["grenades"] == (2, 2)
    assert players[1] == {"alive": False, "score": 0, "kills": 0, "deaths": 2, "ff": 0, "team": 0, "machine": 0}


def test_magazine_evidence_on_first_disagreement(tmp_path):
    host, client = write_logs(tmp_path, client_player_1=lambda second:
                              player(1, -second * 2.0, machine=1, rounds=79 if second >= 4 else 60))
    baseline = judge(host, client)
    for path, tick, local, reserve, weapon in ((host, 120, -1, 50, "abab0032"), (client, 121, 0, 69, "abcd0032")):
        prefix = f"network test: magazine {tick} player 1 local {local}"
        rows = (f"{prefix} slot 0 unit e2c70026 weapon {weapon} definition 12340501 loaded 10 "
                f"reserve {reserve} state 0 fired 113 age 0.0000\n"
                f"{prefix} slot 2 unit e2c70026 weapon 000000ff definition 123404e2 loaded 5 "
                "reserve 3 state 1 fired -1 age 0.1234\n")
        path.write_text(path.read_text().replace("network test: tick 120 ", rows + f"network test: tick {tick} "))

    result = judge(host, client)
    assert result["figures"]["mismatches"] == baseline["figures"]["mismatches"]
    assert len(result["divergences"]) == len(baseline["divergences"]) == 1
    first = result["divergences"][0]
    assert first["field"] == "rounds" and first["tick"] == 120 and first["seconds"] == 6
    assert "host tick 120 local -1" in first["detail"] and "client tick 121 local 0" in first["detail"]
    assert "weapon abab0032" in first["detail"] and "weapon abcd0032" in first["detail"]
    assert "loaded 10 reserve 50" in first["detail"] and "loaded 10 reserve 69" in first["detail"]
    assert "slot 2" in first["detail"] and "fired 113" in first["detail"]


def test_magazine_evidence_cannot_cross_samples(tmp_path):
    log = tmp_path / "items.log"
    row = ("network test: magazine 30 player 1 local 0 slot 0 unit e2c70026 weapon abab0032 "
           "definition 12340501 loaded 10 reserve 50 state 0 fired -1 age 0.0000\n")
    tick = line(30, [player(1, 0)])
    other = row.replace("slot 0", "slot 1").replace("0501", "04e2").replace("10 reserve 50", "5 reserve 3")
    for text in (row + tick, row + other + tick + tick, row + other + tick.replace("tick 30", "tick 31"),
                 row + other.replace("reserve 3", "reserve 4") + tick, row + other.replace("04e2", "0501") + tick,
                 row + other.replace("player 1", "player 0") + tick, row + other.replace("slot 1", "slot 0") + tick):
        log.write_text(text)
        samples, _, errors = net_compare.parse_log(log)
        assert not errors
        assert "magazines" not in next(iter(samples.values()))["players"][1]


def test_extended_grenade_counts(tmp_path):
    host, client = write_logs(tmp_path)
    for path in (host, client):
        path.write_text(path.read_text().replace(" g2/2 ", " g2/0/1/3 "))
    assert net_compare.parse_log(host)[0][30]["players"][0]["grenades"] == (2, 0, 1, 3)
    result = judge(host, client)
    assert not result["problems"] and not result["divergences"]
    client.write_text(client.read_text().replace(" g2/0/1/3 ", " g2/0/1/2 "))
    result = judge(host, client)
    assert not result["problems"]
    assert {(d["player"], d["field"]) for d in result["divergences"]} == {
        (0, "grenades"), (1, "grenades")}


@pytest.mark.parametrize("counts", ["2/0/1", "2/0/1/3/0"])
def test_invalid_grenade_counts(counts):
    with pytest.raises(ValueError, match="unreadable player"):
        net_compare.parse_players(player(0, 1.5, grenades=counts))


@pytest.mark.parametrize("alive_seconds,local,expected", [
    ((), 1, 0),                   # registered but never spawned
    ((1, 2), 1, 0),               # alive only before the measured interval
    (range(20, 41), 1, 21),       # late spawn
    (range(1, 41), 0, 0),         # two host logs cannot prove a guest spawn
])
def test_guest_spawn_required(tmp_path, alive_seconds, local, expected):
    host, client = tmp_path / "host.log", tmp_path / "client.log"
    for path, slot in ((host, 0), (client, local)):
        path.write_text("".join(
            line(second * net_compare.TICKS_PER_SECOND,
                 [player(0, second), player(1, -second, dead=second not in alive_seconds, machine=1)],
                 local=slot)
            for second in range(1, 41)))
    result = judge(host, client)
    assert not result["divergences"]
    assert result["figures"]["client_alive_samples"] == expected
    if expected:
        assert not result["problems"]
    else:
        assert len(result["problems"]) == 1
        assert "alive on both peers" in result["problems"][0]


def test_transient_seat_difference_retains_worst_sample(tmp_path):
    def guest(second):
        delta = {1: 300, 9: 228, 23: 3}.get(second, 0)
        row = player(1, -second * 2 + delta, machine=1)
        return row.replace(" g2/2", " riding g2/2") if delta else row

    result = judge(*write_logs(tmp_path, client_player_1=guest))
    assert not result["problems"] and not result["divergences"]
    assert result["figures"]["position_max"] == 228
    assert result["figures"]["position_peak"] == {
        "player": 1, "host_tick": 270, "client_tick": 270,
        "host": (-18, 10, 0.5), "client": (210, 10, 0.5),
        "host_riding": False, "client_riding": True,
    }
    detail = next(line for line in net_compare.describe(result) if "position peak player 1" in line)
    assert "host tick 270" in detail and "riding=False" in detail
    assert "client tick 270" in detail and "riding=True" in detail


def test_position_peak_retains_guest_host_clock(tmp_path):
    host, guest = write_logs(tmp_path, client_shift=3)
    for path, offset in ((host, None), (guest, 1)):
        rows = path.read_text().splitlines()
        path.write_text("".join(f"{row} | host_tick {i * 30 + offset if offset else -1}\n"
                                for i, row in enumerate(rows, 1)))
    result = judge(host, guest)
    assert result["divergences"], "clock context must not excuse sustained drift"
    peak = result["figures"]["position_peak"]
    assert peak["latest_host_tick"] == peak["client_tick"] + 1
    assert "latest_host_tick" not in net_compare.parse_log(host)[0][30]
    assert any(f"latest host tick received {peak['latest_host_tick']}" in row
               for row in net_compare.describe(result))


def test_in_step(tmp_path):
    result = judge(*write_logs(tmp_path, client_shift=0.1))
    assert not result["problems"] and not result["divergences"]
    assert "position_peak" not in result["figures"]
    assert not any("position peak" in line for line in net_compare.describe(result))


@pytest.mark.parametrize("one_match", [False, True])
def test_sparse_matching_seconds_cannot_pass(tmp_path, one_match):
    host, client = write_logs(tmp_path)
    host.write_text(re.sub(r"network test: tick (\d+)",
        lambda match: "network test: tick " + str(int(match[1]) +
            (0 if one_match and int(match[1]) == 600 else 3)), host.read_text()))
    result = judge(host, client)
    assert result["figures"]["seconds"] == int(one_match)
    assert any("seconds matched between peers" in problem for problem in result["problems"])


@pytest.mark.parametrize("missing", [{5, 9, 13}, {5, 9, 13, 14, 15}])
def test_reappearing_player_breaks_absence_streak(tmp_path, missing):
    host, client = write_logs(tmp_path, client_player_1=lambda second:
        "" if second in missing else player(1, -second * 2.0, machine=1))
    result = judge(host, client, persist=3)
    assert result["figures"]["mismatches"]["present"] == len(missing)
    assert [(d["field"], d["tick"]) for d in result["divergences"]] == (
        [("present", 13 * net_compare.TICKS_PER_SECOND)] if 15 in missing else [])


def test_position_apart(tmp_path):
    result = judge(*write_logs(tmp_path, client_shift=2.5))
    first = result["divergences"][0]
    assert first["field"] == "position" and first["tick"] == 3 * net_compare.TICKS_PER_SECOND


def test_a_second_apart_is_lag(tmp_path):
    host, client = write_logs(tmp_path, client_player_1=lambda second: player(
        1, -second * 2.0 + (5.0 if second == 10 else 0.0), machine=1))
    assert not judge(host, client)["divergences"]


def test_deaths_apart(tmp_path):
    host, client = write_logs(tmp_path, client_player_1=lambda second: player(
        1, -second * 2.0, deaths=1 if second >= 20 else 0, machine=1))
    first = judge(host, client)["divergences"][0]
    assert (first["player"], first["field"], first["tick"]) == (1, "deaths", 20 * net_compare.TICKS_PER_SECOND)


def test_drift_now_and_then_passes(tmp_path):
    result = judge(*write_logs(tmp_path, drift=lambda second: (30, 12, 0.003, 0.04) if second % 5 == 0 else (30, 1, 0.0, 0.0)))
    assert not result["divergences"]


def test_host_gather_context_preserves_drift_verdict(tmp_path):
    host, client = write_logs(tmp_path, drift=lambda second: (30, 30, 3.5, 102.0)
                              if second == 10 else (30, 28, 0.003, 0.04))
    before = judge(host, client)
    token = "halo-linux: network test: tick 300 "
    host.write_text(host.read_text().replace(token,
        "halo-linux: network test: the host brings player 1 near the first\n" + token))
    after = judge(host, client)
    assert after["divergences"] == before["divergences"] and after["divergences"]
    drift = after["drift"]
    assert drift["gather_intervals"] == [{"end_tick": 300, "players": [1], "largest": 102.0}]
    assert drift["largest_without_gather"] == 0.04
    for key in ("samples", "apart", "mean", "largest"):
        assert drift[key] == before["drift"][key]


def test_drift_every_second_fails(tmp_path):
    result = judge(*write_logs(tmp_path, drift=lambda second: (30, 28, 0.0015, 0.003) if second > 8 else (30, 0, 0.0, 0.0)))
    first = result["divergences"][0]
    assert (first["player"], first["field"], first["tick"]) == (1, "drift", 9 * net_compare.TICKS_PER_SECOND)


def test_no_drift_figures_is_a_problem(tmp_path):
    host, client = write_logs(tmp_path)
    host.write_text(host.read_text().replace(" | drift 30 0 0.000000 0.000000", ""))
    assert any("prediction drift cannot be verified" in problem for problem in judge(host, client)["problems"])


# ---------- the exit status, the tolerances, the copies' folders and processes


def test_a_fail_is_not_masked_by_an_error():
    assert net_compare.exit_status(["PASS", "ERROR", "FAIL"]) == 1
    assert net_compare.exit_status(["FAIL", "ERROR"]) == 1
    assert net_compare.exit_status(["PASS", "ERROR"]) == 2
    assert net_compare.exit_status(["PASS", "PASS"]) == 0
    assert net_compare.exit_status([]) == 0


@pytest.mark.parametrize("setting, expected", [
    ("persist=4", ("persist", 4)),
    ("position=1.5", ("position", 1.5)),
    ("drift_share=0.7", ("drift_share", 0.7)),
])
def test_tolerance_read(setting, expected):
    assert net_compare.parse_tolerance(setting) == expected


@pytest.mark.parametrize("setting, reason", [
    ("persist=3.5", "whole number"),
    ("position=far", "a number"),
    ("position=nan", "finite"),
    ("aim=-1", "negative"),
    ("drift_share=1.5", "from 0 to 1"),
    ("speed=1", "no tolerance"),
    ("persist", "NAME=VALUE"),
])
def test_tolerance_refused(setting, reason):
    with pytest.raises(ValueError, match=reason):
        net_compare.parse_tolerance(setting)


def test_tolerance_reported_without_a_traceback(tmp_path):
    result = subprocess.run([sys.executable, str(Path(net_compare.__file__)), "--tolerance", "persist=3.5",
                             "--compare", "a", "b"], capture_output=True, text=True)
    assert result.returncode == 2
    assert "persist takes a whole number" in result.stderr and "Traceback" not in result.stderr


def make_data(tmp_path):
    data = tmp_path / "data"
    (data / "maps").mkdir(parents=True)
    return data


@pytest.mark.parametrize("relative_work", [False, True])
def test_copy_of_a_flat_folder(tmp_path, monkeypatch, relative_work):
    build = tmp_path / "build"
    build.mkdir()
    (build / "halo").write_text("#!/bin/sh\n")
    (build / "libSDL3.so.0").write_text("")
    (build / "SDL3.dll").write_text("runtime library")
    (build / "config.toml").write_text("")
    for directory in ("obj", "third_party", "source"):
        (build / directory).mkdir()
        (build / directory / "not-runtime").write_text("do not copy")
    data = make_data(tmp_path)
    (data / "maps" / "test.map").write_text("original map")
    (data / "maps_ce").mkdir()
    (data / "maps_ce" / "test.map").write_text("original CE map")
    monkeypatch.chdir(tmp_path)
    work = Path("work") if relative_work else tmp_path / "work"
    copy = net_compare.prepare_copy(work, "A", build / "halo", data)
    assert copy["executable"] == tmp_path / "work/A/bin/halo"
    assert copy["data"] == tmp_path / "work/A/data"
    assert copy["saves"] == tmp_path / "work/A/saves"
    assert not (tmp_path / "work/A/bin/config.toml").exists()
    if os.name == "nt":
        assert not copy["executable"].samefile(build / "halo")
        assert not (copy["data"] / "maps").is_symlink()
        assert not (copy["executable"].parent / "SDL3.dll").samefile(build / "SDL3.dll")
        assert not any((copy["executable"].parent / name).exists() for name in ("obj", "third_party", "source"))
        copy["executable"].write_text("changed executable")
        (copy["data"] / "maps" / "test.map").write_text("changed map")
        (copy["data"] / "maps_ce" / "test.map").write_text("changed CE map")
        assert (build / "halo").read_text() == "#!/bin/sh\n"
        assert (data / "maps" / "test.map").read_text() == "original map"
        assert (data / "maps_ce" / "test.map").read_text() == "original CE map"
    else:
        assert (tmp_path / "work/A/bin/libSDL3.so.0").resolve() == build / "libSDL3.so.0"
        assert (copy["data"] / "maps").is_symlink()


@pytest.mark.skipif(os.name != "nt", reason="Windows copies native payloads")
@pytest.mark.parametrize("old", ["bin/halo", "data/maps/test.map"])
def test_retained_payload_cannot_silently_replace_current_input(tmp_path, old):
    build = tmp_path / "build"
    build.mkdir()
    (build / "halo").write_text("new build")
    data = make_data(tmp_path)
    work = tmp_path / "work"
    previous = work / "A" / old
    previous.parent.mkdir(parents=True)
    previous.write_text("old payload")
    with pytest.raises(SystemExit, match="fresh work folder"):
        net_compare.prepare_copy(work, "A", build / "halo", data)
    assert previous.read_text() == "old payload"


def test_new_copy_payloads_are_removed_without_losing_logs(tmp_path):
    build = tmp_path / "build"
    build.mkdir()
    (build / "halo").write_text("disposable executable")
    data = make_data(tmp_path)
    work = tmp_path / "work"
    logs = work / "runs"
    logs.mkdir(parents=True)
    (logs / "host.log").write_text("required evidence")
    args = SimpleNamespace(a=build / "halo", b=None, data=data, b_data=None,
                           a_wrapper="", b_wrapper="", keep_runtime=False)
    with net_compare.prepared_copies(work, args):
        assert (work / "A/data/maps").exists()
    assert not (work / "A").exists() and not (work / "B").exists()
    assert (logs / "host.log").read_text() == "required evidence"
    assert (build / "halo").read_text() == "disposable executable"
    assert (data / "maps").is_dir()


def test_partial_preparation_is_cleaned_up(tmp_path):
    build = tmp_path / "build"
    build.mkdir()
    (build / "halo").write_text("disposable executable")
    data = make_data(tmp_path)
    work = tmp_path / "work"
    work.mkdir()
    args = SimpleNamespace(a=build / "halo", b=build / "missing", data=data, b_data=None,
                           a_wrapper="", b_wrapper="", keep_runtime=False)
    with pytest.raises(SystemExit):
        with net_compare.prepared_copies(work, args):
            pytest.fail("missing executable admitted")
    assert not (work / "A").exists() and not (work / "B").exists()


def test_interruption_removes_new_peer_copies(tmp_path):
    build = tmp_path / "build"
    build.mkdir()
    (build / "halo").write_text("disposable executable")
    data = make_data(tmp_path)
    work = tmp_path / "work"
    work.mkdir()
    args = SimpleNamespace(a=build / "halo", b=None, data=data, b_data=None,
                           a_wrapper="", b_wrapper="", keep_runtime=False)
    with pytest.raises(KeyboardInterrupt):
        with net_compare.prepared_copies(work, args):
            raise KeyboardInterrupt()
    assert not (work / "A").exists() and not (work / "B").exists()


@pytest.mark.parametrize("keep_runtime,preexisting", [(True, False), (False, True)])
def test_runtime_retention_is_explicit_or_preexisting(tmp_path, keep_runtime, preexisting):
    build = tmp_path / "build"
    build.mkdir()
    (build / "halo").write_text("disposable executable")
    data = make_data(tmp_path)
    work = tmp_path / "work"
    work.mkdir()
    if preexisting:
        (work / "A").mkdir()
        (work / "A/user.txt").write_text("preserve")
    args = SimpleNamespace(a=build / "halo", b=None, data=data, b_data=None,
                           a_wrapper="", b_wrapper="", keep_runtime=keep_runtime)
    with net_compare.prepared_copies(work, args):
        pass
    assert (work / "A").exists()
    assert (work / "B").exists() == keep_runtime
    if preexisting:
        assert (work / "A/user.txt").read_text() == "preserve"


@pytest.mark.parametrize("source", ["build", "data"])
def test_nested_staging_is_refused(tmp_path, source):
    build = tmp_path / "build"
    build.mkdir()
    (build / "halo").write_text("disposable executable")
    data = make_data(tmp_path)
    nested = (build if source == "build" else data) / "nested"
    with pytest.raises(SystemExit):
        net_compare.prepare_copy(nested, "A", build / "halo", data)
    assert not nested.exists()


@pytest.mark.skipif(os.name != "nt", reason="Windows command-line quoting")
def test_windows_wrapper_keeps_paths_and_quoted_arguments():
    arguments = [r"C:\Program Files\Python\python.exe", r"D:\test dir\wrapper.py", "a quoted \"word\"", ""]
    assert net_compare.wrapper_arguments(subprocess.list2cmdline(arguments)) == arguments


def environment_of(window=False, display=None):
    args = argparse.Namespace(start=8.0, seconds=60, skip=3, events=False, window=window, display=display)
    copy = {"data": Path("/data"), "saves": Path("/saves")}
    return net_compare.copy_environment(copy, "127.0.0.210", "127.0.0.211", "join", 1, args, [])


@pytest.mark.parametrize("name", ["forerunner.exe", "halo.exe"])
def test_hidden_latest_settings(monkeypatch, tmp_path, name):
    monkeypatch.setattr(net_compare, "ROOT", tmp_path)
    command = [str(tmp_path / "Latest" / name)]
    env = {"HALO_SAVE_ROOT": "saves", "HALO_HIDDEN_WINDOW": "1"}
    isolated = net_compare.hidden_client_environment(command, env, tmp_path)
    assert isolated["HALO_CONFIG_FILE"] == str((tmp_path / "saves/config.toml").resolve())
    assert isolated["HALO_VR"] == "0" and "HALO_VR" not in env
    explicit = dict(env, HALO_CONFIG_FILE="private.toml", HALO_VR="1")
    assert net_compare.hidden_client_environment(command, explicit, tmp_path) == explicit
    assert net_compare.hidden_client_environment(command, {}, tmp_path) == {}
    assert net_compare.hidden_client_environment(["stage/halo.exe"], env, tmp_path) == env
    with pytest.raises(ValueError):
        net_compare.hidden_client_environment(command, dict(env, HALO_SAVE_ROOT="Latest"), tmp_path)


def test_private_loopback_runs_disable_background_reporting():
    environment = environment_of()
    assert environment["HALO_NET_JOIN_FROM_CLIPBOARD"] == "never"
    for name in ("HALO_USAGE_STATS", "HALO_NET_REPORT_HOSTED", "HALO_NET_REPORT_GAMES",
                 "HALO_NET_REPORT_EVENTS", "HALO_MAP_TORRENTS", "HALO_WORKSHOP_MAPS",
                 "HALO_DISCORD_REGISTER_LAUNCH"):
        assert environment[name] == "false"
    assert environment["HALO_CRASH_REPORTS"] == "no"


def test_headless_copies_have_no_display(monkeypatch):
    monkeypatch.setenv("DISPLAY", ":0")
    monkeypatch.setenv("WAYLAND_DISPLAY", "wayland-0")
    environment = environment_of()
    assert "DISPLAY" not in environment and "WAYLAND_DISPLAY" not in environment
    assert environment["HALO_NULL_RENDERER"] == "1" and environment["SDL_VIDEO_DRIVER"] == "dummy"


def test_window_display(monkeypatch):
    monkeypatch.setenv("DISPLAY", ":0")
    monkeypatch.setenv("WAYLAND_DISPLAY", "wayland-0")
    assert environment_of(window=True)["DISPLAY"] == ":0"
    environment = environment_of(window=True, display=":99")
    assert environment["DISPLAY"] == ":99" and "WAYLAND_DISPLAY" not in environment
    assert environment["SDL_VIDEO_DRIVER"] == "x11" and environment["HALO_HIDDEN_WINDOW"] == "1"


# a copy that ignores SIGTERM and starts a process of its own, as a game
# under a wrapper might: each writes its PID
FAKE_GAME = """#!/bin/sh
trap '' TERM
sleep 300 &
echo $$ $! >> "{pids}"
while :; do sleep 1; done
"""


def alive(pid):
    if os.name == "nt":
        from ctypes import wintypes

        kernel = ctypes.WinDLL("kernel32", use_last_error=True)
        kernel.OpenProcess.argtypes = (wintypes.DWORD, wintypes.BOOL, wintypes.DWORD)
        kernel.OpenProcess.restype = wintypes.HANDLE
        kernel.WaitForSingleObject.argtypes = (wintypes.HANDLE, wintypes.DWORD)
        kernel.WaitForSingleObject.restype = wintypes.DWORD
        kernel.CloseHandle.argtypes = (wintypes.HANDLE,)
        handle = kernel.OpenProcess(0x100000, False, pid)  # SYNCHRONIZE
        if not handle:
            if ctypes.get_last_error() == 87:  # ERROR_INVALID_PARAMETER: no such PID
                return False
            raise ctypes.WinError(ctypes.get_last_error())
        try:
            return kernel.WaitForSingleObject(handle, 0) == 258  # WAIT_TIMEOUT
        finally:
            kernel.CloseHandle(handle)
    try:
        os.kill(pid, 0)
    except ProcessLookupError:
        return False
    # (a zombie waiting for its parent is gone)
    try:
        return Path(f"/proc/{pid}/stat").read_text().split(") ", 1)[1][0] != "Z"
    except OSError:
        return False


def wait_for(condition, seconds=10.0):
    deadline = time.monotonic() + seconds
    while time.monotonic() < deadline:
        if condition():
            return True
        time.sleep(0.1)
    return condition()


def fake_game(tmp_path):
    pids = tmp_path / "pids"
    game = tmp_path / "game" / "halo"
    game.parent.mkdir()
    game.write_text(FAKE_GAME.format(pids=pids))
    game.chmod(0o755)
    return game, pids


def read_pids(pids):
    return [int(pid) for pid in pids.read_text().split()] if pids.exists() else []


@pytest.mark.skipif(os.name == "nt", reason="POSIX sessions and signals")
def test_stop_ends_the_copy_and_what_it_started(tmp_path):
    game, pids = fake_game(tmp_path)
    process = net_compare.start([str(game)])
    assert wait_for(lambda: len(read_pids(pids)) == 2)
    assert os.getpgid(process.pid) == process.pid  # (a session, and a group, of its own)
    net_compare.stop(process)
    assert process not in net_compare.RUNNING
    assert wait_for(lambda: not any(alive(pid) for pid in read_pids(pids)))


@pytest.mark.skipif(os.name == "nt", reason="POSIX sessions and signals")
@pytest.mark.parametrize("number", [getattr(signal, name) for name in ("SIGTERM", "SIGHUP", "SIGINT")
                                    if hasattr(signal, name)])
def test_the_tool_stopped_leaves_no_copy(tmp_path, number):
    game, pids = fake_game(tmp_path)
    tool = subprocess.Popen([sys.executable, str(Path(net_compare.__file__)), "--a", str(game), "--data",
                             str(make_data(tmp_path)), "--work", str(tmp_path / "work"), "--maps", "bloodgulch",
                             "--seconds", "30", "--timeout", "60"],
                            stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
    try:
        # (the host and the client, each with its child)
        assert wait_for(lambda: len(read_pids(pids)) == 4, 20)
        tool.send_signal(number)
        _, errors = tool.communicate(timeout=30)
    finally:
        if tool.poll() is None:
            tool.kill()
    assert tool.returncode == 128 + number, errors
    assert f"stopped by signal {int(number)}" in errors and "Traceback" not in errors
    assert not [pid for pid in read_pids(pids) if alive(pid)]


@pytest.mark.skipif(not sys.platform.startswith("linux"), reason="Linux PR_SET_PDEATHSIG")
def test_a_copy_dies_with_a_killed_tool(tmp_path):
    # (SIGKILL cannot be caught: the kernel ends the copies, PR_SET_PDEATHSIG;
    # what a copy started is its own, and the test's to end)
    game, pids = fake_game(tmp_path)
    tool = subprocess.Popen([sys.executable, str(Path(net_compare.__file__)), "--a", str(game), "--data",
                             str(make_data(tmp_path)), "--work", str(tmp_path / "work"), "--maps", "bloodgulch"],
                            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    try:
        assert wait_for(lambda: len(read_pids(pids)) == 4, 20)
        tool.kill()
        tool.wait(timeout=10)
        copies = read_pids(pids)[0::2]
        assert wait_for(lambda: not any(alive(pid) for pid in copies))
    finally:
        for pid in read_pids(pids)[0::2]:
            try:
                os.killpg(pid, signal.SIGKILL)
            except ProcessLookupError:
                pass


SAFE = dict(cpu=15, gpu=5, ram=16384, commit=16384, vram=8192, disk=65536)


@pytest.fixture
def idle_pc(tmp_path, monkeypatch):
    # A real queued build can run this suite. The simulated occupied
    # slot is deliberately never released during the refusal check.
    monkeypatch.delenv("FORERUNNER_QUEUE_LATEST", raising=False)
    monkeypatch.setenv("LOCALAPPDATA", str(tmp_path))
    monkeypatch.setattr(net_compare, "resource_sample", lambda paths, **kwargs: SAFE)
    return tmp_path / "Spark-Forerunner-intensive-v1.lock"


@pytest.mark.skipif(os.name != "nt", reason="Windows shared admission")
@pytest.mark.parametrize("fail", [False, True])
def test_latest_owns_one_slot_through_install(idle_pc, monkeypatch, fail):
    import subprocess
    from contextlib import nullcontext
    import forerunner_build as build
    import forerunner_playtest as playtest
    root = idle_pc.parent
    (root / "Latest").mkdir()
    monkeypatch.setattr(playtest, "require_idle_playtest", lambda directory: None)
    monkeypatch.setattr(playtest, "update_source", lambda folder: ("c" * 40, "snapshot"))
    monkeypatch.setattr(build, "scratch_admission", lambda *args: nullcontext())
    phases = []

    def compile_game(*args, **kwargs):
        assert idle_pc.exists() and not net_compare._session.graphics
        phases.append("build")
        return subprocess.CompletedProcess([], 0)

    def verify(folder, *, source, odst_payload=None):
        assert idle_pc.exists() and source == ("c" * 40, "snapshot")
        assert odst_payload == (root / "kit" if fail else None)
        with net_compare.qa_batch(folder, "update smoke") as watch:
            assert watch.graphics
            phases.append("verify")
            if fail:
                raise OSError("smoke refused")
        assert idle_pc.exists()
        phases.append("install")

    monkeypatch.setattr(net_compare, "run_owned", compile_game)
    monkeypatch.setattr(playtest, "verify_and_install_windows64", verify)
    if fail:
        with pytest.raises(OSError, match="smoke refused"):
            playtest.update_windows64(root, sys.executable, odst_payload=root / "kit")
    else:
        playtest.update_windows64(root, sys.executable)
    assert phases == (["build", "verify"] if fail else ["build", "verify", "install"])
    assert not idle_pc.exists()
    with net_compare.qa_batch(root, "build"):
        assert idle_pc.exists()


def windows_fake_game(tmp_path):
    pids = tmp_path / "pids"
    game = tmp_path / "game" / "halo.py"
    game.parent.mkdir()
    game.write_text(
        "import os, subprocess, sys, time\n"
        "child = subprocess.Popen([sys.executable, '-c', 'import time; time.sleep(300)'])\n"
        f"with open({str(pids)!r}, 'a') as output:\n"
        "    output.write(f'{os.getpid()} {child.pid}\\n')\n"
        "if '--exit-wrapper' not in sys.argv:\n"
        "    time.sleep(300)\n"
    )
    return game, pids


@pytest.mark.skipif(os.name != "nt", reason="Windows job ownership")
@pytest.mark.parametrize("exit_wrapper", [False, True])
def test_windows_stop_ends_the_whole_tree(idle_pc, tmp_path, exit_wrapper):
    game, pids = windows_fake_game(tmp_path)
    command = [sys.executable, str(game)] + (["--exit-wrapper"] if exit_wrapper else [])
    process = net_compare.start(command)
    try:
        assert wait_for(lambda: len(read_pids(pids)) == 2)
        if exit_wrapper:
            process.wait(timeout=10)
            assert alive(read_pids(pids)[1])
    finally:
        net_compare.stop(process)
    assert process not in net_compare.RUNNING
    assert wait_for(lambda: not any(alive(pid) for pid in read_pids(pids)))


@pytest.mark.skipif(os.name != "nt", reason="Windows suspended process assignment")
def test_windows_assignment_failure_never_runs_the_copy(idle_pc, tmp_path, monkeypatch):
    game, pids = windows_fake_game(tmp_path)

    def refuse(job, process):
        raise OSError("job assignment refused")

    before = list(net_compare.RUNNING)
    monkeypatch.setattr(net_compare.WindowsJob, "assign", refuse)
    with pytest.raises(OSError, match="job assignment refused"):
        net_compare.start([sys.executable, str(game)])
    assert not pids.exists()
    assert net_compare.RUNNING == before


@pytest.mark.skipif(os.name != "nt", reason="Windows suspended process cleanup")
def test_windows_missing_executable_leaves_no_running_copy(idle_pc, tmp_path):
    before = list(net_compare.RUNNING)
    with pytest.raises(OSError):
        net_compare.start([str(tmp_path / "missing.exe")])
    assert net_compare.RUNNING == before


@pytest.mark.parametrize("field,value", [("gpu", 95), ("wake_lag_ms", 500), ("ram", 8191),
                                         ("commit", 8191), ("vram", 0), ("disk", 12287)])
def test_admission_limits(field, value):
    assert not net_compare.resource_pressure(SAFE, admission=True)
    assert net_compare.resource_pressure({**SAFE, field: value}, admission=True)


@pytest.mark.skipif(os.name != "nt", reason="Windows shared admission")
@pytest.mark.parametrize("operation", ["build", "headless multiplayer", "update smoke", "benchmark"])
def test_background_gpu_and_transient_peak(idle_pc, monkeypatch, operation):
    samples = iter([dict(SAFE, cpu=97, gpu=100), dict(SAFE, gpu=78)])
    def sample(paths, *, graphics):
        assert graphics == (operation not in ("build", "headless multiplayer"))
        return next(samples)
    monkeypatch.setattr(net_compare, "resource_sample", sample)
    with net_compare.qa_batch(idle_pc.parent, operation):
        assert idle_pc.exists()
    assert not idle_pc.exists()


@pytest.mark.skipif(os.name != "nt", reason="Windows shared admission")
@pytest.mark.parametrize("samples, reason", [
    ([dict(SAFE, gpu=99)] * 3, "busy"),
    ([dict(SAFE, wake_lag_ms=501)] * 3, "busy"),
    ([dict(SAFE, gpu=99), dict(SAFE, vram=512)], "vram"),
])
def test_sustained_contention_releases_slot(idle_pc, monkeypatch, samples, reason):
    readings = iter(samples)
    monkeypatch.setattr(net_compare, "resource_sample", lambda paths, **kwargs: next(readings))
    monkeypatch.setattr(net_compare.time, "sleep", lambda seconds: None)
    with pytest.raises(OSError, match=reason):
        with net_compare.qa_batch(idle_pc.parent, "benchmark"):
            pytest.fail("unsafe job admitted")
    assert not idle_pc.exists() and not net_compare.RUNNING


@pytest.mark.skipif(os.name != "nt", reason="Windows shared admission")
def test_update_switches_to_simulation_before_launch(idle_pc, monkeypatch):
    sample = dict(SAFE, vram=1024, gpu=77)
    monkeypatch.setattr(net_compare, "resource_sample", lambda paths, **kwargs: sample)
    with net_compare.qa_batch(idle_pc.parent, "update smoke") as watch:
        assert watch.graphics
    with net_compare.qa_batch(idle_pc.parent, "render") as watch:
        assert watch.graphics and watch.compact
    with pytest.raises(OSError, match="vram"):
        with net_compare.qa_batch(idle_pc.parent, "multiplayer"):
            pytest.fail("both peers reserved only one client's memory")
    sample["vram"] = 128
    with net_compare.qa_batch(idle_pc.parent, "update smoke") as watch:
        assert not watch.graphics
    with pytest.raises(OSError, match="vram"):
        with net_compare.qa_batch(idle_pc.parent, "render"):
            pytest.fail("render check silently downgraded")
    sample["ram"] = 1024
    with pytest.raises(OSError, match="ram"):
        with net_compare.qa_batch(idle_pc.parent, "update smoke"):
            pytest.fail("low memory ignored")


@pytest.mark.skipif(os.name != "nt", reason="Windows shared admission")
@pytest.mark.parametrize("pressure", ["gpu", "commit", "transient"])
def test_update_rechecks_between_clients(idle_pc, monkeypatch, pressure):
    import mcc_native_smoke as smoke
    root = idle_pc.parent
    for name in ("halo.exe", "SDL3.dll"):
        (root / name).write_bytes(b"fixture")
    modes = []
    monkeypatch.setattr(net_compare.time, "sleep", lambda _: None)

    def run(args, name, binary):
        assert idle_pc.exists() and args.update_watch.deadline == deadline
        modes.append((name, args.headless))
        if name == "first":
            peak = dict(SAFE, gpu=99)
            readings = iter({"gpu": [peak] * 3, "transient": [peak, SAFE],
                             "commit": [dict(SAFE, commit=6000)]}[pressure])
            monkeypatch.setattr(net_compare, "resource_sample", lambda *a, **k: next(readings))
        return {"passed": True}

    monkeypatch.setattr(smoke, "run_case", run)
    with net_compare.qa_batch(root, "update smoke") as watch:
        deadline = watch.deadline
        args = SimpleNamespace(executable=root / "halo.exe", scratch=root / "scratch",
                               maps=["first", "second"], output=root,
                               update_watch=watch, headless=not watch.graphics)
        if pressure == "commit":
            with pytest.raises(OSError, match="commit"):
                smoke.run_smoke(args)
            assert modes == [("first", False)]
        else:
            assert smoke.run_smoke(args) == 0
            assert modes == [("first", False), ("second", pressure == "gpu")]
    assert not idle_pc.exists()


def test_measured_headroom_and_pressure():
    check = net_compare.resource_pressure
    assert check(dict(SAFE, vram=447), True, operation="update smoke")
    assert not check(dict(SAFE, vram=448), True, operation="update smoke")
    assert not check(dict(SAFE, vram=512), True, operation="lighting d3d11")
    assert check(dict(SAFE, vram=512), True, operation="lighting vulkan")
    assert not check(dict(SAFE, vram=900), True, operation="lighting vulkan")
    assert check(dict(SAFE, vram=1606), True, operation="lighting tracing")
    assert not check(dict(SAFE, vram=1607), True, operation="lighting tracing")
    assert not check(dict(SAFE, vram=512), previous_free=520)
    assert check(dict(SAFE, vram=250), previous_free=260) == "vram pressure"
    assert "exhausted" in check(dict(SAFE, vram=250), previous_free=600)
    assert not check(dict(SAFE, vram=250), operation="update smoke", previous_free=275)


@pytest.mark.skipif(os.name != "nt", reason="Windows graphical peers")
def test_compact_peers_keep_explicit_settings(idle_pc, monkeypatch):
    monkeypatch.setattr(net_compare, "resource_sample", lambda paths, **kwargs: dict(SAFE, vram=2010))
    copy = dict(data=idle_pc.parent, saves=idle_pc.parent)
    args = SimpleNamespace(window=True, start=5, skip=0, seconds=10, events=False, display=None)
    with net_compare.qa_batch(idle_pc.parent, "multiplayer") as watch:
        env = net_compare.copy_environment(copy, "127.0.0.1", "127.0.0.2", "join", 1, args,
                                           ["HALO_MAX_FPS=45"])
        assert env["HALO_WINDOW_SIZE"] == "640x480" and env["HALO_MAX_FPS"] == "45"
        assert env["HALO_NO_VSYNC"] == "1"
        explicit = net_compare.copy_environment(copy, "127.0.0.1", "127.0.0.2", "join", 1, args,
                                                ["HALO_NO_VSYNC="])
        assert explicit["HALO_MAX_FPS"] == "30" and explicit["HALO_NO_VSYNC"] == ""
        assert "HALO_NULL_RENDERER" not in env
        watch.previous_free = 300
        with pytest.raises(OSError, match="before next client"):
            net_compare.start([sys.executable, "-c", "pass"])
    assert not idle_pc.exists() and not net_compare.RUNNING


@pytest.mark.skipif(os.name != "nt", reason="Windows graphics monitor")
@pytest.mark.parametrize("levels,should_stop", [([300, 800, 750], False), ([300, 290, 285], True)])
def test_live_pressure_grace(idle_pc, monkeypatch, levels, should_stop):
    watch = net_compare.ResourceWatch(idle_pc.parent, "render")
    watch.deadline = time.monotonic() + 60
    watch.low_ram, watch.low_commit = SAFE["ram"], SAFE["commit"]
    watch.initial_vram = watch.min_vram = watch.previous_free = 500
    samples = iter(levels)
    waits = iter([False] * len(levels) + [True])
    monkeypatch.setattr(watch.done, "wait", lambda seconds: next(waits))
    monkeypatch.setattr(net_compare, "resource_sample", lambda *a, **kw: dict(SAFE, vram=next(samples)))
    watch.monitor()
    assert bool(watch.reason) == should_stop
    if should_stop:
        assert "vram pressure" in watch.reason


def test_split_allocation_error(tmp_path):
    path = tmp_path / "native.log"
    path.write_bytes(b"." * 65533 + b"VK_ERROR_OUT_OF_")
    offset = net_compare.check_gpu_log(path, 0)
    with path.open("ab") as output:
        output.write(b"DEVICE_MEMORY")
    with pytest.raises(OSError, match="vk_error_out_of_device_memory"):
        net_compare.check_gpu_log(path, offset)


@pytest.mark.skipif(os.name != "nt", reason="Windows job cleanup")
def test_short_gpu_failure_releases_slot(idle_pc, tmp_path):
    with pytest.raises(OSError, match="gl_out_of_memory"):
        with net_compare.qa_batch(tmp_path, "render"):
            with (tmp_path / "render.log").open("wb") as log:
                net_compare.run_owned([sys.executable, "-c", "print('GL_OUT_OF_MEMORY')"],
                                      timeout=10, stdout=log)
    assert not idle_pc.exists() and not net_compare.RUNNING


@pytest.mark.parametrize("key", ["ram", "commit"])
def test_adaptive_windows_compiler(key):
    from forerunner_build import compiler_plan, resource_pressure, small_rebuild

    for operation, minimum in (("incremental", 4096), ("compile", 6144)):
        sample = dict(SAFE, **{key: minimum})
        assert not resource_pressure(sample, True, graphics=False, operation=operation)
        assert resource_pressure(dict(sample, **{key: minimum - 1}), True, graphics=False, operation=operation)
        jobs, reserve = compiler_plan(sample, operation == "incremental")
        assert jobs == (1 if operation == "incremental" else 2)
        assert resource_pressure(dict(sample, **{key: reserve - 1}), graphics=False,
                                 operation=operation, reserve=reserve)
        assert not resource_pressure(dict(sample, **{key: reserve}), graphics=False,
                                     operation=operation, reserve=reserve)
    assert compiler_plan(SAFE, True) == (4, 5120)
    assert compiler_plan(dict(SAFE, cpu=100), False) == (1, 5120)
    assert compiler_plan(dict(SAFE, **{key: 8960}), False) == (3, 5120)
    assert small_rebuild(b"[1/2] WINDOWS64 CC file.o\n[2/2] WINDOWS64 LINK halo.exe")
    assert not small_rebuild(b"[1/1] RUN configure.py")
    assert not small_rebuild(b"[1/1200] WINDOWS64 CC file.o\n" * 1200)


@pytest.mark.skipif(os.name != "nt", reason="Windows private job rate control")
def test_sustained_cpu_throttles_without_termination(idle_pc, tmp_path):
    assert not net_compare.resource_pressure(dict(SAFE, cpu=100), admission=True)
    with net_compare.qa_batch(tmp_path, "incremental") as watch:
        child = net_compare.start([sys.executable, "-c", "import time; time.sleep(8)"], cwd=tmp_path)
        try:
            with watch.sampling:
                for _ in range(2):
                    watch.adjust_cpu(100)
                assert not watch.throttled
                watch.adjust_cpu(100)
                assert watch.throttled and child.poll() is None
                for _ in range(3):
                    watch.adjust_cpu(55)
                assert not watch.throttled and child.poll() is None
        finally:
            net_compare.stop(child)
    assert not idle_pc.exists()


@pytest.mark.skipif(os.name != "nt", reason="Windows shared incremental admission")
def test_reduced_memory_ninja_plan(idle_pc, tmp_path, monkeypatch):
    import forerunner_build as build

    monkeypatch.setattr(build, "ROOT", tmp_path)
    exe = tmp_path / "build/windows64/halo.exe"
    exe.parent.mkdir(parents=True)
    monkeypatch.setattr(net_compare, "resource_sample", lambda *a, **kw: dict(SAFE, ram=4096))
    commands = []
    plan = b"[1/1] RUN configure.py"

    def invoke(command, **options):
        assert idle_pc.exists()
        commands.append(command[1:])
        if "-n" in command:
            options["stdout"].write(plan)
        return subprocess.CompletedProcess(command, 0)

    monkeypatch.setattr(net_compare, "run_owned", invoke)
    with pytest.raises(OSError, match="6144"):
        build.incremental_build("windows64", "ninja", 4)
    assert not commands
    exe.write_bytes(b"prior build")
    with pytest.raises(OSError, match="6144"):
        build.incremental_build("windows64", "ninja", 4)
    assert commands == [["-n", "windows64"]]
    plan = b"[1/2] WINDOWS64 CC foo.o\n[2/2] WINDOWS64 LINK halo.exe"
    assert build.incremental_build("windows64", "ninja", 4) == 0
    assert commands[-1] == ["-j", "1", "windows64"]
    assert not idle_pc.exists()


def test_windows_link_stats():
    import forerunner_build as build

    day = 86400 * 10_000_000
    def entry(tick):
        return f"200\t350\t{tick}\tbuild/windows64/halo.exe\th\n".encode()

    with pytest.raises(ValueError):
        build.windows_link_stats([b"# ninja log v7\n", entry(day).replace(b"halo.exe", b"menu.o")])
    assert build.windows_link_stats([entry(1), entry(2), entry(2), entry(day + 1), b"25\t"]) == {
        "last_link_tick": day + 1, "links": 2, "build_to_link_ms": 700, "link_ms": 300,
        "retained_win64_24h": {"object_edges_before_links_oldest_first": [0, 0],
                               "object_edges_outside_link_windows": 0, "object_edge_ms_summed": 0}}


def test_windows_link_stats_inventory(tmp_path):
    import forerunner_build as build

    def entry(ms, name, start=0, end=50):
        return f"{start}\t{end}\t{ms * 10000}\tbuild/windows64/{name}\th\n".encode()

    # A separate compile before the first invocation and an object with
    # elapsed end past link start both count only in the day total.
    log = b"".join([entry(50, "obj/other.o"), entry(800, "obj/first.o"),
                    entry(800, "obj/first.o"), entry(820, "obj\\second.obj"),
                    entry(1000, "halo.exe", 200, 350), entry(1800, "obj/first.o"),
                    entry(1850, "obj/extra.o", 20, 325), entry(2000, "halo.exe", 200, 360),
                    entry(2010, "obj/newer.o")])
    (tmp_path / ".ninja_log").write_bytes(log)
    (tmp_path / ".ninja_deps").write_bytes(b"deps")
    root = tmp_path / "build"
    for name, size in (("windows64/obj/ui/test.o", 10), ("windows/obj/file.obj", 20),
                       ("windows64/obj/ui/test.d", 1), ("windows64/obj-other/x.o", 2)):
        path = root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(b"x" * size)
    report = build.windows_build_stats(tmp_path)
    assert report["retained_win64_24h"] == {
        "object_edges_before_links_oldest_first": [2, 1],
        "object_edges_outside_link_windows": 2, "object_edge_ms_summed": 505}
    assert report["ninja_metadata_bytes"] == {".ninja_log": len(log), ".ninja_deps": 4}
    assert report["scratch"]["native_objects"] == {
        "windows": {"files": 1, "bytes": 20}, "windows64": {"files": 1, "bytes": 10}}
    assert report["scratch"]["used_bytes"] == 33
    storage = report["storage"]
    assert storage["project_bytes"] == 33 + len(log) + 4
    budget = min(build.PROJECT_LIMIT - storage["project_bytes"], build.SCRATCH_LIMIT - 33,
                 storage["disk_free_bytes"] - build.MINIMUM_FREE)
    assert storage["remaining_after_reserve_bytes"] == budget - build.INCREMENTAL_RESERVE
    assert storage["incremental_shortfall_bytes"] == max(0, build.INCREMENTAL_RESERVE - budget)
    assert report["scratch"]["remaining_after_reserve_bytes"] == build.SCRATCH_LIMIT - 33 - build.INCREMENTAL_RESERVE
    with pytest.raises(ValueError, match="storage limit"):
        build.scratch_usage(root, 32, object_totals={})


def test_cpu_build_headroom():
    cpu_only = dict(cpu=40, ram=8192, commit=8192, disk=12288)
    check = net_compare.resource_pressure
    assert not check(cpu_only, admission=True, graphics=False)
    assert not check(dict(cpu_only, gpu=100, vram=1), graphics=False)
    assert check(dict(cpu_only, commit=2000), graphics=False)
    assert check(dict(cpu_only, wake_lag_ms=600), graphics=False)


@pytest.mark.skipif(os.name != "nt", reason="Windows shared admission")
def test_no_takeover_or_unsafe_spawn(idle_pc, tmp_path, monkeypatch):
    game, pids = windows_fake_game(tmp_path)
    idle_pc.write_text("Spark")
    with pytest.raises(OSError, match="exclusively"):
        net_compare.start([sys.executable, str(game)])
    assert idle_pc.read_text() == "Spark"
    idle_pc.unlink()
    monkeypatch.setattr(net_compare, "resource_sample", lambda paths, **kwargs: dict(SAFE, vram=512))
    with pytest.raises(OSError, match="vram"):
        net_compare.start([sys.executable, str(game)])
    assert not pids.exists() and not idle_pc.exists()


@pytest.mark.skipif(os.name != "nt", reason="Windows batch lifetime")
def test_one_build_slot_until_cleanup(idle_pc):
    with pytest.raises(ValueError, match="test failure"):
        with net_compare.qa_batch(idle_pc.parent, "build"):
            for _ in range(2):
                net_compare.run_owned([sys.executable, "-c", "pass"], timeout=5, check=True)
                assert idle_pc.exists()
            raise ValueError("test failure")
    assert not idle_pc.exists() and not net_compare.RUNNING


@pytest.mark.skipif(os.name != "nt", reason="Windows session deadline")
def test_expired_batch_does_not_launch(idle_pc, tmp_path):
    game, pids = windows_fake_game(tmp_path)
    with net_compare.qa_batch(tmp_path, "multiplayer"):
        net_compare._session.deadline = time.monotonic() - 1
        with pytest.raises(OSError, match="deadline"):
            net_compare.start([sys.executable, str(game)])
    assert not pids.exists() and not idle_pc.exists()


@pytest.mark.skipif(os.name != "nt", reason="Windows monitored clients")
def test_pressure_stops_peers_and_children(idle_pc, tmp_path, monkeypatch):
    game, pids = windows_fake_game(tmp_path)
    samples = iter([SAFE, dict(SAFE, ram=1024)])
    monkeypatch.setattr(net_compare, "resource_sample", lambda paths, **kwargs: next(samples))
    peers = []
    try:
        for _ in range(2):
            peers.append(net_compare.start([sys.executable, str(game)]))
        assert wait_for(lambda: len(read_pids(pids)) == 4)
        assert idle_pc.exists()
        assert all(p.wait(timeout=12) != 0 for p in peers)
    finally:
        with pytest.raises(OSError, match="ram below"):
            net_compare.stop_all()
    assert not idle_pc.exists() and not net_compare.RUNNING
    assert not any(alive(pid) for pid in read_pids(pids))


@pytest.mark.skipif(os.name != "nt", reason="Windows managed timeout")
def test_build_timeout_drains_tree(idle_pc, tmp_path):
    game, pids = windows_fake_game(tmp_path)
    with pytest.raises(subprocess.TimeoutExpired):
        net_compare.run_owned([sys.executable, str(game)], timeout=2)
    assert len(read_pids(pids)) == 2
    assert not any(alive(pid) for pid in read_pids(pids))
    assert not idle_pc.exists() and not net_compare.RUNNING


def windows_tool_command(tmp_path, game):
    wrapper = subprocess.list2cmdline([sys.executable])
    # A sleeping test double must never reserve the owner's live QA slot.
    program = (f"import sys; sys.path.insert(0, {str(Path(net_compare.__file__).parent)!r}); "
               f"import net_compare as n; n.resource_sample=lambda paths, **kwargs: {SAFE!r}; sys.exit(n.main())")
    return [sys.executable, "-c", program, "--a", str(game),
            "--a-wrapper", wrapper, "--b-wrapper", wrapper, "--data", str(make_data(tmp_path)),
            "--work", str(tmp_path / "work"), "--maps", "bloodgulch", "--start", "0", "--seconds", "1",
            "--skip", "0", "--timeout", "0"]


@pytest.mark.skipif(os.name != "nt", reason="Windows jobs on ordinary tool exit")
def test_windows_tool_error_leaves_no_descendants(idle_pc, tmp_path):
    game, pids = windows_fake_game(tmp_path)
    tool = subprocess.run(windows_tool_command(tmp_path, game), capture_output=True, text=True, timeout=25)
    assert tool.returncode == 2, tool.stdout + tool.stderr
    assert len(read_pids(pids)) == 4
    assert wait_for(lambda: not any(alive(pid) for pid in read_pids(pids)))
    assert "Traceback" not in tool.stderr


@pytest.mark.skipif(os.name != "nt", reason="Windows kill-on-close jobs")
def test_windows_killed_tool_leaves_no_descendants(idle_pc, tmp_path):
    game, pids = windows_fake_game(tmp_path)
    command = windows_tool_command(tmp_path, game)
    command[command.index("--timeout") + 1] = "60"
    tool = subprocess.Popen(command, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, text=True)
    try:
        assert wait_for(lambda: len(read_pids(pids)) == 4, 20)
        tool.kill()
        _, errors = tool.communicate(timeout=10)
        assert wait_for(lambda: not any(alive(pid) for pid in read_pids(pids))), errors
    finally:
        if tool.poll() is None:
            tool.kill()
            tool.wait(timeout=10)


@pytest.mark.skipif(os.name != "nt", reason="Windows companion")
def test_ark_rejects_wrong_payload_and_preserves_saves(tmp_path):
    from forerunner_playtest import install_ark

    maps = tmp_path / "maps"
    maps.mkdir()
    archive = tmp_path / "wrong.zip"
    archive.write_bytes(b"not a release")
    kit = maps / "bloodgulch.map"
    kit.write_bytes(b"daeh\x61\x02\0\0" + bytes(4096))
    with pytest.raises(ValueError, match="Xbox Blood Gulch"):
        install_ark(tmp_path, archive)
    kit.write_bytes(b"daeh\x05\0\0\0" + bytes(4096))
    with pytest.raises(ValueError, match="Wrong Ark build"):
        install_ark(tmp_path, archive)
    assert not (tmp_path / "Ark").exists()
    profile = tmp_path / "Ark" / "saves" / "owner"
    profile.parent.mkdir(parents=True)
    profile.write_bytes(b"existing")
    with pytest.raises(ValueError, match="already exists"):
        install_ark(tmp_path, archive)
    assert profile.read_bytes() == b"existing"
