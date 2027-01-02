"""Offline Workshop bridge regressions. No Steam client, downloads or real deletions."""
import shutil
import subprocess
from pathlib import Path

import pytest

SRC = Path(__file__).resolve().parents[1] / "port/linux/src"

STUBS = r"""
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "steam_client_bridge.h"
#include "steam_content/steam_content.h"
#define HALO_RELEASE
/* Track the exclusion interval even on systems without a native pthread library. */
#define pthread_mutex_t int
#define PTHREAD_MUTEX_INITIALIZER 0
#define pthread_mutex_lock(m) assert(++*(m) == 1)
#define pthread_mutex_unlock(m) assert(--*(m) == 0)
#define pthread_mutex_trylock(m) (*(m) ? 1 : (++*(m), 0))
static int depot_parts;
static int state, cancels, parts, installs, reject;
static const char *blocked = "";
const char *platform_data_root(void) { return "A"; }
void platform_log(const char *format, ...) {}
int config_boolean(const char *key) { return 0; }
long config_integer(const char *key) { return 0; }
const char *config_string(const char *key) { return ""; }
void steam_content_init(const struct steam_content_host *host) {}
int steam_content_linked(char *persona, int size) { return 1; }
const char *steam_content_error_text(int error) { return "Failed"; }
"""

DRIVE = r"""
const struct steam_bridge_title *steam_bridge_title(int title)
{
    static const struct steam_bridge_title known = {
        .name = "Offline", .depots = {{ 42, { "halo3/" }, 1 }}, .depot_count = 1
    };
    return title == 1 ? &known : NULL;
}
int steam_content_get_depot(unsigned depot, const char *const *paths, int count, const char *library,
                            const char *install)
{
    assert(pipe_lock && depot == 42 && count == 1 && !strcmp(paths[0], "halo3/"));
    assert(!strcmp(library, "A") && !strcmp(install, STEAM_BRIDGE_MCC_INSTALL));
    if (reject) return 0;
    state = STEAM_CONTENT_ITEM_QUEUED;
    return 1;
}
int steam_content_get_item(unsigned long long id, const char *library)
{
    assert(pipe_lock && id == 123 && !strcmp(library, "A"));
    if (reject) return 0;
    state = STEAM_CONTENT_ITEM_QUEUED;
    return 1;
}
int steam_content_progress(unsigned long long id, struct steam_content_progress *progress)
{
    assert(pipe_lock && (id == 123 || id == STEAM_CONTENT_DEPOT_ID(42)));
    memset(progress, 0, sizeof(*progress));
    progress->state = state;
    return 1;
}
void steam_content_cancel(unsigned long long id)
{
    assert(pipe_lock && (id == 123 || id == STEAM_CONTENT_DEPOT_ID(42)));
    cancels++;
    if (state == STEAM_CONTENT_ITEM_QUEUED) state = STEAM_CONTENT_ITEM_NONE;
}
int steam_bridge_platform_is_folder(const char *path) { return strcmp(path, blocked) != 0; }
int steam_bridge_platform_remove_folder(const char *path)
{
    assert(pipe_lock && state != STEAM_CONTENT_ITEM_QUEUED && state != STEAM_CONTENT_ITEM_DOWNLOADING);
    if (!strcmp(path, "A/steamapps/workshop/downloads/976730/123")) parts++;
    else if (!strcmp(path, "A/steamapps/workshop/content/976730/123")) installs++;
    else if (!strcmp(path, "A/steamapps/downloading/976730/42")) depot_parts++;
    else abort();
    return 1;
}
int main(void)
{
    steam_bridge_pipe_set_folder("A");
    state = STEAM_CONTENT_ITEM_DOWNLOADING;
    steam_link_stop("123");
    steam_link_discard_follow();
    assert(cancels == 1 && !parts);
    steam_link_discard("123");
    steam_link_discard_follow();
    assert(!parts && !steam_link_remove("123", "A") && !pipe_remove(123));
    state = STEAM_CONTENT_ITEM_NONE;
    steam_bridge_pipe_set_folder("A");
    steam_link_discard_follow();
    steam_link_discard_follow();
    assert(parts == 1 && !installs);

    /* Both the bridge worker and the dedicated client can restart the item. */
    for (int start = 0; start < 3; start++) {
        steam_link_discard("123");
        assert(start == 0 ? pipe_subscribe(123) : start == 1 ? pipe_update(123) : steam_link_get("123"));
        assert(!steam_link_remove("123", "A"));
        state = STEAM_CONTENT_ITEM_FAILED;
        steam_link_discard_follow();
    }
    steam_link_discard("123");
    state = STEAM_CONTENT_ITEM_QUEUED;
    steam_link_discard_follow();
    state = STEAM_CONTENT_ITEM_NONE;
    steam_link_discard_follow();
    assert(parts == 1 && !installs);

    steam_link_discard("123");
    steam_bridge_pipe_set_folder("B");
    assert(!steam_link_remove("123", "A"));
    steam_link_discard_follow();
    steam_bridge_pipe_set_folder("A");
    steam_link_discard_follow();
    assert(parts == 1 && !installs);

    /* A rejected restart cannot silently rescind DELETE. */
    reject = 1;
    steam_link_discard("123");
    assert(!steam_link_get("123"));
    steam_link_discard_follow();
    assert(parts == 2 && !installs);

    blocked = "A/steamapps/workshop";
    steam_link_discard("123");
    steam_link_discard_follow();
    assert(!steam_link_remove("123", "A"));
    assert(!steam_link_remove("+123", "A") && !steam_link_remove("18446744073709551616", "A"));
    assert(parts == 2 && !installs);
    blocked = "";
    assert(steam_link_remove("123", "A"));
    assert(parts == 3 && installs == 1 && !pipe_lock);

    reject = 0;
    assert(!steam_link_get_title(0) && steam_link_get_title(1));
    state = STEAM_CONTENT_ITEM_DOWNLOADING;
    assert(!steam_link_title_part_kept(1));
    steam_link_title_stop(1);
    steam_link_title_discard(1);
    steam_link_discard_follow();
    assert(!depot_parts);
    state = STEAM_CONTENT_ITEM_NONE;
    assert(steam_link_title_part_kept(1));
    assert(steam_link_get_title(1));
    state = STEAM_CONTENT_ITEM_NONE;
    steam_link_discard_follow();
    assert(!depot_parts);
    steam_link_discard("9223372036854775850");
    steam_link_discard_follow();
    assert(!depot_parts);
    steam_link_title_discard(1);
    reject = 1;
    assert(!steam_link_get_title(1));
    steam_link_discard_follow();
    assert(depot_parts == 1 && parts == 3 && installs == 1 && !pipe_lock);
    return 0;
}
"""


def test_workshop_stop_discard_resume_remove(tmp_path):
    cc = shutil.which("clang") or shutil.which("cc") or shutil.which("gcc")
    if not cc:
        pytest.skip("no C compiler")
    pipe = (SRC / "steam_bridge_pipe.c").read_text()
    start = pipe.index("static pthread_mutex_t pipe_lock")
    end = pipe.index("int steam_link_qr_text(", start)
    source = tmp_path / "pipe.c"
    source.write_text(STUBS + pipe[start:end] + DRIVE)
    binary = tmp_path / "pipe"
    subprocess.run([cc, "-std=gnu11", "-Wall", "-Werror", "-I", str(SRC), str(source), "-o", str(binary)],
                   check=True, timeout=30)
    subprocess.run([str(binary)], cwd=tmp_path, check=True, timeout=10)
