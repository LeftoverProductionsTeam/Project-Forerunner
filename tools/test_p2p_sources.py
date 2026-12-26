"""Exercise peer source validation and receive budgets without a live network.

Use the socket cases from ChupathingyCE 56ec4b97d2 and bfe1ccc8a4 with the
production receive functions, including the Forerunner WebRTC branch.
"""
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
from harness import function, macro, read  # noqa: E402
from test_listen_address import compiler  # noqa: E402


def test_peer_sources(tmp_path):
    cc = compiler()
    if not cc:
        pytest.skip("no C compiler")
    p2p = read("port/linux/src/p2p.c")
    xnet = read("port/linux/src/xnet.c")
    source = tmp_path / "peer_sources.c"
    source.write_text(r"""
#include <assert.h>
#include <string.h>

#define WSAAPI
typedef int SOCKET;
enum { P2P_MAXIMUM_PEERS = 1, MAXIMUM_RETIRED_SESSIONS = 1, AF_INET = 2,
       WSAEWOULDBLOCK = 10035, WSAEMSGSIZE = 10040, WSAECONNRESET = 10054,
       SOCKET_ERROR = -1, INVALID_SOCKET = -1 };
struct sockaddr_in { int sa_family; struct { unsigned long s_addr; } sin_addr; };
#define sockaddr sockaddr_in
struct peer { int used, probe; unsigned long virtual_address; };
static struct { int running, tunnel_socket; struct peer peers[1], retired[1]; } p2p;
static int locks, last_error, reads, invalid, closed, mapped, web, received;
static unsigned long direct, local;
#define pthread_mutex_lock(lock) (++locks)
#define pthread_mutex_unlock(lock) (--locks)
#define elapsed(t,d) (!(t))
#define p2p_now() 1
#define platform_log(...) ((void)0)
#define WSASetLastError(e) (last_error = (e))
#define posix_socket_last_error() last_error
#define posix_socket_set_nodelay(s) ((void)0)
#define posix_socket_close(s) (closed = (s))
#define delayed_enabled() 0
#define delayed_receive(...) (-1)
#define peer_incoming_address(...) (++mapped)
#define p2p_webrtc_received(...) (++web == 1)
#define tunnel_received(...) (++received)

static int next_source(struct sockaddr_in *from)
{
    from->sa_family = AF_INET;
    from->sin_addr.s_addr = (++reads <= invalid) ? direct : local;
    return 1;
}
#define posix_socket_accept(s,a,n) ((void)(s), next_source(a))
static int posix_socket_recvfrom(int socket, void *buffer, int length, int flags,
                                 struct sockaddr_in *from, int *address_length)
{
    (void)buffer; (void)length; (void)flags; (void)address_length;
    if (socket == p2p.tunnel_socket)
    {
        static const int errors[] = { WSAEMSGSIZE, WSAECONNRESET, 0, 0, WSAEWOULDBLOCK };
        assert(reads < 5);
        last_error = errors[reads++];
        return last_error ? -1 : 1;
    }
    return next_source(from);
}
""" + "\n".join(function(p2p, name) for name in (
        "network_long", "find_peer_by_address", "is_virtual_address", "address_retired",
        "p2p_spoofed_source", "receive_error_passes", "tunnel_readable")) + "\n" +
        macro(xnet, "MAXIMUM_DROPPED_PER_RECEIVE") +
        "\n".join(function(xnet, name) for name in (
            "winsock_result", "spoofed_peer_source", "copy_source",
            "halo_ws_accept", "halo_ws_recvfrom")) + r"""

int main(void)
{
    struct sockaddr_in from;
    int length = sizeof(from);
    char buffer[4];
    p2p.running = 1;
    direct = p2p.peers[0].virtual_address = network_long(0x64400001);
    local = network_long(0x7f000001);
    p2p.peers[0].used = 1;
    assert(!p2p_spoofed_source(local) && !p2p_spoofed_source(network_long(0xc0a80101)));
    assert(!p2p_spoofed_source(network_long(0x64400002)));

    invalid = 2;
    assert(halo_ws_recvfrom(1, buffer, 4, 0, &from, &length) == 1);
    assert(reads == 3 && mapped == 1 && from.sin_addr.s_addr == local);
    p2p.peers[0].used = 0;
    p2p.retired[0].virtual_address = direct;
    reads = 0;
    invalid = MAXIMUM_DROPPED_PER_RECEIVE + 1;
    assert(halo_ws_recvfrom(1, buffer, 4, 0, NULL, NULL) == SOCKET_ERROR);
    assert(last_error == WSAEWOULDBLOCK && reads == MAXIMUM_DROPPED_PER_RECEIVE);
    assert(halo_ws_accept(1, NULL, NULL) == INVALID_SOCKET && closed == 1);
    assert(halo_ws_accept(1, &from, &length) == 1 && mapped == 2);
    p2p.running = 0;
    assert(!p2p_spoofed_source(direct) && locks == 0);

    reads = 0;
    tunnel_readable();
    assert(reads == 5 && web == 2 && received == 1);
    return 0;
}
""")
    binary = tmp_path / "peer_sources"
    subprocess.run([cc, "-std=c99", "-Wall", "-Wextra", "-Werror", str(source), "-o", str(binary)],
                   check=True, timeout=30)
    subprocess.run([str(binary)], check=True, timeout=10)
