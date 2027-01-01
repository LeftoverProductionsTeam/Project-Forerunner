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
    share = read("port/linux/game/mcc_share.c")
    client = read("source/networking/network_client_manager.c")
    update = function(client, "network_game_client_game_settings_updated")
    assert update.index("network_game_client_localize_map(") < update.index("network_game_client_map_changed(") < update.index("mcc_identity_accept(")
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
    int offer, active, offer_workshop, offer_workshop_check, rejoin_pending, offer_time, connecting_time, offer_cancel_pending;
    int stock_pending;
    unsigned long offer_version;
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
#define csstrcmp strcmp
#define csmemcpy memcpy
#define mcc_level_name(n) (!strncmp(n,"mcc_maps\\",9))
struct network_game {
    struct { char name[128]; unsigned version; } map;
    unsigned char mcc_content_sha256[32],mcc_metadata_sha256[32];
};
struct network_game_client {struct network_game *game;};
static struct network_game_client guest;
static unsigned char mcc_share_digest[32],mcc_share_metadata[32];
static struct network_game_client *local_client=&guest;
#define global_network_game_client_get() local_client
static int mcc_share_ready=1,mcc_share_prompt_pending,mcc_share_prompt_visible,mcc_share_prompt_download;
static int mcc_share_validation_token, stopped, requested, closed;
static char mcc_share_prompt_message[512];
#define mcc_admission_client_token() 7
#define mcc_share_release_validation() ((void)0)
#define mcc_share_client_busy(s) 1
#define mcc_share_client_level(s,n) (!strcmp(n,mcc_share_name))
#define mcc_share_client_cancel(s) (++stopped)
#define mcc_share_client_begin(s,n,d) (++requested)
#define mcc_share_close_prompt() (++closed,mcc_share_prompt_visible=0)
#define global_network_game_server_get() 0
#define network_game_client_get_game(c) ((c)->game)
static void map_family_from_wire_name(const char *wire,char *name,long size) {
    assert(!strcmp(wire,"custom_maps\\arena"));
    snprintf(name,size,"arena@ce");
}
#define system_milliseconds() 1
#define platform_log(...) ((void)0)
#define error(...) ((void)0)
#define mcc_maps_workshop_title(...) 0
#define mcc_maps_rescan() ((void)0)
#define mcc_maps_find(level) (catalog && !strcmp(level, catalog) ? 0 : NONE)
#define mcc_maps_count(mp) (catalog ? 1 : 0)
#define mcc_maps_level_name(i) catalog
#define map_archive_stock_name(n) (!strcmp(n,"stock"))
#define map_download_possible(n) (!map_archive_stock_name(n))
#define map_archive_display_name(n,d,s) snprintf(d,s,"%s",n)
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
            "mcc_map_item", "browser_screen_map_missing", "browser_screen_workshop_missing", "browser_screen_offer_missing_mcc",
            "follow_workshop_check")) + "\n" +
        function(share, "mcc_share_same_origin") + "\n" +
        function(share, "mcc_share_missing") + "\n" +
        function(share, "mcc_share_client_current") + "\n" +
        function(client, "network_game_client_localize_map") + "\n" +
        function(client, "network_game_client_map_changed") + "\n" +
        function(read("port/linux/game/mcc_share.c"), "mcc_share_offer_workshop") + "\n" + poll +
        "static void press(int button) { switch (browser_screen.offer) { case _offer_downloading:" +
        cancel + " } }\n" + r"""
int main(void)
{
    struct mcc_workshop_item item = { "123456789", "Test" };
    enabled = 1;
    setting = WORKSHOP_JOIN_ALWAYS;
    assert(!mcc_share_offer_workshop()); /* Ordinary local package, no origin. */
    struct network_game game = {0}, previous;
    struct mcc_workshop_item readback, changed = { "987654321", "Test" };
    strcpy(game.map.name,mcc_share_name);
    mcc_workshop_wire_pack(game.map.name,&item);
    previous=game;
    network_game_client_localize_map(&game);
    assert(!network_game_client_map_changed(&previous,&game));
    assert(mcc_workshop_host_item(game.map.name,&readback) && !strcmp(readback.id,item.id));
    memcpy(mcc_share_name,game.map.name,sizeof(mcc_share_name));
    guest.game=&game;
    assert(mcc_share_client_current());
    mcc_share_prompt_visible=mcc_share_prompt_download=1;
    assert(mcc_share_missing(game.map.name,game.mcc_content_sha256,game.mcc_metadata_sha256,NULL));
    assert(!stopped && !requested && !closed && mcc_share_prompt_download);
    mcc_workshop_wire_pack(game.map.name,&changed);
    network_game_client_localize_map(&game);
    assert(network_game_client_map_changed(&previous,&game));
    assert(!mcc_share_client_current());
    assert(mcc_share_missing(game.map.name,game.mcc_content_sha256,game.mcc_metadata_sha256,NULL));
    assert(stopped==1 && requested==1 && closed==1 && !mcc_share_prompt_download);
    assert(mcc_share_validation_token==7 && !mcc_share_prompt_pending && !mcc_share_prompt_visible);
    assert(mcc_share_client_current());
    memcpy(mcc_share_name,previous.map.name,sizeof(mcc_share_name));
    assert(mcc_workshop_host_item(game.map.name,&readback) && !strcmp(readback.id,changed.id));
    strcpy(game.map.name,"custom_maps\\arena");
    network_game_client_localize_map(&game);
    assert(!strcmp(game.map.name,"arena@ce") && !mcc_workshop_wire_unpack(game.map.name,&readback));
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
    browser_screen_map_missing("stock", 7);
    browser_screen_map_missing("other", 8);
    assert(!mcc_share_offer_workshop());
    browser_screen_workshop_missing("123456789", "Test");
    assert(browser_screen.stock_pending && !browser_screen.rejoin_pending);
    assert(!strcmp(browser_screen.offer_file,"stock") && browser_screen.offer_version==7);
    browser_screen.stock_pending=0;
    browser_screen_map_missing("arena", 9);
    browser_screen_map_missing("arena", 10);
    browser_screen_map_missing("stock", 7);
    assert(browser_screen.rejoin_pending && !browser_screen.stock_pending);
    assert(!strcmp(browser_screen.offer_file,"arena") && browser_screen.offer_version==9);
    browser_screen.rejoin_pending=0;
    assert(mcc_share_offer_workshop());
    browser_screen_map_missing("other", 11);
    assert(browser_screen.offer_workshop && !browser_screen.offer_file[0]);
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


def test_acknowledged_download_failure(tmp_path):
    cc = compiler()
    if not cc:
        pytest.skip("no C compiler")
    browser = read("port/linux/game/browser_screen.c")
    buttons = function(browser, "offer_button").split("case _offer_failed:")[1].split("case _offer_stock:")[0]
    path = tmp_path / "dismiss.c"
    path.write_text(r"""
