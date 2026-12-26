"""Every question the Guide's Workshop asks leaves a way out, and a press by
mistake answers it with no (port/linux/game/guide_workshop.c).

UNLINK STEAM had one button, UNLINK, with the focus: a click on SETTINGS'
STEAM ACCOUNT row by mistake led to it, and a mouse had no way back but
the Escape key. REMOVE turned into CONFIRM where it stood, so a second
click deleted the item's files. Every question now opens in the Guide's
one question window, CANCEL on the left with the focus; B, CANCEL, a
right-click or a click beside it leave things as they were.

Exercise the download actions in isolation, and check their wiring in the
Guide. The layout and text rules are tested by running them
(port/linux/tests/guide_layout_test.c)."""
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
WORKSHOP = (ROOT / "port" / "linux" / "game" / "guide_workshop.c").read_text()
GUIDE = (ROOT / "port" / "linux" / "game" / "guide.c").read_text()
BROWSER = (ROOT / "port" / "linux" / "src" / "workshop_browser.c").read_text()


def body(text, signature):
    """a C function's body, from its signature to its closing brace"""
    start = text.index(signature)
    match = re.search(r"^\}\n", text[start:], re.M)
    assert match, signature
    return text[start:start + match.end()]


def test_unlink_opens_on_cancel():
    press = body(WORKSHOP, "static void link_settings_press(void)")
    assert "steam_link_set_armed(1);" in press
    assert press.index("workshop_view.modal_option = 0;") > press.index("steam_link_set_armed(1);")
    answer = body(WORKSHOP, "void guide_workshop_link_modal_press(void)")
    # (CANCEL, on the left, focused: nothing unlinked)
    unlink = answer[answer.index("if (unlink_asked())"):]
    assert unlink.index("if (workshop_view.modal_option)") < unlink.index("steam_link_unlink();")


def test_questions_have_cancel_and_click_outside():
    """one window for the Guide's questions: CANCEL on the left with the
    focus, the yes on the right; a click beside it, B or a right-click are
    CANCEL"""
    render = body(WORKSHOP, "void guide_workshop_link_modal_render(")
    assert 'modal_button(layout.cancel, "CANCEL", !workshop_view.modal_option, 0, target);' in render
    assert "modal_button(layout.button, yes, workshop_view.modal_option != 0, 1, target);" in render
    assert '"Unlink Steam?"' in render and '"Remove %s?"' in render
    assert '"Delete the download?"' in render and 'yes = "DELETE";' in render
    assert '"Delete partial update?"' in render and "installed version of %s stays playable" in render
    outside = body(WORKSHOP, "void guide_workshop_link_modal_click_outside(short x, short y)")
    assert "guide_workshop_link_modal_back();" in outside and "steam_link_unlink" not in outside
    back = body(WORKSHOP, "void guide_workshop_link_modal_back(void)")
    assert "confirm_close();" in back and "workshop_browser_remove" not in back
    assert "guide_workshop_link_modal_click_outside(pointer->click_x, pointer->click_y);" in GUIDE
    assert "guide_workshop_link_modal_click(target->index);" in GUIDE


def test_remove_asks_in_the_window():
    """REMOVE never deletes on its own press: it opens the question, CANCEL
    focused; only the window's REMOVE deletes"""
    run = body(WORKSHOP, "static void option_run(short option)")
    remove = run[run.index("case _option_remove:"):run.index("case _option_open_steam:")]
    assert "workshop_view.confirm = _confirm_remove;" in remove
    assert "workshop_view.modal_option = 0;" in remove
    assert "workshop_browser_remove" not in remove
    press = body(WORKSHOP, "void guide_workshop_link_modal_press(void)")
    assert "workshop_view.modal_option && view != NONE && (workshop_view.confirm == _confirm_remove ?" in press
    assert "workshop_browser_remove(view) : workshop_browser_discard(view)" in press
    discard = run[run.index("case _option_discard:"):run.index("case _option_store:")]
    assert "workshop_view.confirm = _confirm_discard;" in discard
    assert "workshop_view.modal_option = 0;" in discard
    assert "workshop_browser_discard" not in discard
    stop = body(BROWSER, "int workshop_browser_cancel(int index)")
    assert "steam_link_stop(item->id)" in stop and "steam_link_discard" not in stop


