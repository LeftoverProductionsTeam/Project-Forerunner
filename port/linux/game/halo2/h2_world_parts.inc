#ifdef _WIN64
#include "h2_map_source.h"
#endif
/* GPL-3.0-or-later. MCC section_read_made and geometry_add_whole adapted
 * from BirchWoodGod, https://github.com/ChupathingyCE/chupathingyce
 * f8265a563fad02f6bc78d92fd7433265883630d0 (#3017),
 * 527094c05220f83c0696a9f5b6b1a2f57ef83a37, b974aab2de593527472d67b5e5c330c35cf1d14e.
 * h2_level.c at 245c9bff3cee5126653f16de5f2b6330d070bbf7.
 * Forerunner streams one section at a time without generating a CE cache. */
#include <stddef.h>

struct h2_stream
{
	unsigned char const *p;
	unsigned long bytes;
};

static unsigned h2_world_u16(unsigned char const *p)
{
	return p[0] | ((unsigned)p[1] << 8);
}

static boolean h2_world_finite(unsigned char const *stream, unsigned long floats)
{
	if (!stream) return TRUE;
	for (unsigned long k=0; k<floats; k++)
		if ((read_le32(stream+4*k) & 0x7f800000UL) == 0x7f800000UL) return FALSE;
	return TRUE;
}

static boolean h2_section_parts(struct h2_cache *cache, unsigned long resources, long count,
	unsigned char const *data, unsigned long size, long cluster, h2_world_sink sink, void *context)
{
	struct h2_stream parts = {0}, indices = {0}, descriptors = {0}, buffers[8] = {{0}};
	struct h2_world_part part = {0};
	unsigned long lengths[4] = {0};
	unsigned stride = 12;
	unsigned long remaining = size / 2;
	part.cluster = cluster;
	for (long i=0; i<count; i++)
	{
		unsigned char const *r = h2_cache_at(cache, resources+16*i, 16);
		if (!r) return FALSE;
		unsigned long bytes = read_le32(r+8), offset = read_le32(r+12);
		if (offset > size || bytes > size-offset) return FALSE;
		struct h2_stream span = {data+offset, bytes};
		unsigned primary = h2_world_u16(r+2), slot = h2_world_u16(r+6);
		if (!r[0] && primary == 0) parts = span;
		else if (!r[0] && primary == 0x20) indices = span;
		else if (!r[0] && primary == 0x38) descriptors = span;
#ifdef _WIN64
		else if (cluster==-2 && !r[0] && primary==h2_map_source_layout(cache)->section_node_map)
		{
			part.node_map=span.p;
			part.node_map_size=span.bytes;
		}
#endif
		else if (r[0] == 2 && slot < 8) buffers[slot] = span;
	}
	if (!parts.p || !indices.p || !descriptors.p || parts.bytes%0x48 || indices.bytes%2 ||
		descriptors.bytes%32 || descriptors.bytes > 8*32) return FALSE;
	for (unsigned slot=0; slot<descriptors.bytes/32; slot++)
	{
		struct h2_stream b = buffers[slot];
		if (!b.p) continue;
		switch (descriptors.p[32*slot])
		{
		case 0x01: case 0x02: case 0x04: case 0x06:
			if (cluster != -2 && descriptors.p[32*slot]!=1) break;
			stride = descriptors.p[32*slot]==1 ? 12 : descriptors.p[32*slot]==2 ? 16 : 20;
			part.xyz = b.p; lengths[0] = b.bytes/stride; break;
		case 0x17: case 0x18: part.uv = b.p; lengths[1] = b.bytes/8; break;
		case 0x19: part.basis = b.p; lengths[2] = b.bytes/36; break;
		case 0x1d: part.light_uv = b.p; lengths[3] = b.bytes/8; break;
		}
	}
	part.vertices = lengths[0];
	if (!part.vertices || (part.uv && lengths[1]<part.vertices) ||
		(part.basis && lengths[2]<part.vertices) || (part.light_uv && lengths[3]<part.vertices)) return FALSE;
	if (cluster==-2)
	{
		for (unsigned v=0; v<part.vertices; v++)
			if (!h2_world_finite(part.xyz+v*stride,3)) return FALSE;
	}
	if ((cluster!=-2 && !h2_world_finite(part.xyz, part.vertices*3)) || !h2_world_finite(part.uv, part.vertices*2) ||
		!h2_world_finite(part.basis, part.vertices*9) || !h2_world_finite(part.light_uv, part.vertices*2))
		return FALSE;
	for (unsigned long n=0; n<parts.bytes; n+=0x48)
	{
		unsigned char const *p = parts.p+n;
		part.type = h2_world_u16(p);
		part.flags = h2_world_u16(p+2);
		part.material = h2_world_u16(p+4);
		if (part.type<2 || part.type>4 || part.material>=0x8000) continue;
		unsigned first = h2_world_u16(p+6), elements = h2_world_u16(p+8);
		if (!elements) continue;
		if (first+elements > indices.bytes/2 || (cluster!=-2 && elements%3) || elements>remaining) return FALSE;
		remaining -= elements;
		part.indices = indices.p+first*2;
		part.triangles = elements/3;
		for (unsigned j=0; j<elements; j++)
			if (h2_world_u16(part.indices+2*j) >= part.vertices) return FALSE;
		if (cluster==-2)
		{
			/* BirchWoodGod, ChupathingyCE/chupathingyce #3017, h2_level.c
			 * f8265a563fad02f6bc78d92fd7433265883630d0, GPL-3.0-or-later.
			 * Sky model strips preserve parity across degenerate connectors. */
			unsigned short *list = malloc(elements*6);
			if (!list) return FALSE;
			unsigned used=0;
			for (unsigned j=2; j<elements; j++)
			{
				unsigned short a=h2_world_u16(part.indices+2*j-4), b=h2_world_u16(part.indices+2*j-2);
				unsigned short d=h2_world_u16(part.indices+2*j);
				if (a==b || b==d || a==d) continue;
				list[used++]=a;
				list[used++]=(j&1) ? d : b;
				list[used++]=(j&1) ? b : d;
			}
			part.indices=(unsigned char const *)list;
			part.triangles=used/3;
			part.xyz_stride=stride;
			boolean success=!used || sink(context,&part);
			free(list);
			if (!success) return FALSE;
		}
		else if (!sink(context, &part)) return FALSE;
	}
	return TRUE;
}

