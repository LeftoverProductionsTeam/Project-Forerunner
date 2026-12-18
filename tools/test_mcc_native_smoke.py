"""The startup checker must not repeat the old false-positive B40 result."""
import pytest
from mcc_native_smoke import check_result

LOADED = "mcc: loaded mcc_maps\\b40 (5172 tags, 20224832 bytes of runtime tags)"
MARKER = "mcc_smoke_test"


@pytest.mark.parametrize("fatal", ["VK_ERROR_OUT_OF_DEVICE_MEMORY", "DXGI_ERROR_DEVICE_REMOVED",
                                  "type is inconsistent with usage (you need to recompile scripts.)",
                                  "the scenario's scripts won't run", "EXCEPTION halt",
                                  "EXCEPTION assert in units.c,#1512: control_data->weapon_index",
                                  "backpack_1_argl: this is not a valid object name.",
                                  "timer_minutes: i expected a value of type long"])
def test_loader_success_cannot_hide_fatal_script_error(fatal):
    assert not check_result(LOADED + "\n" + fatal, MARKER, MARKER, "b40", 0)["passed"]


@pytest.mark.parametrize("console", ["", '(begin (sleep 150) (print "mcc_smoke_test"))',
                                    "previous_mcc_smoke_test"])
def test_requires_actual_delayed_output(console):
    assert not check_result(LOADED, console, MARKER, "b40", 0)["passed"]


def test_gl_requires_real_device_and_no_other_backend():
    gl = LOADED + "\nOpenGL 4.6.0 NVIDIA on NVIDIA GeForce"
    assert check_result(gl, MARKER, MARKER, "b40", 0, "gl")["passed"]
    assert not check_result(gl + "\nbgfx: Vulkan on NVIDIA", MARKER, MARKER, "b40", 0, "gl")["passed"]
    assert not check_result(LOADED, gl + "\n" + MARKER, MARKER, "b40", 0, "gl")["passed"]


def test_completed_simulation_and_normal_exit():
    assert check_result(LOADED, "\r\nmcc_smoke_test\r\n", MARKER, "b40", 0)["passed"]
    assert not check_result(LOADED, MARKER, MARKER, "b40", 1)["passed"]
    assert not check_result(LOADED, MARKER, MARKER, "a10", 0)["passed"]


def test_explicit_renderer_requires_a_device_not_a_fallback_or_echo():
    active = "bgfx: Direct3D 11 on NVIDIA (vendor 10de, device 2782)"
    assert check_result(LOADED + "\n" + active, MARKER, MARKER, "b40", 0, "d3d11")["passed"]
    assert not check_result(LOADED + "\n" + active, MARKER, MARKER, "b40", 0, "vulkan")["passed"]
    assert not check_result(LOADED + "\nbgfx: Direct3D 11 does not start", active + "\n" + MARKER,
                            MARKER, "b40", 0, "d3d11")["passed"]
