# Adapted from ChupathingyCE d2c55e9ea6 (Milenko).
"""Halo PC's, Custom Edition's and the Mac's game type files (a folder with
a blam.lst) made game type files (#2110): server_gametype_from_blam
(server/src/server_config.c) reads each kind's record, and the game's
import (port/linux/game/gametype_files.c) makes each a file once.

The records here are built from the format's facts (nocti1's HaloCE
Gametype Editor, GPL-3.0, which credits Kybo_Ren, ZiON and Thomas K), the
way each game writes them: Halo PC's little-endian, the Mac's big-endian
with one-byte booleans, Custom Edition's with its game settings at 0x9C."""

import shutil
import struct
import subprocess
import sys
import zlib
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parent.parent
HOST = ROOT / "server/src"
GAMETYPE_FILES = ROOT / "port/linux/game/gametype_files.c"

DRIVER = r"""
#include "server_config.h"
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv)
{
	static unsigned char bytes[8192];
	static char text[SERVER_GAMETYPE_TEXT_SIZE];
	struct server_gametype gametype, check;
	char notes[320], error[SERVER_CONFIG_ERROR_SIZE];
	FILE *file = fopen(argv[1], "rb");
	size_t size;

	if (argc < 2 || !file)
		return 2;
	size = fread(bytes, 1, sizeof(bytes), file);
	fclose(file);
	if (!server_gametype_from_blam(bytes, size, &gametype, notes, sizeof(notes), error, sizeof(error)))
	{
		printf("error: %s\n", error);
		return 1;
	}
	if (server_gametype_format(&gametype, "test", text, sizeof(text)) < 0 ||
		!server_gametype_parse(text, strlen(text), &check, error, sizeof(error)))
	{
		printf("unparsed: %s\n", error);
		return 3;
	}
	printf("notes: %s\n%s", notes, text);
	return 0;
}
"""


def compiler():
    for name in ("clang", "cc", "gcc"):
        path = shutil.which(name)
        if path:
            return path
    return None


@pytest.fixture(scope="module")
def reader(tmp_path_factory):
    cc = compiler()
    if not cc:
        pytest.skip("no C compiler")
    folder = tmp_path_factory.mktemp("blam")
    driver = folder / "driver.c"
    driver.write_text(DRIVER.replace('#include <stdlib.h>', '#include <stdlib.h>\n#include <string.h>'),
                      encoding="utf-8")
    binary = folder / ("blam_reader.exe" if sys.platform == "win32" else "blam_reader")
    result = subprocess.run(
        [cc, "-std=c11", "-Wall", "-Wextra", "-Werror", "-O1", "-g", f"-I{HOST}", str(driver),
         str(HOST / "server_config.c"), str(HOST / "command_line.c"), "-o", str(binary)],
        capture_output=True, text=True, timeout=30)
    assert result.returncode == 0, result.stderr

    def read(record):
        path = folder / "blam.lst"
        path.write_bytes(record)
        run = subprocess.run([str(binary), str(path)], capture_output=True, text=True, timeout=10)
        return run.returncode, run.stdout

    return read