static boolean h2_world_section(struct h2_cache *cache, unsigned long geometry, long cluster,
	h2_world_sink sink, void *context)
{
	unsigned long resources;
	long resource_count;
	unsigned char const *g = h2_cache_at(cache, geometry, 0x40);
	if (!g) return FALSE;
	unsigned long reference=read_le32(g+0x28), size=read_le32(g+0x2c), section=read_le32(g+0x30);
	if (!size) return TRUE;
	if (size<8 || size>16*1024*1024 || section>size-8 || reference==0xffffffffUL ||
		!h2_cache_block(cache,geometry+0x38,16,&resource_count,&resources) ||
		resource_count<1 || resource_count>256) return FALSE;
	unsigned char *raw = malloc(size);
	if (!raw) return FALSE;
	boolean ok = h2_cache_resource_read(cache,reference,raw,size) && !memcmp(raw,"hklb",4) &&
		h2_section_parts(cache,resources,resource_count,raw+8+section,size-8-section,cluster,sink,context);
	free(raw);
	return ok;
}

boolean h2_cache_world_parts(struct h2_cache *cache, unsigned long bsp, h2_world_sink sink, void *context)
{
	unsigned long clusters;
	long count;
	if (!cache || !sink || !h2_cache_is_mcc(cache) || bsp > 0xffffff5bUL ||
		!h2_cache_block(cache,bsp+0x9c,0xb0,&count,&clusters) || count<1 || count>4096) return FALSE;
	for (long i=0; i<count; i++)
		if (!h2_world_section(cache,clusters+0xb0*i,i,sink,context)) return FALSE;
	return TRUE;
}

struct h2_world_counts { unsigned long parts, triangles, uv, basis, light_uv; };
static boolean h2_count_world_part(void *context, struct h2_world_part const *part)
{
	struct h2_world_counts *stats = context;
	stats->parts++;
	stats->triangles += part->triangles;
	if (part->uv) stats->uv += part->triangles;
	if (part->basis) stats->basis += part->triangles;
	if (part->light_uv) stats->light_uv += part->triangles;
	return TRUE;
}

#ifdef _WIN64
#include "h2_view.h"
#include "h2_materials.h"
#include "h2_map_source.h"
#include "../../src/steam_workshop.h"

struct h2_view_source
{
	unsigned long light_group;
	struct h2_cache *cache;
	const struct h2_view_sink *sink;
	unsigned long materials;
	long count;
	long seen[256], used;
	long details[256], detail_count;
	unsigned long pages, clusters, instances;
	long cluster_count, instance_count;
	unsigned short loaded[1024];
	unsigned page_count;
	float bounds[10];
	boolean weapon;
	short rigid;
};

/* BirchWoodGod, ChupathingyCE #3017, h2_level.c page_unused_texels_fill,
 * lightmaps_begin and page_place. A single ring suffices for bilinear
 * sampling the original MCC page without mipmaps or atlas resampling. */
static void page_unused_texels_fill(unsigned char *bgra, long w, long h)
{
	unsigned char *used, *next;
	long u, v, pass, unused = 0;

	for (v = 0; v < w * h; v++)
		unused += bgra[4 * v + 3] != 255;
	if (!unused || unused == w * h)
		return;
	used = malloc((unsigned long)w * h);
	next = malloc((unsigned long)w * h);
	if (!used || !next)
	{
		if (used) free(used);
		if (next) free(next);
		return;
	}
	for (v = 0; v < w * h; v++)
		used[v] = bgra[4 * v + 3] == 255;
	for (pass = 0; pass < 1 && unused; pass++)
	{
		memcpy(next, used, (unsigned long)w * h);
		for (v = 0; v < h; v++)
		{
			for (u = 0; u < w; u++)
			{
				long sum[3] = { 0, 0, 0 }, n = 0, du, dv, k;
				unsigned char *c = bgra + 4 * (v * w + u);

				if (used[v * w + u])
					continue;
				for (dv = -1; dv <= 1; dv++)
				{
					for (du = -1; du <= 1; du++)
					{
						long x = u + du, y = v + dv;

						if ((du || dv) && x >= 0 && x < w && y >= 0 && y < h && used[y * w + x])
						{
							unsigned char const *o = bgra + 4 * (y * w + x);

							for (k = 0; k < 3; k++)
								sum[k] += o[k];
							n++;
						}
					}
				}
				if (!n)
					continue;
				for (k = 0; k < 3; k++)
					c[k] = (unsigned char)((sum[k] + n / 2) / n);
				next[v * w + u] = 1;
				unused--;
			}
		}
		memcpy(used, next, (unsigned long)w * h);
	}
	free(used);
	free(next);
}

