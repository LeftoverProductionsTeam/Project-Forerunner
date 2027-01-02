"""The setup screen at start (port/linux/src/launcher.c, launcher_at_start).

Under gamescope (the Steam Deck's Game Mode) it opens only when asked for:
Back or Shift held as the game starts, --setup (SETUP in the menus), or a
maps folder that isn't the Xbox maps. The mode question, show_at_start and
"ask each time" play the default there, as before 0.9.1, and the log says
which way it went. Under Steam the held button waits for Steam Input's
controller (held_wait) on the Deck or under gamescope, and the desktop's
start is not slowed.

Text checks of launcher.c, and held_wait compiled on its own."""
import re
import shutil
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parent.parent
LAUNCHER = (ROOT / "port/linux/src/launcher.c").read_text().replace(
    '#include "ark_inventory.inl"', (ROOT / "port/linux/src/ark_inventory.inl").read_text())


def body(signature):
    start = LAUNCHER.index(signature)
    return LAUNCHER[start:LAUNCHER.index("\n}\n", start) + 3]


def test_select_game_settings_prompt_matches_input():
    prompts = body("static void draw_prompts(void)")
    assert prompts.index('_action_setting_key ? "CHANGE"') < prompts.index('_screen_play ? "PLAY"')
    assert "_screen_play && row->action == _action_setting_key" in prompts
    assert 'prompt_add(UI_BUTTON_Y, "DEFAULT"' in prompts
    assert "config_reset(row->key)" in body("static void input(int button)")


def test_opens_by_itself_only_off_gamescope():
    assert "return !updater_gamescope();" in body("static int launcher_opens_by_itself(void)")


def test_gamescope_gate_in_launcher_at_start():
    start = body("void launcher_at_start(void)")
    gate = start.index("if ((always || asked || asks) && !launcher_opens_by_itself())")
    cleared = start.index("always = asked = asks = 0;", gate)
    # (the reasons it opens by itself are read before the gate and used after it)
    assert start.index('int always = !strcmp(config_string("launcher.show_at_start"), "always");') < gate
    assert start.index("if (always)", cleared) > cleared
    assert start.index("else if (asked)", cleared) > cleared
    # (what is asked for is not gated: the maps, --setup, a held button)
    assert start.index("if (launcher.open_on_maps)") < gate
    assert start.index("else if (setup)") < gate
    assert start.index('config_boolean("launcher.hold_to_open") && held_at_start()') > cleared
    assert "launcher: under gamescope, not opened by itself (%s): playing %s" in start
    assert 'platform_log("launcher: opened at start under gamescope because %s", because);' in start
    # (nothing still turns the gamescope check off at the top, as 0.9.0d's
    # platform_run_is_quiet did: Back held and --setup open it there)
    assert "platform_run_is_quiet()" not in start


def test_every_way_it_opens_says_why():
    start = body("void launcher_at_start(void)")
    for reason in ("the maps folder isn't the Xbox maps", "of --setup", "Back or Shift was held",
                   "of the mode question", "launcher.mode_choice asks each time", "launcher.show_at_start is always"):
        assert f'because = "{reason}' in start, reason


def test_long_wait_only_on_the_deck_or_gamescope():
    """the 2 s wait for a controller is for gamescope or the Deck, not a
    desktop's Steam, where a player with no controller would wait each
    start"""
    steam = body("static int launcher_started_by_steam(void)")
    assert "updater_gamescope()" in steam and '"SteamDeck"' in steam
    assert "SteamAppId" not in steam and "SteamGameId" not in steam


HELD_WAIT_TEST = r"""
#include <stdio.h>
typedef unsigned long long Uint64;
%s
int main(void)
{
	/* steam, pads, shift_unknown */
	printf("%%llu %%llu %%llu %%llu %%llu %%llu\n", held_wait(1, 0, 0), held_wait(1, 0, 1), held_wait(0, 0, 0),
		held_wait(0, 0, 1), held_wait(0, 1, 0), held_wait(1, 1, 0));
	return 0;
}
"""


def test_held_wait():
    """under Steam with no pad yet: up to 2 s for Steam Input's; off Steam
    with no pad and a keyboard it can read: no wait, as before; a pad there
    already: its first report"""
    cc = shutil.which("clang") or shutil.which("cc")
    if not cc:
        pytest.skip("no C compiler")
    start = LAUNCHER.index("#define HELD_WAIT_FOR_A_PAD_UNDER_STEAM_MS")
    code = LAUNCHER[start:LAUNCHER.index("\n}\n", LAUNCHER.index("static Uint64 held_wait(", start)) + 3]
    assert re.search(r"#define HELD_WAIT_FOR_A_PAD_UNDER_STEAM_MS 2000\b", code)
    source = Path(__import__("tempfile").mkdtemp()) / "held_wait.c"
    source.write_text(HELD_WAIT_TEST % code)
    program = source.with_suffix("")
    subprocess.run([cc, "-std=c99", "-Wall", "-Werror", "-o", str(program), str(source)], check=True)
    out = subprocess.run([str(program)], check=True, capture_output=True, text=True).stdout.split()
    assert out == ["2000", "2000", "0", "250", "120", "120"]


def test_held_at_start_opens_late_pads():
    held = body("static int held_at_start(void)")
    assert "held_wait(steam, count, shift < 0)" in held
    assert "gamepad = SDL_OpenGamepad(pads[index]);" in held
    assert "launcher: a controller showed up %llu ms into the start" in held


def test_bgfx_overlay_inputs_have_no_gap():
    """the overlay's vertex inputs (the setup screen's and DELTA's on bgfx)
    take locations 0 to n-1 with none unused: bgfx's Vulkan renderer gives
    an unused location in the container's list a stand-in instance input
    at locations after the layout's own, which landed on the texture
    coordinates at 10 and 11 and left the setup screen blank on bgfx; and
    the layout gives each location's attribute (bg_attribute_names)"""
    source = (ROOT / "port/linux/src/d3d8_bgfx.inl").read_text()
    names = re.search(r"bg_attribute_names\[XGPU_VERTEX_ATTRIBUTE_COUNT\] =\s*\{(.*?)\};", source, re.S).group(1)
    names = re.findall(r'"(a_\w+)"', names)
    start = source.index("static const char bg_overlay_vertex_source[] =")
    shader = source[start:source.index("static const char bg_overlay_fragment_source[]", start)]
    inputs = {int(location): name for location, name in
              re.findall(r'layout\(location = (\d+)\) in \w+ (a_\w+);', shader)}
    assert sorted(inputs) == list(range(len(inputs)))
    for location, name in inputs.items():
        assert names[location] == name, (location, name)
    attributes = {"a_position": "POSITION", "a_normal": "NORMAL", "a_tangent": "TANGENT",
                  "a_bitangent": "BITANGENT", "a_color0": "COLOR0"}
    prepare = source[source.index("static BOOL bg_overlay_prepare("):]
    prepare = prepare[:prepare.index("bgfx_vertex_layout_end(&bg.overlay_layout);")]
    added = re.findall(r"bgfx_vertex_layout_add\(&bg\.overlay_layout, BGFX_ATTRIB_(\w+),", prepare)
    assert sorted(added) == sorted(attributes[name] for name in inputs.values())
    # (in ui_overlay.c's struct vertex order: position, texture coordinate,
    # shape, edge, color)
    assert added == ["POSITION", "TANGENT", "NORMAL", "BITANGENT", "COLOR0"]


RESOURCE_SKIP_TEST = r"""
#include <stdio.h>
#include <strings.h>
#define SDL_strcasecmp strcasecmp
enum { _family_xbox, _family_custom_edition, _family_halo_pc, _family_halomd, _family_pack };
struct family { int kind; };
%s
%s
int main(void)
{
	static const char *const names[] = { "bitmaps.map", "Sounds.map", "loc.map", "bloodgulch.map" };
	int kind, index;

	for (kind = _family_xbox; kind <= _family_pack; kind++)
	{
		struct family family = { kind };

		for (index = 0; index < 4; index++)
			putchar(family_needs_resources(&family) && resource_map(names[index]) ? 's' : '-');
		putchar('\n');
	}
	return 0;
}
"""


def test_resource_maps_are_not_broken_maps():
    """#1043: bitmaps.map, sounds.map and loc.map have no map header, so
    each folder that uses them skips them by name before the header check:
    Custom Edition's and also HaloMD's and Halo PC's, where they were
    counted as broken maps"""
    scan = body("static void family_scan(struct family *family, int list)")
    skip = scan.index("if (family_needs_resources(family) && resource_map(name))")
    assert skip < scan.index("version = map_version(path);")
    assert "family->kind == _family_custom_edition && resource_map(name)" not in scan
    cc = shutil.which("clang") or shutil.which("cc")
    if not cc:
        pytest.skip("no C compiler")
    source = Path(__import__("tempfile").mkdtemp()) / "resource_skip.c"
    source.write_text(RESOURCE_SKIP_TEST % (body("static int resource_map(const char *name)"),
                                            body("static int family_needs_resources(const struct family *family)")))
    program = source.with_suffix("")
    subprocess.run([cc, "-std=c99", "-Wall", "-Werror", "-o", str(program), str(source)], check=True)
    out = subprocess.run([str(program)], check=True, capture_output=True, text=True).stdout.split()
    # (Xbox, Custom Edition, Halo PC, HaloMD, a pack's folder)
    assert out == ["----", "sss-", "sss-", "sss-", "----"]


def test_game_folders_are_not_ce_packs(tmp_path):
    cc = shutil.which("clang") or shutil.which("cc")
    if not cc:
        pytest.skip("no C compiler")
    source = tmp_path / "pack.c"
    source.write_text("""
#include <ctype.h>
#include <string.h>
#ifdef _WIN32
#define SDL_strcasecmp _stricmp
#else
#include <strings.h>
#define SDL_strcasecmp strcasecmp
#endif
""" + body("static int ce_pack_id(const char *id)") + """
int main(int argc, char **argv)
{
    if (argc != 2) return 2;
    return ce_pack_id(argv[1]) ? 0 : 1;
}
""")
    program = tmp_path / "pack.exe"
    subprocess.run([cc, "-std=c99", "-o", str(program), str(source)], check=True)
    for name in ("Reach", "HaloReach", "halo2", "halo3", "ark", "pc", "ce", "md", "a/b", "123456789"):
        assert subprocess.run([str(program), name]).returncode == 1
    for name in ("stubbs", "ce+", "custom01"):
        subprocess.run([str(program), name], check=True)