def record(kind="pc", name="Rockets Race", game=5, teams=1, flags=0x23, objectives=1, odd_man_out=0,
           growth=0, respawn=150, suicide=300, lives=0, health=1.5, score=10, weapon_set=11,
           red=0x80C8, blue=0x0002, vehicle_respawn=900, friendly_fire=0, penalty=450, balance=1,
           time_limit=18000, settings=b""):
    """A game type's record as kind ("pc", "mac", "ce") writes it, padded to
    8192 bytes as the games pad theirs."""
    order = ">" if kind == "mac" else "<"
    body = bytearray(0xDC)
    body[0:48] = name.encode("utf-16-be" if kind == "mac" else "utf-16-le")[:46].ljust(48, b"\0")

    def put(offset, value, fmt="I"):
        struct.pack_into(order + fmt, body, offset, value)

    put(0x30, game)
    # (the Mac's booleans one byte, at the field's start)
    body[0x34] = teams
    put(0x38, flags)
    put(0x3C, objectives)
    body[0x40] = odd_man_out
    put(0x44, growth)
    put(0x48, respawn)
    put(0x4C, suicide)
    put(0x50, lives)
    put(0x54, health, "f")
    put(0x58, score)
    put(0x5C, weapon_set)
    put(0x60, red)
    put(0x64, blue)
    put(0x68, vehicle_respawn)
    body[0x6C] = friendly_fire
    put(0x70, penalty)
    body[0x74] = balance
    put(0x78, time_limit)
    at = 0x9C if kind == "ce" else 0x7C
    body[at:at + len(settings)] = settings
    if kind == "ce":
        put(0xD8, ~zlib.crc32(bytes(body[:0xD8])) & 0xFFFFFFFF)
    else:
        struct.pack_into(order + "I", body, 0x98, ~zlib.crc32(bytes(body[:0x98])) & 0xFFFFFFFF)
    return bytes(body).ljust(8192, b"\0")


def race_settings(order, race_type=2, scoring=2):
    return struct.pack(order + "II", race_type, scoring)


@pytest.mark.parametrize("kind", ["pc", "mac", "ce"])
def test_each_kind_reads_the_same(reader, kind):
    code, out = reader(record(kind, settings=race_settings(">" if kind == "mac" else "<")))
    assert code == 0, out
    for line in [
        'name = "Rockets Rac"', 'base = "team_race"', "teams = true", "score_limit = 10", "time_limit = 10",
        "health = 150", "respawn_time = 5", "suicide_penalty = 10", 'weapon_set = "classic"',
        'objectives = "nav_points"', 'players_on_radar = "all"', "friends_on_screen = true",
        "infinite_grenades = false", 'starting_equipment = "generic"', 'friendly_fire = "off"',
        "friendly_fire_penalty = 15", "auto_balance = true",
        "respawn_time = 30", 'red = "custom"', "red_warthog = 4", "red_ghost = 1", "red_rocket_warthog = 4",
        'blue = "warthog"', 'type = "rally"', 'team_scoring = "sum"']:
        assert line in out, (line, out)
    assert "the name cut to 11 characters" in out


def test_a_wrong_checksum_is_refused(reader):
    broken = bytearray(record("pc"))
    broken[0x58] ^= 1
    code, out = reader(bytes(broken))
    assert code == 1 and "checksum" in out


def test_halo_pcs_weapon_sets_skip_no_grenades(reader):
    # (Halo PC: 9 human, 10 covenant, 11 classic, 12 heavy; ours has No
    # Grenades at 10)
    for pc, ours in ((9, "human"), (10, "covenant"), (11, "classic"), (12, "heavy")):
        code, out = reader(record("pc", game=2, teams=0, weapon_set=pc))
        assert code == 0 and f'weapon_set = "{ours}"\n' in out, (pc, out)


def test_slayer_and_the_default_vehicles(reader):
    # (Slayer's no death bonus and no kill penalty bytes; vehicle set 0,
    # Halo PC's default, is every vehicle the map places)
    code, out = reader(record("mac", name="Phantoms", game=2, teams=0, flags=0x32, red=0x40,
                              settings=b"\x01\x00\x01"))
    assert code == 0, out
    for line in ['name = "Phantoms"', 'base = "slayer"', "teams = false", 'players_on_radar = "none"',
                 "invisible = true", 'starting_equipment = "generic"', 'red = "pc"', "death_bonus = false",
                 "kill_penalty = true", "kill_in_order = true"]:
        assert line in out, (line, out)
    assert "blue =" not in out
    assert "notes: \n" in out


