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


def test_audio_and_video_rows_fit_before_help():
    from port_settings import SCREENS, _layout

    for name in ("video_settings", "audio_settings"):
        spec = SCREENS[name]
        assert spec["help_top"] + spec["help_height"] <= 414
        entries, _, _ = _layout(spec)
        for kind, *entry in entries:
            if kind not in ("row", "link"):
                continue
            for _, position in entry[2]:
                assert 73 + position * spec["spacing"] + 28 <= spec["help_top"], entry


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
    for base in ("forerunner/vr/", "forerunner/vr/hands/"):
        assert widgets[base+"screen"].find(f"child[@widget='{base}settings']") is not None
        rows = widgets[base+"settings"].findall("child")
        assert [row.get("widget") for row in rows[-2:]] == ["forerunner/vr/save", "forerunner/vr/cancel"]
        for row, following in zip(rows[:-2], rows[1:]):
            item = widgets[row.get("widget")]
            assert int(row.get("y")) + int(item.get("height")) <= int(following.get("y"))
            if item.get("name") == "forerunner/vr/more":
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
