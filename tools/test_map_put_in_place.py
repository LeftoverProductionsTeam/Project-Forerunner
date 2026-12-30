"""A downloaded Custom Edition map put in place beside another version of
it (port/linux/src/map_download.c's put_in_place), and the Linux and macOS
MoveFileA (port/linux/src/xbox_files.c) it goes through.

Build 6 on Linux: joining a host whose version of floodgulch5.5 differed
from the player's failed every time with "maps_ce/floodgulch5.5.map could
not be put in place (is it there already?)". put_in_place took every failed
move for a file in the way, and a move onto another file system (a maps_ce
that is a link to another drive) failed twice over. Now: a move across file
systems copies, as Windows's MoveFileA does; a move that fails for another
reason says its error and touches nothing; a file of the hashed name there
already is kept when its hash says it is this map; and the file that landed
is hashed once more where its hash is known. The functions are compiled
from the game's source with stand-ins, against real files."""
import os
import re
import shutil
import struct
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
from harness import function, read  # noqa: E402

DOWNLOAD = read("port/linux/src/map_download.c")
FILES = read("port/linux/src/xbox_files.c")

PLACE_HARNESS = r"""
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
typedef unsigned long DWORD;
#define ERROR_ALREADY_EXISTS 183L
#define ERROR_GEN_FAILURE 31L
#define MAP_DOWNLOAD_PATH_SIZE 512
static struct { unsigned int version; char installed[48]; } map_download;
static DWORD last_error;
static DWORD GetLastError(void) { return last_error; }
static void SetLastError(DWORD error) { last_error = error; }
static char root[512];
static int fail_moves;
static void translate(const char *path, char *out, size_t size)
{
	size_t index;
	if (!strncmp(path, "d:\\", 3)) { snprintf(out, size, "%s/%s", root, path + 3); }
	else snprintf(out, size, "%s", path);
	for (index = 0; out[index]; index++) if (out[index] == '\\') out[index] = '/';
}
static int MoveFileA(const char *from_path, const char *to_path)
{
	char from[1024], to[1024];
	struct stat information;
	translate(from_path, from, sizeof(from));
	translate(to_path, to, sizeof(to));
	if (stat(to, &information) == 0) { SetLastError(ERROR_ALREADY_EXISTS); return 0; }
	if (fail_moves) { SetLastError(ERROR_GEN_FAILURE); return 0; }
	if (rename(from, to) != 0) { SetLastError(errno == EEXIST ? ERROR_ALREADY_EXISTS : ERROR_GEN_FAILURE); return 0; }
	return 1;
}
static int DeleteFileA(const char *path) { char local[1024]; translate(path, local, sizeof(local)); return unlink(local) == 0; }
/* (a stand-in hash: the file's first four bytes, big-endian) */
static void map_file_hash_forget(const char *path) { (void)path; }
static int map_file_hash_prefix(const char *path, unsigned int *prefix)
{
	char local[1024]; unsigned char head[4]; FILE *file;
	translate(path, local, sizeof(local));
	file = fopen(local, "rb");
	if (!file || fread(head, 1, 4, file) != 4) { if (file) fclose(file); return 0; }
	fclose(file);
	*prefix = ((unsigned int)head[0] << 24) | ((unsigned int)head[1] << 16) | ((unsigned int)head[2] << 8) | head[3];
	return 1;
}
#define MAP_ARCHIVE_HASH_SIZE 32
static int map_file_hash_whole(const char *path, unsigned char *out)
{
	char local[1024];
	translate(path, local, sizeof(local));
	FILE *file = fopen(local, "rb");
	if (!file) return 0;
	size_t n = fread(out, 1, MAP_ARCHIVE_HASH_SIZE, file);
	fclose(file);
	return n == MAP_ARCHIVE_HASH_SIZE;
}
static int map_archive_hashed_name(const char *name, char *base, int base_size, unsigned int *prefix)
{
	size_t length = strlen(name);
	if (length < 10 || name[length - 9] != '_') return 0;
	if (sscanf(name + length - 8, "%8x", prefix) != 1) return 0;
	snprintf(base, (size_t)base_size, "%.*s", (int)(length - 9), name);
	return 1;
}
static void platform_log(const char *format, ...) { (void)format; }
@FUNCTIONS@
int main(int argc, char **argv)
{
	char beside[48] = "", error[160] = "";
	const char *installed;
	if (argc != 7) return 2;
	snprintf(root, sizeof(root), "%s", argv[1]);
	map_download.version = (unsigned int)strtoul(argv[4], NULL, 16);
	fail_moves = atoi(argv[5]);
	installed = put_in_place(argv[2], argv[3], !strcmp(argv[2], argv[3]) ? 0 : 1, argv[6], beside, error, sizeof(error));
	printf("installed=%s\nerror=%s\n", installed ? installed : "", error);
	return 0;
}
"""