/* BirchWoodGod, ChupathingyCE h2_lighting.c at 245c9bff3c.
 * Decode the active BSP's authored spherical harmonics for model shading. */
static int h2_prt_old_signs(void)
{
	static int old = -1;

	if (old < 0)
		old = getenv("HALO_H2_PRT_SH_SIGNS_OLD") != NULL;
	return old;
}

static void h2_lighting_sh_to_lighting(float const l[3][4], float lighting[16])
{
	float direction[3], length, luma_dc, luma_dir[3];
	int c, k;

	/* (irradiance: E0 = 0.886 L00 everywhere, and the first band's
	1.023 |L1| along its direction (x L11, y L1-1, z L10); this engine's
	ambient E0 less half of it, its light 0 the first band's along it) */
	luma_dc = 0.0f;
	for (k = 0; k < 3; k++)
		luma_dir[k] = 0.0f;
	for (c = 0; c < 3; c++)
	{
		float w = c == 0 ? 0.299f : c == 1 ? 0.587f : 0.114f;

		luma_dc += w * l[c][0];
		/* (D3DX's signs, as the PRT transfers': L1-1 = -y,
		L10 = z, L11 = -x - the light was turned half round about z;
		HALO_H2_PRT_SH_SIGNS_OLD: as before) */
		luma_dir[0] += w * (h2_prt_old_signs() ? l[c][3] : -l[c][3]);
		luma_dir[1] += w * (h2_prt_old_signs() ? l[c][1] : -l[c][1]);
		luma_dir[2] += w * l[c][2];
	}
	length = (float)sqrt(luma_dir[0] * luma_dir[0] + luma_dir[1] * luma_dir[1] + luma_dir[2] * luma_dir[2]);
	for (k = 0; k < 3; k++)
		direction[k] = length > 1e-4f ? luma_dir[k] / length : (k == 2 ? 1.0f : 0.0f);
	for (c = 0; c < 3; c++)
	{
		float dir = 1.023f * (float)sqrt(l[c][1] * l[c][1] + l[c][2] * l[c][2] + l[c][3] * l[c][3]);
		float e0 = 0.886f * l[c][0] - 0.5f * dir;

		lighting[c] = e0 > 0.0f ? e0 : 0.0f;
		lighting[4 + c] = dir;
		lighting[10 + c] = 0.0f;
	}
	/* (the light's travel: away from its direction) */
	for (k = 0; k < 3; k++)
	{
		lighting[7 + k] = -direction[k];
		lighting[13 + k] = direction[k];
	}
}

static void h2_lighting_sh_default(float l[3][4])
{
	int c;

	memset(l, 0, 3 * 4 * sizeof(float));
	for (c = 0; c < 3; c++)
	{
		l[c][0] = 0.886f;
		l[c][2] = 1.023f;
	}
}

static void h2_lighting_prt_environment(struct h2_cache *cache, unsigned long lightmap_group, float lighting[16])
{
	long count = 0, i;
	unsigned long samples = 0;
	float l[3][4] = { { 0 } };   /* (each colour's first four coefficients: L00, L1-1 (y), L10 (z), L11 (x)) */
	int c, k;

	if (getenv("HALO_H2_NO_PRT_LIGHT"))
		return;
	if (h2_cache_block(cache, lightmap_group + 0x38, 0xDC, &count, &samples) && count > 0)
	{
		for (i = 0; i < count; i++)
		{
			unsigned char const *e = h2_cache_at(cache, samples + 0xDC * (unsigned long)i, 0xDC);

			for (c = 0; c < 3 && e; c++)
			{
				for (k = 0; k < 4; k++)
				{
					float v;

					memcpy(&v, e + 12 + 36 * c + 4 * k, 4);
					l[c][k] += v / (float)count;
				}
			}
		}
	}
	else
		h2_lighting_sh_default(l);
	h2_lighting_sh_to_lighting(l, lighting);
	if (getenv("HALO_H2_DEBUG"))
		fprintf(stderr, "h2 lighting: PRT environment from %ld samples: ambient %.2f %.2f %.2f, light %.2f %.2f %.2f towards %.2f %.2f %.2f\n",
			count, lighting[0], lighting[1], lighting[2], lighting[4], lighting[5], lighting[6], lighting[7], lighting[8], lighting[9]);
}

static void h2_view_lighting(struct h2_view_source *source, unsigned long lighting)
{
	unsigned long group;
	long count;
	struct h2_cache_tag bitmap;
	struct h2_cache *cache = source->cache;
	if (!lighting || lighting>0xffffff77UL ||
		!h2_cache_block(cache,lighting+0x80,0x68,&count,&group) || !count ||
		!h2_cache_tag_get(cache,h2_cache_reference(cache,group+0x18),&bitmap) ||
		bitmap.group_tag!='bitm' || bitmap.size<0x4c) return;
	source->light_group=group;
	source->pages = bitmap.address;
	h2_cache_block(cache,group+0x28,4,&source->cluster_count,&source->clusters);
	h2_cache_block(cache,group+0x48,4,&source->instance_count,&source->instances);
}

/* Negative IDs keep lightmaps distinct from diffuse tag indices. NONE
 * denotes an uncharted surface, even if the previous draw had a chart. */
