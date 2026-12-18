"""Exercise native overlap visibility with separate camera and neighbor cluster spaces."""
from harness import function
from test_hud_button_style import ROOT, run_c


def test_neighbor_uses_own_leaf_and_falls_back_outside(tmp_path):
    source = (ROOT / 'source/structures/structure_visibility.c').read_text()
    run_c(tmp_path, r'''
#include <assert.h>
#define NONE (-1)
#define VALID_INDEX(i,n) ((i)>=0 && (i)<(n))
#define BIT_VECTOR_TEST_FLAG(p,i) (*(p) & (1UL << (i)))
#define TAG_BLOCK_GET_ELEMENT(block,i,type) (&(block)->items[i])
struct location { short cluster_index; };
struct render_frustum { int unused; };
struct structure_visibility_cluster { unsigned long bit; };
struct structure_bsp {
    struct { long count; struct structure_visibility_cluster items[3]; } clusters;
    unsigned long visible;
};
static struct structure_bsp neighbor = {{3, {{1}, {2}, {4}}}, 4};
static struct { struct { short position; } camera; } render;
static void scenario_location_from_point_in_structure(struct location *loc,
    const struct structure_bsp *bsp, const short *eye)
{
    assert(bsp == &neighbor && eye == &render.camera.position);
    loc->cluster_index = *eye;
}
static unsigned long const *structure_bsp_get_cluster_pvs(const struct structure_bsp *bsp, short i)
{
    assert(bsp == &neighbor && i == 1);
    return &bsp->visible;
}
static void structure_visibility_collect_subclusters(const struct structure_bsp *bsp,
    const struct structure_visibility_cluster *cluster, const struct render_frustum *frustum,
    unsigned long *flags, long *count, long limit)
{
    assert(*count < limit);
    *flags |= cluster->bit;
    ++*count;
}
''' + function(source, 'structure_visibility_collect_view_surfaces') + '\n' + function(
        source, 'structure_visibility_neighbor_surfaces') + r'''
int main(void)
{
    unsigned long flags = 0;
    short origin = NONE;
    render.camera.position = 1;
    assert(structure_visibility_neighbor_surfaces(&neighbor, NULL, &flags, 3, &origin) == 2);
    assert(origin == 1 && flags == 6);
    render.camera.position = NONE;
    flags = 0;
    assert(structure_visibility_neighbor_surfaces(&neighbor, NULL, &flags, 3, &origin) == 3);
    assert(origin == NONE && flags == 7);
    flags = 0;
    assert(structure_visibility_neighbor_surfaces(&neighbor, NULL, &flags, 1, &origin) == 1);
    assert(flags == 1);
    return 0;
}
''')