def test_stubbs_pc_file_admission_and_mode_priority(tmp_path):
    """Milenko, ChupathingyCE #4090. No retail map data or renderer needed."""
    cc = shutil.which("clang") or shutil.which("cc") or shutil.which("gcc")
    if not cc:
        pytest.skip("no C compiler")
    src = ROOT / "port/linux/src"
    files = (src / "xbox_files.c").read_text()
    platform = (src / "sdl_platform.c").read_text()
    detector = files.index("const char *platform_stubbs_ui_problem(")
    selection = platform.index("static int stubbs_mode_wanted(")
    source = tmp_path / "stubbs.c"
    source.write_text(r"""
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#ifdef _WIN32
#define SDL_strcasecmp _stricmp
#else
#include <strings.h>
#define SDL_strcasecmp strcasecmp
#endif
#define XBOX_MAP_VERSION 5
#define STUBBS_PC_MAPS_WANTED "pc"
#define STUBBS_UI_INVALID "invalid"
#define STUBBS_UI_MISSING "missing"
#define HALO_LAUNCHER 1
static const char *pack, *saved, *args[4];
static int posix_command_line_argument(int i, char *out, size_t size) {
    if (i > 3 || !args[i]) return 0;
    snprintf(out, size, "%s", args[i]);
    return 1;
}
#define config_chosen(key) (saved != NULL)
#define config_string(key) (!strcmp(key, "game.pack_menus") ? pack : saved)
#define getenv(key) pack
static int posix_find_entry_case_insensitive(const char *folder, const char *name, char *out, size_t size) {
    assert(!strcmp(folder, ".") ? !strcmp(name, "maps_stubbs") :
           !strcmp(folder, "./Maps_Stubbs") && !strcmp(name, "ui.map"));
    snprintf(out, size, "%s", !strcmp(name, "ui.map") ? "UI.MAP" : "Maps_Stubbs");
    return 1;
}
""" + files[detector:files.index("\n}\n", detector) + 3] +
        platform[selection:platform.index("\n}\n", selection) + 3] + r"""
int main(void) {
    assert(!stubbs_mode_wanted());
    saved = "Stubbs";
    assert(stubbs_mode_wanted());
    pack = "cex";
    assert(!stubbs_mode_wanted());
    args[1] = "--mode=maps_Stubbs";
    assert(stubbs_mode_wanted());
    pack = "stubbs";
    args[1] = "--mode"; args[2] = "vanilla";
    assert(!stubbs_mode_wanted());
    const char *problem = platform_stubbs_ui_problem(".");
    return !problem ? 0 : !strcmp(problem,"pc") ? 1 : !strcmp(problem,"invalid") ? 2 : 3;
}
""")
    program = tmp_path / "stubbs.exe"
    subprocess.run([cc, "-std=c99", "-o", str(program), str(source)], check=True, timeout=30)
    ui = tmp_path / "Maps_Stubbs/UI.MAP"
    ui.parent.mkdir()

    def check(expected):
        assert subprocess.run([program], cwd=tmp_path, timeout=5).returncode == expected

    check(3)
    data = bytearray(0x1000)
    data[:4] = b"daeh"
    data[4:8] = (5).to_bytes(4, "little")
    data[8:12] = len(data).to_bytes(4, "little")
    ui.write_bytes(data)
    check(1)
    data[0x40:0x43] = b"400"
    data[8:12] = (0x3000).to_bytes(4, "little")
    ui.write_bytes(data)
    check(0)
    for start, value in ((0x40, b"401"), (8, bytes(4)), (4, b"\x07"), (0, b"bad!")):
        changed = data.copy()
        changed[start:start+len(value)] = value
        ui.write_bytes(changed)
        check(2)
    ui.write_bytes(data[:0x40])
    check(2)
    guard = platform[platform.index("const char *stubbs_problem = stubbs_mode_wanted()"):platform.index("platform_maps_folder_check(&maps);")]
    assert "launcher_open_on_maps();" in guard and "exit(EXIT_FAILURE);" in guard
    assert 'platform_stubbs_ui_problem(launcher.root)' in body("static void modes_find(void)\n{")
    assert "mode->problem" in body("static void build_rows(void)")
    assert "platform_stubbs_ui_problem" in body("static void play(void)\n{")


def test_ark_direct_join_accepts_only_server_addresses(tmp_path):
    cc = shutil.which("clang") or shutil.which("cc")
    if not cc:
        pytest.skip("no C compiler")
    source = tmp_path / "join.c"
    source.write_text('#include "direct_address.h"\n' + body(
        "static int ark_join_address(const char *text, char *out, size_t size)") + r"""
int main(void)
{
    char out[DIRECT_ADDRESS_TEXT_SIZE];
    char large[DIRECT_ADDRESS_TEXT_SIZE + 8];
    const char *invalid[] = { "", "unrelated", "halo://join/123", "server:0", "server:65536",
        "::1", "[::1]:2302", "192.0.2.1\nextra", "127.0.0.1:23 --setup", "999.0.0.1", NULL };
    for (int i = 0; invalid[i]; i++)
        if (ark_join_address(invalid[i], out, sizeof(out))) return 1;
    memset(large, ' ', sizeof(large));
    strcpy(large + sizeof(large) - 10, "127.0.0.1");
    if (ark_join_address(large, out, sizeof(out))) return 2;
    if (!ark_join_address(" 192.0.2.1\r\n", out, sizeof(out)) || strcmp(out, "192.0.2.1")) return 3;
    if (!ark_join_address("host.example:2302", out, sizeof(out)) || strcmp(out, "host.example:2302")) return 4;
    if (ark_join_address("host.example:2302", out, 5)) return 5;
    if (!ark_join_address("[::ffff:192.0.2.1]:2302", out, sizeof(out)) || strcmp(out, "192.0.2.1:2302")) return 6;
    if (!ark_join_address("::ffff:c000:201", out, sizeof(out)) || strcmp(out, "192.0.2.1")) return 7;
    if (!ark_join_address("010.009.000.001:00001", out, sizeof(out)) || strcmp(out, "10.9.0.1:1")) return 8;
    if (!ark_join_address("255.255.255.255:65535", out, 22) || strcmp(out, "255.255.255.255:65535")) return 9;
    if (ark_join_address("255.255.255.255:65535", out, 21)) return 10;
    if (ark_join_address("[2001:db8::1]:2302", out, sizeof(out))) return 11;
    if (ark_join_address("host.example..:2302", out, sizeof(out))) return 12;
    if (!ark_join_address("Host.Example.:02302", out, sizeof(out)) || strcmp(out, "host.example.:2302")) return 13;
    return 0;
}
""")
    program = tmp_path / "join.exe"
    subprocess.run([cc, "-std=c99", "-I", str(ROOT / "port/linux/src"), "-o", str(program), str(source)], check=True)
    subprocess.run([str(program)], check=True, timeout=5)


def test_ark_alpha_site_requires_its_own_arena_metadata(tmp_path):
    cc = shutil.which("clang") or shutil.which("cc")
    if not cc:
        pytest.skip("no C compiler")
    source = tmp_path / "mapinfo.c"
    source.write_text(r"""
#include <stdio.h>
#include <string.h>
#include "ark_component.h"
#define PATH_SIZE 1024
#define SDL_IOStream FILE
static FILE *open_metadata(const char *path, const char *mode) {
    return fopen(!strcmp(path, "./info/sc130.mapinfo") ? "sc130.mapinfo" : path, mode);
}
#define SDL_IOFromFile open_metadata
#define SDL_ReadIO(stream, buffer, size) fread(buffer, 1, size, stream)
#define SDL_CloseIO fclose
""" + body("static int ark_alpha_site_info(const char *folder)") + r"""
int main(int argc, char **argv) { return ark_alpha_site_info(argc > 1 ? argv[1] : ".") ? 0 : 1; }
""")
    exe = tmp_path / "mapinfo.exe"
    subprocess.run([cc, "-std=c99", "-I", str(ROOT / "port/linux/src"), "-o", str(exe), str(source)], check=True)
    metadata = tmp_path / "sc130.mapinfo"

    def check(expected):
        assert subprocess.run([str(exe)], cwd=tmp_path, timeout=5).returncode == expected

    check(1)
    data = bytearray(0x98f0)
    data[:4] = b"_blf"
    data[0x30:0x3c] = b"levl\x00\x00\x98\xc0\x00\x03\x00\x01"
    data[0xf44:0xf4c] = b"c_sc130\x00"
    for index in (4, 5):
        row = 0x1160 + index * 0xf10
        data[row:row+4] = bytes([1, 1, 0, index + 1])
    metadata.write_bytes(data)
    check(0)
    metadata.write_bytes(data[:-1])
    check(1)
    for offset, replacement in [(0x3b, 2), (0xf49, ord("2")), (row+1, 0), (row+3, 5)]:
        edited = data.copy()
        edited[offset] = replacement
        metadata.write_bytes(edited)
        check(1)


    # Every active Firefight sibling contributes to Ark's shared BSP mask.
    # A campaign-only row with the same zone must not suppress Alpha Site.
    for index in (0, 8):
        sibling = 0x1160 + index * 0xf10
        for enabled, flags, expected in [(1, 0, 0), (0, 1, 0), (1, 3, 1)]:
            edited = data.copy()
            edited[sibling:sibling+4] = bytes([enabled, flags, 0, 6])
            metadata.write_bytes(edited)
            check(expected)


def test_ark_halo3_reticle_control():
    config = (ROOT / "port/linux/src/port_config.c").read_text()
    for field, values in (("bloom", ("original", "half", "off")), ("exposure", ("auto", "level"))):
        key = f'"launcher.halo3_{field}"'
        assert key + r', _config_string, "\"' + values[0] + r'\"", NULL' in config
        assert key + ', { ' + ', '.join(f'"{v}"' for v in values) + ', NULL }' in config
        rows = body("static void build_rows(void)")
        row = rows.split(f'row_add(_action_setting_key, "H3 + ODST {field.upper()}")')[1].split("row_add(")[0]
        assert key in row and "row->cycles = 1" in row
    assert '!ark_frame_environment(env, ark_games[index].mode, pick)' in body("static void play_ark(int index, int action)")
    assert '"launcher.odst_flat_visor", _config_boolean, "false"' in config
    key = '"launcher.halo3_center_reticle"'
    assert key + ', _config_boolean, "false", NULL' in config
    rows = body("static void build_rows(void)")
    row = rows.index('row_add(_action_setting_key, "HALO 3 RETICLE")')
    assert row < rows.index(key) < rows.index('config_boolean(row->key) ? "CENTERED" : "ORIGINAL"', row)
    launch = body("static void play_ark(int index, int action)")
    assert (launch.index('!ark_join_environment(') <
            launch.index('!ark_reticle_environment(env, ark_games[index].mode, pick)') <
            launch.index('config_boolean("launcher.share_ark_settings")'))


