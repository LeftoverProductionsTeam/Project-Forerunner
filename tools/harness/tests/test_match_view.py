"""Exercise the PC view preferences without changing player or team data."""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import build, function, read, run


def test_match_view():
    armor = read("port/linux/game/armor.c")
    code = "\n".join((function(read("port/linux/src/service_record.c"), "service_record_armor_level"),
                      armor[armor.index("struct armor_progress"):armor.rindex("#endif")],
                      function(read("source/render/render_objects.c"), "player_view_regions"),
                      function(read("source/render/render_objects.c"), "player_view_colors"),
                      function(read("source/camera/dead_camera.c"), "dead_camera_cycle_time")))
    status, output = run(build("match_view", (("under_test.inc", code),)), "")
    assert status == 0, output
