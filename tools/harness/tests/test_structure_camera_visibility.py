"""A camera crossing a solid or unrenderable leaf keeps its current BSP visible."""

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import build, function, read, run  # noqa: E402


def test_camera_leaf_fallback():
    source = read("source/structures/structure_visibility.c")
    native = "\n".join(
        function(source, name)
        for name in ("structure_camera_leaf_cluster", "structure_visibility_find_camera")
    )
    status, output = run(build("structure_camera_visibility", (("under_test.inc", native),)), "fallback")
    assert status == 0, output
