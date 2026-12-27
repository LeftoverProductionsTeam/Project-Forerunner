"""Online Games (port/linux/game/browser_screen.c) lists the same games as
the Server Browser (menu_functions.c): browser_get_games (port/linux/src/
browser.c) has room for every game the list sends, co-op ones too, and
then for the games heard only on the brokers; and a game with a password,
which only the brokers have, is listed with its lock and asked for its
password, not dropped."""
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
BROWSER_H = (ROOT / "port" / "linux" / "src" / "browser.h").read_text(encoding="utf-8")
BROWSER_C = (ROOT / "port" / "linux" / "src" / "browser.c").read_text(encoding="utf-8")
MENUS = (ROOT / "port" / "linux" / "game" / "menu_functions.c").read_text(encoding="utf-8")
SCREEN = (ROOT / "port" / "linux" / "game" / "browser_screen.c").read_text(encoding="utf-8")


def function(source, name):
    # (its definition, not a declaration ending in ";")
    start = re.search(r"^(?:static )?[a-z][^;\n]*\b" + name + r"\((?![^\n]*;)", source, re.M).start()
    body = source.index("\n{", start)
    end = source.index("\n}\n", body)
    return source[body:end]


def desktop_maximum():
    # (the native builds' cap: the #else of the console's limits)
    match = re.search(r"#ifdef HALO_PORT_CONSOLE_LIMITS\n#define BROWSER_MAXIMUM_GAMES (\d+)\n#else\n"
                      r"#define BROWSER_MAXIMUM_GAMES (\d+)\n#endif", BROWSER_H)
    assert match, "BROWSER_MAXIMUM_GAMES: a console's cap and the native builds'"
    return int(match.group(2))


def test_room_for_the_server_browsers_games():
    lobby = int(re.search(r"#define LOBBY_BROWSER_GAMES (\d+)", MENUS).group(1))
    assert desktop_maximum() >= lobby


def test_answer_holds_every_game():
    assert re.search(r"RESPONSE_SIZE = BROWSER_MAXIMUM_GAMES \* (\d+)", BROWSER_C)
    per_game = int(re.search(r"RESPONSE_SIZE = BROWSER_MAXIMUM_GAMES \* (\d+)", BROWSER_C).group(1))
    # (a line is about 150 bytes; a full roster makes it longer)
    assert per_game >= 512


def test_password_listings_kept():
    body = function(BROWSER_C, "add_direct")
    assert "listing->locked ||" not in body, "a listing with a password is dropped"
    assert "game->locked = listing->locked;" in body


def test_listings_lock_survives_add_known():
    body = function(BROWSER_C, "add_known")
    direct = body.index("if (games[index].direct)")
    assert body.index("games[index].locked = 0;") > direct


def test_online_games_asks_for_the_password():
    body = function(SCREEN, "join_selected")
    assert "if (game->locked)" in body and "password_open(game);" in body
    assert "browser_unlock_game(" in function(SCREEN, "password_join")


def test_no_cutouts_under_another_screen():
    # (#1048: the pictures from the game's bitmaps are drawn under the
    # overlay, in a hole cut in it, and the hole is the whole overlay's: with
    # the Delta Guide, or another screen drawn after this one, open over the browser
    # they showed through it. Neither the hole nor the picture then)
    covered = function(SCREEN, "browser_screen_covered")
    for screen in ("guide_active()", "profile_screen_active()", "controls_screen_active()",
                   "moderation_screen_active()", "invite_prompt_active()"):
        assert screen in covered
    # (the definition, after a forward declaration over two lines)
    start = SCREEN.index("static void draw_bitmap_picture(\n")
    picture = SCREEN[SCREEN.index("\n{", start):SCREEN.index("\n}\n", start)]
    assert picture.index("if (browser_screen_covered())\n\t\treturn;") < picture.index("ui_overlay_cutout(")
    assert picture.index("if (browser_screen_covered())") < picture.index("draw_bitmap_in_rect(")
    # (the browser's only cut-out)
    assert SCREEN.count("ui_overlay_cutout(") == 1
    # (the profile screen's Spartan, the other cut-out, the same way)
    profile = (ROOT / "port" / "linux" / "game" / "profile_screen.c").read_text(encoding="utf-8")
    assert "guide_active()" in function(profile, "profile_screen_covered")
    spartan = function(profile, "draw_spartan")
    assert spartan.index("profile_screen_covered()") < spartan.index("ui_overlay_cutout(")
    assert profile.count("ui_overlay_cutout(") == 1


