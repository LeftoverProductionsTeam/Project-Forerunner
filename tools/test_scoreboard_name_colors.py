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

TEST = r"""
int main(void) {
    struct player_datum player = {0};
    wchar_t plain[15];
    #define paint(text) network_chat_draw_score_name(&player, text, plain, NUMBEROF(plain), &column, 8, &base)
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
    source.write_text(STUBS + code + "\n" + runs + TEST)
    subprocess.run([cc, "-std=gnu11", "-Wall", "-Werror", str(source), "-o", str(binary)],
                   check=True, timeout=30)
    subprocess.run([str(binary)], cwd=tmp_path, check=True, timeout=10)
