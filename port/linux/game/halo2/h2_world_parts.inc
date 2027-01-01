/* GPL-3.0-or-later. MCC section_read_made and geometry_add_whole adapted
 * from BirchWoodGod, https://github.com/ChupathingyCE/chupathingyce
 * f8265a563fad02f6bc78d92fd7433265883630d0 (#3017),
 * 527094c05220f83c0696a9f5b6b1a2f57ef83a37, b974aab2de593527472d67b5e5c330c35cf1d14e.
 * h2_level.c at 245c9bff3cee5126653f16de5f2b6330d070bbf7.
 * Forerunner streams one section at a time without generating a CE cache. */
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
		case 0x01: part.xyz = b.p; lengths[0] = b.bytes/12; break;
		case 0x17: case 0x18: part.uv = b.p; lengths[1] = b.bytes/8; break;
		case 0x19: part.basis = b.p; lengths[2] = b.bytes/36; break;
		case 0x1d: part.light_uv = b.p; lengths[3] = b.bytes/8; break;
		}
	}
	part.vertices = lengths[0];
	if (!part.vertices || (part.uv && lengths[1]<part.vertices) ||
		(part.basis && lengths[2]<part.vertices) || (part.light_uv && lengths[3]<part.vertices)) return FALSE;
	if (!h2_world_finite(part.xyz, part.vertices*3) || !h2_world_finite(part.uv, part.vertices*2) ||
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
		if (first+elements > indices.bytes/2 || elements%3 || elements>remaining) return FALSE;
		remaining -= elements;
		part.indices = indices.p+first*2;
		part.triangles = elements/3;
		for (unsigned j=0; j<elements; j++)
			if (h2_world_u16(part.indices+2*j) >= part.vertices) return FALSE;
		if (!sink(context, &part)) return FALSE;
	}
	return TRUE;
}

boolean h2_cache_world_parts(struct h2_cache *cache, unsigned long bsp, h2_world_sink sink, void *context)
{
	unsigned long clusters;
	long count;
	if (!cache || !sink || !h2_cache_is_mcc(cache) || bsp > 0xffffff5bUL ||
		!h2_cache_block(cache,bsp+0x9c,0xb0,&count,&clusters) || count<1 || count>4096) return FALSE;
	for (long i=0; i<count; i++)
	{
		unsigned long geometry = clusters+0xb0*i, resources;
		long resource_count;
		unsigned char const *g = h2_cache_at(cache, geometry, 0x40);
		if (!g) return FALSE;
		unsigned long reference=read_le32(g+0x28), size=read_le32(g+0x2c), section=read_le32(g+0x30);
		if (!size) continue;
		if (size<8 || size>16*1024*1024 || section>size-8 || reference==0xffffffffUL ||
			!h2_cache_block(cache,geometry+0x38,16,&resource_count,&resources) ||
			resource_count<1 || resource_count>256) return FALSE;
		unsigned char *raw = malloc(size);
		if (!raw) return FALSE;
		boolean ok = h2_cache_resource_read(cache,reference,raw,size) && !memcmp(raw,"hklb",4) &&
			h2_section_parts(cache,resources,resource_count,raw+8+section,size-8-section,i,sink,context);
		free(raw);
		if (!ok) return FALSE;
	}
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
