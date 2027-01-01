#!/usr/bin/env python3
"""Build the Windows x86 baseline from a private export of tracked source.

Requires Python 3.9+, Git, Ninja, LLVM, the x86 MSVC libraries and Windows
SDK. No game data is needed or copied. Use --incremental for ordinary builds.
The baseline export has one managed location and retains its identity manifest.
This tool never replaces or publishes an existing build.

    python tools/forerunner_build.py --work build/baseline-export \
        --toolchain C:/Tools/LLVM --ninja C:/Tools/ninja.exe

Use --export-only to inspect the exact source snapshot without compiling.
"""

import argparse
import ctypes
import time
import threading
import tempfile
import hashlib
import json
import os
import re
import shutil
import stat
import subprocess
import sys
from bisect import bisect_left
from contextlib import contextmanager
from pathlib import Path, PurePosixPath

ROOT = Path(__file__).resolve().parent.parent
CONFIGURE_ARGUMENTS = ("--portable", "--pgo=off", "--lto=off", "--without-ffmpeg", "--without-bgfx", "--packaged")
MANIFEST_NAME = "forerunner-build.json"
GAME_DATA_SUFFIXES = {".map", ".iso", ".xiso"}
COMPILED_SUFFIXES = {".exe", ".dll", ".obj", ".o", ".pdb", ".a", ".lib", ".so", ".dylib"}


def linked_path(path):
    """A link or junction at the file or any of its parents."""
    for part in (path, *path.parents):
        if part.is_symlink():
            return True
        try:
            attributes = getattr(part.lstat(), "st_file_attributes", 0)
        except FileNotFoundError:
            continue
        if attributes & getattr(stat, "FILE_ATTRIBUTE_REPARSE_POINT", 0x400):
            return True
    return False


# Count logical bytes conservatively, including hardlinks. Source, saves and the
# two playtest installations are outside the scratch tree.
GIB = 1024 ** 3
SCRATCH_LIMIT = 32 * GIB
PROJECT_LIMIT = 20_000_000_000  # Decimal GB, including Git, releases and saves.
MINIMUM_FREE = 4 * GIB
INCREMENTAL_RESERVE = 4 * GIB


def scratch_usage(directory, maximum=SCRATCH_LIMIT, *, active_writer=False, object_totals=None):
    total = 0
    pending = [directory]
    if object_totals is not None:
        prefixes = {str(directory / target / "obj") + os.sep: counts for target, counts in object_totals.items()}
    while pending:
        folder = pending.pop()
        try:
            entries = os.scandir(folder)
        except FileNotFoundError:
            if not active_writer or folder == directory:
                raise
            continue
        with entries:
            for entry in entries:
                try:
                    info = entry.stat(follow_symlinks=False)
                except FileNotFoundError:
                    if not active_writer:
                        raise
                    continue
                if (entry.is_symlink() or getattr(info, "st_file_attributes", 0) &
                        getattr(stat, "FILE_ATTRIBUTE_REPARSE_POINT", 0x400)):
                    raise ValueError(f"Linked path in managed scratch: {entry.path}")
                if stat.S_ISDIR(info.st_mode):
                    pending.append(entry.path)
                elif stat.S_ISREG(info.st_mode):
                    total += info.st_size
                    if total > maximum:
                        raise ValueError("Aggregate build storage limit exceeded; review existing scratch")
                    if object_totals is not None and entry.name.lower().endswith((".o", ".obj")):
                        for prefix, counts in prefixes.items():
                            if entry.path.startswith(prefix):
                                counts["files"] += 1
                                counts["bytes"] += info.st_size
                                break
                else:
                    raise ValueError(f"Unknown file type in managed scratch: {entry.path}")
    return total


