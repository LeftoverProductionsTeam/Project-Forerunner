"""Desktop GL storage lifetime. Adapted from OpenCE, chestahh 78e37ab7fa and 04867ef46f (AGPL-3.0)."""
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import build, constant, function, read, run


@pytest.mark.parametrize("case", [
    "rotate", "overflow", "disabled", "driver", "long", "short", "missing", "timeout",
    "first-vertex", "first-index", "extra-vertex", "last-index",
])
def test_desktop_stream_buffers(case):
    renderer = read("port/linux/src/d3d8_gl.c")
    present = function(renderer, "D3DDevice_Present")
    assert present.index("frame_pacing_wait();") < present.index("stream_buffers_advance();")
    assert present.index("host_gl_fence_frame(") < present.index("device.buffer_ring =") < present.index("host_gl_wait_frame(")
    code = "\n".join([
        function(renderer, "frame_pacing_wait"),
        function(renderer, "stream_buffer_allocate"),
        function(renderer, "stream_buffers_initialize"),
        function(renderer, "stream_buffers_advance"),
        function(renderer, "stream_reserve"),
        function(renderer, "stream_upload"),
        function(renderer, "index_upload"),
    ])
    count = constant(renderer, "DESKTOP_STREAM_PAIRS")
    status, output = run(build("desktop_stream_buffers", (
        ("ring.inc", f"#define DESKTOP_STREAM_PAIRS {count}\n"),
        ("under_test.inc", code),
    )), case)
    assert status == 0, output