MOVE_HARNESS = r"""
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
typedef int BOOL;
typedef unsigned long DWORD;
typedef const char *LPCSTR;
#define WINAPI
#define TRUE 1
#define FALSE 0
#define ERROR_ALREADY_EXISTS 183L
#define ERROR_SUCCESS 0L
#ifndef O_CLOEXEC
#define O_CLOEXEC 0
#endif
struct posix_file_information { int size; };
static int posix_stat(const char *path, struct posix_file_information *information)
{ struct stat s; (void)information; return stat(path, &s); }
static void platform_translate_path(const char *path, char *out, size_t size) { snprintf(out, size, "%s", path); }
static DWORD last_error;
static DWORD GetLastError(void) { return last_error; }
static void SetLastError(DWORD error) { last_error = error; }
static DWORD platform_set_last_error_from_errno(int error) { last_error = error == EEXIST ? ERROR_ALREADY_EXISTS : 1000 + (DWORD)error; return last_error; }
static int across_devices;
/* (2: another file system, and a file lands at the target just before the copy) */
static int test_rename(const char *from, const char *to)
{
	if (across_devices == 2) { FILE *f = fopen(to, "wb"); if (f) { fputs("theirs", f); fclose(f); } }
	if (across_devices) { errno = EXDEV; return -1; }
	return rename(from, to);
}
#define rename test_rename
static BOOL WINAPI CopyFileA(LPCSTR existing_file_name, LPCSTR new_file_name, BOOL fail_if_exists);
@FUNCTIONS@
int main(int argc, char **argv)
{
	if (argc != 4) return 2;
	across_devices = atoi(argv[1]);
	printf("moved=%d error=%lu\n", MoveFileA(argv[2], argv[3]) ? 1 : 0, GetLastError());
	return 0;
}
"""


def compiler():
    return shutil.which("clang") or shutil.which("cc") or shutil.which("gcc")


def build(tmp_path, name, harness, source, functions):
    cc = compiler()
    if not cc:
        pytest.skip("no C compiler")
    text = "\n".join(function(source, function_name) for function_name in functions)
    text = re.sub(r"^BOOL WINAPI ", "static BOOL WINAPI ", text, flags=re.M)
    code = tmp_path / f"{name}.c"
    code.write_text(harness.replace("@FUNCTIONS@", text))
    binary = tmp_path / name
    subprocess.run([cc, "-std=gnu99", "-Wall", "-Wno-unused-function", str(code), "-o", str(binary)], check=True)
    return binary


@pytest.fixture
def placer(tmp_path_factory):
    return build(tmp_path_factory.mktemp("place"), "place", PLACE_HARNESS, DOWNLOAD,
                 ("final_path", "prefix_of", "placed", "same_download", "put_in_place"))


@pytest.fixture
def mover(tmp_path_factory):
    return build(tmp_path_factory.mktemp("move"), "move", MOVE_HARNESS, FILES, ("CopyFileA", "MoveFileA"))


def map_bytes(prefix, filler=b"x"):
    """a stand-in map whose 'hash' (its first four bytes) is prefix"""
    return struct.pack(">I", prefix) + filler * 64


def place(placer, root, name, asked, version, fail_moves=0):
    root.joinpath("maps_ce").mkdir(exist_ok=True)
    result = subprocess.run([str(placer), str(root), name, asked, f"{version:08x}", str(fail_moves),
                             f"d:\\maps_quarantine\\{asked}.map.download"], capture_output=True, text=True, check=True)
    lines = dict(line.split("=", 1) for line in result.stdout.splitlines())
    return lines["installed"], lines["error"]


def downloaded(root, asked, prefix):
    root.joinpath("maps_quarantine").mkdir(exist_ok=True)
    partial = root / "maps_quarantine" / f"{asked}.map.download"
    partial.write_bytes(map_bytes(prefix))
    return partial


