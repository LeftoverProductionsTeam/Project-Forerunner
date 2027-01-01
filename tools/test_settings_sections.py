"""The settings table (port/linux/src/port_config.c) keeps each section's
settings together: config.toml is written in the table's order, a section's
header before its first setting, so a section that came back later in the
table would be written as a second table of the same name, which TOML (and
the game reading the file back) refuses."""
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def test_each_section_is_one_run():
    text = (ROOT / "port" / "linux" / "src" / "port_config.c").read_text(encoding="utf-8")
    table = text[text.index("static const struct config_setting config_settings"):]
    table = table[:table.index("\n};")]
    sections = [match.group(1) for match in re.finditer(r'^\t\{ "([a-z_0-9]+)\.', table, re.M)]
    assert sections, "no settings found"
    runs = [section for index, section in enumerate(sections) if index == 0 or sections[index - 1] != section]
    repeated = sorted({section for section in runs if runs.count(section) > 1})
    assert not repeated, f"sections split in the settings table: {repeated}"


def test_reticle_size_tracks_live_setting_and_reset(tmp_path):
    from harness import function
    from test_hud_button_style import run_c

    source = (ROOT / "port/linux/game/view_fov.c").read_text()
    run_c(tmp_path, """
#include <string.h>
#include <assert.h>
#define TRUE 1
typedef float real;
typedef int boolean;
static int reads, enabled = 1;
static unsigned long revision_id;
unsigned long config_changes(void) { return revision_id; }
int config_boolean(char const *key) {
    assert(!strcmp(key, "display.reticle_scales_with_fov"));
    ++reads;
    return enabled;
}
real render_fov_reticle_scale(short player) { return player ? .5f : 1.5f; }
""" + function(source, "render_fov_hud_reticle_scale") + """
int main(void) {
    assert(render_fov_hud_reticle_scale(0) == 1.5f);
    assert(render_fov_hud_reticle_scale(1) == .5f && reads == 1);
    enabled = 0;
    ++revision_id;
    assert(render_fov_hud_reticle_scale(1) == 1.f);
    assert(render_fov_reticle_scale(1) == .5f);
    enabled = 1;
    ++revision_id;
    assert(render_fov_hud_reticle_scale(1) == .5f && reads == 3);
    return 0;
}
""")


def test_audio_and_video_rows_fit_before_help():
    import xml.etree.ElementTree as ET
    from port_settings import SCREENS, settings_files, chupathingy_settings_pages

    # Check the actual row rectangles. The HUD page packs its rows more
    # tightly than Lighting, and some platforms use the same slot twice.
    files = settings_files()
    pages = ET.fromstring("\n".join(chupathingy_settings_pages()))
    for name in ("video_settings", "audio_settings"):
        spec = SCREENS[name]
        assert spec["help_top"] + spec["help_height"] <= 414
        file, = [f for f in files if f.endswith("." + name + ".xml")]
        screen = ET.fromstring("\n".join(files[file]))
        rows = {w.get("name"): int(w.get("height")) for w in screen.findall("widget")
                if "/op_" in w.get("name") and w.get("height")}
        assert rows
        for layout in (screen, pages):
            matches = [c for c in layout.iter("child") if c.get("widget") in rows]
            assert matches, name
            for child in matches:
                row = child.get("widget")
                assert int(child.get("y")) + rows[row] <= spec["help_top"], row


def test_desktop_brightness_matches_both_video_menus():
    import xml.etree.ElementTree as ET
    import port_settings

    assets = ROOT / "port/assets/menus"
    path = "main_menu.settings_select.player_setup.player_profile_edit.video_settings.xml"
    video = (assets / "ce" / path).read_text(encoding="utf-8")
    assert video == "\n".join(port_settings.settings_files()[path])
    row, = ET.fromstring(video).findall(".//widget[@setting='display.gamma']")
    choices = row.get("values").split("|")
    assert choices == [f"{n / 10:g}" for n in range(5, 21)]
    assert "/op_gamma\"" in (assets / "chupathingy/settings_pages.xml").read_text(encoding="utf-8")
    launcher = (ROOT / "port/linux/src/settings_rows.c").read_text(encoding="utf-8")
    values = re.search(r"brightness_choices\[\] = \{([^}]+)\}", launcher).group(1)
    assert re.findall(r'"([\d.]+)"', values) == choices


