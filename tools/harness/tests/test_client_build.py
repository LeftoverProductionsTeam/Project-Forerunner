"""What a host keeps of a client's build as the client tells it (network_distributed.c's distributed_build_text):
another machine's text, kept printable, within its size, ended."""

import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import CHECK_FAILED, build, function, mutated, read, run  # noqa: E402

CASES = ["printable", "lines", "bounds"]

# a fault in the code and the case that must catch it
NEGATIVE_CONTROLS = {
    "control-characters-kept": (("(character >= ' ' && character <= '~')", "(character)"), "printable"),
    "line-ends-everywhere": (("(lines && character == '\\n')", "(character == '\\n')"), "lines"),
    "no-size-limit": (("source[index] && length < size - 1", "source[index]"), "bounds"),
}


def generated(fault=None, web=False):
    code = function(read("port/linux/game/network_distributed.c"), "distributed_build_text")
    if fault:
        code = mutated(code, *fault)
    # The production function reads the target's build defines.
    identity = (
        ("#define HALO_WEB 1\n" if web else "")
        + '#define _snprintf snprintf\n#define HALO_BUILD_NUMBER 0\n'
          '#define HALO_BUILD_FLAVOR "fixture"\n#define HALO_BUILD_REPOSITORY "Owner/Forerunner"\n'
        + function(read("source/main/main.c"), "main_build_identity"))
    return (("under_test.inc", code + "\n" + identity + "\n"),)


@pytest.mark.parametrize("web", [False, True])
def test_advertised_build_label(web):
    status, output = run(build("client_build", generated(web=web)), "origin")
    assert status == 0, output


@pytest.mark.parametrize("case", CASES)
def test_case(case):
    status, output = run(build("client_build", generated()), case)
    assert status == 0, output


@pytest.mark.parametrize("control", NEGATIVE_CONTROLS)
def test_negative_control(control):
    fault, case = NEGATIVE_CONTROLS[control]
    status, output = run(build("client_build", generated(fault)), case)
    assert status == CHECK_FAILED, f"the code with a fault ({control}) passed '{case}': the test cannot see it"
