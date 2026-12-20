/* Local stock cyborg accessories using Halo's existing skinned vertex stream.
 * Original geometry. No changes to tag data, node matrices or object bounds. */
#include "cseries.h"
#include "armor.h"
#ifdef FORERUNNER_ARMOR
#include "math/real_math.h"
#include "models/model_definitions.h"
#include "rasterizer/rasterizer.h"
#include "rasterizer/rasterizer_geometry.h"
#include "rasterizer/rasterizer_model_types.h"
#include "rasterizer/rasterizer_models.h"
#include "tag_files/tag_groups.h"
#include "tag_files/tag_files.h"
#include "object_mesh.h"
#include "../src/port_config.h"
#include <string.h>
#include <xtl.h>

void platform_log(char const *format, ...);

/* Bind-space fractions of the helmet's extent. The narrower top and
 * swept-back crown keep the edges clear of the visor. */
struct plate { real x, y, z, length, width, height, sweep, taper; };
static struct plate const scout[] = {
	{.84f,0,.77f,.49f,.95f,.085f,.09f,.87f},
	{.49f,0,.96f,.47f,.34f,.14f,.06f,.65f}
};
static struct plate const recon[] = {
	{.77f,0,.78f,.44f,.94f,.12f,.055f,.86f},
	{.39f,.48f,.52f,.32f,.13f,.44f,.05f,.78f},
	{.39f,-.48f,.52f,.32f,.13f,.44f,.05f,.78f},
	{.18f,0,.77f,.32f,.76f,.14f,-.08f,.86f}
};
static struct plate const commando[] = {
	{.78f,0,.82f,.35f,.81f,.22f,.11f,.78f},
	{1.02f,.155f,.78f,.36f,.24f,.21f,.03f,.79f},
	{1.02f,-.155f,.78f,.36f,.24f,.21f,.03f,.79f},
	{.47f,0,.99f,.62f,.52f,.14f,.03f,.69f},
	{.13f,0,.68f,.30f,.81f,.32f,-.05f,.81f}
};

struct helmet_geometry {
	long model;
	short count;
	struct model_vertex_compressed vertices[24 * NUMBEROF(commando)];
	short indices[36 * NUMBEROF(commando)];
};
static struct helmet_geometry helmets[3];

void armor_geometry_reset(void)
{
	for (short i = 0; i < NUMBEROF(helmets); ++i) helmets[i].model = NONE;
}

static void plate_build(struct helmet_geometry *out, struct plate const *p,
	real_point3d const *low, real_vector3d const *size, short head)
{
	static byte const faces[6][4] = {
		{0,2,3,1}, {4,5,7,6}, {0,1,5,4}, {1,3,7,5}, {3,2,6,7}, {2,0,4,6}
	};
	real_point3d corners[8];
	for (short i = 0; i < 8; ++i)
	{
		real top = i & 4 ? 1.f : 0.f;
		corners[i].x = low->x + size->i * (p->x + (i & 1 ? .5f : -.5f) * p->length - top*p->sweep);
		corners[i].y = low->y + size->j * (.5f + p->y + (i & 2 ? .5f : -.5f) * p->width *
			(top ? p->taper : 1.f) * ((i & 1) && p->width > .8f ? .78f : 1.f));
		corners[i].z = low->z + size->k * (p->z + (top - .5f)*p->height);
	}
	for (short f = 0; f < 6; ++f)
	{
		short first = out->count * 24 + f * 4;
		short *indices = out->indices + out->count * 36 + f * 6;
		struct model_vertex_uncompressed v = {0};
		vector_from_points3d(&corners[faces[f][0]], &corners[faces[f][1]], &v.tangent);
		vector_from_points3d(&corners[faces[f][0]], &corners[faces[f][3]], &v.binormal);
		normalize3d(&v.tangent);
		cross_product3d(&v.tangent, &v.binormal, &v.normal);
		normalize3d(&v.normal);
		cross_product3d(&v.normal, &v.tangent, &v.binormal);
		v.nodes[0] = v.nodes[1] = head;
		v.node_weights[0] = 1.f;
		for (short i = 0; i < 4; ++i)
		{
			v.position = corners[faces[f][i]];
			v.texcoord.x = (i == 1 || i == 2) ? .47f : .40f;
			v.texcoord.y = i > 1 ? .47f : .41f;
			rasterizer_geometry_compress_vertices(_rasterizer_vertex_type_model_uncompressed, 1,
				&out->vertices[first+i], sizeof(out->vertices[0]), &v, sizeof(v));
		}
		/* The native triangle list faces clockwise in model space. */
		indices[0] = indices[3] = first;
		indices[2] = first + 1;
		indices[1] = indices[5] = first + 2;
		indices[4] = first + 3;
	}
	++out->count;
}

