"""Source-build isolation and identity, using disposable real Git repositories."""
import json
import subprocess

import pytest

import forerunner_build as build


def git(root, *arguments):
    return subprocess.run(["git", "-C", str(root), *arguments], check=True,
                          capture_output=True, text=True).stdout.strip()


@pytest.fixture
def source(tmp_path):
    root = tmp_path / "source with spaces"
    root.mkdir()
    git(root, "init", "-q")
    (root / "configure.py").write_text("# source fixture\n")
    (root / "engine.c").write_text("int original;\n")
    git(root, "add", "configure.py", "engine.c")
    git(root, "-c", "user.name=Build test", "-c", "user.email=build-test@example.invalid",
        "commit", "-qm", "Create source fixture")
    return root


def test_export_identifies_dirty_tracked_source_without_copying_untracked_data(source, tmp_path):
    (source / "engine.c").write_text("int edited;\n")
    (source / "private.iso").write_bytes(b"private data must stay here")
    (source / "build").mkdir()
    (source / "build/halo.exe").write_bytes(b"untracked build")
    original = (source / "engine.c").read_bytes()
    exported, manifest = build.export_source(source, tmp_path / "build with spaces")
    assert (exported / "engine.c").read_bytes() == original
    assert not (exported / ".git").exists()
    assert not (exported / "build").exists()
    assert not (exported / "private.iso").exists()
    assert manifest["commit"] == git(source, "rev-parse", "HEAD")
    assert manifest["dirty_tracked_source"]
    assert {entry["path"] for entry in manifest["files"]} == {"configure.py", "engine.c"}
    assert json.loads((exported.parent / build.MANIFEST_NAME).read_text()) == manifest
    # The compiler's disposable source must never be a writable hardlink.
    (exported / "engine.c").write_bytes(b"compiler changed its copy")
    assert (source / "engine.c").read_bytes() == original


def test_snapshot_identity_changes_with_bytes_and_honors_tracked_deletion(source, tmp_path):
    _, first = build.export_source(source, tmp_path / "first")
    assert not first["dirty_tracked_source"]
    (source / "engine.c").unlink()
    exported, second = build.export_source(source, tmp_path / "second")
    assert not (exported / "engine.c").exists()
    assert second["dirty_tracked_source"]
    assert second["snapshot_sha256"] != first["snapshot_sha256"]
    assert second["tracked_status_sha256"] != first["tracked_status_sha256"]


@pytest.mark.parametrize("destination", ["same", "inside", "ancestor"])
def test_refuses_work_in_or_above_source_without_writing(source, destination):
    work = {"same": source, "inside": source / "generated", "ancestor": source.parent}[destination]
    before = git(source, "status", "--porcelain")
    with pytest.raises(ValueError, match="separate from"):
        build.export_source(source, work)
    assert git(source, "status", "--porcelain") == before
    assert not (source / "generated").exists()


def test_refuses_existing_work_and_preserves_its_contents(source, tmp_path):
    work = tmp_path / "existing"
    work.mkdir()
    marker = work / "previous-good.bin"
    marker.write_bytes(b"keep exactly")
    with pytest.raises(ValueError, match="already exists"):
        build.export_source(source, work)
    assert marker.read_bytes() == b"keep exactly"
    assert sorted(path.name for path in work.iterdir()) == [marker.name]


@pytest.mark.parametrize("name", ["owned.map", "owned.iso", "owned.xiso", "halo.exe", "SDL3.dll", "engine.obj"])
def test_refuses_tracked_game_data_and_compiled_binaries(source, tmp_path, name):
    original = source / name
    original.write_bytes(b"protected fixture")
    git(source, "add", name)
    with pytest.raises(ValueError, match="excluded from source builds"):
        build.export_source(source, tmp_path / "refused")
    assert original.read_bytes() == b"protected fixture"
    assert not (tmp_path / "refused").exists()