def test_oddball_and_values_brought_in_range(reader):
    settings = struct.pack("<BBxxIIIII", 1, 0, 2, 1, 3, 2, 20)
    code, out = reader(record("pc", name="Stalker", game=3, teams=0, lives=200, settings=settings))
    assert code == 0, out
    for line in ['base = "oddball"', "random_start = true", 'speed_with_ball = "fast"', 'trait_with_ball = "invisible"',
                 'trait_without_ball = "damage_resistant"', 'ball_type = "juggernaut"', "balls = 16", "lives = 99"]:
        assert line in out, (line, out)
    assert "Lives 200, brought in range" in out and "Balls 20, brought in range" in out


def test_ctf_is_a_team_game(reader):
    settings = struct.pack("<BBBBI", 1, 0, 0, 1, 1800)
    code, out = reader(record("ce", name="CTF", game=1, teams=0, settings=settings))
    assert code == 0, out
    for line in ['base = "ctf"', "teams = true", "assault = true", "flag_at_home_to_score = true",
                 "single_flag_time = 60"]:
        assert line in out, (line, out)


@pytest.fixture(scope="module")
def import_menu(tmp_path_factory):
    """Run the actual import and native filesystem with only the profile boundary stubbed."""
    from harness import function

    cc = compiler()
    if not cc:
        pytest.skip("no C compiler")
    source = GAMETYPE_FILES.read_text(encoding="utf-8")
    code = "\n".join(function(source, name) for name in
                     ("printable_title", "profile_title", "titles_match", "file_title", "gametype_files_name"))
    code += "\n" + source[source.index("/* The display name can differ"):source.index("static void gametype_build(")]
    code += "\n" + function(source, "gametype_files_save")
    code += "\n" + function(source, "delete_bound_profile")
    code += "\n" + function(source, "gametype_files_profile_delete")
    assert "source_remember(title, names[index], text, length);" in function(source, "gametype_files_import")
    code += "\n" + source[source.index("#define BLAM_NAME_CUT"):source.index("void gametype_files_import(")]
    code += "\n" + function(source, "gametype_build")
    code += "\n" + function(source, "gametypes_same")
    code += "\n" + function(source, "gametype_files_import")
    code += "\n" + function(source, "gametype_files_read_game")
    menu = GAMETYPE_FILES.with_name("menu_functions.c").read_text(encoding="utf-8", errors="surrogateescape")
    code += "\n" + function(menu, "gametype_choose_file")
    launch = GAMETYPE_FILES.with_name("network_test.c").read_text(encoding="utf-8")
    for name in ("network_test_rotation", "network_test_map", "network_test_map_path", "network_test_variant"):
        code += "\n" + function(launch, name)
    # The profile stub is seeded as if a previously saved game type were present.
    folder = tmp_path_factory.mktemp("blam-import")
    driver = folder / "menu.c"
    driver.write_text(r"""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <wchar.h>
#include "server_config.h"
#include "gametype_folder.h"
typedef int boolean;
enum { FALSE, TRUE, NONE = -1, MAXIMUM_GAMETYPES = 64, READ_ONLY_BIT = 0x40000000 };
#include "gametype_files.h"
static const char *root, *mode;
static const char *folder(void) { return root; }
#define MAX_GAMENAME 32
#define NUMBEROF(a) (sizeof(a) / sizeof((a)[0]))
struct game_variant {
    int game_engine_index;
    struct { int score_to_win; } universal_variant;
    wchar_t human_readable_game_description[MAX_GAMENAME];
};
struct game_variant_options { int entry; };
static void server_gametype_variant_build(const struct server_gametype *game, struct game_variant *variant,
                                          struct game_variant_options *options)
{
    variant->game_engine_index = game->values[SERVER_GAMETYPE_BASE];
    variant->universal_variant.score_to_win = game->values[SERVER_GAMETYPE_SCORE_LIMIT];
    options->entry = game->values[SERVER_GAMETYPE_ENEMY_VEHICLE_ENTRY];
}
static int playlist_profile_get_display_name(long index, wchar_t *name)
{
    wcscpy(name, index == 2 ? L"Alias" : index == 3 ? L"01234567890" : L"01234567890 plus");
    return TRUE;
}
static int saved_game_file_name_unique(const wchar_t *name) { return wcscmp(name, L"Guest") != 0; }
static int mark(const char *folder, const char *line)
{
    if (!strcmp(mode, "failed-mark")) return FALSE;
    if (!strcmp(mode, "failed-edit")) {
        assert(gametype_folder_write(folder, "guest_2", "# concurrent edit"));
        return FALSE;
    }
    return gametype_folder_blam_mark(folder, line);
}
#define gametype_folder_blam_mark mark
#define platform_log printf
#define delete_enumerated_saved_game_file(index) ((index) == 2)
#include <limits.h>
static struct { const char *map_list, *variant_name; short map_count; } network_test;
long gametype_files_profile_find(const char *title) { return !strcmp(title, "Arena 2") ? 1 : NONE; }
static long profile_write(const struct server_gametype *game, const char *title)
{
    assert(gametype_files_profile_find(title) == NONE);
    assert(!strcmp(game->title, title));
    printf("profile: %s, score: %d\n", title, game->values[SERVER_GAMETYPE_SCORE_LIMIT]);
    return 1;
}
/* Exercise selection against the real folder and parser. Only the
 * catalog lookup and final player UI write are replaced here. */
static int applied, score, entry, opence_count;
#define playlist_profile_get_with_options(i,v,o) FALSE
#define server_gametype_variant_capture(v,o,t,g) memset(g, 0, sizeof(*(g)))
const char *gametype_files_opence_stem(long index) { return index == 0 ? "riders" : NULL; }
static boolean ui_widget_port_game_variant_set(struct game_variant *variant,
                                               const struct game_variant_options *options)
{
    applied++;
    score = variant->universal_variant.score_to_win;
    entry = options->entry;
    return TRUE;
}
""" + code + r"""
int main(int argc, char **argv)
{
    assert(argc == 3);
    root = argv[1];
    mode = argv[2];
    if (!strcmp(mode, "import")) {
        gametype_files_import();
        assert(opence_count == 0);
    } else if (!strcmp(mode, "reload")) {
        assert(gametype_choose_file(0));
        assert(applied == 1 && score == 37 && entry);
        assert(gametype_folder_write(root, "riders", "base = ["));
        assert(!gametype_choose_file(0));
        assert(gametype_folder_remove(root, "riders"));
        assert(!gametype_choose_file(0));
        assert(!gametype_choose_file(1));
        assert(applied == 1 && score == 37 && entry);
        assert(gametype_folder_create(root, "riders", "base = \"team_slayer\"\nscore_limit = 41\n"));
        assert(gametype_choose_file(0));
        assert(applied == 2 && score == 41 && !entry);
    } else if (!strncmp(mode, "rotate:", 7)) {
        char path[128], name[64];
        assert(network_test_rotation(mode + 7));
        for (short i = 0; network_test_variant(i, name, sizeof(name)); ++i) {
            struct game_variant variant;
            struct game_variant_options options;
            network_test_map_path(i, path, sizeof(path));
            assert(!strncmp(name, "file:", 5));
            assert(gametype_files_read_game(name + 5, &variant, &options));
            printf("\nselected %s %ls score=%d entry=%d\n", path, variant.human_readable_game_description,
                   variant.universal_variant.score_to_win, options.entry);
        }
    } else if (!strncmp(mode, "file:", 5)) {
        struct game_variant variant;
        struct game_variant_options options;
        if (gametype_files_read_game(mode + 5, &variant, &options))
            printf("\nselected %ls score=%d entry=%d\n", variant.human_readable_game_description,
                   variant.universal_variant.score_to_win, options.entry);
    } else if (!strcmp(mode, "invalid")) {
        char title[SERVER_GAMETYPE_TITLE_SIZE];
        assert(!blam_folder_title("Caf\351", TRUE));
        assert(!strcmp(blam_folder_title("Caf\351", FALSE), "Imported"));
        assert(!strcmp(blam_folder_title("Short", TRUE), "Short"));
        assert(!blam_folder_title("TooLongToUse", TRUE));
        assert(profile_title(3, title) && !strcmp(title, "01234567890"));
        assert(!profile_title(4, title));
    } else if (!strncmp(mode, "alias", 5)) {
        char text[GAMETYPE_FOLDER_TEXT_SIZE], error[SERVER_CONFIG_ERROR_SIZE];
        int length = gametype_folder_read(root, "original", text, sizeof(text));
        struct server_gametype game;
        assert(length > 0 && server_gametype_parse(text, length, &game, error, sizeof(error)));
        source_remember(game.title, "original", text, length);
        if (!strcmp(mode, "alias-edit"))
            assert(gametype_folder_write(root, "original", "# concurrent edit"));
        if (!strcmp(mode, "alias-conflict"))
            source_remember(game.title, "other", text, length);
        if (!strcmp(mode, "alias-save")) {
            assert(gametype_files_save(&game, "Different") == GAMETYPE_SAVE_CONFLICT);
            game.values[SERVER_GAMETYPE_SCORE_LIMIT] = 33;
            assert(gametype_files_save(&game, game.title) == GAMETYPE_SAVE_OK);
        } else {
            if (strcmp(mode, "alias-delete")) assert(gametype_files_save(&game, game.title) == GAMETYPE_SAVE_CONFLICT);
            assert(!!gametype_files_profile_delete(2) == !strcmp(mode, "alias-delete"));
        }
    } else {
        blam_import();
        if (!strcmp(mode, "normal"))
            assert(!gametype_folder_create(root, "arena", "never replace an existing file"));
    }
    return 0;
}
""", encoding="utf-8")
    windows = sys.platform == "win32"
    binary = folder / ("import.exe" if windows else "import")
    files = "port/windows/src/win32_files.c" if windows else "port/linux/src/posix_files.c"
    libraries = [] if windows else ["-lpthread"] + (["-ldl"] if sys.platform.startswith("linux") else [])
    result = subprocess.run(
        [cc, "-std=gnu11", "-Wall", "-Wextra", "-Werror", "-O1", "-D_GNU_SOURCE", "-D_FILE_OFFSET_BITS=64",
         f"-I{HOST}", f"-I{ROOT / 'port/linux/src'}", f"-I{GAMETYPE_FILES.parent}", str(driver),
         str(HOST / "server_config.c"), str(HOST / "command_line.c"),
         str(ROOT / "port/linux/src/gametype_folder.c"), str(ROOT / files), *libraries, "-o", str(binary)],
        capture_output=True, text=True, timeout=30)
    assert result.returncode == 0, result.stderr

    def run(path, mode="normal"):
        result = subprocess.run([str(binary), str(path), mode], capture_output=True, text=True, timeout=10)
        assert result.returncode == 0, result.stderr
        return result.stdout

    return run


