"""MCC conversion progress cannot hold every round's start: each machine's allowance."""
from pathlib import Path
import subprocess

import pytest
from mcc_test_support import compile_tool

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "port/linux/game/mcc_load_network.c"
DRIVER = ROOT / "tools/tests/mcc_load_network.c"
CASES = ["pulse_only", "converting", "limit"]


@pytest.fixture(scope="module")
def load_tool(tmp_path_factory):
    return compile_tool(tmp_path_factory.mktemp("mcc-load"), [DRIVER, SOURCE])


@pytest.mark.parametrize("case", CASES)
def test_load_allowance(load_tool, case):
    result = subprocess.run([str(load_tool), case], capture_output=True, text=True, timeout=30)
    assert result.returncode == 0, result.stderr


@pytest.mark.parametrize("before,after,case", [
    ("allowance->left = elapsed >= allowance->left ? 0 : allowance->left - elapsed;", "(void)0;", "pulse_only"),
    ("        elapsed /= MCC_LOAD_NETWORK_EARN;\n", "", "pulse_only"),
    ("MCC_LOAD_NETWORK_LIMIT : allowance->left + elapsed;", "allowance->left + elapsed : allowance->left + elapsed;", "limit"),
])
def test_negative_controls(tmp_path, before, after, case):
    """Each case must detect its intended fault in the real code."""
    source = SOURCE.read_text()
    assert source.count(before) == 1
    changed = tmp_path / "mcc_load_network.c"
    changed.write_text(source.replace(before, after))
    tool = compile_tool(tmp_path, [DRIVER, changed])
    result = subprocess.run([str(tool), case], capture_output=True, text=True, timeout=30)
    assert result.returncode != 0


def test_network_view_requires_ready_camera_and_replication(tmp_path):
    from harness import function
    from test_hud_button_style import run_c
    source = (ROOT / "source/main/main.c").read_text()
    run_c(tmp_path, r"""
#include <assert.h>
#ifndef _WIN32
#define _WIN32 1
#endif
#define HALO_PORT_FRAMES_BETWEEN_TICKS 1
#define HALO_OPENXR 1
typedef int boolean;
enum { NONE=-1, FALSE=0, TRUE, _game_connection_network_client,
       _game_connection_network_server, _director_perspective_first_person };
struct observer_result { struct { short cluster_index; } location;
    float field_of_view; int position, forward, up; };
static struct observer_result camera = {{0}, 1.f, 1, 1, 1};
static int tick=1, held, synced=1, vr, coop, unit=0;
#define game_engine_running() 1
#define game_time_get() tick
#define main_server_mode() 0
#define halo_interpolation_enabled() 1
#define game_is_cooperative() coop
#define local_player_count() 1
#define cinematic_in_progress() 0
#define game_engine_force_single_screen() 0
#define vr_openxr_running() vr
#define game_time_held() held
boolean network_objects_client_synchronized(void) { return synced; }
#define local_player_get_next(i) 0
#define player_control_get_unit_index(i) unit
#define director_get_perspective(i) _director_perspective_first_person
#define observer_get_camera(i) (&camera)
#define valid_real_point3d(p) (*(p))
#define valid_real_vector3d_axes2(f,u) (*(f) && *(u))
""" + function(source, "main_waiting_for_player_view") + r"""
int main(void) {
    const long client = _game_connection_network_client;
    assert(!main_waiting_for_player_view(client));
    assert(main_waiting_for_player_view(NONE));
    held=1; assert(main_waiting_for_player_view(client)); held=0;
    synced=0; assert(main_waiting_for_player_view(client));
    assert(!main_waiting_for_player_view(_game_connection_network_server)); synced=1;
    unit=NONE; assert(main_waiting_for_player_view(client)); unit=0;
    camera.location.cluster_index=-1; assert(main_waiting_for_player_view(client));
    camera.location.cluster_index=0; camera.field_of_view=0;
    assert(main_waiting_for_player_view(client)); camera.field_of_view=1;
    vr=1; assert(main_waiting_for_player_view(client)); vr=0;
    coop=1; assert(main_waiting_for_player_view(client)); coop=0;
    tick=0; assert(main_waiting_for_player_view(client));
    tick=3; assert(!main_waiting_for_player_view(NONE));
    return 0;
}
""")