static long h2_view_page(struct h2_view_source *source, long index, boolean placed)
{
	struct h2_map_bitmap_image image;
	unsigned long got = 0;
	if (!source->pages || index<0 || index >= (placed ? source->instance_count : source->cluster_count)) return NONE;
	const unsigned char *info = h2_cache_at(source->cache,
		(placed ? source->instances : source->clusters)+4*index,4);
	if (!info) return NONE;
	unsigned page = h2_world_u16(info);
	if (page>=0x8000) return NONE;
	long id = -2L-page;
	for (unsigned j=0; j<source->page_count; j++)
		if (source->loaded[j]==page) return id;
	if (source->page_count>=1024 || !h2_map_source_bitmap_image(source->cache,source->pages,page,&image) ||
		!image.width || !image.height || image.width>4096 || image.height>4096 ||
		(image.format!=10 && image.format!=11)) return NONE;
	unsigned long size = 4UL*image.width*image.height;
	unsigned char *pixels = h2_cache_texture_read_most(source->cache,image.reference,image.size,size,&got);
	if (!pixels) return NONE;
	int ok = 0;
	if (got>=size)
	{
		page_unused_texels_fill(pixels,image.width,image.height);
		ok = source->sink->texture(id,image.width,image.height,pixels);
	}
	free(pixels);
	if (!ok) return NONE;
	source->loaded[source->page_count++] = page;
	return id;
}

/* Base and lightmap resources have priority over detail maps. */
static int h2_view_bitmap(struct h2_view_source *source, long index)
{
	struct h2_cache_tag bitmap;
	struct h2_map_bitmap_image image;
	if (index==NONE ||
		!h2_cache_tag_get(source->cache,index,&bitmap) || bitmap.group_tag!='bitm' || bitmap.size<0x4c)
		return 0;
	for (long i=0;i<source->used;i++) if (source->seen[i]==index) return 1;
	if (source->used>=256 || !h2_map_source_bitmap_image(source->cache,bitmap.address,0,&image) ||
		image.type!=0 || !image.width || !image.height || image.width>4096 || image.height>4096)
		return 0;
	unsigned char *pixels=h2_map_source_bitmap_bgra(source->cache,&image);
	if (!pixels) return 0;
	int ok=source->sink->texture(index,image.width,image.height,pixels);
	free(pixels);
	if (!ok) return -1;
	source->seen[source->used++]=index;
	return 1;
}

static void h2_view_detail(struct h2_view_source *source, long tag)
{
	if (tag==NONE || source->detail_count>=256) return;
	for (long i=0;i<source->detail_count;i++) if (source->details[i]==tag) return;
	source->details[source->detail_count++]=tag;
}

/* ChupathingyCE h2_level.c shader_for, BirchWoodGod #3017.
 * Keep the runtime diffuse fallback for unrecognized templates. */
static boolean h2_view_part(void *context, const struct h2_world_part *part)
{
	struct h2_view_source *source = context;
	struct h2_cache *cache = source->cache;
	struct h2_cache_tag shader;
	unsigned long properties, material;
	long index, count;
	if (part->material >= source->count) return FALSE;
	if (!part->uv || (part->type == 4 && part->cluster!=-2)) return TRUE;
	material = source->materials + 32*part->material;
	index = h2_cache_reference(cache, material+8);
	if (index == NONE) index = h2_cache_reference(cache, material);
	if (index == NONE || !h2_cache_tag_get(cache,index,&shader) || shader.group_tag != 'shad' ||
		shader.size < 0x14) return TRUE;
	struct h2_material decoded;
	long template_tag=h2_cache_reference(cache,shader.address);
	const char *name=template_tag==NONE ? NULL : h2_cache_tag_name(cache,template_tag);
	int known=shader.size>=0x28 && name && h2_material_read(cache,shader.address,name,&decoded) &&
		decoded.known && decoded.base_tag!=NONE;
	index=known ? decoded.base_tag : NONE;
	if (!known && h2_cache_block(cache,shader.address+12,80,&count,&properties) && count)
		index = h2_cache_reference(cache,properties);
	if (!known && part->cluster==-2 && shader.size>=0x28 &&
		h2_cache_block(cache,shader.address+0x20,0x7c,&count,&properties) && count &&
		h2_cache_block(cache,properties+4,12,&count,&properties))
	{
		for (long j=0; j<count && j<64; j++)
		{
			long id=h2_cache_tag_from_handle(cache,h2_cache_read32(cache,properties+12*j));
			if (id==NONE) continue;
			const char *path=h2_cache_tag_name(cache,id);
			if (strstr(path,"\\default_") || strstr(path,"\\color_")) continue;
			if (source->weapon && (strstr(path,"normal") || strstr(path,"bump") ||
				strstr(path,"_spec") || strstr(path,"_mask") || strstr(path,"_cube"))) continue;
			index=id;
			break;
		}
	}
	int loaded=h2_view_bitmap(source,index);
	if (loaded<=0) return loaded==0;
	struct h2_view_material view={0};
	if (known)
	{
		view.detail_tag=decoded.detail_tag;
		view.secondary_tag=decoded.secondary_tag;
		view.blended=decoded.blended;
		memcpy(view.base_scale,decoded.base_scale,sizeof(view.base_scale));
		memcpy(view.detail_scale,decoded.detail_scale,sizeof(view.detail_scale));
		memcpy(view.secondary_scale,decoded.secondary_scale,sizeof(view.secondary_scale));
		h2_view_detail(source,decoded.detail_tag);
		if (decoded.blended) h2_view_detail(source,decoded.secondary_tag);
	}
	struct h2_view_skin skin={part->node_map,part->node_map_size,source->rigid};
	return source->sink->triangles(index,part->triangles,part->indices,part->xyz,part->uv,
		part->light_uv,part->light_uv ? h2_view_page(source,part->cluster,FALSE) : NONE,
		part->cluster==-2 ? source->bounds : NULL,part->cluster==-2 ? part->xyz_stride : 12,known ? &view : NULL,&skin);
}

