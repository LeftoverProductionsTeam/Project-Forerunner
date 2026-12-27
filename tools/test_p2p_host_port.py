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