def test_menu_pacing_uses_scenario_and_respects_other_clocks(tmp_path):
    from harness import function
    from test_hud_button_style import run_c

    source = (ROOT / "port/linux/src/sdl_platform.c").read_text()
    run_c(tmp_path, r"""
#include <assert.h>
#include <string.h>
#define TRUE 1
#define DESKTOP_MENU_PACING
#define HALO_OPENXR
typedef unsigned long long Uint64;
static int in_menu, headset, vr, sync_on, platform_window, queries;
static long max_game, max_menu;
static float refresh = 120.f;
static unsigned long revision;
int platform_vrr(void) { ++queries; return vr; }
int vr_openxr_running(void) { return headset; }
int main_menu_is_loaded(void) { return in_menu; }
unsigned long config_changes(void) { return revision; }
int config_boolean(char const *s) { assert(!strcmp(s, "display.vsync")); return sync_on; }
long config_integer(char const *s) {
    if (!strcmp(s, "display.max_fps")) return max_game;
    assert(!strcmp(s, "display.menu_max_fps"));
    return max_menu;
}
float platform_refresh_rate(void) { return refresh; }
float vrr_frame_rate(float hz, long maximum) { return hz - 3.f; }
void platform_swap_interval_apply(int a, int b, long c) { assert(0); }
""" + function(source, "frame_interval_ns") + r"""
#define FPS(n) ((Uint64)(1e9f / (n)))
int main(void)
{
    in_menu = 1;
    assert(frame_interval_ns() == FPS(120));
    in_menu = 0;
    assert(frame_interval_ns() == FPS(240));
    max_menu = 60; ++revision;
    assert(frame_interval_ns() == FPS(240));
    in_menu = 1;
    assert(frame_interval_ns() == FPS(60));
    max_game = 30; ++revision;
    assert(frame_interval_ns() == FPS(30));
    max_game = -1; max_menu = -1; ++revision;
    assert(!frame_interval_ns());
    sync_on = 1; max_menu = 0; ++revision;
    assert(!frame_interval_ns());
    max_menu = 30; ++revision;
    assert(frame_interval_ns() == FPS(30));
    vr = 1;
    assert(frame_interval_ns() == FPS(30));
    in_menu = 0;
    assert(frame_interval_ns() == FPS(117));
    in_menu = 1; max_menu = 144; ++revision;
    assert(frame_interval_ns() == FPS(117));
    headset = 1; max_menu = 30; ++revision; queries = 0;
    assert(!frame_interval_ns() && !queries);
    headset = 0; vr = 0; sync_on = 0; refresh = 0; max_menu = 0; ++revision;
    assert(frame_interval_ns() == FPS(60));
    return 0;
}
""")


def test_desktop_frame_and_display_settings():
    import xml.etree.ElementTree as ET
    import port_settings

    assets = ROOT / "port/assets/menus"
    video = ET.parse(assets / "ce/main_menu.settings_select.player_setup.player_profile_edit.video_settings.xml")
    pages = (assets / "chupathingy/settings_pages.xml").read_text()
    config = (ROOT / "port/linux/src/port_config.c").read_text()
    assert pages == "\n".join(port_settings.chupathingy_settings_pages())
    for key, default in {"frames_in_flight": "3", "menu_max_fps": "0", "prepare_shaders": "true",
                         "shader_cache": "true", "gl_buffer_ring": "false", "latency_meter": "false",
                         "skip_intro": "false", "crt_filter": "false"}.items():
        row, = video.findall(f".//widget[@setting='display.{key}']")
        choices = row.get("values").split("|")
        if key == "menu_max_fps":
            assert choices == ["0", "30", "60", "120", "144", "240", "-1"]
        else:
            assert set(choices) == ({str(n) for n in range(9)} if key == "frames_in_flight" else {"true", "false"})
        assert len(row.get("strings").split("|")) == len(choices)
        assert f'/op_{key}"' in pages
        assert re.search(rf'"display\.{key}", _config_\w+, "{default}"', config)