def test_placed_by_name_when_nothing_is_there(placer, tmp_path):
    partial = downloaded(tmp_path, "floodgulch5.5", 0x9FC1B040)
    installed, error = place(placer, tmp_path, "floodgulch5.5", "floodgulch5.5", 0x9FC1B040)
    assert (installed, error) == ("floodgulch5.5", "")
    assert not partial.exists()
    assert (tmp_path / "maps_ce" / "floodgulch5.5.map").read_bytes() == map_bytes(0x9FC1B040)


def test_placed_beside_another_version(placer, tmp_path):
    """ugoboom's case: the player's floodgulch5.5.map is another version"""
    mine = tmp_path / "maps_ce"
    mine.mkdir()
    (mine / "floodgulch5.5.map").write_bytes(map_bytes(0x11111111, b"m"))
    partial = downloaded(tmp_path, "floodgulch5.5", 0x9FC1B040)
    installed, error = place(placer, tmp_path, "floodgulch5.5", "floodgulch5.5", 0x9FC1B040)
    assert (installed, error) == ("floodgulch5.5_9fc1b040", "")
    assert not partial.exists()
    # (the player's file untouched, the host's version beside it)
    assert (mine / "floodgulch5.5.map").read_bytes() == map_bytes(0x11111111, b"m")
    assert (mine / "floodgulch5.5_9fc1b040.map").read_bytes() == map_bytes(0x9FC1B040)


def test_the_hashed_file_there_already_is_kept(placer, tmp_path):
    """a second download of the same version: the file from the first is this map"""
    mine = tmp_path / "maps_ce"
    mine.mkdir()
    (mine / "floodgulch5.5.map").write_bytes(map_bytes(0x11111111, b"m"))
    (mine / "floodgulch5.5_9fc1b040.map").write_bytes(map_bytes(0x9FC1B040))
    partial = downloaded(tmp_path, "floodgulch5.5", 0x9FC1B040)
    installed, error = place(placer, tmp_path, "floodgulch5.5", "floodgulch5.5", 0x9FC1B040)
    assert (installed, error) == ("floodgulch5.5_9fc1b040", "")
    assert not partial.exists()
    assert (mine / "floodgulch5.5_9fc1b040.map").read_bytes() == map_bytes(0x9FC1B040)


def test_another_file_of_the_hashed_name_is_in_the_way(placer, tmp_path):
    mine = tmp_path / "maps_ce"
    mine.mkdir()
    (mine / "floodgulch5.5.map").write_bytes(map_bytes(0x11111111, b"m"))
    (mine / "floodgulch5.5_9fc1b040.map").write_bytes(map_bytes(0x22222222, b"o"))
    downloaded(tmp_path, "floodgulch5.5", 0x9FC1B040)
    installed, error = place(placer, tmp_path, "floodgulch5.5", "floodgulch5.5", 0x9FC1B040)
    assert installed == "" and "in the way" in error
    assert (mine / "floodgulch5.5_9fc1b040.map").read_bytes() == map_bytes(0x22222222, b"o")


def test_a_move_that_fails_otherwise_says_its_error(placer, tmp_path):
    """not 'is it there already?': the error, and nothing of the player's touched"""
    mine = tmp_path / "maps_ce"
    mine.mkdir()
    partial = downloaded(tmp_path, "area54", 0x7E86C0D9)
    installed, error = place(placer, tmp_path, "area54", "area54", 0x7E86C0D9, fail_moves=1)
    assert installed == "" and "error 31" in error and "there already" not in error
    assert partial.exists() and not (mine / "area54.map").exists() and not (mine / "area54_7e86c0d9.map").exists()


def test_a_hashed_name_from_the_host(placer, tmp_path):
    """a host that names the map Sneak_af352483: that file, or beside sneak.map"""
    mine = tmp_path / "maps_ce"
    mine.mkdir()
    downloaded(tmp_path, "sneak", 0xAF352483)
    installed, error = place(placer, tmp_path, "sneak_af352483", "sneak", 0)
    assert (installed, error) == ("sneak", "")
    assert (mine / "sneak.map").exists()


