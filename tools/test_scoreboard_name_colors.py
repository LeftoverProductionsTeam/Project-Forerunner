"""Exercise bounded CE player labels, native HUD glyphs and scoreboard ink."""
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parent))
from harness import function, macro, read, structure  # noqa: E402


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
static rectangle2d column = {125, 54, 250, 80}, scaled_clip = {93, 40, 186, 60};
static const rectangle2d *viewport = &column;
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
    assert(clip == viewport && bounds->x0 >= column.x0 && bounds->x0 < column.x1);
    assert(bounds->y0 == column.y0 && bounds->y1 == column.y1 && bounds->x1 > column.x1);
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

HUD = r"""
#include <limits.h>
typedef unsigned long pixel32;
typedef unsigned short word;
#define ustrncmp wcsncmp
#define csmemset memset
#define DATUM_INDEX_TO_IDENTIFIER(x) ((x)>>16)
#define DATUM_INDEX_TO_ABSOLUTE_INDEX(x) ((x)&65535)
#define FIRST 65536
#define SECOND 65537
static struct player_datum peers[2];
#define player_get(x) (&peers[(x)-FIRST])
#define player_try_and_get(x) ((x)==FIRST || (x)==SECOND ? player_get(x) : NULL)
enum { NUMBER_OF_HUD_MESSAGES_PER_DATUM=4, NUMBER_OF_HUD_MESSAGING_DATUMS=4 };
struct hud_messaging_datum_definition {
    struct hud_message_definition messages[4];
    boolean leave_first_line_blank;
};
static struct {
    struct hud_messaging_datum_definition message_data[4];
    short magic_number;
} hud;
#define hud_messaging_globals (&hud)
#define game_time_get() (hud.magic_number+1)
static pixel32 hud_message_tints[4][4][HUD_MESSAGE_TEXT_CAPACITY];

/* Feed two segments of the same line through the native glyph code. */
#define SHORT_MIN (-32768)
typedef struct {short x,y;} point2d;
struct parse_string_state {short string_index;};
struct font_character {short bitmap_origin_x, bitmap_origin_y, bitmap_width, bitmap_height, character_width;};
static struct font_character glyph={0,0,1,1,1};
static struct {short highlight_start_index,highlight_stop_index;} font_drawing_globals;
#define parse_string_new(...) ((void)0)
#define parse_unicode_string(s) ((s)->string_index++)
#define font_get_character_by_ascii_code(f,c) (&glyph)
#define draw_character_proc int
static pixel32 pixels[HUD_MESSAGE_TEXT_CAPACITY];
#define draw_character(state,font,char_data,ink,...) (pixels[(state)->string_index-1]=(ink))
#define rasterizer_draw_unicode_string(b,c,p,h,s) draw_hud_segments(s)
static void draw_hud_segments(const wchar_t *s);
"""

HUD_TEST = r"""
static void draw_hud_segments(const wchar_t *s) {
    point2d p={0};
    if (!*s) return;
    draw_unicode_string_partial(0,&p,NULL,NULL,0x5A112233,s,0,1);
    draw_unicode_string_partial(0,&p,NULL,NULL,0x5A112233,s,1,(short)wcslen(s));
}
#undef rasterizer_draw_unicode_string
static void hud_test(void) {
    pixel32 t[HUD_MESSAGE_TEXT_CAPACITY];
    wchar_t line[96], label[EVENT_PROFILE_NAME_LENGTH];
    struct hud_message_definition *rows=hud.message_data[0].messages, swap;
    wcscpy(peers[0].name,L"^1Red");
    wcscpy(peers[1].name,L"^2G^0x");
    peers[1].local_player_index=NONE;
    assert(game_engine_player_label(SECOND,label,t)==2 && !wcscmp(label,L"Gx"));
    assert(t[0]==0xff00ff00 && t[1]==0xff000000);
    wcscpy(line,L"^1Red hit ^2G^0x. ^3literal");
    assert(feed_name_tints(FIRST,SECOND,line,t));
    assert(!wcscmp(line,L"Red hit Gx. ^3literal"));
    assert(!wcscmp(peers[0].name,L"^1Red") && !wcscmp(peers[1].name,L"^2G^0x"));
    hud_print_message_tinted(0,line,t);
    hud_print_message(0,L"Plain");
    swap=rows[0]; rows[0]=rows[1]; rows[1]=swap; /* Native qsort moves the index. */
    assert(!rows[0].tint_index && rows[1].tint_index==1);
    hud_print_message_tinted(0,line,t);
    assert(rows[2].tint_index==2);
    t[0]=0xff0000ff;
    hud_print_message_tinted(1,line,t);
    assert(hud_message_tints[1][0][0]==0xff0000ff);
    draw_unicode_string_tinted(NULL,rows[1].text,hud_message_tints[0][0],HUD_MESSAGE_TEXT_CAPACITY);
    assert(pixels[0]==0x5aff0000 && pixels[2]==0x5aff0000 && pixels[3]==0x5a112233);
    assert(pixels[8]==0x5a00ff00 && pixels[9]==0x5a000000 && pixels[10]==0x5a112233);
    draw_unicode_string_tinted(NULL,L"",t,1);
    assert(!unicode_tint.string && !unicode_tint.tints);
    draw_hud_segments(rows[1].text);
    assert(pixels[0]==0x5a112233 && pixels[9]==0x5a112233);
    peers[1].network_player_data.machine_index=7;
    assert(!game_engine_player_label(SECOND,label,t) && !wcscmp(label,L"^2G^0x"));
    wcscpy(peers[0].name,L"^1A^");
    wcscpy(line,L"^1A^2 died");
    assert(feed_name_tints(FIRST,10,line,t) && !wcscmp(line,L"A^2 died") && !t[2]);
    wcscpy(peers[0].name,L"^1Red");
    wmemset(line,L'.',59);
    wcscpy(line+59,L"^1Red left");
    assert(feed_name_tints(FIRST,NONE,line,t));
    assert(wcslen(line)==62 && !wcscmp(line+59,L"Red") && t[61]==0xffff0000);
    use_profile=1;
    assert(game_engine_player_label(FIRST,label,t)==7 && !wcscmp(label,L"Profile"));
    use_profile=0;
}
"""

