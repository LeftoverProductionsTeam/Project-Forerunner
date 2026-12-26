"""Exercise the patched ODST selector with BLF insertion records and synthetic cache reads."""
import shutil
import struct
import subprocess
from pathlib import Path

import pytest


PATCH = Path(__file__).parent / "ark-patches/0001-odst-firefight.patch"
UNCHANGED = "-1 7 8 9"


@pytest.fixture(scope="module")
def selector(tmp_path_factory):
    cc = shutil.which("clang") or shutil.which("cc")
    if not cc:
        pytest.skip("no C compiler")
    # Include unchanged context as well as added lines. The closing brace is a context line.
    text = "".join(line[1:] for line in PATCH.read_text().splitlines(True) if line.startswith(("+", " ")))
    start = text.index("H3_ALIGN static long survival_arena_start(")
    function = text[start:text.index("\n}\n", start) + 3]
    assert "wanted = survival_arena_start(build," in text
    root = tmp_path_factory.mktemp("ark-firefight")
    source, exe = root / "arena.c", root / "arena.exe"
    source.write_text(r"""
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define H3_ALIGN
#define H3_PLAYER_START_SIZE 0x1c
#define NONE (-1)
#define platform_log(...) ((void)0)
struct build { void *cache; unsigned long scenario; };
static long insertion, masks[7];
static long h3_insertion_asked(void) { return insertion; }
static unsigned read16(unsigned char *p) { return p[0] | (p[1] << 8); }
static int h3_cache_block(void *cache, unsigned long at, long size, long *count, unsigned long *addr)
{
    assert(at == 0x174 && size == 0x28);
    *count = 7;
    *addr = 0x400;
    return 1;
}
static unsigned long h3_cache_read32(void *cache, unsigned long at)
{
    assert(at >= 0x40c && (at-0x40c) % 0x28 == 0 && (at-0x40c) / 0x28 < 7);
    return masks[(at-0x40c) / 0x28];
}
static int h3_cache_read(void *cache, unsigned long at, size_t size, unsigned char *out)
{
    /* In the sibling BSP, wrong insertion, not Firefight, outside, valid. */
    static const float points[][3] = {{1,2,3}, {20,1,1}, {21,2,2}, {-1,3,3}, {22,4,5}};
    unsigned long i = (at-0x800)/0x1c;
    assert(at == 0x800 + 0x1c*i && i < 5 && size == 0x18);
    memset(out, 0, size);
    memcpy(out, points[i], 12);
    out[0x14] = i == 1 ? 4 : 5;
    out[0x16] = i == 2 ? 0 : 1;
    return 1;
}
/* Compact cluster indices need not equal scenario BSP order. */
static struct { struct { int order; } bsps[2]; } level_clusters = {{{2},{1}}};
static long level_clusters_of(float const *p, unsigned long mask)
{
    return p[0] < 0 ? NONE : p[0] < 10 ? 1 : 0;
}
""" + function + r"""
int main(int argc, char **argv)
{
    struct build b = {NULL, 0x100};
    float point[3] = {7,8,9};
    insertion = atoi(argv[1]);
    masks[5] = atoi(argv[2]);
    masks[6] = atoi(argv[3]);
    long bsp = survival_arena_start(&b, "", "arena", 0x800, atoi(argv[4]), point);
    printf("%ld %.0f %.0f %.0f\n", bsp, point[0], point[1], point[2]);
    return 0;
}
""")
    subprocess.run([cc, "-std=c99", str(source), "-o", str(exe)], check=True, timeout=30)
    return exe


@pytest.fixture
def select(selector, tmp_path):
    (tmp_path / "info").mkdir()
    path = tmp_path / r"info\arena.mapinfo"  # Ark's path separator, including on POSIX hosts.

    def run(data, insertion=5, sibling=3, active=7, count=5):
        if data is not None:
            path.write_bytes(data)
        args = [selector, str(insertion), str(sibling), str(active), str(count)]
        return subprocess.check_output(args, cwd=tmp_path, text=True, timeout=5).strip()
    return run


def mapinfo():
    data = bytearray(0x98F0)
    data[:4] = b"_blf"
    struct.pack_into(">4sIHH", data, 0x30, b"levl", 0x98C0, 3, 1)
    for index, flags, zone in [(4, 3, 5), (5, 1, 6)]:
        struct.pack_into(">BBH", data, 0x1160 + index * 0xF10, 1, flags, zone)
    return data


def test_overlapping_arenas_select_an_authored_start(select):
    data = mapinfo()
    assert select(data) == "2 22 4 5"
    assert select(data, sibling=5) == "1 1 2 3"
    assert select(data, count=4) == UNCHANGED
    assert select(data, insertion=4) == UNCHANGED


def test_ambiguous_or_unrelated_zones_keep_the_original_start(select):
    data = mapinfo()
    for sibling, active in [(0, 7), (3, 3), (3, 15), (9, 5)]:
        assert select(data, sibling=sibling, active=active) == UNCHANGED


def test_missing_or_malformed_metadata_preserves_position(select):
    assert select(None) == UNCHANGED
    data = mapinfo()
    assert select(data[:0x1160 + 8 * 0xF10 + 3]) == UNCHANGED  # Truncated final insertion.
    row = 0x1160 + 5 * 0xF10
    for offset, value in [(0, 0), (0x30, 0), (0x39, 4), (row + 1, 0), (row + 3, 7)]:
        invalid = data.copy()
        invalid[offset] = value
        assert select(invalid) == UNCHANGED
    for insertion in (-1, 9):
        assert select(data, insertion=insertion) == UNCHANGED