def test_refuses_nested_git_source_repository(source, tmp_path):
    nested = source / "nested"
    nested.mkdir()
    git(nested, "init", "-q")
    (nested / "unique.c").write_text("int nested;\n")
    git(nested, "add", "unique.c")
    git(nested, "-c", "user.name=Build test", "-c", "user.email=build-test@example.invalid",
        "commit", "-qm", "Create nested fixture")
    git(source, "add", "nested")
    with pytest.raises(ValueError, match="mode 160000"):
        build.export_source(source, tmp_path / "refused")
    assert not (tmp_path / "refused").exists()


def test_refuses_linked_tracked_file_without_dereferencing(source, tmp_path):
    original = source / "engine.c"
    target = tmp_path / "outside.c"
    target.write_text("int protected;\n")
    original.unlink()
    try:
        original.symlink_to(target)
    except OSError:
        pytest.skip("creating file symlinks requires this host's developer mode or symlink permission")
    with pytest.raises(ValueError, match="links outside"):
        build.export_source(source, tmp_path / "refused")
    assert target.read_text() == "int protected;\n"
    assert not (tmp_path / "refused").exists()


def test_refuses_source_changed_during_export(source, tmp_path, monkeypatch):
    original_checksum = build.file_checksum

    def edited_checksum(path):
        if path.name == "engine.c":
            path.write_text("int concurrent_edit;\n")
        return original_checksum(path)

    monkeypatch.setattr(build, "file_checksum", edited_checksum)
    with pytest.raises(ValueError, match="changed during export"):
        build.export_source(source, tmp_path / "interrupted")
    assert (source / "engine.c").read_text() == "int concurrent_edit;\n"
    assert not (tmp_path / "interrupted" / build.MANIFEST_NAME).exists()


@pytest.mark.skipif(build.os.name != "nt", reason="Native Windows toolchain discovery")
@pytest.mark.parametrize("target,arch", [("server-windows", "x86"), ("server-windows64", "x64"),
                                         ("windows", "x86"), ("windows64", "x64")])
def test_windows_incremental_target_routes_to_guard(monkeypatch, target, arch):
    for name in ("INCLUDE", "LIB"):
        monkeypatch.delenv(name, raising=False)
    monkeypatch.setattr(build, "msvc_environment", lambda *args, arch: ({"LIB": arch}, {}))
    calls = []
    monkeypatch.setattr(build, "incremental_build",
                        lambda name, ninja, jobs, env: calls.append((name, jobs, env["LIB"])) or 17)
    assert build.main(["--incremental", target, "--ninja", build.sys.executable, "--jobs", "2"]) == 17
    assert calls == [(target, 2, arch)]


@pytest.mark.parametrize("arch", ["x86", "x64"])
def test_explicit_msvc_sdk_paths_are_validated(tmp_path, monkeypatch, arch):
    monkeypatch.delenv("WindowsSDKVersion", raising=False)
    vc, sdk, version = tmp_path / "MSVC", tmp_path / "SDK", "10.0.26100.0"
    includes = [vc / "include", *(sdk / "Include" / version / name for name in ("ucrt", "um", "shared", "winrt"))]
    libs = [vc / "lib" / arch, *(sdk / "Lib" / version / name / arch for name in ("ucrt", "um"))]
    for folder in includes + libs:
        folder.mkdir(parents=True)
    environment, metadata = build.msvc_environment(vc, sdk, arch=arch)
    assert environment["INCLUDE"].split(";") == list(map(str, includes))
    assert environment["LIB"].split(";") == list(map(str, libs))
    assert metadata["sdk_version"] == version
    (vc / "lib" / arch).rmdir()
    with pytest.raises(ValueError, match=f"required {arch}"):
        build.msvc_environment(vc, sdk, arch=arch)


@pytest.mark.skipif(build.os.name != "nt", reason="Windows exclusive QA lease")
@pytest.mark.parametrize("operation", ["build", "update smoke", "gameplay", "multiplayer", "headless multiplayer"])
def test_latest_queue_waits_only_for_busy_slot(tmp_path, monkeypatch, operation):
    monkeypatch.setenv("LOCALAPPDATA", str(tmp_path))
    monkeypatch.setenv("FORERUNNER_QUEUE_LATEST", "1")
    lock = tmp_path / "Spark-Forerunner-intensive-v1.lock"
    lock.write_text("Spark")
    waits = []

    def release(seconds):
        waits.append(seconds)
        assert lock.read_text() == "Spark"
        lock.unlink()

    monkeypatch.setattr(build.time, "sleep", release)
    with build.intensive_lease(operation):
        assert waits == [5]
    assert not lock.exists()