#include <assert.h>
#include <string.h>
#include <stdio.h>
enum { FALSE, TRUE, _offer_none=0, _offer_failed, _gamepad_analog_button_a,
       _gamepad_analog_button_b, _gamepad_analog_button_y, _workshop_why_other };
static struct {
 int offer, active, connecting, rejoin_pending, offer_workshop;
 char offer_join_invite[32], offer_workshop_why[64], offer_display[32];
} browser_screen;
static int guide, resets, clears;
#define BROWSER_MAP_LENGTH 32
#define JOIN_REASON_MAP_MISSING "%s"
#define rejoin_given_up(reason) assert(0)
#define set_status(reason) (assert(!*(reason)), ++clears)
#define map_download_reset() (++resets)
#define workshop_why_kind(reason) 99
#define workshop_why_open(reason) (assert(!strcmp(reason,"Link Steam")), ++guide)
#define csstrncpy strncpy
#define platform_log(...) ((void)0)
""" + function(browser, "offer_given_up") + function(browser, "dismiss_download_failure") + """
static void press(int button) { switch (_offer_failed) { case _offer_failed:
""" + buttons + r"""
}}
int main(void) {
 for(int pending=0;pending<=1;pending++)
 for(int steam=0;steam<=1;steam++)
 for(int button=_gamepad_analog_button_a;button<=_gamepad_analog_button_y;button++) {
    if(!steam && button==_gamepad_analog_button_y) continue;
    guide=resets=clears=0;
    browser_screen.offer=_offer_failed;
    browser_screen.active=browser_screen.connecting=1;
    browser_screen.rejoin_pending=pending;
    browser_screen.offer_workshop=steam;
    strcpy(browser_screen.offer_join_invite,"previous");
    strcpy(browser_screen.offer_workshop_why,"Link Steam");
    press(button);
    assert(!browser_screen.rejoin_pending && !browser_screen.connecting && !browser_screen.offer);
    assert(!browser_screen.offer_workshop && !browser_screen.offer_join_invite[0]);
    assert(browser_screen.active==!pending && resets==1 && clears==1);
    assert(guide==(button==_gamepad_analog_button_y));
 }
 return 0;
}
""")
    exe = tmp_path / "dismiss.exe"
    subprocess.run([cc, "-std=c99", str(path), "-o", str(exe)], check=True, timeout=30)
    subprocess.run([str(exe)], check=True, timeout=5)


def test_party_follow_during_map_transfer(tmp_path):
    cc = compiler()
    if not cc:
        pytest.skip("no C compiler")
    path = tmp_path / "follow.c"
    path.write_text(r"""
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef int boolean;
#define FALSE 0
#define TRUE 1
#define BROWSER_INVITE_LENGTH 64
#define csstrncpy strncpy
#define platform_log(...) ((void)0)
#define platform_guide_capture(x) ((void)0)
#define event_manager_flush() ((void)0)
#define party_act(a,b) ((void)0)
#define p2p_invite_link_digits(x) ((x)+12)
enum { _offer_none, _offer_downloading };
enum { _playlist_none, _playlist_downloading };
#define SOCIAL_MATCH_TICKET_BYTES 128
struct social_match { char join[80], match[32], map[64]; };
static int browser_match_grant(const char *id, const char *invite, unsigned char *grant) {
 grant[0]=1;
 return !strcmp(id,"reserved") && strlen(invite)==44;
}
static struct {
 int active, connecting, rejoin_pending, stock_pending, offer;
 int playlist_offer, connect_open, password_open, password_keyboard;
 char connecting_name[64], connecting_match[32];
} browser_screen;
static struct { int follow_active, open, party; char follow_party[2], follow_link[80]; } guide;
struct social_party_member { const char *name; };
static struct social_party_member leader_data={"Guest"};
#define social_party_leader(p) (&leader_data)
static int menus=1, direct, attempts, accept;
#define main_menu_is_active() menus
#define p2p_join_invite(x) (++direct)
#define browser_screen_open() (browser_screen.active=1)
static void join_invite(const char *code, void *name, int open) {
 assert(strlen(code)==44 && !name && !open);
 attempts++;
 browser_screen.connecting=accept;
}
""" + function(read("port/linux/game/browser_screen.c"), "browser_screen_join_link") +
                    function(read("port/linux/game/browser_screen.c"), "browser_screen_join_match") +
                    function(read("port/linux/game/guide.c"), "follow_end") + r"""
