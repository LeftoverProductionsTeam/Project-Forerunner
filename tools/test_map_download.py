"""The map downloader's checks (port/linux/src/map_archive.c, through
port/linux/tests/map_archive_test.c): map names, network.map_downloads's
words, the zip archives the community map repositories send (stored and
deflated maps, and archives that try to write elsewhere, claim more than
the limit, lie about their sizes or CRC-32, or are damaged), and the Custom
Edition header a downloaded map must have. Built with the build machine's
C compiler and the port's zlib, under AddressSanitizer and
UndefinedBehaviorSanitizer where it has them.

Also the hashed names other builds give the maps their hosts share
(<base>_<8 hex digits>, the digits the start of the map's whole-file hash):
the names read, and the hash against a reference written here in Python.

The last tests download real maps from the community map repository
(maps.halonet.net) and check them as the game does (sneak's whole-file hash
is the one a host named Sneak_af352483 by); they are skipped when the
repository can't be reached, or when HALO_MAP_DOWNLOAD_ONLINE=0."""
import io
import os
import shutil
import struct
import subprocess
import urllib.request
import hashlib
import zipfile
import zlib
from pathlib import Path

import pytest

from tools import fuzz_support  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
SOURCE = ROOT / "port" / "linux" / "src"
ZLIB = ROOT / "port" / "third_party" / "zlib"
ZLIB_SOURCES = ["adler32.c", "crc32.c", "inffast.c", "inflate.c", "inftrees.c", "zutil.c"]
MONOCYPHER = ROOT / "port" / "third_party" / "monocypher"
TEST = ROOT / "port" / "linux" / "tests" / "map_archive_test.c"
SANITIZERS = ["-fsanitize=address,undefined", "-fno-sanitize-recover=all"]
LIMIT = 1024 * 1024 * 1024

# a small, well-known community Custom Edition map on the repository, and its
# header's checksum (what a host advertises as its version). Never one of
# Halo PC's own maps, which the downloader never asks for (STOCK_MAPS)
ONLINE_MAP = "sneak"
ONLINE_CHECKSUM = "4f8d6f69"
# a map a host shared by a hashed name (Sneak_af352483): the repository's
# file, its header's checksum and its whole-file hash's first digits
HASHED_MAP = "sneak"
HASHED_CHECKSUM = "4f8d6f69"
HASHED_PREFIX = "af352483"
ONLINE_URL = "https://maps.halonet.net/halonet/locator.php?format=zip&map={}&type=halom"


def compiler():
    for name in ("clang", "cc", "gcc"):
        path = shutil.which(name)
        if path:
            return path
    return None


@pytest.fixture(scope="module")
def harness(tmp_path_factory):
    cc = compiler()
    if not cc:
        pytest.skip("no C compiler")
    directory = tmp_path_factory.mktemp("map_archive")
    binary = directory / "map_archive_test"
    objects = []
    # (zlib as the port builds it: prefixed, its own warnings its own)
    # (and Monocypher's BLAKE2b, for the hashed names)
    sanitize = SANITIZERS
    for source in [ZLIB / name for name in ZLIB_SOURCES] + [MONOCYPHER / "monocypher.c"]:
        obj = directory / (source.name + ".o")
        result = subprocess.run([cc, "-c", "-O1", "-g", "-w", "-DZ_PREFIX", "-Dz_errmsg=z_port_errmsg",
                                 str(source), "-o", str(obj), *sanitize], capture_output=True, text=True)
        if result.returncode != 0 and sanitize:
            fuzz_support.fallback("no sanitizer runtime")
            sanitize = []
            result = subprocess.run([cc, "-c", "-O1", "-g", "-w", "-DZ_PREFIX", "-Dz_errmsg=z_port_errmsg",
                                     str(source), "-o", str(obj)], capture_output=True, text=True)
        assert result.returncode == 0, result.stderr
        objects.append(obj)
    result = subprocess.run(
        [cc, "-std=c99", "-Wall", "-Wextra", "-Werror", "-O1", "-g", *sanitize, "-DZ_PREFIX",
         "-Dz_errmsg=z_port_errmsg", f"-I{SOURCE}", f"-I{ZLIB}", f"-I{MONOCYPHER}", str(TEST),
         str(SOURCE / "map_archive.c"), str(SOURCE / "map_quick_check.c"),
         *map(str, objects), "-o", str(binary)], capture_output=True, text=True)
    assert result.returncode == 0, result.stdout + result.stderr
    return binary


def run(harness, *arguments):
    result = subprocess.run([str(harness), *map(str, arguments)], capture_output=True, text=True, timeout=300)
    assert result.returncode == 0, result.stdout + result.stderr
    return result.stdout.strip()


def make_map(name="testmap", size=0x3000, version=609, checksum=0x1234ABCD, kind=1, file_length=None,
             tag_offset=0x800, tag_size=0x100, head=b"daeh", foot=b"toof", raw_name=None):
    """a Custom Edition cache file's header, and bytes after it"""
    header = bytearray(0x800)
    header[0:4] = head
    struct.pack_into("<I", header, 0x4, version)
    struct.pack_into("<I", header, 0x8, size if file_length is None else file_length)
    struct.pack_into("<I", header, 0x10, tag_offset)
    struct.pack_into("<I", header, 0x14, tag_size)
    field = raw_name if raw_name is not None else name.encode("ascii")
    header[0x20:0x20 + len(field)] = field
    header[0x40:0x40 + 10] = b"01.00.00.0"
    struct.pack_into("<H", header, 0x60, kind)
    struct.pack_into("<I", header, 0x64, checksum)
    header[0x7FC:0x800] = foot
    body = bytes((index * 7 + 3) & 0xFF for index in range(size - 0x800))
    return bytes(header) + body


def test_protected_scenario_quarantine(harness, tmp_path):
    """Only the header-named CE scenario with complete BSP references qualifies."""
    path = tmp_path / "testmap.map"
    base = 0x40440000
    data = bytearray(make_map(tag_size=0x1000))
    tags = memoryview(data)[0x800:0x1800]
    tags[:] = bytes(len(tags))
    struct.pack_into("<10I", tags, 0, base + 40, 0xe1740000, 0, 2, 0, 0, 0, 0, 0, 0x74616773)
    struct.pack_into("<8I", tags, 40, 0x70726f74, 0, 0, 0xe1740000, base + 110, base + 128, 0, 0)
    struct.pack_into("<8I", tags, 72, 0x73627370, 0, 0, 0xea5d0001, base + 110, 0, 0, 0)
    struct.pack_into("<II", tags, 128 + 0x5a4, 1, base + 0x700)
    struct.pack_into("<8I", tags, 0x700, 0x1800, 0x800, base + 0x2000, 0, 0x73627370, 0, 0, 0xea5d0001)
    path.write_bytes(data)
    assert run(harness, "quick", path, "testmap") == "ok"
    for offset, value in [(4, 0xe1750000), (40, 0), (60, base + 0xff0), (128 + 0x5a4, 17),
                          (128 + 0x5a8, base + 0xffc), (0x700, 0x2fff), (0x708, base),
                          (0x71c, 0xea5c0001), (0x71c, 0xe1740000)]:
        broken = bytearray(data)
        struct.pack_into("<I", broken, 0x800 + offset, value)
        path.write_bytes(broken)
        assert run(harness, "quick", path, "testmap").startswith("refused:"), offset


def make_zip(entries, method=zipfile.ZIP_DEFLATED):
    buffer = io.BytesIO()
    with zipfile.ZipFile(buffer, "w", compression=method) as archive:
        for name, data in entries:
            archive.writestr(zipfile.ZipInfo(name, (2004, 4, 17, 18, 2, 0)), data, compress_type=method)
    return bytearray(buffer.getvalue())


def central(archive, name):
    """the offset of a central directory entry by its name"""
    offset = archive.find(b"PK\x01\x02")
    while offset >= 0:
        length = struct.unpack_from("<H", archive, offset + 28)[0]
        if bytes(archive[offset + 46:offset + 46 + length]) == name.encode():
            return offset
        offset = archive.find(b"PK\x01\x02", offset + 4)
    raise KeyError(name)


def write(tmp_path, data, name="archive.zip"):
    path = tmp_path / name
    path.write_bytes(bytes(data))
    return path


# ---------- names and the setting


@pytest.mark.parametrize("name", ["sneak", "bigass_v2.1", "Coldsnap", "a", "x" * 31, "ze-ro_1.2", "[H2]_Ivory_Tower"])
def test_valid_names(harness, name):
    assert run(harness, "name", name) == "valid"


@pytest.mark.parametrize("name", [".hidden", "a..b", "../x", "a/b", "a\\b", "a b", "x" * 32, "c:x", "map%20",
                                  "[H2]/x", "[H2]..x", "[H2]%2f", "bigassv2,104", "a?b", "a&type=halor"])
def test_invalid_names(harness, name):
    assert run(harness, "name", name) == "invalid"


@pytest.mark.parametrize("name", ["CON", "con", "Prn", "aux", "NUL", "nul.map", "com1", "COM9", "lpt1", "LpT9",
                                  "com0", "LPT0", "con.x.y", "aux.v2"])
def test_device_names(harness, name):
    assert run(harness, "name", name) == "invalid"


@pytest.mark.parametrize("name", ["cons", "con_v2", "com00", "com10", "lpt", "nul-1", "xcon", "acon.v2", "prism"])
def test_names_like_device_names(harness, name):
    assert run(harness, "name", name) == "valid"


