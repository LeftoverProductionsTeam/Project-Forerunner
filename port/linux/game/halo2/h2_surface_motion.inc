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

static const unsigned h2_row_sizes[] = {0,16,0,0,0,8,12,16};

static boolean h2_collision_read(struct h2_cache *cache, unsigned long collision, struct h2_surface_data *data)
{
	unsigned long address;
	/* Only used on the private, untrimmed movement cache. */
	for (int k=1; k<8; k++)
	{
		if (!h2_row_sizes[k]) continue;
		if (!h2_cache_block(cache, collision+8*k, h2_row_sizes[k], &data->counts[k], &address) ||
			data->counts[k] <= 0 || data->counts[k] > 65535 ||
			!(data->blocks[k] = h2_cache_at(cache, address, h2_row_sizes[k]*data->counts[k])))
			return FALSE;
	}
	return TRUE;
}

static boolean h2_surface_data_read(struct h2_cache *cache, unsigned long bsp, struct h2_surface_data *data)
{
	unsigned long collision;
	long count;
	if (bsp > 0xffffffdf || !h2_cache_block(cache, bsp+0x14, 64, &count, &collision) ||
		count != 1 || collision > 0xffffffbf)
		return FALSE;
	return h2_collision_read(cache,collision,data);
}

static boolean h2_point_valid(real_point3d p)
{
	return p.x > -32768 && p.x < 32768 && p.y > -32768 && p.y < 32768 && p.z > -32768 && p.z < 32768;
}

#include "h2_view.h"
static real_point3d h2_place_point(const struct h2_placement *m, real_point3d local)
{
	real_point3d result;
	for (int k=0; k<3; k++)
		result.n[k] = m->translation[k]+m->scale*(local.x*m->axis[0][k]+
			local.y*m->axis[1][k]+local.z*m->axis[2][k]);
	return result;
}

static boolean h2_surface_append(real extent, const struct h2_placement *m, const struct h2_surface_data *data, real_point3d origin,
	real height, real radius, struct collision_feature_list *features)
{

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
			if (m) p = h2_place_point(m,p);
			points[n++] = p;
			/* Retain faces spanning the swept capsule envelope. */
			outside &= (p.x < origin.x-extent) | ((p.x > origin.x+extent)<<1) |
				((p.y < origin.y-extent)<<2) | ((p.y > origin.y+extent)<<3) |
				((p.z < origin.z-extent)<<4) | ((p.z > origin.z+height+extent)<<5);
			edge = h2_halfword(e+4+2*side);
		} while (edge != first);
		if (n < 3) return FALSE;
		if (outside) continue;
		if (m)
		{
			real_vector3d local = plane.n;
			plane.d *= m->scale;
			for (int k=0; k<3; k++)
			{
				plane.n.n[k] = local.i*m->axis[0][k]+local.j*m->axis[1][k]+local.k*m->axis[2][k];
				plane.d += plane.n.n[k]*m->translation[k];
			}
		}
		collision_features_from_polygon(n, points, &plane, height, radius, NONE, m ? 65536L+i : i,
			surface[4]&15, 0xff, NONE, features);
		for (int k=0; k<NUMBER_OF_COLLISION_FEATURE_TYPES; k++)
			if (features->count[k] >= MAXIMUM_COLLISION_FEATURES_PER_TEST) return FALSE;
	}
	return TRUE;
}