def test_filter_words_never_say_all():
    """(#1150) Online Games opened on CHUPATHINGY + PUBLIC while its footer
    said "FILTER: ALL": the filter is co-op's, not the views', so its button
    says what it does with co-op games, in Online Games and in Join Game"""
    labels = re.search(r"labels\[BROWSER_LIST_FILTERS\] = \{([^}]*)\}", function(BROWSER_C, "browser_list_filter_label"))
    words = re.findall(r'"([^"]*)"', labels.group(1))
    assert words == ["CO-OP: SHOWN", "CO-OP: HIDDEN", "CO-OP: ONLY"]
    assert not any("ALL" in word for word in words)
    assert 'snprintf(filter_word, sizeof(filter_word), "=%s", browser_list_filter_label());' in SCREEN
    assert "browser_list_filter_label()" in function(MENUS, "browser_update")
    assert "FILTER: %s" not in SCREEN and "FILTER: %s" not in MENUS


def test_tabs_fit_and_read_over_the_background():
    """(#1150) the OPENCE tab's name was lost over the menus' moving
    background: each tab not shown has a dark backing, and the tabs fit
    between LB and RB"""
    tabs = function(SCREEN, "draw_tabs")
    assert "if (total > right - left && total > 0.0f)" in tabs
    shown = tabs.index("if (view == browser_screen.view)")
    other = tabs.index("ui_overlay_rect(x, TABS_Y, width, TABS_HEIGHT, 6,", shown)
    assert other < tabs.index("ui_overlay_text(UI_FONT_MENU, size, x + width * 0.5f", other)


def test_selection_stays_on_its_game():
    """(#1150) a refresh keeps the selection on its game as the order
    changes: by its invite, or by its host's key hash (the invite's first
    half) when its token is new"""
    fetch = function(SCREEN, "fetch_games")
    assert "!strcmp(browser_screen.games[index].invite, invite)" in fetch
    assert "same_key_hash(browser_screen.games[index].invite, invite)" in fetch
    # (the exact invite before the same host's other listing)
    assert fetch.index("if (index < browser_screen.count)") < fetch.index("else if (same_host != NONE)")
    same = function(SCREEN, "same_key_hash")
    assert "BROWSER_INVITE_LENGTH / 2" in same