def test_a_hashed_name_there_already_is_kept(placer, tmp_path):
    """the host's Sneak_af352483.map from an earlier download: kept, this copy let go"""
    mine = tmp_path / "maps_ce"
    mine.mkdir()
    (mine / "sneak_af352483.map").write_bytes(map_bytes(0xAF352483))
    (mine / "sneak.map").write_bytes(map_bytes(1))
    partial = downloaded(tmp_path, "sneak", 0xAF352483)
    installed, error = place(placer, tmp_path, "sneak_af352483", "sneak", 0)
    assert (installed, error) == ("sneak_af352483", "")
    assert not partial.exists() and (mine / "sneak.map").read_bytes() == map_bytes(1)
    assert (mine / "sneak_af352483.map").read_bytes() == map_bytes(0xAF352483)


def test_the_landed_file_is_checked(placer, tmp_path):
    """a file that isn't what was downloaded once it landed: removed, refused"""
    mine = tmp_path / "maps_ce"
    mine.mkdir()
    downloaded(tmp_path, "sneak", 0x00000001)
    installed, error = place(placer, tmp_path, "sneak_af352483", "sneak", 0)
    assert installed == "" and "not the same after" in error
    assert not (mine / "sneak.map").exists()


def test_duplicate_plain_name_reuses_existing_file(placer, tmp_path):
    mine = tmp_path / "maps_ce"
    mine.mkdir()
    original = mine / "trial.map"
    original.write_bytes(map_bytes(0x11112222))
    for version in (0, 0x11112222):
        partial = downloaded(tmp_path, "trial", 0x11112222)
        assert place(placer, tmp_path, "trial", "trial", version) == ("trial", "")
        assert not partial.exists() and list(mine.iterdir()) == [original]
        assert original.read_bytes() == map_bytes(0x11112222)


def test_matching_prefix_is_not_a_duplicate(placer, tmp_path):
    mine = tmp_path / "maps_ce"
    mine.mkdir()
    for name in ("sneak", "sneak_af352483"):
        (mine / (name + ".map")).write_bytes(map_bytes(0xAF352483, b"o"))
    partial = downloaded(tmp_path, "sneak", 0xAF352483)
    installed, error = place(placer, tmp_path, "sneak_af352483", "sneak", 0)
    assert not installed and "in the way" in error
    assert partial.exists()
    for name in ("sneak", "sneak_af352483"):
        assert (mine / (name + ".map")).read_bytes() == map_bytes(0xAF352483, b"o")


def move(mover, across, source, target):
    result = subprocess.run([str(mover), str(across), str(source), str(target)], capture_output=True, text=True,
                            check=True)
    match = re.match(r"moved=(\d) error=(\d+)", result.stdout)
    return int(match.group(1)), int(match.group(2))


def test_move_on_one_file_system(mover, tmp_path):
    source = tmp_path / "a.map.download"
    source.write_bytes(b"map")
    assert move(mover, 0, source, tmp_path / "a.map") == (1, 0)
    assert not source.exists() and (tmp_path / "a.map").read_bytes() == b"map"


def test_move_across_file_systems_copies(mover, tmp_path):
    """rename refused with EXDEV (a maps_ce on another drive): copied, the original removed"""
    source = tmp_path / "a.map.download"
    source.write_bytes(b"m" * 100000)
    assert move(mover, 1, source, tmp_path / "a.map") == (1, 0)
    assert not source.exists() and (tmp_path / "a.map").read_bytes() == b"m" * 100000


def test_move_across_file_systems_keeps_a_file_that_appeared(mover, tmp_path):
    """a file that lands at the target between the check and the copy: the
    copy fails, and that file is left as it is"""
    source = tmp_path / "a.map.download"
    source.write_bytes(b"new")
    assert move(mover, 2, source, tmp_path / "a.map") == (0, 183)
    assert source.read_bytes() == b"new" and (tmp_path / "a.map").read_bytes() == b"theirs"


def test_move_never_replaces_a_file(mover, tmp_path):
    source = tmp_path / "a.map.download"
    source.write_bytes(b"new")
    (tmp_path / "a.map").write_bytes(b"old")
    for across in (0, 1):
        assert move(mover, across, source, tmp_path / "a.map") == (0, 183)
        assert source.read_bytes() == b"new" and (tmp_path / "a.map").read_bytes() == b"old"


