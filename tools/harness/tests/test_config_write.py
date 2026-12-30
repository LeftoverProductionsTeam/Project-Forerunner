"""config_write (port/linux/src/port_config.c): a setting set for now and its line in config.toml changed, a string as
long as a server's rotation (escaped as a TOML basic string) included, longer ones refused, and nothing written by a run
that only answers its command line (halo --probe, --version)."""

import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import CHECK_FAILED, build, constant, enum_with, function, mutated, read, run, structure  # noqa: E402

CASES = ["preserve-settings", "desktop-video", "lookup", "long-string", "all-escaped", "too-long", "answer-only",
         "session-choice"]
# (port, this fork: config_write finds a commented-out line too, config_line_commented_key and
# config_text_has_key, and config_setting_index caches positive matches; its line goes in by ChupathingyCE's
# config_text_with_line, the fork's line of a value of any length made first)
NAMES = ["config_setting_index", "config_text_is_false", "config_set_from_text", "config_append", "config_copy",
         "config_line_key", "config_line_section", "config_line_commented_key", "config_text_has_key",
         "config_text_with_line", "config_retire_playlist_choice", "config_reset_playlist_line",
         "config_write", "config_reset", "config_set", "config_chosen", "config_setting_set"]

# a fault in the code, the function it is in, and the case that must catch it
NEGATIVE_CONTROLS = {
    "stale-choice": (("config_touched[index] = -1;", ""), "config_reset", "session-choice"),
    "strings-kept-short": (("CONFIG_MAXIMUM_WRITTEN_STRING : 256", "256 : 256"), "config_write", "long-string"),
    "no-limit": (("strlen(value) > (config_settings", "strlen(value) > 99999 + 0 * (config_settings"), "config_write",
                 "too-long"),
    "probe-reset": (("\tif (config_answer_only)\n", "\tif (0)\n"), "config_reset", "answer-only"),
    "probe-writes": (("\tif (config_answer_only)\n", "\tif (0)\n"), "config_write", "answer-only"),
}


def generated(fault=None, faulty_function=None):
    source = read("port/linux/src/port_config.c")
    types = "\n\n".join([
        enum_with(source, "_config_boolean,"), enum_with(source, "_environment_set_is_true,"),
        enum_with(source, "_platform_desktop = 1"), structure(source, "config_setting"),
        structure(source, "config_value"), structure(source, "config_text"),
        f"#define CONFIG_MAXIMUM_WRITTEN_STRING {constant(source, 'CONFIG_MAXIMUM_WRITTEN_STRING')}",
    ]) + "\n"
    text = ""
    for name in NAMES:
        code = function(source, name)
        if fault and name == faulty_function:
            code = mutated(code, *fault)
        text += code + "\n"
    video = []
    for key in ("frames_in_flight", "prepare_shaders", "shader_cache", "latency_meter", "skip_intro", "crt_filter"):
        begin = source.index('{ "display.' + key + '",')
        video.append(source[begin:source.index('},', begin) + 2])
    return (("types.inc", types), ("under_test.inc", text), ("video.inc", "\n".join(video)))


@pytest.mark.parametrize("case", CASES)
def test_case(case):
    status, output = run(build("config_write", generated()), case)
    assert status == 0, output


@pytest.mark.parametrize("control", NEGATIVE_CONTROLS)
def test_negative_control(control):
    fault, faulty_function, case = NEGATIVE_CONTROLS[control]
    status, output = run(build("config_write", generated(fault, faulty_function)), case)
    assert status == CHECK_FAILED, f"the code with a fault ({control}) passed '{case}': the test cannot see it"