def test_remove_deletes_own_copy_before_steam():
    """REMOVE deletes the game's own copy first: a player also subscribed
    in a running Steam client keeps that subscription, and the game's copy
    never stays behind looking installed. The bridge unsubscribes only
    behind the old paths, as workshop_browser_removable says."""
    remove = body(BROWSER, "int workshop_browser_remove(int index)")
    own = remove.index("if (workshop_browser_in_own_library(index))")
    assert own < remove.index("steam_link_remove(item->id, own_library_path)") < remove.index("steam_bridge_remove(item->id)")
    assert "else if (!own_folder" in remove and "steam_bridge_platform_remove_folder(path)" in remove
    kept = body(BROWSER, "int workshop_browser_part_kept(int index)")
    assert "item->state != WORKSHOP_ITEM_WAITING" in kept and "!own_download_running(item->id)" in kept
    bridge = remove[remove.index("else if", own):]
    assert bridge.index("WORKSHOP_OLD_INSTALL_PATHS_DEBUG_ONLY") < bridge.index("steam_bridge_remove(item->id)")
    removable = body(BROWSER, "int workshop_browser_removable(int index)")
    assert "!WORKSHOP_OLD_INSTALL_PATHS_DEBUG_ONLY && bridge_ready()" in removable


def test_buttons_follow_where_the_item_stands():
    """the page's fixed buttons (workshop-flow.md 1.4): GET, CANCEL, RETRY,
    STORE, PLAY with REMOVE (UPDATE between them)"""
    options = body(WORKSHOP, "static short options_of(")
    for state, option in (("_page_not_installed", "_option_get"), ("_page_getting", "_option_cancel"),
            ("_page_stopped", "_option_resume"), ("_page_failed", "_option_retry"), ("_page_needs_mcc", "_option_store")):
        case = options[options.index("case " + state + ":"):]
        assert case.index("options[count++] = " + option + ";") < case.index("break;"), state
    assert "partial ? _option_discard : _option_remove" in options
    assert "WORKSHOP_STEAM_ITEMS_OPEN_IN_STEAM" in options


def test_steam_maps_row_is_the_switch():
    """an item in Steam's own folders while STEAM'S MCC MAPS is off: the row,
    drawn as a setting, in PLAY's place, turns them on (and off)"""
    assert 'case _option_steam_maps: return "STEAM\'S MCC MAPS";' in WORKSHOP
    assert 'steam_maps_on() ? "ON" : "OFF", on);' in WORKSHOP
    run = body(WORKSHOP, "static void option_run(short option)")
    assert 'config_write_boolean("game.workshop_maps", !steam_maps_on());' in run
    assert '"TURN ON"' not in WORKSHOP


def test_list_failure_has_one_retry():
    heading = body(WORKSHOP, "static void heading_render(")
    assert '"RETRY"' not in heading