/* BirchWoodGod, ChupathingyCE #3017, h2_level.c instance placements.
 * Group by definition so repeated placements share vertex and texture data. */
static boolean h2_view_instances(struct h2_view_source *source, unsigned long bsp)
{
	struct h2_cache *cache = source->cache;
	long definitions, count;
	unsigned long geometry, instances;
	if (bsp > 0xfffffeb8UL ||
		!h2_cache_block(cache,bsp+0x138,0xc8,&definitions,&geometry) ||
		!h2_cache_block(cache,bsp+0x140,0x58,&count,&instances) ||
		count>32768 || definitions>32768) return FALSE;
	if (!count) return TRUE;
	if (!definitions) return FALSE;
	unsigned *offsets = calloc(definitions+1,sizeof(*offsets));
	struct h2_placement *items = malloc(count*sizeof(*items));
	boolean ok = FALSE;
	if (!items || !offsets) goto done;
	for (long i=0; i<count; i++)
	{
		const unsigned char *row = h2_cache_at(cache,instances+i*0x58,0x58);
		if (!row || !h2_world_finite(row,13)) goto done;
		unsigned def = h2_world_u16(row+0x34);
		if (def>=definitions) goto done;
		offsets[def]++;
	}
	for (long j=1; j<=definitions; j++) offsets[j] += offsets[j-1];
	for (long n=count; n>0; n--)
	{
		const unsigned char *row = h2_cache_at(cache,instances+(n-1)*0x58,0x58);
		if (!row) goto done;
		unsigned def = h2_world_u16(row+0x34);
		struct h2_placement *item = &items[--offsets[def]];
		memcpy(&item->scale,row,4);
		memcpy(item->axis,row+4,36);
		memcpy(item->translation,row+40,12);
		item->light = h2_view_page(source,n-1,TRUE);
		if (!(item->scale>0 && item->scale<32768)) goto done;
		for (int k=0; k<3; k++)
		{
			const float *v = item->axis[k];
			float norm = v[0]*v[0]+v[1]*v[1]+v[2]*v[2];
			if (!(norm>.99f && norm<1.01f)) goto done;
		}
	}
	for (long d=0; d<definitions; d++)
	{
		unsigned copies = offsets[d+1]-offsets[d];
		unsigned long section = geometry+d*0xc8;
		if (!copies) continue;
		if (!source->sink->placements(items+offsets[d],copies) ||
			!h2_view_collision(cache,section+0x70,items+offsets[d],copies) ||
			!h2_world_section(cache,section,NONE,h2_view_part,source)) goto done;
	}
	ok = TRUE;
done:
	if (items) free(items);
	if (offsets) free(offsets);
	return ok;
}

/* Both the dome and rigid pickup meshes use compressed model sections. */
static void h2_view_section(struct h2_view_source *source, struct h2_cache_tag model, unsigned long sections)
{
	struct h2_cache *cache=source->cache;
	long count;
	unsigned long bounds;
	if ((!h2_cache_block(cache,sections+0x1c,0x38,&count,&bounds) || !count) &&
		(!h2_cache_block(cache,model.address+0x14,0x38,&count,&bounds) || !count)) return;
	const unsigned char *data=h2_cache_at(cache,bounds,40);
	if (!data || !h2_world_finite(data,10)) return;
	memcpy(source->bounds,data,40);
	source->rigid=(short)h2_cache_read32(cache,sections+0x2c);
	h2_world_section(cache,sections+0x10,-2,h2_view_part,source);
}

/* First authored sky dome. Additional cloud and sun passes need their own materials. */
static void h2_view_model(struct h2_view_source *source, struct h2_cache_tag model, int dome)
{
	struct h2_cache *cache=source->cache;
	long count;
	unsigned long sections,regions;
	if (model.group_tag!='mode' || model.size<0x68 ||
		!h2_cache_block(cache,model.address+0x60,32,&source->count,&source->materials) ||
		!h2_cache_block(cache,model.address+0x24,0x5c,&count,&sections) || !count) return;
	source->weapon=!dome;
	if (dome) { h2_view_section(source,model,sections); return; }
	/* model_from_render_model in the credited h2_level.c. Use the default
	 * permutation of each region and share sections referenced twice. */
	unsigned char seen[256]={0};
	long region_count;
	if (count>256 || !h2_cache_block(cache,model.address+0x1c,16,&region_count,&regions) || region_count>64) return;
	for (long i=0; i<region_count; i++)
	{
		long choices;
		unsigned long list;
		if (!h2_cache_block(cache,regions+16*i+8,16,&choices,&list) || !choices) continue;
		const unsigned char *permutation=h2_cache_at(cache,list,16);
		if (!permutation) continue;
		for (int lod=14; lod>=4; lod-=2)
		{
			unsigned section=h2_world_u16(permutation+lod);
			if (section>=count) continue;
			if (!seen[section]) h2_view_section(source,model,sections+section*0x5c);
			seen[section]=1;
			break;
		}
	}
}

static void h2_view_dome(struct h2_view_source *source, unsigned long scenario)
{
	struct h2_cache *cache=source->cache;
	struct h2_cache_tag sky,model;
	long count;
	unsigned long skies;
	if (!h2_cache_block(cache,scenario+8,8,&count,&skies) || !count ||
		!h2_cache_tag_get(cache,h2_cache_reference(cache,skies),&sky) || sky.size<8 ||
		!h2_cache_tag_get(cache,h2_cache_reference(cache,sky.address),&model)) return;
	h2_view_model(source,model,TRUE);
}