boolean armor_stock_model(long model_index)
{
	if (model_index == NONE) return FALSE;
	char const *name = tag_get_name(model_index);
	return !_stricmp(name, "characters\\cyborg\\cyborg") || !_stricmp(name, "characters\\cyborg_mp\\cyborg_mp");
}

static void helmet_build(struct helmet_geometry *out, long object_index, long model_index,
	struct model const *model, short nodes, short style)
{
	struct object_mesh const *mesh;
	real_point3d low = {10,10,10}, high = {-10,-10,-10};
	real_vector3d size;
	short head;
	char const *name = tag_get_name(model_index);
	out->model = model_index;
	out->count = 0;
	if (!armor_stock_model(model_index)) return;
	for (short i = 0; i < model->regions.count; ++i)
		if (!strncmp(TAG_BLOCK_GET_ELEMENT(&model->regions, i, struct model_region)->name, "fr_helmet", 10)) return;
	for (head = 0; head < nodes; ++head)
		if (!_strnicmp(TAG_BLOCK_GET_ELEMENT(&model->nodes, head, struct model_node)->name, "bip01 head", 11)) break;
	if (head == nodes) return;
	mesh = object_mesh_get(object_index);
	if (!mesh || mesh->model_index != model_index) return;
	for (long vi = 0; vi < mesh->vertex_count; ++vi)
	{
		struct object_mesh_vertex const *v = &mesh->vertices[vi];
		if (v->nodes[v->weight >= 16384 ? 0 : 1] != head) continue;
		low.x = MIN(low.x, v->position.x); high.x = MAX(high.x, v->position.x);
		low.y = MIN(low.y, v->position.y); high.y = MAX(high.y, v->position.y);
		low.z = MIN(low.z, v->position.z); high.z = MAX(high.z, v->position.z);
	}
	vector_from_points3d(&low, &high, &size);
	if (config_boolean("debug.network_test_profile"))
		platform_log("Armor: %s head %d bounds %.3f %.3f %.3f size %.3f %.3f %.3f", name,
			head, low.x, low.y, low.z, size.i, size.j, size.k);
	if (!(size.i > .045f && size.j > .045f && size.k > .045f &&
		size.i < .19f && size.j < .19f && size.k < .19f)) return;
	struct plate const *parts = style == 1 ? scout : style == 2 ? recon : commando;
	short count = style == 1 ? NUMBEROF(scout) : style == 2 ? NUMBEROF(recon) : NUMBEROF(commando);
	for (short part = 0; part < count; ++part) plate_build(out, &parts[part], &low, &size, head);
}

void armor_helmet_draw(long object_index, long model_index, struct model const *model, short nodes,
	short style, struct shader *shader, short permutation)
{
	if (style < 1 || style > NUMBEROF(helmets) || rasterizer_globals.current_lock_operation != _rasterizer_lock_none) return;
	struct helmet_geometry *g = &helmets[style-1];
	if (g->model != model_index) helmet_build(g, object_index, model_index, model, nodes, style);
	if (!g->count) return;
	/* Same transient buffers as native flags. Retain the owner's current
	 * lighting, head transform, camouflage and depth state. */
	rasterizer_globals.current_lock_operation = _rasterizer_lock_flag;
	long ti = rasterizer_dynamic_triangles_new(g->count * 12);
	long vi = ti == NONE ? NONE : rasterizer_dynamic_vertices_new(_rasterizer_vertex_type_model_compressed, g->count * 24);
	if (vi != NONE)
	{
		void *v = rasterizer_dynamic_vertices_lock(vi);
		short *t = rasterizer_dynamic_triangles_lock(ti);
		if (v) memcpy(v, g->vertices, g->count * 24 * sizeof(g->vertices[0]));
		if (t) memcpy(t, g->indices, g->count * 36 * sizeof(g->indices[0]));
		if (t) rasterizer_dynamic_triangles_unlock(ti);
		if (v) rasterizer_dynamic_vertices_unlock(vi);
		if (v && t) rasterizer_model_draw(shader, permutation, NULL, ti, g->count * 12, NULL, vi);
		rasterizer_dynamic_vertices_delete(vi);
	}
	if (ti != NONE) rasterizer_dynamic_triangles_delete(ti);
	rasterizer_globals.current_lock_operation = _rasterizer_lock_none;
}
#endif