def test_files_action_tracks_shared_ce_resources(tmp_path):
    """An MCC manifest survives installing CE. Only the shared-file result changes."""
    from test_hud_button_style import run_c

    headers = (ROOT / 'port/linux/src').as_posix()
    functions = '\n'.join(body(BROWSER, signature) for signature in (
        'static void libraries_look(', 'static void setup_rows_remove(', 'static void setup_row(',
        'static int installed_any(',
        'static void setup_rows_update(', 'const char *workshop_browser_setup_button(',
        'int workshop_browser_setup_press('))
    run_c(tmp_path, f'''#include <assert.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "{headers}/workshop_browser.h"
#include "{headers}/steam_client_bridge.h"
''' + r'''
/* Compile the Windows policy even on non-Windows test hosts. */
#ifndef _WIN32
#define _WIN32 1
#endif
#undef __APPLE__
#define MAXIMUM_LIBRARIES 1
#define STEAM_WORKSHOP_PATH_SIZE 512
#define LIBRARIES_INTERVAL 15000
#define APP_MANIFEST "appmanifest"
#define MCC_HALO1_FOLDER "halo1"
static struct {
    int library_count, libraries_looked;
    unsigned long libraries_time;
    char libraries[MAXIMUM_LIBRARIES][STEAM_WORKSHOP_PATH_SIZE];
    int count, mcc_count, client_mcc_count, install_pending;
    struct workshop_browser_item items[5];
} workshop;
enum { CLIENT, STEAMCMD, BUILTIN };
static int backend, missing, state, steam_opens, bridge_opens;
static int arrived, rescans;
static unsigned long now;
static unsigned long system_milliseconds(void) { return now; }
static const char *platform_data_root(void) { return "data"; }
static int steam_workshop_libraries(char (*paths)[STEAM_WORKSHOP_PATH_SIZE], int maximum) {
    assert(maximum == 1); strcpy(paths[0], "library");
    return 1;
}
static int steam_workshop_recheck_shared(const char *root, char (*paths)[STEAM_WORKSHOP_PATH_SIZE], int count) {
    assert(count == 1 && !strcmp(root, "data") && !strcmp(paths[0], "library"));
    if (!missing || !arrived) return 0;
    missing = 0;
    return 1;
}
static void mcc_maps_rescan(void) { ++rescans; }
#define join(out, size, base, name) (snprintf(out, size, "%s/%s", base, name) > 0)
#define is_file(path) (!strcmp(path, "library/appmanifest"))
#define is_directory(path) (!strcmp(path, "library/halo1"))

#define MCC_STORE "store"
#define STEAMCMD_PAGE "steamcmd"
static void platform_open_url(const char *url) {
    assert(!strcmp(url, "steam://nav/games/details/976730"));
    ++steam_opens;
}
static int config_write_boolean(const char *key, int value) { (void)key; (void)value; abort(); }
int steam_bridge_sign_in(void) { abort(); }
int steam_bridge_enabled(void) { return 1; }
void steam_bridge_open(int use_steamcmd) { assert(use_steamcmd); ++bridge_opens; }
static int setup_steamcmd(void) { return backend != CLIENT; }
static int setup_forced(int row, int step) { return step; }
static int link_offered(void) { return backend == BUILTIN; }
static int steam_workshop_shared_missing(void) { return missing; }
int steam_bridge_backend(void) { return setup_steamcmd() ? STEAM_BRIDGE_BACKEND_STEAMCMD : STEAM_BRIDGE_BACKEND_CLIENT; }
int steam_bridge_mcc_state(void) { return state; }
int steam_bridge_steam_present(void) { return 1; }
int steam_bridge_offline(void) { return 0; }
int steamcmd_signed_in(void) { return 1; }
const struct workshop_browser_item *workshop_browser_item(int index)
{
    assert(index >= 0 && index < workshop.count);
    return &workshop.items[index];
}
''' + functions + r'''
static void poll_files(int step, const char *button)
{
    int i, found = 0;
    setup_rows_update();
    assert(workshop.count >= 1 && !strcmp(workshop.items[workshop.count - 1].id, "123"));
    for (i = 0; i < workshop.count; ++i) {
        if (workshop.items[i].setup == WORKSHOP_SETUP_MCC)
            assert(workshop.items[i].step == WORKSHOP_STEP_READY);
        if (workshop.items[i].setup == WORKSHOP_SETUP_FILES) {
            const char *action = workshop_browser_setup_button(i);
            assert(workshop.items[i].step == step);
            assert(button ? action && !strcmp(button, action) : !action);
            steam_opens = bridge_opens = 0;
            assert(workshop_browser_setup_press(i) == !!button);
            assert(steam_opens == (button && backend != STEAMCMD));
            assert(bridge_opens == (button && backend == STEAMCMD));
            assert(workshop.install_pending == bridge_opens);
            workshop.install_pending = 0;
            ++found;
        }
    }
    assert(found == (step >= 0));
    if (backend == BUILTIN) assert(workshop.count == 1 + found);
    if (step < 0) assert(workshop.count == 1);
}
int main(void)
{
    workshop.count = 1;
    strcpy(workshop.items[0].id, "123");
    workshop.items[0].state = WORKSHOP_ITEM_NOT_INSTALLED;
    for (backend = CLIENT; backend <= BUILTIN; ++backend) {
        state = STEAM_BRIDGE_ITEM_NONE;
        missing = 1; arrived = rescans = 0;
        libraries_look(1);
        assert(workshop.mcc_count == 1 && !rescans);
        poll_files(WORKSHOP_STEP_TO_DO, backend == STEAMCMD ? "GET" : "OPEN STEAM");
        if (backend == STEAMCMD) {
            state = STEAM_BRIDGE_ITEM_QUEUED;
            poll_files(WORKSHOP_STEP_WORKING, NULL);
            state = STEAM_BRIDGE_ITEM_DOWNLOADING;
            poll_files(WORKSHOP_STEP_WORKING, NULL);
        }
        state = STEAM_BRIDGE_ITEM_INSTALLED;
        arrived = 1;
        libraries_look(0);
        assert(missing && !rescans);
        now += LIBRARIES_INTERVAL;
        libraries_look(0);
        assert(!missing && rescans == 1 && workshop.mcc_count == 1);
        poll_files(-1, NULL);
        libraries_look(1);
        assert(rescans == 1);
    }
    return 0;
}
''')