def test_mcc_texture_preload_budget():
    import port_settings
    import xml.etree.ElementTree as ET

    assets = ROOT / "port/assets/menus"
    name = "main_menu.settings_select.player_setup.player_profile_edit.video_settings.xml"
    xml = (assets / "ce" / name).read_text()
    assert xml == "\n".join(port_settings.settings_files()[name])
    row, = ET.fromstring(xml).findall(".//widget[@setting='display.mcc_texture_prepare_mb']")
    assert row.get("values") == "0|32|64|128|256|512|@keep"
    assert row.get("strings").split("|")[0] == "OFF"
    assert '/op_mcc_texture_prepare_mb"' in (assets / "chupathingy/settings_pages.xml").read_text()
    config = (ROOT / "port/linux/src/port_config.c").read_text()
    assert '"display.mcc_texture_prepare_mb", _config_integer, "0"' in config


def test_auto_scoreboard_in_profile_and_pause_menus():
    import xml.etree.ElementTree as ET
    import port_settings

    menus = ROOT / "port/assets/menus"
    generated = port_settings.settings_files()
    for screen in ("video_settings", "network_setup.in_game"):
        filename = f"main_menu.settings_select.player_setup.player_profile_edit.{screen}.xml"
        xml = (menus / "ce" / filename).read_text()
        assert xml == "\n".join(generated[filename])
        spinner, = ET.fromstring(xml).findall(".//widget[@setting='display.auto_scoreboard']")
        assert spinner.get("values") == "off|dead|always"
        assert spinner.get("strings") == "OFF|ON DEATH|ALWAYS"
        for key, values in (("death_camera", "xbox|body|coop_eyes"), ("simple_colors", "true|false"), ("kill_feed", "true|false"),
                            ("scoreboard_stats", "true|false"), ("follow_camera", "off|long_waits|always")):
            row, = ET.fromstring(xml).findall(f".//widget[@setting='display.{key}']")
            assert row.get("values") == values
    pages = (menus / "chupathingy/settings_pages.xml").read_text()
    assert pages == "\n".join(port_settings.chupathingy_settings_pages())
    assert pages.count("/op_auto_scoreboard\"") >= 2
    assert pages.count("/op_scoreboard_stats\"") >= 2


def test_hud_rows_fit_above_help_in_both_pc_layouts():
    import xml.etree.ElementTree as ET

    menus = ROOT / "port/assets/menus"
    pages = ET.parse(menus / "chupathingy/settings_pages.xml")
    for folder, marker in (("video_settings", "view_playerhud"), ("network_setup/in_game", "view_multiplayer_hud")):
        base = f"main_menu/settings_select/player_setup/player_profile_edit/{folder}"
        settings = ET.parse(menus / "ce" / (base.replace("/", ".") + ".xml"))
        _check_video_rows(settings, pages, base, folder, marker,
                          ("op_scoreboard_stats", "op_follow_camera", "op_kill_feed"))


def _check_video_rows(settings, pages, base, folder, marker, expected):
    definitions = {w.get("name"): w for w in settings.findall(".//widget")}
    help_top = int(definitions[base + "/help"].get("top"))
    for tree, name in ((settings, base + "/options_menu"), (pages, f"chupathingy/settings/{folder}_list")):
        bottom = 0
        on_page = False
        rows = []
        for item in tree.find(f".//widget[@name='{name}']").findall("child"):
            widget = item.get("widget")
            key = widget.rsplit("/", 1)[-1]
            if key.startswith("view_"):
                on_page = key == marker
            elif on_page and key.startswith("op_") and "desktop" in item.get("platform", "desktop").split():
                y = int(item.get("y"))
                assert y >= bottom, key
                bottom = y + int(definitions[widget].get("height"))
                assert bottom < help_top, key
                rows.append(key)
        for key in expected:
            assert rows.count(key) == 1