TEST = r"""
int main(void) {
    struct player_datum player = {0};
    wchar_t plain[15];
    #define paint(text) network_chat_draw_score_name(&player, text, plain, NUMBEROF(plain), &column, viewport, 8, &base)
    lobby_test();
    hud_test();
    assert(NUMBEROF(quake_colors) == 90);
    assert(!paint(L"Plain") && !wcscmp(plain, L"Plain"));
    assert(!paint(L"bad^") && !wcscmp(plain, L"bad^"));
    assert(!paint(L"^1^2") && !wcscmp(plain, L"^1^2"));
    assert(!paint(L"^\u03B1") && !wcscmp(plain, L"^\u03B1"));
    player.local_player_index = NONE;
    player.network_player_data.machine_index = 7;
    assert(!paint(L"^2BOT") && !wcscmp(plain, L"^2BOT") && !draws);
    player.network_player_data.machine_index = 1;
    viewport = &scaled_clip; /* scoreboard uses a scaled viewport, unlike postgame */
    assert(paint(L"A^1BC^;D^^") && !wcscmp(plain, L"ABCD^"));
    assert(draws == 3 && starts[0] == 125 && starts[1] == 133 && starts[2] == 149);
    assert(!wcscmp(drawn[1], L"BC") && !wcscmp(drawn[2], L"D^"));
    assert(colors[0].red == base.red && colors[1].red == 1 && colors[1].blue == 0);
    assert(colors[2].red == base.red && ink.red == base.red);
    viewport = &column;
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
    hud = read("source/interface/hud_messaging.c")
    draw = read("source/text/draw_string.c")
    labels = "\n".join([
        macro(read("source/game/game_engine.h"), "EVENT_PROFILE_NAME_LENGTH"),
        macro(read("source/interface/hud_messaging.h"), "HUD_MESSAGE_TEXT_CAPACITY"),
        structure(hud, "hud_message_definition"), HUD,
        function(read("source/text/unicode.c"), "ustrncpy_terminated"),
        *(function(game, name) for name in ("scoreboard_player_name", "player_name_tints",
                                          "game_engine_player_label", "feed_name_tints")),
        *(function(hud, name) for name in ("find_free_hud_message", "hud_print_message_tinted", "hud_print_message")),
        structure(draw, "unicode_tint_run"), "static struct unicode_tint_run unicode_tint;",
        function(draw, "draw_unicode_string_tinted"), function(draw, "draw_unicode_string_partial"), HUD_TEST])
    source.write_text(STUBS + code + "\n" + runs + LOBBY + lobby + LOBBY_TEST + labels + TEST)
    subprocess.run([cc, "-std=gnu11", "-Wall", "-Werror", str(source), "-o", str(binary)],
                   check=True, timeout=30)
    subprocess.run([str(binary)], cwd=tmp_path, check=True, timeout=10)