def test_ark_odst_local_lobby_help_is_component_specific():
    find = body("static void modes_find(void)\n{")
    assert "launcher.ark_available = installed && !launcher.ark_missing" in find
    assert "ark_package_check(base, 0, 0, NULL)" in find and "ark_package_check(base, 1, 0, NULL)" in find
    assert "launcher.ark_odst_available = !launcher.ark_missing" in find
    rows = body("static void build_rows(void)")
    title = rows[rows.index("row_add(_action_play_ark,"):rows.index("row_add(_action_ark_mission,")]
    lobby = title[title.index("if (odst && launcher.ark_odst_available)"):title.index("else if (odst)")]
    assert "Offline alpha. Open Campaign." in lobby
    assert "Players 2-4 press A or Start to join, B to leave. Then choose a mission." in lobby
    direct = rows[rows.index("row_add(_action_ark_mission,"):rows.index("row_add(_action_ark_arena,")]
    assert "Offline alpha. Start this mission solo." in direct
    assert "Start with %s local players." in direct


def test_ark_campaign_player_setting_is_direct_only():
    config = (ROOT / "port/linux/src/port_config.c").read_text()
    assert r'"launcher.ark_campaign_players", _config_string, "\"1\"", NULL' in config
    assert r'"launcher.ark_campaign_players", { "1", "2", "3", "4", NULL }, "\"1\""' in config
    rows = body("static void build_rows(void)")
    direct = rows[rows.index("row_add(_action_ark_mission,"):rows.index("row_add(_action_ark_arena,")]
    assert direct.index('launcher.ark_odst_available || (saved_players && strcmp(saved_players, "1"))') < direct.index('"MCC CAMPAIGN PLAYERS"')
    cycle = body("static void cycle(const struct row *row, int step)")
    recovery = cycle[cycle.index('!launcher.ark_odst_available && !strcmp(row->key, "launcher.ark_campaign_players")'):]
    assert recovery.index("config_reset(row->key)") < recovery.index("return;") < recovery.index("settings_key_change(")
    field = direct.split('"MCC CAMPAIGN PLAYERS"', 1)[1]
    assert '"launcher.ark_campaign_players"' in field and "row->cycles = 1" in field
    launch = body("static void play_ark(int index, int action)")
    assert launch.index("ark_campaign_environment(NULL, mission,") < launch.index("ark_mcc_ready(") < launch.index("ark_check_nightly(base, &legacy)")
    assert (launch.index("corrected = 1;") < launch.index("!ark_join_environment(") <
            launch.index("if (mission)") < launch.index('ark_campaign_environment(env, mission,') <
            launch.index("if (campaign_error)") < launch.index("else if (odst && !ark_odst_environment") <
            launch.index("SDL_CreateProcessWithProperties"))


def test_shadowrun_marker(tmp_path):
    cc = shutil.which("clang") or shutil.which("cc")
    if not cc:
        pytest.skip("no C compiler")
    source = tmp_path / "marker.c"
    source.write_text(r"""
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define PATH_SIZE 128
#define SDL_arraysize(a) (sizeof(a)/sizeof((a)[0]))
#define SDL_PATHTYPE_FILE 1
typedef struct { int type, size; } SDL_PathInfo;
static int found;
static int SDL_GetPathInfo(const char *path, SDL_PathInfo *info) {
    info->type = 1;
    info->size = 1;
    if (!strcmp(path,"X:/Ark/assets_shadowrun/maps/ui.map")) info->type = found==1;
    else if (!strcmp(path,"X:/Ark/assets_shadowrun_2005/maps/ui.map")) info->size = found==2;
    else if (!strcmp(path,"X:/Ark/assets_shadowrun_r6/maps/ui.map")) return found==3;
    else assert(0);
    return 1;
}
""" + body("const char *ark_shadowrun_marker(const char *base)") + r"""
int main(void) {
    char long_path[PATH_SIZE+1];
    memset(long_path,'z',PATH_SIZE);
    long_path[PATH_SIZE]=0;
    assert(!ark_shadowrun_marker(NULL) && !ark_shadowrun_marker("") && !ark_shadowrun_marker(long_path));
    assert(!ark_shadowrun_marker("X:/"));
    const char *expected[]={"", "Ark/assets_shadowrun/maps/ui.map",
        "Ark/assets_shadowrun_2005/maps/ui.map", "Ark/assets_shadowrun_r6/maps/ui.map"};
    for (found=1;found<=3;found++)
        assert(!strcmp(ark_shadowrun_marker("X:/"),expected[found]));
    return 0;
}
""")
    exe = tmp_path / "marker.exe"
    subprocess.run([cc, str(source), "-o", str(exe)], check=True, timeout=20)
    subprocess.run([str(exe)], check=True, timeout=5)


