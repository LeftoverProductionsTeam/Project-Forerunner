#!/usr/bin/env python3
"""Replay the same stock multiplayer match on each build and renderer
(Blood Gulch by default), for the bgfx against OpenGL frame-time gate and for
before/after comparisons of one change.

The game is a determinism replay (port/linux/game/determinism_check.c,
tools/test_determinism.py): a recording of a solo Slayer game whose player
is the scripted bot, played back with no input of its own, so every run
plays the same ticks whatever its frame rate. The first run records it
(headless) unless --inputs names one. On Windows, --work retains the
recording for comparisons. Each disposable profile is retired before the
next one starts. Without --work the recording is also temporary.
Each run draws in a window of a fixed size with V-Sync off and no
frame rate limit (display.max_fps -1), and writes a line for each frame
(debug.frame_log: the tick, the frame's microseconds, the game thread's CPU
microseconds); frames from --warmup ticks on are counted.

    python3 tools/bench.py --maps ~/halo-maps/maps                       # both renderers, this build
    python3 tools/bench.py --maps Latest/maps --map sidewinder --renderer vulkan
    python3 tools/bench.py --maps ~/halo-maps/maps --binary old/chupathingy --binary build/macos/chupathingy \\
        --renderer gl --inputs bench/inputs.bin          # two builds, the same game

It prints, for each build and renderer, the median over the runs of the
frame times (mean, p50, p95, p99, worst), the average frame rate, the 1% low (the
frame rate of the slowest 1% of frames) and game thread CPU per frame where available;
--json writes them. The copies are off the network, muted, with their own
data, save and home folders (--work). bgfx is in the 64-bit desktop builds
(Metal on the Mac, Vulkan elsewhere); a build without it falls back to
OpenGL, which the log says, and the run is marked so.

Based on work by goatbutt and the OpenH1 team (their tools/bench.py).
Milenko's ChupathingyCE #1270 fixed replay and #1627 selectable map,
GPL-3.0-or-later. See CONTRIBUTORS.md for exact revisions. Forerunner
checks the loaded map, tick equality and the requested Windows renderer.
"""
import argparse
import json
import math
import os
import re
import statistics
import sys
import tempfile
from contextlib import nullcontext
from pathlib import Path

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import test_determinism as determinism  # noqa: E402

DEFAULT_TICKS = 1800  # a minute of play
DEFAULT_WARMUP = 300  # its first ten seconds left out
DEFAULT_SIZE = "1280x960"


def default_binary():
    if os.name == "nt":
        return os.path.join(ROOT, "Latest", "forerunner.exe")
    for path in ("build/macos/chupathingy", "build/linux64/chupathingy", "build/linux/chupathingy"):
        if os.path.exists(os.path.join(ROOT, path)):
            return os.path.join(ROOT, path)
    return os.path.join(ROOT, "build", "macos", "chupathingy")


def frame_times(path, warmup, trace=None):
    """Return post-warmup samples and the worst interval across the whole match."""
    frames = []
    worst_us = 0
    with open(path) as file:
        for line in file:
            if line.startswith("#"):
                continue
            fields = line.split()
            if len(fields) < 3:
                continue
            tick, micros, cpu = int(fields[0]), int(fields[1]), int(fields[2])
            if trace is not None and micros > worst_us:
                trace["worst_including_entry_tick"] = tick
            worst_us = max(worst_us, micros)
            if tick >= warmup and micros > 0:
                frames.append((micros, cpu))
    return frames, worst_us / 1000.0


def read_frame_log(path, warmup):
    return frame_times(path, warmup)[0]


def percentile(values, fraction):
    ordered = sorted(values)
    if not ordered:
        return 0.0
    index = min(len(ordered) - 1, max(0, int(round(fraction * (len(ordered) - 1)))))
    return float(ordered[index])


