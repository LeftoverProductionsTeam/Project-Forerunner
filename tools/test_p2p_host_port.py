"""Runs the C tests of the port a host's tunnel takes (2302, the next free
one, or a chosen one: port/linux/src/p2p_host_port.h), with the build
machine's C compiler. The unit has no SDL or game dependency, so it
compiles anywhere."""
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


def test_p2p_host_port(tmp_path):
    """Builds the host port unit with its tests, warnings as errors, and runs them."""
    cc = compiler()
    if not cc:
        pytest.skip("no C compiler")
    binary = tmp_path / "p2p_host_port_test"
    build = subprocess.run(
        [cc, "-std=c11", "-Wall", "-Wextra", "-Werror", "-O1",
         str(ROOT / "port" / "linux" / "tests" / "p2p_host_port_test.c"),
         "-o", str(binary)],
        capture_output=True, text=True,
    )
    assert build.returncode == 0, build.stdout + build.stderr
    result = subprocess.run([str(binary)], capture_output=True, text=True)
    assert result.returncode == 0, result.stdout + result.stderr


@pytest.mark.parametrize("server", [False, True], ids=["client", "dedicated"])
def test_tunnel_bind_conflict(tmp_path, server):
    """Use the production startup path with a real, occupied loopback UDP endpoint."""
    from harness import function
    import sys
    cc = compiler()
    if not cc:
        pytest.skip("C compiler required")
    source = (ROOT / "port/linux/src/p2p.c").read_text(encoding="utf8")
    assert "open_tunnel_socket(" in function(source, "p2p_initialize")
    test = tmp_path / "bind.c"
    binary = tmp_path / ("bind.exe" if sys.platform == "win32" else "bind")
    test.write_text(r"""
#include <assert.h>
#include <stdio.h>
#include <string.h>
#ifdef _WIN32
#include <winsock2.h>
typedef SOCKET handle;
#define close_handle closesocket
#define posix_socket_last_error WSAGetLastError
#else
#include <unistd.h>
#include <arpa/inet.h>
#include <errno.h>
typedef int handle;
#define close_handle close
#define posix_socket_last_error() errno
#endif
static struct {int port_fixed; unsigned short tunnel_port;} p2p;
static int calls, closed, fail_setup;
static handle sockets[10];
#define platform_log printf
#define network_short htons
static int posix_socket(int family,int type,int protocol) {
    int i=++calls;
    assert(i<10);
    sockets[i]=socket(family,type,protocol);
    assert(sockets[i]!=(handle)-1);
    return i;
}
static int posix_socket_bind(int i, struct sockaddr_in *address,int size) {
    address->sin_addr.s_addr=htonl(INADDR_LOOPBACK);
    return bind(sockets[i],(struct sockaddr *)address,size);
}
static int posix_socket_getsockname(int i, struct sockaddr_in *address,int *size) {
#ifdef _WIN32
    return getsockname(sockets[i],(struct sockaddr *)address,size);
#else
    socklen_t len=*size;
    return getsockname(sockets[i],(struct sockaddr *)address,&len);
#endif
}
static void posix_socket_close(int i) { assert(!close_handle(sockets[i])); ++closed; }
static int posix_socket_set_nonblocking(int i,int on) {return fail_setup?-1:0;}
static void posix_socket_set_nodelay(int i) {}
""" + "\n".join(function(source, name) for name in (
        "make_address", "open_socket_checked", "open_socket", "open_tunnel_socket")) + r"""
int main(void) {
#ifdef _WIN32
    WSADATA wsa;
    assert(!WSAStartup(MAKEWORD(2,2),&wsa));
#endif
    int first=open_tunnel_socket(0);
    unsigned short port=ntohs(p2p.tunnel_port);
    assert(first>0 && port && !p2p.port_fixed && calls==1);
    int second=open_tunnel_socket(port);
#ifdef HALO_SERVER
    assert(second<0 && calls==2 && closed==1);
#else
    assert(second>0 && !p2p.port_fixed && calls==3 && closed==1);
    assert(p2p.tunnel_port && ntohs(p2p.tunnel_port)!=port);
    posix_socket_close(second);
#endif
    posix_socket_close(first);
    int third=open_tunnel_socket(port);
    assert(third>0 && p2p.port_fixed && ntohs(p2p.tunnel_port)==port);
    posix_socket_close(third);
    fail_setup=1;
    int before=calls;
    assert(open_tunnel_socket(port)<0 && calls==before+1 && !p2p.port_fixed);
    assert(calls==closed);
#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}
""", encoding="utf8")
    flags = ["-DHALO_SERVER"] if server else []
    libs = ["-lws2_32"] if sys.platform == "win32" else []
    subprocess.run([cc, "-std=c11", *flags, str(test), "-o", str(binary), *libs], check=True, timeout=30)
    subprocess.run([str(binary)], check=True, timeout=10)


