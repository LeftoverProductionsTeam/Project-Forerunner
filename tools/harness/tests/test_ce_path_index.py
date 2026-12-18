"""CE indexes retain the bank's physical row numbers and first match."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import build, function, read, run


def test_ce_resource_index():
    src = read("port/linux/game/ce_resources.c")
    types = src[src.index("struct ce_resource\n"):src.index("typedef char verify_ce_bitmap")]
    code = "\n".join(function(src, name) for name in
                     ("ce_path_hash", "ce_index_paths", "ce_resource_hashed", "ce_resource_by_path"))
    status, output = run(build("ce_path_index", (("under_test.inc", types + code),)), "")
    assert status == 0, output


def test_versioned_shader_cache_names():
    code = function(read("port/linux/src/d3d8_shader_prep.inl"), "prep_map_name")
    status, output = run(build("shader_map_name", (("under_test.inc", code),)), "")
    assert status == 0, output
