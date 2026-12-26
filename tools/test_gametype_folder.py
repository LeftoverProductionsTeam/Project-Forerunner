"""Runs the C tests of the player's game type files (port/linux/src/
gametype_folder.c) with the build machine's C compiler, in a scratch folder.
The unit uses the matching native file layer."""
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parent.parent


def compiler():
    """Finds a C compiler on the build machine.

    Returns the path of clang, cc or gcc (the first found), or None.
    """
    for name in ("clang", "cc", "gcc"):
        path = shutil.which(name)
        if path:
            return path
    return None


def test_gametype_folder(tmp_path):
    """Builds the game type files' unit with its tests, warnings as errors, and runs them."""
    cc = compiler()
    if not cc:
        pytest.skip("no C compiler")
    windows = sys.platform == "win32"
    binary = tmp_path / ("gametype_folder_test.exe" if windows else "gametype_folder_test")
    files = "port/windows/src/win32_files.c" if windows else "port/linux/src/posix_files.c"
    scratch = tmp_path / "scratch"
    scratch.mkdir()
    libraries = [] if windows else ["-lpthread"] + (["-ldl"] if sys.platform.startswith("linux") else [])
    build = subprocess.run(
        [cc, "-std=gnu11", "-Wall", "-Wextra", "-Werror", "-O1", "-D_GNU_SOURCE", "-D_FILE_OFFSET_BITS=64",
         str(ROOT / "port" / "linux" / "tests" / "gametype_folder_test.c"),
         str(ROOT / "port" / "linux" / "src" / "gametype_folder.c"),
         str(ROOT / files), "-I", str(ROOT / "port/linux/src"),
         *libraries, "-o", str(binary)],
        capture_output=True, text=True, timeout=30,
    )
    assert build.returncode == 0, build.stdout + build.stderr
    result = subprocess.run([str(binary), str(scratch)], capture_output=True, text=True, timeout=15)
    assert result.returncode == 0, result.stdout + result.stderr