def test_online_games_fetch_pacing_and_download_rejoin(tmp_path):
    from harness import function as definition
    from test_mcc_progress import run_c
    # Exercise the real list and join handoff with a changing provider.
    interval = re.search(r"BROWSER_SCREEN_FETCH_MILLISECONDS = (\d+)", SCREEN)[1]
    assert "fetch_games_if_due();" in function(SCREEN, "browser_screen_process")
    run_c(tmp_path, "#define BROWSER_SCREEN_FETCH_MILLISECONDS " + interval + "\n" + r"""
#include <assert.h>
#include <string.h>
#ifndef _WIN32
#include <strings.h>
#define _strnicmp strncasecmp
#endif
typedef int boolean;
enum {NONE=-1,FALSE=0,TRUE=1,_view_all=0,BROWSER_INVITE_LENGTH=8,BROWSER_MAXIMUM_GAMES=6};
struct browser_game {char invite[9], map[12]; int players, opence_server, pinned;};
static struct browser_game rows[]={
    {"aaaa1111","one",1}, {"bbbb1111","two",3}, {"cccc1111","three",3},
    {"dddd1111","empty",0,1}, {"eeee1111","hidden",5}
};
static struct {
    struct browser_game games[BROWSER_MAXIMUM_GAMES+1];
    int selected,count,listed,listed_players,empty_count,empty_open,folds,fold_row,view;
    unsigned long fetch_time;
    int fetch_deferred,offer_workshop;
    char offer_join_invite[9];
} browser_screen;
static unsigned long now;
static int calls, lookups, defer, joins;
static const char *status;
#define csstrncpy strncpy
#define csmemset memset
#define platform_log(...) ((void)0)
#define set_status(text) (status=(text))
#define browser_pin_state(invite) 0
#define view_has(game) 1
#define browser_list_filter_allows(map) strcmp((map),"hidden")
static int view_folds(void) { ++lookups; return 1; }
static unsigned long system_milliseconds(void) { return now; }
static int browser_get_games(struct browser_game *out, int capacity) {
    assert(capacity >= 5);
    ++calls;
    memcpy(out,rows,sizeof(rows));
    return 5;
}
static int name_opence_mcc_maps(struct browser_game *games,int count,const char *priority,long length) {
    return count-(defer && !priority);
}
static void join_selected(void) {
    assert(!strcmp(browser_screen.games[browser_screen.selected].invite,"AAAA2222"));
    ++joins;
}
""" + "\n".join(definition(SCREEN, name) for name in ("folded_game", "fold_selected", "same_key_hash")) +
        r"""
static int compare_games(struct browser_game *a,struct browser_game *b) {
    if (folded_game(a)!=folded_game(b)) return folded_game(a)?1:-1;
    return b->players-a->players;
}
""" + "\n".join(definition(SCREEN, name) for name in (
        "fetch_games", "fetch_games_if_due", "find_game", "join_offered_game")) + r"""
int main(void) {
    int frame;
    fetch_games(NULL,0);
    assert(calls==1 && browser_screen.count==4 && browser_screen.fold_row==3);
    assert(!strcmp(browser_screen.games[0].invite,"bbbb1111"));
    assert(!strcmp(browser_screen.games[1].invite,"cccc1111"));
    browser_screen.selected=2;
    rows[0].players=4;
    for (frame=0;frame<250;frame++) { now=frame; fetch_games_if_due(); }
    assert(calls==1 && browser_screen.selected==2);
    now=250;
    fetch_games_if_due();
    assert(calls==2 && browser_screen.selected==0 && browser_screen.listed_players==10);
    /* A changed view or incomplete initial map probes do not wait for the timer. */
    defer=1;
    browser_screen.empty_open=1;
    fetch_games(NULL,0);
    assert(calls==3 && browser_screen.count==5 && browser_screen.games[4].opence_server);
    defer=0;
    fetch_games_if_due();
    fetch_games_if_due();
    assert(calls==4 && !browser_screen.fetch_deferred);
    /* A new token for the same host may keep focus, never silently join. */
    strcpy(browser_screen.offer_join_invite,"aaaa1111");
    browser_screen.offer_workshop=1;
    strcpy(rows[0].invite,"AAAA2222");
    rows[0].players=1;
    join_offered_game();
    assert(!joins && status && strstr(status,"no longer listed"));
    assert(browser_screen.selected==2 && !browser_screen.offer_workshop && !*browser_screen.offer_join_invite);
    /* A fresh matching token joins by the current row, with case folding. */
    strcpy(browser_screen.offer_join_invite,"aaaa2222");
    rows[0].players=6;
    join_offered_game();
    assert(joins==1 && browser_screen.selected==0 && !*browser_screen.offer_join_invite);
    assert(calls==lookups);
    return 0;
}
""")


