"""Compile the score and carnage name renderer against a fixed-width, clipped font."""
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parent))
from harness import function, read  # noqa: E402


STUBS = r"""
#include <assert.h>
#include <stddef.h>
#include <string.h>
#include <wchar.h>
typedef int boolean;
typedef unsigned char byte;
typedef float real;
typedef struct { real alpha, red, green, blue; } real_argb_color;
typedef struct { short x0, y0, x1, y1; } rectangle2d;
struct player_datum { wchar_t name[12]; int local_player_index; struct { int machine_index; } network_player_data; };
enum { NONE = -1, FALSE, TRUE, SHORT_MAX = 32767, CHAT_TEXT_SIZE = 64 };
#define NUMBEROF(x) (sizeof(x) / sizeof((x)[0]))
#define MIN(a,b) ((a) < (b) ? (a) : (b))
#define MAX(a,b) ((a) > (b) ? (a) : (b))
#define csmemcpy memcpy
#define bots_machine_is_bot(index) ((index) == 7)
#define draw_string_set_draw_mode(font,style,alignment,flags,c) draw_string_set_color(c)
static unsigned long revision;
static unsigned long config_changes(void) { return revision; }
static const char *config_string(const char *key) {
    assert(!strcmp(key, "display.chat_style"));
    return revision == 1 ? "white" : "colors";
}
static rectangle2d column = {125, 54, 250, 80};
static real_argb_color base = {0.75f, 0.8f, 0.4f, 0.4f}, ink, colors[12];
static short starts[12], draws;
static wchar_t drawn[12][64];
static void draw_string_set_color(const real_argb_color *color) { ink = *color; }
static void draw_unicode_string_compute_bounds(const rectangle2d *bounds, const wchar_t *text,
                                              rectangle2d *measured, rectangle2d *cursor) {
    cursor->x0 = bounds->x0 + 2 + 8 * wcslen(text); /* 2px leading, then 8px per glyph */
}
static void rasterizer_draw_unicode_string(const rectangle2d *bounds, const rectangle2d *clip,
                                           void *cursor, short extra, const wchar_t *text) {
    assert(clip == &column && bounds->x0 >= clip->x0 && bounds->x0 < clip->x1);
    assert(bounds->y0 == clip->y0 && bounds->y1 == clip->y1 && bounds->x1 > clip->x1);
    assert(ink.alpha == base.alpha && draws < 12);
    starts[draws] = bounds->x0;
    colors[draws] = ink;
    wcscpy(drawn[draws++], text);
}
"""

LOBBY = r"""
#define HALO_GAME_BROWSER
#define LOBBY_ROWS 1
#define ROW_TEXT_LENGTH 64
#define PROFILE_NAME_LENGTH 33
#define PREGAME_PROFILE_NAME_LENGTH 33
#define PREGAME_MACHINE_NAME_SHOWN 13
#define ustrncpy wcsncpy
#define ustrlen wcslen
#define usnprintf(out,n,fmt,...) swprintf(out,n,(!wcscmp(fmt,L"%s") ? L"%ls" : \
    !wcscmp(fmt,L"%s  (%s)") ? L"%ls  (%ls)" : L"  [P%d]"),__VA_ARGS__)
struct network_player { wchar_t name[12]; short team_index, machine_index, controller_index; };
struct network_game {
    struct network_player players[2];
    struct { wchar_t name[32]; } machines[1];
    struct { struct { int teams; } universal_variant; } variant;
};
struct widget_instance {
    struct widget_instance *child, *next, *focused_child;
    const char *name;
    int disabled;
};
static struct network_game session;
static struct { short lobby_first; } multiplayer;
static struct network_player *lobby_players[] = {&session.players[0]};
static int lobby_player_count=1, locals=1, use_profile, custom;
static long lobby_name_tint[1];
#define network_player_is_valid(p) ((p)->name[0])
#define network_game_client_get_game(c) (&session)
#define lobby_local_player_count() locals
#define network_game_client_get_local_machine_index() 1
#define named(row,text,index) (row)
#define text_color_clear(widget) (custom=0)
#define text_color_set(widget,r,g,b) (custom=1, ink.red=(r), ink.green=(g), ink.blue=(b))
static int profile_names_player(long index, wchar_t *text, long size) {
    if (use_profile) wcscpy(text, L"^1Profile");
    return use_profile;
}
"""

