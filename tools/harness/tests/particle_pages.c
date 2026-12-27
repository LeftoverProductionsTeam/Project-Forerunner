/* Interleaved frames, including page zero and the upper signed-short
boundary. A bitmap page is independent of the particle's sequence index. */
#include "harness.h"
#define SHORT_MAX 32767
#define NUMBEROF(a) (sizeof(a) / sizeof((a)[0]))
#define MIN(a,b) ((a) < (b) ? (a) : (b))
#define PIN(x,lo,hi) ((x) < (lo) ? (lo) : MIN(x,hi))
struct build_sprite_data { int groups[8]; };
struct rendered_particle_datum { short particle_index; };
struct particle_datum { short sequence_index, frame_index; };
struct particle_definition { struct { long index; } bitmap; };
struct bitmap_group_sprite { short bitmap_index; };
struct block { long count; void *data; };
struct bitmap_group_sequence { short first_bitmap_index; struct block sprites; };
struct bitmap_group { struct block sequences, bitmaps; };
static struct particle_datum live[112];
static struct bitmap_group_sprite frames[56];
static struct bitmap_group_sequence sequence = {0, {56, frames}};
static struct bitmap_group bitmap_data = {{1, &sequence}, {32768, NULL}};
#define TAG_BLOCK_GET_ELEMENT(b,i,t) (&((t *)(b)->data)[i])
#define bitmap_group_get(i) (&bitmap_data)
#define particle_get(i) (&live[i])
#include "pages.inc"

int main(void)
{
    struct rendered_particle_datum particles[112];
    struct particle_definition definition = {{0}};
    short order[112], links[112], ends[112], cuts[2] = {112, 0};
    long i, budget;
    for (i = 0; i < 112; ++i)
    {
        order[i] = (short)(111 - i);
        particles[i].particle_index = (short)i;
        live[i].frame_index = (short)(i % 56);
        frames[i % 56].bitmap_index = (short)(i % 56);
    }
    frames[55].bitmap_index = SHORT_MAX;
    CHECK(render_particles_page_runs(particles, &bitmap_data, order, links, cuts, 1, ends) == 56, "pages lost");
    for (i = 0; i < 56; ++i)
        CHECK(ends[i] == 2 * (i + 1) && order[2*i] == 111-i && order[2*i+1] == 55-i,
              "unstable page %ld", i);

    /* The same page in different transparent depth parts must not merge. */
    for (i = 0; i < 112; ++i) order[i] = (short)i;
    cuts[0] = 56;
    cuts[1] = 112;
    CHECK(render_particles_page_runs(particles, &bitmap_data, order, links, cuts, 2, ends) == 112,
          "page table leaked between depth parts");
    for (i = 0; i < 112; ++i) CHECK(order[i] == i && ends[i] == i+1, "depth order");

    /* Skip bad sequence, frame and bitmap references without overwriting
       a following part or splitting an ordinary eight-page batch. */
    cuts[0] = 12;
    cuts[1] = 15;
    live[0].sequence_index = NONE;
    live[1].frame_index = 56;
    frames[2].bitmap_index = NONE;
    frames[11].bitmap_index = 3;
    CHECK(render_particles_page_runs(particles, &bitmap_data, order, links, cuts, 2, ends) == 2,
          "ordinary group split");
    CHECK(ends[0] == 9 && ends[1] == 12, "compaction");
    for (i = 0; i < 12; ++i) CHECK(order[i] == i+3, "lost valid frame");

    CHECK(render_particles_part_group_bound(&definition, 112, FALSE) == 8, "stock limit");
    CHECK(render_particles_part_group_bound(&definition, 112, TRUE) == 112, "particle limit");
    bitmap_data.bitmaps.count = 56;
    CHECK(render_particles_part_group_bound(&definition, 112, TRUE) == 56, "page limit");
    budget = 48;
    CHECK(render_particles_page_budget(56, 1, 56, 8, &budget) == 56 && budget == 0, "exact fit");
    CHECK(render_particles_page_budget(56, 1, 56, 8, &budget) == 8 && budget == 0, "preserve later effects");
    budget = 104;
    CHECK(render_particles_maximum_part_count(240, 120, 56, 8, budget - 48) == 2, "cut fits");
    CHECK(render_particles_maximum_part_count(240, 119, 56, 8, budget - 48) == 1, "buffer shortage");
    CHECK(render_particles_page_budget(112, 2, 56, 8, &budget) == 112 && budget == 0, "depth charge");
    return 0;
}