def test_map_refresh_rotates_and_bounds_repeat_probes(tmp_path):
    from harness import function as definition
    from test_hud_button_style import run_c
    rows = SCREEN[SCREEN.rindex("static struct", 0, SCREEN.index("} opence_names[")):SCREEN.index("} opence_names[")]
    run_c(tmp_path, r"""
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
typedef int boolean;
enum {FALSE=0,TRUE=1,NONE=-1,BROWSER_MAP_LENGTH=64};
#define NUMBEROF(x) (sizeof(x)/sizeof(*(x)))
#define csstrcasecmp strcmp
#define csstrncpy strncpy
#define map_archive_stock_name(m) 0
#define map_family_listed_mcc(m,...) (++probes[atoi(m)],0)
#define opence_bare_name(g) 1
typedef unsigned char byte;
#define BROWSER_MAXIMUM_GAMES 64
#define HALO_CUSTOM_EDITION 1
#define _strnicmp strncmp
static unsigned long now;
static int probes[64], bank_checks, cost;
#define map_family_resources_ready(a,b) (++bank_checks,1)
#define map_download_possible(map) 1
#define ui_map_list_map_present(map) (now+=cost,0)
static unsigned long system_milliseconds(void) {return now;}
struct browser_game {char map[64], invite[16];long version;};
""" + rows + "} opence_names[64];\n" + "\n".join(
        "#define " + key + " " + re.search(key + r" = (\d+)", SCREEN)[1]
        for key in ("CE_MAP_CHECK_INTERVAL","CE_MAP_REFRESH_SPACING","CE_MAP_FIRST_ASK_BUDGET")) + "\n" +
        definition(SCREEN, "opence_name_entry") + definition(SCREEN, "name_opence_mcc_maps") + r"""
int main(void) {
    struct browser_game games[64]={0};
    int i,frame;
    for (i=0;i<64;i++) sprintf(games[i].map,"%d",i);
    {
        struct browser_game first[64];
        strcpy(games[63].invite,"direct");
        memcpy(first,games,sizeof(first));
        cost=2;
        assert(name_opence_mcc_maps(first,64,"direct",6)==3);
        assert(atoi(first[0].map)==0 && atoi(first[1].map)==1 && atoi(first[2].map)==63);
        assert(now==6 && bank_checks==1);
        memcpy(first,games,sizeof(first));
        assert(name_opence_mcc_maps(first,64,NULL,0)==5);
        assert(atoi(first[4].map)==63 && now==10);
        cost=0;
    }
    assert(name_opence_mcc_maps(games,64,NULL,0)==64);
    for (i=0;i<64;i++) assert(probes[i]==1);
    assert(bank_checks==1);
    now+=CE_MAP_CHECK_INTERVAL+1;
    for (frame=0;frame<64;frame++) {
        name_opence_mcc_maps(games,64,NULL,0);
        name_opence_mcc_maps(games,64,NULL,0);
        for (i=0;i<64;i++) assert(probes[i]==1+(i<=frame));
        now+=CE_MAP_REFRESH_SPACING;
    }
    assert(name_opence_mcc_maps(games,0,NULL,0)==0);
    return 0;
}
""")


def test_windows_server_pins(tmp_path):
    """Exercise real Win64 save replacement and the menu's filter and fold logic."""
    import shutil
    import subprocess
    import sys
    import pytest
    if sys.platform != "win32" or not shutil.which("clang"):
        pytest.skip("Windows clang required")
    platform = (ROOT / "port/linux/src/posix_browser.c").read_text(encoding="utf-8")
    code = r"""
#include <windows.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include "posix.h"
#define P2P_KEY_HASH_SIZE 16
#define BROWSER_INVITE_LENGTH 64
#define BROWSER_MAXIMUM_GAMES 2
typedef unsigned char boolean;
enum { _view_public, _view_chupathingy, _view_opence, _view_pinned,
       BROWSER_HOSTING_OFFICIAL, BROWSER_PROTOCOL_DELTA };
struct browser_game {int players, opence_server, hosting, protocol, pinned;};
struct {int view, folds;} browser_screen = {0,1};
const char *platform_save_root(void) {return ".";}
"""
    start = platform.index("int posix_browser_replace_key(")
    code += platform[start:platform.index("\n}", start)+2] + "\n"
    start = BROWSER_C.index("enum { PIN_WIDTH")
    code += BROWSER_C[start:BROWSER_C.index("\n#endif", start)]
    for name in ("view_has", "folded_game"):
        start = SCREEN.index("static boolean " + name + "(")
        code += "\n" + SCREEN[start:SCREEN.index("\n}", start)+2]
    code += r"""
int main(void) {
    char host[65], second[65], third[65], buffer[96];
    FILE *file;
    struct browser_game row = {0, 1, 0, 0, 0};
    memset(host,'A',32); memset(host+32,'b',32); host[64]=0;
    memset(second,'c',64); second[64]=0;
    memset(third,'d',64); third[64]=0;
    browser_pins_load();
    assert(browser_pin_state(host)==0 && browser_pin_toggle(host)==1);
    file=fopen("game_list_pins.dat","rb"); assert(file);
    assert(fread(buffer,1,sizeof(buffer),file)==32); fclose(file);
    memset(host,'a',32); memset(host+32,'9',32);
    assert(!memcmp(buffer,host,32));
    memset(&pins,0,sizeof(pins)); browser_pins_load();
    row.pinned=browser_pin_state(host);
    browser_screen.view=_view_pinned;
    assert(row.pinned==1 && view_has(&row) && !folded_game(&row));
    assert(browser_pin_toggle("bad")==-1);
    file=fopen("game_list_pins.dat","rb"); assert(file);
    assert(browser_pin_toggle(second)==-1 && browser_pin_state(host)==1 && browser_pin_state(second)==0);
    fclose(file);
    assert(browser_pin_toggle(second)==1 && browser_pin_toggle(third)==-2);
    assert(browser_pin_toggle(host)==0 && browser_pin_state(second)==1);
    row.pinned=browser_pin_state(host);
    assert(!view_has(&row) && folded_game(&row));
    assert(browser_pin_toggle(second)==0);
    browser_pins_load(); assert(pins.count==0);
    file=fopen("game_list_pins.dat","wb"); assert(file);
    fputs("truncated",file); fclose(file);
    assert(browser_pin_toggle(second)==-1);
    return 0;
}
"""
    source, exe = tmp_path / "pins.c", tmp_path / "pins.exe"
    source.write_text(code, encoding="utf-8")
    subprocess.run(["clang", "-std=c11", "-I", str(ROOT / "port/linux/src"), str(source),
                    str(ROOT / "port/windows/src/win32_files.c"), "-o", str(exe)], check=True, timeout=20)
    subprocess.run([str(exe)], cwd=tmp_path, check=True, timeout=10)
    assert (tmp_path / "game_list_pins.dat").read_bytes() == b"truncated"