def test_duplicate_titles_never_overwrite_profiles(import_menu, tmp_path):
    originals = {"first": "Alias", "second": "ALIAS", "third": "Unique"}
    for stem, title in originals.items():
        (tmp_path / (stem + ".toml")).write_text(f'base = "slayer"\nname = "{title}"\n')
    output = import_menu(tmp_path, "import")
    assert output.count("profile: ") == 1 and "profile: Unique" in output
    assert output.count("unique display name") == 2
    (tmp_path / "second.toml").unlink()
    output = import_menu(tmp_path, "import")
    assert output.count("profile: ") == 2 and "profile: Alias" in output


def test_file_launch_canonical_stem_and_authored_title(import_menu, tmp_path):
    rules = 'base = "team_slayer"\nscore_limit = 37\n[vehicles]\nenemy_vehicle_entry = true\n'
    saved = tmp_path / "riders.toml"
    saved.write_text(rules)
    assert "selected riders score=37 entry=1" in import_menu(tmp_path, "file:Riders")
    saved.write_text('name = "Team Ride"\n' + rules)
    assert "selected Team Ride score=37 entry=1" in import_menu(tmp_path, "file:RIDERS")
    assert "selected " not in import_menu(tmp_path, "file:../riders")
    assert list(tmp_path.iterdir()) == [saved]


