"""Exercise the actual benchmark reader and stage lifecycle without running a game."""
import hashlib
import json
import os
from pathlib import Path
import sys
from types import SimpleNamespace

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parent))
import bench  # noqa: E402


def digest(value):
    return hashlib.sha256(value).hexdigest()


LEVEL = "loaded\t0.0\t0.000\tui\nloaded\t1.0\t0.000\tsidewinder\n"
FRAME = "frame\t1.2\t200.0\tsidewinder\n"


@pytest.mark.parametrize("lines", [
    LEVEL + FRAME.replace("1.2", "0.9"), LEVEL + FRAME.replace("1.2", "nan"),
    LEVEL + FRAME.replace("200.0", "inf"), LEVEL + FRAME + LEVEL,
    FRAME, LEVEL, LEVEL + FRAME.replace("sidewinder", "bloodgulch"),
    LEVEL + FRAME + "loaded\t1.3\t0\tbloodgulch\n", LEVEL + "frame\tbroken\n",
    LEVEL + FRAME + "stopped\tafter 250000 lines\n",
])
def test_reject_ambiguous_or_unrendered_level(tmp_path, lines):
    path = tmp_path / "levels.tsv"
    path.write_text(lines)
    with pytest.raises(RuntimeError):
        bench.verify_level(path, "sidewinder", rendered=True)


def test_headless_only_needs_load(tmp_path):
    path = tmp_path / "levels.tsv"
    path.write_text(LEVEL)
    bench.verify_level(path, "sidewinder", rendered=False)


@pytest.mark.skipif(os.name != "nt", reason="Windows profile isolation")
@pytest.mark.parametrize("failure", ["none", "scope", "ticks", "stop", "map", "fallback"])
def test_pc_benchmark_lifecycle(tmp_path, monkeypatch, failure):
    maps = tmp_path / "maps"
    maps.mkdir()
    level = maps / "sidewinder.map"
    level.write_bytes(b"test-map")
    binary = tmp_path / "fixture.exe"
    binary.write_bytes(b"test-exe")
    output = tmp_path / "result.json"
    work = tmp_path / "work"
    work.mkdir()
    keep = work / "build0-vulkan-0"
    keep.mkdir()
    (keep / "existing").write_text("keep")
    args = SimpleNamespace(inputs=None, map="sidewinder", maps=maps, work=work, ticks=2,
        warmup=1, seed=137, runs=2, size="640x480", json=output)
    stages = []

    def play(binary, maps, work, name, mode, inputs, game_map, ticks, seed, bot=True, extra_env=None):
        assert all(not folder.exists() for folder in stages)
        assert game_map == "sidewinder"
        folder = Path(work) / name
        stages.append(folder)
        folder.mkdir()
        timing = Path(extra_env["HALO_FRAME_TIMES"])
        assert timing.parent == folder
        (folder / "hashes.txt").write_text("0 first\n1 last\n")
        if mode == "record":
            Path(inputs).write_bytes(b"recording")
            timing.write_text(LEVEL)
            return
        assert Path(inputs).read_bytes() == b"recording"
        if failure == "stop":
            raise KeyboardInterrupt
        if failure == "ticks":
            (folder / "hashes.txt").write_text("0 first\n1 wrong\n")
        if failure == "map":
            level.write_bytes(b"changed")
        (folder / "cache").mkdir()
        (folder / "cache" / "keys").write_bytes(b"shader cache")
        timing.write_text(LEVEL + (FRAME if failure != "scope" else ""))
        (folder / "out.log").write_text("renderer=" + ("gl" if failure == "fallback" else "bgfx-vulkan"))
        Path(extra_env["HALO_FRAME_LOG"]).write_text("0 120000 190\n1 4000 200\n")

    monkeypatch.setattr(bench.determinism, "play", play)
    original = bench.determinism.copy_environment
    if failure == "none":
        assert bench.measure(args, [str(binary)], ["vulkan"], work) == 0
        report = json.loads(output.read_text())
        assert report["map"] == "sidewinder" and report["map_sha256"] == digest(b"test-map")
        assert report["inputs_sha256"] == digest(b"recording")
        result, = report["results"]
        assert result["binary_sha256"] == digest(b"test-exe")
        assert result["runs"] == 2 and result["worst_ms"] == 4
        assert result["worst_including_entry_ms"] == 120
        assert result["entry_traces"] == [
            {"load_to_first_frame_ms": 200, "worst_including_entry_tick": 0,
             "worst_including_entry_ms": 120},
            {"load_to_first_frame_ms": 200, "worst_including_entry_tick": 0,
             "worst_including_entry_ms": 120},
        ]
        assert result["max_end_stage_bytes"] > result["max_end_cache_bytes"] == 12
        assert len(stages) == 3
        with pytest.raises(RuntimeError, match="Retaining"):
            bench.measure(args, [str(binary)], ["vulkan"], work)
    else:
        with pytest.raises(KeyboardInterrupt if failure == "stop" else RuntimeError):
            bench.measure(args, [str(binary)], ["vulkan"], work)
        assert not output.exists()
    assert bench.determinism.copy_environment is original
    assert all(not folder.parent.exists() for folder in stages)
    assert (work / "inputs.bin").read_bytes() == b"recording"
    assert (keep / "existing").read_text() == "keep"