@pytest.mark.skipif(build.os.name != "nt", reason="Windows exclusive QA lease")
def test_latest_queue_timeout_preserves_owner(tmp_path, monkeypatch):
    monkeypatch.setenv("LOCALAPPDATA", str(tmp_path))
    lock = tmp_path / "Spark-Forerunner-intensive-v1.lock"
    lock.write_text("Spark")
    monkeypatch.delenv("FORERUNNER_QUEUE_LATEST", raising=False)
    for operation in ("gameplay", "multiplayer"):
        with pytest.raises(OSError, match="QA paused"), build.intensive_lease(operation):
            pytest.fail("ordinary gameplay checks must not queue without opting in")
    monkeypatch.setenv("FORERUNNER_QUEUE_LATEST", "1")
    with pytest.raises(OSError, match="QA paused"), build.intensive_lease("preflight"):
        pytest.fail("preflight should fail immediately")
    clock = iter([0, 601])
    monkeypatch.setattr(build.time, "monotonic", lambda: next(clock))
    with pytest.raises(OSError, match="Timed out"), build.intensive_lease("build"):
        pytest.fail("unexpected admission")
    assert lock.read_text() == "Spark"


def test_windows_sdl_recovery(tmp_path, monkeypatch):
    import hashlib
    import io
    import zipfile
    from tools import windows_build as win

    # Flatten the SDK fixture to exercise the cache without a real download.
    class Flat(type(tmp_path)):
        def __truediv__(self, name):
            return Flat(str(self) + "-" + name)

    monkeypatch.setattr(win, "THIRD_PARTY", tmp_path)
    monkeypatch.setattr(win, "SDL_DIR", Flat(tmp_path / "sdk"))
    required = ["sdk-include-SDL3-SDL.h", "sdk-include-SDL3-SDL_version.h"]
    required += [f"sdk-lib-{arch}-SDL3.{ext}" for arch in ("x86", "x64") for ext in ("dll", "lib")]
    for file in required:
        (tmp_path / file).write_bytes(b"ok")
    monkeypatch.setattr(win.urllib.request, "urlopen", lambda *a, **kw: pytest.fail("unexpected download"))
    win.fetch_sdl()
    for file in required:
        part = tmp_path / file
        part.unlink()
        assert not win.sdl_ready()
        part.touch()
        assert not win.sdl_ready()
        part.write_bytes(b"ok")

    (tmp_path / required[0]).unlink()
    def offline(*args, **kwargs):
        raise TimeoutError("offline")

    monkeypatch.setattr(win.urllib.request, "urlopen", offline)
    with pytest.raises(TimeoutError):
        win.fetch_sdl()
    stream = io.BytesIO()
    with zipfile.ZipFile(stream, "w") as archive:
        archive.writestr(required[0], b"header")
    data = stream.getvalue()
    monkeypatch.setattr(win.urllib.request, "urlopen", lambda *a, **kw: io.BytesIO(data))
    with pytest.raises(SystemExit, match="SHA-256"):
        win.fetch_sdl()
    assert not win.sdl_ready()
    monkeypatch.setattr(win, "SDL_SHA256", hashlib.sha256(data).hexdigest())
    with monkeypatch.context() as patch:
        def interrupted(*args):
            raise OSError("extraction interrupted")

        patch.setattr(zipfile.ZipFile, "extractall", interrupted)
        with pytest.raises(OSError, match="extraction interrupted"):
            win.fetch_sdl()
    assert not win.sdl_ready()
    win.fetch_sdl()
    assert win.sdl_ready()
    assert set(p.name for p in tmp_path.iterdir()) == set(required)