int main(void) {
 strcpy(guide.follow_link,"halo://join/0123456789abcdef0123456789abcdef0123456789ab");
 strcpy(browser_screen.connecting_name,"Original");
 browser_screen.rejoin_pending=1; follow_end(TRUE); browser_screen.rejoin_pending=0;
 browser_screen.offer=_offer_downloading; follow_end(TRUE); browser_screen.offer=_offer_none;
 browser_screen.stock_pending=1; follow_end(TRUE); browser_screen.stock_pending=0;
 browser_screen.connecting=1; follow_end(TRUE); browser_screen.connecting=0;
 assert(!attempts && !direct && !browser_screen.active);
 struct social_match match={"","reserved","Gulch"};
 strcpy(match.join,guide.follow_link);
 int *dialogs[]={&browser_screen.playlist_offer,&browser_screen.connect_open,
                 &browser_screen.password_open,&browser_screen.password_keyboard};
 browser_screen.active=accept=1;
 strcpy(browser_screen.connecting_match,"previous");
 for(unsigned i=0;i<sizeof(dialogs)/sizeof(*dialogs);++i){
  *dialogs[i]=1;
  follow_end(TRUE);
  assert(!browser_screen_join_match(&match));
  assert(!attempts && !direct && !browser_screen.connecting);
  assert(!strcmp(browser_screen.connecting_match,"previous")&&!strcmp(browser_screen.connecting_name,"Original"));
  *dialogs[i]=0;
 }
 browser_screen.active=accept=0;
 follow_end(TRUE);
 assert(attempts==1 && !direct && !strcmp(browser_screen.connecting_name,"Original"));
 accept=1; follow_end(TRUE);
 assert(attempts==2 && !direct && !strcmp(browser_screen.connecting_name,"Guest's game"));
 menus=0; follow_end(TRUE);
 assert(direct==1 && attempts==2);
 menus=1;browser_screen.connecting=0;
 assert(browser_screen_join_match(&match)&&attempts==3&&!strcmp(browser_screen.connecting_match,"reserved"));
 return 0;
}
""")
    binary = tmp_path / "follow.exe"
    subprocess.run([cc, "-std=c99", "-Wall", "-Wextra", "-Werror", str(path), "-o", str(binary)], check=True, timeout=30)
    subprocess.run([str(binary)], check=True, timeout=10)


def test_reserved_map_rejoin(tmp_path):
    cc = compiler()
    if not cc:
        pytest.skip("no C compiler")
    browser = read("port/linux/game/browser_screen.c")
    dispatch = browser[browser.index("if (browser_screen.connecting_match[0])"):browser.index("if (joined > 0)", browser.index("if (browser_screen.connecting_match[0])"))]
    path = tmp_path / "rejoin.c"
    path.write_text(r"""
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define FALSE 0
#define TRUE 1
#define SOCIAL_MATCH_TICKET_BYTES 128
#define platform_log(...) ((void)0)
static int selections,tunnels;
#define join_first_player() (++selections)
#define browser_join(i,o) (++tunnels)
#define set_status(s) (++errors)
#define system_milliseconds() 1
#define csstrncpy strncpy
static struct {
 int active, offer, offer_cancel_pending;
 struct { char message[180]; } offer_progress;
 char offer_workshop_why[64];
 int connecting, connecting_time, connecting_map_checked, rejoin_pending, offer_workshop;
 char connecting_match[33], connecting_invite[65], rejoin_invite[65], rejoin_host[13];
} browser_screen;
typedef int boolean;
enum { _offer_none, _offer_downloading=1, _offer_failed };
static int repository,workshop,peer;
#define csmemset memset
#define map_download_start(...) (++repository)
#define map_download_get(...) ((void)0)
#define workshop_join_start(...) (++workshop)
#define map_download_host_allowed(...) 1
#define map_share_player_start(host,...) (assert(!strcmp(host,browser_screen.rejoin_host)),++peer)
#define rejoin_given_up(...) assert(0)
static int resets;
#define map_download_reset() (++resets)
static int errors, ordinary, reserved, valid;
static const char original[]="0123456789abcdef0123456789abcdef0123456789ab";
static int browser_match_grant(const char *id,const char *invite,unsigned char *grant){
 assert(!strcmp(id,"match") && !strcmp(invite,original));
 grant[0]=9;
 return valid;
}
long network_game_client_join_match_host(const char *invite,const unsigned char *grant){
 assert(grant[0]==9 && !strcmp(invite,original));return ++reserved;
}
static long network_game_client_join_invite_host(const char *invite){
 assert(!strcmp(invite,browser_screen.rejoin_host));return ++ordinary;
}
""" + function(browser, "transfer_assignment_current") + function(browser, "start_offered_download") + function(browser, "start_host_download") + function(browser, "browser_screen_match_downloading") + function(browser, "rejoin") + r"""
static void dispatch(void){
 long joined;
#ifndef HALO_CONSOLE_NO_GUIDE
""" + dispatch + r"""
 assert(joined>0);
}
int main(void){
 strcpy(browser_screen.rejoin_host,"0223456789ab");
 strcpy(browser_screen.connecting_invite,original);
 strcpy(browser_screen.rejoin_invite,original);
 strcpy(browser_screen.connecting_match,"match");
 valid=1;
 browser_screen.active=browser_screen.connecting=1;
 browser_screen.offer=_offer_downloading;
 assert(browser_screen_match_downloading("match",original));
 assert(!browser_screen_match_downloading("other",original));
 browser_screen.offer_cancel_pending=1;
 assert(!browser_screen_match_downloading("match",original));
 browser_screen.offer_cancel_pending=browser_screen.connecting=0;
 browser_screen.rejoin_pending=1;
 assert(browser_screen_match_downloading("match",original));
 browser_screen.rejoin_invite[43]='c';
 assert(!browser_screen_match_downloading("match",original));
 strcpy(browser_screen.rejoin_invite,original);
 valid=0;
 assert(!browser_screen_match_downloading("match",original));
 /* Assignment expires during download, before starting a new tunnel. */
 rejoin();
 assert(errors==1 && resets==1 && !browser_screen.rejoin_pending && !browser_screen.connecting);
 assert(!selections && !tunnels && !reserved && !ordinary);
 errors=resets=0;
 browser_screen.rejoin_pending=1;
 valid=1; rejoin(); dispatch();
 assert(reserved==1 && !ordinary && !errors && selections==1 && tunnels==1);
 /* Expiry after the tunnel opens must still stop the final handoff. */
 browser_screen.rejoin_pending=1;
 rejoin(); valid=0; dispatch();
 assert(errors==1 && reserved==1 && !ordinary && !browser_screen.connecting);
 browser_screen.rejoin_pending=1;
 browser_screen.rejoin_invite[43]='c'; rejoin(); dispatch();
 assert(ordinary==1 && !browser_screen.connecting_match[0]);
 strcpy(browser_screen.connecting_match,"match");
 browser_screen.rejoin_pending=1;
 browser_screen.rejoin_invite[0]=0; rejoin(); dispatch();
 assert(ordinary==2 && reserved==1 && errors==1);
 /* Expiry while waiting for consent or switching to a host transfer. */
 strcpy(browser_screen.connecting_match,"match");
 strcpy(browser_screen.connecting_invite,original);
 browser_screen.connecting=1;
 valid=1;start_offered_download();assert(repository==1&&!resets);
 valid=0;start_offered_download();assert(repository==1&&resets==1&&!browser_screen.connecting);
 browser_screen.rejoin_pending=1;
 start_host_download();assert(peer==1&&resets==1); /* ordinary LAN rejoin */
 strcpy(browser_screen.rejoin_invite,original);
 browser_screen.offer_workshop=1;browser_screen.offer=_offer_downloading;
 start_host_download();
 assert(peer==1&&!browser_screen.rejoin_pending&&!browser_screen.offer_workshop);
 assert(browser_screen.offer==_offer_none&&resets==2&&errors==3);
 browser_screen.offer_workshop=1;browser_screen.rejoin_pending=1;
 start_offered_download();assert(!workshop&&resets==3);
 browser_screen.offer_workshop=1;
 start_offered_download();assert(workshop==1&&resets==3); /* unrelated list selection */
 return 0;
}
""")
    binary = tmp_path / "rejoin.exe"
    subprocess.run([cc, "-std=c99", "-Wall", "-Wextra", "-Werror", str(path), "-o", str(binary)], check=True, timeout=30)
    subprocess.run([str(binary)], check=True, timeout=10)


def test_ce_cancel_during_rejoin(tmp_path):
    cc = compiler()
    if not cc:
        pytest.skip("no C compiler")
    browser = read("port/linux/game/browser_screen.c")
    press = function(browser, "offer_button").split("case _offer_downloading:")[1].split("case _offer_failed:")[0]
    follow = function(browser, "follow_download").split("#ifdef HALO_HOST_MAP_DOWNLOADS", 1)[1]
    path = tmp_path / "cancel.c"
    path.write_text(r"""