def test_quarantine_cleanup(tmp_path):
    archive = read("port/linux/src/map_archive.c")
    quick = read("port/linux/src/map_quick_check.c")
    source = "\n".join((function(archive, "device_name"), function(archive, "map_archive_name_valid"),
                        function(quick, "map_quick_check_name"), function(DOWNLOAD, "quarantine_download_name"),
                        function(read("port/linux/src/map_host_download.c"), "map_host_quarantine_paths"),
                        function(DOWNLOAD, "map_download_host_sweep")))
    code = r"""
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define MAP_ARCHIVE_MAXIMUM_NAME_LENGTH 31
#define HALO_HOST_MAP_DOWNLOADS 1
#define MAP_HOST_PATH_SIZE 256
#define MAP_HOST_QUARANTINE_FOLDER "quarantine"
#define FILE_ATTRIBUTE_DIRECTORY 16
#define INVALID_HANDLE_VALUE -1
#define platform_log(...) ((void)0)
#define map_archive_stock_name(n) (!strcmp(n,"bloodgulch"))
typedef int HANDLE;
typedef struct { int dwFileAttributes; const char *cFileName; } WIN32_FIND_DATAA;
static WIN32_FIND_DATAA entries[] = {
    {0,"bigass.v3.map.part"}, {0,"[H2]_Ivory_Tower.map.received"}, {0,"bloodgulch.zip.download"},
    {0,"custom.map.download"}, {16,"directory.map"}, {0,"notes.txt"}, {0,"save.map.bak"},
    {0,"bloodgulch.map"}, {0,"[H2]_Ivory_Tower.map"}, {0,"bloodgulch.map.received"}, {0,"bad..name.map"}, {0,"NUL.map"}, {0,".map.part"},
    {0,"profile.sav"}, {0,"other.zip"}, {0,"long_long_long_long_long_long_long.map.part"}
};
static int current, removed, closed;
static HANDLE FindFirstFileA(const char *path, WIN32_FIND_DATAA *out) { *out=entries[0]; return 1; }
static int FindNextFileA(HANDLE h, WIN32_FIND_DATAA *out) {
    if (++current == sizeof(entries)/sizeof(entries[0])) return 0;
    *out=entries[current]; return 1;
}
static void CloseHandle(HANDLE h) { closed++; }
static int DeleteFileA(const char *path) {
    assert(current<4 && !strncmp(path,"quarantine\\",11));
    assert(!strcmp(path+11,entries[current].cFileName));
    removed++; return 1;
}
""" + source + r"""
int main(void) {
    char part[256], whole[256];
    map_host_quarantine_paths("bigass.v3",part,whole);
    assert(!strcmp(part,"quarantine\\bigass.v3.map.part"));
    assert(!strcmp(whole,"quarantine\\bigass.v3.map.received"));
    map_download_host_sweep();
    assert(removed==4 && closed==1);
    return 0;
}
"""
    cc = compiler()
    if not cc:
        pytest.skip("no C compiler")
    src, exe = tmp_path / "sweep.c", tmp_path / "sweep.exe"
    src.write_text(code)
    subprocess.run([cc, "-std=c99", str(src), "-o", str(exe)], check=True, timeout=30)
    subprocess.run([exe], check=True, timeout=5)


def test_repository_process_paths(tmp_path):
    cc = compiler()
    if not cc:
        pytest.skip("no C compiler")
    src, exe = tmp_path / "repository.c", tmp_path / "repository.exe"
    src.write_text(r"""
#include <assert.h>
#include <stdio.h>
#include <string.h>
#ifndef _WIN32
#define _WIN32 1
#endif
#define MAP_DOWNLOAD_PATH_SIZE 256
#define MAP_HOST_QUARANTINE_FOLDER "quarantine"
static unsigned long pid;
static unsigned long posix_process_id(void) { return pid; }
""" + function(DOWNLOAD, "paths") + r"""
int main(void) {
    char a[256], b[256], c[256], d[256];
    pid=100; paths("bigass.v3",a,b);
    pid=101; paths("bigass.v3",c,d);
    assert(strcmp(a,c) && strcmp(b,d) && strcmp(a,b) && strcmp(c,d));
    assert(!strcmp(a,"quarantine\\repository-100.zip.download"));
    assert(!strcmp(b,"quarantine\\repository-100.map.download"));
    pid=100; paths("another",c,d);
    assert(!strcmp(a,c) && !strcmp(b,d));
    return 0;
}
""")
    subprocess.run([cc, "-std=c99", str(src), "-o", str(exe)], check=True, timeout=30)
    subprocess.run([exe], check=True, timeout=5)