def test_download_controls_and_confirmations(tmp_path):
    """Drive the real Guide actions against two fake items, without Steam or the game."""
    from test_hud_button_style import run_c

    headers = ROOT / "port/linux/src"
    end = "} workshop_view;"
    declarations = WORKSHOP[WORKSHOP.index("enum\n{\n\tLIST_WIDTH"):WORKSHOP.index(end) + len(end)]
    functions = "\n".join(body(WORKSHOP, signature) for signature in (
        "static boolean updating(", "static short page_state(", "static char const *failure_word(",
        "static short options_of(", "static char const *option_label(", "static char const *state_word(",
        "static char const *item_word(", "static char const *page_note(", "static short view_of(",
        "static void download_start(", "static boolean link_needed(void)\n{", "static void link_begin(",
        "static void link_follow(",
        "static void confirm_close(", "void guide_workshop_link_modal_back(",
        "void guide_workshop_link_modal_press(", "void guide_workshop_link_modal_click(",
        "void guide_workshop_link_modal_move(", "static void option_run(",
        "void guide_workshop_activate(", "void guide_workshop_option_click("))
    run_c(tmp_path, f'''#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "{headers.as_posix()}/workshop_browser.h"
#include "{headers.as_posix()}/workshop_decisions.h"
#include "{headers.as_posix()}/steam_client_bridge.h"
typedef int boolean;
#define NONE -1
#define TRUE 1
#define FALSE 0
#define BROWSER_CONNECT_QR_SIZE 1
#define NUMBEROF(a) (sizeof(a)/sizeof((a)[0]))
''' + declarations + r'''
static struct workshop_browser_item items[2];
static int private_download = 1, part, stopped, resumed, deleted = -1;
static int linked = 1, updates, last_update, plays, offered;
#define workshop_browser_count() 2
#define workshop_browser_item(i) (&items[i])
#define chosen() (&items[0])
#define workshop_browser_link_offered() private_download
#define old_paths() (!private_download)
#define workshop_browser_bridge_status() STEAM_BRIDGE_READY
#define steam_bridge_can_unsubscribe() 1
#define steam_bridge_sign_in_needed() 0
#define workshop_browser_part_kept(i) part
#define workshop_browser_cancel(i) (++stopped)
#define workshop_browser_subscribe(i) (++resumed)
#define workshop_browser_discard(i) ((deleted=(i)),1)
#define workshop_browser_unsubscribe(i) assert(0)
#define workshop_browser_remove(i) (assert(0),0)
#define workshop_browser_update(i) ((last_update=(i)), ++updates)
#define workshop_browser_update_offered(i) (private_download && (part || offered))
#define workshop_browser_in_own_library(i) private_download
#define workshop_browser_link_follow() ((void)0)
#define workshop_browser_setup_button(i) NULL
#define workshop_browser_step_name(i) ""
#define workshop_browser_size_text(n,s,len) snprintf(s,len,"%lld",n)
#define workshop_browser_open_in_steam(i) assert(0)
#define workshop_browser_setup_press(i) assert(0)
#define steam_bridge_sign_in() assert(0)
#define item_listed(i) 1
#define system_milliseconds() 0
#define unlink_asked() 0
#define link_failed(i) 0
#define steam_link_set_armed(i) ((void)0)
#define steam_link_poll(a,b,c,d) STEAM_LINK_IDLE
#define steam_link_start() ((void)0)
#define steam_link_linked(a,b) linked
#define steam_link_unlink() assert(0)
#define link_modal_close() assert(0)
#define config_write_boolean(a,b) assert(0)
#define mcc_maps_rescan() assert(0)
#define platform_open_url(u) assert(0)
#define platform_log(s) assert(0)
#define play(i) (++plays)
#define rows_sync() ((void)0)
#define page_row() 0
#define focus_remember() ((void)0)
#define row_press() assert(0)
#define search_end(i) assert(0)
''' + functions + r'''
int main(void) {
    short buttons[MAXIMUM_OPTIONS];
    char line[96];
    float bar;
    struct workshop_browser_item *item = &items[0];
    strcpy(item->id, "7");
    item->state = WORKSHOP_ITEM_DOWNLOADING;
    item->steam_subscribed = 1;
    item->retrying = 1;
    assert(!strcmp(item_word(item,0), "Retrying"));
    assert(!strcmp(page_note(item,0,line,sizeof(line),&bar), "Retrying...") && bar < 0);
    item->total = 500; item->downloaded = 200;
    assert(!strcmp(page_note(item,0,line,sizeof(line),&bar), "Retrying... 40% - 200 of 500"));
    for (private_download = 0; private_download <= 1; private_download++) {
        assert(options_of(item,0,buttons) == 1);
        assert(!strcmp(option_label(0,buttons[0]), private_download ? "STOP" : "CANCEL"));
        guide_workshop_option_click(0);
    }
    private_download = 0;
    item->state = WORKSHOP_ITEM_NOT_INSTALLED;
    assert(options_of(item,0,buttons) == 1 && !strcmp(option_label(0,buttons[0]),"UNSUBSCRIBE"));
    private_download = 1;
    assert(stopped == 2 && item->steam_subscribed);
    item->state = WORKSHOP_ITEM_STOPPED;
    assert(!strcmp(item_word(item,0),"Stopped"));
    assert(options_of(item,0,buttons) == 1 && !strcmp(option_label(0,buttons[0]),"RESUME"));
    guide_workshop_option_click(0);
    assert(resumed == 1 && workshop_view.waiting);
    part = 1;
    assert(options_of(item,0,buttons) == 2 && !strcmp(option_label(0,buttons[1]),"DELETE"));
    guide_workshop_option_click(1);
    assert(workshop_view.confirm == _confirm_discard && !workshop_view.modal_option);
    guide_workshop_link_modal_press();
    assert(!workshop_view.confirm && deleted == -1);
    strcpy(item->steam_error, "Steam busy");
    assert(options_of(item,0,buttons) == 2 && !strcmp(option_label(0,buttons[0]),"RETRY"));
    assert(!strcmp(page_note(item,0,line,sizeof(line),&bar), "Steam busy"));
    guide_workshop_option_click(0);
    assert(resumed == 2);
    guide_workshop_option_click(1);
    guide_workshop_link_modal_move(1);
    guide_workshop_link_modal_back();
    assert(!workshop_view.confirm && deleted == -1);
    guide_workshop_option_click(1);
    strcpy(item->id, "8");  /* list changed while DELETE was open */
    guide_workshop_link_modal_click(1);
    assert(deleted == -1);
    guide_workshop_option_click(1);
    items[1] = items[0]; strcpy(item->id, "9");
    guide_workshop_link_modal_click(1);
    assert(!workshop_view.confirm && deleted == 1 && !workshop_view.option);

    /* A private update keeps the old version installed throughout. */
    memset(item,0,sizeof(*item));
    strcpy(item->id, "12");
    item->state = WORKSHOP_ITEM_INSTALLED;
    item->updating = 1; /* queued, no byte total yet */
    part = 0;
    assert(options_of(item,0,buttons) == 1 && !strcmp(option_label(0,buttons[0]),"STOP"));
    assert(!strcmp(page_note(item,0,line,sizeof(line),&bar), "Starting update") && bar < 0);
    guide_workshop_option_click(0);
    assert(stopped == 3);
    item->updating = 0;
    part = 1;
    assert(options_of(item,0,buttons) == 3 && buttons[0] == _option_play &&
           buttons[1] == _option_resume && buttons[2] == _option_discard);
    assert(strstr(page_note(item,0,line,sizeof(line),&bar), "installed version"));
    guide_workshop_option_click(0);
    assert(plays == 1);
    guide_workshop_option_click(1);
    assert(updates == 1 && resumed == 2 && !workshop_view.option);
    strcpy(item->steam_error, "Steam busy");
    assert(options_of(item,0,buttons) == 3 && buttons[1] == _option_retry && buttons[2] == _option_discard);
    guide_workshop_option_click(1);
    assert(updates == 2 && resumed == 2);
    item->steam_error[0] = 0;
    guide_workshop_option_click(2);
    assert(workshop_view.confirm == _confirm_discard && workshop_view.confirm_update && !workshop_view.modal_option);
    guide_workshop_link_modal_click(1);
    assert(deleted == 0 && item->state == WORKSHOP_ITEM_INSTALLED);
    part = 0;
    offered = 1;
    assert(options_of(item,0,buttons) == 3 && buttons[1] == _option_update && buttons[2] == _option_remove);
    private_download = 0;
    assert(options_of(item,0,buttons) == 2 && buttons[1] == _option_open_steam);

    /* Relink continues the update exactly once, by ID rather than old row. */
    private_download = part = 1;
    linked = 0;
    guide_workshop_option_click(1);
    assert(workshop_view.link_modal && updates == 2);
    items[1] = items[0]; strcpy(item->id, "14");
    linked = 1;
    link_follow();
    link_follow();
    assert(updates == 3 && last_update == 1 && resumed == 2);
    linked = 0;
    guide_workshop_option_click(1);
    item->state = WORKSHOP_ITEM_NOT_INSTALLED;
    linked = 1;
    link_follow();
    assert(updates == 3 && resumed == 2); /* removed during link */
    return 0;
}
''')
