"""Bounded Windows MCC startup checks using locally supplied, private test assets.

Use a disposable data root containing maps/ui.map and mcc_maps/*.map (plus
matching resources where required). Never commit the assets or generated logs.
Only one hidden game runs at a time. Success requires a console expression to
finish after 150 simulation ticks, not just the tag-loader's 'loaded' message.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import socket
import subprocess
import time
import uuid

import net_compare
from forerunner_build import GIB, ROOT, linked_path, scratch_admission, scratch_usage


FAILURES = tuple(error.decode() for error in net_compare.GPU_ERRORS) + ("recompile scripts", "recompile.)", "error loading scripts",
            "scripts won't run", "unsupported script", "invalid script",
            "mcc: refused", "exception halt", "exception assert", "assertion failed",
            "failed to allocate", "could not load", "invalid mcc script parameter",
            "this is not a valid object name", "i expected a value of type")


RENDERERS = {"gl": "OpenGL", "d3d11": "Direct3D 11", "vulkan": "Vulkan"}


def check_result(trace, console, marker, map_name, exit_code, renderer=None):
    combined = (trace + "\n" + console).lower()
    failures = [message for message in FAILURES if message in combined]
    if renderer == "gl":
        if not re.search(r"\bOpenGL \d+\.\d+[^\r\n]* on \S", trace) or re.search(r"bgfx: (Vulkan|Direct3D 11) on ", trace):
            failures.append("Missing exclusive OpenGL device confirmation")
    elif renderer and f"bgfx: {RENDERERS[renderer]} on " not in trace:
        failures.append(f"Missing {RENDERERS[renderer]} device confirmation")
    map_name = map_name.replace("/", "\\")
    loaded = f"mcc: loaded mcc_maps\\{map_name.lower()} (" in trace.lower()
    # The console echoes commands; an echoed print expression is not evidence
    # it executed. Require the entire output line after the sleep has finished.
    advanced = marker.lower() in {line.strip().lower() for line in console.splitlines()}
    return dict(map=map_name, loaded=loaded, simulation_advanced=advanced,
                failures=failures, exit_code=exit_code,
                passed=loaded and advanced and exit_code == 0 and not failures)


def run_case(args, name, binary):
    name = name.replace("/", "\\")
    started = time.monotonic()
    data, output = args.data_root, args.output / name
    output.mkdir(parents=True, exist_ok=True)
    init = data / "init.txt"
    original = init.read_bytes() if init.exists() else None
    saves = args.scratch / name / "saves"
    logs = saves / "logs"
    debug_paths = (logs / "debug.txt", data / "debug.txt")
    debug_offsets = {path: path.stat().st_size for path in debug_paths if path.exists()}
    marker = "mcc_smoke_" + uuid.uuid4().hex
    env = {key: value for key, value in os.environ.items() if not key.startswith("HALO_")}
    env.update(HALO_DATA_ROOT=str(data), HALO_SAVE_ROOT=str(saves), HALO_LOG_ROOT=str(logs),
               HALO_HIDDEN_WINDOW="1", HALO_EXIT_AFTER=str(args.seconds),
               HALO_NULL_RENDERER="0", HALO_MAX_FPS="30", HALO_NO_VSYNC="1", HALO_NO_AUDIO="1",
               HALO_DISPLAY_MODE="windowed", HALO_WINDOW_SIZE="640x480", HALO_FULLSCREEN="0",
               HALO_NET_ONLINE="0", HALO_NET_PUBLIC_LOBBY="0", HALO_NET_ALLOW_UPNP="0",
               HALO_NET_LIST_GAMES="0", HALO_NET_REPORT_HOSTED="0", HALO_NET_REPORT_GAMES="0", HALO_NET_REPORT_EVENTS="0",
               HALO_NET_ADDRESS="127.0.0.236", HALO_NET_BROADCAST="127.0.0.237",
               HALO_NET_JOIN_FROM_CLIPBOARD="never", HALO_UPDATE_AUTO="0", HALO_UPDATE_ANSWER="never",
               HALO_USAGE_STATS="0", HALO_CRASH_REPORTS="no",
               HALO_CONSOLE_LOG="all", HALO_TELNET_CONSOLE="1", HALO_TELNET_CONSOLE_PORT=str(args.port))
    renderer = os.environ.get("FORERUNNER_SMOKE_RENDERER")
    if renderer:
        if renderer not in RENDERERS or getattr(args, "headless", False):
            raise ValueError("Explicit renderer checks require gl, d3d11 or vulkan and graphics admission")
        env["HALO_RENDERER"] = renderer
    if getattr(args, "headless", False):
        env.update(HALO_NULL_RENDERER="1", SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy")
    transcript = ""
    process = connection = None
    def trace():
        entries = []
        for path in debug_paths:
            if path.is_file():
                with path.open("rb") as stream:
                    stream.seek(debug_offsets.get(path, 0))
                    entries.append(stream.read().decode("latin1"))
        return "\n".join(entries)
    try:
        init.write_text(f"map_name mcc_maps\\{name}\n", encoding="ascii")
        with (output / "stdout.log").open("wb") as stdout, (output / "stderr.log").open("wb") as stderr:
            process = net_compare.start([str(binary)], cwd=data, env=env, stdout=stdout, stderr=stderr,
                                       creationflags=subprocess.CREATE_NO_WINDOW)
            args.writer = process
            deadline = time.monotonic() + args.seconds + 60
            sent = False
            next_storage_check = started
            while process.poll() is None and time.monotonic() < deadline:
                now = time.monotonic()
                if now >= next_storage_check:
                    scratch_usage(args.scratch, GIB, active_writer=True)
                    next_storage_check = now + 1
                current = trace()
                if any(message in current.lower() for message in FAILURES):
                    break
                if connection is None and f"mcc: loaded mcc_maps\\{name.lower()} (" in current.lower():
                    try:
                        connection = socket.create_connection(("127.0.0.1", args.port), .2)
                        connection.settimeout(.1)
                    except OSError:
                        connection = None
                if connection is not None:
                    try:
                        if not sent:
                            connection.sendall(f'(begin (sleep 150) (print "{marker}"))\r\n'.encode("ascii"))
                            sent = True
                        received = connection.recv(65536)
                        if received:
                            transcript += received.decode("latin1")
                    except socket.timeout:
                        pass
                    except OSError:
                        connection.close()
                        connection = None
                time.sleep(.1)
    finally:
        if connection is not None:
            connection.close()
        try:
            if process is not None:
                net_compare.stop(process)
        finally:
            if original is None:
                init.unlink(missing_ok=True)
            else:
                init.write_bytes(original)
        (output / "debug.log").write_text(trace(), encoding="utf-8")
        (output / "console.log").write_text(transcript, encoding="utf-8")
    diagnostics = trace() + (output / "stderr.log").read_text(errors="replace")
    if renderer:
        diagnostics += "\n" + (output / "stdout.log").read_text(errors="replace")
    result = check_result(diagnostics, transcript, marker, name, process.returncode, renderer)
    if renderer:
        result["requested_renderer"] = renderer
    result["null_renderer"] = env["HALO_NULL_RENDERER"] == "1"
    result["elapsed_seconds"] = round(time.monotonic() - started, 2)
    result["executable_sha256"] = hashlib.sha256(binary.read_bytes()).hexdigest()
    (output / "result.json").write_text(json.dumps(result, indent=2) + "\n")
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--executable", type=Path, required=True)
    parser.add_argument("--data-root", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--seconds", type=int, default=45)
    parser.add_argument("--port", type=int, default=23251)
    parser.add_argument("maps", nargs="+")
    args = parser.parse_args()
    if os.name != "nt":
        parser.error("this launcher currently supports Windows only")
    if args.seconds < 20 or args.seconds > 300:
        parser.error("--seconds must be between 20 and 300")
    for name in args.maps:
        if not re.fullmatch(r"[A-Za-z0-9_-]+(?:/[A-Za-z0-9_-]+)?", name) or not (args.data_root / "mcc_maps" / (name + ".map")).is_file():
            parser.error("supply existing loose or package/map names from the disposable data root")
    build = ROOT / "build"
    for folder in (args.data_root, args.output):
        if linked_path(folder.absolute()) or build not in folder.resolve().parents:
            parser.error("use physical test data and evidence folders under build")
    args.data_root, args.output = args.data_root.resolve(), args.output.resolve()
    if args.output.exists() or args.data_root in args.output.parents or args.output in args.data_root.parents:
        parser.error("use a new output folder separate from disposable game data")
    try:
        with net_compare.qa_batch(ROOT, "smoke"), scratch_admission(ROOT, GIB):
            args.output.mkdir(parents=True)
            args.scratch = args.output / "scratch"
            args.scratch.mkdir()
            owned = args.scratch.stat()
            args.writer = None
            try:
                return run_smoke(args)
            finally:
                writer_stopped = args.writer is None or args.writer.poll() is not None
                scratch = args.output / "scratch"
                if writer_stopped and not linked_path(scratch) and scratch.resolve() == scratch:
                    if os.path.samestat(owned, scratch.stat()):
                        # Validate all entries before touching the owned child tree.
                        scratch_usage(args.scratch)
                        shutil.rmtree(args.scratch)
    except (OSError, ValueError) as error:
        parser.exit(2, f"mcc_native_smoke: {error}\n")


def run_smoke(args):
    binary = args.scratch / "bin" / "forerunner.exe"
    binary.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(args.executable, binary)
    shutil.copy2(args.executable.parent / "SDL3.dll", binary.parent / "SDL3.dll")
    results = []
    for name in args.maps:
        if results and getattr(args, "update_watch", None) is not None:
            args.headless = args.update_watch.next_update_map()
        print(f"{name}: hidden startup and simulation check", flush=True)
        result = run_case(args, name, binary)
        # run_case has joined the native writer. Its saves belong to this run.
        case_scratch = args.scratch / name
        if case_scratch.exists() and not linked_path(case_scratch) and args.scratch in case_scratch.resolve().parents:
            scratch_usage(case_scratch)
            shutil.rmtree(case_scratch)
        results.append(result)
        print(json.dumps(result), flush=True)
        (args.output / "results.json").write_text(json.dumps(results, indent=2) + "\n")
        if not result["passed"]:
            return 1
    return 0 if all(result["passed"] for result in results) else 1


if __name__ == "__main__":
    raise SystemExit(main())
