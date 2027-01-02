"""Runs the C tests of which addresses the game's HTTP requests may send a
secret to, and which redirects a download follows
(port/linux/src/http_url_rules.h), with the build machine's C compiler. The unit is header only, so it compiles anywhere."""
import re
import shutil
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parent.parent
SOURCE = ROOT / "port" / "linux" / "src"


def compiler():
    for name in ("clang", "cc", "gcc"):
        path = shutil.which(name)
        if path:
            return path
    return None


def test_http_url_rules(tmp_path):
    cc = compiler()
    if not cc:
        pytest.skip("no C compiler")
    binary = tmp_path / "http_url_rules_test"
    build = subprocess.run(
        [cc, "-std=c99", "-Wall", "-Wextra", "-Werror", "-O1",
         str(ROOT / "port" / "linux" / "tests" / "http_url_rules_test.c"), "-o", str(binary)],
        capture_output=True, text=True,
    )
    assert build.returncode == 0, build.stdout + build.stderr
    result = subprocess.run([str(binary)], capture_output=True, text=True)
    assert result.returncode == 0, result.stdout + result.stderr


@pytest.mark.parametrize("path,function", [("event_upload.c", "safe_for_token"), ("browser.c", "safe_for_key")])
def test_secrets_use_the_exact_check(path, function):
    """The events token and the claim key both go through the exact check."""
    text = (SOURCE / path).read_text()
    body = re.search(r"^static int " + function + r"\(const char \*url\)\n\{.*?^\}", text, re.M | re.S).group(0)
    assert "return http_url_safe_for_secret(url);" in body
    assert "strncmp" not in body


def test_download_checks_each_redirect():
    """posix_browser.c's download loop checks a redirect before following
    it, and still stops after MAXIMUM_REDIRECTS."""
    text = (SOURCE / "posix_browser.c").read_text()
    body = re.search(r"^int posix_browser_download_open\(.*?^\}", text, re.M | re.S).group(0)
    assert "redirect <= MAXIMUM_REDIRECTS" in body
    check = body.index("http_url_redirect_allowed(current, location)")
    assert check < body.index('snprintf(current, sizeof(current), "%s", location);')
    assert check < body.index("if (location[0] == '/')")


def test_updater_is_https_only():
    """The updater's downloads (posix_update.c) take only https:// addresses,
    redirects included, so they never leave https:// either."""
    text = (SOURCE / "posix_update.c").read_text()
    parse = re.search(r"^static int parse_url\(.*?^\}", text, re.M | re.S).group(0)
    assert 'strncasecmp(url, "https://", 8) != 0' in parse
    get = re.search(r"^static int https_get\(.*?^\}", text, re.M | re.S).group(0)
    assert get.index("parse_url(url,") < get.index("connection_open(")


def test_document_stream_bounds(tmp_path):
    from harness import function
    from test_hud_button_style import run_c

    source = (SOURCE / "map_repo_game.c").read_text()
    run_c(tmp_path, r"""
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
enum { CHUNK_SIZE = 4, DOCUMENT_DEADLINE_MILLISECONDS = 1000 };
struct playlist_sha256 { int unused; };
struct map_repo_game_hooks { int (*stop)(void *); void (*progress)(unsigned, unsigned); };
typedef int (*stream_write)(void *, const char *, int);
#define playlist_sha256_begin(h) ((void)0)
#define playlist_sha256_add(h,d,n) ((void)0)
#define playlist_sha256_end(h,d) ((void)0)
#define build_identity_user_agent() "test"
static int length_hint, remaining, closed, deadline_set;
static int posix_browser_download_open(const char *url, const char *agent, int *status, int *length, char *why, int n) {
    *status = 200; *length = length_hint; return 1;
}
static void posix_browser_download_deadline(int id, int ms) { deadline_set = ms; }
static void posix_browser_download_close(int id) { ++closed; }
static int posix_browser_download_read(int id, char *data, int capacity) {
    int n = remaining > capacity ? capacity : remaining;
    if (n <= 0) return n;
    memset(data, remaining == 4 ? 'A' : 'B', n);
    remaining = remaining == 10 ? -1 : remaining - n;
    return n;
}
""" + ''.join(function(source, name) for name in ('stream_get', 'write_document', 'game_get_document')) + r"""
int main(void) {
    int bodies[] = {8, 9, 10, 0, 4, 7}, i;
    for (i = 0; i < 6; ++i) {
        char data[10], why[128] = "";
        int status, ok;
        long size;
        memset(data, '!', sizeof(data));
        remaining = bodies[i]; length_hint = i == 4 ? 9 : -1;
        deadline_set = 0;
        ok = game_get_document(NULL, "test", "index", data, 8, &size, &status, why, sizeof(why));
        assert(closed == i + 1 && deadline_set == 1000 && data[9] == '!');
        if (i == 0 || i == 3 || i == 5) {
            assert(ok && size == bodies[i] && !data[size]);
            if (!i) assert(!strcmp(data, "BBBBAAAA"));
        } else assert(!ok && size == -1 && !data[0] && *why);
    }
    return 0;
}
""")


def test_documents_get_a_short_body_deadline_and_no_second_open():
    """The map repository's index and mirror list hold the shared TLS lock
    ten minutes at most (a slow link still gets a full index through), a
    host that goes silent is given up on after each read's ten seconds,
    and a thread that has a download open can't open another (it would
    wait on itself). The site's map pictures get thirty seconds."""
    game = (SOURCE / "map_repo_game.c").read_text()
    assert "DOCUMENT_DEADLINE_MILLISECONDS = 10 * 60 * 1000" in game
    assert "posix_browser_download_deadline(download, deadline)" in game
    text = (SOURCE / "posix_browser.c").read_text()
    assert "#define TIMEOUT_MILLISECONDS 10000" in text
    assert "mbedtls_ssl_conf_read_timeout(&connection->config, TIMEOUT_MILLISECONDS)" in text
    assert "receive_until_deadline(connection, buffer, size, TIMEOUT_MILLISECONDS)" in text
    body = re.search(r"^int posix_browser_download_open\(.*?^\}", text, re.M | re.S).group(0)
    assert body.index("owner_get() == thread_token()") < body.index("posix_browser_lock();")
    close = re.search(r"^void posix_browser_download_close\(.*?^\}", text, re.M | re.S).group(0)
    assert close.index("owner_put(0);") < close.index("download_unlock();")
    art = (SOURCE / "map_art.c").read_text()
    assert "DEADLINE_MILLISECONDS = 30 * 1000" in art
    assert "posix_browser_download_deadline(handle, DEADLINE_MILLISECONDS)" in art
    # (the owner only through relaxed atomics, never read or written bare)
    assert not re.search(r"download\.owner\b(?!_)", text.replace("&download.owner", ""))