@contextmanager
def scratch_admission(root, reserve):
    """Hold one reservation across an entire managed writer operation."""
    build = root / "build"
    if linked_path(build) or not 0 < reserve <= SCRATCH_LIMIT:
        raise ValueError("Managed scratch requires a physical build folder and a bounded reservation")
    # Keep the lock outside build so rejected admission creates no job output.
    lock = root / ".forerunner-storage.lock"
    # Only Update Latest holds the process-lifetime cross-project lease.
    # Give its own new reservation the same Windows close-on-exit lifetime.
    # Exclusive create still refuses any pre-existing storage lock.
    automatic = os.name == "nt" and getattr(_latest, "owner", False)
    try:
        if automatic:
            fd = os.open(lock, os.O_CREAT | os.O_EXCL | os.O_WRONLY | os.O_TEMPORARY | os.O_BINARY)
            held = os.fdopen(fd, "w", encoding="ascii")
        else:
            held = lock.open("x", encoding="ascii")
    except FileExistsError as error:
        raise ValueError("Another managed job is active or interrupted; inspect its storage lock") from error
    with held:
        identity = os.fstat(held.fileno())
        try:
            held.write(f"{os.getpid()}\n")
            held.flush()
            used = scratch_usage(build, SCRATCH_LIMIT - reserve) if build.exists() else 0
            project = scratch_usage(root, sys.maxsize, active_writer=True)
            if project + reserve > PROJECT_LIMIT:
                raise ValueError(f"Project storage limit {PROJECT_LIMIT:,} bytes: "
                                 f"{project:,} present + {reserve:,} requested. No build started.")
            if shutil.disk_usage(root).free < reserve + MINIMUM_FREE:
                raise ValueError("The build reservation would violate the minimum free space")
            print(f"Scratch admission: {used:,} used + {reserve:,} reserved of {SCRATCH_LIMIT:,} bytes", flush=True)
            yield
            if build.exists():
                scratch_usage(build)
            if scratch_usage(root, sys.maxsize, active_writer=True) > PROJECT_LIMIT:
                raise ValueError(f"Project exceeded {PROJECT_LIMIT:,} bytes during the job. Review its output.")
        finally:
            # An interrupted exclusive lock stays for owner review. Never
            # remove a lock that somebody replaced during this invocation.
            held.close()
            if not automatic and not linked_path(lock):
                try:
                    if os.path.samestat(lock.stat(), identity):
                        lock.unlink()
                except FileNotFoundError:
                    pass


_latest = threading.local()


@contextmanager
def latest_update_lease():
    """Keep the shared slot between the updater's sequential resource watches."""
    if getattr(_latest, "owner", False):
        raise OSError("A Latest update is already active")
    with intensive_lease("build"):
        _latest.owner = True
        try:
            yield
        finally:
            del _latest.owner


@contextmanager
def intensive_lease(operation):
    """One Windows user, both projects. Never recover a foreign/stale lock."""
    # Only this thread's two updater phases can reuse the open Windows
    # handle. Other jobs and child processes must acquire their own lease.
    if operation in ("build", "update smoke") and getattr(_latest, "owner", False):
        yield
        return
    folder = Path(os.environ["LOCALAPPDATA"])
    if not folder.is_absolute() or linked_path(folder):
        raise OSError("Unsafe QA lock directory")
    path = folder / "Spark-Forerunner-intensive-v1.lock"
    # A grouped release check can encounter an active editor playtest.
    # Wait only for the file to clear. Each gameplay job takes a fresh
    # lease and samples its own resources once admitted.
    queued = (operation in ("build", "update smoke", "gameplay", "multiplayer", "six-guest rotation", "headless multiplayer")
              and os.environ.get("FORERUNNER_QUEUE_LATEST") == "1")
    deadline = time.monotonic() + 600 if queued else None
    announced = False
    while True:
        try:
            # Windows removes this non-inheritable lease on last close.
            fd = os.open(path, os.O_CREAT | os.O_EXCL | os.O_WRONLY | os.O_TEMPORARY | os.O_BINARY)
            break
        except OSError as error:
            if deadline is None or not isinstance(error, FileExistsError):
                raise OSError(f"QA paused. Cannot exclusively reserve {path}. Check active Spark/Forerunner jobs.") from error
            remaining = deadline - time.monotonic()
            if remaining <= 0:
                raise OSError(f"Timed out waiting for {path}. Retry after the active job finishes.") from error
            if not announced:
                print("Waiting up to 10 minutes for the active Spark or Forerunner job to finish...", flush=True)
                announced = True
            time.sleep(min(5, remaining))
    with os.fdopen(fd, "w", encoding="ascii") as stream:
        json.dump(dict(project="Forerunner", operation=operation, ownerPid=os.getpid(),
                       nonce=os.urandom(16).hex(), started=time.time()), stream)
        stream.flush()
        yield