def test_rotation_resolves_long_stems_from_the_host_folder(import_menu, tmp_path):
    stem = 'spark_' + 'a' * 24
    first, second = stem + '1', stem + '2'
    files = {
        first: 'name = "First"\nbase = "team_slayer"\nscore_limit = 37\n[vehicles]\nenemy_vehicle_entry = true\n',
        second: 'name = "Second"\nbase = "team_slayer"\nscore_limit = 61\n',
    }
    for key, rules in files.items():
        (tmp_path / (key + '.toml')).write_text(rules)
    route = 'rotate:' + first + '@ce+' + second + '@ce:file:' + first + ',file:' + second
    log = import_menu(tmp_path, route)
    assert [line for line in log.splitlines() if line.startswith('selected ')] == [
        f'selected {first}@ce First score=37 entry=1',
        f'selected {second}@ce Second score=61 entry=0',
    ]
    assert {p.stem: p.read_text() for p in tmp_path.iterdir()} == files


def test_reload_keeps_last_valid_rules_until_repaired(import_menu, tmp_path):
    saved = tmp_path / "riders.toml"
    saved.write_text('base = "team_slayer"\nscore_limit = 37\n[vehicles]\nenemy_vehicle_entry = true\n')
    log = import_menu(tmp_path, "reload")
    assert "is not read" in log and "cannot load file:riders" in log
    assert "score_limit = 41" in saved.read_text()


