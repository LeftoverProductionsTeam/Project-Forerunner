"""Runs the C tests of the Guide's data (port/linux/src/social.c: its rows,
the polling schedule and presence's), with the build machine's C compiler.
The unit has no SDL or game dependency, so it compiles anywhere."""
import shutil
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parent.parent


def compiler():
    """Finds a C compiler on the build machine.

    Returns the path of clang, cc or gcc (the first found), or None.
    """
    for name in ("clang", "cc", "gcc"):
        path = shutil.which(name)
        if path:
            return path
    return None


def test_profile_page_visibility_controls(tmp_path):
    from harness import function
    from test_hud_button_style import run_c
    source = (ROOT / "port/linux/game/profile_screen.c").read_text()
    run_c(tmp_path, r"""
#include <stdio.h>
#include <assert.h>
#include <string.h>
typedef int boolean;
enum { FALSE, TRUE };
static int connected = 1, updates;
static struct {
    struct {
        int has_privacy, locked, hide_stats, hide_heatmaps, show_presence, show_clan_tag, appear_offline;
        char friend_requests[24], who_can_join[24], clan_presence[24], page_presence[24];
    } profile;
} profile_screen;
static void refresh(int force) {}
static int linked(void) { return connected; }
static void browser_profile_privacy(const char *name, int value) { assert(0); }
static void browser_profile_friends_privacy(const char *name, const char *value) {
    assert(!strcmp(name, "page_presence") && !strcmp(value, "everyone"));
    ++updates;
}
""" + "\n".join(function(source, name) for name in (
        "page_presence_known", "profile_screen_site_setting", "profile_screen_site_setting_write")) + r"""
int main(void) {
    char text[24];
    const char *key = "page_presence";
    profile_screen.profile.has_privacy = 1;
    assert(!profile_screen_site_setting_write(key, "everyone"));
    strcpy(profile_screen.profile.page_presence, "unknown");
    assert(!profile_screen_site_setting(key, text, sizeof(text)));
    strcpy(profile_screen.profile.page_presence, "friends");
    assert(profile_screen_site_setting(key, text, sizeof(text)) && !strcmp(text, "friends"));
    assert(!profile_screen_site_setting_write(key, "invite"));
    profile_screen.profile.locked = 1;
    assert(!profile_screen_site_setting_write(key, "everyone"));
    profile_screen.profile.locked = 0;
    connected = 0;
    assert(!profile_screen_site_setting_write(key, "everyone"));
    connected = 1;
    assert(profile_screen_site_setting_write(key, "everyone") && updates == 1);
    return 0;
}
""")


def test_social(tmp_path):
    """Builds the social unit (and the activity unit its status lines use, and
    the profile unit that reads the site's friends) with its tests, warnings as errors, and runs them."""
    cc = compiler()
    if not cc:
        pytest.skip("no C compiler")
    binary = tmp_path / "social_test"
    build = subprocess.run(
        [cc, "-std=c11", "-Wall", "-Wextra", "-Werror", "-O1",
         str(ROOT / "port" / "linux" / "tests" / "social_test.c"),
         str(ROOT / "port" / "linux" / "src" / "social.c"),
         str(ROOT / "port" / "linux" / "src" / "discord_activity.c"),
         str(ROOT / "port" / "linux" / "src" / "delta_profile.c"),
         "-DHALO_GAME_BROWSER",
         "-o", str(binary)],
        capture_output=True, text=True,
    )
    assert build.returncode == 0, build.stdout + build.stderr
    result = subprocess.run([str(binary)], capture_output=True, text=True)
    assert result.returncode == 0, result.stdout + result.stderr