static float h2_weapon_float(struct h2_cache *cache, unsigned long address)
{
	unsigned long bits=h2_cache_read32(cache,address);
	float f;
	memcpy(&f,&bits,4);
	return f;
}

/* h2_damage.c h2d_armor/h2d_table, BirchWoodGod #3017. Milenko's
 * edb52fbed89dc4511235c0847fb315383f9ded61 credits KirkLazarus and
 * contributors (kirklandsig/halo2-decompiled, damage_get_armor_multiplier).
 * Resolve once per weapon definition, never per projectile tick. */
static float h2_armor_scale(struct h2_cache *cache, unsigned long globals, unsigned long material,
	unsigned long effect)
{
	long count,groups,entries;
	unsigned long rows,table,classes;
	if (!h2_cache_block(cache,globals+0x150,0xb4,&count,&rows) || count>4096 ||
		!h2_cache_block(cache,globals+0xd0,8,&entries,&table) || !entries ||
		!h2_cache_block(cache,table,12,&groups,&classes) || groups>4096) return 1.f;
	long row;
	for (row=0; row<count; row++)
		if (h2_cache_read32(cache,rows+0xb4*row)==material) break;
	if (row==count) return 1.f;
	float scale=1.f;
	for (unsigned i=0; i<2; i++)
	{
		unsigned long group=h2_cache_read32(cache,effect+0x50+4*i);
		for (long j=0; j<groups; j++)
		{
			unsigned long modifiers;
			long n;
			if (h2_cache_read32(cache,classes+12*j)!=group) continue;
			if (!h2_cache_block(cache,classes+12*j+4,8,&n,&modifiers) || n>4096) break;
			for (unsigned k=0; k<2; k++)
			{
				unsigned long armor=h2_cache_read32(cache,rows+0xb4*row+0x10+4*k);
				for (long m=0; m<n; m++)
					if (h2_cache_read32(cache,modifiers+8*m)==armor)
					{
						float value=h2_weapon_float(cache,modifiers+8*m+4);
						if (value>=0 && value<=100) scale*=value;
						break;
					}
			}
			break;
		}
	}
	return scale;
}

static unsigned long h2_spartan_info(struct h2_cache *cache, struct h2_cache_tag *object)
{
	struct h2_cache_tag unit;
	long count;
	unsigned long info;
	long id=h2_cache_tag_find(cache,'bipd',"objects\\characters\\masterchief\\masterchief_mp");
	if (!h2_cache_tag_get(cache,id,&unit) || unit.size<0x3c ||
		!h2_cache_tag_get(cache,h2_cache_reference(cache,unit.address+0x34),object) ||
		object->group_tag!='hlmt' || object->size<0x68 ||
		!h2_cache_block(cache,object->address+0x60,0xf8,&count,&info) || !count) return 0;
	return info;
}

/* Primary barrel and projectile fields from BirchWoodGod's h2_weapons.c
 * (ChupathingyCE #3017, f8265a563fad02f6bc78d92fd7433265883630d0).
 * Only single-projectile magazine weapons can use this firing path. */