def test_ark_odst_filters_starts_and_keeps_campaign_clean(tmp_path):
    cc = shutil.which("clang") or shutil.which("cc")
    if not cc:
        pytest.skip("no C compiler")
    from test_ark_firefight import patched_function

    patch = "0008-local-difficulty.patch"
    _, select = patched_function(patch, "static short odst_difficulty(")
    _, direct = patched_function(patch, "void h3_menu_direct_campaign_players(")
    _, levels = patched_function("0007-campaign-restart.patch", "boolean h3_menu_odst_campaign_file(char const *mission)\n{")
    source = tmp_path / "arena.c"
    source.write_text(r"""
#include <stdbool.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "ark_component.h"
#define SDL_arraysize(a) (sizeof(a)/sizeof((a)[0]))
static const char *picture, *lives, *bloom, *exposure, *difficulty;
static const char *config_string(const char *key) {
    if (!strcmp(key, "launcher.ark_local_difficulty")) return difficulty;
    if (!strcmp(key, "launcher.halo3_picture")) return picture;
    if (!strcmp(key, "launcher.halo3_bloom")) return bloom;
    if (!strcmp(key, "launcher.halo3_exposure")) return exposure;
    assert(!strcmp(key, "launcher.odst_firefight_lives"));
    return lives;
}
static int center, flat;
static int config_boolean(const char *key) {
    if (!strcmp(key, "launcher.odst_flat_visor")) return flat;
    assert(!strcmp(key, "launcher.halo3_center_reticle"));
    return center;
}
static const char *keys[] = {
    "HALO_H3_START_MISSION", "HALO_H3_INSERTION", "HALO_H3_SURVIVAL", "HALO_H3_SURVIVAL_LIVES",
    "HALO_ODST_START", "HALO_H3_ALL_STARTS", "HALO_H3_BSP", "HALO_DEDICATED", "HALO_H3_ODST",
    "HALO_H3_RETICLE", "HALO_H3_HUD_WARP", "HALO_CONNECT", "HALO_H3_COOP_PLAYERS", "HALO_H2_COOP_PLAYERS",
    "HALO_H3_FRAME_BLOOM", "HALO_H3_BLOOM_SCALE", "HALO_H3_FRAME_AUTO", "HALO_H3_LOCAL_DIFFICULTY",
    "HALO_H2_BETA_MENU", "HALO_H2_CAMPAIGN", "HALO_H2_PHYSICS_ENGINE", "HALO_H3_MENUS", "HALO_NETWORK_TEST",
    "HALO_TEST_COMMANDS", "HALO_TEST_COMMANDS_FRONT_END", "HALO_TEST_FRONT_END",
    "HALO_TEST_INPUT", "HALO_TEST_PAD", "HALO_TEST_SLOW_IO",
    "HALO_TEST_H2_MENU", "HALO_TEST_H2_PAUSE", "HALO_TEST_H3_MENU",
    "HALO_TEST_H3_PAUSE", "HALO_TEST_H3_MENU_STEP_MS", "HALO_TEST_H3_INVITE_AGAIN",
    "HALO_TEST_H3_PASSWORD", "HALO_TEST_H2_BUILD_SECONDS", "HALO_TEST_BUILD_FILE_PROBE",
    "HALO_TEST_HIT_AREA", "HALO_H3_RUN", "HALO_H3_RUN_CHAIN",
    "HALO_H3_RUN_CINEMATICS", "HALO_H3_RUN_DEVICES", "HALO_H3_RUN_EMPTY_END",
    "HALO_H3_RUN_HOLD", "HALO_H3_RUN_PASSIVE", "HALO_H3_RUN_SHOTS",
    "HALO_H3_RUN_VEHICLES",
    "HALO_H2_RUN", "HALO_H2_RUN_SHOTS", "HALO_H2_TEST_EMBLEMS",
    "HALO_H2_AI_TEST_PLACE", "HALO_H2_AI_TEST_KILL", "HALO_H2_AI_TEST_GOTO",
    "HALO_H2_AI_TEST_CAMERA", "HALO_H2_AI_TEST_CAMERA_FAR", "HALO_H2_AI_TEST_CAMERA_SQUAD",
    "HALO_H2_AI_MELEE_TEST", "HALO_H2_AI_MELEE_TEST_EVERY", "HALO_H2_AI_MELEE_TEST_REFILL",
    "HALO_H2_BOARD_TEST", "HALO_H2_BOARD_TEST_BOARDER", "HALO_H2_BOARD_TEST_VEHICLE",
    "HALO_H2_OBJECTIVE_TEST", "HALO_H2_OBJECTIVE_TEST_KILL", "HALO_H2_OBJECTIVE_TEST_PLAYER",
    "HALO_H2_OBJECTIVE_TEST_CONTEST", "HALO_H2_DUAL_WIELD_TEST", "HALO_H2_DUAL_WIELD_TEST_LEFT",
    "HALO_H2_TEST_HEAD_SHOT", "HALO_H2_TEST_HIDE", "HALO_H2_TEST_HIT",
    "HALO_H2_TEST_KILL_ALL", "HALO_H2_TEST_KINDS", "HALO_H2_TEST_OBJECTIVES",
    "HALO_H2_TEST_PLAYER_COUNT", "HALO_H2_TEST_STICK", "HALO_H2_TEST_TIME_LIMIT",
    "HALO_H3_TEST_DEVICE", "HALO_H3_TEST_DIE", "HALO_H3_TEST_DROPSHIP_LOOK",
    "HALO_H3_TEST_GIANT_REVERT", "HALO_H3_TEST_JOIN", "HALO_H3_TEST_LAPSE",
    "HALO_H2_CINEMATIC_TEST", "HALO_H2_NO_DEFAULT_PROFILE", "HALO_H3_NO_PROFILES",
    "HALO_H3_START_PROFILE", "HALO_H3_SPAWN_PROFILE", "HALO_H3_MP_START_PROFILE",
    "HALO_H3_START_WEAPON_AT_PLAYER", "HALO_H3_START_GRENADES", "HALO_H3_COOP_SEATS",
    "HALO_H3_SEAT_TEST_ANY", "HALO_H3_FX_TEST_FIRE", "HALO_H3_FX_TEST_IMPACT", "HALO_H3_FX_TEST_PROJECTILE",
    "HALO_H3_TEST_PLACE", "HALO_H3_TEST_PROFILE", "HALO_H3_TEST_TOUR",
    "HALO_H3_NEXT_MISSION", "HALO_H3_NEXT_STOP_PARTS", "HALO_ARK_SHARED_AUDIO",
    "HALO_H2_NO_CHECKPOINT_SAVE", "HALO_H3_CHECKPOINTS",
    "HALO_H3_SCRIPT_KILL_PLAYER", "HALO_H3_SURVIVAL_ADVANCE",
    "HALO_H2_GLASS_TEST_BREAK", "HALO_H2_LOAD_TAGS_TEST",
    "HALO_H2_BUILD_STAMP_TEST", "HALO_H3_HOST_MIGRATION_TEST_START", "HALO_H2_NO_VEHICLES",
    "HALO_RESOLUTION", "HALO_RESOLUTION_SCALING", "HALO_ANISOTROPIC_FILTERING", "HALO_ANTI_ALIASING", "HALO_H3_SKY_ARGB"
};
typedef struct { char values[SDL_arraysize(keys)][32]; const char *fail; } SDL_Environment;
static char *slot(SDL_Environment *env, const char *key) {
    for (int i = 0; i < (int)SDL_arraysize(keys); ++i) if (!strcmp(key, keys[i])) return env->values[i];
    return NULL;
}
static const char *SDL_GetEnvironmentVariable(SDL_Environment *env, const char *key) {
    char *v = slot(env, key);
    return v && *v ? v : NULL;
}
static int SDL_SetEnvironmentVariable(SDL_Environment *env, const char *key, const char *value, bool overwrite) {
    if (env->fail && !strcmp(env->fail, key)) return 0;
    assert(overwrite && slot(env, key) && strlen(value) < 32);
    strcpy(slot(env, key), value);
    return 1;
}
static int SDL_UnsetEnvironmentVariable(SDL_Environment *env, const char *key) {
    return SDL_SetEnvironmentVariable(env, key, "", true);
}
""" + body("static int ark_join_environment(SDL_Environment *env, const char *address)") +
        body("static int ark_local_difficulty_environment(") +
        body("static int ark_frame_environment(SDL_Environment *env, const char *title, int pick)") +
        body("static int ark_reticle_environment(SDL_Environment *env, const char *title, int pick)") +
        body("static const struct ark_mission *ark_campaign_mission(const char *mode, int selection)") +
        body("static const char *ark_campaign_environment(") +
        body("static int ark_odst_environment(SDL_Environment *env, int arena)") + r"""
/* Run the patched Ark consumer against the actual launcher output.
   Use the launcher lists as fixtures, not a test of installed map assets. */
#include <stdlib.h>
typedef int boolean;
enum { NONE=-1, TRUE=1, FALSE=0, _game_difficulty_level_normal=1 };
static SDL_Environment *child;
static int is_odst, applied, joined;
#define getenv(key) SDL_GetEnvironmentVariable(child,key)
#define halo3odst_mode_active() is_odst
#define BASIC_ODST_ARENAS ARK_ODST_ARENA_COUNT
#define basic_odst_arenas ark_odst_arenas
#define BASIC_ODST_LEVELS ARK_ODST_MISSION_COUNT
#define basic_odst_levels ark_odst_missions
#define file id
static void main_set_difficulty(short d) { applied=d; }
static void h3_coop_lobby_start(void) { ++joined; }
static int h3_coop_campaign_level(const char *id) {
    for(int i=0;i<ARK_H3_MISSION_COUNT;i++) if(!strcmp(ark_h3_missions[i].id,id)) return 1;
    return 0;
}
""" + levels + select + direct + r"""
#undef file
#undef getenv
static void consume(SDL_Environment *env,int odst,int expected,int split) {
    const char *level=slot(env,"HALO_H3_LOCAL_DIFFICULTY");
    assert(expected<0 ? !*level : level[0]=='0'+expected && !level[1]);
    child=env; is_odst=odst; applied=-1; joined=0;
    h3_menu_direct_campaign_players(SDL_GetEnvironmentVariable(env,"HALO_H3_START_MISSION"));
    assert(applied==expected && joined==split);
}
int main(int argc, char **argv) {
    SDL_Environment env = {0};
    for (int i = 0; i < (int)SDL_arraysize(keys) - 5; i++) strcpy(env.values[i], "stale");
    assert(ark_join_environment(&env, NULL));
    assert(!*slot(&env, "HALO_NETWORK_TEST"));
    const char *build_flags[] = {
        "HALO_TEST_COMMANDS", "HALO_TEST_COMMANDS_FRONT_END", "HALO_TEST_FRONT_END",
        "HALO_TEST_INPUT", "HALO_TEST_PAD", "HALO_TEST_SLOW_IO",
        "HALO_TEST_H2_MENU", "HALO_TEST_H2_PAUSE", "HALO_TEST_H3_MENU",
        "HALO_TEST_H3_PAUSE", "HALO_TEST_H3_MENU_STEP_MS", "HALO_TEST_H3_INVITE_AGAIN",
        "HALO_TEST_H3_PASSWORD", "HALO_TEST_H2_BUILD_SECONDS", "HALO_TEST_BUILD_FILE_PROBE",
        "HALO_TEST_HIT_AREA", "HALO_H3_RUN", "HALO_H3_RUN_CHAIN",
        "HALO_H3_RUN_CINEMATICS", "HALO_H3_RUN_DEVICES", "HALO_H3_RUN_EMPTY_END",
        "HALO_H3_RUN_HOLD", "HALO_H3_RUN_PASSIVE", "HALO_H3_RUN_SHOTS",
        "HALO_H3_RUN_VEHICLES",
        "HALO_H2_RUN", "HALO_H2_RUN_SHOTS", "HALO_H2_TEST_EMBLEMS",
        "HALO_H2_AI_TEST_PLACE", "HALO_H2_AI_TEST_KILL", "HALO_H2_AI_TEST_GOTO",
        "HALO_H2_AI_TEST_CAMERA", "HALO_H2_AI_TEST_CAMERA_FAR", "HALO_H2_AI_TEST_CAMERA_SQUAD",
        "HALO_H2_AI_MELEE_TEST", "HALO_H2_AI_MELEE_TEST_EVERY", "HALO_H2_AI_MELEE_TEST_REFILL",
        "HALO_H2_BOARD_TEST", "HALO_H2_BOARD_TEST_BOARDER", "HALO_H2_BOARD_TEST_VEHICLE",
        "HALO_H2_OBJECTIVE_TEST", "HALO_H2_OBJECTIVE_TEST_KILL", "HALO_H2_OBJECTIVE_TEST_PLAYER",
        "HALO_H2_OBJECTIVE_TEST_CONTEST", "HALO_H2_DUAL_WIELD_TEST", "HALO_H2_DUAL_WIELD_TEST_LEFT",
        "HALO_H2_TEST_HEAD_SHOT", "HALO_H2_TEST_HIDE", "HALO_H2_TEST_HIT",
        "HALO_H2_TEST_KILL_ALL", "HALO_H2_TEST_KINDS", "HALO_H2_TEST_OBJECTIVES",
        "HALO_H2_TEST_PLAYER_COUNT", "HALO_H2_TEST_STICK", "HALO_H2_TEST_TIME_LIMIT",
        "HALO_H3_TEST_DEVICE", "HALO_H3_TEST_DIE", "HALO_H3_TEST_DROPSHIP_LOOK",
        "HALO_H3_TEST_GIANT_REVERT", "HALO_H3_TEST_JOIN", "HALO_H3_TEST_LAPSE",
        "HALO_H2_CINEMATIC_TEST", "HALO_H2_NO_DEFAULT_PROFILE", "HALO_H3_NO_PROFILES",
        "HALO_H3_START_PROFILE", "HALO_H3_SPAWN_PROFILE", "HALO_H3_MP_START_PROFILE",
        "HALO_H3_START_WEAPON_AT_PLAYER", "HALO_H3_START_GRENADES", "HALO_H3_COOP_SEATS",
        "HALO_H3_SEAT_TEST_ANY", "HALO_H3_FX_TEST_FIRE", "HALO_H3_FX_TEST_IMPACT", "HALO_H3_FX_TEST_PROJECTILE",
        "HALO_H3_TEST_PLACE", "HALO_H3_TEST_PROFILE", "HALO_H3_TEST_TOUR",
        "HALO_H3_NEXT_MISSION", "HALO_H3_NEXT_STOP_PARTS", "HALO_ARK_SHARED_AUDIO",
        "HALO_H2_NO_CHECKPOINT_SAVE", "HALO_H3_CHECKPOINTS",
        "HALO_H3_SCRIPT_KILL_PLAYER", "HALO_H3_SURVIVAL_ADVANCE",
        "HALO_H2_GLASS_TEST_BREAK", "HALO_H2_LOAD_TAGS_TEST",
        "HALO_H2_NO_VEHICLES", "HALO_NETWORK_TEST", "HALO_H2_BUILD_STAMP_TEST", "HALO_H3_HOST_MIGRATION_TEST_START", "HALO_H2_BETA_MENU", "HALO_H2_CAMPAIGN", "HALO_H2_PHYSICS_ENGINE", "HALO_H3_MENUS"};
    for (int i = 0; i < (int)SDL_arraysize(build_flags); ++i) {
        env.fail = build_flags[i];
        strcpy(slot(&env, env.fail), "stale");
        assert(!ark_join_environment(&env, "127.0.0.1:2302"));
        assert(!*slot(&env, "HALO_CONNECT"));
        env.fail = NULL;
        assert(ark_join_environment(&env, NULL) && !*slot(&env, build_flags[i]));
    }
    assert(ark_odst_environment(&env, -1));
    for (int i = 0; i < (int)SDL_arraysize(keys); i++) assert(!strcmp(env.values[i], i == 3 ? "7" : ""));
    const char *names[] = {"easy","normal","heroic","legendary",NULL,"invalid"};
    for (int level=0;level<6;++level) {
        difficulty=names[level];
        for (int patch=7;patch<=8;++patch)
        for (int offline=0;offline<=1;++offline)
        for (int i=-1;i<(offline ? ARK_ODST_MISSION_COUNT : ARK_H3_MISSION_COUNT);++i) {
            const struct ark_mission *m = i<0 ? NULL : offline ? &ark_odst_missions[i] : &ark_h3_missions[i];
            int apply = m ? strcmp(m->id,"005_intro") && strcmp(m->id,"130_epilogue") : offline;
            assert(ark_join_environment(&env,NULL));
            assert(ark_local_difficulty_environment(&env,patch,offline,m));
            const char *v=slot(&env,"HALO_H3_LOCAL_DIFFICULTY");
            if (patch<8 || !apply) assert(!*v);
            else assert(!v[1] && *v=='0'+(level<4 ? level : 1));
        }
    }
    /* A new process per difficulty keeps Ark's menu-local static defaults intact. */
    assert(argc==2);
    int d=atoi(argv[1]);
    difficulty=names[d];
    for(int a=0;a<ARK_ODST_ARENA_COUNT;a++) {
        assert(ark_join_environment(&env,NULL));
        assert(ark_local_difficulty_environment(&env,8,1,NULL));
        assert(ark_odst_environment(&env,a));
        consume(&env,1,d,0);
        /* Switch to the same scenario in campaign, including both sc130 starts. */
        int match=0;
        for(int j=0;j<ARK_ODST_MISSION_COUNT;j++) {
            const struct ark_mission *m=&ark_odst_missions[j];
            if(strcmp(m->id,ark_odst_arenas[a].id)) continue;
            ++match;
            assert(ark_join_environment(&env,NULL));
            assert(ark_local_difficulty_environment(&env,8,1,m));
            assert(!ark_campaign_environment(&env,m,"2",1,0,1));
            assert(!*slot(&env,"HALO_H3_INSERTION") && !*slot(&env,"HALO_H3_SURVIVAL_LIVES"));
            consume(&env,1,d,1);
        }
        assert(match==1);
    }
    for(int title=1;title>=0;title--)
    for(int i=0;i<(title ? ARK_ODST_MISSION_COUNT : ARK_H3_MISSION_COUNT);i++)
    for(int n=1;n<=4;n++) {
        const struct ark_mission *m=title ? &ark_odst_missions[i] : &ark_h3_missions[i];
        if(n>ark_mission_local_limit(m)) continue;
        char count[2]={'0'+n,0};
        assert(ark_join_environment(&env,NULL));
        assert(ark_local_difficulty_environment(&env,8,title,m));
        assert(!ark_campaign_environment(&env,m,count,title,!title,1));
        assert(!*slot(&env,"HALO_H3_SURVIVAL") && !*slot(&env,"HALO_H3_INSERTION"));
        assert(!strcmp(slot(&env,"HALO_H3_START_MISSION"),m->id));
        assert(!strcmp(slot(&env,"HALO_H3_COOP_PLAYERS"),n>1 ? count : ""));
        consume(&env,title,ark_mission_playable(m) ? d : -1,n>1);
    }
    env.fail="HALO_H3_LOCAL_DIFFICULTY";
    assert(!ark_local_difficulty_environment(&env,8,1,0));
    env.fail=NULL;
    assert(ark_join_environment(&env,NULL));
    env.fail = "HALO_H3_COOP_PLAYERS";
    strcpy(slot(&env, env.fail), "4");
    assert(!ark_join_environment(&env, NULL));
    env.fail = NULL;
    assert(ark_join_environment(&env, NULL) && !*slot(&env, "HALO_H3_COOP_PLAYERS"));
    lives = "0";
    for (int i = 0; i < ARK_ODST_ARENA_COUNT; i++) {
        assert(ark_odst_environment(&env, i));
        assert(!strcmp(env.values[0], ark_odst_arenas[i].id));
        assert(!strcmp(env.values[1], (char[2]){'0' + ark_odst_arenas[i].start, 0}));
        assert(!strcmp(env.values[2], "1") && !strcmp(env.values[3], "0"));
    }
    assert(!ark_odst_environment(&env, ARK_ODST_ARENA_COUNT));
    /* The same scenario can host a mission or either of two arenas. */
    assert(ark_odst_environment(&env, 4) && !strcmp(env.values[1], "5"));
    assert(ark_join_environment(&env, NULL));
    const struct ark_mission *mission = ark_campaign_mission("halo3odst", 3);
    assert(mission && !strcmp(mission->id, "sc130"));
    assert(ark_mission_requires_companion(mission));
    assert(!ark_alpha_site(3) && ark_alpha_site(4));
    assert(strstr(ark_campaign_environment(NULL, mission, "1", 1, 0, 0), "companion"));
    assert(!ark_campaign_environment(&env, mission, "1", 1, 0, 1));
    assert(!strcmp(env.values[0], "sc130"));
    for (int i = 1; i < (int)SDL_arraysize(keys); i++) assert(!env.values[i][0]);
    /* Reuse the same environment for campaign, Firefight and join.
       An inherited count must never leak into the next launch. */
    const char *players = "HALO_H3_COOP_PLAYERS";
    for (int odst = 0; odst <= 1; ++odst)
    for (int i = 0; i < (odst ? ARK_ODST_MISSION_COUNT : ARK_H3_MISSION_COUNT); ++i)
    for (int preview = 0; preview <= 1; ++preview)
    for (int patched = 0; patched <= 1; ++patched)
    for (int count = 1; count <= 4; ++count) {
        const struct ark_mission *m = ark_campaign_mission(odst ? "halo3odst" : "halo3", i);
        char number[2] = { '0' + count, 0 };
        int scene = !strcmp(m->id, "005_intro") || !strcmp(m->id, "130_epilogue");
        int allowed = count == 1 || (patched && (odst || preview) && !scene);
        if (odst && !patched && !strcmp(m->id, "sc130")) allowed = 0;
        if (!odst && preview && !patched) allowed = 0;
        strcpy(slot(&env, players), "4");
        assert(ark_join_environment(&env, NULL));
        const char *help = ark_campaign_environment(NULL, m, number, odst, preview, patched);
        const char *error = ark_campaign_environment(&env, m, number, odst, preview, patched);
        assert(allowed ? !help && !error : help && error && *error && !strcmp(help, error));
        if (!odst && preview && !patched)
            assert(strstr(help, "Nightly") && strstr(help, "solo"));
        assert(!strcmp(env.values[0], allowed ? m->id : ""));
        assert(!strcmp(slot(&env, players), allowed && count > 1 ? number : ""));
    }
    assert(ark_join_environment(&env, NULL));
    assert(ark_campaign_environment(&env, mission, "22", 1, 0, 1));
    assert(ark_campaign_environment(&env, mission, "5", 1, 0, 1));
    assert(ark_campaign_environment(&env, mission, "0", 1, 0, 1));
    assert(!env.values[0][0] && !slot(&env, players)[0]);
    env.fail = players;
    assert(ark_campaign_environment(&env, mission, "2", 1, 0, 1));
    env.fail = NULL;
    assert(ark_join_environment(&env, NULL));
    assert(!ark_campaign_environment(&env, mission, "4", 1, 0, 1));
    assert(ark_join_environment(&env, NULL) && ark_odst_environment(&env, 4));
    assert(!slot(&env, players)[0]);
    assert(ark_join_environment(&env, NULL));
    assert(!ark_campaign_environment(&env, mission, "3", 1, 0, 1));
    assert(ark_join_environment(&env, "127.0.0.1:2302"));
    assert(!slot(&env, players)[0] && !env.values[0][0]);
    for (int i = 0; i < ARK_ODST_MISSION_COUNT; i++)
        assert(ark_campaign_mission("halo3odst", i) == &ark_odst_missions[i]);
    for (int i = 0; i < ARK_H3_MISSION_COUNT; i++)
        assert(ark_campaign_mission("halo3", i) == &ark_h3_missions[i]);
    assert(!ark_campaign_mission("halo3odst", ARK_ODST_MISSION_COUNT));
    assert(!ark_campaign_mission("halo3", ARK_H3_MISSION_COUNT));
    assert(!ark_campaign_mission("halo3odst", -1));
    assert(!ark_campaign_mission("halo2", 0));
    /* Start with a stale inherited override on each launch. Cover Auto,
       MCC, disc, setup and direct join, including unrelated titles. */
    const char *reticle = "HALO_H3_RETICLE", *warp = "HALO_H3_HUD_WARP";
    for (int i = 0; i < ARK_GAME_COUNT; i++) {
        const char *title = ark_games[i].mode;
        for (int pick = 0; pick <= (ark_games[i].disc ? 3 : 0); pick++) {
            const char *mode = pick == 1 ? ark_games[i].mcc : pick == 2 ? ark_games[i].disc : title;
            int h3 = !strcmp(mode, "halo3") || !strcmp(mode, "halo3_mcc") ||
                     !strcmp(mode, "halo3_xbox360");
            int odst = !strcmp(mode, "halo3odst");
            const char *glow[] = {"original", "half", "off", NULL, "bad"};
            const char *light[] = {"auto", "level", NULL, "bad"};
            for (int g=0; g<5; ++g) for (int l=0; l<4; ++l) {
                bloom=glow[g]; exposure=light[l];
                int apply = pick != 3 && (h3 || odst);
                assert(ark_join_environment(&env, NULL));
                assert(ark_frame_environment(&env, title, pick));
                assert(!strcmp(slot(&env,"HALO_H3_FRAME_BLOOM"), !apply ? "" : g==2 ? "0" : "1"));
                assert(!strcmp(slot(&env,"HALO_H3_BLOOM_SCALE"), !apply ? "" : g==1 ? "0.5" : "1"));
                assert(!strcmp(slot(&env,"HALO_H3_FRAME_AUTO"), !apply ? "" : l==1 ? "0" : "1"));
            }
            for (flat = 0; flat <= 1; flat++)
            for (center = 0; center <= 1; center++) {
                const char *address = ark_games[i].join_label && pick != 3 ? "127.0.0.1:2302" : NULL;
                strcpy(slot(&env, reticle), "0.7");
                strcpy(slot(&env, warp), "0");
                assert(ark_join_environment(&env, address));
                assert(ark_reticle_environment(&env, title, pick));
                assert(!strcmp(slot(&env, reticle), pick != 3 && ((center && h3) || (flat && odst)) ? "0" : ""));
                assert(!strcmp(slot(&env, warp), flat && odst && pick != 3 ? "0" : ""));
                assert(!strcmp(slot(&env, "HALO_CONNECT"), address ? address : ""));
            }
        }
    }
    picture = "native";
    assert(ark_frame_environment(&env,"halo3",1));
    assert(!strcmp(slot(&env,"HALO_ANTI_ALIASING"),"smaa"));
    assert(!strcmp(slot(&env,"HALO_RESOLUTION_SCALING"),"native"));
    assert(!strcmp(slot(&env,"HALO_ANISOTROPIC_FILTERING"),"16"));
    assert(!*slot(&env,"HALO_H3_SKY_ARGB"));
    picture = "super";
    assert(ark_frame_environment(&env,"halo2",1));
    assert(ark_frame_environment(&env,"halo3",3));
    assert(!strcmp(slot(&env,"HALO_ANTI_ALIASING"),"smaa"));
    assert(ark_frame_environment(&env,"halo3odst",0));
    assert(!strcmp(slot(&env,"HALO_ANTI_ALIASING"),"ssaa2x"));
    assert(!strcmp(slot(&env,"HALO_H3_SKY_ARGB"),"1"));
    env = (SDL_Environment){0};
    picture = "classic";
    assert(ark_frame_environment(&env,"halo3",1));
    assert(!*slot(&env,"HALO_ANTI_ALIASING") && !*slot(&env,"HALO_H3_SKY_ARGB"));
    env.fail = "HALO_H3_BLOOM_SCALE";
    assert(!ark_frame_environment(&env,"halo3",1));
    center = flat = 1;
    env.fail = warp;
    assert(!ark_reticle_environment(&env, "halo3odst", 0));
    env.fail = reticle;
    assert(!ark_reticle_environment(&env, "halo3odst", 0));
    assert(!ark_reticle_environment(&env, "halo3", 2));
    strcpy(slot(&env, reticle), "0.7");
    assert(!ark_join_environment(&env, NULL));
    env.fail = NULL;
    lives = "11";
    assert(ark_odst_environment(&env, 0) && !strcmp(env.values[3], "7"));
    lives = "10";
    assert(ark_odst_environment(&env, 0) && !strcmp(env.values[3], "10"));
    for (int i = 0; i < 4; i++) {
        env.fail = keys[i];
        assert(!ark_odst_environment(&env, 0));
        strcpy(env.values[i], "stale");
        assert(!ark_join_environment(&env, NULL));
    }
}
""")
    program = tmp_path / "arena.exe"
    subprocess.run([cc, "-std=c99", "-I", str(ROOT / "port/linux/src"),
                    "-o", str(program), str(source)], check=True)
    for difficulty in range(4):
        subprocess.run([str(program), str(difficulty)], check=True, timeout=5)


