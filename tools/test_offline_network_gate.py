"""Run the desktop network gate against fake jobs and peers, without sockets."""
from pathlib import Path

from harness import function
from test_hud_button_style import run_c

SRC = Path(__file__).resolve().parents[1] / "port/linux/src"


def source(name):
    return (SRC / name).read_text(encoding="utf-8")


def http_gate():
    http = source("posix_browser.c")
    tls = http[http.index("#ifdef _MSC_VER\nstatic __declspec(thread) int player_asks;"):
               http.index("static long long monotonic_milliseconds(void)")]
    return f"""
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define HALO_GAME_BROWSER
#include "{(SRC / 'network_gate.h').as_posix()}"
#include "{(SRC / 'http_url_rules.h').as_posix()}"
""" + r"""
static int online;
static int config_boolean(const char *key) { assert(!strcmp(key, "network.online")); return online; }
static void platform_log(const char *text, ...) { (void)text; }
static void set_error(char *out, int size, const char *text, int code) {
    assert(!code); snprintf(out, size, "%s", text);
}
""" + function(source("port_config.c"), "network_online_allowed") + "\n" + tls


def test_offline_exact_hosts_redirects_and_player_scope(tmp_path):
    http = source("posix_browser.c")
    for name in ("request_as", "download_request"):
        body = function(http, name)
        assert body.index("parse_url(") < body.index("refused(url,") < body.index("connection_open(")
    redirects = function(http, "posix_browser_download_open")
    assert redirects.index("for (redirect =") < redirects.index("download_request(current,")
    run_c(tmp_path, http_gate() + r"""
#ifdef _WIN32
#include <windows.h>
static DWORD WINAPI background(LPVOID unused) {
    (void)unused;
    return network_request_allowed("https://example.org/poll");
}
#endif
int main(void) {
    const char *denied[] = {
        "http://localhost.example/", "https://127.0.0.1.example/", "https://localhost@other/",
        "http://localhost:1234@other/", "http://user@localhost/", "https://[::1]:80@other/",
        "https://127.0.0.10/", "http://127.1/", "http://2130706433/", "http://0x7f000001/",
        "http://localhost:/", "https://localhost:65536/", "https://localhost:1x/",
        "https://localhost?no-path", "ftp://localhost", "https://example.org/"
    };
    unsigned int i;
    char error[128];
    const char *site = "https://example.org/maps";
    assert(!network_request_allowed(NULL));
    for (i = 0; i < sizeof(denied) / sizeof(denied[0]); i++)
        assert(!network_request_allowed(denied[i]));
    assert(network_request_allowed("http://127.0.0.1"));
    assert(network_request_allowed("https://[::1]:8443/maps"));
    assert(network_request_allowed("HTTP://LOCALHOST:3000/api"));
    assert(!refused("https://localhost/catalog", error, sizeof(error)));
    assert(refused(site, error, sizeof(error)) && !strcmp(error, NETWORK_GATE_REFUSED));
    network_player_asks_begin();
    network_player_asks_begin();
    network_player_asks_end();
    assert(!refused(site, error, sizeof(error)));
#ifdef _WIN32
    {
        DWORD status;
        HANDLE thread = CreateThread(NULL, 0, background, NULL, 0, NULL);
        assert(thread && WaitForSingleObject(thread, 3000) == WAIT_OBJECT_0);
        assert(GetExitCodeThread(thread, &status) && !status);
        CloseHandle(thread);
    }
#endif
    network_player_asks_end();
    network_player_asks_end();
    assert(!network_request_allowed(site));
    online = 1;
    assert(network_request_allowed(site));
    return 0;
}
""")


def test_update_consent_follows_only_the_explicit_download(tmp_path):
    updater = source("updater.c")
    assert "network.online" in function(updater, "updater_start")
    check = function(updater, "updater_check_now")
    assert check.index("&updater_player_started, 1") < check.index("SDL_CreateThread")
    assert check.index("if (!thread)") < check.index("&updater_player_started, 0")
    posix = source("posix_update.c")
    assert posix.index("network_request_allowed(url)") < posix.index("download.file = fopen(")
    assert posix.index("network_request_allowed(current)") < posix.index("status = https_get(current")
    windows = (SRC.parents[1] / "windows/src/win32_update.c").read_text(encoding="utf-8")
    assert windows.count("WINHTTP_ACCESS_TYPE_NO_PROXY") == 2
    assert windows.count("WINHTTP_OPTION_REDIRECT_POLICY_NEVER") == 2
    run_c(tmp_path, http_gate() + r"""
typedef void *update_progress_proc;
static int updater_player_started;
#define SDL_GetAtomicInt(p) (*(p))
static int allowed, result;
static int update_download(const char *url, const char *path, unsigned long long size,
        update_progress_proc proc, void *ctx, char *error, int cap) {
    assert(!!network_request_allowed(url) == allowed);
    return result;
}
""" + function(updater, "updater_get") + r"""
int main(void) {
    const char *url = "https://example.org/update";
    for (updater_player_started = 1; updater_player_started >= 0; --updater_player_started) {
        allowed = updater_player_started;
        for (result = 0; result <= 1; ++result) {
            assert(updater_get(url, "unused", 0, NULL, NULL, NULL, 0) == result);
            assert(!network_request_allowed(url));
        }
    }
    return 0;
}
""")


