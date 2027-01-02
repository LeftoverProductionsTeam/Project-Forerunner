/* Native Halo 2 view. All buffers are borrowed until the callback returns. */
#ifndef FORERUNNER_H2_VIEW_H
#define FORERUNNER_H2_VIEW_H
struct h2_placement
{
	float axis[3][3], translation[3], scale;
	long light;
};
struct h2_ballistics
{
	float initial, final, lower, upper, gravity, range, damage, shield_scale, body_scale;
};
struct h2_weapon_spawn
{
	struct h2_ballistics shot;
	float rate, reload_seconds, cooldown, recovery;
	unsigned burst, remaining, latched, reload_wait;
	unsigned capacity, loaded, reserve, cost, reload_ticks;
	float position[3], rotation[3];
	long definition, scenario_index;
};
struct h2_target
{
	float prt[16];
	float position[3], yaw;
	float body, shield, maximum, recharge, delay;
	unsigned stunned;
	float home[3], across[2], velocity;
	int direction;
};
struct h2_view_material
{
	long detail_tag, secondary_tag;
	float base_scale[2], detail_scale[2], secondary_scale[2];
	int blended;
	float primary[3];
	int masked;
	long bump_tag;
	float bump_scale[2], specular[4];
};
struct h2_view_skin
{
	const unsigned char *map;
	unsigned size;
	int rigid;
};
struct h2_view_rig;
struct h3_spartan;
struct h2_view_sink
{
	int (*replacement)(struct h2_view_rig *rig, const struct h2_view_sink *sink);
	int (*target)(const struct h2_target *target, struct h2_view_rig *rig);
	int (*weapons)(const struct h2_weapon_spawn *items, unsigned count, const char *name);
	int (*placements)(const struct h2_placement *items, unsigned count);
	int (*texture)(long bitmap, unsigned width, unsigned height, const unsigned char *bgra);
	int (*triangles)(long bitmap, unsigned count, const unsigned char *indices,
		const unsigned char *xyz, const unsigned char *uv, const unsigned char *light_uv, long light, const float *bounds, unsigned stride, const struct h2_view_material *material, const struct h2_view_skin *skin);
};
struct h2_cache;
struct h2_view_rig *h2_view_rig_make(struct h2_cache *cache, unsigned long model, long graph);
int h2_view_rig_submit(struct h2_view_rig *, const struct h2_view_sink *);
int h3_spartan_submit(struct h3_spartan *, const struct h2_view_sink *);
void h2_view_rig_free(struct h2_view_rig *rig);
int h2_view_rig_sample(struct h2_view_rig *rig, int lateral, int tick);
int h2_view_rig_weapon(struct h2_view_rig *rig, float rows[3][4]);
void h2_view_rig_transform(struct h2_view_rig *rig, const float *point, const unsigned char *weights, float *out);
int h2_view_spawn(struct h2_cache *cache, unsigned long bsp, float eye_yaw[4]);
int h2_view_collision(struct h2_cache *cache, unsigned long collision, const struct h2_placement *items, unsigned count);
int h2_view_strafe(struct h2_target *target, float step);
int h2_view_step(float eye_yaw[4], float forward, float strafe, int jump);
unsigned h2_view_use(struct h2_weapon_spawn *weapons, const unsigned char *available, unsigned count,
	int take, int drop);
struct h2_duel
{
	struct h2_target player;
	struct h2_weapon_spawn rifle;
	unsigned slot, reaction, active;
	float pitch;
};
struct h2_fire_events
{
	unsigned fired, impacts, reloaded, invalid, strikes, incoming, hit_player;
	float contact[3];
};
void h2_view_fire(struct h2_duel *duel, struct h2_target *target, struct h2_weapon_spawn *weapons, float yaw, float pitch, int trigger,
	int reload, struct h2_fire_events *events);
void h2_view_restart(void);
void h2_view_leave(void);
int h2_view_load(const char *name, int practice_requested, float eye_yaw[4], const struct h2_view_sink *sink);
#endif