LOBBY_TEST = r"""
static void lobby_test(void) {
    struct widget_instance row = {0}, list = {0};
    struct network_player *player = lobby_players[0];
    wchar_t text[64], machine[33], raw[12];
    row.name="list_item_1"; list.child=&row;
    player->machine_index=1;
    wcscpy(player->name,L"^4Guest");
    wcscpy(session.machines[0].name,L"^2Host");
    #define refresh() do { lobby_row_text(0, text); lobby_rows_color(&list, &session); } while(0)
    refresh();
    assert(!wcscmp(text,L"Guest") && custom && ink.blue==1 && ink.red==0);
    assert(!wcscmp(pregame_machine_name(&session,1,session.machines[0].name,machine),L"Host"));
    assert(!wcscmp(session.machines[0].name,L"^2Host") && !wcscmp(player->name,L"^4Guest"));
    list.focused_child=&row; refresh(); assert(!custom);
    list.focused_child=NULL; row.disabled=1; refresh(); assert(!custom);
    row.disabled=0; locals=2; refresh(); assert(!custom && !wcscmp(text,L"Guest  [P1]"));
    locals=1; session.variant.universal_variant.teams=1; refresh();
    assert(custom && ink.red==1 && !wcscmp(text,L"Guest  (RED)"));
    session.variant.universal_variant.teams=0;
    use_profile=1; refresh();
    assert(custom && ink.red==1 && !wcscmp(text,L"Profile"));
    assert(!wcscmp(pregame_machine_name(&session,1,session.machines[0].name,machine),L"Profile"));
    use_profile=0; revision=1; refresh(); assert(!custom && !wcscmp(text,L"Guest"));
    revision=2; wcscpy(player->name,L"^2A^4B^^"); refresh(); assert(!custom && !wcscmp(text,L"AB^"));
    wmemcpy(raw,L"^1ABCDEFGHIJ",12);
    assert(!wcscmp(pregame_player_name(0,raw,12,NONE,machine,17),L"ABCDEFGHIJ"));
    revision=0;
}
"""

TEST = r"""
int main(void) {
    struct player_datum player = {0};
    wchar_t plain[15];
    #define paint(text) network_chat_draw_score_name(&player, text, plain, NUMBEROF(plain), &column, 8, &base)
    lobby_test();
    assert(NUMBEROF(quake_colors) == 90);
    assert(!paint(L"Plain") && !wcscmp(plain, L"Plain"));
    assert(!paint(L"bad^") && !wcscmp(plain, L"bad^"));
    assert(!paint(L"^1^2") && !wcscmp(plain, L"^1^2"));
    assert(!paint(L"^\u03B1") && !wcscmp(plain, L"^\u03B1"));
    player.local_player_index = NONE;
    player.network_player_data.machine_index = 7;
    assert(!paint(L"^2BOT") && !wcscmp(plain, L"^2BOT") && !draws);
    player.network_player_data.machine_index = 1;
    assert(paint(L"A^1BC^;D^^") && !wcscmp(plain, L"ABCD^"));
    assert(draws == 3 && starts[0] == 125 && starts[1] == 133 && starts[2] == 149);
    assert(!wcscmp(drawn[1], L"BC") && !wcscmp(drawn[2], L"D^"));
    assert(colors[0].red == base.red && colors[1].red == 1 && colors[1].blue == 0);
    assert(colors[2].red == base.red && ink.red == base.red);
    revision++;
    draws = 0;
    assert(paint(L"^2Al^QB") && draws == 1 && !wcscmp(drawn[0], L"AlB") && colors[0].green == base.green);
    revision++;
    draws = 0;
    assert(paint(L"^2Al^QB") && draws == 2 && colors[0].green == 1 && colors[1].red == 124.0f / 255.0f);
    column.x1 = column.x0 + 9;
    draws = 0;
    wmemcpy(player.name, L"^1ABCD^2EFGH", 12); /* full, unterminated native name */
    assert(paint(player.name) && !wcscmp(plain, L"ABCDEFGH") && draws == 1 && !wcscmp(drawn[0], L"ABCD"));
    assert(ink.red == base.red);
    assert(!paint(L"1234567890123456789") && !wcscmp(plain, L"12345678901234"));
    return 0;
}
"""


def test_scoreboard_and_carnage_colors(tmp_path):
    cc = shutil.which("clang") or shutil.which("cc") or shutil.which("gcc")
    if not cc:
        pytest.skip("no C compiler")
    chat = read("port/linux/game/network_chat.c")
    game = read("source/game/game_engine.c")
    assert game.count("= network_chat_draw_score_name(") == 2
    code = "\n".join(function(chat, name) for name in
                     ("chat_lower", "chat_names_equal", "chat_style_white", "chat_string_width"))
    runs = chat[chat.index("/* Scoreboard and carnage report name runs"):chat.index("/* a line laid out in a column")]
    source, binary = tmp_path / "name.c", tmp_path / "name"
    menu = read("port/linux/game/menu_functions.c")
    stock = read("source/interface/ui_widget_game_data_input_functions.c")
    lobby = "\n".join([function(menu, "lobby_row_text"), function(menu, "lobby_rows_color"),
                       function(stock, "pregame_player_name"), function(stock, "pregame_machine_name")])
    source.write_text(STUBS + code + "\n" + runs + LOBBY + lobby + LOBBY_TEST + TEST)
    subprocess.run([cc, "-std=gnu11", "-Wall", "-Werror", str(source), "-o", str(binary)],
                   check=True, timeout=30)
    subprocess.run([str(binary)], cwd=tmp_path, check=True, timeout=10)
