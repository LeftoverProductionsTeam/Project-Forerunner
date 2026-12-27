"""A mod's replacements of the game's own files, the medals' icons first
(port/linux/src/port_assets.c over port_mods.c; docs/mod-assets.md),
through port/linux/tests/mod_assets_test.c: an icon written over its cell,
the others kept, a bad file logged and the game's kept, the load order
deciding, a scan again following the files, all folders disabled using none,
and the tags' lookup kept apart. Then the overlay's side (ui_overlay.c, the
bgfx upload) and the docs' key list against medals.json.

Adapted from Milenko, ChupathingyCE PR #4256, GPL-3.0-or-later
https://github.com/ChupathingyCE/chupathingyce/commit/2aa1448ee0bebf367a691b92e0aa0ff20a3d4e51
https://github.com/ChupathingyCE/chupathingyce/pull/4256
"""
import json
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parent.parent
TESTS = ROOT / "port" / "linux" / "tests"
SRC = ROOT / "port" / "linux" / "src"
LIBS = ROOT / "port" / "third_party"
FILES = ROOT / "port/windows/src/win32_files.c" if sys.platform == "win32" else SRC / "posix_files.c"
SOURCES = [TESTS / "mod_assets_test.c", SRC / "port_mods.c", SRC / "port_assets.c", SRC / "posix_ui_font.c",
           FILES, LIBS / "tomlc17/tomlc17.c"]
OVERLAY = (ROOT / "port" / "linux" / "src" / "ui_overlay.c").read_text(encoding="utf-8")
BGFX = (ROOT / "port" / "linux" / "src" / "d3d8_bgfx.inl").read_text(encoding="utf-8")
MEDALS = json.loads((ROOT / "port" / "assets" / "medals" / "medals.json").read_text(encoding="utf-8"))


def test_mod_assets_harness(tmp_path):
    windows = sys.platform == "win32"
    if windows:
        cc = shutil.which("x86_64-w64-mingw32-clang")
        if not cc:
            bundled = (ROOT / "build/toolchain").glob("llvm-mingw-*/bin/x86_64-w64-mingw32-clang.exe")
            cc = max(bundled, default=None) or shutil.which("clang")
        options = ["--target=x86_64-w64-windows-gnu", "-D_CRT_SECURE_NO_WARNINGS"]
    else:
        cc = shutil.which("clang") or shutil.which("cc") or shutil.which("gcc")
        options = ["-D_GNU_SOURCE", "-pthread"]
    if not cc:
        pytest.skip("needs LLVM-MinGW on Windows or a native C compiler")
    # Test against the actual scanner, atlas, image decoder, TOML and native file backend.
    # Relative paths keep the Windows file backend inside a short, disposable data root.
    with tempfile.TemporaryDirectory(prefix="medal assets ", dir=tmp_path) as work:
        harness = Path(work) / ("mod_assets_test.exe" if windows else "mod_assets_test")
        command = [cc, *options, "-std=gnu11", "-Wall", "-Wextra", "-Wno-unused-function", "-O1",
                   "-DHALO_MEDAL_ICONS", "-DHALO_GAME_BROWSER", "-D__HALO_LINUX_PLATFORM_H",
                   "-include", str(TESTS / "mod_assets_platform.h"), "-iquote", str(SRC),
                   "-I", str(TESTS / "mod_assets_sdl"), "-I", str(LIBS / "tomlc17"), "-I", str(LIBS / "stb"),
                   "-o", str(harness), *map(str, SOURCES), "-lm"]
        if sys.platform.startswith("linux"):
            command.append("-ldl")
        built = subprocess.run(command, cwd=work, capture_output=True, text=True, timeout=90)
        assert built.returncode == 0, built.stdout + built.stderr
        root = Path(work) / "game data"
        root.mkdir()
        result = subprocess.run([str(harness), root.name], cwd=work, capture_output=True, text=True, timeout=30)
        assert result.returncode == 0, result.stdout + result.stderr
        assert "FAIL" not in result.stdout
        assert "PASSED" in result.stdout


def function(source, name):
    match = re.search(r"^(?:static )?[a-z][^;\n]*\b" + name + r"\((?:[^;{]*?)\)\s*\n\{", source, re.M | re.S)
    assert match, name
    return source[match.start():source.index("\n}\n", match.end()) + 3]


def test_the_overlay_makes_the_atlas_again_when_the_mods_change():
    medal = function(OVERLAY, "ui_overlay_medal")
    assert "port_assets_generation()" in medal
    assert "overlay.medals_uploaded = 0;" in medal and "overlay.medals_serial++;" in medal
    texels = function(OVERLAY, "medal_texels")
    assert "port_assets_atlas(to, ui_medal_atlas_width, ui_medal_atlas_height, ui_medal_atlas_cell" in texels
    assert '"medals", medal_key' in texels
    # The PC overlay uses the existing medal feature and keeps console assets intact.
    assert texels.index("#ifdef HALO_MEDAL_ICONS") < texels.index("#ifndef HALO_CONSOLE") < texels.index("port_assets_atlas(")
    # (bgfx sends the atlas again when its serial changes)
    assert "bg.overlay_medals_serial != medals_serial" in BGFX
    assert "overlay.medals_serial," in OVERLAY


def test_the_docs_list_every_medal_key():
    docs = (ROOT / "docs" / "mod-assets.md").read_text(encoding="utf-8")
    keys = [medal["key"] for medal in MEDALS["medals"]]
    listed = re.findall(r"^\| `([a-z0-9_]+)` \|", docs, re.M)
    assert listed == keys, "docs/mod-assets.md's key list is stale: python3 tools/medal_pack.py --docs"


def test_medal_pack_names(monkeypatch):
    monkeypatch.syspath_prepend(str(ROOT / "tools"))
    import medal_pack  # noqa: E402
    keys = medal_pack.medal_keys()
    assert medal_pack.key_for("Double Kill", keys) == "double_kill"
    assert medal_pack.key_for("double-kill", keys) == "double_kill"
    assert medal_pack.key_for("KILLJOY", keys) == "killjoy"
    assert medal_pack.key_for("dubble_kill", keys) is None


def test_medal_pack_preserves_existing_manifest(tmp_path, monkeypatch):
    monkeypatch.syspath_prepend(str(ROOT / "tools"))
    import medal_pack

    art, mod = tmp_path / "art", tmp_path / "My medals"
    art.mkdir()
    mod.mkdir()
    manifest = mod / "mod.toml"
    manifest.write_bytes(b'name = "Local artwork"\n')
    pixels = (ROOT / "port/assets/medals/medals-32.png").read_bytes()
    (art / "Double Kill.png").write_bytes(pixels)
    (art / "Unknown.png").write_bytes(pixels)
    assert medal_pack.pack(art, mod, 256) == 0
    assert manifest.read_bytes() == b'name = "Local artwork"\n'
    output = mod / "assets/medals"
    assert [path.name for path in output.iterdir()] == ["double_kill.png"]
    assert (output / "double_kill.png").read_bytes() == pixels