def test_shield_look_menu_and_host_permission():
    import xml.etree.ElementTree as ET
    import port_settings

    menus = ROOT / "port/assets/menus"
    base = "main_menu/settings_select/player_setup/player_profile_edit/video_settings"
    name = base.replace("/", ".") + ".xml"
    video = (menus / "ce" / name).read_text()
    assert video == "\n".join(port_settings.settings_files()[name])
    settings = ET.fromstring(video)
    pages = ET.parse(menus / "chupathingy/settings_pages.xml")
    _check_video_rows(settings, pages, base, "video_settings", "view_extra_effects",
                      ("op_shield_look", "op_shield_glow", "op_shield_glow_intensity",
                       "op_overshield_effect", "op_dithering", "op_hdr_calibration"))
    look, = settings.findall(".//widget[@setting='display.shield_look']")
    assert look.get("values") == "classic|classic_with_sprinkles"
    assert look.get("strings") == "CLASSIC|ENHANCED"
    assert settings.find(".//widget[@setting='display.shield_color']") is not None
    assert settings.find(".//widget[@setting='network.allow_shield_look']") is None
    host = ET.parse(menus / "ce/main_menu.multiplayer_type_select.server_settings.xml")
    assert host.find(".//widget[@setting='display.shield_look']") is None
    rule, = host.findall(".//widget[@setting='network.allow_shield_look']")
    assert rule.get("values") == "false|true" and rule.get("strings") == "CLASSIC ONLY|PLAYER'S CHOICE"
    assert int(rule.get("width")) >= 200
    assert host.find(".//child[@widget='main_menu/multiplayer_type_select/server_settings/"
                     "host_options/op_allow_shield_look']") is not None


def test_kill_feed_host_permission_is_separate_from_player_choice():
    import xml.etree.ElementTree as ET
    import port_settings

    name = "main_menu.multiplayer_type_select.server_settings.xml"
    xml = (ROOT / "port/assets/menus/ce" / name).read_text()
    assert xml == "\n".join(port_settings.multiplayer_files()[name])
    root = ET.fromstring(xml)
    assert not root.findall(".//widget[@setting='display.kill_feed']")
    spinner, = root.findall(".//widget[@setting='network.kill_feed']")
    assert spinner.get("values") == "true|false"
    assert spinner.get("strings") == "PLAYER'S CHOICE|FORCED OFF"
    base = "main_menu/multiplayer_type_select/server_settings/host_options"
    definitions = {w.get("name"): w for w in root.findall(".//widget")}
    rows = definitions[base + "/options_menu"].findall("child")
    assert any(row.get("widget") == base + "/op_kill_feed" for row in rows)
    help_top = int(definitions[base + "/help"].get("top"))
    assert help_top + int(definitions[base + "/help"].get("height")) <= 410
    bottom = 0
    for row in rows:
        if row.get("widget").startswith(base + "/op_"):
            assert int(row.get("y")) >= bottom
            bottom = int(row.get("y")) + int(definitions[row.get("widget")].get("height"))
            assert bottom < help_top


def test_auto_scoreboard_during_coop(tmp_path):
    from harness import function
    from test_hud_button_style import run_c

    source = (ROOT / "source/game/game_engine.c").read_text()
    run_c(tmp_path, r"""
#include <assert.h>
#include <string.h>
#define TRUE 1
#define FALSE 0
#define NONE -1
#define csstrcmp strcmp
typedef int boolean;
struct player_datum { struct { int deaths; } statistics; int unit_index; };
static int game_engine, coop, hidden, ended, profile_revision;
static const char *option_value = "off";
#define network_coop_active() coop
#define game_engine_in_play() (!game_engine || !ended)
#define config_changes() profile_revision
#define config_string(key) option_value
#define hud_combat_readouts_hidden() hidden
""" + function(source, "scoreboard_requested_by_profile") + r"""
int main(void) {
    struct player_datum p = {{0}, NONE};
    coop = 1;
    assert(!scoreboard_requested_by_profile(&p));
    option_value = "dead"; profile_revision++;
    assert(!scoreboard_requested_by_profile(&p));
    p.statistics.deaths++;
    assert(scoreboard_requested_by_profile(&p));
    p.unit_index = 1;
    assert(!scoreboard_requested_by_profile(&p));
    option_value = "always"; profile_revision++;
    assert(scoreboard_requested_by_profile(&p));
    hidden = 1;
    assert(!scoreboard_requested_by_profile(&p));
    hidden = coop = 0;
    assert(!scoreboard_requested_by_profile(&p));
    game_engine = 1;
    assert(scoreboard_requested_by_profile(&p));
    ended = 1;
    assert(!scoreboard_requested_by_profile(&p));
    return 0;
}
""")