def test_empty_name(harness):
    assert run(harness, "name", "") == "invalid"


@pytest.mark.parametrize("text,word", [("ask", "ask"), ("always", "always"), ("NEVER", "never"),
                                       ("Always", "always"), ("", "ask"), ("yes", "ask"), ("no", "ask")])
def test_setting_words(harness, text, word):
    assert run(harness, "setting", text) == word


def test_selftest(harness):
    assert run(harness, "selftest") == "ok"


def test_setting_is_documented_and_defaults_to_ask():
    config = (SOURCE / "port_config.c").read_text(encoding="utf-8")
    assert '{ "network.map_downloads", _config_string, "\\"ask\\""' in config
    assert '{ "network.map_downloads", { "ask", "always", "never", NULL }' in config
    readme = (ROOT / "port" / "linux" / "README.md").read_text(encoding="utf-8")
    assert "| `network.map_downloads` |" in readme


# ---------- archives


@pytest.mark.parametrize("method", [zipfile.ZIP_DEFLATED, zipfile.ZIP_STORED])
def test_extracts_the_map(harness, tmp_path, method):
    data = make_map()
    path = write(tmp_path, make_zip([("readme.txt", b"hello"), ("testmap.map", data)], method))
    out = tmp_path / "out.map"
    assert run(harness, "extract", path, "testmap", out) == f"ok {len(data)} {zlib.crc32(data):08x}"
    assert out.read_bytes() == data


def test_entry_name_in_any_case(harness, tmp_path):
    data = make_map()
    path = write(tmp_path, make_zip([("TestMap.MAP", data)]))
    assert run(harness, "extract", path, "testmap").startswith("ok ")


def test_no_such_map(harness, tmp_path):
    path = write(tmp_path, make_zip([("other.map", make_map("other"))]))
    assert "has no testmap.map" in run(harness, "extract", path, "testmap")


def test_map_in_a_folder_is_not_taken(harness, tmp_path):
    path = write(tmp_path, make_zip([("maps/testmap.map", make_map())]))
    assert "has no testmap.map" in run(harness, "extract", path, "testmap")


@pytest.mark.parametrize("evil", ["../testmap.map", "../../etc/passwd", "/testmap.map", "\\testmap.map",
                                  "C:/testmap.map", "maps/../../testmap.map", "maps\\..\\..\\x.map", ".."])
def test_paths_outside_the_folder_refuse_the_archive(harness, tmp_path, evil):
    path = write(tmp_path, make_zip([("testmap.map", make_map()), (evil, b"evil")]))
    output = run(harness, "extract", path, "testmap")
    assert output.startswith("refused: the archive names a path outside its folder"), output
    assert output.endswith("(0 bytes written)")


def test_twice_the_map(harness, tmp_path):
    path = write(tmp_path, make_zip([("testmap.map", make_map()), ("TESTMAP.map", make_map())]))
    assert "more than once" in run(harness, "extract", path, "testmap")


def test_stated_size_over_the_limit(harness, tmp_path):
    archive = make_zip([("testmap.map", make_map())])
    struct.pack_into("<I", archive, central(archive, "testmap.map") + 24, LIMIT + 1)
    output = run(harness, "extract", write(tmp_path, archive), "testmap")
    assert "MB unpacked (at most 1024 MB)" in output and output.endswith("(0 bytes written)")


def test_unpacking_past_the_stated_size_stops(harness, tmp_path):
    # (a bomb: highly compressible data that says it is small)
    data = make_map(size=4 * 1024 * 1024)
    data = data[:0x800] + bytes(len(data) - 0x800)
    archive = make_zip([("testmap.map", data)])
    struct.pack_into("<I", archive, central(archive, "testmap.map") + 24, 0x10000)
    output = run(harness, "extract", write(tmp_path, archive), "testmap")
    assert "unpacks to more than its stated 65536 bytes" in output
    written = int(output.rsplit("(", 1)[1].split()[0])
    assert written <= 0x10000


def test_unpacking_short_of_the_stated_size(harness, tmp_path):
    archive = make_zip([("testmap.map", make_map())])
    struct.pack_into("<I", archive, central(archive, "testmap.map") + 24, 0x3000 + 100)
    assert "not its stated" in run(harness, "extract", write(tmp_path, archive), "testmap")


def test_crc_mismatch(harness, tmp_path):
    archive = make_zip([("testmap.map", make_map())])
    offset = central(archive, "testmap.map") + 16
    struct.pack_into("<I", archive, offset, struct.unpack_from("<I", archive, offset)[0] ^ 1)
    assert "CRC-32" in run(harness, "extract", write(tmp_path, archive), "testmap")


def test_damaged_deflate(harness, tmp_path):
    data = make_map()
    archive = make_zip([("testmap.map", data)])
    local = archive.find(b"PK\x03\x04")
    start = local + 30 + struct.unpack_from("<H", archive, local + 26)[0] + struct.unpack_from("<H", archive, local + 28)[0]
    for index in range(start + 10, start + 60):
        archive[index] ^= 0x5A
    assert run(harness, "extract", write(tmp_path, archive), "testmap").startswith("refused:")