static boolean h2_surface_collect(const struct h2_surface_data *data, real_point3d origin,
	real height, real radius, struct collision_feature_list *features)
{
	memset(features->count,0,sizeof(features->count));
	return h2_surface_append(2.f,NULL,data,origin,height,radius,features);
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

struct h2_collision_group
{
	struct h2_collision_group *next;
	struct h2_surface_data data;
	unsigned count;
	struct h2_placed_bounds
	{
		struct h2_placement transform;
		real_point3d center;
		real radius;
	} copies[];
};

/* Keep this player's contacts local to the native preview. No map pointer
 * or tag handle survives the cache close, and no CE datum is allocated. */
static struct
{
	struct h2_surface_data surfaces;
	byte *storage;
	struct h2_collision_group *groups;
	unsigned long group_bytes;
	real_point3d spawn, position;
	real velocity, height, radius, eye, jump, floor_k;
	boolean grounded;
	unsigned equipped, trigger_down;
	struct h2_flight
	{
		struct h2_ballistics shot;
		real_point3d position;
		real_vector3d direction;
		real distance, fall;
		unsigned life, incoming;
	} flights[32];
} h2_walk;

/* Keep the decoded world and placement collision across rounds. */
void h2_view_restart(void)
{
	h2_walk.position=h2_walk.spawn;
	h2_walk.velocity=0;
	h2_walk.grounded=FALSE;
	h2_walk.equipped=h2_walk.trigger_down=0;
	memset(h2_walk.flights,0,sizeof(h2_walk.flights));
}

void h2_view_leave(void)
{
	while (h2_walk.groups)
	{
		struct h2_collision_group *g = h2_walk.groups;
		h2_walk.groups = g->next;
		(free)(g);
	}
	if (h2_walk.storage) (free)(h2_walk.storage);
	memset(&h2_walk,0,sizeof(h2_walk));
}

int h2_view_spawn(struct h2_cache *cache, unsigned long bsp, float camera[4])
{
	struct h2_cache_tag tag;
	struct h2_surface_data data = {0};
	unsigned long bytes = 0;
	long index = h2_cache_tag_find(cache,'bipd',"objects\\characters\\masterchief\\masterchief_mp");
	const byte *body;
	h2_view_leave();
	if (index == NONE || !h2_cache_tag_get(cache,index,&tag) || tag.size<0x2bc ||
		!(body=h2_cache_at(cache,tag.address,0x2bc))) return 0;
	h2_walk.radius = h2_motion_read(body,0x270);
	h2_walk.height = h2_motion_read(body,0x268)-2*h2_walk.radius;
	h2_walk.eye = h2_motion_read(body,0x218);
	h2_walk.jump = h2_motion_read(body,0x1f8)/TICKS_PER_SECOND;
	h2_walk.floor_k = h2_motion_read(body,0x2b8);
	if (!(h2_walk.radius>.05f && h2_walk.radius<.5f && h2_walk.height>0 && h2_walk.height<2 &&
		h2_walk.eye>.1f && h2_walk.eye<2 && h2_walk.jump>0 && h2_walk.jump<.4f &&
		h2_walk.floor_k>0 && h2_walk.floor_k<=1)) return 0;
	memcpy(&h2_walk.spawn,camera,12);
	h2_walk.spawn.z += h2_walk.radius;
	if (!h2_point_valid(h2_walk.spawn) || !h2_surface_data_read(cache,bsp,&data)) return 0;
	for (int k=1; k<8; k++) bytes += data.counts[k]*h2_row_sizes[k];
	/* Renderer lifetime is independent of the map debug heap. */
	h2_walk.storage = (malloc)(bytes);
	if (!h2_walk.storage) return 0;
	h2_walk.surfaces = data;
	bytes = 0;
	for (int j=1; j<8; j++)
	{
		unsigned long size = data.counts[j]*h2_row_sizes[j];
		if (!size) continue;
		memcpy(h2_walk.storage+bytes,data.blocks[j],size);
		h2_walk.surfaces.blocks[j] = h2_walk.storage+bytes;
		bytes += size;
	}
	h2_walk.position = h2_walk.spawn;
	camera[2] += h2_walk.eye;
	return 1;
}

int h2_view_collision(struct h2_cache *cache, unsigned long collision, const struct h2_placement *items, unsigned count)
{
	struct h2_surface_data data = {0};
	struct h2_collision_group *g;
	unsigned long bytes = sizeof(*g)+count*sizeof(g->copies[0]);
	if (!h2_cache_read32(cache,collision+40)) return 1;
	if (!h2_collision_read(cache,collision,&data)) return 0;
	for (int k=1; k<8; k++) bytes += data.counts[k]*h2_row_sizes[k];
	if (bytes>32*1024*1024-h2_walk.group_bytes) return 0;
	real radius2 = 0;
	for (long v=0; v<data.counts[7]; v++)
	{
		real_point3d p;
		memcpy(&p,data.blocks[7]+16*v,12);
		if (!h2_point_valid(p)) return 0;
		real r2 = p.x*p.x+p.y*p.y+p.z*p.z;
		if (r2>radius2) radius2 = r2;
	}
	g = (malloc)(bytes);
	if (!g) return 0;
	g->next = h2_walk.groups;
	h2_walk.groups = g;
	h2_walk.group_bytes += bytes;
	g->data = data;
	g->count = count;
	byte *storage = (byte *)(g->copies+count);
	for (int j=1; j<8; j++)
	{
		unsigned long size = data.counts[j]*h2_row_sizes[j];
		if (!size) continue;
		memcpy(storage,data.blocks[j],size);
		g->data.blocks[j] = storage;
		storage += size;
	}
	for (unsigned i=0; i<count; i++)
	{
		g->copies[i].transform = items[i];
		memcpy(&g->copies[i].center,items[i].translation,12);
		g->copies[i].radius = sqrtf(radius2)*items[i].scale;
	}
	return 1;
}

static int h2_swept_features(real_point3d position, real extent, real height, real radius,
	struct collision_feature_list *features)
{
	memset(features->count,0,sizeof(features->count));
	if (!h2_walk.storage || !h2_surface_append(extent,NULL,&h2_walk.surfaces,position,
		height,radius,features)) return 0;
	for (struct h2_collision_group *g=h2_walk.groups; g; g=g->next)
		for (unsigned j=0; j<g->count; j++)
		{
			const struct h2_placed_bounds *bounds = &g->copies[j];
			if (distance3d(&bounds->center,&position) > bounds->radius+height+extent) continue;
			if (!h2_surface_append(extent,&bounds->transform,&g->data,position,
				height,radius,features)) return 0;
		}
	return 1;
}

static int h2_capsule_move(real_point3d position, real_vector3d velocity, real_point3d *result, real *fall)
{
	struct collision_feature_list features;
	struct collision_plane contacts[16];
	real_point3d next;
	real_vector3d clipped;
	int grounded=0;
	real extent = h2_walk.radius+sqrtf(dot_product3d(&velocity,&velocity))+.001f;
	if (!h2_swept_features(position,extent,h2_walk.height,h2_walk.radius,&features)) return 0;
	int hits = collision_move_point(&position,&velocity,&features,&next,&clipped,16,contacts);
	if (!h2_point_valid(next)) return 0;
	int placed_wall = 0;
	for (int i=0; i<hits; i++)
	{
		if (contacts[i].surface_index>=65536 && fabsf(contacts[i].plane.n.k)<.1f)
			placed_wall = 4;
		if (contacts[i].plane.n.k>=h2_walk.floor_k) grounded = 1;
	}
	*result=next;
	*fall=grounded ? 0 : clipped.k;
	return placed_wall | (grounded ? 2 : 1);
}

int h2_view_step(float camera[4], float forward, float strafe, int jump)
{
	real_vector3d velocity;
	real x = cosf(camera[3]), y = sinf(camera[3]);
	velocity.i = x*forward+y*strafe;
	velocity.j = y*forward-x*strafe;
	velocity.k = (jump && h2_walk.grounded ? h2_walk.jump : h2_walk.velocity)-h2_motion_gravity();
	int state=h2_capsule_move(h2_walk.position,velocity,&h2_walk.position,&h2_walk.velocity);
	if (!state) return 0;
	h2_walk.grounded=(state&2)!=0;
	memcpy(camera,&h2_walk.position,12);
	camera[2] += h2_walk.eye-h2_walk.radius;
	return state;
}

/* Local drill movement. Retain a fixed lateral axis even when the player
 * circles the target. Turn back at a wall or before walking off a ledge. */
int h2_view_strafe(struct h2_target *target, float step)
{
	real_point3d base,next;
	real_vector3d velocity;
	real dx=h2_walk.position.x-target->position[0], dy=h2_walk.position.y-target->position[1];
	if (!target->direction)
	{
		real length=sqrtf(dx*dx+dy*dy);
		if (length<.001f) return 0;
		target->direction=1;
		target->across[0]=-dy/length;
		target->across[1]=dx/length;
		memcpy(target->home,target->position,12);
	}
	memcpy(&base,target->position,12);
	base.z+=h2_walk.radius;
	real offset=(base.x-target->home[0])*target->across[0]+(base.y-target->home[1])*target->across[1];
	if (offset*target->direction>=.6f) target->direction=-target->direction;
	velocity.i=step*target->direction*target->across[0];
	velocity.j=step*target->direction*target->across[1];
	velocity.k=target->velocity-h2_motion_gravity();
	real fall;
	int state=h2_capsule_move(base,velocity,&next,&fall);
	if (!state) return 0;
	if (next.z<h2_walk.radius+target->home[2]-.10f ||
		(step>0 && (next.x-base.x)*velocity.i+(next.y-base.y)*velocity.j<.25f*step*step))
	{
		target->direction=-target->direction;
		target->velocity=0;
		return 1;
	}
	target->position[0]=next.x;
	target->position[1]=next.y;
	target->position[2]=next.z-h2_walk.radius;
	target->velocity=fall;
	target->yaw=atan2f(h2_walk.position.y-next.y,h2_walk.position.x-next.x);
	return 1;
}

/* Slot zero means empty. A grounded swap moves the old instance back to
 * the base of the player capsule without creating a second weapon. */
unsigned h2_view_use(struct h2_weapon_spawn *weapons, const unsigned char *available, unsigned count,
	int take, int drop)
{
	unsigned choice=0;
	real best=.6f*.6f;
	if (!h2_walk.storage || !weapons || !available || count>256 || h2_walk.equipped>count) return 0;
	if ((!take && !drop) || !h2_walk.grounded) return h2_walk.equipped;
	real floor_z=h2_walk.position.z-h2_walk.radius;
	if (take)
		for (unsigned i=0; i<count; i++)
		{
			const float *v=weapons[i].position;
			real x=v[0]-h2_walk.position.x, y=v[1]-h2_walk.position.y, z=v[2]-floor_z;
			real d=x*x+y*y;
			if (available[i] && i+1!=h2_walk.equipped && d<best && z>=-.1f && z<=h2_walk.eye)
			{
				choice=i+1;
				best=d;
			}
		}
	if (!choice && !drop) return h2_walk.equipped;
	if (h2_walk.equipped)
	{
		weapons[h2_walk.equipped-1].reload_ticks=0;
		weapons[h2_walk.equipped-1].remaining=0;
		float *v=weapons[h2_walk.equipped-1].position;
		v[0]=h2_walk.position.x;
		v[1]=h2_walk.position.y;
		v[2]=floor_z+.04f;
	}
	h2_walk.equipped=choice;
	return choice;
}

/* ChupathingyCE/chupathingyce h2_projectiles.c, Milenko
 * 84a727dddc93e0c35d19b35061e83e41ff57f16c, GPL-3.0-or-later.
 * Interpolate by distance along the acceleration interval, then integrate
 * the average speed over the tick. No target guidance in free flight. */
static real h2_flight_speed(const struct h2_ballistics *s, real distance)
{
	real t=s->upper>s->lower ? (distance-s->lower)/(s->upper-s->lower) : (distance>=s->lower);
	return (s->initial+(s->final-s->initial)*PIN(t,0.f,1.f))/TICKS_PER_SECOND;
}

/* Add the target capsule to the same nearest-contact query as the BSP
 * and placed meshes. An earlier wall must win even within one substep. */
static int h2_target_features(struct collision_feature_list *features, const struct h2_target *target)
{
	int n=features->count[_collision_feature_sphere];
	int c=features->count[_collision_feature_cylinder];
	if (n+2>MAXIMUM_COLLISION_FEATURES_PER_TEST || c>=MAXIMUM_COLLISION_FEATURES_PER_TEST) return 0;
	struct collision_cylinder *torso=&features->cylinders[c];
	memset(torso,0,sizeof(*torso));
	torso->object_index=1;
	memcpy(&torso->base,target->position,12);
	torso->base.z+=h2_walk.radius;
	torso->width=h2_walk.radius;
	torso->height.k=h2_walk.height;
	for (int j=0; j<2; j++)
	{
		struct collision_sphere *cap=&features->spheres[n+j];
		memset(cap,0,sizeof(*cap));
		cap->object_index=1;
		cap->center=torso->base;
		cap->center.z+=j*h2_walk.height;
		cap->radius=h2_walk.radius;
	}
	features->count[_collision_feature_sphere]+=2;
	features->count[_collision_feature_cylinder]++;
	return 1;
}

static int h2_flight_tick(struct h2_flight *f, struct h2_target *target, struct h2_fire_events *events)
{
	struct collision_feature_list features;
	struct collision_plane hit;
	real speed=h2_flight_speed(&f->shot,f->distance);
	real step=.5f*(speed+h2_flight_speed(&f->shot,f->distance+speed));
	real_vector3d delta;
	if (step<=0) return 0;
	scale_vector3d(&f->direction,step,&delta);
	f->fall+=f->shot.gravity*h2_motion_gravity();
	delta.k-=f->fall;
	real length=sqrtf(dot_product3d(&delta,&delta));
	if (!(length>0)) return 0;
	if (length>f->shot.range-f->distance)
	{
		scale_vector3d(&delta,(f->shot.range-f->distance)/length,&delta);
		length=f->shot.range-f->distance;
	}
	/* Limit the feature search radius even on high-speed rifle shots. */
	int pieces=1+(int)(length*2);
	scale_vector3d(&delta,1.f/pieces,&delta);
	for (int i=0; i<pieces; i++)
	{
		if (!h2_swept_features(f->position,length/pieces+.002f,0,.001f,&features))
		{
			events->invalid++;
			return 0;
		}
		if (target && target->body>0 && !h2_target_features(&features,target))
		{
			events->invalid++;
			return 0;
		}
		if (collision_features_test_vector(&features,&f->position,&delta,&hit))
		{
			if (target && hit.object_index==1 && f->shot.damage>0)
			{
				/* Convert shield overflow back to raw damage before applying
				 * body armor. A zero modifier makes a live shield immune. */
				real raw=f->shot.damage;
				if (target->shield>0)
				{
					real scaled=raw*f->shot.shield_scale;
					raw=scaled>target->shield ? (scaled-target->shield)/f->shot.shield_scale : 0.f;
					target->shield=MAX(0.f,target->shield-scaled);
				}
				target->body=MAX(0.f,target->body-raw*f->shot.body_scale);
				target->stunned=(unsigned)(target->delay*TICKS_PER_SECOND+.99999f);
				events->strikes++;
			}
			memcpy(events->contact,&hit.point,12);
			events->impacts++;
			return 0;
		}
		f->position.x+=delta.i;
		f->position.y+=delta.j;
		f->position.z+=delta.k;
	}
	f->distance+=length;
	return f->distance<f->shot.range && --f->life;
}

static void h2_shield_tick(struct h2_target *target)
{
	if (target && target->body>0)
	{
		if (target->stunned) --target->stunned;
		else if (target->recharge>0)
			target->shield=MIN(target->maximum,target->shield+target->maximum/(TICKS_PER_SECOND*target->recharge));
	}
}

static void h2_trigger_tick(struct h2_weapon_spawn *w, real_point3d origin, float yaw, float pitch,
	int trigger, int pressed, int reload, int incoming, struct h2_fire_events *events)
{
	if (w && w->capacity)
	{
		if (w->cooldown>0) w->cooldown-=1;
		if (w->reload_wait) --w->reload_wait;
		if (w->reload_ticks)
		{
			if (!--w->reload_ticks)
			{
				unsigned amount=w->capacity-w->loaded;
				if (amount>w->reserve) amount=w->reserve;
				w->reserve-=amount;
				w->loaded+=amount;
				if (!incoming) events->reloaded=amount;
			}
		}
		else if (!w->remaining && !w->reload_wait && (reload || w->loaded<w->cost) && w->reserve && w->loaded<w->capacity)
			w->reload_ticks=(unsigned)(w->reload_seconds*TICKS_PER_SECOND+.99999f);
		else if ((w->remaining || (w->latched ? pressed : trigger)) && w->loaded>=w->cost && w->cooldown<=0)
		{
			for (unsigned n=0; n<32; n++)
			{
				struct h2_flight *f=&h2_walk.flights[n];
				if (f->life) continue;
				f->shot=w->shot;
				f->position=origin;
				f->incoming=incoming;
				f->position.z+=h2_walk.eye-h2_walk.radius;
				f->direction.i=cosf(yaw)*cosf(pitch);
				f->direction.j=sinf(yaw)*cosf(pitch);
				f->direction.k=sinf(pitch);
				f->distance=f->fall=0;
				f->life=30*TICKS_PER_SECOND;
				w->loaded-=w->cost;
				if (!w->remaining) w->remaining=w->burst;
				--w->remaining;
				if (w->loaded<w->cost) w->remaining=0;
				/* Retail burst reload delay, h2_burst.c 05c894f7c5. */
				if (w->burst>1) w->reload_wait=13;
				if (!w->remaining && w->burst>1 && w->recovery>0)
					w->cooldown=TICKS_PER_SECOND*w->recovery;
				else w->cooldown+=TICKS_PER_SECOND/w->rate;
				if (incoming) events->incoming=1;
				else events->fired=1;
				break;
			}
		}
	}
}

/* Local practice uses an independent magazine and the same authored barrel
 * as the player's pickup. Acquire only with a clear line to the player. */
static int h2_line_clear(real_point3d from, real_vector3d delta)
{
	struct collision_feature_list features;
	struct collision_plane hit;
	real length=sqrtf(dot_product3d(&delta,&delta));
	int count=1+(int)(length*2);
	scale_vector3d(&delta,1.f/count,&delta);
	for (int n=0; n<count; n++)
	{
		if (!h2_swept_features(from,length/count+.002f,0,.001f,&features) ||
			collision_features_test_vector(&features,&from,&delta,&hit)) return 0;
		from.x+=delta.i;
		from.y+=delta.j;
		from.z+=delta.k;
	}
	return 1;
}

static void h2_return_fire(struct h2_duel *duel, struct h2_target *target, struct h2_fire_events *events)
{
	real_point3d origin;
	memcpy(&origin,target->position,12);
	origin.z+=h2_walk.radius;
	real_point3d eye=origin;
	eye.z+=h2_walk.eye-h2_walk.radius;
	real_vector3d delta;
	delta.i=h2_walk.position.x-eye.x;
	delta.j=h2_walk.position.y-eye.y;
	delta.k=h2_walk.position.z+.5f*h2_walk.height-eye.z;
	real horizontal=sqrtf(delta.i*delta.i+delta.j*delta.j);
	duel->pitch=atan2f(delta.k,horizontal);
	int fire=0;
	if (duel->reaction) --duel->reaction;
	else if (horizontal<duel->rifle.shot.range && h2_line_clear(eye,delta))
	{
		fire=1;
		duel->reaction=44;
	}
	else duel->reaction=5;
	h2_trigger_tick(&duel->rifle,origin,target->yaw,duel->pitch,fire,fire,0,1,events);
}

void h2_view_fire(struct h2_duel *duel, struct h2_target *target, struct h2_weapon_spawn *weapons,
	float yaw, float pitch, int trigger, int reload, struct h2_fire_events *events)
{
	memset(events,0,sizeof(*events));
	h2_shield_tick(target);
	struct h2_weapon_spawn *w=h2_walk.equipped ? &weapons[h2_walk.equipped-1] : NULL;
	int pressed=trigger && !h2_walk.trigger_down;
	h2_walk.trigger_down=trigger;
	h2_trigger_tick(w,h2_walk.position,yaw,pitch,trigger,pressed,reload,0,events);
	if (duel && target)
	{
		if (!duel->active && w && w->shot.damage>0)
		{
			duel->active=1;
			duel->slot=h2_walk.equipped;
			duel->rifle=*w;
			duel->rifle.cooldown=0;
			duel->rifle.remaining=duel->rifle.reload_ticks=duel->rifle.reload_wait=0;
			duel->reaction=TICKS_PER_SECOND+10;
		}
		memcpy(duel->player.position,&h2_walk.position,12);
		duel->player.position[2]-=h2_walk.radius;
		h2_shield_tick(&duel->player);
		if (duel->active && target->body>0 && duel->player.body>0)
			h2_return_fire(duel,target,events);
	}
	for (unsigned i=0; i<32; i++)
	{
		struct h2_flight *flight=&h2_walk.flights[i];
		if (!flight->life) continue;
		if (flight->incoming)
		{
			struct h2_fire_events other={0};
			if (!duel || !h2_flight_tick(flight,&duel->player,&other)) flight->life=0;
			events->hit_player+=other.strikes;
			events->invalid+=other.invalid;
		}
		else if (!h2_flight_tick(flight,target,events)) flight->life=0;
	}
}