def test_guide_party_actions_are_sent():
    """Every party action DELTA asks for (guide.c's party_act calls, and
    what debug.party_test may name) is one social_party_fields builds and
    the site takes (social.c's social_party_actions): NEW PARTY CODE's
    "code" once went nowhere, refused before it was sent."""
    import re

    social = (ROOT / "port" / "linux" / "src" / "social.c").read_text()
    table = re.search(r"social_party_actions\[\] =\s*\{(.*?)\};", social, re.S)
    assert table, "social.c has no social_party_actions table"
    taken = set(re.findall(r'"([a-z]+)"', table.group(1)))
    guide = (ROOT / "port" / "linux" / "game" / "guide.c").read_text()
    sent = set(re.findall(r'party_act\("([a-z]*)"', guide))
    # (and a choice of two: party_act(kick ? "kick" : "lead", ...))
    for pair in re.findall(r'party_act\([^;]*\?\s*"([a-z]+)"\s*:\s*"([a-z]+)"', guide):
        sent |= set(pair)
    assert sent, "no party_act calls found in guide.c"
    assert sent <= taken, f"guide.c sends party actions social.c refuses: {sorted(sent - taken)}"


def matchmaking_fixture():
    """Use the actual Guide actions against a deterministic browser and client."""
    source = (ROOT / "port/linux/game/guide.c").read_text()
    browser = (ROOT / "port/linux/game/browser_screen.c").read_text()
    worker = (ROOT / "port/linux/src/browser.c").read_text()
    keep = worker[worker.index("static void match_keep("):worker.index("static void update_match(void)\n{")]
    reply = worker[worker.index("if (owner != match_owner)"):worker.index("else if (polling && status >= 400")]
    resume = browser.split("\n\t\tfollow_download();\n", 1)[1].split("\n\t}", 1)[0]

    def section(first, last):
        start = source.index(first)
        return source[start:source.index(last, start)]

    return r"""
#include <assert.h>
#include <string.h>
#include "social.h"
#include <stdio.h>
typedef int boolean;
enum { TRUE = 1, FALSE = 0, BROWSER_SOCIAL_BUSY, BROWSER_SOCIAL_REFUSED };
struct browser_social_result { int state; char message[80]; };
static struct { int party_kept, row[32]; char name[48]; } guide;
static int state, closed, reached, failed, response, requests, downloading;
static unsigned long now;
static const char *expected, *code;
static struct social_match service;
static int checking_status;
static int browser_match_get(struct social_match *m, int *serial, int *checking) {
    *checking=checking_status;
    *m = service; *serial = state; return 1;
}
static void browser_match_result(struct browser_social_result *r) { r->state = response; }
static void browser_match_set_has(const char *has) { assert(!strcmp(has,"xbox")); }
static void browser_match_list_now(void) { requests++; }
static void party_message_set(const char *text) { (void)text; }
static unsigned long system_milliseconds(void) { return now; }
static void guide_close(void) { closed++; }
static int p2p_joined_invite(char *invite, int size) {
    social_copy_text(invite, size, code); return 1;
}
#include <stdio.h>
static unsigned long match_owner;
enum { BROWSER_SOCIAL_DONE = 20 };
static struct {
    struct social_match match;
    int action_wanted, polling, serial, started, poll_time, known, absent, search_checks;
    char action[12], value[SOCIAL_MATCH_ID_SIZE], name[48];
    struct browser_social_result result;
} matchmaking;
#define elapsed(since,wait) ((now-(since)) >= (wait))
""" + keep + r"""
#undef elapsed
static int unlocks;
#define pthread_mutex_unlock(lock) (++unlocks)
#define p2p_now() 42
static void poll_reply(unsigned long owner, struct social_match read) {
    int parsed = 1, polling = 1;
""" + reply + r"""
}
static int browser_match_act(const char *action, const char *value, int n, const char *name, const char *invite) {
    if (!strcmp(action,"joined") || !strcmp(action,"failed")) assert(!strcmp(invite,"abc"));
    else assert(!invite);
    assert(expected && !strcmp(expected,action) && n == 1 && name == guide.name);
    if (!strcmp(action,"search")) assert(!strcmp(value,"ffa"));
    if (!strcmp(action,"joined") || !strcmp(action,"failed")) assert(!strcmp(value,"game"));
    expected = NULL;
    return 1;
}
""" + section("enum\n{\n\t_party_item_member", "struct guide_target") + section(
        "static struct\n{\n\tstruct social_match data;", "static short party_actions("
    ) + r"""
boolean browser_screen_join_match(const struct social_match *m) { return m == &hopper.data; }
boolean browser_screen_match_downloading(const char *id, const char *invite) {
    assert(!strcmp(id,"game") && !strcmp(invite,"abc"));
    return downloading;
}
boolean network_game_client_match_reached(void) { return reached; }
int p2p_join_failure(void) { return failed; }
#define HALO_GUIDE 1
enum { _offer_none, _offer_failed };
static struct {
    int offer, connecting, offer_cancel_pending;
    const char *connecting_match, *connecting_invite;
} browser_screen = { _offer_none, 1, 0, "game", "abc" };
static int granted;
static int browser_match_grant(const char *id, const char *invite, unsigned char *grant) {
    assert(!strcmp(id,"game") && !strcmp(invite,"abc"));
    grant[0] = 1;
    return granted;
}
static void finish_download(void) {
""" + resume + r"""
}
static void activate(short action) {
    struct party_item item = {_party_item_action, action};
    switch (item.index) {
""" + section("case _party_action_match:\n", "case _party_action_start:\n") + r"""
    }
}
int main(void) {
    match_update();
    assert(!requests);
    service.playlist_count = 3;
    strcpy(service.playlists[0].id,"ceonly");
    service.playlists[0].need_count = 1;
    strcpy(service.playlists[0].needs[0],"ce");
    strcpy(service.playlists[1].id,"team");
    strcpy(service.playlists[2].id,"ffa");
    activate(_party_action_match);
    match_update();
    assert(requests == 1 && !strcmp(hopper.selected,"team"));
    activate(_party_action_next_playlist);
    expected = "search";
    activate(_party_action_search);
    assert(!expected && hopper.busy);
    activate(_party_action_search);
    service.state = SOCIAL_MATCH_SEARCHING;
    state++;
    match_update();
    expected = "cancel";
    activate(_party_action_cancel_search);
    assert(!expected);
    service.state = SOCIAL_MATCH_IDLE;
    state++;
    match_update();
    expected = "search";
    activate(_party_action_search);
    assert(!expected);
    service.state = SOCIAL_MATCH_FOUND;
    strcpy(service.match,"game");
    strcpy(service.join,"halo://join/abc");
    state++;
    match_update();
    activate(_party_action_join_match);
    assert(closed == 1);
    reached = 1;
    code = "wrong";
    match_update();
    assert(hopper.joining[0]);
    code = "abc";
    expected = "joined";
    match_update();
    assert(!expected && !hopper.joining[0]);
    match_update();
    activate(_party_action_join_match);
    reached = 0;
    failed = 1;
    downloading = 1;
    /* A map finishing just before timeout must leave time to connect.
     * Neither a different assignment nor a changed invite buys more time. */
    failed = 0;
    now = SOCIAL_MATCH_JOIN_TIME - 1;
    guide_match_resume("other","abc");
    guide_match_resume("game","abd");
    finish_download(); /* expired grant */
    granted = 1;
    browser_screen.offer_cancel_pending = 1;
    finish_download();
    browser_screen.offer_cancel_pending = 0;
    browser_screen.offer = _offer_failed;
    finish_download();
    assert(hopper.since == 0);
    browser_screen.offer = _offer_none;
    finish_download();
    downloading = 0;
    now += SOCIAL_MATCH_JOIN_TIME - 1;
    match_update();
    assert(hopper.joining[0]);
    now++;
    expected = "failed";
    match_update();
    assert(!expected && !hopper.joining[0]);
    match_update();
    activate(_party_action_join_match);
    failed = downloading = 1;
    now += SOCIAL_MATCH_JOIN_TIME + 1;
    match_update();
    assert(hopper.joining[0]);
    downloading = 0;
    now += SOCIAL_MATCH_JOIN_SETTLE - 1;
    match_update();
    assert(hopper.joining[0]);
    now++;
    expected = "failed";
    match_update();
    assert(!expected && !hopper.joining[0]);
    match_update();
    activate(_party_action_join_match);
    service.has_state = 1;
    matchmaking.match = service;
    matchmaking.action_wanted = 1;
    strcpy(matchmaking.action,"joined");
    strcpy(matchmaking.value,"game");
    match_keep(&service);
    assert(matchmaking.action_wanted);
    /* Same match ID, new host while the old connection reports success. */
    strcpy(service.join,"halo://join/abd");
    state++;
    reached = 1;
    match_update();
    assert(!hopper.joining[0] && !hopper.reached);
    match_keep(&service);
    assert(!matchmaking.action_wanted && matchmaking.result.state == BROWSER_SOCIAL_DONE);
    strcpy(matchmaking.action,"failed");
    matchmaking.action_wanted = 1;
    strcpy(service.match,"other");
    match_keep(&service);
    assert(!matchmaking.action_wanted);
    matchmaking.started = matchmaking.polling = matchmaking.action_wanted = 1;
    matchmaking.result.state = BROWSER_SOCIAL_BUSY;
    matchmaking.match.playlist_count = 1;
    strcpy(matchmaking.match.playlists[0].id,"ffa");
    strcpy(matchmaking.match.ticket,"old");
    strcpy(matchmaking.name,"old player");
    matchmaking.match.seat_busy = 1;
    int serial = matchmaking.serial;
    match_owner_changed();
    assert(match_owner==1 && matchmaking.serial==serial+1);
    assert(matchmaking.result.state==BROWSER_SOCIAL_REFUSED && !matchmaking.action_wanted);
    assert(!matchmaking.polling && !matchmaking.match.seat_busy && !matchmaking.name[0]);
    assert(!matchmaking.match.ticket[0] && !matchmaking.match.join[0] && !matchmaking.match.match[0]);
    assert(matchmaking.match.state==SOCIAL_MATCH_IDLE && matchmaking.match.playlist_count==1);
    assert(!strcmp(matchmaking.match.playlists[0].id,"ffa"));
    matchmaking.action_wanted=1;
    strcpy(matchmaking.action,"search");
    matchmaking.result.state=BROWSER_SOCIAL_BUSY;
    poll_reply(0,service);
    assert(unlocks==1 && matchmaking.poll_time==0 && matchmaking.serial==serial+1);
    assert(matchmaking.action_wanted && matchmaking.result.state==BROWSER_SOCIAL_BUSY);
    assert(!matchmaking.match.join[0] && !matchmaking.match.ticket[0]);
    poll_reply(match_owner,service);
    assert(matchmaking.poll_time==42 && matchmaking.serial==serial+2);
    assert(!strcmp(matchmaking.match.match,"other"));
    matchmaking.known=1;
    serial=matchmaking.serial;
    match_list_unavailable(0);
    match_list_unavailable(408);
    match_list_unavailable(429);
    match_list_unavailable(503);
    assert(matchmaking.known==1 && matchmaking.serial==serial && !matchmaking.absent);
    assert(matchmaking.action_wanted && matchmaking.result.state==BROWSER_SOCIAL_BUSY);
    match_list_unavailable(404);
    assert(matchmaking.known==-1 && matchmaking.absent && !matchmaking.action_wanted);
    assert(matchmaking.result.state==BROWSER_SOCIAL_REFUSED && matchmaking.result.message[0]);
    matchmaking.absent=matchmaking.known=0;
    match_list_unavailable(503);
    assert(matchmaking.known==-1 && !matchmaking.absent);
    matchmaking.polling=0;
    service.state=SOCIAL_MATCH_IDLE;
    match_keep(&service);
    checking_status=1;
    match_update();
    assert(hopper.checking && !hopper.busy);
    activate(_party_action_search);
    expected="cancel";
    activate(_party_action_cancel_search);
    assert(!expected && hopper.busy);
    matchmaking.poll_time=now=100;
    match_search_reply(0,0,0);
    for(int i=0;i<3;i++){
        now+=SOCIAL_MATCH_POLL-1;
        assert(!match_poll_due(0));
        now++;
        assert(match_poll_due(0) && !matchmaking.action_wanted);
        assert(!match_action_available("search") && match_action_available("cancel"));
        match_poll_finished();
        matchmaking.poll_time=now;
    }
    assert(match_action_available("search"));
    now+=SOCIAL_MATCH_POLL_PARTY;
    assert(!match_poll_due(0) && match_poll_due(1));
    match_search_reply(0,429,0);
    assert(!match_poll_due(0));
    match_search_reply(0,0,1);
    assert(!match_poll_due(0));
    match_search_reply(0,502,0);
    assert(match_poll_due(0));
    service.state=SOCIAL_MATCH_FOUND;
    match_keep(&service);
    assert(!matchmaking.search_checks && matchmaking.polling);
    assert(!match_action_available("search") && match_action_available("joined"));
    service.state=SOCIAL_MATCH_IDLE;
    match_keep(&service);
    match_search_reply(0,408,0);
    assert(matchmaking.search_checks);
    match_owner_changed();
    assert(!match_poll_due(0));
    return 0;
}
"""