def test_local_host_picker_lifecycle(tmp_path):
    from harness import function
    from test_hud_button_style import run_c

    source = (ROOT / "port/linux/game/menu_functions.c").read_text()
    run_c(tmp_path, r"""
#include <string.h>
#include <assert.h>
typedef int boolean;
#define TRUE 1
#define FALSE 0
#define HALO_CUSTOM_EDITION 1
enum { MAXIMUM_LOCAL_PLAYERS = 4, _ui_map_mode_unspecified, _multiplayer_mode_host_lan,
       _multiplayer_mode_host_internet, _map_family_custom_edition, MAP_STEP_MAPS,
       MAP_STEP_DIFFICULTIES, SOUND_BACK };
struct widget_instance { const char *name; };
struct event_record { int unused; };
static struct { int mode, game_private, listing_cooperative, competitive_private, cooperative_maximum_players_set; } multiplayer;
static struct { int kind, step, level; } map_list;
static int forerunner_operation_chooser, forerunner_infection_chooser, forerunner_map_mode;
static int installed, checks, prejoined, local, cancel, back, can_host;
static const char *previous;
#define multiplayer_mode_set(w) ((void)0)
#define regional_extraction_catalog_available() 0
typedef unsigned short word;
enum { NONE = -1 };
#define NUMBEROF(a) (sizeof(a)/sizeof((a)[0]))
struct player_profile { int unused; };
static long active = NONE, last = NONE;
static int choices = 1, prompts, player_spawn_count, classic;
#define player_ui_get_active_player_profile_index(p) active
#define player_ui_get_player1_last_used_profile_index() last
#define player_profile_get(i,p) ((i) == 10 || (i) == 11)
#define player_ui_set_active_player_profile(p,i,s) (active = (i))
#define player_ui_set_single_player_local_player_controller(p,c) ((void)0)
static void player_profiles_enumerate_available_to_local_player_index(int p, word *count, long *ids, int defaults) {
    assert(p == NONE && !defaults);
    if (*count > choices) *count = choices;
    for (int i = 0; i < *count; ++i) ids[i] = 10 + i;
}
#define ui_widget_port_multiplayer_player(c,i) (prejoined |= 1 << (c))
#define pc_menus_chupathingy() (!classic)
#define campaign_fail() FALSE
static int ui_widget_port_open(struct widget_instance *w,const char *name,boolean *deleted){
    assert(strstr(name,classic ? "profile_manager" : "chupathingy"));
    prompts++;
    return TRUE;
}
#define player_ui_local_player_left_multiplayer_game(c) (prejoined &= ~(1 << (c)))
#define main_get_multiplayer_map_name() previous
#define main_set_multiplayer_map_name(m) (previous = (m))
#define map_family_parse(m,p,n) (strstr((m),"@ce") ? _map_family_custom_edition : 0)
#define cache_files_map_installed(m) (++checks, installed)
#define p2p_set_hosting_allowed(v) ((void)0)
#define p2p_set_hosting_public(v) ((void)0)
#define config_boolean(k) 0
#define ui_widget_port_host_local(w,e,d) (local = can_host)
#define ui_widget_port_host(w,e,d,c) 1
#define network_game_is_splitscreen_local() local
#define ui_widget_port_go_back(w) (++back)
#define game_function(n,w,e,d) do { assert(!strcmp(n,"shutdown network game")); cancel++; local=0; } while (0)
#define ui_play_audio_feedback_sound(s) ((void)0)
#define map_kind_mcc(k) 0
#define mcc_map_browser_back(b) 0
#define mcc_browser_focus(...) ((void)0)
#define map_step_open(w,s,l) (map_list.step = (s))
static struct { int step; } mcc_host_list;
""" + "\n".join(function(source, name) for name in ("host_starts_private", "host_listing_select",
                                                  "campaign_profile_select", "multiplayer_host", "map_picker_exit", "map_list_back")) + r"""
int main(void) {
    struct widget_instance w = {"map"};
    boolean deleted = 0;
    previous = "removed@ce";
    choices = 2;
    last = 95;
    assert(!multiplayer_host(&w, NULL, 2, &deleted, FALSE, TRUE));
    assert(prompts == 1 && active == NONE && !prejoined && !checks);
    classic = 1;
    choices = 0;
    assert(!multiplayer_host(&w, NULL, 2, &deleted, FALSE, FALSE));
    assert(prompts == 2 && active == NONE && !prejoined && !checks);
    choices = 2;
    last = 11;
    struct player_profile profile;
    assert(campaign_profile_select(2, &profile, TRUE) && active == 11);
    last = 10;
    assert(campaign_profile_select(2, &profile, TRUE) && active == 11);
    active = last = NONE;
    assert(campaign_profile_select(2, &profile, FALSE) && active == 10);
    active = NONE;
    choices = 1;
    assert(!multiplayer_host(&w, NULL, 2, &deleted, TRUE, FALSE));
    assert(!*previous && checks == 1 && !prejoined);
    previous = "present@ce";
    can_host = installed = 1;
    assert(multiplayer_host(&w, NULL, 2, &deleted, TRUE, FALSE));
    assert(*previous && checks == 2 && prejoined == 4);
    prejoined |= 1;
    map_list.step = MAP_STEP_DIFFICULTIES;
    assert(map_list_back(&w, &deleted));
    assert(local && !cancel && !deleted && prejoined == 5 && !back);
    assert(map_list_back(&w, &deleted));
    assert(!local && cancel == 1 && deleted && !prejoined && back == 1);
    previous = "stock";
    deleted = 0;
    assert(multiplayer_host(&w, NULL, 1, &deleted, FALSE, FALSE));
    assert(map_list_back(&w, &deleted));
    assert(checks == 2 && prejoined == 2 && cancel == 1 && back == 2);
    return 0;
}
""")