def test_controller_password(tmp_path):
    from harness import function as extract
    from test_hud_button_style import run_c

    keyboard = (ROOT / "source/interface/virtual_keyboard.c").read_text(encoding="utf8")
    assert "mask[i] = L'*'" in keyboard and "display = mask;" in keyboard
    assert "NULL, 0, display);" in keyboard
    assert "virtual_keyboard_password && *character ? L'*'" in keyboard
    assert "!browser_screen.password_open" in function(SCREEN, "browser_screen_pointer")
    assert "password_keyboard_follow();" in function(SCREEN, "browser_screen_process")
    run_c(tmp_path, r"""
#include <assert.h>
#include <string.h>
#include <wchar.h>
typedef int boolean;
typedef unsigned short word;
#define TRUE 1
#define FALSE 0
#define HALO_MAP_LIST 1
#define MAXIMUM_VIRTUAL_KEYBOARD_BUFFER_SIZE (32*sizeof(wchar_t))
#define PASSWORD_LENGTH 32
#define csmemset memset
enum { _gamepad_analog_button_a, _gamepad_binary_button_start, _gamepad_analog_button_b };
static struct {
 int password_keyboard, password_open, password_time;
 const char *password_error;
 char password_text[33];
 wchar_t password_keyboard_text[33];
} browser_screen;
static struct { word buffer_size; } virtual_keyboard_globals;
static int active, saved, unavailable, joins, physical, virtual_keyboard_password;
static int virtual_keyboard_launch_plain(wchar_t *text, word bytes, const wchar_t *caption) {
 assert(!active && !*text && bytes == sizeof(browser_screen.password_keyboard_text));
 return active = !unavailable;
}
static int virtual_keyboard_active(void) { return active; }
static int virtual_keyboard_last_exit_saved_text(void) { return saved; }
static int system_milliseconds(void) { return 10; }
static int ui_overlay_keyboard(void) { return physical; }
static void password_join(void) {
 int i;
 for (i=0;i<33;i++) assert(!browser_screen.password_keyboard_text[i]);
 joins++;
}
static void password_close(void) { browser_screen.password_open=0; }
""" + extract(keyboard, "virtual_keyboard_launch_password") + "\n".join(
        extract(SCREEN, name) for name in ("password_keyboard_open", "password_keyboard_follow", "password_button")
    ) + r"""
int main(void) {
 wchar_t *input=browser_screen.password_keyboard_text;
 browser_screen.password_open=1;
 unavailable=1;
 password_button(0);
 assert(!joins && !active && browser_screen.password_error);
 unavailable=0;
 password_button(1);
 assert(active && virtual_keyboard_password && virtual_keyboard_globals.buffer_size==33*sizeof(wchar_t));
 wcscpy(input,L"cancel");
 password_keyboard_follow();
 assert(!joins && active);
 active=0;
 password_keyboard_follow();
 assert(!joins && !*input && browser_screen.password_open);
 saved=1;
 password_button(0);
 active=0;
 password_keyboard_follow();
 assert(!joins);
 password_button(0);
 input[0]='x'; input[1]=127;
 active=0;
 password_keyboard_follow();
 assert(!joins && !*input && !browser_screen.password_text[0] && browser_screen.password_error);
 password_button(0);
 wcscpy(input,L"0123456789abcdef0123456789abcdef");
 active=0;
 password_keyboard_follow(); password_keyboard_follow();
 assert(joins==1 && !strcmp(browser_screen.password_text,"0123456789abcdef0123456789abcdef"));
 physical=1;
 strcpy(browser_screen.password_text,"typed");
 password_button(0);
 assert(joins==2 && !active);
 password_button(2);
 assert(!browser_screen.password_open);
 return 0;
}
""")