def test_legacy_menu_import_preserves_original_and_saved_rules(import_menu, tmp_path):
    legacy = tmp_path / "Custom game" / "BLAM.LST"
    legacy.parent.mkdir()
    original = record("ce", name="Arena", game=3, teams=0, score=50)
    legacy.write_bytes(original)
    existing = tmp_path / "arena.toml"
    existing.write_bytes(b"# unfinished edit\nbase = ")
    invalid = tmp_path / "Oversized" / "blam.lst"
    invalid.parent.mkdir()
    invalid.write_bytes(original + b"x")
    assert "profile: Arena 3, score: 50" in import_menu(tmp_path)
    new = tmp_path / "arena_3.toml"
    assert 'base = "oddball"' in new.read_text()
    assert existing.read_bytes() == b"# unfinished edit\nbase = "
    assert legacy.read_bytes() == original
    assert sorted(p.name for p in tmp_path.glob("*.toml")) == ["arena.toml", "arena_3.toml"]
    new.write_text('base = "king"\n')
    assert "profile:" not in import_menu(tmp_path)
    assert new.read_text() == 'base = "king"\n'
    new.unlink()
    assert "profile:" not in import_menu(tmp_path)
    assert list(tmp_path.glob("*.toml")) == [existing]
    assert legacy.read_bytes() == original
    # Changing the source record admits that revision once.
    legacy.write_bytes(record("ce", name="Arena", game=3, teams=0, score=42))
    assert "profile: Arena 3, score: 42" in import_menu(tmp_path)
    assert "profile:" not in import_menu(tmp_path)


def test_unavailable_import_history_does_not_duplicate_rules(import_menu, tmp_path):
    legacy = tmp_path / "Original" / "blam.lst"
    legacy.parent.mkdir()
    legacy.write_bytes(record("ce", name="Arena"))
    (tmp_path / "arena.toml").write_text('base = "slayer"')
    (tmp_path / "blam_imported.txt").mkdir()
    assert "cannot access blam_imported.txt" in import_menu(tmp_path)
    assert sorted(p.name for p in tmp_path.glob("*.toml")) == ["arena.toml"]