def resource_sample(paths, *, graphics=True):
    """Return available physical and commit headroom, busiest GPU and least free volume."""
    kernel = ctypes.WinDLL("kernel32", use_last_error=True)

    def cpu():
        counters = (ctypes.c_uint64 * 3)()
        if not kernel.GetSystemTimes(*(ctypes.byref(counters, i * 8) for i in range(3))):
            raise ctypes.WinError(ctypes.get_last_error())
        return tuple(counters)

    start = cpu()
    before = time.monotonic()
    time.sleep(0.4)
    wake_lag_ms = max(0, round((time.monotonic() - before - 0.4) * 1000))
    idle, system, user = (a - b for a, b in zip(cpu(), start))
    total = system + user
    if not 0 <= idle <= total or not total:
        raise OSError("Invalid CPU sample")
    # MEMORYSTATUSEX starts with two DWORDs followed by seven DWORDLONGs.
    memory = (ctypes.c_uint64 * 8)()
    memory[0] = ctypes.sizeof(memory)
    if not kernel.GlobalMemoryStatusEx(ctypes.byref(memory)):
        raise ctypes.WinError(ctypes.get_last_error())
    free = min(shutil.disk_usage(path).free for path in paths)
    sample = dict(cpu=round(100 * (total - idle) / total), ram=memory[2] >> 20,
                  commit=memory[4] >> 20, disk=free >> 20, wake_lag_ms=wake_lag_ms)
    if not graphics:
        return sample
    smi = Path(os.environ["SystemRoot"]) / "System32" / "nvidia-smi.exe"
    if not smi.is_file():
        raise OSError("QA paused. No supported GPU telemetry available")
    result = subprocess.run([str(smi), "--query-gpu=utilization.gpu,memory.free",
                             "--format=csv,noheader,nounits"], capture_output=True, text=True,
                            timeout=3, creationflags=subprocess.CREATE_NO_WINDOW)
    rows = [tuple(map(int, line.split(","))) for line in result.stdout.splitlines()]
    if result.returncode or not rows or any(len(row) != 2 or not 0 <= row[0] <= 100 or row[1] < 0 for row in rows):
        raise OSError("QA paused. Invalid GPU telemetry")
    return dict(sample, gpu=max(row[0] for row in rows), vram=min(row[1] for row in rows))


# Desktop free-memory deltas in MiB, not GPU specifications. See TEST_EVIDENCE.
# Reserve one observed refill burst beyond the peak for each concurrent client.
# Sequential passes share the same allowance. Unknown backends use the largest
# observed native capture. Never infer path-tracing capacity from these samples.
def graphics_budget(operation):
    if operation == "six-guest rotation":
        # bb9a10dd, dedicated B30 -> A30. Both deltas cover the whole batch.
        return 5823 + 1026, 1026
    peak, burst = (491, 370)
    if operation in ("update smoke", "smoke"):
        peak, burst = 304, 144
    elif operation == "lighting tracing":
        # Spark 993b847c + edd7a52e, single-client Vulkan CE ray/path captures.
        peak, burst = 1160, 447
    elif operation == "lighting d3d11":
        peak, burst = 312, 181
    clients = 2 if operation == "multiplayer" else 1
    return clients * (peak + burst), clients * burst