static void h2_weapon_load(struct h2_cache *cache, struct h2_cache_tag weapon, struct h2_weapon_spawn *item)
{
	struct h2_cache_tag projectile;
	unsigned long triggers,barrels,magazines;
	long count,barrel_count;
	if (weapon.size<0x2d8 ||
		!h2_cache_block(cache,weapon.address+0x2d0,0xec,&barrel_count,&barrels) || !barrel_count ||
		!h2_cache_block(cache,weapon.address+0x2c8,0x40,&count,&triggers) || !count) return;
	unsigned primary=h2_cache_read32(cache,triggers+8)&65535;
	if (primary>=barrel_count) return;
	unsigned long barrel=barrels+primary*0xec;
	unsigned mag=h2_cache_read32(cache,barrel+0x28)&65535;
	if (!h2_cache_block(cache,weapon.address+0x2c0,0x5c,&count,&magazines) || mag>=count ||
		(h2_cache_read32(cache,barrel+0x68)>>16)!=1 ||
		!h2_cache_tag_get(cache,h2_cache_reference(cache,barrel+0x8c),&projectile) ||
		projectile.group_tag!='proj' || projectile.size<0x194) return;
	unsigned long m=magazines+mag*0x5c, a=projectile.address;
	unsigned capacity=h2_cache_read32(cache,m+8)>>16;
	unsigned cost=h2_cache_read32(cache,barrel+0x28)>>16;
	unsigned initial=h2_cache_read32(cache,m+4)>>16;
	float rate=h2_weapon_float(cache,barrel+4);
	unsigned behavior=h2_cache_read32(cache,triggers+4)>>16;
	unsigned burst=h2_cache_read32(cache,barrel+0x1c)&65535;
	float recovery=h2_weapon_float(cache,barrel+0x20);
	/* BirchWoodGod, h2_weapons.c trigger conversion (#3017). */
	if (!(recovery>=0 && recovery<=60)) return;
	if (rate<=0 && burst<=1 && recovery>0) rate=1.f/recovery;
	item->latched=behavior==1 || behavior==4 || behavior==5;
	item->burst=burst>1 && burst<=15 ? burst : 1;
	item->recovery=recovery;
	float reload=h2_weapon_float(cache,m+0x10);
	struct h2_ballistics shot;
	shot.initial=h2_weapon_float(cache,a+0x17c);
	shot.final=h2_weapon_float(cache,a+0x180);
	shot.lower=h2_weapon_float(cache,a+0x18c);
	shot.upper=h2_weapon_float(cache,a+0x190);
	shot.gravity=h2_weapon_float(cache,a+0x164);
	shot.range=h2_weapon_float(cache,a+0xe0);
	if (shot.range==0) shot.range=h2_weapon_float(cache,a+0x16c);
	/* Retail BR reload timing from BirchWoodGod's h2_burst.c,
	 * ChupathingyCE/chupathingyce 05c894f7c5fe4ea791e1a658062052bce5e28958.
	 * Don't replace a creator-specified duration or infer other weapons. */
	if (reload==0 && burst==3 && !strcmp(h2_cache_tag_name(cache,item->definition),
		"objects\\weapons\\rifle\\battle_rifle\\battle_rifle")) reload=57.f/30.f;
	if (!cost || cost>capacity || capacity>32767 || initial>32767 ||
		!(rate>0 && rate<=30 && reload>0 && reload<60 &&
		  shot.initial>0 && shot.initial<=3000 && shot.final>=0 && shot.final<=3000 &&
		  shot.lower>=0 && shot.lower<=10000 && shot.upper>=0 && shot.upper<=10000 &&
		  shot.range>0 && shot.range<=10000 && shot.gravity>=0 && shot.gravity<=100)) return;
	struct h2_cache_tag effect;
	shot.damage=0;
	shot.shield_scale=shot.body_scale=1;
	if (h2_cache_tag_get(cache,h2_cache_reference(cache,a+0x148),&effect) &&
		effect.group_tag=='jpt!' && effect.size>=0x28)
	{
		float upper=h2_weapon_float(cache,effect.address+0x24);
		if (upper>0 && upper<=100000) shot.damage=upper;
		struct h2_cache_tag object,globals;
		unsigned long info=h2_spartan_info(cache,&object);
		if (info && effect.size>=0x58 && h2_cache_tag_get(cache,h2_cache_tag_find(cache,'matg',"globals\\globals"),&globals) &&
			globals.size>=0x158)
		{
			shot.shield_scale=h2_armor_scale(cache,globals.address,h2_cache_read32(cache,info+0x90),effect.address);
			shot.body_scale=h2_armor_scale(cache,globals.address,h2_cache_read32(cache,info+4),effect.address);
		}
	}
	item->shot=shot;
	/* Match weapon initialization in source/items/weapons.c. */
	item->capacity=capacity;
	item->loaded=initial<capacity ? initial : capacity;
	item->reserve=initial-item->loaded;
	item->cost=cost;
	item->rate=rate;
	item->reload_seconds=reload;
}

/* MCC netgame equipment from h2_level.c (credits above), with the direct
 * permutation resolution from Forerunner's Ark patch 0065. Never infer a
 * weapon from a collection filename or choose a weighted variant here. */
static void h2_view_weapons(struct h2_view_source *source, struct h2_cache_tag scenario)
{
	struct h2_cache *cache=source->cache;
	struct h2_weapon_spawn items[256];
	unsigned long rows;
	long count;
	unsigned used=0;
	if (scenario.size<0x128 || !h2_cache_block(cache,scenario.address+0x120,0x90,&count,&rows) ||
		count<1 || count>256) return;
	for (long i=0; i<count; i++)
	{
		struct h2_cache_tag collection,weapon;
		unsigned long row=rows+0x90*i, permutations;
		long choices;
		if (!h2_cache_tag_get(cache,h2_cache_reference(cache,row+0x58),&collection) ||
			collection.group_tag!='itmc' || collection.size<8 ||
			!h2_cache_block(cache,collection.address,16,&choices,&permutations) || choices!=1) continue;
		long id=h2_cache_reference(cache,permutations+4);
		if (!h2_cache_tag_get(cache,id,&weapon) || weapon.group_tag!='weap' || weapon.size<0x3c) continue;
		unsigned char const *pose=h2_cache_at(cache,row+0x40,24);
		if (!pose || !h2_world_finite(pose,6)) continue;
		memset(&items[used],0,sizeof(items[used]));
		items[used].definition=id;
		memcpy(items[used].position,pose,12);
		memcpy(items[used].rotation,pose+12,12);
		items[used].scenario_index=i;
		used++;
	}
	/* Upload once per definition, retaining each independent placement. */
	for (unsigned cursor=0; cursor<used;)
	{
		struct h2_cache_tag weapon,object,model;
		long id=items[cursor].definition;
		unsigned first=cursor++;
		for (unsigned n=cursor; n<used; n++)
			if (items[n].definition==id)
			{
				struct h2_weapon_spawn tmp=items[cursor];
				items[cursor++]=items[n];
				items[n]=tmp;
			}
		if (!h2_cache_tag_get(cache,id,&weapon) ||
			!h2_cache_tag_get(cache,h2_cache_reference(cache,weapon.address+0x34),&object) ||
			object.group_tag!='hlmt' || object.size<8 ||
			!h2_cache_tag_get(cache,h2_cache_reference(cache,object.address),&model)) continue;
		h2_weapon_load(cache,weapon,&items[first]);
		for (unsigned copy=first+1; copy<cursor; copy++)
			memcpy(items+copy,items+first,offsetof(struct h2_weapon_spawn,position));
		if (source->sink->weapons(items+first,cursor-first,h2_cache_tag_name(cache,id)))
			h2_view_model(source,model,FALSE);
	}
}

/* Standing drill opponent. Read the same MP biped as the player.
 * Damage info offsets from BirchWoodGod's h2_damage_info_read, #3017. */