def test_odst_child_stays_offline(tmp_path):
    cc = shutil.which("clang") or shutil.which("cc")
    if not cc:
        pytest.skip("no C compiler")
    source = tmp_path / "offline.c"
    source.write_text(r"""
#include <assert.h>
#include <stdbool.h>
#include <string.h>
#define SDL_arraysize(a) (sizeof(a)/sizeof((a)[0]))
typedef struct { bool reject; int online, discovery, update, clipboard; } SDL_Environment;
static bool SDL_SetEnvironmentVariable(SDL_Environment *env, const char *key, const char *value, bool overwrite) {
    assert(overwrite);
    if (env->reject) return false;
    if (!strcmp(key, "HALO_NET_JOIN_FROM_CLIPBOARD")) {
        env->clipboard++;
        return !strcmp(value, "never");
    }
    if (!strcmp(key, "HALO_NET_ONLINE")) env->online++;
    if (!strcmp(key, "HALO_NET_LIST_GAMES")) env->discovery++;
    if (!strcmp(key, "HALO_UPDATE_AUTO")) env->update++;
    return !strcmp(value, "false");
}
""" + body("static int ark_offline_environment(SDL_Environment *env)") + r"""
int main(void) {
    SDL_Environment env = {0};
    assert(ark_offline_environment(&env));
    assert(env.online && env.discovery && env.update && env.clipboard);
    env.reject = true;
    assert(!ark_offline_environment(&env));

}
""")
    exe = tmp_path / "offline.exe"
    subprocess.run([cc, "-std=c99", str(source), "-o", str(exe)], check=True, timeout=30)
    subprocess.run([exe], check=True, timeout=5)


