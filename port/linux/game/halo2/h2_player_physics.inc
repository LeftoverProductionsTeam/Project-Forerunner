/* GPL-3.0-or-later. Adapted from https://github.com/ChupathingyCE/chupathingyce
 * Milenko 86ae9ae7d540e492dc6249059a7207026ff2d6fe (#3052), h2_player_physics.c
 * BirchWoodGod f8265a563fad02f6bc78d92fd7433265883630d0 (#3017), h2_biped.c
 * Source snapshot 245c9bff3cee5126653f16de5f2b6330d070bbf7.
 * Forerunner binds the retail tag values to a local human's movement only.
 * Never change the global CE gravity, AI, vehicles or network simulation. */
#include "h2_cache.h"
#include "../../src/port_config.h"
#include "../../src/steam_workshop.h"
#include "networking/network_game_globals.h"
#include <stdlib.h>
#include <string.h>

static struct
{
	real standing, crouching, radius;
	real jump, downhill, uphill, normal, down0, down1, up0, up1;
} h2_motion;

static real h2_motion_read(const byte *tag, int offset)
{
	real value;
	memcpy(&value, tag + offset, sizeof(value));
	return value;
}

static boolean h2_motion_local(void)
{
	/* Split screen runs an in-process server with remote admission disabled. */
	return game_connection() == _game_connection_local ||
		(game_connection() == _game_connection_network_server && network_game_is_splitscreen_local() &&
		 network_game_port_hosting_local());
}

static real h2_motion_gravity(void)
{
	return 4.1712594f / (TICKS_PER_SECOND * TICKS_PER_SECOND);
}

#include "h2_surface_motion.inc"

static void h2_motion_load(void)
{
	const char *maps = getenv("FORERUNNER_H2_MOVEMENT_MAPS");
	char reason[H2_CACHE_WHY_SIZE] = {0};
	struct h2_cache_tag tag;
	struct h2_cache *cache;
	long index;
	const byte *data;
	extern void platform_log(const char *, ...);

	memset(&h2_motion, 0, sizeof(h2_motion));
	if (!h2_motion_local() || game_time_menu_scene() || !config_boolean("game.h2_spartan_motion"))
		return;
	char directory[H2_CACHE_NAME_SIZE], installed[H2_CACHE_NAME_SIZE];
	if (!maps || !*maps)
	{
		if (!steam_workshop_mcc_folder("halo2/h2_maps_win64_dx11", installed, sizeof(installed)))
		{
			platform_log("H2 movement: install MCC Halo 2 to use the Spartan biped");
			return;
		}
		maps = installed;
	}
	size_t length = strlen(maps);
	if (length + sizeof("/single_player_shared.map") > sizeof(directory))
		return;
	memcpy(directory, maps, length);
	if (directory[length - 1] != '/' && directory[length - 1] != '\\')
		directory[length++] = '/';
	directory[length] = 0;
	cache = h2_cache_open_own(directory, "lockout", reason, sizeof(reason));
	if (!cache)
	{
		platform_log("H2 movement: cannot open Lockout (%s)", reason);
		return;
	}
	index = h2_cache_tag_find(cache, 'bipd', "objects\\characters\\masterchief\\masterchief_mp");
	if (index != NONE && h2_cache_tag_get(cache, index, &tag) && tag.size >= 0x2cc &&
		(data = h2_cache_at(cache, tag.address, 0x2cc)) != NULL)
	{
		real jump = h2_motion_read(data, 0x1f8);
		/* BirchWoodGod's bipd physics block at 0x264. Heights include both caps. */
		real standing = h2_motion_read(data, 0x268);
		real crouching = h2_motion_read(data, 0x26c);
		real radius = h2_motion_read(data, 0x270);
		if (radius > .05f && radius < .5f && crouching > 2*radius &&
			crouching <= standing && standing < 2.f)
		{
			h2_motion.standing = standing;
			h2_motion.crouching = crouching;
			h2_motion.radius = radius;
			platform_log("H2 movement: capsule standing %.5f crouching %.5f radius %.5f", standing, crouching, radius);
		}
		h2_motion.downhill = h2_motion_read(data, 0x2b0);
		h2_motion.uphill = h2_motion_read(data, 0x2b4);
		h2_motion.normal = h2_motion_read(data, 0x2b8);
		h2_motion.down0 = h2_motion_read(data, 0x2bc);
		h2_motion.down1 = h2_motion_read(data, 0x2c0);
		h2_motion.up0 = h2_motion_read(data, 0x2c4);
		h2_motion.up1 = h2_motion_read(data, 0x2c8);
		if (jump > 0.5f && jump < 10.0f && h2_motion.normal > 0 && h2_motion.normal <= 1 &&
			h2_motion.downhill >= 0 && h2_motion.downhill <= 4 && h2_motion.uphill >= 0 && h2_motion.uphill <= 4 &&
			h2_motion.down0 >= -1 && h2_motion.down0 <= 1 && h2_motion.down1 >= -1 && h2_motion.down1 <= 1 &&
			h2_motion.up0 >= -1 && h2_motion.up0 <= 1 && h2_motion.up1 >= -1 && h2_motion.up1 <= 1)
			h2_motion.jump = jump / TICKS_PER_SECOND;
		platform_log("H2 movement: Lockout bipd %ld jump %.5f normal %.5f downhill %.5f uphill %.5f",
			index, h2_motion.jump, h2_motion.normal, h2_motion.downhill, h2_motion.uphill);
	}
	else
		platform_log("H2 movement: no readable Spartan biped");
	if (h2_motion.jump && h2_motion.radius && getenv("FORERUNNER_H2_CONTACTS") && !strcmp(getenv("FORERUNNER_H2_CONTACTS"), "1"))
		h2_surface_probe(cache);
	h2_cache_close(cache);
}