def test_browser_pauses_background_jobs_without_widening_player_requests(tmp_path):
    browser = source("browser.c")
    jobs = ("update_identity update_revoked update_hosting send_report send_client_report send_claims "
            "check_profile update_game_profile update_presence update_social update_party update_cards "
            "update_list update_anchors").split()
    explicit = ("open_profile", "update_connect", "update_approve", "update_clip_upload")
    stubs = "".join(f"static void {job}(void) {{assert(!player_asks); automatic++;}}\n" for job in jobs)
    stubs += "".join(f"static void {job}(void) {{assert(player_asks == 1); asked++;}}\n" for job in explicit)
    assert "browser_poll();" in function(browser, "browser_thread")
    run_c(tmp_path, http_gate() + r"""
#define HALO_DELTA_IDENTITY
#define HALO_DELTA_PEER_IDENTITY
#define pthread_mutex_lock(lock) ((void)0)
#define pthread_mutex_unlock(lock) ((void)0)
enum { BROWSER_LIST_ANSWERED, BROWSER_LIST_WAITING, BROWSER_LIST_FAILED, BROWSER_LIST_NONE, BROWSER_LIST_OFF };
static struct { int list_failed, list_time, game_count; } browser;
static int automatic, asked, checkins;
static const char *site = "https://example.org/";
static const char *config_string(const char *key) { assert(!strcmp(key, "network.browser_url")); return site; }
static void usage_checkin_update(void) { assert(online && !player_asks); checkins++; }
""" + stubs + function(browser, "browser_site_allowed") + function(browser, "browser_poll")
          + function(browser, "browser_list_status") + f"""
enum {{ JOBS = {len(jobs)}, PLAYER = {len(explicit)} }};
""" + r"""
int main(void) {
    browser.game_count = 3;
    browser_poll();
    assert(browser_list_status() == BROWSER_LIST_OFF);
    assert(!automatic && !checkins && asked == PLAYER && !player_asks);
    online = 1;
    browser_poll();
    assert(browser_list_status() == BROWSER_LIST_ANSWERED);
    assert(automatic == JOBS && checkins == 1 && asked == PLAYER * 2 && !player_asks);
    online = 0;
    site = "http://localhost:8010/";
    browser_poll();
    assert(automatic == JOBS * 2 && checkins == 1 && asked == PLAYER * 3);
    assert(!network_request_allowed("https://example.org/") && !player_asks);
    site = "";
    browser_poll();
    assert(automatic == JOBS * 2 && checkins == 1 && asked == PLAYER * 3);
    return 0;
}
""")


def test_offline_cancels_pending_connections_but_keeps_players(tmp_path):
    p2p = source("p2p.c")
    signal = source("p2p_signal.c")
    thread = function(p2p, "p2p_thread")
    automatic = thread[thread.index("if (!offline)", thread.index("expire_proxies();")):]
    automatic = automatic[:automatic.index("\n\t\t}")]
    for name in ("public_address_update", "stun_update", "update_probes", "update_ping_probes", "update_upnp"):
        assert name + "();" in automatic
    run_c(tmp_path, r"""
#include <assert.h>
#include <string.h>
enum { MAXIMUM_RETRY_INTERVAL = 200, P2P_MAXIMUM_PLAYER_JOINS = 1, P2P_MAXIMUM_PROBES = 1, P2P_MAXIMUM_PEERS = 3 };
struct broker { int ours, socket, failures; unsigned long state_time; };
struct peer { int used, connected, probe; };
static struct {
    int offline, doorbell_only, broker_count;
    struct broker brokers[2];
} signalling;
static struct {
    int join_requested, joining, join_gave_up, locked_waiting;
    struct { int used, asked, identifier; } reaching[1];
    struct { int used; } probes[1];
    struct peer peers[3];
} p2p;
static int closes, stopped, reached;
static unsigned long p2p_now(void) { return 900; }
static void platform_log(const char *s) { (void)s; }
static void broker_close(struct broker *b, int failed) { assert(!failed); closes++; b->socket = -1; }
static void p2p_signal_stop_joining(void) { stopped++; }
static void p2p_signal_stop_joining_player(int id) { assert(id == 27); reached++; }
static void probe_end(int i) { p2p.probes[i].used = 0; }
static void drop_peer(struct peer *peer, const char *why) { assert(why); peer->used = 0; }
""" + function(signal, "broker_used") + function(signal, "p2p_signal_offline")
          + function(p2p, "internet_play_changed") + r"""
int main(void) {
    struct broker *ours = signalling.brokers, *other = ours + 1;
    signalling.broker_count = 2;
    signalling.doorbell_only = ours->ours = 1;
    assert(broker_used(ours) && !broker_used(other));
    ours->failures = 3;
    p2p.join_requested = p2p.joining = p2p.locked_waiting = 1;
    p2p.probes[0].used = p2p.reaching[0].used = p2p.reaching[0].asked = 1;
    p2p.reaching[0].identifier = 27;
    p2p.peers[0].used = p2p.peers[0].connected = 1;
    p2p.peers[1].used = p2p.peers[2].used = 1;
    p2p.peers[2].connected = p2p.peers[2].probe = 1;
    internet_play_changed(1);
    assert(!broker_used(ours) && !broker_used(other) && ours->socket == -1 && other->socket == -1);
    assert(p2p.peers[0].used && !p2p.peers[1].used && !p2p.peers[2].used);
    assert(!p2p.reaching[0].used && !p2p.probes[0].used && reached == 1 && stopped == 1);
    assert(!p2p.joining && !p2p.join_requested && !p2p.locked_waiting && p2p.join_gave_up);
    p2p_signal_offline(1);
    assert(closes == 2);
    internet_play_changed(0);
    assert(ours->failures == 0 && ours->state_time == p2p_now() - MAXIMUM_RETRY_INTERVAL);
    assert(broker_used(ours) && !broker_used(other) && p2p.peers[0].used);
    signalling.doorbell_only = 0;
    assert(broker_used(other) && stopped == 1);
    return 0;
}
""")