def test_host_item_respawn_matches_server_options():
    import xml.etree.ElementTree as ET
    import port_settings

    filename = "main_menu.multiplayer_type_select.server_settings.xml"
    xml = (ROOT / "port/assets/menus/ce" / filename).read_text(encoding="utf-8")
    assert xml == "\n".join(port_settings.multiplayer_files()[filename])
    spinner, = ET.fromstring(xml).findall(".//widget[@setting='network.item_respawn']")
    choices = list(map(int, spinner.get("values").split("|")))
    assert choices[0] == 0 and choices[-1] == 600 and choices == sorted(set(choices))
    code = (ROOT / "port/linux/game/menu_functions.c").read_text(encoding="utf-8")
    values = code.split("case _host_row_item_respawn:")[-1].split("periods[] = {", 1)[1].split("}", 1)[0]
    assert choices == list(map(int, values.split(",")))


def test_openxr_menu_covers_config_and_preserves_desktop_renderer():
    import xml.etree.ElementTree as ET

    menus = ROOT / "port/assets/menus/chupathingy"
    widgets = {node.get("name"): node for file in ("settings.xml", "forerunner.xml")
               for node in ET.parse(menus / file).findall("widget")}
    assert widgets["chupathingy/settings/list"].find("child[@widget='chupathingy/settings/vr_item']") is not None
    profile = ET.parse(menus.parent / "ce/main_menu.settings_select.player_setup.player_profile_edit.xml")
    assert profile.find(".//child[@widget='chupathingy/settings/vr_item']") is not None
    for entry in ("chupathingy/settings/vr_item", "forerunner/vr"):
        assert widgets[entry].find("on[@event='a']").get("open") == "forerunner/vr/screen"
    assert widgets["forerunner/vr/more"].find("on[@event='a']").get("open") == "forerunner/vr/hands/screen"
    settings = set()
    assert widgets["forerunner/vr/comfort"].find("on[@event='a']").get("open") == "forerunner/vr/controls/screen"
    assert widgets["forerunner/vr/bind"].find("on[@event='a']").get("open") == "forerunner/vr/bindings/screen"
    for button in ("left_primary", "left_secondary", "right_primary", "right_secondary", "left_click", "right_click"):
        spinner = widgets[f"forerunner/vr/{button}/spinner"]
        values, labels = (spinner.get(attr).split("|") for attr in ("values", "strings"))
        assert len(values) == len(labels) and labels[values.index("toggle_hud")] == "TOGGLE HUD"
        assert labels[values.index("set_height")] == "SET HEIGHT"
        assert values[-1] == "off"
    assert widgets["forerunner/vr/calibrate"].find("on[@event='a']").get("open") == "forerunner/vr/calibration/screen"
    assert widgets["forerunner/vr/gestures"].find("on[@event='a']").get("open") == "forerunner/vr/gesture_options/screen"
    assert widgets["forerunner/vr/fit"].find("on[@event='a']").get("open") == "forerunner/vr/controller_fit/screen"
    pages = {key[:-len("settings")] for key in widgets
             if key.startswith("forerunner/vr/") and key.endswith("/settings")}
    assert len(pages) >= 11
    for base in pages:
        assert widgets[base+"screen"].find(f"child[@widget='{base}settings']") is not None
        rows = widgets[base+"settings"].findall("child")
        for row in rows:
            child = widgets[row.get("widget")]
            assert int(row.get("y")) + int(child.get("height")) <= 410
            for axis, dimension in (("x", "width"), ("y", "height")):
                assert 0 <= int(row.get(axis)) <= int(widgets[base+"settings"].get(dimension)) - int(child.get(dimension)), row.attrib
        assert [row.get("widget") for row in rows[-2:]] == ["forerunner/vr/save", "forerunner/vr/cancel"]
        for row, following in zip(rows[:-2], rows[1:]):
            item = widgets[row.get("widget")]
            if row.get("y") == following.get("y"):
                assert int(row.get("x")) + int(item.get("width")) <= int(following.get("x"))
            else:
                assert int(row.get("y")) + int(item.get("height")) <= int(following.get("y"))
            link = item.find("on[@event='a']")
            if link is not None and link.get("open"):
                assert link.get("open") in {page + "screen" for page in pages}
                continue
            position = item.findall("child")[1]
            spinner = widgets[position.get("widget")]
            for axis, dimension in (("x", "width"), ("y", "height")):
                assert 0 <= int(position.get(axis)) <= int(item.get(dimension)) - int(spinner.get(dimension))
            assert spinner.find("on[@event='created']").get("run") == "port setting load"
            assert len(spinner.get("strings").split("|")) == len(spinner.get("values").split("|"))
            assert spinner.get("setting") not in settings
            settings.add(spinner.get("setting"))
    source = (ROOT / "port/linux/src/port_config.c").read_text()
    assert settings == set(re.findall(r'\{ "(vr\.\w+)", _config_', source))


