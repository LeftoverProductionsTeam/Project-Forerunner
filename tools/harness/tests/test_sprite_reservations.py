"""Build actual CE sprite submission and vertex reservation paths together."""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import build, enum_with, function, read, run, structure


def generated():
    draw = read("source/rasterizer/xbox/rasterizer_xbox_draw_primitives.c")
    sprites = read("source/render/render_sprite.h")
    types = "\n".join((enum_with(read("source/rasterizer/rasterizer_geometry.h"),
                                 "_rasterizer_vertex_type_dynamic_unlit"),
                       enum_with(sprites, "_build_sprites_screen_space_bit"),
                       structure(sprites, "build_sprite_group"), structure(sprites, "build_sprite_data")))
    code = "\n".join((function(draw, "_rasterizer_dynamic_vertices_new"),
                      function(draw, "rasterizer_dynamic_vertices_give_back"),
                      function(read("source/render/render_sprite.c"), "build_sprites_end")))
    return (("types.inc", types), ("allocate.inc", code))


def test_sprite_reservations():
    status, output = run(build("sprite_reservations", generated()), "tail")
    assert status == 0, output