#include <assert.h>
#include <stdio.h>
enum { FALSE, TRUE, _offer_none, _offer_downloading, _offer_failed, _gamepad_analog_button_b,
       MAP_DOWNLOAD_RUNNING, MAP_DOWNLOAD_DONE, MAP_DOWNLOAD_FAILED, MAP_DOWNLOAD_CANCELLED,
       CE_MAP_CHECK_INTERVAL=100 };
static struct {
 int offer, offer_workshop, active, rejoin_pending, offer_cancel_pending, offer_time;
 int connecting_after_download, connecting_map_checked, ce_map_time, connecting_time;
 char offer_display[32];
 struct { int state; } offer_progress;
} browser_screen;
static int cancels, closed;
#define workshop_join_cancel() assert(0)
#define map_download_cancel() (++cancels)
#define map_download_get(p) ((void)0)
#define map_download_reset() assert(0)
#define offer_given_up(msg) (assert(!browser_screen.rejoin_pending), ++closed)
#define system_milliseconds() 1000
#define platform_log(...) ((void)0)
#define set_status(...) assert(0)
#define rejoin() assert(0)
static void press(int button) {switch(_offer_downloading) {case _offer_downloading:
""" + press + """
}}
static void poll(void) {
 char text[96];
#ifdef HALO_HOST_MAP_DOWNLOADS
""" + follow + r"""
int main(void) {
 for(int state=MAP_DOWNLOAD_DONE;state<=MAP_DOWNLOAD_CANCELLED;state++) {
    for(int pending=0;pending<=1;pending++) {
        browser_screen.rejoin_pending=pending;
        browser_screen.active=1;
        cancels=closed=browser_screen.ce_map_time=0;
        press(_gamepad_analog_button_b);
        browser_screen.offer_progress.state=MAP_DOWNLOAD_RUNNING;
        poll();
        assert(cancels==1 && !closed && browser_screen.offer_cancel_pending);
        browser_screen.offer_progress.state=state;
        poll();
        assert(closed==1 && !browser_screen.offer_cancel_pending && browser_screen.active==!pending);
        assert(browser_screen.ce_map_time==(state==MAP_DOWNLOAD_DONE ? 899 : 0));
    }
 }
 return 0;
}
""")
    exe = tmp_path / "cancel.exe"
    subprocess.run([cc, "-std=c99", str(path), "-o", str(exe)], check=True, timeout=30)
    subprocess.run([str(exe)], check=True, timeout=5)


def test_ce_rotation_after_download(tmp_path):
    cc = compiler()
    if not cc:
        pytest.skip("no C compiler")
    browser = read("port/linux/game/browser_screen.c")
    done = function(browser, "follow_download").split("case MAP_DOWNLOAD_DONE:")[1].split("case MAP_DOWNLOAD_FAILED:")[0]
    path = tmp_path / "rotation.c"
    path.write_text(r"""
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define HALO_CUSTOM_EDITION
#ifdef _WIN32
#define csstrcasecmp _stricmp
#else
#include <strings.h>
#define csstrcasecmp strcasecmp
#endif
typedef int boolean;
enum { FALSE, TRUE, NONE=-1, _offer_none=0, _map_family_custom_edition=1,
       CE_MAP_CHECK_INTERVAL=5, CONNECT_TIMEOUT=100, BROWSER_MAP_LENGTH=32 };
struct network_invite_advertisement {const char *map_name; unsigned long map_version; int compatible;};
static struct network_invite_advertisement ad={"sneak",42,1};
static int available, joins, offers, errors, probes, installed, listed, can_fetch=1, join_result=1;
static unsigned long requested, probed;
static struct {
 int connecting_map_checked,connecting_after_download,connecting,active,offer,rejoin_pending;
 unsigned long offer_version,ce_map_time,connecting_time,checked_version;
 char checked_map[128];
 char connecting_match[33],connecting_invite[65],rejoin_invite[65];
 int offer_workshop;
 const char *offer_file,*offer_display;
} browser_screen;
#define network_game_client_invite_host_advertisement(i,a) (*(a)=ad,available)
#define network_game_client_join_invite_host(i) (++joins,join_result)
#define SOCIAL_MATCH_TICKET_BYTES 64
static int granted,reserved;
static int browser_match_grant(const char *id,const char *invite,unsigned char *ticket){
 assert(!strcmp(id,"assigned")&&!strcmp(invite,"host"));
 memset(ticket,granted,SOCIAL_MATCH_TICKET_BYTES);
 return granted;
}
long network_game_client_join_match_host(const char *invite,const unsigned char *ticket){
 assert(!strcmp(invite,"host")&&ticket[0]==1); ++reserved; return 1;
}
#define map_family_parse(m,f,n) (strcpy(f,m),1)
#define map_family_is_xbox_format(f) 0
#define map_family_resources_ready(a,b) 1
#define _map_family_pack 2
#define _map_family_xbox 0
#define map_family_find(f,n,p,s) (assert((s)==512),++probes,probed=0,installed)
""" + function(read("port/linux/game/ui_map_list.c"), "ui_map_list_family_present") + r"""
#define map_archive_stock_name(n) 0
#define map_download_possible(n) can_fetch
#define map_family_probe_version(f,n,v,p,s) (assert(v),++probes, probed=(v), installed)
#define map_family_asked_host_gives_up(...) 0
#define map_family_folder(f) "maps_ce"
#define JOIN_REASON_MAP_MISSING "%s"
#define offer_stock(...) assert(0)
#define offer_map(n,v) (requested=(v), ++offers)
#define map_download_reset() ((void)0)
#define rejoin() assert(0)
static unsigned long now=10;
#define system_milliseconds() now
#define set_status(s) (errors+=!strncmp(s,"Server changed",14))
#define no_answer_reason() "timeout"
#define JOIN_REASON_CE_RESOURCES "resources"
#define JOIN_REASON_NEEDS_UPDATE "update"
#define network_game_client_refusal() ""
#define ui_widgets_close_all() ((void)0)
#define ui_widget_load_by_name_or_tag(...) ((void)0)
static void finished(void){
 char text[96];
 browser_screen.connecting=browser_screen.connecting_map_checked=1;
 browser_screen.offer_file=browser_screen.offer_display="Sneak";
 browser_screen.offer_version=42;
 do {
""" + done + "\n } while(0);\n}\n" + function(browser, "transfer_assignment_current") + function(browser, "wait_for_host") + r"""
int main(void){
 finished(); wait_for_host();
 assert(!joins && !offers && browser_screen.connecting);
 available=1; installed=1; wait_for_host();
 assert(joins==1 && !offers && probes==1);
 finished(); ad.map_version=43; installed=1; wait_for_host();
 assert(joins==2 && probes==2 && !offers);
 finished(); installed=0; wait_for_host();
 assert(joins==2 && probes==3 && offers==1 && requested==43);
 finished(); can_fetch=0; wait_for_host();
 assert(joins==2 && errors==1 && !browser_screen.connecting);
 finished(); can_fetch=1; ad.map_name="other"; wait_for_host();
 assert(joins==2 && offers==2 && probes==5);
 finished(); ad.map_name="Sneak"; browser_screen.offer_version=0; wait_for_host();
 assert(joins==2 && offers==3 && requested==43 && probes==6);
 /* Same version number on a different map cannot reuse the previous success. */
 finished(); ad.map_name="other"; ad.map_version=42; listed=1; wait_for_host();
 assert(joins==2 && offers==4 && requested==42 && probes==7);
 /* A matching side-by-side revision may not yet be indexed in the menu. */
 finished(); listed=0; installed=1; wait_for_host();
 assert(joins==3 && offers==4 && probes==8);
 /* With no version after a rotation to a different map, probe without the old revision. */
 finished(); listed=1; ad.map_name="other"; ad.map_version=0; wait_for_host();
 assert(joins==4 && offers==4 && probes==9 && probed==0);
 ad.map_name="Sneak";
 /* First join must check the actual revision even before a download. */
 browser_screen.connecting_map_checked=0; ad.map_version=43; installed=0; wait_for_host();
 assert(joins==4 && offers==5 && requested==43 && probes==10);
 browser_screen.connecting_map_checked=0; listed=0; installed=1; wait_for_host();
 assert(joins==5 && offers==5 && probes==11);
 /* Missing peer-only content still gets a chance to ask the host. */
 browser_screen.connecting_map_checked=0; installed=0; can_fetch=0; wait_for_host();
 assert(joins==6 && offers==5 && probes==12 && errors==1);
 /* A host that disappears during the transfer cannot be joined on stale data. */
 finished(); available=0; now=browser_screen.connecting_time+CONNECT_TIMEOUT+1; wait_for_host();
 assert(!browser_screen.connecting && joins==6 && offers==5 && probes==12);
 /* A stale listing cannot revive a removed download or cause a retry loop. */
 finished(); available=1; listed=1; can_fetch=1; ad.map_name="Sneak"; ad.map_version=42;
 wait_for_host();
 assert(!browser_screen.connecting && !browser_screen.connecting_after_download);
 assert(joins==6 && offers==5 && probes==13);
 /* An unversioned reply must not bypass a removed or replaced file. */
 finished(); ad.map_version=0; wait_for_host();
 assert(!browser_screen.connecting && joins==6 && offers==5 && probes==14 && probed==42);
 finished(); browser_screen.offer_version=0; wait_for_host();
 assert(!browser_screen.connecting && joins==6 && offers==5 && probes==15 && probed==0);
 finished(); listed=0; installed=1; wait_for_host();
 assert(joins==7 && offers==5 && probes==16 && probed==42);
 finished(); browser_screen.offer_version=0; wait_for_host();
 assert(joins==8 && offers==5 && probes==17 && probed==0);
 /* Address resolution can wait across a host rotation. */
 finished(); ad.map_version=42; join_result=0; wait_for_host(); wait_for_host();
 assert(joins==10 && offers==5 && probes==18 && browser_screen.connecting);
 available=0; wait_for_host();
 assert(joins==10 && probes==18);
 available=1; installed=0; ad.map_version=43; wait_for_host();
 assert(joins==10 && offers==6 && requested==43 && probes==19);
 /* Even the same advertised checksum cannot authorize another filename. */
 finished(); installed=1; wait_for_host();
 assert(joins==11 && probes==20);
 ad.map_name="other"; installed=0; wait_for_host();
 assert(joins==11 && offers==7 && probes==21);
 /* A restarted host can advertise the same revision after local removal.
    Recheck once after a discovery gap, never on every address retry. */
 installed=1; wait_for_host(); wait_for_host();
 assert(joins==13 && probes==22);
 available=0; wait_for_host(); wait_for_host();
 assert(joins==13 && probes==22);
 available=1; installed=0; wait_for_host();
 assert(joins==13 && probes==23 && offers==8);
 /* The transport supplies the protocol-specific reason before map work. */
 ad.compatible=0; ad.map_version=44; join_result=-1; wait_for_host();
 assert(joins==14 && !browser_screen.connecting && probes==23 && offers==8);
 ad.compatible=1; browser_screen.connecting=1;
 strcpy(browser_screen.connecting_match,"assigned");
 strcpy(browser_screen.connecting_invite,"host");
 wait_for_host();
 assert(!browser_screen.connecting && !reserved && offers==8 && probes==24);
 granted=1; browser_screen.connecting=1; wait_for_host();
 assert(offers==9 && requested==44 && !reserved);
 finished(); installed=1; wait_for_host();
 assert(reserved==1 && joins==14 && !browser_screen.connecting);
 /* Unversioned CE hosts must resolve the disk, even if the catalog
    predates a manual install or removal. No prior transfer applies. */
 browser_screen.connecting_match[0]=0;
 browser_screen.connecting=1; browser_screen.connecting_map_checked=0;
 browser_screen.connecting_after_download=0; ad.map_version=0; join_result=0;
 installed=1; listed=0;
 int before=probes;
 wait_for_host(); wait_for_host();
 assert(joins==16 && offers==9 && probes==before+1 && probed==0);
 available=0; wait_for_host();
 available=1; installed=0; listed=1; wait_for_host();
 assert(joins==16 && offers==10 && requested==0 && probes==before+2);
 return 0;
}
""")
    exe = tmp_path / "rotation.exe"
    subprocess.run([cc, "-std=c99", str(path), "-o", str(exe)], check=True, timeout=30)
    subprocess.run([str(exe)], check=True, timeout=5)


def test_invite_session_rotation(tmp_path):
    cc = compiler()
    if not cc:
        pytest.skip("no C compiler")
    manager = read("source/networking/network_client_manager.c")
    path = tmp_path / "invite.c"
    path.write_text(r'''
#include <assert.h>
#include <string.h>
typedef unsigned char byte;
typedef int boolean;
enum { FALSE, TRUE, NONE=-1, MAXIMUM_NETWORK_ADVERTISED_GAMES=4 };
#define csmemcmp memcmp
struct network_advertised_game { int valid, open; struct {byte data[8];} xnaddr; };
struct network_game_client {struct network_advertised_game available_games[4];};
#define network_game_client_advertised_game_is_valid(g) ((g)->valid)
''' + function(manager, "network_game_client_invite_identifier") +
        function(manager, "network_game_client_open_invite_index") + r'''
int main(void) {
 struct network_game_client c={0};
 byte id[6];
 assert(network_game_client_invite_identifier("001122334455",id));
 assert(id[0]==2);
 for(int i=0;i<4;i++){
   c.available_games[i].valid=1;
   memcpy(c.available_games[i].xnaddr.data+2,id,6);
 }
 c.available_games[1].xnaddr.data[7]++;
 c.available_games[1].open=1;
 assert(network_game_client_open_invite_index(&c,id)==NONE);
 c.available_games[2].open=1;
 assert(network_game_client_open_invite_index(&c,id)==2);
 c.available_games[3].open=1;
 assert(network_game_client_open_invite_index(&c,id)==NONE);
 c.available_games[2].valid=0;
 assert(network_game_client_open_invite_index(&c,id)==3);
 return 0;
}
''')
    exe = tmp_path / "invite.exe"
    subprocess.run([cc, "-std=c99", str(path), "-o", str(exe)], check=True, timeout=30)
    subprocess.run([str(exe)], check=True, timeout=5)