def test_guide_row_cache_tracks_offers_without_repeating_config_searches(tmp_path):
    from test_hud_button_style import run_c

    src = ROOT / 'port/linux/src'
    rows = (src / 'settings_rows.c').read_text()
    groups = (src / 'settings_rows.h').read_text()
    groups = groups[groups.index("enum"):groups.index("};")+2]
    table = rows[rows.index("enum\n{"):rows.index("/* the Potato preset")]
    lookup = rows[rows.index("static void (*steam_link_action)"):rows.index("const char *settings_row_label")]
    run_c(tmp_path, r"""
#include <assert.h>
#include <string.h>
#define HALO_BGFX 1
#define HALO_LAUNCHER 1
static int probes, available;
static int steam_link_available(void){ return available; }
static void action(void){}
static int config_setting_kind(const char *name){
    probes++;
    return !strcmp(name,"display.theme") ? -1 : 0;
}
""" + groups + table + lookup + r"""
int main(void){
    int mask, group, i, count, before;
    assert(!settings_row_at(-1,0) && !settings_row_at(NUMBER_OF_SETTINGS_GROUPS,0));
    assert(!settings_row_at(0,-1));
    for(mask=0; mask<16; mask++){
        available=mask&1;
        settings_rows_set_steam_link_action(mask&2 ? action : NULL);
        settings_rows_set_workshop_offered((mask&4)!=0);
        for(group=0; group<NUMBER_OF_SETTINGS_GROUPS; group++){
            count=0;
            for(i=0;i<NUMBER_OF_SETTINGS_ROWS;i++){
                const struct settings_row *r=&settings_rows[i];
                if(!(r->groups & (1u<<group)) || !strcmp(r->key,"display.theme"))continue;
                if((mask&3)!=3 && (r->kind==_kind_folder || r->kind==_kind_steam_link))continue;
                if(!(mask&4) && !strcmp(r->key,"game.workshop_maps"))continue;
                assert(settings_row_at(group,count++)==r);
            }
            assert(!settings_row_at(group,count) && settings_row_count(group)==count);
            before=probes;
            for(i=0;i<count;i++)assert(settings_row_at(group,i));
            assert(probes==before);
        }
    }
    return 0;
}
""")