static boolean h2_motion_active(long index)
{
	return h2_motion.jump > 0 && index != NONE && h2_motion_local() &&
		unit_get(index)->unit.player_index != NONE;
}

/* (bipeds.c, a walking biped's move, when it met no ground) Halo 2 keeps a
walking character on the ground it runs over: across a rise, or along a
rock's steep face, its feet stay down and it walks on. Halo CE's move leaves
the ground at every rise it runs up and over and whenever all it touches is
too steep to stand on - a biped on a Halo 2 level's rolling ground
(Coagulation's) went airborne for a few ticks at each one, its legs in the
airborne pose, then back in the run from its first frame, again and again.
So on a Halo 2 level a biped that was on the ground and met none it can stand
on is moved down onto such ground within its tick's horizontal move
(1.0f), if there is any, and its velocity off that ground taken
away: TRUE, that ground added after the collisions. Not off a ledge (no
ground that near), not once it jumps or is thrown (airborne already).
HALO_H2_GROUND_HOLD=0: as Halo CE */
static boolean h2_player_physics_ground_hold(
	short structure_bsp,
	long biped_index,
	boolean walking,
	unsigned long collision_flags,
	real height,
	real width,
	real minimum_normal_k,
	real_point3d *position,
	real_vector3d *velocity,
	struct collision_plane *collisions,
	short collision_count)
{
	static int enabled = -1;
	struct collision_plane found[4];
	real_point3d down_position;
	real_vector3d down, down_velocity;
	real reach, away;
	short count, i, best = NONE;

	if (enabled < 0)
		enabled = !(getenv("HALO_H2_GROUND_HOLD") && !atoi(getenv("HALO_H2_GROUND_HOLD")));
	if (collision_count >= 16 || !enabled || !walking)
		return FALSE;
	/* (ground met this tick: as Halo CE) */
	for (i = 0; i < collision_count; i++)
	{
		if (collisions[i].plane.n.k >= minimum_normal_k || TEST_FLAG(collisions[i].flags, 2))
			return FALSE;
	}
	reach = square_root(velocity->i * velocity->i + velocity->j * velocity->j) * 1.0f +
		MAX(velocity->k, 0.0f) + 0.01f;
	if (reach > 0.15f)
		reach = 0.15f;
	down.i = 0.0f;
	down.j = 0.0f;
	down.k = -reach;
	count = collision_move_bsp_pill(structure_bsp, collision_flags, position, &down, height, width, biped_index, &down_position, &down_velocity,
		NUMBEROF(found), found);
	for (i = 0; i < count; i++)
	{
		if (found[i].plane.n.k >= minimum_normal_k && (best == NONE || found[i].plane.n.k > found[best].plane.n.k))
			best = i;
	}
	if (best == NONE)
		return FALSE;
	*position = down_position;
	away = dot_product3d(&found[best].plane.n, velocity);
	if (away > 0.0f)
	{
		velocity->i -= found[best].plane.n.i * away;
		velocity->j -= found[best].plane.n.j * away;
		velocity->k -= found[best].plane.n.k * away;
	}
	collisions[collision_count] = found[best];
	return TRUE;
}