def test_ark_this_pc_is_private_and_preserves_clipboard():
    launch = body("static void play_ark(int index, int action)")
    assert 'int local_join = action == _action_ark_local_join;' in launch
    assert 'int joining = action == _action_ark_join || local_join;' in launch
    assert 'local_join ? SDL_strdup("127.0.0.1:5150") : SDL_GetClipboardText()' in launch
    assert 'ark_join_address(text, address, sizeof(address))' in launch
    assert 'ark_join_environment(env, joining ? address : NULL)' in launch
    assert 'if ((odst || local_join) && !ark_offline_environment(env))' in launch
    assert 'SDL_SetClipboardText' not in launch


def test_ark_preview_controls_and_isolation():
    config = (ROOT / "port/linux/src/port_config.c").read_text()
    rows = body("static void build_rows(void)")
    choices = rows[rows.index("if (launcher.ark_odst_available || preview)"):rows.index('"HALO 2 LEVELS"')]
    for label, key in (("HALO 2 + 3 BUILD", "ark_preview"), ("HALO 2 VEHICLE PHYSICS", "halo2_rukus"),
                       ("HALO 3 MENUS", "halo3_basic_menus")):
        assert f'"launcher.{key}", _config_boolean, "false"' in config
        row = choices.split(f'row_add(_action_setting_key, "{label}")', 1)[1].split("row_add(", 1)[0]
        assert f'"launcher.{key}"' in row and "row->cycles = 1" in row
    assert choices.index("if (preview && launcher.ark_odst_available)") < choices.index('"HALO 2 VEHICLE PHYSICS"') < choices.index(
        '"HALO 3 MENUS"') < choices.index("else if (!preview)") < choices.index('"HALO 2 EXPANDED MENU"')

    launch = body("static void play_ark(int index, int action)")
    gate = launch[launch.index("preview = ark_preview_enabled(ark_games[index].mode, pick);"):launch.index("if (joining)")]
    checks = body("static const char *ark_package_check(const char *base, int companion, int verify, int *legacy)\n{")
    assert "return ark_package_check(base, companion, 1, NULL);" in body("const char *ark_package_problem(")
    assert "info.type != SDL_PATHTYPE_FILE || !info.size" in checks
    assert '"%s/" ARK_ODST_EXE' in gate and '"Ark/odst/THIRD-PARTY-NOTICES.txt"' in checks
    assert "ark_file_matches(path, files[i].sha)" in checks
    for pin in ("ARK_EXE_SHA256", "ARK_SDL_SHA256", "ARK_LICENSE_SHA256", "ARK_NOTICES_SHA256",
                "ARK_ODST_SHA256", "ARK_ODST_NOTICES_SHA256"):
        assert pin in checks
    assert "int companion_present = ark_companion_present(base);" in gate
    changed = gate.index("if (companion_present != launcher.ark_odst_available)")
    verified = gate.index("ark_package_problem(base, 1)")
    assert "return;" in gate[changed:verified] and "Restart Forerunner" in gate[changed:verified]
    assert gate.index("ark_package_problem(base, 1)") < gate.index("if (package_error)")
    for guard in ("if (package_error)", "else if (preview)"):
        assert "return;" in gate[gate.index(guard):].split("}", 1)[0]
    for field, leaf in (("DATA_ROOT", ""), ("LOG_ROOT", ""), ("CONFIG_FILE", "config.toml"),
                        ("SAVE_ROOT", "saves"), ("CACHE_ROOT", "cache")):
        assert f'{{ "HALO_{field}", "{leaf}" }}' in launch
    paths = launch[launch.index('if (preview && strcmp(paths[i].variable, "HALO_DATA_ROOT"))'):]
    assert '"%s/preview/%s/%s", root, ark_games[index].mode, file' in paths
    assert 'if (!is_directory(path))' in paths
    assert 'SDL_SetEnvironmentVariable(env, "HALO_CONFIG_PATH", path, true)' in paths
    assert "if (preview && !ark_preview_environment(env, ark_games[index].mode))" in paths


def test_ark_child_profile_paths(tmp_path):
    cc = shutil.which("clang") or shutil.which("cc")
    if not cc:
        pytest.skip("no C compiler")
    launch = body("static void play_ark(int index, int action)\n{")
    paths = launch[launch.index("static const struct"):launch.index("if (index < 0")]
    loop = launch[launch.index("for (i = 0; i < (int)SDL_arraysize(paths);"):launch.index("if (!ark_local_difficulty_environment")]
    source = tmp_path / "profile.c"
    source.write_text(r"""
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#define SDL_arraysize(a) (sizeof(a)/sizeof(*(a)))
#define set_status(...) ((void)0)
#define SDL_DestroyEnvironment(e) ((void)0)
#define SDL_DestroyProperties(p) ((void)0)
static int created, writes, fail, ready;
static char values[6][256];
static void make_directories(const char *p) {
    assert(!strstr(p,"config.toml"));
    created++;
}
static int is_directory(const char *p) { return created != fail; }
static int SDL_SetEnvironmentVariable(int env,const char *key,const char *p,bool overwrite) {
    const char *keys[]={"HALO_DATA_ROOT","HALO_SAVE_ROOT","HALO_CONFIG_FILE",
                        "HALO_CONFIG_PATH","HALO_LOG_ROOT","HALO_CACHE_ROOT"};
    assert(writes<6 && !strcmp(key,keys[writes]) && strlen(p)<256);
    strcpy(values[writes++],p);
    return 1;
}
static void prepare(int preview,int corrected,int stable,const char *mode) {
    struct { const char *mode; } ark_games[]={{mode}};
    int i,index=0,env=0;
    char path[256], root[]="D:/Game Files/Ark";
    created=writes=ready=0;
""" + paths + loop + r"""
    ready=1;
done: return;
}
int main(void) {
    const char *modes[]={"halo2","halo3","halo3odst","halo2","halo3","halo2"};
    const char *dirs[]={"","","odst/","preview/halo2/","preview/halo3/","stable/"};
    const char *leaves[]={"","saves","config.toml","config.toml","","cache"};
    for(int n=0;n<6;n++) {
        fail=0;
        prepare(n>=3 && n<5,n>=2 && n<5,n==5,modes[n]);
        assert(ready && writes==6 && created==(n>=2?3:0));
        for(int j=0;j<6;j++) {
            char want[256];
            snprintf(want,sizeof(want),"D:/Game Files/Ark/%s%s",j?dirs[n]:"",leaves[j]);
            assert(!strcmp(values[j],want));
        }
        if(n>=2) for(fail=1;fail<=3;fail++) {
            prepare(n>=3 && n<5,n<5,n==5,modes[n]);
            assert(!ready && created==fail);
        }
    }
    return 0;
}
""")
    program = tmp_path / "profile.exe"
    subprocess.run([cc, "-std=c99", "-o", str(program), str(source)], check=True)
    subprocess.run([str(program)], check=True)


