"""Native join handoff to the Workshop with mock network, Steam and map catalog."""
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
from harness import function, read  # noqa: E402
from test_listen_address import compiler  # noqa: E402


def test_workshop_join(tmp_path):
    cc = compiler()
    if not cc:
        pytest.skip("no C compiler")
    browser = read("port/linux/game/browser_screen.c")
    workshop = read("port/linux/game/mcc_workshop.c")
    # Only the Workshop side of follow_download and the download button case.
    poll = function(browser, "follow_download").split("#ifdef HALO_HOST_MAP_DOWNLOADS")[0] + "}\n"
    cancel = function(browser, "offer_button").split("case _offer_downloading:")[1].split("case _offer_failed:")[0]
    path = tmp_path / "workshop_join.c"
    path.write_text(r"""
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "mcc_workshop.h"
#define HALO_CUSTOM_EDITION
typedef int boolean;
enum { FALSE, TRUE, NONE = -1, _offer_none = 0, _offer_asking, _offer_downloading, _offer_failed,
       _gamepad_analog_button_b, WORKSHOP_CHECK_ASKING, WORKSHOP_CHECK_FAILED,
       WORKSHOP_CHECK_REFUSED, WORKSHOP_CHECK_OK, WORKSHOP_JOIN_INSTALLED, WORKSHOP_JOIN_FAILED,
       WORKSHOP_JOIN_NEVER, WORKSHOP_JOIN_ALWAYS, MAP_DOWNLOAD_RECEIVING };
struct map_download_progress { int phase; unsigned received, total; };
static struct {
    int offer, active, offer_workshop, offer_workshop_check, rejoin_pending, offer_time, connecting_time;
    long long offer_workshop_size;
    char offer_workshop_id[24], offer_workshop_why[96], offer_join_invite[32],
        offer_workshop_level[128], offer_display[80], offer_file[80];
    struct map_download_progress offer_progress;
} browser_screen;
static struct { int session, offer_received; } mcc_share_globals;
static char mcc_share_name[128] = "mcc_maps\\local_alias\\arena";
static const char *catalog;
static int enabled, setting, check, starts, cancelled, joins, errors;
#define config_boolean(name) enabled
#define config_integer(name) 1
#define csstrncpy strncpy
#define system_milliseconds() 1
#define platform_log(...) ((void)0)
#define error(...) ((void)0)
#define mcc_maps_workshop_title(...) 0
#define mcc_maps_rescan() ((void)0)
#define mcc_maps_find(level) (catalog && !strcmp(level, catalog) ? 0 : NONE)
#define mcc_maps_count(mp) (catalog ? 1 : 0)
#define mcc_maps_level_name(i) catalog
#define workshop_browser_offered() 1
#define workshop_browser_id_valid(id) 1
#define workshop_join_setting() setting
#define workshop_join_check(id) check
#define workshop_join_checked(t,n,z) (*(t)=0, *(z)=100, WORKSHOP_CHECK_OK)
#define workshop_join_poll(d,t,w,n) (*(d)=*(t)=100, WORKSHOP_JOIN_INSTALLED)
#define browser_screen_map_rejoin_set() (browser_screen.rejoin_pending=TRUE)
#define start_offered_download() (++starts, browser_screen.offer=_offer_downloading)
#define rejoin_given_up(why) (++errors, browser_screen.rejoin_pending=FALSE)
#define workshop_join_cancel() (++cancelled)
#define offer_given_up(why) (browser_screen.offer=_offer_none)
#define map_download_cancel() assert(0)
#define set_status(text) ((void)0)
#define join_offered_game() assert(0)
#define rejoin() (++joins, browser_screen.rejoin_pending=FALSE)
""" + function(read("port/linux/game/mcc_package.c"), "mcc_package_name") + "\n" +
        "\n".join(function(workshop, name) for name in (
            "mcc_workshop_digits", "mcc_workshop_title_copy", "mcc_workshop_package_folder",
            "mcc_workshop_wire_pack", "mcc_workshop_wire_unpack", "mcc_workshop_host_item")) + "\n" +
        "\n".join(function(browser, name) for name in (
            "mcc_map_item", "browser_screen_workshop_missing", "browser_screen_offer_missing_mcc",
            "follow_workshop_check")) + "\n" +
        function(read("port/linux/game/mcc_share.c"), "mcc_share_offer_workshop") + "\n" + poll +
        "static void press(int button) { switch (browser_screen.offer) { case _offer_downloading:" +
        cancel + " } }\n" + r"""
int main(void)
{
    struct mcc_workshop_item item = { "123456789", "Test" };
    enabled = 1;
    setting = WORKSHOP_JOIN_ALWAYS;
    assert(!mcc_share_offer_workshop()); /* Ordinary local package, no origin. */
    mcc_workshop_wire_pack(mcc_share_name, &item);
    enabled = 0;
    assert(!mcc_share_offer_workshop());
    enabled = 1;
    setting = WORKSHOP_JOIN_NEVER;
    assert(!mcc_share_offer_workshop());
    setting = WORKSHOP_JOIN_ALWAYS;
    mcc_share_globals.session = 1;
    assert(!mcc_share_offer_workshop());
    mcc_share_globals.session = 0;
    mcc_share_globals.offer_received = 1;
    assert(!mcc_share_offer_workshop());
    mcc_share_globals.offer_received = 0;
    catalog = "mcc_maps\\123456789\\different_level";
    assert(!mcc_share_offer_workshop());
    catalog = NULL;
    assert(mcc_share_offer_workshop());
    follow_workshop_check(); /* Worker could not start. */
    assert(errors == 1 && !starts && !browser_screen.rejoin_pending);

    check = 1;
    assert(mcc_share_offer_workshop());
    assert(!strcmp(browser_screen.offer_workshop_level, "mcc_maps\\123456789\\arena"));
    assert(!mcc_share_offer_workshop()); /* A second callback cannot queue a second join. */
    browser_screen.active = TRUE;
    follow_workshop_check();
    press(_gamepad_analog_button_b);
    assert(cancelled == 1 && starts == 1 && !joins && !browser_screen.rejoin_pending && !browser_screen.active);

    assert(mcc_share_offer_workshop());
    follow_workshop_check();
    follow_download(); /* A completed download alone doesn't prove the level is present. */
    assert(!joins && browser_screen.offer == _offer_failed);
    memset(&browser_screen, 0, sizeof(browser_screen)); /* Leave the failed offer and join afresh. */
    assert(mcc_share_offer_workshop());
    follow_workshop_check();
    catalog = "mcc_maps\\123456789\\arena";
    follow_download();
    assert(joins == 1 && !browser_screen.rejoin_pending);
    assert(!mcc_share_offer_workshop()); /* A later host digest mismatch cannot loop. */
    return 0;
}
""")
    binary = tmp_path / "workshop_join"
    subprocess.run([cc, "-std=c99", "-Wall", "-Wextra", "-Werror", "-Iport/linux/game",
                    str(path), "-o", str(binary)], cwd=ROOT, check=True, timeout=30)
    subprocess.run([str(binary)], check=True, timeout=10)
