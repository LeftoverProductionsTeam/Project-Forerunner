"""Port (this fork): the approved map list (port/linux/src/map_torrents.c's
map_torrents_approved_hash, map_torrents_approved and
map_torrents_unapproved_text, as they are): the maps' torrent index's share
column approves a host's offer, its name and versions a repository's map."""

import re
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import build, function, mutated, read, run  # noqa: E402

CASES = ["offer-hash", "version", "text", "browser"]

# a fault in the code, and the case that must catch it
NEGATIVE_CONTROLS = {
    "any-hash": (("map_torrents_approved_hash", "!memcmp(entry->share, hash, sizeof(entry->share))", "1"),
                 "offer-hash"),
    "any-name": (("index_find", "if (!same_name(torrent_maps_index.names + entry->name, file_name))",
                  "if (0)"), "version"),
    "wrong-host": (("map_torrents_named_revision", "return !version ||", "return 1 ||"), "browser"),
    "wrong-suffix": (("map_torrents_named_revision", "map_archive_hash_prefix(entry->share) != prefix", "0"), "browser"),
    "any-version": (("index_find", "entry->checksum == version ||", "1 ||"), "version"),
    "no-hash-text": (("map_torrents_unapproved_text", "snprintf(digits + index * 2, 3, \"%02x\", hash[index]);",
                      "digits[0] = 0;"), "text"),
}


def generated(fault=None):
    source = read("port/linux/src/map_torrents.c").replace("\r\n", "\n")
    header = read("port/linux/src/map_torrents.h").replace("\r\n", "\n")
    entry = re.search(r"^struct index_entry\n\{\n.*?\n\};\n", source, re.S | re.M).group(0)
    index = (re.search(r"^struct torrent_index\n\{\n\tint loaded;.*?\n\};\n", source, re.S | re.M).group(0) +
             re.search(r"^static struct torrent_index torrent_maps_index;\n", source, re.M).group(0))
    defines = "\n".join(re.findall(r"^#define (?:NAME_SIZE|MAP_FILE_EXTENSION) .*$", source, re.M) +
                        re.findall(r"^#define MAP_APPROVAL_CONTACT .*$", header, re.M))
    # (the fetched list is asked for when a map is refused: nothing to ask here)
    parts = [defines, entry, index, "static void index_load(void);", "static void index_fetch_ask(void) {}"]
    archive = read("port/linux/src/map_archive.c")
    parts.extend(["#define MAP_ARCHIVE_HASHED_NAME_DIGITS 8", function(archive, "lower"),
                  function(archive, "map_archive_hashed_name"), function(archive, "map_archive_hash_prefix")])
    for name in ("same_name", "column_hash", "approval_file_name", "index_find", "map_torrents_named_revision", "map_torrents_approved_hash",
                 "map_torrents_approved", "map_torrents_unapproved_text"):
        code = function(source, name)
        if fault and fault[0] == name:
            code = mutated(code, fault[1], fault[2])
        parts.append(code)
    parts.append(function(read("port/linux/game/browser_screen.c"), "map_unapproved_told"))
    return (("under_test.inc", "\n".join(parts) + "\n"),)


@pytest.mark.parametrize("case", CASES)
def test_case(case):
    status, output = run(build("map_approval", generated()), case)
    assert status == 0, output


@pytest.mark.parametrize("control", NEGATIVE_CONTROLS)
def test_negative_control(control):
    fault, case = NEGATIVE_CONTROLS[control][0], NEGATIVE_CONTROLS[control][1]
    status, output = run(build("map_approval", generated(fault)), case)
    assert status != 0, f"{control}: {case} did not catch it"