def summarize(frames):
    """The frame statistics of a run, in milliseconds and frames a second."""
    times = [micros / 1000.0 for micros, _ in frames]
    cpus = [cpu / 1000.0 for _, cpu in frames if cpu >= 0]
    if not times:
        return None
    slowest = sorted(times, reverse=True)[:max(1, len(times) // 100)]
    return {
        "frames": len(times),
        "mean_ms": statistics.fmean(times),
        "p50_ms": percentile(times, 0.50),
        "p95_ms": percentile(times, 0.95),
        "p99_ms": percentile(times, 0.99),
        "worst_ms": max(times),
        "fps": 1000.0 / statistics.fmean(times),
        "low_1pct_fps": 1000.0 / statistics.fmean(slowest),
        "cpu_ms": statistics.fmean(cpus) if cpus else -1.0,
    }


def median_of(runs):
    """The median of each statistic over the runs."""
    runs = [run for run in runs if run]
    if not runs:
        return None
    return {key: statistics.median(run[key] for run in runs) for key in runs[0]}


def verify_level(timing, game_map, *, rendered):
    """The host string is a request. Only the scenario hook confirms a load."""
    loaded = drawn = False
    first_delay = None
    with open(timing, encoding="utf-8") as file:
        for line in file:
            fields = line.rstrip("\r\n").split("\t")
            if fields[0] == "stopped":
                raise RuntimeError(f"{game_map}: truncated map timing trace")
            if fields[0] not in ("loaded", "frame"):
                continue
            if len(fields) != 4:
                raise RuntimeError(f"{game_map}: malformed map timing trace")
            level = fields[3].lower()
            if level in ("", "ui", "mainmenu"):
                continue
            if level != game_map:
                raise RuntimeError(f"expected {game_map}, observed {level}")
            try:
                stamp, interval = map(float, fields[1:3])
            except ValueError as error:
                raise RuntimeError(f"{game_map}: invalid timing values") from error
            if not math.isfinite(stamp) or not math.isfinite(interval) or interval < 0:
                raise RuntimeError(f"{game_map}: invalid timing values")
            if fields[0] == "loaded":
                if loaded:
                    raise RuntimeError(f"{game_map}: multiple loads in one replay")
                loaded, loaded_at = True, stamp
            elif loaded and not drawn and interval > 0:
                if stamp < loaded_at:
                    raise RuntimeError(f"{game_map}: frame clock preceded load")
                # The first frame interval can straddle the load marker.
                first_delay = round((stamp - loaded_at) * 1000)
                drawn = True
    if not loaded or (rendered and not drawn):
        raise RuntimeError(f"{game_map}: missing {'gameplay frames' if loaded else 'successful load'}")
    return first_delay


def record(binary, maps, work, ticks, seed, game_map=determinism.DEFAULT_MAP):
    """Records the benchmark's game (headless, the scripted bot playing)."""
    inputs = os.path.join(os.path.abspath(work), "inputs.bin")
    determinism.log("bench: recording the game")
    timing = os.path.abspath(os.path.join(work, "record", "levels.tsv"))
    determinism.play(binary, maps, work, "record", "record", inputs, game_map, ticks, seed,
                     extra_env={"HALO_FRAME_TIMES": timing} if os.name == "nt" else None)
    if os.name == "nt":
        verify_level(timing, game_map, rendered=False)
    return inputs


def run(binary, maps, work, name, inputs, renderer, ticks, seed, size, game_map=determinism.DEFAULT_MAP):
    """Plays the recording once in a window on a renderer; returns the frame
    log path, renderer fallback flag and Windows load-to-frame delay."""
    folder = os.path.join(work, name)
    frame_log = os.path.join(os.path.abspath(folder), "frames.txt")
    extra = {
        "HALO_FRAME_LOG": frame_log,
        "HALO_RENDERER": renderer,
        "HALO_DISPLAY_MODE": "windowed",
        "HALO_WINDOW_SIZE": size,
        "HALO_RESOLUTION_SCALING": "native",
        "HALO_ANTI_ALIASING": "msaa2x",  # (bgfx has MSAA, not FXAA or SMAA)
        "HALO_NO_VSYNC": "1",
        "HALO_MAX_FPS": "-1",
        "HALO_VRR": "off",
    }
    if os.name == "nt":
        extra["HALO_FRAME_TIMES"] = os.path.abspath(os.path.join(folder, "levels.tsv"))
    # (a real window: the determinism check's copies draw nowhere)
    original = determinism.copy_environment

    def windowed(folder_path, maps_path, address):
        environment = original(folder_path, maps_path, address)
        environment.pop("SDL_VIDEO_DRIVER", None)
        # As in #1627, permit a specific Vulkan driver for this replay only.
        if os.name == "nt" and renderer in ("vulkan", "bgfx"):
            for key in ("VK_DRIVER_FILES", "VK_ICD_FILENAMES"):
                if os.environ.get(key):
                    environment[key] = os.environ[key]
        return environment

    determinism.copy_environment = windowed
    try:
        determinism.play(binary, maps, work, name, "replay", inputs, game_map, ticks, seed,
            bot=False, extra_env=extra)
    finally:
        determinism.copy_environment = original
    if os.name == "nt":
        first_delay = verify_level(extra["HALO_FRAME_TIMES"], game_map, rendered=True)
    fell_back = False
    log_path = os.path.join(folder, "out.log")
    if not os.path.exists(log_path):
        raise RuntimeError(f"{name}: missing renderer log")
    with open(log_path, errors="replace") as file:
        log = file.read()
        # A second bgfx backend is also a mismatch for an explicit PC request.
        actual = re.findall(r"\brenderer=([\w-]+)", log)
        if renderer in ("vulkan", "d3d11") and (not actual or actual[-1] != "bgfx-" + renderer):
            raise RuntimeError(f"{name}: expected {renderer}, got {actual[-1] if actual else 'unknown'}")
        if renderer == "gl" and (not actual or actual[-1] != "gl"):
            raise RuntimeError(f"{name}: expected gl, got {actual[-1] if actual else 'unknown'}")
        fell_back = renderer == "bgfx" and not re.search(r"bgfx: [\w ]+ on ", log)
    if not os.path.isfile(frame_log):
        raise RuntimeError(f"{name}: missing frame log")
    return frame_log, fell_back, first_delay if os.name == "nt" else None


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--binary", action="append", help="a build to measure (more than once: each)")
    parser.add_argument("--maps", required=True, help="a folder of the stock Xbox maps (NTSC)")
    parser.add_argument("--map", type=str.lower, default=determinism.DEFAULT_MAP,
        help="stock Xbox multiplayer map name without extension (default bloodgulch)")
    parser.add_argument("--renderer", action="append", choices=["gl", "bgfx", "d3d11", "vulkan"],
        help="the renderer(s) to measure (default: gl and bgfx)")
    parser.add_argument("--runs", type=int, default=1)
    parser.add_argument("--ticks", type=int, default=DEFAULT_TICKS)
    parser.add_argument("--warmup", type=int, default=DEFAULT_WARMUP, help="ticks left out at the start")
    parser.add_argument("--seed", type=int, default=determinism.DEFAULT_SEED)
    parser.add_argument("--size", default=DEFAULT_SIZE, help="the window's size")
    parser.add_argument("--inputs", help="a recording to play (default: record one in --work)")
    parser.add_argument("--work", help="workspace (on Windows, retain inputs.bin here, discard run folders)")
    parser.add_argument("--json", help="a file to write the results to")
    args = parser.parse_args()
    binaries = args.binary or [default_binary()]
    renderers = args.renderer or ["gl", "bgfx"]
    if not re.fullmatch(r"[a-z0-9][a-z0-9_-]*", args.map) or args.map in ("ui", "mainmenu"):
        parser.error("Use a stock multiplayer map name such as sidewinder")
    if not os.path.isfile(os.path.join(args.maps, f"{args.map}.map")):
        determinism.log(f"bench: no {args.map}.map in {args.maps}")
        return 1
    if args.inputs is not None and not os.path.isfile(args.inputs):
        parser.error("Use --inputs with an existing recording file")
    if args.runs < 1 or args.warmup < 0:
        parser.error("Use at least one run and nonnegative warm-up ticks")
    if args.warmup >= args.ticks:
        determinism.log("bench: --warmup must be under --ticks")
        return 1
    if os.name == "nt" and args.json and os.path.lexists(args.json):
        parser.error("Retaining existing result. Use a fresh --json path.")
    from net_compare import qa_batch
    from forerunner_build import GIB, linked_path, scratch_admission
    default = Path(ROOT) / "build"
    home = Path(args.work or (default if os.name == "nt" else default / "bench")).absolute()
    if os.name == "nt" and linked_path(home):
        parser.error("Use a physical benchmark workspace")
    try:
        with qa_batch(home, "benchmark"):
            if os.name != "nt":
                return measure(args, binaries, renderers, home)
            with scratch_admission(Path(ROOT), 2 * GIB):
                home.mkdir(parents=True, exist_ok=True)
                if args.work:
                    return measure(args, binaries, renderers, home)
                with tempfile.TemporaryDirectory(dir=home, prefix="batch-") as folder:
                    return measure(args, binaries, renderers, Path(folder))
    except (OSError, RuntimeError, ValueError) as error:
        determinism.log(f"bench: {error}")
        return 1


def stage(work):
    # Never remove a user-supplied work directory or clean by glob.
    if os.name == "nt":
        return tempfile.TemporaryDirectory(dir=work, prefix="replay-")
    return nullcontext(work)


def measure(args, binaries, renderers, work):
    from forerunner_build import file_checksum, scratch_usage
    work.mkdir(parents=True, exist_ok=True)
    inputs, reference = args.inputs, None
    map_path = Path(args.maps) / f"{args.map}.map"
    map_sha = file_checksum(map_path)
    if not inputs:
        inputs = str(work / "inputs.bin")
        if os.name == "nt" and os.path.lexists(inputs):
            raise RuntimeError(f"Retaining {inputs}. Use --inputs to replay it or choose a fresh --work.")
        with stage(work) as folder:
            recorded = record(binaries[0], args.maps, folder, args.ticks, args.seed, args.map)
            reference = ("record", determinism.read_hashes(Path(folder) / "record" / "hashes.txt"))
            if len(reference[1][0]) != args.ticks or reference[1][1]:
                raise RuntimeError("incomplete recording or simulation warnings")
            if os.name == "nt":
                # Same volume, no replacement. Keep the small input across replay stages.
                os.rename(recorded, inputs)
    inputs_sha = file_checksum(inputs)
    results = []
    for build_index, binary in enumerate(binaries):
        identity = file_checksum(binary)
        for renderer in renderers:
            summaries, fell_back, traces = [], False, []
            workspace_bytes = cache_bytes = 0
            for number in range(args.runs):
                name = f"build{build_index}-{renderer}-{number}"
                with stage(work) as folder:
                    frame_log, fell, first_delay = run(binary, args.maps, folder, name, inputs, renderer,
                                          args.ticks, args.seed, args.size, args.map)
                    hashes = determinism.read_hashes(Path(folder) / name / "hashes.txt")
                    if len(hashes[0]) != args.ticks or hashes[1]:
                        raise RuntimeError(f"{name}: incomplete replay or simulation warnings {hashes[1][:1]}")
                    if reference is None:
                        reference = (name, hashes)
                    else:
                        differences = determinism.compare(*reference, name, hashes)
                        if differences:
                            raise RuntimeError(differences[0])
                    fell_back = fell_back or fell
                    trace = {}
                    frames, peak = frame_times(frame_log, args.warmup, trace)
                    trace["worst_including_entry_ms"] = peak
                    if first_delay is not None:
                        trace["load_to_first_frame_ms"] = first_delay
                    traces.append(trace)
                    sample = summarize(frames)
                    if not sample:
                        raise RuntimeError(f"{name}: no gameplay frames after warm-up")
                    sample["worst_including_entry_ms"] = peak
                    summaries.append(sample)
                    if os.name == "nt":
                        # Run-end observations, not estimates of transient high water.
                        workspace_bytes = max(workspace_bytes, scratch_usage(Path(folder)))
                        cache = Path(folder) / name / "cache"
                        if cache.is_dir():
                            cache_bytes = max(cache_bytes, scratch_usage(cache))
            result = {"binary": binary, "binary_sha256": identity, "renderer": renderer,
                "fell_back_to_gl": fell_back, "runs": len(summaries), **median_of(summaries)}
            if os.name == "nt":
                result.update(max_end_stage_bytes=workspace_bytes, max_end_cache_bytes=cache_bytes)
            result["entry_traces"] = traces
            for run_number, trace in enumerate(traces):
                delay = trace.get("load_to_first_frame_ms")
                print(f"build {build_index} {renderer} run {run_number} peak {trace['worst_including_entry_ms']:.2f}ms "
                      f"at tick {trace['worst_including_entry_tick']}" +
                      (f", load to first frame {delay}ms" if delay is not None else ""))
            results.append(result)
        if identity != file_checksum(binary):
            raise RuntimeError(f"build changed during the comparison: {binary}")
    if inputs_sha != file_checksum(inputs) or map_sha != file_checksum(map_path):
        raise RuntimeError("map or input recording changed during the comparison")
    print(f"{'build':<6} {'renderer':<9} {'frames':>7} {'mean':>7} {'p50':>7} {'p95':>7} {'p99':>7} {'worst':>7} "
        f"{'all max':>9} {'fps':>7} {'1% low':>7} {'cpu':>7}")
    for index, result in enumerate(results):
        build = binaries.index(result["binary"])
        if "frames" not in result:
            print(f"{build:<6} {result['renderer']:<9} no frames logged")
            continue
        mark = " (fell back to OpenGL)" if result["fell_back_to_gl"] else ""
        cpu = f"{result['cpu_ms']:>5.2f}ms" if result["cpu_ms"] >= 0 else "    n/a"
        print(f"{build:<6} {result['renderer']:<9} {result['frames']:>7.0f} {result['mean_ms']:>6.2f}ms "
            f"{result['p50_ms']:>5.2f}ms {result['p95_ms']:>5.2f}ms {result['p99_ms']:>5.2f}ms {result['worst_ms']:>5.2f}ms "
            f"{result['worst_including_entry_ms']:>7.2f}ms {result['fps']:>7.1f} "
            f"{result['low_1pct_fps']:>7.1f} {cpu}{mark}")
    for index, binary in enumerate(binaries):
        print(f"build {index}: {binary}")
    if args.json:
        with open(args.json, "x" if os.name == "nt" else "w") as file:
            json.dump({"map": args.map, "map_sha256": map_sha,
                "inputs": inputs if args.work or args.inputs or os.name != "nt" else None,
                "inputs_sha256": inputs_sha, "seed": args.seed,
                "ticks": args.ticks, "warmup": args.warmup, "size": args.size,
                "results": results}, file, indent=2)
    return int(any(result["runs"] != args.runs for result in results))


if __name__ == "__main__":
    if os.name == "nt":
        from net_compare import stop_on_signals
        stop_on_signals()
    sys.exit(main())
