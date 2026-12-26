"""Exercise the Chupathingy host list with and without the optional team margin."""
import shutil
import subprocess

import pytest
from harness import function, read


def test_host_kill_feed_rule(tmp_path):
    menu = read("port/linux/game/menu_functions.c")
    cc = shutil.which("clang") or shutil.which("cc")
    if not cc:
        pytest.skip("no C compiler")
    # Keep the real row declarations, visibility, scrolling and input mapping.
    start = menu.index("#define HOST_SETUP_ROWS")
    declarations = menu[start:menu.index("long config_integer(", start)]
    rows = "\n".join(function(menu, name) for name in ("host_rules_row", "host_setup_rows", "host_row_of"))
    update = function(menu, "host_update")
    scroll = update[update.index("if (focused != NONE"):update.index("host_setup.focused = focused;")]

    def rule_case(name, rule="kill_feed"):
        return function(menu, name).split(f"case _host_row_{rule}:", 1)[1].split("return TRUE;", 1)[0]

    def setting(name, key="kill_feed"):
        body = function(menu, name)
        assert "display.kill_feed" not in body and "display.shield_look" not in body
        statement, = (line for line in body.splitlines() if f'"network.{key}"' in line)
        return statement

    source = tmp_path / "host_rules.c"
    source.write_text(r"""
#include <assert.h>
#include <string.h>
#include <wchar.h>
typedef int boolean;
enum { FALSE, TRUE, NONE = -1, ROW_TEXT_LENGTH = 64 };
#define NUMBEROF(a) (sizeof(a)/sizeof((a)[0]))
#define MAX(a,b) ((a)>(b)?(a):(b))
#define PIN(v,a,b) ((v)<(a)?(a):(v)>(b)?(b):(v))
#define host_listing_shown() FALSE
#define list_scrolls_at_end() TRUE
#define focus_row(list,row) ((void)(row))
#define sibling_index(row) ((row)->slot)
#define ustrncpy wcsncpy
struct widget_instance {short slot;};
static struct {boolean game_private;} multiplayer;
static int saved;
#define config_boolean(key) saved
#define config_default(key,text,size) (strcpy(text,!strcmp(key,"network.kill_feed") ? "true" : "false"),1)
#define host_write(key,value) (saved = !strcmp(value, "true"))
""" + declarations + rows + r"""
int main(void)
{
    struct widget_instance row = {HOST_SETUP_ROWS - 1};
    short focused = row.slot, slots = HOST_SETUP_ROWS;
    wchar_t text[ROW_TEXT_LENGTH];
    assert(host_setup.kill_feed && !wcscmp(host_row_labels[_host_row_kill_feed], L"KILL FEED:"));
    assert(!host_setup.allow_shield_look && !wcscmp(host_row_labels[_host_row_shield_look], L"SHIELD LOOK:"));
    host_setup.rules_open = TRUE;
    host_setup_rows();
    assert(host_setup.row_count == slots + 1 && host_row_of(&row) == _host_row_kill_feed);
    host_setup.team_change = 1;
    host_setup_rows();
    assert(host_setup.row_count == slots + 2 && host_row_of(&row) == _host_row_follow_camera);
    host_setup.focused = focused - 1;
""" + scroll + r"""
    assert(host_setup.first == 1 && host_row_of(&row) == _host_row_kill_feed);
    host_setup.focused = focused;
    focused = row.slot;
""" + scroll + r"""
    assert(host_setup.first == 2 && host_row_of(&row) == _host_row_item_respawn);
    row.slot = focused;
    assert(host_row_of(&row) == _host_row_kill_feed);
""" + rule_case("host_setup_value") + r"""
    assert(!wcscmp(text, L"PLAYER'S CHOICE"));
""" + rule_case("host_setup_change") + rule_case("host_setup_value") + r"""
    assert(!wcscmp(text, L"FORCED OFF"));
    saved = 1;
""" + setting("host_setup_start") + r"""
    assert(!saved);
    {
        char text[32];
""" + setting("host_setup_defaults") + r"""
        assert(host_setup.kill_feed && !saved);
    }
""" + setting("host_setup_read") + r"""
    assert(!host_setup.kill_feed);
    row.slot = 3;
    assert(host_row_of(&row) == _host_row_shield_look);
    host_setup.shield_effects = 3;
""" + rule_case("host_setup_value", "shield_look") + r"""
    assert(!wcscmp(text, L"CLASSIC ONLY"));
""" + rule_case("host_setup_change", "shield_look") + rule_case("host_setup_value", "shield_look") + r"""
    assert(!wcscmp(text, L"PLAYER'S CHOICE"));
""" + setting("host_setup_start", "allow_shield_look") + r"""
    assert(saved);
    {
        char text[32];
""" + setting("host_setup_defaults", "allow_shield_look") + r"""
        assert(!host_setup.allow_shield_look && saved);
    }
""" + setting("host_setup_read", "allow_shield_look") + r"""
    assert(host_setup.allow_shield_look && !host_setup.kill_feed && host_setup.shield_effects == 3);
    return 0;
}
""")
    binary = tmp_path / "host_rules"
    subprocess.run([cc, "-std=c99", str(source), "-o", str(binary)], check=True, timeout=30)
    subprocess.run([str(binary)], check=True, timeout=10)