def test_reused_peer_invite_visibility(tmp_path):
    """Drive both fast paths with an existing connection and changed visibility."""
    from harness import function
    from test_hud_button_style import run_c

    p2p = (ROOT / "port/linux/src/p2p.c").read_text(encoding="latin-1")
    run_c(tmp_path, r"""
#include <string.h>
#include <assert.h>
#define P2P_KEY_HASH_SIZE 4
#define P2P_IDENTIFIER_SIZE 2
#define P2P_TOKEN_SIZE 3
#define P2P_INVITE_CHECK_SIZE 1
#define P2P_MAXIMUM_PLAYER_JOINS 1
#define platform_log(...) ((void)0)
#define p2p_signal_stop_joining() ((void)0)
#define p2p_signal_stop_joining_player(x) ((void)0)
static int listed_host_known, listed_host_dedicated, listed_host_master_count;
static int online = 1, progress;
static unsigned char identifier[2];
static struct peer { int connected, probe; } server = {1,0};
static struct peer *find_peer(unsigned char const *host) { return &server; }
static int probe_index(unsigned char const *host) { return -1; }
static void probe_end(int i) {}
#define drop_peer(p,reason) assert(0)
static struct {
    int joining, join_requested, join_public, join_host_answered, join_punch_failed, locked_waiting;
    unsigned char join_host[2], join_host_hash[4], join_token[3], locked_hash[4], locked_door[3], locked_check[1];
    struct { int used, asked; } reaching[1];
} p2p;
static int p2p_native_online(void) { return online; }
static void join_progress_begin(int reached) { progress++; }
static int p2p_parse_invite(const char *text, unsigned char *h, unsigned char *t, unsigned char *c) {
    memset(h,text[0],4); memset(t,text[1],3); *c = 1;
    return text[2] == 'L' ? 2 : 1;
}
static void p2p_identifier_from_hash(unsigned char *h, unsigned char *id) { memcpy(id,h,2); }
""" + function(p2p, "probe_taken_up") + "\n" + function(p2p, "join_invite") + r"""
int main(void) {
    assert(join_invite("AB",1) && p2p.join_public && !p2p.join_requested);
    assert(!memcmp(p2p.join_host,"AA",2) && !memcmp(p2p.join_host_hash,"AAAA",4));
    assert(!memcmp(p2p.join_token,"BBB",3) && !progress);
    server.probe = 1;
    assert(join_invite("CD",0) && !p2p.join_public && !server.probe && progress == 1);
    assert(!memcmp(p2p.join_token,"DDD",3) && !p2p.join_requested);
    assert(join_invite("EFL",1) && p2p.locked_waiting && !p2p.join_public);
    assert(!memcmp(p2p.join_host,"CC",2) && !memcmp(p2p.locked_hash,"EEEE",4));
    online = 0;
    assert(!join_invite("GH",1) && !p2p.join_public && progress == 1);
    return 0;
}
""")


def test_failed_join_notice_defers_without_losing_count(tmp_path):
    from harness import function
    from test_hud_button_style import run_c

    native = (ROOT / "port/linux/src/p2p.c").read_text(encoding="latin-1")
    guide = (ROOT / "port/linux/game/guide.c").read_text(encoding="latin-1")
    reasons = (ROOT / "port/linux/include/halo_join_reasons.h").resolve().as_posix()
    run_c(tmp_path, r"""
#include <assert.h>
#include <string.h>
#include <stdio.h>
#include "REASONS"
#define SOCIAL_TOAST_TEXT_SIZE 96
#define platform_log(...) ((void)0)
#define social_copy_text(d,n,s) snprintf(d,n,"%s",s)
#define _toast_none 0
static int busy, locked, p2p_lock, notices;
static struct { int failed_joins; } p2p;
static struct { int toasts; } guide;
static char title_seen[96];
static int pthread_mutex_trylock(int *lock) {
    assert(lock == &p2p_lock && !locked);
    if (busy) return 1;
    locked = 1;
    return 0;
}
static void pthread_mutex_unlock(int *lock) { assert(locked); locked = 0; }
static void social_toast_push(int *q, int kind, char *key, char *title, char *hint, char *name) {
    assert(!locked && !strcmp(hint, JOIN_HINT_NO_CONNECTION) && !name[0]);
    strcpy(title_seen, title);
    notices++;
}
""".replace("REASONS", reasons) + function(native, "p2p_take_failed_joins") + "\n" +
          function(guide, "failed_joins_note") + r"""
int main(void) {
    busy = 1;
    p2p.failed_joins = 3;
    failed_joins_note();
    assert(notices == 0 && p2p.failed_joins == 3);
    busy = 0;
    failed_joins_note();
    assert(notices == 1 && !p2p.failed_joins && title_seen[0] == '3');
    failed_joins_note();
    assert(notices == 1 && !locked);
    p2p.failed_joins = 1;
    failed_joins_note();
    assert(notices == 2 && !strcmp(title_seen, JOIN_HOST_FAILED_ONE));
    return 0;
}
""")
