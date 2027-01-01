/* GPL-3.0-or-later. Halo 2 collision_convert and scenario starts adapted
 * from BirchWoodGod, ChupathingyCE/chupathingyce #3017
 * f8265a563fad02f6bc78d92fd7433265883630d0, h2_level.c at
 * https://github.com/ChupathingyCE/chupathingyce/tree/245c9bff3cee5126653f16de5f2b6330d070bbf7
 * Forerunner decodes packed edge rings directly into shared solver features.
 * Never install foreign surface or material indices in the active CE world. */
struct h2_surface_data
{
	const byte *blocks[8];
	long counts[8];
};

static unsigned h2_halfword(const byte *p)
{
	return p[0] | ((unsigned)p[1] << 8);
}

static boolean h2_surface_data_read(struct h2_cache *cache, unsigned long bsp, struct h2_surface_data *data)
{
	static const unsigned sizes[] = {0,16,0,0,0,8,12,16};
	unsigned long collision, address;
	long count;
	if (bsp > 0xffffffdf || !h2_cache_block(cache, bsp+0x14, 64, &count, &collision) ||
		count != 1 || collision > 0xffffffbf)
		return FALSE;
	/* Only used on the private, untrimmed movement cache. */
	for (int k=1; k<8; k++)
	{
		if (!sizes[k]) continue;
		if (!h2_cache_block(cache, collision+8*k, sizes[k], &data->counts[k], &address) ||
			data->counts[k] <= 0 || data->counts[k] > 65535 ||
			!(data->blocks[k] = h2_cache_at(cache, address, sizes[k]*data->counts[k])))
			return FALSE;
	}
	return TRUE;
}

static boolean h2_point_valid(real_point3d p)
{
	return p.x > -32768 && p.x < 32768 && p.y > -32768 && p.y < 32768 && p.z > -32768 && p.z < 32768;
}

static boolean h2_surface_collect(const struct h2_surface_data *data, real_point3d origin,
	real height, real radius, struct collision_feature_list *features)
{
	memset(features->count, 0, sizeof(features->count));
	for (long i=0; i<data->counts[5]; i++)
	{
		const byte *surface = data->blocks[5]+8*i;
		unsigned designator = h2_halfword(surface), plane_index = designator & 0x7fff;
		unsigned first = h2_halfword(surface+2), edge = first;
		real_plane3d plane;
		real_point3d points[MAXIMUM_POINTS_PER_COLLISION_PRISM];
		int n = 0, outside = 63;
		if (plane_index >= data->counts[1]) return FALSE;
		memcpy(&plane, data->blocks[1]+16*plane_index, 16);
		if (designator & 0x8000)
		{
			plane.n.i *= -1; plane.n.j *= -1; plane.n.k *= -1; plane.d *= -1;
		}
		real norm = dot_product3d(&plane.n, &plane.n);
		if (!(norm > .99f && norm < 1.01f && plane.d > -65536 && plane.d < 65536)) return FALSE;
		do
		{
			if (edge >= data->counts[6] || n == MAXIMUM_POINTS_PER_COLLISION_PRISM) return FALSE;
			const byte *e = data->blocks[6]+12*edge;
			int side = h2_halfword(e+10) == i;
			unsigned v = h2_halfword(e+2*side);
			if (h2_halfword(e+8+2*side) != i || v >= data->counts[7]) return FALSE;
			real_point3d p;
			memcpy(&p, data->blocks[7]+16*v, 12);
			if (!h2_point_valid(p)) return FALSE;
			points[n++] = p;
			/* Retain faces spanning the local two-unit movement envelope. */
			outside &= (p.x < origin.x-2) | ((p.x > origin.x+2)<<1) |
				((p.y < origin.y-2)<<2) | ((p.y > origin.y+2)<<3) |
				((p.z < origin.z-2)<<4) | ((p.z > origin.z+height+2)<<5);
			edge = h2_halfword(e+4+2*side);
		} while (edge != first);
		if (n < 3) return FALSE;
		if (outside) continue;
		collision_features_from_polygon(n, points, &plane, height, radius, NONE, i,
			surface[4]&15, 0xff, NONE, features);
		for (int k=0; k<NUMBER_OF_COLLISION_FEATURE_TYPES; k++)
			if (features->count[k] >= MAXIMUM_COLLISION_FEATURES_PER_TEST) return FALSE;
	}
	return TRUE;
}

static void h2_surface_probe(struct h2_cache *cache)
{
	extern void platform_log(const char *, ...);
	struct h2_cache_tag scenario;
	struct h2_surface_data data = {0};
	unsigned long starts, bsp, light;
	long count;
	char why[H2_CACHE_WHY_SIZE] = {0};
	if (!h2_cache_tag_get(cache, h2_cache_scenario_tag(cache), &scenario) ||
		scenario.address > 0xfffffef7 || !h2_cache_block(cache, scenario.address+0x100, 0x34, &count, &starts) ||
		count < 1 || !h2_cache_structure_load(cache, 0, &bsp, &light, why, sizeof(why)) ||
		!h2_surface_data_read(cache, bsp, &data))
	{
		platform_log("H2 movement: unavailable Lockout surfaces %s", why);
		return;
	}
	struct collision_feature_list features;
	const real radius = h2_motion.radius, height = h2_motion.standing - 2*radius;
	int landed = 0, collected = 0, limited = 0;
	for (int i=0; i<count && i<66; i++)
	{
		const void *start = h2_cache_at(cache, starts+0x34*i, 12);
		real_point3d origin, position;
		real_vector3d velocity = {0};
		if (!start) break;
		memcpy(&origin, start, 12);
		if (!h2_point_valid(origin) || !h2_surface_collect(&data, origin, height, radius, &features)) continue;
		collected++;
		position = origin;
		position.z += radius;
		boolean jumping = FALSE, ceiling = FALSE;
		real ground = 0, rise = 0;
		for (int t=0; t<90; t++)
		{
			struct collision_plane contacts[16];
			real_point3d next;
			real_vector3d clipped;
			velocity.k -= h2_motion_gravity();
			int hits = collision_move_point(&position, &velocity, &features, &next, &clipped, 16, contacts);
			if (!h2_point_valid(next) || distance3d(&origin,&next) > 1.85f) break;
			position = next;
			velocity = clipped;
			if (jumping && position.z-ground > rise) rise = position.z-ground;
			for (int c=0; c<hits; c++)
				if (jumping && contacts[c].plane.n.k < -.1f) ceiling = TRUE;
			int hit = 0;
			while (hit<hits && contacts[hit].plane.n.k < h2_motion.normal) hit++;
			if (hit == hits) continue;
			if (jumping)
			{
				if (ceiling) limited++;
				if ((rise > .5f || (ceiling && rise > 0)) && position.z-ground < .05f && position.z-ground > -.05f) landed++;
				else platform_log("H2 movement: start %d rise %.4f delta %.4f",i,rise,position.z-ground);
				break;
			}
			/* A vertical takeoff starts at rest. Do not carry the downhill
			 * component of the initial spawn drop into the jump. */
			ground = position.z;
			velocity.i = velocity.j = 0;
			velocity.k = h2_motion.jump;
			jumping = TRUE;
		}
	}
	platform_log("H2 movement: Lockout surfaces %ld starts %ld collected %d landed %d ceiling %d",data.counts[5],count,collected,landed,limited);
}
