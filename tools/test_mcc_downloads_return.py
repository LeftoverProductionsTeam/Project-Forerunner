"""Network Setup should round-trip MCC Downloads without committing draft edits."""
import shutil
import subprocess
import xml.etree.ElementTree as ET

import pytest
from harness import ROOT, function, read


def test_downloads_open_before_navigation():
    base = "main_menu.settings_select.player_setup.player_profile_edit.network_setup"
    menus = ROOT / "port/assets/menus/ce"
    target = base.replace(".", "/") + "/mcc_downloads/screen"

    def events(suffix, name):
        tree = ET.parse(menus / (base + suffix + ".xml"))
        row = next(w for w in tree.iter("widget") if w.get("name", "").endswith(name))
        return {e.get("event"): e for e in row.findall("on")}

    for suffix in ("", ".in_game"):
        opener = events(suffix, "/op_mcc_downloads")
        for key in ("a", "start"):
            assert opener[key].get("run") == "port mcc downloads open"
            assert opener[key].get("open") == target
    child = events(".mcc_downloads", target)
    assert child["created"].get("run") == "port mcc downloads open"
    for key in ("b", "back"):
        assert child[key].get("back") == "true"


def test_downloads_return_draft_and_cancel(tmp_path):
    cc = shutil.which("clang") or shutil.which("cc")
    if not cc:
        pytest.skip("no C compiler")
    menu = read("port/linux/game/menu_functions.c")
    end = menu.index("} mcc_downloads_parent;") + len("} mcc_downloads_parent;")
    state = menu[menu.rindex("static struct", 0, end):end]
    methods = ("controller_of", "spinner_item", "settings_each", "descendant", "named",
               "focus_widget", "network_draft_keep", "network_draft_restore",
               "settings_mcc_downloads_open", "settings_views_init", "screen_link_row",
               "settings_view_back")
    source = tmp_path / "downloads_return.c"
    source.write_text(r"""
#include <assert.h>
#include <string.h>
#include <stdio.h>
typedef int boolean;
enum { FALSE, TRUE, NONE = -1, VIEW_NAME_LENGTH = 32 };
static char settings_view[VIEW_NAME_LENGTH];
struct widget_instance {
    const char *name;
    long definition_tag_index;
    short local_player_index, type;
    struct widget_instance *child, *next, *parent, *focused_child;
    struct { struct { short selected_index, number_of_items; } list; } parameters;
};
struct pc_menu_setting { short value_count, loaded_index; };
static struct pc_menu_setting option = {3, 0};
static int downloads, exits;
#define NUMBEROF(a) (sizeof(a)/sizeof(*(a)))
#define pc_menu_setting_get(tag) (&option)
#define mcc_share_menu_open() (++downloads)
#define views_list(widget) (widget)
#define screen_of(widget) (widget)
#define views_show(list, view) ((list)->focused_child = (list)->child)
#define settings_each_in_view(...) assert(0)
#define ui_play_audio_feedback_sound(sound) ((void)0)
#define ui_widget_port_go_back(widget) (++exits)
""" + state + "\n" + "\n".join(function(menu, name) for name in methods) + r"""
int main(void) {
    struct widget_instance list = {.definition_tag_index = 7};
    struct widget_instance link = {.name="op_link_map_sharing", .parent=&list};
    struct widget_instance row = {.name="op_mcc_downloads", .parent=&list};
    struct widget_instance spinner = {.name="setting", .type=2, .definition_tag_index=98, .parent=&list};
    struct widget_instance screen = {.name="screen"};
    boolean deleted = FALSE;
    list.child = &link;
    link.next = &row;
    row.next = &spinner;
    spinner.parameters.list.number_of_items = 3;
    settings_views_init(&list);
    assert(screen_link_row(&row));
    strcpy(settings_view, "map_sharing");
    spinner.parameters.list.selected_index = 2;
    settings_mcc_downloads_open(&row);
    assert(downloads == 0);
    spinner.parameters.list.selected_index = 0; /* fresh widgets on Back */
    settings_mcc_downloads_open(&screen);
    settings_views_init(&list);
    assert(downloads == 1 && !strcmp(settings_view, "map_sharing"));
    assert(list.focused_child == &row && list.parameters.list.selected_index == 1);
    assert(spinner.parameters.list.selected_index == 2 && option.loaded_index == 0);
    settings_view_back(&list, &deleted);
    assert(!deleted && list.focused_child == &link && !strcmp(settings_view, "main"));
    settings_view_back(&list, &deleted);
    assert(deleted && exits == 1);
    spinner.parameters.list.selected_index = 0;
    settings_views_init(&list);
    assert(!strcmp(settings_view, "main") && spinner.parameters.list.selected_index == 0);

    /* Unopened child, unrelated list or another controller must not consume a draft. */
    for (int i = 0; i < 3; i++) {
        strcpy(settings_view, "map_sharing");
        spinner.parameters.list.selected_index = 1;
        settings_mcc_downloads_open(&row);
        if (i != 0) settings_mcc_downloads_open(&screen);
        if (i == 1) list.definition_tag_index++;
        if (i == 2) list.local_player_index++;
        spinner.parameters.list.selected_index = 0;
        settings_views_init(&list);
        assert(!strcmp(settings_view, "main") && spinner.parameters.list.selected_index == 0);
    }
    return 0;
}
""")
    binary = tmp_path / "downloads_return.exe"
    subprocess.run([cc, "-std=c99", "-Wall", "-Werror", str(source), "-o", str(binary)],
                   check=True, timeout=30)
    subprocess.run([str(binary)], check=True, timeout=10)