def test_guide_matchmaking(tmp_path):
    cc = compiler()
    if not cc:
        pytest.skip("no C compiler")
    src = ROOT / "port/linux/src"
    fixture = tmp_path / "guide_match.c"
    fixture.write_text(matchmaking_fixture(), encoding="utf-8")
    binary = tmp_path / "guide_match"
    subprocess.run([cc, "-std=c11", "-Wall", "-Wextra", "-Werror", "-I", str(src),
                    str(fixture), str(src / "social.c"), str(src / "discord_activity.c"),
                    str(src / "delta_profile.c"), "-DHALO_GAME_BROWSER", "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)


def ark_match_fixture():
    """Exercise delayed title joins at the actual Guide/transport boundary."""
    from harness import function
    guide = (ROOT / "port/common/ui/game/guide.c").read_text()
    return r"""
#include <assert.h>
#include <string.h>
#include "social.h"
#include "delta_profile.h"
#define csmemset memset
static struct social_match assignment;
static struct {
    char match_joining[SOCIAL_MATCH_ID_SIZE];
    char match_invite[SOCIAL_PARTY_LINK_SIZE];
} guide;
static int calls;
static long long now = 255;
static int browser_match_grant(const char *id, const char *invite, unsigned char *ticket)
{
    return social_match_grant(&assignment, id, invite, now, ticket);
}
long network_game_client_join_match_host(const char *invite, const unsigned char *ticket)
{
    assert(!strcmp(invite, assignment.join + 12));
    assert(!memcmp(ticket, "CMTK", 4));
    return ++calls == 1 ? 0 : 1;
}
""" + function(guide, "guide_match_join_host") + r"""
int main(void)
{
    const char *id = "00112233445566778899aabbccddeeff";
    const char *invite = "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";
    assignment.state = SOCIAL_MATCH_FOUND;
    strcpy(assignment.match, id);
    strcpy(assignment.join, "halo://join/");
    strcat(assignment.join, invite);
    memset(assignment.ticket, '0', sizeof(assignment.ticket)-1);
    memcpy(assignment.ticket, "434d544b01010000", 16);
    memcpy(assignment.ticket + 24, "00010000", 8);
    memcpy(assignment.ticket + 32, id, 32);
    strcpy(guide.match_joining, id);
    strcpy(guide.match_invite, invite);
    assert(guide_match_join_host(id, invite) == 0);
    now = 256;
    assert(guide_match_join_host(id, invite) == -1 && calls == 1);
    memcpy(assignment.ticket + 24, "00020000", 8);
    assert(guide_match_join_host(id, invite + 1) == -1 && calls == 1);
    assert(guide_match_join_host(id + 1, invite) == -1 && calls == 1);
    assert(guide_match_join_host(id, invite) == 1 && calls == 2);
    guide.match_joining[0] = 0;
    assert(guide_match_join_host(id, invite) == -1 && calls == 2);
    return 0;
}
"""


def test_ark_match_transport(tmp_path):
    cc = compiler()
    if not cc:
        pytest.skip("no C compiler")
    src = ROOT / "port/linux/src"
    fixture = tmp_path / "ark_match.c"
    fixture.write_text(ark_match_fixture(), encoding="utf-8")
    binary = tmp_path / "ark_match"
    subprocess.run([cc, "-std=c11", "-Wall", "-Wextra", "-Werror", "-I", str(src),
                    str(fixture), str(src / "social.c"), str(src / "discord_activity.c"),
                    "-DHALO_GAME_BROWSER", "-DHALO_HALO2", "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)
