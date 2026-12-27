"""Host profile and external file selection share one bounded cursor."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import read, function
from test_hud_button_style import run_c


def test_file_rows_do_not_enter_playlist_editor():
    menu = read("port/linux/game/menu_functions.c")
    assert "!host_setup.file_choice" in function(menu, "host_update")
    shortcut = function(menu, "host_edit")
    assert shortcut.index("host_setup.file_choice") < shortcut.index("HOST_EDIT_SCREEN")
    accept = function(menu, "host_row_a")
    assert accept.index("gametype_choose_file(") < accept.index("HOST_EDIT_SCREEN")
    choose = function(menu, "gametype_choose_file")
    assert choose.index("gametype_files_read_game(") < choose.index("ui_widget_port_game_variant_set(")
    assert "playlist_profile" not in choose
    source = read("port/linux/game/gametype_files.c")
    legacy = source[source.index("#define BLAM_NAME_CUT"):source.index("void gametype_files_import(")]
    assert "opence_files[" not in legacy


def test_cycle_files_and_profiles(tmp_path):
    source = read("port/linux/game/menu_functions.c")
    run_c(tmp_path, r"""
#include <assert.h>
#include <wchar.h>
#define HALO_GAME_BROWSER 1
#define NONE (-1)
#define TRUE 1
#define FALSE 0
#define MAXIMUM_GAMETYPES 2
typedef int boolean;
static struct { short file_choice; } host_setup;
static short profile_count = 2, last_used, file_count = 2;
static int applied, missing, failures, reads;
static short ui_widget_port_gametypes(long *ids, short capacity, short *last) {
    assert(capacity == 2);
    ids[0] = 100; ids[1] = 101; *last = last_used;
    return profile_count;
}
static int ui_widget_port_gametype_choose(long id) {
    assert(id == 100 || id == 101);
    last_used = id - 100;
    applied = id;
    return TRUE;
}
static short gametype_files_opence_count(void) { return file_count; }
static int gametype_choose_file(int index) {
    assert(index >= 0 && index < file_count);
    reads++;
    if (missing & (1 << index)) return FALSE;
    applied = 200 + index;
    return TRUE;
}
static void host_message(const wchar_t *s) { assert(*s); failures++; }
""" + function(source, "host_step") + function(source, "host_cycle_gametype") + r"""
int main(void) {
    long ids[2];
    assert(host_cycle_gametype(ids, -1) && applied == 201 && host_setup.file_choice == 2);
    assert(host_cycle_gametype(ids, -1) && applied == 200);
    assert(host_cycle_gametype(ids, -1) && applied == 101 && !host_setup.file_choice);
    missing = 1;
    assert(host_cycle_gametype(ids, 1) && applied == 201 && failures == 1);
    assert(host_cycle_gametype(ids, 1) && applied == 100 && !host_setup.file_choice);
    profile_count = 0; missing = 3; reads = 0;
    assert(!host_cycle_gametype(ids, 1) && reads == 2 && applied == 100);
    missing = 0;
    assert(host_cycle_gametype(ids, 1) && applied == 200);
    host_setup.file_choice = 0; file_count = 0;
    assert(!host_cycle_gametype(ids, -1));
    return 0;
}
""")