def test_ce_pointer_live_rows(tmp_path):
    from harness import function as extract
    from test_hud_button_style import run_c

    assert "browser_pointer_row(pointer->click_x, pointer->click_y)" in function(SCREEN, "browser_screen_pointer")
    assert "csstrncpy(browser_screen.drawn_invites[row], game->invite" in function(SCREEN, "browser_screen_render")
    run_c(tmp_path, r"""
#include <assert.h>
#include <string.h>
enum {NONE=-1, LIST_X=10, LIST_Y=20, LIST_HEAD=5, LIST_ROW=10, LIST_WIDTH=100,
 ROWS_PER_PAGE=3, SOUND_CURSOR=1, _offer_none=0, _playlist_none=0};
struct halo_ui_pointer { short x,y,moved,touch,wheel_steps,right_clicks; };
static struct {
 int drawn_first,connect_open,connecting,password_open,offer,playlist_offer;
 int count,fold_row,drawn_fold,pointer_x,pointer_y,selected;
 char drawn_invites[3][10];
 struct {char invite[10];} games[6];
} browser_screen;
static int sounds;
static void ui_play_audio_feedback_sound(int id){assert(id==SOUND_CURSOR);sounds++;}
""" + extract(SCREEN, "browser_pointer_row") + extract(SCREEN, "browser_pointer_hover") + r"""
int main(void){
 struct halo_ui_pointer m={15,35,1};
 browser_screen.drawn_first=3; browser_screen.count=6; browser_screen.selected=3;
 browser_screen.drawn_fold=browser_screen.fold_row=5;
 strcpy(browser_screen.drawn_invites[1],"host1");
 strcpy(browser_screen.games[4].invite,"host1");
 browser_pointer_hover(&m);
 assert(sounds==1 && browser_screen.selected==4);
 m.x++;browser_pointer_hover(&m);assert(sounds==1);
 browser_screen.selected=3;browser_pointer_hover(&m);
 assert(browser_screen.selected==3);
 m.touch=1;m.x++;browser_pointer_hover(&m);assert(sounds==1);
 m.touch=0;m.wheel_steps=1;browser_pointer_hover(&m);assert(sounds==1);
 m.wheel_steps=0;browser_screen.password_open=1;browser_pointer_hover(&m);
 assert(sounds==1 && browser_pointer_row(15,35)==NONE);
 browser_screen.password_open=0;
 strcpy(browser_screen.games[4].invite,"host2");
 m.x++;browser_pointer_hover(&m);
 assert(sounds==1 && browser_pointer_row(15,35)==NONE);
 assert(browser_pointer_row(15,45)==5);
 browser_screen.fold_row=4;assert(browser_pointer_row(15,35)==NONE);
 assert(browser_pointer_row(15,45)==NONE);
 assert(browser_pointer_row(15,55)==NONE && browser_pointer_row(110,35)==NONE);
 return 0;
}
""")