def test_ark_preview_build_and_title_settings(tmp_path):
    cc = shutil.which("clang") or shutil.which("cc")
    if not cc:
        pytest.skip("no C compiler")
    source = tmp_path / "preview.c"
    source.write_text(r"""
#include <assert.h>
#include <stdbool.h>
#include "ark_component.h"
typedef struct { int set, fail; } SDL_Environment;
static int preview, rukus, basic;
static int config_boolean(const char *key) {
    if (!strcmp(key, "launcher.ark_preview")) return preview;
    if (!strcmp(key, "launcher.halo2_rukus")) return rukus;
    assert(!strcmp(key, "launcher.halo3_basic_menus"));
    return basic;
}
static int SDL_SetEnvironmentVariable(SDL_Environment *env, const char *key, const char *value, bool overwrite) {
    int bit = !strcmp(key, "HALO_H2_BETA_MENU") && !strcmp(value, "0") ? 1 :
              !strcmp(key, "HALO_H2_CAMPAIGN") && !strcmp(value, "1") ? 2 :
              !strcmp(key, "HALO_H2_PHYSICS_ENGINE") && !strcmp(value, rukus ? "rukus" : "classic") ? 4 :
              !strcmp(key, "HALO_H3_MENUS") && !strcmp(value, basic ? "mcc" : "xbox360") ? 8 : 0;
    assert(overwrite && bit && !(env->set & bit));
    env->set |= bit;
    return bit != env->fail;
}
""" + body("static int ark_preview_enabled(") + body("static int ark_preview_environment(") + r"""
int main(void) {
    for (int i = 0; i < ARK_GAME_COUNT; ++i) {
        const char *mode = ark_games[i].mode;
        int expected = !strcmp(mode, "halo2") ? 7 : !strcmp(mode, "halo3") ? 8 : 0;
        for (preview = 0; preview <= 1; ++preview)
            for (int pick = 0; pick <= 3; ++pick)
                assert(!!ark_preview_enabled(mode, pick) == (preview && expected && pick != 3));
        preview = 1;
        for (rukus = 0; rukus <= 1; ++rukus)
        for (basic = 0; basic <= 1; ++basic)
        for (int fail = 0; fail <= 8; fail = fail ? 2 * fail : 1) {
            SDL_Environment env = {0, fail};
            assert(!!ark_preview_environment(&env, mode) == (expected && !(expected & fail)));
            if (!fail) assert(env.set == expected);
        }
    }
}
""")
    program = tmp_path / "preview.exe"
    subprocess.run([cc, "-std=c99", "-I", str(ROOT / "port/linux/src"), "-o", str(program), str(source)],
                   check=True, timeout=30)
    subprocess.run([program], check=True, timeout=5)


def test_ark_session_preferences(tmp_path):
    launch = body("static void play_ark(int index, int action)")
    assert 'config_boolean("launcher.share_ark_settings") && pick != 3 && !ark_preference_environment(env)' in launch
    cc = shutil.which("clang") or shutil.which("cc")
    if not cc:
        pytest.skip("no C compiler")
    source = tmp_path / "preferences.c"
    source.write_text(r"""
#include <assert.h>
#include <stdbool.h>
#include "ark_component.h"
#define SDL_arraysize(a) (sizeof(a)/sizeof((a)[0]))
typedef struct { int writes, fail, audio; } SDL_Environment;
static const char *key, *value, *variable, *override;
static const char *SDL_GetEnvironmentVariable(SDL_Environment *env, const char *name)
{
    return override && !strcmp(name, override) ? "on" : NULL;
}
static int config_setting_set(const char *name) { return !strcmp(name, key); }
static int config_text(const char *name, char *text, size_t size)
{
    assert(config_setting_set(name) && strlen(value) < size);
    strcpy(text, value);
    return 1;
}
static int SDL_SetEnvironmentVariable(SDL_Environment *env, const char *name, const char *text, bool overwrite)
{
    if (!strcmp(name, "HALO_ARK_SHARED_AUDIO")) {
        assert(overwrite && !strcmp(text, "1"));
        env->audio++;
        return !env->fail;
    }
    assert(!overwrite && !strcmp(name, variable) && !strcmp(text, value));
    env->writes++;
    return !env->fail;
}
""" + body("static int ark_preference_environment(") + r"""
int main(void)
{
    const char *cases[][3] = {
        { "display.interpolation", "false", "HALO_INTERPOLATION" },
        { "display.high_res_text", "true", "HALO_HIGH_RES_TEXT" },
        { "display.high_res_hud", "false", "HALO_HIGH_RES_HUD" },
        { "audio.hrtf", "on", "HALO_AUDIO_HRTF" },
        { "audio.hrtf", "auto", "HALO_AUDIO_HRTF" },
        { "audio.hrtf", "off", "HALO_AUDIO_HRTF" },
        { "audio.doppler", "true", "HALO_AUDIO_DOPPLER" },
        { "audio.reverb", "false", "HALO_REVERB" },
        { "audio.resampler", "xbox", "HALO_AUDIO_RESAMPLING" },
        { "audio.hrtf", "xbox", NULL },
        { "audio.hrtf", "true", NULL },
        { "display.renderer", "vulkan", NULL },
        { "network.host_cheats", "true", NULL }
    };
    for (int i = 0; i < (int)SDL_arraysize(cases); ++i)
    {
        key = cases[i][0]; value = cases[i][1]; variable = cases[i][2];
        SDL_Environment normal = {0, 0}, failed = {0, 1};
        assert(ark_preference_environment(&normal));
        assert(normal.writes == (variable != NULL));
        assert(normal.audio == (variable && (!strcmp(variable, "HALO_AUDIO_HRTF") || !strcmp(variable, "HALO_REVERB"))));
        assert(ark_preference_environment(&failed) == (variable == NULL));
        const char *legacy[] = {"HALO_AUDIO_HRTF", "HALO_REVERB", "HALO_AUDIO_SPATIAL"};
        for (int j = 0; j < 3; j++) {
            SDL_Environment existing = {0};
            override = legacy[j];
            assert(ark_preference_environment(&existing) && !existing.audio);
        }
        override = NULL;
    }
    return 0;
}
""")
    program = tmp_path / "preferences.exe"
    subprocess.run([cc, "-std=c99", "-I", str(ROOT / "port/linux/src"), "-o", str(program), str(source)], check=True)
    subprocess.run([str(program)], check=True)


def test_ark_renderer_launch_overrides(tmp_path):
    rows = body("static void build_rows(void)")
    assert 'row_add(_action_setting_key, "ARK RENDERER")' in rows
    assert 'ark_renderer_setting()->label' in rows
    launch = body("static void play_ark(int index, int action)")
    assert launch.index('!ark_renderer_environment(env, pick)') < launch.index('config_boolean("launcher.share_ark_settings")')
    cc = shutil.which("clang") or shutil.which("cc")
    if not cc:
        pytest.skip("no C compiler")
    source = tmp_path / "renderer.c"
    source.write_text(r"""
#include <assert.h>
#include <stdbool.h>
#include "ark_component.h"
typedef struct { const char *value; int writes, fail; } SDL_Environment;
static const char *choice;
static const char *config_string(const char *key)
{
    assert(!strcmp(key, "launcher.ark_renderer"));
    return choice;
}
static const char *SDL_GetEnvironmentVariable(SDL_Environment *env, const char *key)
{
    assert(!strcmp(key, "HALO_RENDERER"));
    return env->value;
}
static int SDL_SetEnvironmentVariable(SDL_Environment *env, const char *key, const char *value, bool overwrite)
{
    assert(!strcmp(key, "HALO_RENDERER") && overwrite && value);
    env->writes++;
    if (env->fail) return 0;
    env->value = value;
    return 1;
}
""" + body("static const struct ark_renderer *ark_renderer_setting(void)") + body(
        "static int ark_renderer_environment(") + r"""
int main(void)
{
    const char *options[] = { "ark_default", "vulkan", "d3d11", "d3d12", "gl", "bgfx-gl", "unknown", NULL };
    for (int i = 0; i < 8; ++i)
    {
        choice = options[i];
        const char *expected = i == 1 ? "bgfx" : i >= 2 && i <= 5 ? choice : NULL;
        for (int pick = 0; pick <= 2; ++pick)
        {
            SDL_Environment env = {0};
            assert(ark_renderer_environment(&env, pick));
            assert(env.writes == !!expected);
            assert(expected ? !strcmp(env.value, expected) : !env.value);
            SDL_Environment inherited = { "vulkan" };
            assert(ark_renderer_environment(&inherited, pick));
            assert(!strcmp(inherited.value, "bgfx") && inherited.writes == 1);
            assert(ark_renderer_environment(&inherited, pick) && inherited.writes == 1);
            SDL_Environment pinned = { "d3d11" };
            assert(ark_renderer_environment(&pinned, pick));
            assert(!strcmp(pinned.value, "d3d11") && !pinned.writes);
            SDL_Environment error = { NULL, 0, 1 };
            assert(!!ark_renderer_environment(&error, pick) == !expected);
        }
        SDL_Environment setup = { "vulkan" };
        assert(ark_renderer_environment(&setup, 3) && !setup.writes);
    }
    return 0;
}
""")
    program = tmp_path / "renderer.exe"
    subprocess.run([cc, "-std=c99", "-I", str(ROOT / "port/linux/src"), "-o", str(program), str(source)], check=True)
    subprocess.run([str(program)], check=True)


