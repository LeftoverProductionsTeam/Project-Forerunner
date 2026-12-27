# Adapted from Guven, OpenCommunityEdition/OpenCE #955, bed3fcb44fd03b83c5d0c8b9fd7de47159e50c1a, AGPL-3.0-or-later.
"""display.dithering: values between the window's steps keep their mean, values on one stay there, and its rows."""
import re
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import CHECK_FAILED, build, function, mutated, read, run

CONTROLS = {
    # (plain rounding: the bands that dithering is for)
    "rounded": (("0.96875 * noise", "0.484375"), "between"),
    # (noise a whole step wide: grain on the HUD)
    "too-wide": (("0.96875 * noise", "1.1 * noise"), "exact"),
}


def shader(control=None, steps=255):
    source = read("port/linux/src/xgpu_post.c")
    start = source.index("static const char present_source[] =")
    lines = re.findall(r'^\t"(.*)"', source[start:source.index("\n\n", start)], re.M)
    text = "".join(lines).replace("\\n", "\n").replace("\\t", "\t")
    code = function(text, "dithered")
    return (("dithered.inc", mutated(code, *CONTROLS[control][0]) if control else code),
            ("steps.inc", f"#define WINDOW_STEPS {steps}.0f\n"))


@pytest.mark.parametrize("steps", [255, 1023])
@pytest.mark.parametrize("case", ["exact", "between"])
def test_case(case, steps):
    status, output = run(build("dithering", shader(steps=steps)), case)
    assert status == 0, output


@pytest.mark.parametrize("control", CONTROLS)
def test_negative_control(control):
    status, output = run(build("dithering", shader(control)), CONTROLS[control][1])
    assert status == CHECK_FAILED, f"{control} escaped its check: {output}"


def test_menu_and_formats():
    import port_settings
    from xml.etree import ElementTree as ET

    name, lines = next((k,v) for k,v in port_settings.settings_files().items() if k.endswith(".video_settings.xml"))
    text = read("port/assets/menus/ce/" + name)
    assert text == "\n".join(lines)
    root = ET.fromstring(text)
    widget, = root.findall(".//widget[@setting='display.dithering']")
    assert widget.get("values") == "true|false"
    assert r'"display.dithering", _config_boolean, "false"' in read("port/linux/src/port_config.c")
    renderer = read("port/linux/src/d3d8_gl.c")
    assert "back_buffer_format()" in function(renderer, "render_target_get")
    hdr = function(renderer, "hdr_read")
    assert "!hdr.float_window" in hdr and "previous_format == back_buffer_format()" in hdr
    shader_text = read("port/linux/src/xgpu_post.c")
    assert shader_text.index("if (power != 1.0)") < shader_text.index("if (steps > 0.0)")