static void h2_view_target(struct h2_view_source *source, const float start[4])
{
	struct h2_cache *cache=source->cache;
	struct h2_cache_tag object,model;
	struct h2_target target={0};
	if (source->light_group && getenv("HALO_H3_MODELS") && atoi(getenv("HALO_H3_MODELS"))>0)
	{
		h2_lighting_prt_environment(cache,source->light_group,target.prt);
		for (int channel=0;channel<16;channel++)
			if (!(target.prt[channel]>=-65504 && target.prt[channel]<=65504))
			{
				memset(target.prt,0,sizeof(target.prt));
				break;
			}
	}
	unsigned long info=h2_spartan_info(cache,&object);
	if (!info || !h2_cache_tag_get(cache,h2_cache_reference(cache,object.address),&model)) return;
	target.body=h2_weapon_float(cache,info+0x28);
	target.shield=target.maximum=h2_weapon_float(cache,info+0x8c);
	target.delay=h2_weapon_float(cache,info+0x98);
	target.recharge=h2_weapon_float(cache,info+0x9c);
	if (!(target.body>0 && target.body<=100000 && target.shield>=0 && target.shield<=100000 &&
		target.delay>=0 && target.delay<=600 && target.recharge>=0 && target.recharge<=600)) return;
	memcpy(target.position,start,12);
	target.yaw=start[3];
	struct h2_view_rig *rig=h2_view_rig_make(cache,model.address,h2_cache_reference(cache,object.address+0x10));
	if (source->sink->target(&target,rig))
	{
		if (!source->sink->replacement || !source->sink->replacement(rig,source->sink))
			h2_view_model(source,model,FALSE);
	}
	else h2_view_rig_free(rig);
}

/* The alternate check walks from an authored player start to the first
 * item, without moving that item or adding it to the inventory. */
static unsigned long h2_view_item_start(struct h2_cache *cache, struct h2_cache_tag scenario,
	unsigned long starts, long count)
{
	unsigned long rows, selected=starts;
	long items;
	float target[3], best=1.e9f;
	if (scenario.size<0x128 || !h2_cache_block(cache,scenario.address+0x120,0x90,&items,&rows) || !items)
		return starts;
	const unsigned char *at=h2_cache_at(cache,rows+0x40,12);
	if (!at || !h2_world_finite(at,3)) return starts;
	memcpy(target,at,12);
	for (long i=0; i<count; i++)
	{
		const unsigned char *row=h2_cache_at(cache,starts+0x34*i,16);
		float v[3];
		if (!row || !h2_world_finite(row,4)) continue;
		memcpy(v,row,12);
		float x=v[0]-target[0], y=v[1]-target[1], z=v[2]-target[2];
		float distance=x*x+y*y+4*z*z;
		if (distance<best) { best=distance; selected=starts+0x34*i; }
	}
	return selected;
}

int h2_view_load(const char *name, int practice_requested, float eye_yaw[4], const struct h2_view_sink *sink)
{
	struct h2_view_source source = {0};
	struct h2_cache_tag scenario;
	unsigned long starts, bsp, lighting;
	long count;
	char directory[512], reason[H2_CACHE_WHY_SIZE] = {0};
	int ok = 0;
	if (!name || !*name || strlen(name)>63 || strspn(name,"abcdefghijklmnopqrstuvwxyz0123456789_")!=strlen(name) ||
		!steam_workshop_mcc_folder("halo2/h2_maps_win64_dx11",directory,sizeof(directory)-2)) return 0;
	strcat(directory,"/");
	struct h2_cache *cache = h2_cache_open_own(directory,name,reason,sizeof(reason));
	if (!cache) return 0;
	source.cache = cache;
	source.sink = sink;
	if (h2_cache_is_mcc(cache) && h2_cache_tag_get(cache,h2_cache_scenario_tag(cache),&scenario) &&
		scenario.size>=0x108 && h2_cache_block(cache,scenario.address+0x100,0x34,&count,&starts) && count>0)
	{
		const char *route=getenv("FORERUNNER_H2_WALK_CHECK");
		const char *practice=getenv("FORERUNNER_H2_TRAINING");
		int training=practice_requested || (route && (!strcmp(route,"combat") || !strcmp(route,"defeat") || !strcmp(route,"match"))) || (!route && practice && !strcmp(practice,"1"));
		if (training || (route && !strcmp(route,"burst"))) starts=h2_view_item_start(cache,scenario,starts,count);
		const unsigned char *start = h2_cache_at(cache,starts,16);
		if (start && h2_world_finite(start,4))
		{
			float spawn[4];
			memcpy(spawn,start,16);
			memcpy(eye_yaw,spawn,16);
			if (h2_cache_structure_load(cache,0,&bsp,&lighting,reason,sizeof(reason)) && bsp &&
				h2_cache_block(cache,bsp+0xa4,32,&source.count,&source.materials))
			{
				h2_view_lighting(&source,lighting);
				ok = h2_cache_world_parts(cache,bsp,h2_view_part,&source) && source.used && h2_view_spawn(cache,bsp,eye_yaw) &&
					h2_view_instances(&source,bsp);
				if (ok)
				{
					h2_view_dome(&source,scenario.address);
					h2_view_weapons(&source,scenario);
					if (training) h2_view_target(&source,spawn);
					for (long i=0;i<source.detail_count;i++)
						if (h2_view_bitmap(&source,source.details[i])<0) break;
				}
			}
		}
	}
	h2_cache_close(cache);
	return ok;
}
#endif