def test_ark_halo2_levels_and_graphics(tmp_path):
    config = (ROOT / "port/linux/src/port_config.c").read_text()
    assert '"launcher.halo2_all_levels", _config_boolean, "true", "HALO_H2_ALL_LEVELS"' in config
    rows = body("static void build_rows(void)")
    assert 'row_add(_action_setting_key, "HALO 2 LEVELS")' in rows
    assert '"launcher.halo2_all_levels"' in rows
    for name, choices in (("shadows", '"full", "cheap", "off"'), ("materials", '"full", "cheap"')):
        key = f'"launcher.halo2_{name}"'
        assert key + r', _config_string, "\"ark_default\""' in config
        assert key + ', { "ark_default", ' + choices + ', NULL }' in config
        assert f'ark_halo2_graphics_row("HALO 2 {name.upper()}", {key}' in rows
    launch = body("static void play_ark(int index, int action)")
    assert 'pick != 3 && !strcmp(ark_games[index].mode, "halo2") && !ark_halo2_environment(env)' in launch

    cc = shutil.which("clang") or shutil.which("cc")
    if not cc:
        pytest.skip("no C compiler")
    source = tmp_path / "levels.c"
    source.write_text(r"""
#include <stdbool.h>
#include <string.h>
typedef struct { int flags, fail; } SDL_Environment;
static int all, expanded;
static const char *shadows = "ark_default", *materials = "ark_default";
static const char *config_string(const char *key)
{
    return !strcmp(key, "launcher.halo2_shadows") ? shadows :
           !strcmp(key, "launcher.halo2_materials") ? materials : NULL;
}
static const char *config_setting_word(const char *key, int i)
{
    static const char *tiers[] = {"ark_default", "full", "cheap", "off", NULL};
    return i == 3 && !strcmp(key, "launcher.halo2_materials") ? NULL : tiers[i];
}
static int config_boolean(const char *key)
{
    return !strcmp(key, "launcher.halo2_all_levels") ? all :
           !strcmp(key, "launcher.halo2_extended_menu") && expanded;
}
static int SDL_SetEnvironmentVariable(SDL_Environment *e, const char *key, const char *value, bool overwrite)
{
    int flag = !strcmp(key, "HALO_H2_ALL_LEVELS") && !strcmp(value, all ? "1" : "0") ? 1 :
               !strcmp(key, "HALO_H2_BETA_MENU") && !strcmp(value, "0") ? 2 :
               !strcmp(key, "HALO_H2_CAMPAIGN") && !strcmp(value, "1") ? 4 :
               !strcmp(key, "HALO_H2_SHADOWS") && !strcmp(value, shadows) ? 8 :
               !strcmp(key, "HALO_H2_MATERIALS") && !strcmp(value, materials) ? 16 : 0;
    e->flags |= flag;
    return flag && overwrite && flag != e->fail;
}
""" + body("static const char *ark_halo2_tier(const char *key)") + body(
        "static int ark_halo2_environment(SDL_Environment *env)") + r"""
int main(void)
{
    for (all = 0; all <= 1; all++)
        for (expanded = 0; expanded <= 1; expanded++)
        {
            SDL_Environment env = {0};
            if (!ark_halo2_environment(&env) || env.flags != (expanded ? 7 : 1)) return 1;
            env.fail = 1;
            if (ark_halo2_environment(&env)) return 2;
        }
    expanded = 0;
    const char *tiers[] = {"ark_default", "full", "cheap", "off", "invalid"};
    for (int s = 0; s < 5; s++)
        for (int m = 0; m < 5; m++)
        {
            SDL_Environment env = {0};
            shadows = tiers[s];
            materials = tiers[m];
            int expected = 1 | (s >= 1 && s <= 3 ? 8 : 0) | (m >= 1 && m <= 2 ? 16 : 0);
            if (!ark_halo2_environment(&env) || env.flags != expected) return 3;
            for (env.fail = 8; env.fail <= 16; env.fail *= 2)
                if (ark_halo2_environment(&env) == !!(expected & env.fail)) return 4;
        }
    return 0;
}
""")
    program = tmp_path / "levels.exe"
    subprocess.run([cc, "-std=c99", "-o", str(program), str(source)], check=True)
    subprocess.run([str(program)], check=True, timeout=5)


def test_import_and_desktop_failure_paths(tmp_path):
    """Drive actual import results, desktop startup and its synchronous SDL error."""
    cc = shutil.which("clang") or shutil.which("cc") or shutil.which("gcc")
    if not cc:
        pytest.skip("no C compiler")
    platform = (ROOT / "port/linux/src/sdl_platform.c").read_text()
    shell = (ROOT / "source/shell/shell_xbox.c").read_text()
    failure = platform.index("void platform_start_failed(void)\n{")
    start = shell.index("\t__try\n", shell.index("int main("))
    program = r"""
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
enum { _dialog_none, _screen_welcome, PLATFORM_IMPORT_XBOX_DISC, PLATFORM_IMPORT_HALO_PC_DISC,
       COLOR_AMBER, COLOR_GREEN, MAP_VERSION_XBOX };
static struct {
    int screen, dialog, family_count, import_kind;
    struct { int ui_version; } families[1];
    unsigned long long import_done;
    char status[256];
} launcher;
static int color, home, scans, logs, server, quiet, ready, frames, disposed, dialogs;
static char text[1400];
#define scan() (scans++)
#define go_home() (home++)
#define set_status(c, ...) (color = (c), snprintf(launcher.status, sizeof(launcher.status), __VA_ARGS__))
#define message(...) abort()
#define platform_log(...) (logs++)
#define halo_server_mode() server
#define platform_run_is_quiet() quiet
#define platform_folder(folder) "D:/profile/logs"
#define SDL_ShowSimpleMessageBox(flags,title,body,parent) (dialogs++, strcpy(text, body))
#define __try if (1)
#define __except(...) else
#define halt_and_catch_fire() abort()
#define shell_initialize() ready
#define main_loop() (frames++)
#define shell_dispose() (disposed++)
""" + body("static int xbox_maps_ready(void)") + body("static void import_finished(int succeeded, const char *error)") + \
        platform[failure:platform.index("\n}\n", failure) + 3] + \
        "static int start_game(void) {\n" + shell[start:shell.index("\n}\n", start) + 3] + r"""
int main(void) {
    launcher.screen = _screen_welcome;
    launcher.import_kind = PLATFORM_IMPORT_XBOX_DISC;
    launcher.import_done = 123;
    import_finished(1, "");
    assert(color == COLOR_AMBER && !home && strstr(launcher.status, "ui.map"));
    launcher.family_count = 1;
    launcher.families[0].ui_version = 609;
    import_finished(1, "");
    assert(color == COLOR_AMBER && !home && strstr(launcher.status, "ui.map"));
    launcher.families[0].ui_version = MAP_VERSION_XBOX;
    import_finished(1, "");
    assert(color == COLOR_GREEN && home == 1 && scans == 3);
    logs = 0;
    assert(start_game() == EXIT_FAILURE && dialogs == 1 && logs == 1);
    assert(strstr(text, "renderer") && strstr(text, "D:/profile/logs/debug.txt"));
    quiet = 1;
    assert(start_game() == EXIT_FAILURE && dialogs == 1 && logs == 2);
    quiet = 0;
    server = 1;
    assert(start_game() == EXIT_FAILURE && dialogs == 1 && logs == 3);
    assert(!frames && !disposed);
    server = 0;
    ready = 1;
    assert(start_game() == EXIT_SUCCESS && dialogs == 1 && frames == 1 && disposed == 1);
    return 0;
}
"""
    source = tmp_path / "desktop_start.c"
    source.write_text(program)
    exe = tmp_path / "desktop_start"
    subprocess.run([cc, "-std=c99", "-Wall", "-Werror", str(source), "-o", str(exe)], check=True)
    subprocess.run([str(exe)], check=True)


def test_h2_texture_bank(tmp_path):
    cc = shutil.which("clang") or shutil.which("cc")
    if not cc:
        pytest.skip("no C compiler")
    source, exe = tmp_path / "bank.c", tmp_path / "bank.exe"
    source.write_text(r"""
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
typedef uint64_t Uint64;
typedef int64_t Sint64;
typedef FILE SDL_IOStream;
#define SDL_IO_SEEK_SET SEEK_SET
#define SDL_ReadIO(f,p,n) fread(p,1,n,f)
#define SDL_SeekIO(f,n,s) (fseek(f,n,s) ? -1L : ftell(f))
""" + body("static int ark_h2_texture_readable(") + r"""
int main(int argc, char **argv) {
    FILE *f = fopen(argv[1], "rb");
    if (!f || fseek(f, 0, SEEK_END)) return 2;
    Uint64 length = argc > 3 ? strtoull(argv[3], NULL, 10) : (Uint64)ftell(f);
    rewind(f);
    int ok = ark_h2_texture_readable(f, length);
    fclose(f);
    return ok != (*argv[2] == '1');
}
""")
    subprocess.run([cc, "-std=c99", str(source), "-o", str(exe)], check=True, timeout=30)
    bank = tmp_path / "bank.bin"
    for length, reported, expected in [(0, 0, 0), (8, 8, 0), (8, 9, 0), (9, 9, 1),
                                       (16, 17, 0), (16, 16, 1), (16, 2**64 - 1, 0)]:
        bank.write_bytes(bytes(length))
        subprocess.run([exe, bank, str(expected), str(reported)], check=True, timeout=5)


def test_h2_support_ranges(tmp_path):
    cc = shutil.which("clang") or shutil.which("cc")
    if not cc:
        pytest.skip("no C compiler")
    source, exe = tmp_path / "ranges.c", tmp_path / "ranges.exe"
    source.write_text(r"""
#include <stdint.h>
#include <stdio.h>
#include <assert.h>
#include <string.h>
typedef uint32_t Uint32;
typedef uint64_t Uint64;
typedef int64_t Sint64;
typedef FILE SDL_IOStream;
#define SDL_IO_SEEK_SET SEEK_SET
#define SDL_Swap32LE(x) (x)
#define SDL_ReadIO(f,p,n) fread(p,1,n,f)
#define SDL_SeekIO(f,n,s) (fseek(f,n,s) ? -1L : ftell(f))
""" + body("static int ark_h2_support_ranges(") + r"""
int main(int argc, char **argv) {
    for (int i=1;i<argc;i+=2) {
        FILE *f=fopen(argv[i],"rb");
        unsigned char h[896];
        assert(f && fread(h,1,sizeof h,f)==sizeof h);
        assert(!fseek(f,0,SEEK_END));
        int valid=ark_h2_support_ranges(f,h,ftell(f));
        fclose(f);
        if (valid!=(*argv[i+1]=='1')) return 1;
    }
    return 0;
}
""")
    subprocess.run([cc, "-std=c99", str(source), "-o", str(exe)], check=True, timeout=30)
    import struct
    cache = tmp_path / "ranges.bin"
    for size, offset, count, expected in [
        (8, 896, 1, True), (-8, 896, 1, True), (9, 896, 1, False),
        (-7, 896, 1, False), (2, 896, 1, False),
        (0, 896, 1, False), (-262145, 896, 1, False), (3, 0xffffffff, 1, False),
        (2, 896, 0xffffffff, False), (2, 896, 0, False)
    ]:
        h = bytearray(912)
        struct.pack_into("<I", h, 8, 904)
        struct.pack_into("<II", h, 0x310, 904, count)
        h[892:896] = b"toof"
        struct.pack_into("<iI", h, 904, size, offset)
        cache.write_bytes(h)
        subprocess.run([exe, cache, str(int(expected))], check=True, timeout=5)
    # The second table read still has a full page before the short tail.
    for penultimate, last, expected in [(262144, 8, True), (262143, 8, False), (262144, 7, False)]:
        table = 896 + 64 * 3 + 262144 + 8
        h = bytearray(table + 66 * 8)
        struct.pack_into("<I", h, 8, 896 + 65 * 262144 + 8)
        struct.pack_into("<II", h, 0x310, table, 66)
        h[892:896] = b"toof"
        for i in range(64):
            struct.pack_into("<iI", h, table + i * 8, 3, 896 + i * 3)
        struct.pack_into("<iIiI", h, table + 64 * 8, -penultimate, 896 + 64 * 3, -last, table - 8)
        cache.write_bytes(h)
        subprocess.run([exe, cache, str(int(expected))], check=True, timeout=5)
