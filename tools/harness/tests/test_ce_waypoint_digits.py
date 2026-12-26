"""CE distance text under stock and modded HUDs, including legacy scale maps."""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import build, enum_with, function, macro, read, run  # noqa: E402


def test_waypoint_digit_scale():
    draw = read("source/interface/hud_draw.c")
    mods = read("port/linux/game/mod_bitmaps.c")
    ce = read("port/linux/game/ce_hud.c")
    code = "\n".join([
        enum_with(read("source/bitmaps/bitmap_group.h"), "_bitmap_group_half_hud_scale_bit"),
        enum_with(ce, "_ce_behaviour_gearbox_meters"),
        macro(ce, "BEHAVIOUR_FLAG"),
        function(ce, "ce_hud_numbers_halved"),
        *(function(mods, name) for name in ("bitmap_plug", "bitmap_unplug", "mod_bitmaps_map_flags")),
        function(draw, "hud_bitmap_group_scale"),
        function(draw, "hud_number_bitmap_scale"),
    ])
    status, output = run(build("ce_waypoint_digits", (("digit_scale.inc", code),)), "")
    assert status == 0, output
    nav = function(read("source/interface/hud_nav_points.c"), "custom_render_nav_point")
    assert "FLAG(_hud_draw_halo_pc_waypoint_bit)" in nav
    numbers = function(draw, "hud_draw_numbers")
    assert "hud_number_bitmap_scale(hud_number->number_bitmap.index," in numbers
    assert "TEST_FLAG(draw_flags, _hud_draw_halo_pc_waypoint_bit), &scale)" in numbers
    assert "!ce_hud_numbers_halved()" in numbers
