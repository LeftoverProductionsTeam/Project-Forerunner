"""Exercise the OpenGL ACES shader's per-channel HDR response without a display."""
import ast
from pathlib import Path
import re

from test_hud_button_style import run_c


def test_aces_keeps_sdr_below_white_and_rolls_highlights_into_headroom(tmp_path):
    source = (Path(__file__).resolve().parents[1] / "port/linux/src/xgpu_post.c").read_text()
    literals = source.split("static const char tone_map_source[] =", 1)[1].split(
        "const char *xgpu_post_tone_map_glsl", 1)[0]
    shader = "".join(ast.literal_eval(line.strip().removesuffix(";"))
                     for line in literals.splitlines() if line.strip())
    headroom = re.search(r"const float ACES_HEADROOM = [^;]+;", shader).group()
    branch = shader.split("else if (tone.x < 1.5)", 1)[1].split("else if (tone.x < 2.5)", 1)[0]
    # ACES acts independently on each channel. Run its actual GLSL arithmetic
    # with scalar constructors and C equivalents of the two GLSL builtins.
    scalar = branch.replace("vec3(", "(").replace("vec3 ", "float ")
    run_c(tmp_path, r"""
#include <assert.h>
#include <math.h>
static float max_value(float a, float b) { return a > b ? a : b; }
#define max max_value
static float clamp(float x, float lo, float hi) { return x < lo ? lo : x > hi ? hi : x; }
static float aces(float color, float peak) {
""" + headroom + scalar + r"""
    return color;
}
static float sdr(float x) {
    return clamp(x * (2.51f * x + 0.03f) / (x * (2.43f * x + 0.59f) + 0.14f), 0, 1);
}
int main(void) {
    float peaks[] = {1, 2, 8};
    int p, i;
    for (p = 0; p < 3; p++) {
        float peak = peaks[p], previous = 0;
        for (i = 0; i <= 1600; i++) {
            float x = i / 100.f, y = aces(x, peak);
            assert(y >= previous && y <= peak);
            if (x <= 1 || peak == 1)
                assert(fabs(y - sdr(x)) < 1e-6);
            previous = y;
        }
        /* At twice white above the knee the shoulder contributes half
           the available headroom, without clipping to the display peak. */
        assert(fabs(aces(3, peak) - (sdr(3) + (peak - 1) * 0.5f)) < 1e-6);
    }
    return 0;
}
""")
