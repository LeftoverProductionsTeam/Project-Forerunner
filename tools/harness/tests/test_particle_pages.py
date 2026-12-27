"""Exercise the CE page planner with the existing depth-cut budget."""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import build, function, read, run


def generated():
    source = read("source/render/render_particles.c")
    names = ("render_particles_bitmap_page", "render_particles_page_runs",
             "render_particles_maximum_part_count", "render_particles_part_group_bound",
             "render_particles_page_budget")
    return (("pages.inc", "\n".join(function(source, name) for name in names)),)


def test_particle_pages():
    status, output = run(build("particle_pages", generated()), "pages")
    assert status == 0, output