def test_cut_short(harness, tmp_path):
    archive = make_zip([("testmap.map", make_map())])
    assert "not a zip archive" in run(harness, "extract", write(tmp_path, archive[:len(archive) // 2]), "testmap")


def test_data_outside_the_archive(harness, tmp_path):
    archive = make_zip([("testmap.map", make_map())])
    struct.pack_into("<I", archive, central(archive, "testmap.map") + 20, 0x7FFFFFF0)
    assert "lies outside it" in run(harness, "extract", write(tmp_path, archive), "testmap")


def test_local_header_outside_the_archive(harness, tmp_path):
    archive = make_zip([("testmap.map", make_map())])
    struct.pack_into("<I", archive, central(archive, "testmap.map") + 42, 0x7FFFFFF0)
    assert "entry is damaged" in run(harness, "extract", write(tmp_path, archive), "testmap")


def test_encrypted(harness, tmp_path):
    archive = make_zip([("testmap.map", make_map())])
    offset = central(archive, "testmap.map") + 8
    struct.pack_into("<H", archive, offset, struct.unpack_from("<H", archive, offset)[0] | 1)
    assert "encrypted" in run(harness, "extract", write(tmp_path, archive), "testmap")


def test_other_compression(harness, tmp_path):
    archive = make_zip([("testmap.map", make_map())])
    struct.pack_into("<H", archive, central(archive, "testmap.map") + 10, 12)
    assert "method 12" in run(harness, "extract", write(tmp_path, archive), "testmap")


def test_zip64_marker(harness, tmp_path):
    archive = make_zip([("testmap.map", make_map())])
    end = archive.rfind(b"PK\x05\x06")
    struct.pack_into("<HH", archive, end + 8, 0xFFFF, 0xFFFF)
    assert "ZIP64" in run(harness, "extract", write(tmp_path, archive), "testmap")


def test_too_many_entries(harness, tmp_path):
    archive = make_zip([(f"file{index}.txt", b"x") for index in range(300)] + [("testmap.map", make_map())],
                       zipfile.ZIP_STORED)
    assert "entries (at most 256)" in run(harness, "extract", write(tmp_path, archive), "testmap")


def test_cancel_stops(harness, tmp_path):
    data = make_map(size=2 * 1024 * 1024)
    path = write(tmp_path, make_zip([("testmap.map", data)]))
    output = run(harness, "extract", path, "testmap", "-", 1)
    assert output.startswith("refused: cancelled")


def test_random_damage_never_crashes(harness, tmp_path):
    import random

    generator = random.Random(205)
    pristine = make_zip([("readme.txt", b"hello" * 50), ("testmap.map", make_map())])
    for round_index in range(200):
        archive = bytearray(pristine)
        for _ in range(generator.randint(1, 12)):
            archive[generator.randrange(len(archive))] = generator.randrange(256)
        output = run(harness, "extract", write(tmp_path, archive, f"r{round_index}.zip"), "testmap")
        assert output.startswith("ok ") or output.startswith("refused:"), output


# ---------- headers


def header(harness, tmp_path, data, name="testmap", version="0"):
    return run(harness, "header", write(tmp_path, data, "test.map"), name, version)


def test_header_valid(harness, tmp_path):
    assert header(harness, tmp_path, make_map()) == "ok"
    assert header(harness, tmp_path, make_map(), "TESTMAP") == "ok"
    assert header(harness, tmp_path, make_map(), version="1234abcd") == "ok"
    # (Invader's maps may give their length as 0)
    assert header(harness, tmp_path, make_map(file_length=0)) == "ok"


@pytest.mark.parametrize("kwargs,why", [
    ({"head": b"xxxx"}, "not a cache file"),
    ({"foot": b"xxxx"}, "not a cache file"),
    ({"version": 7}, "version 7"),
    ({"version": 5}, "version 5"),
    ({"kind": 0}, "not a multiplayer map"),
    ({"name": "othermap"}, "named othermap inside"),
    ({"raw_name": b"x" * 32}, "does not end"),
    ({"file_length": 0x5000}, "header says"),
    ({"file_length": 0x100}, "header says"),
    ({"tag_offset": 0x100}, "tag data"),
    ({"tag_offset": 0x2F00, "tag_size": 0x200}, "tag data"),
    ({"tag_offset": 0x900, "tag_size": 0xFFFFFFFF}, "tag data"),
])
def test_header_refused(harness, tmp_path, kwargs, why):
    output = header(harness, tmp_path, make_map(**kwargs))
    assert output.startswith("refused:") and why in output, output


def test_header_other_version_than_the_hosts(harness, tmp_path):
    output = header(harness, tmp_path, make_map(), version="deadbeef")
    assert "another version of the map" in output


def test_header_too_small(harness, tmp_path):
    assert header(harness, tmp_path, make_map()[:0x400]).startswith("refused:")


# ---------- hashed names


def reference_hash(data):
    """the whole-file hash other builds name shared maps by, written out
    plainly: BLAKE2b-256 of "OpenCE map 1", the size (4 bytes, little-endian)
    and each 0x40000-byte piece's BLAKE2b-256"""
    whole = hashlib.blake2b(digest_size=32)
    whole.update(b"OpenCE map 1" + struct.pack("<I", len(data)))
    for offset in range(0, len(data), 0x40000):
        whole.update(hashlib.blake2b(data[offset:offset + 0x40000], digest_size=32).digest())
    return whole.hexdigest()


@pytest.mark.parametrize("name,base,digits", [
    ("Sneak_af352483", "Sneak", "af352483"),
    ("sneak_AF352483", "sneak", "af352483"),
    ("a_00000000", "a", "00000000"),
    ("bigass_v2_ffffffff", "bigass_v2", "ffffffff"),
    ("x_12345678_9abcdef0", "x_12345678", "9abcdef0"),
])
def test_hashed_names(harness, name, base, digits):
    assert run(harness, "hashed", name) == f"hashed {base} {digits}"


@pytest.mark.parametrize("name", [
    "sneak", "Sneakaf352483", "_af352483", "af352483", "Sneak_af35248", "Sneak_af3524830", "Sneak_af35248g",
    "Sneak-af352483", "Sneak_ af35248", "Sneak_0xaf3524", "", "Sneak_",
])
def test_plain_names(harness, name):
    assert run(harness, "hashed", name) == "plain"


@pytest.mark.parametrize("name,display", [("Sneak_af352483", "sneak"), ("Bigass_v2_DEADBEEF", "bigass_v2"),
                                          ("Sneak", "Sneak"), ("coldsnap", "coldsnap")])
def test_display_names(harness, name, display):
    assert run(harness, "display", name) == display


@pytest.mark.parametrize("size", [0, 1, 0x800, 0x3FFFF, 0x40000, 0x40001, 3 * 0x40000 + 5])
def test_whole_file_hash(harness, tmp_path, size):
    data = bytes((index * 31 + (index >> 9)) & 0xFF for index in range(size))
    path = write(tmp_path, data, "hashed.map")
    expected = reference_hash(data)
    assert run(harness, "hash", path) == f"{expected} {expected[:8]}"


# ---------- map versions (network version 29)


def test_version_is_the_hash_or_the_checksum(harness, tmp_path):
    """a host of network version 29 sends the hash's first 32 bits, read
    big-endian; older hosts the header checksum; 0 is any"""
    data = make_map(checksum=0x1234ABCD, size=0x50000)
    path = write(tmp_path, data, "versioned.map")
    hash_version = reference_hash(data)[:8]
    assert run(harness, "version", path, hash_version) == f"{hash_version} 1234abcd host's"
    assert run(harness, "version", path, "1234abcd") == f"{hash_version} 1234abcd host's"
    assert run(harness, "version", path, "0") == f"{hash_version} 1234abcd host's"
    assert run(harness, "version", path, "deadbeef") == f"{hash_version} 1234abcd other"
    # (the bytes of the hash's version in the order they are written, not a
    # little-endian read of them)
    swapped = bytes.fromhex(hash_version)[::-1].hex()
    if swapped != hash_version:
        assert run(harness, "version", path, swapped).endswith(" other")


@pytest.mark.parametrize("hash_hex,version", [
    ("af352483" + "00" * 28, "af352483"),
    ("0000000100" + "ff" * 27, "00000001"),
    # (a hash beginning with 32 zero bits is version 1: 0 means any)
    ("00000000" + "ab" * 28, "00000001"),
    ("ffffffff" + "00" * 28, "ffffffff"),
])
def test_hash_version(harness, hash_hex, version):
    assert run(harness, "hashversion", hash_hex) == version


def test_whole_file_hash_sees_every_byte(harness, tmp_path):
    data = bytearray(make_map(size=0x90000))
    first = run(harness, "hash", write(tmp_path, data, "a.map"))
    data[0x8FFFF] ^= 1
    assert run(harness, "hash", write(tmp_path, data, "b.map")) != first


# ---------- Halo PC's own maps: never downloaded

STOCK_MAPS = ["beavercreek", "bloodgulch", "boardingaction", "carousel", "chillout", "damnation", "dangercanyon",
              "deathisland", "gephyrophobia", "hangemhigh", "icefields", "infinity", "longest", "prisoner", "putput",
              "ratrace", "sidewinder", "timberland", "wizard",
              "a10", "a30", "a50", "b30", "b40", "c10", "c20", "c40", "d20", "d40"]
STOCK_FILES = ["ui", "bitmaps", "sounds", "loc"]


@pytest.mark.parametrize("name", STOCK_MAPS + [name.upper() for name in STOCK_MAPS[:3]] + ["BloodGulch"])
def test_stock_maps(harness, name):
    kind, message = run(harness, "stock", name).split("\n")
    assert kind == "1"
    base = name.lower()
    assert message == (f"{base}.map comes with Halo PC. Copy it "
                       "from Halo PC (maps_pc) or Custom Edition (maps_ce), then join again.")


@pytest.mark.parametrize("name", STOCK_FILES + ["UI", "Bitmaps"])
def test_stock_files(harness, name):
    kind, message = run(harness, "stock", name).split("\n")
    assert kind == "2"
    assert message.startswith(f"{name.lower()}.map comes with Halo PC.")


@pytest.mark.parametrize("name,base", [("bloodgulch_1234abcd", "bloodgulch"), ("BloodGulch_DEADBEEF", "bloodgulch"),
                                       ("ui_00000000", "ui"), ("putput_af2f0b84", "putput")])
def test_stock_hashed_names(harness, name, base):
    output = run(harness, "stock", name).split("\n")
    assert output[0] in ("1", "2")
    assert output[1].startswith(f"{base}.map comes with Halo PC.")


@pytest.mark.parametrize("name", ["sneak", "coldsnap", "Sneak_af352483", "bloodgulch2", "bloodgulch_v2", "hugeass",
                                  "bigass_v2.1", "putputs", "a100", "uix", "bloodgulch_1234abc", ""])
def test_community_maps_are_not_stock(harness, name):
    assert run(harness, "stock", name) == "0"


def test_torrent_completion_has_one_owner(tmp_path):
    from harness import function
    from test_hud_button_style import run_c

    torrents = (SOURCE / "map_torrents.c").read_text()
    download = (SOURCE / "map_download.c").read_text()
    menus = (SOURCE.parent / "game/menu_functions.c").read_text()
    run_c(tmp_path, r"""
#include <stdio.h>
#include <string.h>
#include <assert.h>
#define platform_log(...)
#define FALSE 0
#define BROWSER_ROWS 8
#define NONE (-1)
#define MIN(a,b) ((a)<(b)?(a):(b))
#define MAX(a,b) ((a)>(b)?(a):(b))
#define BUTTON_A 1
#define _multiplayer_mode_server_browser 1
#define csmemcmp memcmp
#define HALO_GAME_BROWSER 1
struct widget_instance { int row; };
static struct { unsigned char identifier[6]; } host;
typedef int boolean;
#define TRUE 1
#define csmemcpy memcpy
#define ui_play_audio_feedback_sound(...) ((void)0)
static unsigned long clock_ms=12;
#define system_milliseconds() clock_ms
#define LOBBY_BROWSER_MESSAGE_TIME 6000
static int map_torrents_fetching(char *s,int n){return 0;}
struct p2p_listing { unsigned char identifier[6]; char name[32]; int dedicated; };
static int accept_listing;
static int p2p_join_listing(const struct p2p_listing *game){return accept_listing;}
static struct { unsigned char identifier[6]; char name[32];
    int joining, ready, refusal_watched, failed_time, joining_dedicated, join_time, controller;
    int first, count, last_row, chosen; struct { unsigned char identifier[6]; } games[12]; } lobby_browser;
static struct { int mode, game_count, game_chosen; struct game { char xnaddr[8]; } *games[12]; } multiplayer;
static struct { unsigned int request; int pending, controller, mode; unsigned char identifier[6]; const char *notice; unsigned long notice_time; } map_fetch;
static struct { int torrents, cancel, lock; unsigned int torrent_request; } map_download;
static struct { int ready, active; char level_name[64]; } fetch;
static unsigned int fetch_request;
static int posted;
#define pthread_mutex_lock(x)
#define pthread_mutex_unlock(x)
static void fetch_stop(void) { fetch.active = 0; }
static int lobby_browser_focus_row(struct widget_instance *list, short row) { if(row>=8)return 0;list->row=row;return 1; }
static void ui_widget_port_post_button(int c, int b) { ++posted; }
""" + ''.join(function(torrents, name) for name in
              ('map_torrents_claim', 'map_torrents_current', 'map_torrents_cancel', 'map_torrents_take_ready'))
        + function(download, 'map_download_cancel') + function(menus, 'lobby_browser_join') + function(menus, 'map_fetch_status') + function(menus, 'map_fetch_update') + r"""
int main(void) {
    struct widget_instance list = {-1};
    map_fetch.mode = multiplayer.mode = _multiplayer_mode_server_browser;
    lobby_browser.count = 1;
    map_fetch.pending = 1;
    map_fetch.request = map_torrents_claim();
    map_download.torrents = 1;
    map_download.torrent_request = map_torrents_claim();
    fetch.ready = 1;
    map_fetch_update(&list);
    assert(!posted && !map_fetch.pending && fetch.ready);
    map_fetch.request = map_torrents_claim();
    map_fetch.pending = 1;
    map_download_cancel();
    assert(fetch.ready && map_torrents_current(map_fetch.request));
    map_fetch_update(&list);
    map_fetch_update(&list);
    assert(posted == 1 && !fetch.ready && list.row == 0);
    map_fetch.pending = 1;
    map_fetch.request = map_torrents_claim();
    map_torrents_cancel();
    fetch.ready = 1;
    map_fetch_update(&list);
    assert(posted == 1 && fetch.ready && !map_fetch.pending);
    map_download.torrent_request = map_torrents_claim();
    map_download_cancel();
    assert(!fetch.ready);
    /* The selected host moved to the final row on a partial last page. */
    lobby_browser.count=11;
    map_fetch.identifier[0]=7;
    lobby_browser.games[10].identifier[0]=7;
    map_fetch.request=map_torrents_claim();
    map_fetch.pending=fetch.ready=1;
    map_fetch_update(&list);
    assert(posted==2 && list.row==7 && lobby_browser.last_row==7);
    assert(lobby_browser.first==3 && lobby_browser.chosen==10);
    /* A missing LAN widget must never activate the previously focused row. */
    struct game elsewhere={{0}}, target={{0,0,7}};
    multiplayer.mode=0;
    multiplayer.game_count=9;
    for(int i=0;i<8;i++)multiplayer.games[i]=&elsewhere;
    multiplayer.games[8]=&target;
    multiplayer.games[2]=&target;
    map_fetch.request=map_torrents_claim();
    map_fetch.pending=fetch.ready=1;
    map_fetch_update(&list);
    assert(!map_fetch.pending && fetch.ready && posted==2);
    map_fetch.mode=multiplayer.mode;
    map_fetch.request=map_torrents_claim();
    map_fetch.pending=fetch.ready=1;
    map_fetch_update(&list);
    assert(!map_fetch.pending && !fetch.ready && posted==2 && list.row==7);
    multiplayer.games[2]=&elsewhere;
    map_fetch.request=map_torrents_claim();
    map_fetch.pending=fetch.ready=1;
    map_fetch_update(&list);
    assert(posted==2 && !map_fetch.pending && !multiplayer.game_chosen);
    multiplayer.games[3]=&target;
    multiplayer.game_count=4;
    map_fetch.request=map_torrents_claim();
    map_fetch.pending=fetch.ready=1;
    map_fetch_update(&list);
    assert(posted==3 && list.row==3 && multiplayer.game_chosen==3);
    map_fetch.mode=multiplayer.mode=_multiplayer_mode_server_browser;
    lobby_browser.games[1].identifier[0]=7;
    map_fetch.request=map_torrents_claim();
    map_fetch.pending=fetch.ready=1;
    map_fetch_update(&list);
    assert(!map_fetch.pending && !fetch.ready && posted==3 && list.row==3);
    char status[256];
    assert(map_fetch_status(status,sizeof(status)) && strstr(status,"Multiple hosts"));
    lobby_browser.count=0;
    map_fetch.request=map_torrents_claim();
    map_fetch.pending=fetch.ready=1;
    map_fetch_update(&list);
    assert(posted==3 && map_fetch_status(status,sizeof(status)) && strstr(status,"no longer listed"));
    clock_ms+=LOBBY_BROWSER_MESSAGE_TIME;
    assert(!map_fetch_status(status,sizeof(status)));
    /* A fresh listing can connect while the old transfer finishes. */
    struct p2p_listing next={{9},"second",0};
    multiplayer.mode=_multiplayer_mode_server_browser;
    map_fetch.request=map_torrents_claim();
    map_fetch.pending=fetch.ready=1;
    assert(!lobby_browser_join(&next,2) && map_fetch.pending);
    accept_listing=1;
    assert(lobby_browser_join(&next,2) && lobby_browser.joining);
    map_fetch_update(&list);
    assert(!map_fetch.pending && fetch.ready && posted==3);
    assert(map_fetch.controller==2 && lobby_browser.identifier[0]==9);
    return 0;
}
""")
    online = function(menus, 'lobby_browser_update')
    assert online.index('lobby_browser_sort();') < online.index('lobby_browser_rows_place(list)') < online.index('map_fetch_update(list);') < online.index('chosen = lobby_browser.chosen;')
    lan = function(menus, 'browser_update')
    assert lan.index('multiplayer.game_chosen = focused;') < lan.index('map_fetch_update(list);')


def test_ce_revision_base_fallback(tmp_path):
    from harness import function
    from test_hud_button_style import run_c

    source = (SOURCE.parent / 'game/map_families.c').read_text(encoding='utf-8')
    archive = (SOURCE / 'map_archive.c').read_text(encoding='utf-8')
    run_c(tmp_path, '#include "' + (SOURCE / 'map_archive.h').as_posix() + r'''"
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef int HANDLE;
typedef struct { char cFileName[128]; } WIN32_FIND_DATAA;
#define INVALID_HANDLE_VALUE (-1)
#define FindFirstFileA(pattern,data) INVALID_HANDLE_VALUE
#define FindNextFileA(find,data) 0
#define CloseHandle(find) ((void)0)
#define _stricmp strcmp
enum { FALSE=0, TRUE=1 };
typedef int boolean;
enum { MAP_FAMILY_FILE_LENGTH=64, HASHED_NAME_DIGITS=8, CUSTOM_EDITION_CACHE_VERSION=609,
       _map_family_custom_edition=1 };
struct map_family_place { const char *suffix; };
static struct map_family_place fixture_places[] = {{"_one"},{"_two"}};
static unsigned int second = 0xabcdef12u;
static int aliases;
#define family_places(f,c) (*(c)=2,fixture_places)
#define place_folder(p,f,s) (f[0]=0,1)
#define map_families_enabled() 1
#define file_name_valid(f) 1
#define map_family_find(f,n,p,s) 0
#define find_version(f,n,v,p,s) 0
static int refuse_alias;
#define map_family_alias(n,p,l) (++aliases,!refuse_alias)
#define place_cache_file(p,s,v) (!strcmp(p,"trial_one.map") || !strcmp(p,"trial_two.map"))
#define map_family_version_matches(p,v) ((v)==123)
static int map_file_hash_prefix(const char *path, unsigned int *out) {
    *out = !strcmp(path,"trial_one.map") ? 0x11111111u : second;
    return 1;
}
''' + function(archive, 'lower') + function(archive, 'map_archive_hashed_name')
        + ''.join(function(source, name) for name in ('hashed_name_base_length',
            'revision_candidate_matches', 'version_find', 'resolve_map_revision')) + r'''
int main(void) {
    char path[256];
    assert(resolve_map_revision(0,1,"trial_AbCdEf12",123,path,sizeof(path)));
    assert(!strcmp(path,"trial_two.map") && !aliases);
    assert(resolve_map_revision(1,1,"trial_abcdef12",123,path,sizeof(path)));
    assert(!strcmp(path,"trial_two.map") && aliases==1);
    second = 0;
    assert(!resolve_map_revision(1,1,"trial_abcdef12",123,path,sizeof(path)));
    assert(!path[0] && aliases==1);
    assert(resolve_map_revision(0,1,"trial_00000000",123,path,sizeof(path)));
    assert(!strcmp(path,"trial_two.map"));
    assert(resolve_map_revision(0,1,"trial",123,path,sizeof(path)));
    assert(!strcmp(path,"trial_one.map"));
    refuse_alias=1;
    assert(!resolve_map_revision(1,1,"trial",123,path,sizeof(path)) && !path[0]);
    assert(resolve_map_revision(0,1,"trial",123,path,sizeof(path)) && aliases==2);
    return 0;
}
''')


def test_ce_join_refusal_is_terminal(tmp_path):
    from harness import function
    from test_hud_button_style import run_c

    cache = function((ROOT / "source/cache/cache_files.c").read_text(encoding="utf-8"), "cache_files_map_present")
    start = cache.index("map_family_set_game_version(map_name, version);")
    end = cache.index("\n\t}\n\telse\n#endif", start)
    run_c(tmp_path, r"""
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define HALO_GAME_BROWSER 1
#define TRUE 1
#define _map_family_custom_edition 1
#define map_family_set_game_version(m,v) ((void)0)
#define map_families_enabled() 1
#define map_families_playable(w,n) (mode!=1)
#define map_family_badge(f) "CE"
#define map_family_kind(f) "CE"
#define map_family_folder(f) "maps_ce"
#define custom_edition_map_present(m,v,s,n) (mode!=5)
#define map_family_find_version(f,b,v,p,n) (mode!=4)
#define map_family_find(f,b,p,n) 0
#define cache_files_ce_map_refused(m,w,n) (mode==2)
#define platform_log(...) ((void)0)
#define map_share_download_begin(m,v,s) (++attempts,0)
#define map_archive_stock_name(f) 0
#define map_download_possible(f) 1
#define map_download_automatic() 1
#define map_family_stock_need(...) ((void)0)
static int mode, attempts, offers;
struct network_game_server *global_network_game_server_get(void) { return NULL; }
int map_repo_file_refused(const char *p,const char *m,char *s,int n) {
    if (mode!=3) return 0;
    snprintf(s,n,"blocked"); return 1;
}
void browser_screen_map_missing(const char *f,unsigned long v) { ++offers; }
int map_torrents_fetch_revision(const char *f,unsigned long v) { assert(0); return 0; }
static int join(void) {
    char path[256],message[512]="",why[384]="invalid",file[]="trial",map_name[]="trial@ce";
    int family=1;
    unsigned long version=42;
""" + cache[start:end] + r"""
report:
    if (mode==3) assert(!strcmp(message,"blocked"));
    if (mode==4) assert(strstr(message,"unavailable"));
    return 0;
}
int main(void) {
    assert(join());
    for(mode=1;mode<=4;mode++) assert(!join() && !attempts && !offers);
    assert(!join() && attempts==1 && offers==1);
    return 0;
}
""")


def test_join_download_consent(tmp_path):
    from harness import function
    from test_hud_button_style import run_c

    archive = (SOURCE / "map_archive.c").read_text(encoding="utf-8")
    download = (SOURCE / "map_download.c").read_text(encoding="utf-8")
    menus = (SOURCE.parent / "game/menu_functions.c").read_text(encoding="utf-8")
    share_maps = (SOURCE.parent / "game/map_share_maps.c").read_text(encoding="utf-8")
    sharing = (SOURCE.parent / "game/map_share.c").read_text(encoding="utf-8")
    run_c(tmp_path, '#include "' + (SOURCE / "map_archive.h").as_posix() + r'''"
#include <string.h>
#include <assert.h>
static const char *policy;
static int requested, installed;
static const char *config_string(const char *name) {
    assert(!strcmp(name, "network.map_downloads"));
    return policy;
}
typedef int boolean;
enum { FALSE, TRUE, _map_family_custom_edition };
struct advertised_game { char *map_name; unsigned long map_version; char xnaddr[8]; };
static struct { char identifier[6]; int pending, mode; unsigned int request; const char *notice; } map_fetch;
static struct {int mode;} multiplayer={3};
static unsigned int map_torrents_claim(void) { return 7; }
static struct { int joining, ready; } lobby_browser;
#define map_family_from_wire_name(n,m,l) _map_family_custom_edition
static const char *advertised = "trial";
#define map_family_parse(m,f,l) strcpy(f, advertised)
static int map_torrents_named_revision(const char *base,unsigned int version,unsigned int prefix) {
    assert(!strcmp(base,"trial") && version == 123);
    return prefix == 0xabcdef12u;
}
#define FILE_NAME_SIZE 64
#define PATH_SIZE 256
#define MAP_SHARE_PATH_SIZE PATH_SIZE
typedef unsigned char byte;
enum { _map_share_file_map, _map_share_file_bitmaps, MAXIMUM_FILES = 4 };
#define FLAG(kind) (1u << (kind))
#define custom_edition_resource_map_file_path(kind, path) 1
#define level_file(name,file) (strcpy(file,"trial"),1)
static int map_family_probe_version(short family,const char *name,unsigned long version,char *path,long size) {
    assert(family == _map_family_custom_edition && !strcmp(name,advertised) && version == 123);
    return installed;
}
#define csmemcpy memcpy
#define platform_log(...)
static int map_torrents_fetch(const char *file, unsigned long version, const char *files) {
    assert(!strcmp(file,"trial") && version == (strlen(advertised)>5 ? 0xabcdef12u : 123) && !files);
    ++requested;
    return 1;
}
''' + ''.join(function(archive, name) for name in ('lower', 'same_name', 'map_archive_setting'))
        + function(download, 'map_download_setting') + function(download, 'map_download_automatic')
        + function(share_maps, 'custom_edition_map_version_file_path') + function(sharing, 'files_wanted')
        + function(archive, 'map_archive_hashed_name')
        + '\n#define NAME_SIZE 128\n'
        + function((SOURCE / 'map_torrents.c').read_text(encoding='utf-8'), 'map_torrents_fetch_revision')
        + function(menus, 'ui_widget_port_join_map_fetch') + r'''
int main(void) {
    struct advertised_game host = {"trial@ce",123,"ab12345"};
    const char *other[] = {NULL, "", "ask", "ASK", "NeVeR", "never", "automatic", "alwaysx"};
    size_t i;
    lobby_browser.joining = lobby_browser.ready = 1;
    for (i=0; i<sizeof(other)/sizeof(*other); ++i) {
        policy = other[i];
        assert(!ui_widget_port_join_map_fetch(&host));
        assert(!requested && !map_fetch.pending && lobby_browser.joining && lobby_browser.ready);
    }
    policy = "AlWaYs";
    assert(files_wanted(host.map_name,host.map_version) == FLAG(_map_share_file_map));
    installed = 1;
    assert(!files_wanted(host.map_name,host.map_version));
    assert(!ui_widget_port_join_map_fetch(&host) && !requested);
    installed = 0;
    assert(ui_widget_port_join_map_fetch(&host));
    assert(requested == 1 && map_fetch.pending && map_fetch.mode == 3 && map_fetch.request == 7 && !lobby_browser.joining && !lobby_browser.ready);
    assert(!memcmp(map_fetch.identifier,"12345",6));
    installed = 1;
    assert(!ui_widget_port_join_map_fetch(&host));
    assert(!map_fetch.pending && requested == 1);
    installed = 0;
    assert(ui_widget_port_join_map_fetch(&host));
    policy = "ask";
    assert(!ui_widget_port_join_map_fetch(&host));
    assert(!map_fetch.pending && requested == 2);
    advertised = "trial_AbCdEf12";
    assert(!ui_widget_port_join_map_fetch(&host) && requested == 2);
    policy = "always";
    assert(ui_widget_port_join_map_fetch(&host) && requested == 3);
    advertised = "trial_abcdef13";
    assert(!ui_widget_port_join_map_fetch(&host) && !map_fetch.pending && requested == 3);
    return 0;
}
''')
    peers = (SOURCE.parent / "game/map_share.c").read_text(encoding="utf-8")
    cache = (ROOT / "source/cache/cache_files.c").read_text(encoding="utf-8")
    assert "!map_download_automatic()" in function(peers, "map_share_download_begin")
    for source, name in ((peers, "download_offered"), (cache, "cache_files_map_present")):
        body = ' '.join(function(source, name).split())
        assert "map_download_automatic() && map_torrents_fetch_revision(" in body
        assert body.index("browser_screen_map_missing(") < body.index("map_torrents_fetch_revision(", body.index("if (map_download_automatic()"))


def test_torrent_sibling_requires_whole_hash(tmp_path):
    from harness import function
    from test_hud_button_style import run_c

    source = (SOURCE / "map_torrents.c").read_text()
    run_c(tmp_path, r"""
#include <string.h>
#include <stdio.h>
#include <assert.h>
#define MAP_ARCHIVE_HASH_SIZE 32
#define NAME_SIZE 128
#define MAP_FILE_EXTENSION ".map"
#define CUSTOM_MAPS_XBOX_PATH "d:\\maps_ce\\"
#define DOWNLOADS_FOLDER "downloads"
#define platform_log(...)
#define same_name(x,y) (!strcmp(x,y))
static struct { struct { char *name, *path; int archive, handle, done; } files[1]; } fetch;
static int removed, marked, mismatch, moved;
static int custom_maps_folder(char *folder, int n) { strcpy(folder,"local/"); return 1; }
static int file_present(const char *p) { return mismatch != 3 || !strstr(p,"_12345678"); }
unsigned char map_share_map_hash_fresh(const char *p, unsigned char *out) {
    memset(out, 0, 32);
    if (!strstr(p,"downloads")) {
        assert(strstr(p,"_12345678.map"));
        if (mismatch == 2) return 0;
        out[31] = mismatch;
    }
    return 1;
}
void map_share_hash_digits(const unsigned char *h, char *out) { strcpy(out,"12345678"); }
static void map_downloaded_remember(const char *s) {
    assert(!strcmp(s,marked ? "trial_12345678@ce" : "trial@ce")); ++marked;
}
#define unlink(p) (++removed)
#define torrent_remove(h) (++removed)
#define move_to_new_name(a,b) (++moved)
#define torrent_move(a,b) (++moved)
""" + function(source, "remember_installed_map") + function(source, "fetch_file_done") + r"""
int main(void) {
    int archive;
    for (archive=0; archive<=1; ++archive) for (mismatch=0; mismatch<=3; ++mismatch) {
        int ok = mismatch == 0 || mismatch == 3;
        fetch.files[0].name = "trial.map";
        fetch.files[0].archive = archive;
        removed = marked = moved = fetch.files[0].done = 0;
        assert(fetch_file_done(0) == ok);
        assert(fetch.files[0].done == ok && marked == 2*ok);
        assert(moved == (mismatch == 3));
        assert(removed == (mismatch == 0 || (!archive && mismatch == 3)));
    }
    return 0;
}
""")


def test_approved_ce_revision_is_the_one_fetched(tmp_path):
    from harness import function
    from test_hud_button_style import run_c

    source = (SOURCE / "map_torrents.c").read_text(encoding="utf-8")
    definitions = source[source.index("struct index_entry\n{"):source.index("static int same_name(")]
    peers = (SOURCE.parent / "game/map_share.c").read_text()
    names = (SOURCE.parent / "game/map_share_files.c").read_text()
    families = (SOURCE.parent / "game/map_families.c").read_text()
    run_c(tmp_path, r'''
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define NAME_SIZE 128
#define MAP_FILE_EXTENSION ".map"
static void index_load(void) {}
''' + definitions + function((SOURCE / 'map_archive.c').read_text(), 'map_archive_hash_prefix') + ''.join(function(source, name) for name in
        ('same_name', 'index_find', 'approval_file_name', 'map_torrents_named_revision', 'map_torrents_share_for', 'map_torrents_approved')) + r'''
#define byte unsigned char
#define boolean int
#define TRUE 1
#define FALSE 0
#define csstrlen strlen
#define csstrcmp strcmp
#define csmemcmp memcmp
#define MAP_SHARE_HASH_BYTES 32
#define MAP_SHARE_NAME_DIGITS 8
#ifndef _WIN32
#include <strings.h>
#define _strnicmp strncasecmp
#define _stricmp strcasecmp
#endif
''' + ''.join(function(names, name) for name in
        ('hex_digit', 'map_share_name_hashed', 'map_share_name_base_length', 'map_share_hash_version')) + function(peers, 'download_revision_matches') + function(families, 'map_downloaded_name_is') + r'''
#include <ctype.h>
#define HALO_GAME_BROWSER 1
#define MAP_ARCHIVE_HASHED_NAME_DIGITS 8
#define lower tolower
#define map_archive_stock_name(n) 0
#define map_archive_name_valid(n) 1
#define pthread_mutex_lock(p) ((void)0)
#define pthread_mutex_unlock(p) ((void)0)
#define platform_log(...) ((void)0)
#define map_torrents_unapproved_text(...) ((void)0)
#define map_torrents_claim() 1
enum { MAP_DOWNLOAD_RUNNING=1, MAP_DOWNLOAD_FAILED };
static unsigned int selected, fallback;
static struct {
    struct { int state; char name[128], message[128]; } progress;
    char torrent_name[128], installed[128];
    unsigned char expected_share[32];
    unsigned int version, torrent_request;
    int running, cancel, remembered, torrents, has_expected_share;
} map_download;
static int start_thread(void) { ++fallback; return 1; }
static int map_torrents_fetch(const char *file, unsigned long version, const char *files) {
    assert(!strcmp(file,"trial") && !files);
    selected = version;
    return 1;
}
''' + function((SOURCE / 'map_archive.c').read_text(), 'map_archive_hashed_name') + function(
        (SOURCE / 'map_download.c').read_text(), 'map_download_start') + r'''
int main(void) {
    struct index_entry rows[3] = {0};
    torrent_maps_index.entries = rows;
    torrent_maps_index.names = "trial.map\0bitmaps.map";
    torrent_maps_index.count = 3;
    rows[0].checksum = 18;
    rows[1].checksum = 34;
    rows[1].has_share = rows[1].has_blake2b = 1;
    rows[1].share[0] = 0xab; rows[1].share[3] = 0xcd;
    rows[1].blake2b_prefix = 0x8fedcbabU;
    rows[2].name = 10;
    assert(index_find("trial.map", 0) == rows);
    assert(map_download_start("trial_ab0000cd", 0));
    assert(map_download.torrents && selected == 0xab0000cdU && map_download.version == 0);
    assert(map_download.has_expected_share && !memcmp(map_download.expected_share, rows[1].share, 32));
    map_download.running = 0;
    assert(map_download_start("trial_ab0000cd", 18));
    assert(!map_download.torrents && fallback == 1 && map_download.version == 18);
    map_download.running = 0;
    assert(map_download_start("trial", 18));
    assert(map_download.torrents && selected == 18 && !map_download.has_expected_share);
    map_download.running = 0;
    assert(map_download_start("trial_ab0000cd", 99));
    assert(map_download.progress.state == MAP_DOWNLOAD_FAILED && fallback == 1 && selected == 18);
    assert(map_torrents_named_revision("trial", 0, 0xab0000cdU));
    assert(map_torrents_named_revision("trial", 34, 0xab0000cdU));
    assert(map_torrents_named_revision("trial", 0x8fedcbabU, 0xab0000cdU));
    assert(!map_torrents_named_revision("trial", 18, 0xab0000cdU));
    assert(!map_torrents_named_revision("trial", 0, 34));
    assert(!map_torrents_named_revision("trial", 0, 0));
    assert(index_find("trial.map", 34) == rows+1);
    assert(map_torrents_approved("custom_maps\\TrIaL", 0xab0000cdU));
    assert(index_find("trial.map", 0xab0000cdU) == rows+1);
    assert(map_torrents_approved("trial", 0x8fedcbabU));
    assert(index_find("TRIAL.map", 0x8fedcbabU) == rows+1);
    unsigned char pinned[32];
    const char *legacy = "Trial_ab0000cd.MAP";
    assert(map_downloaded_name_is(legacy, strlen(legacy), "custom_maps\\trial_ab0000cd@ce"));
    assert(!map_downloaded_name_is(legacy, strlen(legacy), "Trial@ce"));
    assert(!map_downloaded_name_is(legacy, strlen(legacy), "Trial_ab0000cd@pc"));
    rows[1].share[31] = 23;
    assert(!map_torrents_share_for("trial",18,pinned));
    assert(map_torrents_share_for("trial",34,pinned));
    assert(download_revision_matches("trial",34,pinned,"ab0000cd"));
    assert(download_revision_matches("trial",0x8fedcbabU,pinned,"ab0000cd"));
    assert(download_revision_matches("trial",0xab0000cdU,pinned,"ab0000cd"));
    assert(download_revision_matches("trial_ab0000cd",0,pinned,"ab0000cd"));
    assert(!download_revision_matches("other",34,pinned,"ab0000cd"));
    assert(!download_revision_matches("trial",0,pinned,"ab0000cd"));
    rows[1].share[31] = 99;
    assert(!download_revision_matches("trial",34,pinned,"ab0000cd"));
    assert(!download_revision_matches("trial",0x8fedcbabU,pinned,"ab0000cd"));
    assert(!download_revision_matches("trial",0xab0000cdU,pinned,"ab0000cd"));
    assert(pinned[31] == 23 && pinned[0] == 0xab);
    assert(!index_find("trial.map", 99) && !map_torrents_approved("trial", 99));
    assert(!index_find("other.map", 34));
    assert(index_find("bitmaps.map", 0) == rows+2);
    return 0;
}
''')
    fetch = function(source, "map_torrents_fetch")
    assert "index_find(wanted[count].name, checksum)" in fetch
    assert "index_find(wanted[count].name, 0)" not in fetch


def test_downloader_offers_stock_maps_in_this_fork():
    """this fork (FractumSeraph/OpenCE) downloads Halo PC's own maps too, which
    ChupathingyCE leaves to the player's install: map_download_possible does
    not refuse them, map_download_start says so and goes on to the map
    torrents, and the "install it yourself" panels and words are left for a
    map that is not downloaded"""
    download = (SOURCE / "map_download.c").read_text(encoding="utf-8")
    possible = download[download.index("int map_download_possible("):download.index("int map_download_start(")]
    assert "!map_archive_stock_name(name)" not in possible
    start = download[download.index("int map_download_start("):]
    assert start.index("downloaded in this fork") < start.index("map_torrents_fetch(") < start.index("start_thread()")
    cache = (ROOT / "source" / "cache" / "cache_files.c").read_text(encoding="utf-8")
    assert "map_archive_stock_name(file) &&\n\t\t\t!map_download_possible(file)" in cache.replace("\r\n", "\n")
    browser = (ROOT / "port" / "linux" / "game" / "browser_screen.c").read_text(encoding="utf-8")
    assert browser.count("map_archive_stock_name(file) && !map_download_possible(file)") == 2


def test_stock_message_in_the_missing_map_paths():
    cache = (ROOT / "source" / "cache" / "cache_files.c").read_text(encoding="utf-8")
    assert "Install this map yourself" in cache and "map_family_stock_need(file" in cache
    browser = (ROOT / "port" / "linux" / "game" / "browser_screen.c").read_text(encoding="utf-8")
    assert "MAP_ARCHIVE_STOCK_TITLE" in browser and "map_family_stock_need(" in browser


# ---------- the repository's listing (index.php?fulllist=y): the files'
# spellings, for the maps the locator doesn't know (#639)

LISTING = (
    '<table><tr><th>Name</th></tr>'
    '<tr><td><a href="/maps/BattleCraft.zip">BattleCraft</a></td><td>CE</td></tr>'
    '<tr><td><a href="/maps/battlecraft%5Bhac2-re-release%5D.zip">battlecraft[hac2-re-release]</a></td></tr>'
    '<tr><td><a href="/maps/battlecraft_hd.zip">battlecraft_hd</a></td></tr>'
    '<tr><td><a href="/maps/Outpost_Rio_Classic.zip">x</a></td></tr>'
    '<tr><td><a href="/maps/outpost_rio_classic.zip">x</a></td></tr>'
    '<tr><td><a href="/maps/BattleCraft.zip">again</a></td></tr>'
    '<tr><td><a href="/maps/../Frost_1.zip">x</a></td></tr>'
    '<tr><td><a href="/maps/con.zip">x</a></td></tr>'
    '<tr><td><a href="/maps/abcdefghijabcdefghijabcdefghijabc.zip">x</a></td></tr>'
    '<tr><td><a href="/maps/Frost_1.7z">x</a></td></tr>'
    '<tr><td><a href="/maps/Frost_1.zip">Frost_1</a></td></tr>'
    '<tr><td><a href="/maps/Snow'
)


@pytest.mark.parametrize("name,expected", [
    ("battlecraft", "1 BattleCraft"),
    ("BATTLECRAFT", "1 BattleCraft"),
    ("outpost_rio_classic", "2 Outpost_Rio_Classic outpost_rio_classic"),
    ("frost_1", "1 Frost_1"),
    ("battlecraft_h", "0"),
    ("con", "0"),
    ("abcdefghijabcdefghijabcdefghijabc", "0"),
    ("snow", "0"),
    ("../frost_1", "0"),
])
def test_listing_spellings(harness, tmp_path, name, expected):
    listing = write(tmp_path, LISTING.encode("ascii"), "listing.html")
    assert run(harness, "listing", listing, name) == expected


def test_listing_at_most_four(harness, tmp_path):
    rows = "".join(f'<a href="/maps/{spelling}.zip">' for spelling in
                   ("Maze", "MAZE", "maze", "mAze", "maZe", "Maze"))
    listing = write(tmp_path, rows.encode("ascii"), "listing.html")
    assert run(harness, "listing", listing, "maze") == "4 Maze MAZE maze mAze"


def test_listing_empty_and_cut(harness, tmp_path):
    assert run(harness, "listing", write(tmp_path, b"", "empty.html"), "maze") == "0"
    assert run(harness, "listing", write(tmp_path, b'href="/maps/', "cut.html"), "maze") == "0"
    assert run(harness, "listing", write(tmp_path, b'href="/maps/Maze.zip', "open.html"), "maze") == "0"


def test_downloader_reads_the_listing():
    download = (ROOT / "port" / "linux" / "src" / "map_download.c").read_text(encoding="utf-8")
    assert "/index.php?fulllist=y" in download and "map_archive_listing_files(" in download
    # (repository downloads land in the quarantine folder and get the quick checks)
    assert '"%s\\\\%s.map.download", MAP_HOST_QUARANTINE_FOLDER' in download
    assert "map_quick_check(quarantined_read" in download


def test_failure_labels():
    """a failed download shows a word or two (map_download_refusal_label),
    never the log's reason"""
    download = (ROOT / "port" / "linux" / "src" / "map_download.c").read_text(encoding="utf-8")
    for label in ('"Not found"', '"Blocked"', '"Doesn\'t match"', '"Damaged"', '"Failed"'):
        assert label in download
    screen = (ROOT / "port" / "linux" / "game" / "browser_screen.c").read_text(encoding="utf-8")
    assert "map_download_refusal_label(progress->refusal)" in screen
    assert "progress->message" not in screen
    # (after the failure screen: no "Copy it in" for a map that can't be played anyway)
    given_up = screen[screen.index("static void rejoin_given_up("):]
    given_up = given_up[:given_up.index("\n}\n")]
    assert "refusal == MAP_DOWNLOAD_REFUSAL_BLOCKED" in given_up
    assert '"Could not download %.31s.map. %s."' in given_up
    # (the reasons map_download.c sorts by: map_repo.c's and map_host_download.c's words)
    repo = (ROOT / "port" / "linux" / "src" / "map_repo.c").read_text(encoding="utf-8")
    assert '"it is blocked: %s"' in repo and "(its SHA-256 differs)" in repo and "gave %u bytes, not %u" in repo
    # (refusals come back as codes, not read out of the reasons' words)
    assert "strstr(why" not in download and "strstr(error" not in download
    assert "MAP_REPO_REFUSED_MISMATCH" in download and "&mismatched" in download


def test_community_mirror_selection(tmp_path):
    """Exercise native mirror selection without a network or a game cache."""
    from harness import function
    compiler = shutil.which("clang") or shutil.which("cc")
    if not compiler:
        pytest.skip("C compiler needed")
    source = (SOURCE / "map_download.c").read_text()
    code = r"""
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#define MAP_DOWNLOAD_TEST_REPOSITORIES 4
#define MAP_DOWNLOAD_URL_SIZE 64
#define MAP_DOWNLOAD_LISTED_FILES 2
#define MAP_ARCHIVE_LISTING_NAME_SIZE 64
#define MAP_INDEX_HASH_SIZE 32
#define MAP_INDEX_REASON_SIZE 64
#define MAP_REPO_TITLE "test"
#define platform_log(...) ((void)0)
#define note_refusal(...) ((void)0)
#define set_phase(...) ((void)0)
#define map_repo_enabled() 1
static struct { int cancel,has_expected_share; unsigned char expected_share[32]; } map_download;
static int requests,archive,partial;
static const char *sequence;
static char result;
static int repositories(char urls[][64],int maximum) {
    strcpy(urls[0],"one");strcpy(urls[1],"two");return 2;
}
static int receive(const char *url,const char *path,int *status,char *error,int size) {
    assert(!archive && !partial && sequence[requests]);
    if(requests>=2) assert(!strncmp(url,"two/maps/",9));
    result=sequence[requests++];
    if(result=='x'||result=='m') {
        *status=result=='x'?503:404;
        snprintf(error,size,"%d",*status);
        return 0;
    }
    archive=1;return 1;
}
static void DeleteFileA(const char *path) {
    if(!strcmp(path,"archive"))archive=0;else partial=0;
}
static int unpack_and_check(const char *name,int hashed,unsigned prefix,const char *zip,
                            const char *out,char *error,int size) {
    assert(archive);partial=1;
    if(result=='c')map_download.cancel=1;
    return 1;
}
static int file_hashes(const char *path,unsigned char *sha,unsigned char *hash) {
    memset(hash,0,32);hash[31]=result=='w';return result!='i';
}
static int map_repo_blocked(const unsigned char *sha,const unsigned char *hash,long long now,
                            char *reason,int size) {
    strcpy(reason,"denied");return result=='b';
}
static int listed_files(char urls[][64],int count,const char *asked,char files[][64],int max) {
    assert(count==1 && !strcmp(urls[0],"two"));
    strcpy(files[0],"SNEAK");return 1;
}
""" + "\n".join(function(source, name) for name in (
        "matches_approved_share", "community_candidate", "from_community")) + r"""
static void check(const char *steps,int success,int blocked_expected,const char *why) {
    int missing,blocked=0;
    char error[160]="";
    sequence=steps;requests=archive=partial=map_download.cancel=0;
    map_download.has_expected_share=1;
    assert(from_community("Sneak","sneak",0,0,"archive","partial",&missing,&blocked,error,160)==success);
    assert(requests==strlen(steps) && !archive && partial==success && !missing);
    assert(blocked==blocked_expected && (!why || strstr(error,why)));
}
int main(void) {
    check("xmg",1,0,NULL);
    check("xmmg",1,0,NULL);
    check("xmmm",0,0,"503");
    check("wg",1,0,NULL);
    check("wmwg",1,0,NULL);
    check("wmmm",0,0,"approved revision");
    check("b",0,1,"denied");
    check("i",0,0,"Could not verify");
    check("c",0,0,NULL);
    return 0;
}
"""
    path = tmp_path / "mirrors.c"
    exe = tmp_path / ("mirrors.exe" if os.name == "nt" else "mirrors")
    path.write_text(code)
    subprocess.run([compiler, "-std=c11", str(path), "-o", str(exe)], check=True)
    subprocess.run([str(exe)], check=True, timeout=10)


def test_consoles_download_as_before():
    """the consoles' builds (HALO_CONSOLE; the original Xbox's
    HALO_XBOX_CONSOLE; the Switch's HALO_SWITCH_CONSOLE) leave out the
    listing's 8 MB, the quarantine folder and the quick checks"""
    download = (ROOT / "port" / "linux" / "src" / "map_download.c").read_text(encoding="utf-8")
    assert ("#if defined(HALO_CONSOLE) || defined(HALO_XBOX_CONSOLE) || defined(HALO_SWITCH_CONSOLE)\n"
            "#define MAP_DOWNLOAD_CONSOLE 1") in download
    listing = download[download.index("static int listed_files("):]
    assert download[:download.index("static int listed_files(")].rstrip().endswith("*/")
    gate = download.rindex("#ifndef MAP_DOWNLOAD_CONSOLE", 0, download.index("static int listed_files("))
    assert "#endif" not in download[gate:download.index("static int listed_files(")]
    assert listing.index("#endif") < listing.index("static int from_community(")
    call = download.index("listed = listed_files(")
    assert download.rindex("#ifndef MAP_DOWNLOAD_CONSOLE", 0, call) > download.rindex("#endif", 0, call)
    create = download.index("\tCreateDirectoryA(MAP_HOST_QUARANTINE_FOLDER, NULL);")
    assert download.rindex("#ifndef MAP_DOWNLOAD_CONSOLE", 0, create) > download.rindex("#endif", 0, create)
    check = download.index("if (!quick_check(file, partial_path")
    assert download.rindex("#ifndef MAP_DOWNLOAD_CONSOLE", 0, check) > download.rindex("#endif", 0, check)


# ---------- the real repository


def test_real_repository_map(harness, tmp_path):
    if os.environ.get("HALO_MAP_DOWNLOAD_ONLINE") == "0":
        pytest.skip("HALO_MAP_DOWNLOAD_ONLINE=0")
    request = urllib.request.Request(ONLINE_URL.format(ONLINE_MAP), headers={"User-Agent": "ChupathingyCE tests"})
    try:
        with urllib.request.urlopen(request, timeout=60) as response:
            data = response.read(LIMIT + 1)
    except OSError as failure:
        pytest.skip(f"the repository can't be reached: {failure}")
    assert len(data) <= LIMIT
    archive = write(tmp_path, data, f"{ONLINE_MAP}.zip")
    out = tmp_path / f"{ONLINE_MAP}.map"
    output = run(harness, "extract", archive, ONLINE_MAP, out)
    assert output.startswith("ok "), output
    assert run(harness, "header", out, ONLINE_MAP, ONLINE_CHECKSUM) == "ok"
    assert "another version" in run(harness, "header", out, ONLINE_MAP, "00000001")


def test_real_listing_spelling(harness, tmp_path):
    """#639: the locator has no battlecraft, the listing has BattleCraft.zip"""
    if os.environ.get("HALO_MAP_DOWNLOAD_ONLINE") == "0":
        pytest.skip("HALO_MAP_DOWNLOAD_ONLINE=0")
    request = urllib.request.Request("https://maps.halonet.net/index.php?fulllist=y",
                                     headers={"User-Agent": "ChupathingyCE tests"})
    try:
        with urllib.request.urlopen(request, timeout=120) as response:
            data = response.read(8 * 1024 * 1024 + 1)
    except OSError as failure:
        pytest.skip(f"the repository can't be reached: {failure}")
    assert len(data) <= 8 * 1024 * 1024
    listing = write(tmp_path, data, "listing.html")
    assert run(harness, "listing", listing, "battlecraft") == "1 BattleCraft"
    assert run(harness, "listing", listing, "sneak").split()[0] != "0"


def download(name, tmp_path):
    if os.environ.get("HALO_MAP_DOWNLOAD_ONLINE") == "0":
        pytest.skip("HALO_MAP_DOWNLOAD_ONLINE=0")
    request = urllib.request.Request(ONLINE_URL.format(name), headers={"User-Agent": "ChupathingyCE tests"})
    try:
        with urllib.request.urlopen(request, timeout=120) as response:
            data = response.read(LIMIT + 1)
    except OSError as failure:
        pytest.skip(f"the repository can't be reached: {failure}")
    assert len(data) <= LIMIT
    return write(tmp_path, data, f"{name}.zip")


def test_real_hashed_map(harness, tmp_path):
    """the repository's sneak.map is the map a host named Sneak_af352483"""
    archive = download(HASHED_MAP, tmp_path)
    out = tmp_path / f"{HASHED_MAP}.map"
    assert run(harness, "extract", archive, HASHED_MAP, out).startswith("ok ")
    assert run(harness, "header", out, HASHED_MAP, HASHED_CHECKSUM) == "ok"
    digest, prefix = run(harness, "hash", out).split()
    assert prefix == HASHED_PREFIX
    # (what a host of network version 29 sends as its version, and what an
    # older one sends: both are this map)
    assert run(harness, "version", out, HASHED_PREFIX) == f"{HASHED_PREFIX} {HASHED_CHECKSUM} host's"
    assert run(harness, "version", out, HASHED_CHECKSUM) == f"{HASHED_PREFIX} {HASHED_CHECKSUM} host's"
    assert digest == reference_hash(out.read_bytes())
    assert run(harness, "hashed", "Sneak_" + HASHED_PREFIX) == f"hashed Sneak {HASHED_PREFIX}"


# ---------- a host moving its game on to a map the client lacks

# Two copies of the game on this machine's loopback addresses (opt in:
# HALO_MAP_DOWNLOAD_E2E names the game's binary, HALO_MAP_DOWNLOAD_E2E_DATA
# the NTSC data's folder: maps/ with the Xbox maps and maps/ce/ with Custom
# Edition's resource maps and putput; maps_ce/sneak.map beside it; Linux
# has every 127.x address, macOS needs `sudo ifconfig lo0 alias 127.0.0.2`
# and .3). The host's network test plays Blood Gulch, then the next game on
# a Custom Edition map the client doesn't have (port/linux/game/network_test.c,
# "host:bloodgulch+<map>@ce"); the client, as network.map_downloads says,
# leaves, downloads it from the real repository and joins the same host again
# (browser_screen.c), or says the map is missing. A client without Custom
# Edition's resource maps says it needs them, and neither downloads nor loads
# the map. Each copy's home, save root and data are folders of the test's own.

E2E_BINARY = os.environ.get("HALO_MAP_DOWNLOAD_E2E")
E2E_DATA = os.environ.get("HALO_MAP_DOWNLOAD_E2E_DATA")
E2E_SECONDS = 80


def e2e_copy(folder, address, other, test, setting, ce_map, ce_source, changed=False, resources=True):
    data = folder / "data"
    for sub in ("home", "saves", "data/maps", "data/maps_ce"):
        (folder / sub).mkdir(parents=True)
    maps = Path(E2E_DATA) / "maps"
    for entry in maps.glob("*.map"):
        if entry.name != "putput.map":
            (data / "maps" / entry.name).symlink_to(entry)
    for name in ("bitmaps.map", "sounds.map", "loc.map") if resources else ():
        (data / "maps_ce" / name).symlink_to(maps / "ce" / name)
    if ce_map:
        target = data / "maps_ce" / f"{ce_map}.map"
        if changed:
            # (another version than the repository's: its header's checksum)
            contents = bytearray(ce_source.read_bytes())
            contents[0x64] ^= 0x5A
            target.write_bytes(contents)
        else:
            target.symlink_to(ce_source)
    env = {"PATH": "/usr/bin:/bin", "HOME": str(folder / "home"), "HALO_DATA_ROOT": str(data),
           "HALO_SAVE_ROOT": str(folder / "saves"), "HALO_UPDATE_AUTO": "false", "HALO_DISCORD_APPLICATION": "",
           "HALO_NET_ONLINE": "false", "HALO_NET_LIST_GAMES": "false", "HALO_NET_REPORT_GAMES": "false",
           "HALO_NET_BROWSER": "http://127.0.0.1:9", "HALO_NET_JOIN_FROM_CLIPBOARD": "false",
           "HALO_NET_ALLOW_UPNP": "false", "HALO_NET_ADDRESS": address, "HALO_NET_BROADCAST": other,
           "HALO_NETWORK_TEST": test, "HALO_NETWORK_TEST_START": "4", "HALO_NETWORK_TEST_KILL": "3",
           "HALO_NETWORK_TEST_SCORE": "2", "HALO_NET_MAP_DOWNLOADS": setting,
           "SDL_VIDEO_DRIVER": "dummy", "SDL_AUDIO_DRIVER": "dummy"}
    output = open(folder / "out.log", "wb")
    return subprocess.Popen([E2E_BINARY], cwd=data, env=env, stdout=output, stderr=subprocess.STDOUT,
                            start_new_session=True)


@pytest.mark.skipif(not E2E_BINARY or not E2E_DATA, reason="HALO_MAP_DOWNLOAD_E2E and _DATA not set")
@pytest.mark.parametrize("scenario,setting", [("download", "always"), ("never", "never"), ("other_version", "always"),
                                              ("stock", "always"), ("no_resources", "always")])
def test_host_changes_map(tmp_path, scenario, setting):
    import signal
    import time

    ce_map = "putput" if scenario == "stock" else ONLINE_MAP
    ce_source = (Path(E2E_DATA) / "maps" / "ce" / "putput.map" if scenario == "stock" else
                 Path(E2E_DATA) / "maps_ce" / f"{ONLINE_MAP}.map")
    if not ce_source.exists():
        pytest.skip(f"no {ce_source}")
    host = e2e_copy(tmp_path / "host", "127.0.0.2", "127.0.0.3", f"host:bloodgulch+{ce_map}@ce:slayer,slayer,slayer",
                    setting, ce_map, ce_source, changed=scenario == "other_version")
    time.sleep(3)
    client = e2e_copy(tmp_path / "client", "127.0.0.3", "127.0.0.2", "join", setting,
                      ce_map if scenario == "no_resources" else None, ce_source, resources=scenario != "no_resources")
    try:
        time.sleep(E2E_SECONDS)
    finally:
        for process in (host, client):
            try:
                os.killpg(process.pid, signal.SIGKILL)
            except ProcessLookupError:
                pass
    log = (tmp_path / "client" / "out.log").read_text(errors="replace")
    if "network test: joining" not in log:
        pytest.skip("the client found no host (loopback addresses 127.0.0.2 and .3?)")
    if scenario == "download":
        if "map download: GET" in log and "installed in maps_ce" not in log:
            pytest.skip("the repository can't be reached")
        assert f"(host's checksum {ONLINE_CHECKSUM})" in log
        assert f"map download: {ce_map}.map in place: joining the game again" in log
        assert f"Delta Peer: map identity: {ce_map}@ce is the host's" in log
    elif scenario == "no_resources":
        assert "Custom Edition resource maps: bitmaps.map is missing: looked in" in log
        assert "map missing: This map needs Custom Edition's bitmaps.map, sounds.map and loc.map." in log
        assert "map download: GET" not in log
        assert f"precaching map '{ce_map}@ce'" not in log
    elif scenario == "never":
        assert f"map missing: You don't have the Custom Edition map {ce_map}." in log
        assert "map download: GET" not in log
    elif scenario == "other_version":
        if "map download: GET" in log and "unpacked" not in log:
            pytest.skip("the repository can't be reached")
        assert "another version of the map" in log
        assert "the game is not joined again" in log
        assert "joining the game again" not in log
    else:
        assert "map download: putput is one of the game's own maps; not downloaded" in log
        assert "map download: GET" not in log
