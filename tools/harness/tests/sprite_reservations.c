/* Allocator fixture adapted from chestahh, OpenCE #900 (0800850f57),
AGPL-3.0-or-later. Forerunner exercises real CE sprite finalization. */
#include "harness.h"
typedef unsigned short word;
#include "types.inc"
#define RASTERIZER_MAXIMUM_DYNAMIC_VERTEX_BUFFERS 16
#define NUMBER_OF_VERTICES_PER_QUADRILATERAL 4
#define _build_sprites_valid_bit NUMBER_OF_BUILD_SPRITES_FLAGS
#define SET_FLAG(f,b,v) ((f) = (v) ? ((f) | FLAG(b)) : ((f) & ~FLAG(b)))
#define match_vassert(...) ((void)0)
#define rasterizer_dynamic_screen_geometry_draw(...) CHECK(FALSE, "unexpected screen draw")
#define rasterizer_dynamic_vertices_delete(index) ((void)0)
#define matrix4x3_transform_point(...) ((void)0)
static int unlocked, draws, ended;
#define rasterizer_dynamic_vertices_unlock(index) (unlocked |= FLAG(index))
#define viewmodel_projection_end() (++ended)
#define rasterizer_dynamic_unlit_geometry_draw(shader, bitmap, anim, tri, index, count, center, flags) \
    do { CHECK((index) == 0 && (count) == 6 && !draws, "wrong queued sprite range"); ++draws; } while (0)
struct dynamic_vertex_group { long vertex_count, maximum_vertex_count; };
struct dynamic_vertex_buffer { long type, vertex_start_index, vertex_count; };
static struct
{
	struct dynamic_vertex_group groups[NUMBER_OF_RASTERIZER_VERTEX_TYPES];
	struct dynamic_vertex_buffer buffers[RASTERIZER_MAXIMUM_DYNAMIC_VERTEX_BUFFERS];
	long buffer_count;
} dynamic_vertices;

static struct { int statistics_mode; } rasterizer_debug_options;
static struct { long dynamic_vertex_count, dynamic_vertex_buffer_count; } rasterizer_frame_statistics;
static boolean dynamic_vertices_overflow_warning;
#define _rasterizer_stats_geometry 1
#define rasterizer_geometry_get_vertex_size(type) 24
#define error(...) ((void)0)

#include "allocate.inc"

int main(void)
{
    const short type = _rasterizer_vertex_type_dynamic_unlit;
    const short screen = _rasterizer_vertex_type_dynamic_screen;
    struct dynamic_vertex_group *pool = &dynamic_vertices.groups[type];
    struct build_sprite_data batch = {0};
    long i, next;
    pool->maximum_vertex_count = 65536;
    dynamic_vertices.groups[screen].maximum_vertex_count = 1024;
    rasterizer_debug_options.statistics_mode = _rasterizer_stats_geometry;
    batch.flags = FLAG(_build_sprites_valid_bit) | FLAG(_build_sprites_first_person_bit);
    batch.group_count = 4;
    batch.sprite_count = batch.groups[0].sprite_count = 3;
    for (i = 0; i < 3; ++i)
    {
        batch.groups[i].vertex_buffer_index = _rasterizer_dynamic_vertices_new(type, 16384);
        CHECK(batch.groups[i].vertex_buffer_index == i, "allocation");
        batch.groups[i].vertices = &batch;
    }
    /* No texture on the last page. Its stale index must be ignored. */
    batch.groups[3].vertex_buffer_index = 0;
    CHECK(_rasterizer_dynamic_vertices_new(type, 16384) == NONE, "control should exhaust pool");
    rasterizer_dynamic_vertices_give_back(0, 12);
    CHECK(pool->vertex_count == 49152, "interior release");
    CHECK(_rasterizer_dynamic_vertices_new(screen, 32) == 3, "screen allocation");
    rasterizer_dynamic_vertices_give_back(3, 4);
    CHECK(dynamic_vertices.groups[screen].vertex_count == 32, "wrong pool trimmed");
    build_sprites_end(&batch);
    CHECK(unlocked == 7 && ended == 1 && draws == 1, "unbalanced locks or projection");
    CHECK(pool->vertex_count == 12 && dynamic_vertices.buffer_count == 4, "tail or handles lost");
    CHECK(rasterizer_frame_statistics.dynamic_vertex_count == 44, "geometry statistics");
    next = _rasterizer_dynamic_vertices_new(type, 16384);
    CHECK(next == 4 && dynamic_vertices.buffers[next].vertex_start_index == 12, "queued vertices overwritten");
    rasterizer_dynamic_vertices_give_back(next, -1);
    rasterizer_dynamic_vertices_give_back(next, 16385);
    rasterizer_dynamic_vertices_give_back(NONE, 0);
    rasterizer_dynamic_vertices_give_back(next + 1, 0);
    CHECK(pool->vertex_count == 16396, "invalid release");
    memset(&batch, 0, sizeof(batch));
    batch.flags = FLAG(_build_sprites_valid_bit);
    batch.group_count = 1;
    batch.groups[0].vertices = &batch;
    batch.groups[0].vertex_buffer_index = next;
    build_sprites_end(&batch);
    CHECK(pool->vertex_count == 12 && batch.centroid.z == 0 && draws == 1, "culled batch");
    return 0;
}