def test_private_recording_settings():
    import xml.etree.ElementTree as ET
    import port_settings

    assets = ROOT / "port/assets/menus"
    name = "main_menu.settings_select.player_setup.player_profile_edit.network_setup.xml"
    assert (assets / "ce" / name).read_text() == "\n".join(port_settings.settings_files()[name])
    menu = ET.parse(assets / "ce" / name)
    pages = (assets / "chupathingy/settings_pages.xml").read_text()
    assert pages == "\n".join(port_settings.chupathingy_settings_pages())
    assert "/view_recordings" in pages
    assert menu.find(".//widget[@setting='network.record_my_games']") is not None
    assert menu.find(".//widget[@setting='network.record_player_view']") is not None
    assert menu.find(".//widget[@setting='network.record_actor_poses']") is not None
    assert menu.find(".//widget[@setting='network.record_game_audio']") is not None
    limit, = menu.findall(".//widget[@setting='network.recordings_megabytes']")
    assert limit.get("values").split("|") == ["512", "1024", "2048", "4096", "8192", "0"]
    assert limit.get("strings").split("|")[-1] == "UNLIMITED"
    for key in ("network.record_public", "network.record_games"):
        assert menu.find(f".//widget[@setting='{key}']") is None


def test_coop_recording_team_score(tmp_path):
    from harness import function
    from test_hud_button_style import run_c

    source = (ROOT / "source/game/game_engine.c").read_text()
    run_c(tmp_path, r"""
#include <assert.h>
#define TRUE 1
struct data_iterator { long datum_index; };
struct player_datum { long team_index; };
static struct engine { long (*get_player_score)(long, int); } test_engine, *game_engine;
static struct player_datum player = {1};
static int player_data;
static void data_iterator_new(struct data_iterator *i, int unused) { i->datum_index = 0; }
static void *data_iterator_next(struct data_iterator *i) { return i->datum_index++ ? 0 : &player; }
static long score(long index, int team) { assert(index == 1 && team); return 19; }
""" + function(source, "game_engine_get_team_score") + r"""
int main(void)
{
    assert(game_engine_get_team_score(1) == 0);
    game_engine = &test_engine;
    assert(game_engine_get_team_score(1) == 0);
    test_engine.get_player_score = score;
    assert(game_engine_get_team_score(1) == 19);
    assert(game_engine_get_team_score(0) == 0);
    return 0;
}
""")