def test_short_unpadded_record(reader):
    assert reader(record("pc")[:0x9C])[0] == 0
    assert reader(record("pc")[:0x9B])[0] == 1


def test_invalid_folder_fallback_and_profile_truncation(import_menu, tmp_path):
    import_menu(tmp_path, "invalid")


def test_player_name_collision_and_failed_history(import_menu, tmp_path):
    legacy = tmp_path / "Legacy" / "blam.lst"
    legacy.parent.mkdir()
    legacy.write_bytes(record("ce", name="Guest", game=3, score=15))
    assert "profile:" not in import_menu(tmp_path, "failed-mark")
    assert not list(tmp_path.glob("*.toml"))
    assert "profile: Guest 2, score: 15" in import_menu(tmp_path, "retry")
    assert list(tmp_path.glob("*.toml")) == [tmp_path / "guest_2.toml"]
    assert "profile:" not in import_menu(tmp_path, "retry")


def test_history_failure_leaves_concurrent_edit(import_menu, tmp_path):
    legacy = tmp_path / "Legacy" / "blam.lst"
    legacy.parent.mkdir()
    legacy.write_bytes(record("ce", name="Guest"))
    assert "profile:" not in import_menu(tmp_path, "failed-edit")
    assert (tmp_path / "guest_2.toml").read_text() == "# concurrent edit"


def test_display_name_change_follows_original_file(import_menu, tmp_path):
    original = tmp_path / "original.toml"
    original.write_text('name = "Alias"\nbase = "oddball"\nscore_limit = 22\n')
    unrelated = tmp_path / "alias.toml"
    unrelated.write_text('name = "Unrelated"\nbase = "king"\n')
    import_menu(tmp_path, "alias-save")
    assert "score_limit = 33" in original.read_text()
    import_menu(tmp_path, "alias-conflict")
    assert "score_limit = 33" in original.read_text()
    import_menu(tmp_path, "alias-delete")
    assert not original.exists()
    assert unrelated.read_text() == 'name = "Unrelated"\nbase = "king"\n'


def test_display_name_change_preserves_unloaded_edits(import_menu, tmp_path):
    original = tmp_path / "original.toml"
    original.write_text('name = "Alias"\nbase = "oddball"\n')
    import_menu(tmp_path, "alias-edit")
    assert original.read_text() == "# concurrent edit"
    assert not (tmp_path / "alias.toml").exists()


@pytest.mark.parametrize("base,fields", [
    ("infection", """infection_initial_zombies = 4
infection_zombie_speed = 140
infection_skull_damage = 175
infection_respawn_time = 7
infection_countdown = 0
infection_zombie_shields = true"""),
    ("gun_game", """gun_game_order = "random"
gun_game_melee_demotes = false"""),
])
def test_specialized_rules_survive_menu_save_and_reopen(import_menu, tmp_path, base, fields):
    original = tmp_path / "original.toml"
    original.write_text(f'name = "Alias"\nbase = "{base}"\nscore_limit = 22\n'
                        f'[slayer]\n{fields}\n[options]\nforce_team_spawns = true\n')
    if base == "gun_game":
        assert "selected Alias" not in import_menu(tmp_path, "file:original")
        original.write_text(original.read_text().replace("force_team_spawns = true", "force_team_spawns = false"))
    import_menu(tmp_path, "alias-save")
    saved = original.read_text()
    assert "score_limit = 33" in saved
    assert f"force_team_spawns = {str(base == 'infection').lower()}" in saved
    for field in fields.splitlines():
        assert field in saved
    assert "selected Alias score=33" in import_menu(tmp_path, "file:original")
    assert not (tmp_path / "alias.toml").exists()
