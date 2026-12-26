"""Restore the guest camera when a skip or revert changes the checkpoint epoch.

Adapted from Milenko, ChupathingyCE b19dac9529 (GPL-3.0-or-later).
"""
from harness import function, read
from test_hud_button_style import run_c


def test_checkpoint_epoch_releases_guest_camera_once(tmp_path):
    source = read("port/linux/game/network_coop.c")
    actual = "\n".join(function(source, name) for name in (
        "client_host_camera_set", "client_cinematic_end", "network_coop_checkpoint_reset"))
    run_c(tmp_path, r"""
#include <assert.h>
#include <string.h>
typedef int boolean;
#define TRUE 1
#define FALSE 0
#define NONE -1
#define csmemset memset
enum { _game_connection_network_client = 2 };
static int connection = _game_connection_network_client;
static int game_connection(void) { return connection; }
static boolean coop_client(void) { return connection == _game_connection_network_client; }
static int scripted, director_calls, cinematic;
static void director_script_camera(boolean enabled) { scripted = enabled; director_calls++; }
static void cinematic_stop(void) { cinematic = FALSE; }
static void client_stop_script_sounds(void) {}
static void checkpoint_scripted_loops(boolean host) { assert(!host); }
static void client_clear_nav_points(void) {}
static int spectator_resets;
static void coop_spectate_reset(void) { spectator_resets++; }
static void skip_vote_clear(void) {}
static struct { boolean cinematic_started, host_camera, cutscene_subject_set; } coop_presentation;
static struct { int any; } coop_events, client_devices, host_resend;
static char client_names_differing[4];
static short host_player_structure_bsps[4];
static struct { boolean offered; short voters; } skip_vote;
""" + actual + r"""
int main(void)
{
    /* The host skips an active cinematic. The next presentation requests
       the guest's own view and must not have to repair the director. */
    coop_presentation.cinematic_started = cinematic = TRUE;
    client_host_camera_set(TRUE);
    network_coop_checkpoint_reset();
    assert(!scripted && !cinematic && director_calls == 2 && spectator_resets == 1);
    client_host_camera_set(FALSE);
    assert(!scripted && director_calls == 2);

    /* A second epoch during a scripted shot without a cinematic. */
    client_host_camera_set(TRUE);
    network_coop_checkpoint_reset();
    assert(!scripted && director_calls == 4);
    network_coop_checkpoint_reset();
    assert(!scripted && director_calls == 4);

    connection = 0;
    client_host_camera_set(TRUE);
    network_coop_checkpoint_reset();
    assert(scripted && coop_presentation.host_camera && director_calls == 5 && spectator_resets == 3);
    return 0;
}
""")