def compiler_plan(sample, incremental):
    """Windows Ninja only. Keep the reservation fixed for the whole job."""
    available = min(sample["ram"], sample["commit"])
    if available < (4096 if incremental else 6144):
        raise OSError("Insufficient physical RAM or commit for compilation")
    # The largest measured Clang tree was 918 MiB. Allow 1280 per worker,
    # including build overhead. The 146 MiB linker fits in one worker slot.
    if available < 6144:
        return 1, 2816
    jobs = max(2, min(4, (available - 5120) // 1280))
    if sample["cpu"] >= 90:
        jobs = 1
    return jobs, min(5120, available - jobs * 1280)


def resource_pressure(sample, admission=False, *, graphics=True, operation="gameplay", previous_free=None,
                      reserve=None):
    # MiB free, apart from percent busy. Leave room for the desktop and
    # unrelated work. Hard floors abort immediately, busy samples get grace.
    memory = 8192 if admission else 5120
    if not graphics and operation in ("incremental", "compile"):
        if admission:
            memory = 4096 if operation == "incremental" else 6144
        elif reserve is not None:
            memory = reserve
    floors = dict(ram=memory, commit=memory, disk=12288 if admission else 8192)
    if admission and operation == "six-guest rotation":
        # Measured desktop commit delta plus the existing emergency reserve.
        floors["commit"] = (26060 - 5204) + 5120
    for name, floor in floors.items():
        if sample[name] < floor:
            return f"{name} below {floor} MiB"
    if graphics:
        free = sample["vram"]
        required, burst = graphics_budget(operation)
        if admission and free < required:
            return f"vram below {operation} QA estimate of {required} MiB"
        if not admission:
            drop = previous_free - free if previous_free is not None else 0
            if free <= 0 or (drop >= free and free < burst):
                return "vram exhausted or falling faster than remaining headroom"
            if free < burst:
                return "vram pressure"
    # Scheduling delay is a proxy for desktop starvation, independent of load.
    if (graphics and sample["gpu"] >= 95) or sample.get("wake_lag_ms", 0) >= 500:
        return "busy"
    return None


def small_rebuild(plan):
    # The last incremental update took 47 edges. Never admit a full
    # regeneration under the reduced single-worker reservation.
    lines = plan.lower().splitlines()
    return bool(lines) and len(lines) <= 64 and all(
        line == b"ninja: no work to do." or
        (re.match(rb"\[\d+/\d+\] windows64 ", line) and b"configure.py" not in line)
        for line in lines)


def windows_link_stats(log):
    """Retained Windows Ninja events in the 24 hours ending at the newest link."""
    links = {}
    objects = {}
    for line in log:
        fields = line.rstrip(b"\r\n").split(b"\t")
        if len(fields) < 5:
            continue
        output = fields[3].replace(b"\\", b"/")
        try:
            start, end, stamp = map(int, fields[:3])
        except ValueError:
            continue
        if 0 <= start <= end and stamp > 0:
            if output == b"build/windows64/halo.exe":
                links[stamp] = start, end
            elif output.startswith(b"build/windows64/obj/") and output.endswith((b".o", b".obj")):
                objects[stamp, output] = start, end
    if not links:
        raise ValueError("No Win64 links retained in Ninja log")
    # Windows Ninja records 100 ns ticks at edge start. A compile-only
    # invocation may precede a link. Count it separately when its timestamp
    # or elapsed end lies outside that link's observed pre-link interval.
    cutoff = max(links) - 86400 * 10_000_000
    window = sorted(stamp for stamp in links if stamp > cutoff)
    counts = [0] * len(window)
    outside = edge_ms = 0
    for (stamp, _), (start, end) in objects.items():
        if not cutoff < stamp <= window[-1]:
            continue
        edge_ms += end - start
        index = bisect_left(window, stamp)
        link_start = links[window[index]][0]
        if end <= link_start and window[index] - stamp <= link_start * 10_000:
            counts[index] += 1
        else:
            outside += 1
    return {"last_link_tick": window[-1], "links": len(window),
            "build_to_link_ms": sum(links[t][1] for t in window),
            "link_ms": sum(links[t][1] - links[t][0] for t in window),
            "retained_win64_24h": {"object_edges_before_links_oldest_first": counts,
                                  "object_edges_outside_link_windows": outside,
                                  "object_edge_ms_summed": edge_ms}}


def windows_build_stats(source):
    """Read one scratch inventory. Object files are part of scratch, not an extra reservation."""
    build = source / "build"
    metadata = {}
    for name in (".ninja_log", ".ninja_deps", "build.ninja"):
        path = source / name
        if linked_path(path):
            raise ValueError(f"Linked Ninja metadata: {path}")
        if path.is_file():
            metadata[name] = path.stat().st_size
    with (source / ".ninja_log").open("rb") as log:
        report = windows_link_stats(log)
    if linked_path(build):
        raise ValueError("Managed scratch requires a physical build folder")
    objects = {target: {"files": 0, "bytes": 0} for target in ("windows", "windows64")}
    used = scratch_usage(build, object_totals=objects) if build.exists() else 0
    report["ninja_metadata_bytes"] = metadata
    report["scratch"] = {"used_bytes": used, "limit_bytes": SCRATCH_LIMIT,
                         "incremental_reserve_bytes": INCREMENTAL_RESERVE,
                         "remaining_after_reserve_bytes": SCRATCH_LIMIT - used - INCREMENTAL_RESERVE,
                         "native_objects": objects}
    # Mirror scratch_admission without taking the lock or counting build twice.
    project = scratch_usage(source, sys.maxsize, active_writer=True)
    free = shutil.disk_usage(source).free
    margins = {"project": PROJECT_LIMIT - project, "scratch": SCRATCH_LIMIT - used,
               "disk": free - MINIMUM_FREE}
    remaining = min(margins.values()) - INCREMENTAL_RESERVE
    report["storage"] = {"project_bytes": project, "project_limit_bytes": PROJECT_LIMIT,
                         "disk_free_bytes": free, "minimum_free_bytes": MINIMUM_FREE,
                         "limiting_budget": min(margins, key=margins.get),
                         "remaining_after_reserve_bytes": remaining,
                         "incremental_shortfall_bytes": max(0, -remaining)}
    return report


def incremental_build(target, ninja, jobs, environment=None):
    from net_compare import qa_batch, run_owned
    warm = target == "windows64" and (ROOT / "build/windows64/halo.exe").is_file()
    with qa_batch(ROOT, "incremental" if warm else "compile") as watch, scratch_admission(ROOT, INCREMENTAL_RESERVE):
        jobs = min(jobs, watch.workers if watch else 4)
        if watch and min(watch.admission["ram"], watch.admission["commit"]) < 6144:
            # A previous executable alone cannot distinguish a clean build
            # from a small edit. A pending regeneration hides the real graph.
            with tempfile.TemporaryFile() as plan:
                run_owned([str(ninja), "-n", target], cwd=ROOT, timeout=30, stdout=plan, check=True)
                plan.seek(0)
                if not small_rebuild(plan.read()):
                    raise OSError("Large or unknown rebuild requires 6144 MiB free RAM and commit")
        print(f"Windows {target}: Ninja -j{jobs}", flush=True)
        # Windows job children have no console. Forward the build log explicitly
        # so a failed compile reports the diagnostic without retaining a log.
        return run_owned([str(ninja), "-j", str(jobs), target], cwd=ROOT, timeout=900,
                         stdout=sys.stdout, stderr=sys.stderr, env=environment).returncode


def git(source, *arguments):
    return subprocess.run(["git", "-C", str(source), *arguments], check=True, capture_output=True).stdout


def work_directory(source, work):
    source, work = Path(source).resolve(), Path(work).resolve()
    if work != source / "build/baseline-export" and (work == source or source in work.parents or work in source.parents):
        raise ValueError("the work directory must be separate from, and outside, the source checkout")
    if work.exists():
        raise ValueError(f"work directory already exists: {work}; choose a new directory (nothing was removed)")
    return source, work


def tracked_files(source):
    """The index's ordinary tracked files, with current worktree contents.

    Untracked and ignored files never enter the export. Conflicts, gitlinks,
    symlinks and paths escaping the checkout are refused, not dereferenced.
    """
    result = []
    for record in git(source, "ls-files", "--stage", "-z").split(b"\0"):
        if not record:
            continue
        metadata, raw_name = record.split(b"\t", 1)
        mode, _, stage = metadata.decode("ascii").split()
        name = raw_name.decode("utf-8")
        relative = PurePosixPath(name)
        if (relative.is_absolute() or not relative.parts or ".." in relative.parts or
                any(part.lower() == ".git" or ":" in part or "\\" in part for part in relative.parts)):
            raise ValueError(f"unsafe tracked path: {name}")
        if stage != "0" or mode not in ("100644", "100755"):
            raise ValueError(f"export requires ordinary, resolved source files; {name} has mode {mode}, stage {stage}")
        if relative.suffix.lower() in GAME_DATA_SUFFIXES:
            raise ValueError(f"game data is excluded from source builds: {name}")
        if relative.suffix.lower() in COMPILED_SUFFIXES:
            raise ValueError(f"compiled binaries are excluded from source builds: {name}")
        original = source.joinpath(*relative.parts)
        if linked_path(original) or source not in original.resolve().parents:
            raise ValueError(f"tracked path links outside ordinary source: {name}")
        if original.exists():
            if not original.is_file():
                raise ValueError(f"tracked source is not a file: {name}")
            result.append((name, mode, original))
    return sorted(result)


def export_source(source, work):
    source, work = work_directory(source, work)
    top = Path(git(source, "rev-parse", "--show-toplevel").decode().strip()).resolve()
    if source != top:
        raise ValueError(f"source must be the repository root: {top}")
    commit = git(source, "rev-parse", "HEAD").decode().strip()
    status = git(source, "status", "--porcelain=v1", "-z", "--untracked-files=no")
    files = tracked_files(source)
    if not any(name == "configure.py" for name, _, _ in files):
        raise ValueError("source checkout has no tracked configure.py")
    work.mkdir(parents=True, exist_ok=False)
    exported = work / "source"
    exported.mkdir()
    digest = hashlib.sha256()
    records = []
    for name, mode, original in files:
        content = original.read_bytes()
        target = exported.joinpath(*PurePosixPath(name).parts)
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(content)
        target.chmod(0o755 if mode == "100755" else 0o644)
        checksum = hashlib.sha256(content).hexdigest()
        # Length-prefixed names keep the snapshot identity unambiguous.
        encoded = name.encode("utf-8")
        digest.update(len(encoded).to_bytes(8, "big") + encoded + mode.encode("ascii") + bytes.fromhex(checksum))
        records.append({"path": name, "mode": mode, "sha256": checksum})
    # Another editor may be working on the checkout. Build one identified
    # snapshot, rather than silently combining files from different edits.
    if (git(source, "rev-parse", "HEAD").decode().strip() != commit or
            git(source, "status", "--porcelain=v1", "-z", "--untracked-files=no") != status or
            [(name, mode) for name, mode, _ in tracked_files(source)] !=
            [(name, mode) for name, mode, _ in files] or
            any(file_checksum(original) != record["sha256"]
                for (_, _, original), record in zip(files, records))):
        raise ValueError("tracked source changed during export; preserved the partial export, choose a new work directory")
    manifest = {"schema": "forerunner.source-build/1", "source_root": str(source), "commit": commit,
                "dirty_tracked_source": bool(status), "tracked_status_sha256": hashlib.sha256(status).hexdigest(),
                "snapshot_sha256": digest.hexdigest(), "files": records, "state": "exported"}
    write_manifest(work, manifest)
    return exported, manifest


def write_manifest(work, manifest):
    temporary = work / (MANIFEST_NAME + ".tmp")
    temporary.write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    temporary.replace(work / MANIFEST_NAME)


def version_key(path):
    return tuple(int(part) for part in Path(path).name.split("."))


def newest_version(folder):
    versions = [path for path in folder.iterdir() if path.is_dir() and re.fullmatch(r"\d+(?:\.\d+)+", path.name)]
    if not versions:
        raise ValueError(f"no versioned toolchain directory in {folder}")
    return max(versions, key=version_key)


def msvc_environment(vctools=None, sdk=None, sdk_version=None, vswhere=None, *, arch="x86"):
    """Read installed tools; never install or change the compiler/SDK."""
    vctools = vctools or os.environ.get("VCToolsInstallDir")
    if not vctools:
        vswhere = vswhere or shutil.which("vswhere") or str(
            Path(os.environ.get("ProgramFiles(x86)", "C:/Program Files (x86)")) /
            "Microsoft Visual Studio/Installer/vswhere.exe")
        result = subprocess.run([str(vswhere), "-latest", "-products", "*", "-requires",
                                 "Microsoft.VisualStudio.Component.VC.Tools.x86.x64", "-property", "installationPath"],
                                check=True, capture_output=True, text=True)
        installation = result.stdout.strip()
        if not installation:
            raise ValueError("vswhere found no MSVC C++ workload; supply --vctools")
        vctools = newest_version(Path(installation) / "VC/Tools/MSVC")
    vctools = Path(vctools).resolve()
    sdk = sdk or os.environ.get("WindowsSdkDir")
    if not sdk:
        import winreg

        try:
            with winreg.OpenKey(winreg.HKEY_LOCAL_MACHINE, r"SOFTWARE\Microsoft\Windows Kits\Installed Roots") as key:
                sdk = winreg.QueryValueEx(key, "KitsRoot10")[0]
        except OSError:
            sdk = Path(os.environ.get("ProgramFiles(x86)", "C:/Program Files (x86)")) / "Windows Kits/10"
    sdk = Path(sdk).resolve()
    sdk_version = sdk_version or os.environ.get("WindowsSDKVersion", "").strip("\\/")
    if sdk_version and not re.fullmatch(r"\d+(?:\.\d+)+", sdk_version):
        raise ValueError("SDK version must be a dotted numeric directory name")
    sdk_version = sdk_version or newest_version(sdk / "Include").name
    includes = [vctools / "include", *(sdk / "Include" / sdk_version / name for name in ("ucrt", "um", "shared", "winrt"))]
    libraries = [vctools / "lib" / arch, *(sdk / "Lib" / sdk_version / name / arch for name in ("ucrt", "um"))]
    for folder in includes + libraries:
        if not folder.is_dir():
            raise ValueError(f"required {arch} toolchain directory is missing: {folder}")
    return {"INCLUDE": ";".join(map(str, includes)), "LIB": ";".join(map(str, libraries))}, {
        "vctools": str(vctools), "sdk": str(sdk), "sdk_version": sdk_version}


def executable_path(value, name, search_path=None):
    value = value or shutil.which(name, path=search_path)
    if not value or not Path(value).is_file():
        raise ValueError(f"missing {name}; supply its explicit path")
    return Path(value).resolve()


def file_checksum(path):
    checksum = hashlib.sha256()
    with open(path, "rb") as source:
        for block in iter(lambda: source.read(1024 * 1024), b""):
            checksum.update(block)
    return checksum.hexdigest()


def build_environment(args, manifest):
    environment = dict(os.environ)
    compiler = args.compiler
    if not compiler and args.toolchain:
        root = Path(args.toolchain).resolve()
        compiler = (root / "bin" if (root / "bin").is_dir() else root) / "clang.exe"
    compiler = executable_path(compiler, "clang")
    if compiler.name.lower() != "clang.exe":
        raise ValueError("the native build invokes clang.exe; select that executable with --compiler")
    python = executable_path(args.python, "python")
    ninja = executable_path(args.ninja, "ninja", search_path=str(python.parent) + os.pathsep + environment.get("PATH", ""))
    environment["PATH"] = os.pathsep.join([str(compiler.parent), str(ninja.parent), str(python.parent), environment.get("PATH", "")])
    tools = {"compiler": compiler, "python": python, "ninja": ninja}
    for name in ("lld-link", "llvm-rc", "llvm-objcopy"):
        tools[name] = executable_path(None, name, search_path=environment["PATH"])
    includes, msvc = msvc_environment(args.vctools, args.sdk, args.sdk_version, args.vswhere)
    environment.update(includes)
    for key in list(environment):
        if key.startswith("HALO_") or key in ("GITHUB_REPOSITORY", "GITHUB_REF", "GITHUB_REF_NAME"):
            del environment[key]
    environment["HALO_RELEASE_BUILD"] = "0"
    environment["HALO_COMMIT"] = manifest["commit"][:12] + (
        "-dirty." + manifest["snapshot_sha256"][:12] if manifest["dirty_tracked_source"] else "")
    metadata = {"msvc": msvc, "include": includes["INCLUDE"], "lib": includes["LIB"], "tools": {}}
    for name, tool in tools.items():
        record = {"path": str(tool), "sha256": file_checksum(tool)}
        if name in ("compiler", "python", "ninja"):
            version = subprocess.run([str(tool), "--version"], check=True, capture_output=True, text=True)
            record["version"] = (version.stdout or version.stderr).splitlines()[0]
        metadata["tools"][name] = record
    return environment, tools, metadata


WINDOWS_TARGET_ARCH = {
    "windows": "x86", "windows64": "x64",
    "server-windows": "x86", "server-windows64": "x64",
}


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--source", type=Path, default=ROOT)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--link-stats", action="store_true",
                      help="read Windows object sizes, scratch budget and retained Ninja work in the 24h "
                           "ending at the last Win64 link. Log compaction omits history. "
                           "Cache hit rates cannot be inferred.")
    mode.add_argument("--check-resources", action="store_true", help="check PC QA headroom without starting a job")
    mode.add_argument("--work", type=Path, help="explicit baseline source export")
    mode.add_argument("--incremental", choices=(*WINDOWS_TARGET_ARCH, "linux", "linux64",
                                                 "macos", "android", "android64", "browser", "web",
                                                 "server"), help="reuse the configured Ninja target")
    parser.add_argument("--toolchain", type=Path, help="LLVM installation or its bin directory")
    parser.add_argument("--compiler", type=Path, help="exact clang.exe to put first on PATH")
    parser.add_argument("--ninja", type=Path)
    parser.add_argument("--python", type=Path, default=Path(sys.executable))
    parser.add_argument("--vctools", type=Path, help="versioned MSVC directory with include/ and lib/x86/")
    parser.add_argument("--sdk", type=Path, help="Windows SDK root containing Include/ and Lib/")
    parser.add_argument("--sdk-version")
    parser.add_argument("--vswhere", type=Path)
    parser.add_argument("--jobs", type=int, default=min(os.cpu_count() or 1, 4), help="maximum four concurrent compiler workers")
    parser.add_argument("--export-only", action="store_true")
    args = parser.parse_args(argv)
    if args.link_stats:
        if os.name != "nt":
            parser.error("Windows Ninja log required")
        try:
            print(json.dumps(windows_build_stats(args.source)))
        except (OSError, ValueError) as error:
            parser.error(str(error))
        return 0
    if args.check_resources:
        if os.name != "nt":
            parser.error("PC headroom checks require Windows")
        try:
            from net_compare import qa_batch
            with qa_batch(ROOT, "preflight"):
                print("PC headroom available. Managed writers still require storage admission.")
            return 0
        except OSError as error:
            print(f"forerunner_build: {error}", file=sys.stderr)
            return 2
    if args.jobs < 1:
        parser.error("--jobs must be positive")
    if args.incremental:
        if args.export_only:
            parser.error("--export-only requires --work")
        try:
            environment = None
            if (os.name == "nt" and args.incremental in WINDOWS_TARGET_ARCH
                    and not os.environ.get("INCLUDE") and not os.environ.get("LIB")):
                paths, _ = msvc_environment(args.vctools, args.sdk, args.sdk_version, args.vswhere,
                                            arch=WINDOWS_TARGET_ARCH[args.incremental])
                environment = {**os.environ, **paths}
            return incremental_build(args.incremental, executable_path(args.ninja, "ninja"), args.jobs, environment)
        except (ValueError, OSError, subprocess.SubprocessError) as error:
            print(f"forerunner_build: {error}", file=sys.stderr)
            return 2
    if os.name != "nt" and not args.export_only:
        parser.error("this baseline builds on native Windows; use --export-only to inspect its source elsewhere")
    source, work = args.source.resolve(), args.work.resolve()
    if source != ROOT or work != ROOT / "build/baseline-export" or linked_path(args.work.absolute()):
        parser.error("use the single physical build/baseline-export folder or --incremental")
    try:
        from contextlib import nullcontext
        from net_compare import qa_batch
        batch = nullcontext() if args.export_only else qa_batch(ROOT, "compile")
        with batch as watch, scratch_admission(ROOT, INCREMENTAL_RESERVE):
            if watch:
                args.jobs = min(args.jobs, watch.workers)
            return build_snapshot(args, work)
    except (ValueError, OSError) as error:
        print(f"forerunner_build: {error}", file=sys.stderr)
        return 2


def build_snapshot(args, work):
    manifest = None
    try:
        exported, manifest = export_source(args.source, work)
        print(f"Exported {len(manifest['files'])} tracked files from {manifest['commit']}", flush=True)
        print(f"Snapshot SHA-256: {manifest['snapshot_sha256']}", flush=True)
        if args.export_only:
            return 0
        environment, tools, toolchain = build_environment(args, manifest)
        commands = [[str(tools["python"]), "configure.py", *CONFIGURE_ARGUMENTS],
                    [str(tools["ninja"]), "-j", str(min(args.jobs, 4)), "windows"]]
        manifest.update({"state": "building", "toolchain": toolchain, "commands": commands,
                         "configure_arguments": list(CONFIGURE_ARGUMENTS)})
        write_manifest(work, manifest)
        for number, command in enumerate(commands):
            log = work / ("configure.log" if number == 0 else "compile.log")
            print(f"Running {subprocess.list2cmdline(command)}; log: {log}", flush=True)
            with open(log, "w", encoding="utf-8") as output:
                from net_compare import run_owned
                run_owned(command, cwd=exported, env=environment, stdout=output, stderr=subprocess.STDOUT,
                          timeout=900, check=True)
        binary = exported / "build/windows/halo.exe"
        if not binary.is_file():
            raise ValueError("build reported success but produced no build/windows/halo.exe")
        manifest.update({"state": "compiled", "executable": str(binary), "executable_sha256": file_checksum(binary)})
        write_manifest(work, manifest)
        print(f"Compiled {binary}; SHA-256: {manifest['executable_sha256']}")
        print("Compilation does not establish gameplay or network acceptance.")
        return 0
    except (ValueError, OSError, subprocess.SubprocessError) as error:
        if manifest is not None:
            manifest.update({"state": "failed", "error": str(error)})
            write_manifest(work, manifest)
        print(f"forerunner_build: {error}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
