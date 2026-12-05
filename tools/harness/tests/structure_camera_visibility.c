#include "harness.h"
#include <limits.h>

#define VALID_INDEX(i, n) ((i) >= 0 && (i) < (n))
#define TAG_BLOCK_GET_ELEMENT(block, i, type) (&((type const *)(block)->data)[i])

struct block { long count; const void *data; };
struct structure_bsp { struct block collision_bsp, leaves, clusters; };
struct collision_bsp { long bsp3d; };
struct structure_leaf { short cluster_index; };
struct structure_cluster { short sky_index; };
struct structure_visibility_sky { struct { long index; } model; };
struct render_camera { real_point3d position; };
static struct { long leaf_index, cluster_index, visible_sky_index; boolean visible_sky_model; } render;
static long camera_leaf;
static long bsp3d_test_point(long const *bsp, long node, real_point3d const *position) { return camera_leaf; }
static void const *scenario_get_sky(long index)
{
	static struct structure_visibility_sky sky = {{0}};
	return index == 7 ? &sky : NULL;
}

#include "under_test.inc"

int main(void)
{
	const struct collision_bsp collision = {0};
	const struct structure_leaf leaves[] = {{0}, {NONE}, {2}, {1}};
	const struct structure_cluster clusters[] = {{7}, {9}};
	const struct structure_bsp bsp = {{1, &collision}, {4, leaves}, {2, clusters}};
	const struct render_camera camera = {{0, 0, 0}};
	const long invalid_leaves[] = {NONE, 1, 2, 4};
	unsigned i;

	for (i = 0; i < sizeof(invalid_leaves) / sizeof(invalid_leaves[0]); i++)
	{
		camera_leaf = invalid_leaves[i];
		structure_visibility_find_camera(&bsp, &camera, 0);
		CHECK(render.leaf_index == 0 && render.cluster_index == 0, "keep the same BSP's valid leaf");
		CHECK(render.visible_sky_index == 7 && render.visible_sky_model, "retain the visible sky");
	}
	structure_visibility_find_camera(&bsp, &camera, 1);
	CHECK(render.leaf_index == NONE && render.cluster_index == NONE, "reject unusable history");
	camera_leaf = 3;
	structure_visibility_find_camera(&bsp, &camera, 0);
	CHECK(render.leaf_index == 3 && render.cluster_index == 1, "prefer the new valid leaf");
	CHECK(render.visible_sky_index == 9 && !render.visible_sky_model, "take sky from the new cluster");
	structure_visibility_find_camera(NULL, &camera, 0);
	CHECK(render.leaf_index == NONE && render.cluster_index == NONE, "clear when no structure is available");
	return 0;
}
