"""OpenCE c699627089 (chestahh), adapted to Forerunner's desktop GL keys."""
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import build, enum_with, function, read, run, structure


@pytest.mark.parametrize("gles", [False, True])
def test_particle_depth_lookup(gles):
    header = read("port/linux/src/xgpu.h")
    shader = read("port/linux/src/nv2a_psh.c")
    draw = read("port/linux/src/d3d8_gl.c")
    states = read("port/include/xdk/xdk_pdb.h")
    prepare = function(draw, "prepare_draw")
    start = prepare.index("if (key.texture_modes == 0x00054421")
    select = prepare[start:prepare.index("#endif", start)]
    assert prepare.rindex("apply_raster_state(has_depth)") < start < prepare.index("fragment_shader_get(&key)")
    parts = [
        "#define HALO_GLES 1" if gles else "",
        enum_with(states, "D3DRS_PSALPHAINPUTS0"), enum_with(states, "D3DTSS_MIPMAPLODBIAS"),
        enum_with(header, "_xgpu_sampler_none"), enum_with(shader, "_mode_none"),
        structure(header, "xgpu_text"), structure(read("port/linux/src/nv2a_pixel_key.h"), "nv2a_pixel_shader_key"),
        function(read("port/linux/src/xgpu_text.c"), "xgpu_text_append"),
        function(draw, "additive_zsprite_draw"),
        shader[shader.index("static unsigned long stage_mode("):shader.index("/* ---------- the whole shader")],
    ]
    executable = build("additive_zsprite", (("under_test.inc", "\n".join(parts)), ("select.inc", select)))
    status, output = run(executable, "translate")
    assert status == 0, output
