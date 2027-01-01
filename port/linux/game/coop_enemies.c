/*
COOP_ENEMIES.C

Network co-op's extra enemies: Server Setup's EXTRA ENEMIES
(network.coop_enemies_mode). PER PLAYER (network.coop_enemies, a
percentage): for each player past the first, each squad of the players'
enemies that a level places (encounters.c's encounter_create) gets that
much of its count more; at 100%, two players meet twice the squad, four
players four times it, but no squad grows past COOP_ENEMIES_MAXIMUM_GROWTH
times its size (at 100%, 64 players made squads 64 times as large: more
than the ground round them, the clients' objects or the host's ticks could
take). STATIC MULTIPLIER (network.coop_enemies_multiplier):
each squad is that many times as large, for any number of players.

Extra enemies are placed in widening rings around the squad's starting
locations, on a spot on the same floor, reachable without passing through
a wall, crate or machine, with room to stand and nobody already there. A
starting location with no room left passes its enemy to the squad's next
one; if none has room, the enemy goes where extra enemies went before free
ground was looked for (rings around the starting location, whoever stands
there), so a squad still gets every enemy the setting asks for.

A squad a script loads into a dropship (vehicle_load_magic) can be larger
than the dropship's seats. The riders left without a seat are erased, and
kept: once the dropship's own riders get out (vehicle_unload, or any other
way), they are placed beside those riders, a few ticks apart, and drop and
fight as they do. A dropship gone first takes them with it.

Only the host runs the AI, so all of this is the host's.
*/

#include "cseries.h"
#include "cache/cache_files.h"
#include "ai/actor_placement.h"
#include "ai/actors.h"
#include "ai/actor_activation.h"
#include "ai/actor_definitions.h"
#include "ai/actor_types.h"
#include "ai/props.h"
#include "ai/ai_scenario_definitions.h"
#include "ai/encounters.h"
#include "game/game.h"
#include "game/game_engine.h"
#include "memory/crc.h"
#include "stubbs_mode.h"
#include "game/game_allegiance.h"
#include "game/players.h"
#include "game_modes.h"
#include "hs/hs.h"
#include "items/weapons.h"
#include "items/weapon_definitions.h"
#include "main/main.h"
#include "cutscene/cinematics.h"
#include "interface/hud_messaging.h"
#include "networking/network_game_globals.h"
#include "networking/network_game_manager.h"
#include "networking/network_server_manager.h"
#include "objects/objects.h"
#include "objects/object_types.h"
#include "devices/devices.h"
#include "physics/collisions.h"
#include "scenario/scenario.h"
#include "scenario/scenario_definitions.h"
#include "tag_files/tag_groups.h"
#include "units/units.h"
#include "units/vehicles.h"
#include "units/vehicle_definitions.h"
#include "cutscene/recorded_animations.h"
#include "cutscene/recorded_animation_definitions.h"
#include "units/bipeds.h"
#include "units/biped_definitions.h"
#include "units/unit_definitions.h"

#include "coop_enemies.h"
#include "extraction.h"
#include "network_coop.h"
#include "network_distributed.h"

#include <math.h>
#include <string.h>
#include <stdio.h>

/* port_config.c's */
long config_integer(char const *name);
char const *config_string(char const *name);
int config_boolean(char const *name);
void platform_log(char const *format, ...);

/* ---------- constants */

enum
{
	/* the actors a level keeps for its own placements, which the extra
	enemies never take: as many as the Xbox's whole pool */
	COOP_ENEMIES_LEVEL_ACTORS = 256,
	/* EXTRA ENEMIES' amounts, as Server Setup has them: 25 to 200% per
	player, or 2 to 32 times (none is its NONE) */
	COOP_ENEMIES_MINIMUM_PERCENT = 25,
	COOP_ENEMIES_MAXIMUM_PERCENT = 200,
	COOP_ENEMIES_MINIMUM_MULTIPLIER = 2,
	COOP_ENEMIES_MAXIMUM_MULTIPLIER = 32,
	/* the largest PER PLAYER makes a squad, in times its size */
	COOP_ENEMIES_MAXIMUM_GROWTH = 8,
	/* the rings tried around a starting location, the first holding
	SPREAD_PLACES_PER_RING places and each further one that many more */
	SPREAD_RINGS = 5,
	SPREAD_PLACES_PER_RING = 6,
	/* the rings coop_enemies_fallback_position tries, a place on each */
	FALLBACK_RINGS = 8,
	MAXIMUM_RIDING_VEHICLES = 32,
	MAXIMUM_SEATED_RIDERS = 16,
	MAXIMUM_KEPT_RIDERS = 512,
	MAXIMUM_WAITING_EXTRAS = MAXIMUM_ACTORS,
	WAITING_EXTRAS_TICKS = 15,
	/* a kept rider placed every this many ticks, as the seated ones
	jumped out */
	RIDER_RELEASE_TICKS = 4,
	FIREFIGHT_INITIAL_ENEMIES = 2,
	/* Faber's existing bounded tracked-enemy table. */
	FIREFIGHT_MAX_TRACKED_ENEMIES = 32,
};

/* (coop_enemies.h's count of the places on all the rings) */
typedef char coop_enemies_spread_spots_assert[
	COOP_ENEMIES_SPREAD_SPOTS == SPREAD_PLACES_PER_RING * SPREAD_RINGS * (SPREAD_RINGS + 1) / 2 ? 1 : -1];

/* distance between rings */
#define SPREAD_SPACING 0.8f
#define SPREAD_MARGIN 0.25f
#define FACING_VARIATION 0.35f
#define SPREAD_DEFAULT_RADIUS 0.3f
#define SPREAD_DEFAULT_HEIGHT 1.6f
#define SPREAD_STANDER_HEIGHT 1.5f
#define SPREAD_NEARBY 14.0f
#define FIRING_POSITION_REACH 10.0f
#define FIRING_POSITION_FLOOR_DIFFERENCE 1.0f
/* height above the floor at which the way to a spot is checked */
#define SPREAD_STEP_HEIGHT 0.6f
/* how far a spot's floor may be above or below the starting location's:
a step, not a ledge */
#define SPREAD_FLOOR_DIFFERENCE 0.5f
/* room a spot needs above its floor */
#define SPREAD_HEADROOM 1.6f
/* how close across the ground a spot may be to a biped already there
(about two bipeds' collision radius), and how far around it to look */
#define SPREAD_CLEARANCE 0.6f
#define SPREAD_SEARCH_RADIUS 1.0f
/* how far below a fallback place the ground is looked for */
#define FALLBACK_GROUND_DEPTH 2.0f
/* a kept rider's place beside a rider who got out, each a little apart */
#define RIDER_SPACING 0.5f

/* EXTRA ENEMIES' choices (network.coop_enemies_mode's values) */
enum
{
	_coop_enemies_none,
	_coop_enemies_per_player,
	_coop_enemies_multiplier,
};

/* ---------- structures */

/* a vehicle a script loaded riders into: its seated ones, and whether they
have begun to get out */
struct coop_riding_vehicle
{
	long vehicle_index;
	long seated_unit_indices[MAXIMUM_SEATED_RIDERS];
	short seat_indices[MAXIMUM_SEATED_RIDERS];
	short seated_count;
	boolean releasing;
	short released_count;
	long next_release_time;
};

/* The starting location is derived from the same squad and ordinal on retry. */
struct coop_waiting_extra
{
	long encounter_index;
	short squad_index;
	short extra_number;
};

/* A passenger without a seat waits for the seated passengers to exit. */
struct coop_kept_rider
{
	long vehicle_index;
	long variant_definition_index;
	long encounter_index;
	short squad_index;
	boolean extra;
};

/* ---------- globals */

static struct coop_enemy_state
{
	/* EXTRA ENEMIES, as the game began with it: its choice, and the amount
	of PER PLAYER (a percentage) and of STATIC MULTIPLIER */
	short mode;
	short percent;
	short multiplier;
	short local_service_scale;
	struct coop_riding_vehicle vehicles[MAXIMUM_RIDING_VEHICLES];
	short vehicle_count;
	struct coop_kept_rider riders[MAXIMUM_KEPT_RIDERS];
	short rider_count;
	short waiting_count;
	struct coop_waiting_extra waiting[MAXIMUM_WAITING_EXTRAS];
} coop_enemies;

/* Host checkpoint queue. Adapted from erin.cena, OpenH1/goath1
 * 91ee2090d7e40c8456dd149202e3cbc4668a7afa (AGPL-3.0-or-later). */
static struct coop_enemy_state saved_riders;
static boolean profile_riders_pending;
static long saved_rider_tick = NONE;

/* One host encounter, using existing campaign tags, navigation and co-op
replication. The actor creation and clear-all-wave progression are adapted from
SutlabSol's OpenCE-Faber e4ffe0fe9874870b4fca1fca76beb83514c793f4,
firefight_spawner.c:spawn_single_actor_at/track_enemy_unit,
firefight.c:firefight_update/firefight_notify_actor_or_unit_killed/
firefight_apply_tick_player_traits
and actors.c's Outbreak encounterless-child branch. The zero-limit survival
policy follows that pin's firefight_update/set_limit without importing its
separate sets/rounds engine.
(AGPL-3.0-or-later). No Faber ranks, menus or private network packet are needed. */
struct firefight_drop
{
	long ship, deadline, next_exit, retry_flight;
	short phase, inbound, outbound;
};

struct firefight_source
{
	long variant;
	short team;
	real facing;
	real_point3d origin;
};

static struct
{
	boolean enabled;
	boolean script_owner_checked, scripted_extras, require_airlift;
	boolean resupply;
	boolean gear, victory;
	short phase;
	long wave;
	long wave_limit;
	short waves_per_round, rounds_per_set;
	short initial_enemies;
	short wave_growth;
	short active_limit, spawn_interval, points_per_kill;
	short mix, origin_mode, leader_every, source_count, leader;
	struct firefight_source sources[FIREFIGHT_MAX_TRACKED_ENEMIES];
	struct firefight_source flood_starts[FIREFIGHT_MAX_TRACKED_ENEMIES];
	short queued, dispatched, retry_origin, flood_start_count;
	boolean spawn_blocked;
	struct firefight_drop drop[2];
	long next_spawn;
	long score;
	long deadline;
	short lives;
	short initial_lives;
	long respawn_players[HALO_PORT_MAXIMUM_NETWORK_PLAYERS];
	long wipe_deadline;
	short unit_count;
	long units[FIREFIGHT_MAX_TRACKED_ENEMIES];
	boolean killed[FIREFIGHT_MAX_TRACKED_ENEMIES];
	long last_damage_player[FIREFIGHT_MAX_TRACKED_ENEMIES];
	long variant;
	short team;
	real facing;
	boolean selection_valid;
	char actor_path[256];
	char spawn_encounter[TAG_STRING_LENGTH+1];
	long spawn_start;
	short spawn_bsp;
	char outcome[128];
	char last_status[128];
	long status_deadline;
	real_point3d origin;
} firefight;

/* ---------- private code */

static boolean coop_enemies_host(
	void)
{
	return game_connection() == _game_connection_network_server && network_coop_active();
}

boolean coop_enemies_firefight_active(void)
{
	return firefight.enabled && firefight.phase != 0 && coop_enemies_host();
}

boolean coop_enemies_firefight_result_ready(void)
{
	/* The result notice finishes before the director requests lobby return. */
	return coop_enemies_firefight_active() && firefight.phase == 5;
}

boolean coop_enemies_firefight_gear_active(void)
{
	return coop_enemies_firefight_active() && firefight.gear;
}

boolean coop_enemies_firefight_endless(void)
{
	return coop_enemies_firefight_active() && !firefight.wave_limit;
}

short coop_enemies_firefight_outcome(void)
{
	/* Only finite completion or authoritative evacuation sets this flag. Spawn failures,
	 * exhausted lives and other aborts also use phase 4, but never earn gear. */
	return !coop_enemies_firefight_active() || firefight.phase < 4 ? 0 : firefight.victory ? 1 : -1;
}

/* A spent life belongs to the dead player's full handle until a spawn succeeds.
The last life must still buy its respawn, even though the shared pool is zero. */
static boolean firefight_respawn_reserved(long player_index)
{
	long slot = DATUM_INDEX_TO_ABSOLUTE_INDEX(player_index);

	return VALID_INDEX(slot, NUMBEROF(firefight.respawn_players)) &&
		firefight.respawn_players[slot] == player_index;
}

boolean coop_enemies_firefight_can_spawn(long player_index)
{
	return !coop_enemies_firefight_active() || (firefight.phase < 4 &&
		(firefight.lives > 0 || firefight_respawn_reserved(player_index)));
}

static boolean firefight_respawn_pending(void)
{
	struct data_iterator iterator;
	struct player_datum *player;

	data_iterator_new(&iterator, player_data);
	while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
		if (!player->quit_out_of_game && firefight_respawn_reserved(iterator.datum_index))
			return TRUE;
	return FALSE;
}

/* Only terminal victory closes the spawn gate. Intermediate and endless
waves keep running while a teammate waits for their reserved life. */
static boolean firefight_wave_clear_ready(long now)
{
	if (firefight.phase != 3 || now < firefight.deadline)
		return FALSE;
	return !firefight.wave_limit || firefight.wave < firefight.wave_limit ||
		!firefight_respawn_pending();
}

/* Team-wipe respawns and defeat both include already paid-for respawns. Quit
players and recycled slots cannot keep the encounter alive with an old grant. */
boolean coop_enemies_firefight_out_of_lives(void)
{
	if (!coop_enemies_firefight_active())
		return FALSE;
	if (firefight.phase >= 4)
		return TRUE;
	if (firefight.lives > 0)
		return FALSE;
	return !firefight_respawn_pending();
}

static void firefight_notice(char const *text)
{
	if (firefight.phase >= 4)
		snprintf(firefight.outcome, sizeof(firefight.outcome), "%s", text);
	extraction_notice(text);
	platform_log("firefight: %s", text);
}

/* The same native gear reader as Extraction, at the actual wave-clear
   milestone before optional resupply. This is a report, not a stash award. */
static void firefight_equipment_reports(void)
{
	struct data_iterator iterator;
	struct player_datum *player;
	struct game_modes_inventory inventory;

	data_iterator_new(&iterator, player_data);
	while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
	{
		char text[128];

		if (!game_modes_inventory_capture(iterator.datum_index, &inventory))
			continue;
		snprintf(text, sizeof(text), "Firefight wave %ld equipment: %d weapons, %d frag, %d plasma.",
			firefight.wave, (int)inventory.weapon_count, (int)inventory.grenades[0], (int)inventory.grenades[1]);
		extraction_player_notice(iterator.datum_index, text);
	}
}

static void firefight_wake_unit(long unit_index, long actor_index, short team)
{
	struct actor_datum *actor = actor_get(actor_index);

	actor->meta.force_active = TRUE;
	actor->meta.dormant_desire = FALSE;
	if (!actor->meta.active)
		actor_set_active(actor_index, TRUE);
	if (actor->meta.active && actor->meta.dormant)
		actor_set_dormant(actor_index, FALSE);
	actor_set_team(actor_index, team);
	object_set_automatic_deactivation(unit_index, FALSE);
	actor_verify_activation(actor_index);
}

static boolean firefight_spawn_pending(struct unit_datum const *unit);

/* A casualty still seated in our aircraft needs its roster entry until
 * firefight_drop_tick releases it. The replacement may be a carrier child
 * or an ordinary reinforcement, even during the same tick. */
static boolean firefight_slot_available(short slot)
{
	struct unit_datum const *unit = object_try_and_get_and_verify_type(
		firefight.units[slot], _object_mask_biped);
	if (!unit) return TRUE;
	if (unit->object.parent_object_index != NONE)
		for (short i = 0; i < NUMBEROF(firefight.drop); ++i)
			if (firefight.drop[i].phase && firefight.drop[i].ship == unit->object.parent_object_index)
				return FALSE;
	return !firefight_spawn_pending(unit);
}

boolean coop_enemies_firefight_tracks_unit(long unit_index)
{
	short index;

	if (!coop_enemies_firefight_active() || firefight.phase != 2 || unit_index == NONE)
		return FALSE;
	for (index = 0; index < firefight.unit_count; index++)
		if (firefight.units[index] == unit_index)
			return TRUE;
	return FALSE;
}

/* Native carrier children join the same bounded table, as Faber's spawner
tracks real units. Completed dead entries can be reused; living enemies and
unfinished native bursts retain their slots. A partial or untrackable spawn
aborts instead of clearing a wave with uncounted enemies. */
boolean coop_enemies_firefight_track_spawned_unit(long parent_index, long unit_index)
{
	struct unit_datum *unit;
	long actor_index;
	short index;

	if (!coop_enemies_firefight_tracks_unit(parent_index))
		return FALSE;
	if (coop_enemies_firefight_tracks_unit(unit_index))
		return TRUE;
	unit = (struct unit_datum *)object_try_and_get_and_verify_type(unit_index, _object_mask_biped);
	actor_index = unit ? (unit->unit.actor_index != NONE ? unit->unit.actor_index : unit->unit.swarm_actor_index) : NONE;
	index = firefight.unit_count;
	if (unit && index >= NUMBEROF(firefight.units))
	{
		for (index = 0; index < firefight.unit_count; index++)
		{
			/* Keep the current parent throughout its entire native spawn loop,
			including the partial-creation failure callback. Final-death credit
			already belongs to a retired entry; its corpse stays with native GC. */
			if (firefight.units[index] != parent_index && firefight.killed[index] &&
				firefight_slot_available(index)) break;
		}
	}
	if (!unit || index >= NUMBEROF(firefight.units) || unit->unit.player_index != NONE ||
		actor_index == NONE ||
		TEST_FLAG(unit->object.damage_flags, _object_dead_bit) ||
		!VALID_INDEX(unit->object.owner_team_index, NUMBER_OF_SOLO_CAMPAIGN_TEAMS) ||
		!game_team_is_enemy(_game_team_player, unit->object.owner_team_index))
	{
		firefight.phase = 4;
		firefight.deadline = game_time_get() + 5 * TICKS_PER_SECOND;
		firefight_notice("Firefight: native child spawn failed or exceeded capacity; encounter aborted");
		return FALSE;
	}
	firefight_wake_unit(unit_index, actor_index, unit->object.owner_team_index);
	firefight.units[index] = unit_index;
	firefight.killed[index] = FALSE;
	firefight.last_damage_player[index] = NONE;
	if (index == firefight.unit_count) firefight.unit_count++;
	platform_log("firefight: spawned child %08lx from %08lx", (unsigned long)unit_index, (unsigned long)parent_index);
	return TRUE;
}

void coop_enemies_firefight_player_died(long unit_index)
{
	struct unit_datum *unit;
	struct player_datum *player;
	long player_index, slot;
	char text[128];

	if (!coop_enemies_firefight_active() || firefight.phase >= 4)
		return;
	unit = (struct unit_datum *)object_try_and_get_and_verify_type(unit_index, _object_mask_unit);
	/* player_died also handles live-unit replacement/deletion. Only an actual
	owned dead body consumes a life, before player_died clears its binding. */
	if (!unit || unit->unit.player_index == NONE || !TEST_FLAG(unit->object.damage_flags, _object_dead_bit))
		return;
	player_index = unit->unit.player_index;
	slot = DATUM_INDEX_TO_ABSOLUTE_INDEX(player_index);
	player = player_try_and_get(player_index);
	if (!player || player->quit_out_of_game || player->unit_index != unit_index ||
		!VALID_INDEX(slot, NUMBEROF(firefight.respawn_players)) || firefight_respawn_reserved(player_index))
		return;
	if (firefight.lives > 0)
	{
		firefight.respawn_players[slot] = player_index;
		firefight.lives--;
	}
	snprintf(text, sizeof(text), "Firefight: shared lives remaining %d", (int)firefight.lives);
	firefight_notice(text);
}

void coop_enemies_firefight_player_spawned(long player_index)
{
	struct player_datum *player;
	struct unit_datum *unit;

	if (!coop_enemies_firefight_active() || !firefight_respawn_reserved(player_index))
		return;
	player = player_try_and_get(player_index);
	unit = player ? (struct unit_datum *)object_try_and_get_and_verify_type(player->unit_index, _object_mask_unit) : NULL;
	if (unit && unit->unit.player_index == player_index && !TEST_FLAG(unit->object.damage_flags, _object_dead_bit))
		firefight.respawn_players[DATUM_INDEX_TO_ABSOLUTE_INDEX(player_index)] = NONE;
}

/* Keep the actual last damaging owner, including NONE for AI/environmental or
no-statistics damage. A feigned death is not a kill; later damage can change its
owner before the final death. Full player handles prevent slot-reuse credit. */
void coop_enemies_firefight_enemy_damaged(long unit_index, long player_index)
{
	short index;

	if (!coop_enemies_firefight_active() || firefight.phase != 2)
		return;
	for (index = 0; index < firefight.unit_count; index++)
	{
		if (firefight.units[index] == unit_index && !firefight.killed[index])
		{
			firefight.last_damage_player[index] = player_index;
			break;
		}
	}
}

static boolean firefight_spawn_pending(struct unit_datum const *unit)
{
	struct unit_definition *definition;

	if (!unit || !TEST_FLAG(unit->object.damage_flags, _object_dead_bit) ||
		TEST_FLAG(unit->unit.flags, _unit_spawned_actors_bit))
		return FALSE;
	definition = unit_definition_get(unit->definition_index);
	return TEST_FLAG(definition->unit.flags, _unit_is_destroyed_after_dying_bit) &&
		definition->unit.spawned_actor_variant.index != NONE && definition->unit.spawn_actor_upper_bound > 0;
}

/* Faber's firefight_notify_actor_or_unit_killed records a native death rather
than waiting for a corpse. Keep this encounter's exact handles and one award;
destruction damage may delete the body before the next Firefight tick. */
void coop_enemies_firefight_enemy_died(long unit_index)
{
	struct unit_datum *unit;
	short index;

	if (!coop_enemies_firefight_active() || firefight.phase != 2)
		return;
	unit = (struct unit_datum *)object_try_and_get_and_verify_type(unit_index, _object_mask_biped);
	if (!unit || !TEST_FLAG(unit->object.damage_flags, _object_dead_bit) ||
		unit->unit.feign_death_timer != 0 || unit->unit.actor_index != NONE ||
		unit->unit.swarm_actor_index != NONE)
		return;
	for (index = 0; index < firefight.unit_count; index++)
	{
		if (firefight.units[index] == unit_index && !firefight.killed[index])
		{
			long player_index = firefight.last_damage_player[index];
			struct player_datum *player = player_try_and_get(player_index);

			firefight.killed[index] = TRUE;
			/* A dead carrier still owes its native spawn attempt. Garbage
			collection must not remove it before the death animation does so. */
			if (firefight_spawn_pending(unit))
				object_set_garbage(unit_index, FALSE);
			/* Endless encounters must not overflow the host's score. */
			firefight.score = firefight.score <= LONG_MAX - firefight.points_per_kill ?
				firefight.score + firefight.points_per_kill : LONG_MAX;
			/* Faber credits a player's tracked AI kills. Reuse the native
			replicated counter here; normal game_statistics counts player
			victims only. No new statistics structure or packet is needed. */
			if (player && !player->quit_out_of_game && player->statistics.kills[0] < SHORT_MAX)
			{
				player->statistics.kills[0]++;
				platform_log("firefight: player %08lx killed %08lx, kills %d",
					(unsigned long)player_index, (unsigned long)unit_index, (int)player->statistics.kills[0]);
			}
			platform_log("firefight: enemy died %08lx", (unsigned long)unit_index);
			break;
		}
	}
}

/* Native unit_test_spawning has finished (including a valid zero-child roll).
The native attempt may have aborted the wave after failing to track a child.
Release the tracked corpse even after that outcome so normal collection resumes. */
void coop_enemies_firefight_spawn_finished(long unit_index)
{
	short index;

	if (!coop_enemies_firefight_active())
		return;
	for (index = 0; index < firefight.unit_count; index++)
	{
		if (firefight.units[index] == unit_index && firefight.killed[index])
		{
			object_set_garbage(unit_index, TRUE);
			break;
		}
	}
}

static void firefight_wave_label(char *text, long size)
{
	if (firefight.waves_per_round)
	{
		long ordinal = MAX(firefight.wave, 1) - 1;
		long round = ordinal / firefight.waves_per_round;
		long wave = ordinal % firefight.waves_per_round + 1;

		if (firefight.rounds_per_set)
			snprintf(text, size, "set %ld round %ld wave %ld/%d", round / firefight.rounds_per_set + 1,
				round % firefight.rounds_per_set + 1, wave, (int)firefight.waves_per_round);
		else
			snprintf(text, size, "round %ld wave %ld/%d", round + 1, wave, (int)firefight.waves_per_round);
	}
	else if (firefight.wave_limit)
		snprintf(text, size, "wave %ld/%ld", firefight.wave, firefight.wave_limit);
	else
		snprintf(text, size, "wave %ld/endless", firefight.wave);
}

/* Faber gives round boundaries extra recovery time. Derive those boundaries
 * from the existing wave counter so resumes cannot drift out of step. A
 * finite wave limit still ends the game, even partway through a round. */
static long firefight_wave_clear_seconds(void)
{
	if ((firefight.wave_limit && firefight.wave >= firefight.wave_limit) ||
		!firefight.waves_per_round || firefight.wave % firefight.waves_per_round)
		return 3;
	if (firefight.rounds_per_set &&
		(firefight.wave / firefight.waves_per_round) % firefight.rounds_per_set == 0)
		return 7;
	return 5;
}

/* The same host summary serves newly loaded peers and combat updates. Pending
carrier spawns stay distinct from living enemies, as in wave completion. */
static void firefight_format_status(char *text, long size)
{
	short index, remaining = 0, pending = 0;
	char const *phase;
	char wave[64];

	for (index = 0; index < firefight.unit_count; index++)
	{
		if (!firefight.killed[index])
			remaining++;
		else if (firefight_spawn_pending((struct unit_datum *)object_try_and_get_and_verify_type(
			firefight.units[index], _object_mask_biped)))
			pending++;
	}
	phase = firefight.phase == 1 ? "preparing" : firefight.phase == 2 ? "in progress" :
		firefight.phase == 3 ? "cleared" : "finished";
	firefight_wave_label(wave, sizeof(wave));
	if (firefight.phase >= 4)
	{
		snprintf(text, size, "Firefight: %s finished; score %ld; lives %d", wave, firefight.score, (int)firefight.lives);
		return;
	}
	if (firefight.queued && global_structure_bsp_index_get() != firefight.spawn_bsp)
	{
		snprintf(text, size, "Firefight: Return to the arena to resume %s - %d incoming",
			wave, (int)firefight.queued);
		return;
	}
	if (firefight.queued)
	{
		snprintf(text, size, "Firefight: %s - %d active, %d incoming, %d carriers pending, score %ld, lives %d",
			wave, (int)remaining, (int)firefight.queued, (int)pending, firefight.score, (int)firefight.lives);
		return;
	}
	snprintf(text, size, "Firefight: %s %s; enemies %d; carriers pending %d; score %ld; lives %d",
		wave, phase, (int)(remaining + firefight.queued), (int)pending, firefight.score, (int)firefight.lives);
}

/* The existing reliable client-ready path calls once for a newly loaded peer.
This is presentation of host state, not a new gameplay packet or client authority. */
void coop_enemies_firefight_send_status(long machine_index)
{
	char text[128];

	if (!coop_enemies_firefight_active() || machine_index < 0 || machine_index >= HALO_PORT_MAXIMUM_NETWORK_MACHINES)
		return;
	firefight_format_status(text, sizeof(text));
	distributed_send_notice_to_machine(machine_index, text);
	if (firefight.phase >= 4 && firefight.outcome[0])
		distributed_send_notice_to_machine(machine_index, firefight.outcome);
}

static boolean firefight_unit_can_act(struct unit_datum const *unit)
{
	return unit->object.body_vitality > 0.f && !(unit->object.damage_flags &
		(FLAG(_object_die_act_of_god_bit) | FLAG(_object_die_act_of_god_silent_bit) |
		 FLAG(_object_die_act_of_god_no_statistics_bit)));
}

/* Adapted from Faber's firefight_count_living_players and wipe check: quit
players are not survivors, and an exhausted team must stay dead for 3 seconds. */
static boolean firefight_check_defeat(long now)
{
	struct data_iterator iterator;
	struct player_datum *player;
	short total = 0, alive = 0, standing = 0;

	data_iterator_new(&iterator, player_data);
	while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
	{
		struct unit_datum *unit;

		if (player->quit_out_of_game)
			continue;
		total++;
		unit = (struct unit_datum *)object_try_and_get_and_verify_type(player->unit_index, _object_mask_unit);
		if (unit && unit->unit.player_index == iterator.datum_index && !TEST_FLAG(unit->object.damage_flags, _object_dead_bit))
		{
			alive++;
			if (firefight_unit_can_act(unit))
				standing++;
		}
	}
	if (standing == 0)
	{
		/* Hold vacant sessions too. Living casualties or a paid spawn
		 * can still return. Only actual exhausted deaths start defeat's grace. */
		if (!total || alive > 0 || !coop_enemies_firefight_out_of_lives())
		{
			firefight.wipe_deadline = NONE;
			return FALSE;
		}
		if (firefight.wipe_deadline <= 0)
			firefight.wipe_deadline = now + 3 * TICKS_PER_SECOND;
		return now >= firefight.wipe_deadline;
	}
	firefight.wipe_deadline = 0;
	return FALSE;
}

/* Faber's discover_map_spawn_points reads these same native squad locations.
An explicit encounter supplies geometry only; it is not a JSON rules importer. */
static boolean firefight_authored_origin(real_point3d const *player_position)
{
	struct scenario *scenario = global_scenario_get();
	struct actor_starting_location const *chosen = NULL;
	real nearest = 0.0f;
	long encounter_index, squad_index, location_index, ordinal = 0;
	short bsp = global_structure_bsp_index_get();
	long previous = firefight.spawn_start;

	/* Initial placement uses the nearest start. A blocked Flood retry
	 * advances in authoring order within the encounter's original BSP. */
	if (!player_position && bsp != firefight.spawn_bsp) return FALSE;

	for (encounter_index = 0; encounter_index < scenario->ai_encounters.count; encounter_index++)
	{
		struct encounter_definition *encounter = TAG_BLOCK_GET_ELEMENT(&scenario->ai_encounters,
			encounter_index, struct encounter_definition);

		if (strncmp(encounter->name, firefight.spawn_encounter, sizeof(encounter->name)))
			continue;
		if (encounter->manual_structure_bsp_reference_index != NONE &&
			encounter->manual_structure_bsp_reference_index != global_structure_bsp_index_get())
			continue;
		if (encounter->runtime_structure_bsp_reference_index != NONE &&
			encounter->runtime_structure_bsp_reference_index != global_structure_bsp_index_get())
			continue;
		for (squad_index = 0; squad_index < encounter->squads.count; squad_index++)
		{
			struct squad_definition *squad = TAG_BLOCK_GET_ELEMENT(&encounter->squads, squad_index, struct squad_definition);

			for (location_index = 0; location_index < squad->starting_locations.count; location_index++)
			{
				struct actor_starting_location *start = TAG_BLOCK_GET_ELEMENT(&squad->starting_locations,
					location_index, struct actor_starting_location);
				struct location location;
				real distance;

				if (!valid_real_point3d(&start->position) || !valid_real(start->facing) ||
					scenario_leaf_index_from_point(&start->position) == NONE)
					continue;
				scenario_location_from_point(&location, &start->position);
				if (location.cluster_index == NONE)
					continue;
				if (player_position)
				{
					distance = distance_squared3d(player_position, &start->position);
					if (!chosen || distance < nearest)
					{
						nearest = distance;
						chosen = start;
						firefight.spawn_start = ordinal;
					}
				}
				else if (!chosen || ordinal == previous + 1)
				{
					/* Keep the first valid start as the wraparound choice. */
					chosen = start;
					firefight.spawn_start = ordinal;
				}
				ordinal++;
			}
		}
	}
	if (!chosen) return FALSE;
	firefight.origin = chosen->position;
	firefight.facing = chosen->facing;
	firefight.spawn_bsp = bsp;
	return TRUE;
}

/* Wait before retiring the original encounter. Every present player
 * needs their own living biped, ready and on foot. */
static boolean firefight_opening_ready(real_point3d *player_position)
{
	struct data_iterator iterator;
	struct player_datum *player;
	boolean found = FALSE;

	data_iterator_new(&iterator, player_data);
	while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
	{
		struct unit_datum *unit;

		if (player->quit_out_of_game)
			continue;
		unit = (struct unit_datum *)object_try_and_get_and_verify_type(player->unit_index, _object_mask_biped);
		if (!unit || unit->unit.player_index != iterator.datum_index ||
			TEST_FLAG(unit->object.damage_flags, _object_dead_bit) ||
			unit->object.parent_object_index != NONE || !firefight_unit_can_act(unit))
			return FALSE;
		if (!found)
			*player_position = unit->object.position;
		found = TRUE;
	}
	return found;
}

/* Default: prefer a nearby native Grunt, or use another nearby hostile
actor when the level has none. Explicit selection still requires the loaded
variant and optional authored spawn encounter. */
static boolean firefight_matches(short mix, short team, short type)
{
	switch (mix)
	{
	case 2: return team == _game_team_covenant;
	case 3: return team == _game_team_flood;
	case 4: return type == _actor_grunt;
	case 5: return type == _actor_elite;
	case 6: return type == _actor_jackal;
	case 7: return type == _actor_hunter;
	case 8: return team == _game_team_human;
	default: return TRUE;
	}
}

static char const *const firefight_flights[][3] = {
	{ "ff_pelican", "ff_pelican_in", "ff_pelican_out" },
	{ "ff_spirit", "ff_spirit_in", "ff_spirit_out" }
};

static short firefight_flight_faction(short team)
{
	return team == _game_team_human ? 0 : team == _game_team_covenant ? 1 : NONE;
}

static short firefight_recording(char const *name);

/* Check the dormant placement without spawning an object or retiring the
 * current encounter. An automatic vehicle can still be absent in another BSP. */
static boolean firefight_airframe(short index)
{
	struct scenario *scenario = global_scenario_get();
	struct scenario_object_name const *name;
	struct scenario_object_datum const *placement;
	struct scenario_object_palette_entry const *entry;
	struct tag_block *placements, *palette;
	struct unit_definition const *definition;
	char const *path;
	long size, i;
	if (!VALID_INDEX(index, scenario->object_names.count)) return FALSE;
	name = TAG_BLOCK_GET_ELEMENT(&scenario->object_names, index, struct scenario_object_name);
	if (name->runtime_object_type != _object_type_vehicle) return FALSE;
	placements = scenario_get_object_type_scenario_datums(scenario, _object_type_vehicle, &size);
	if (!VALID_INDEX(name->runtime_scenario_datum_index, placements->count)) return FALSE;
	placement = tag_block_get_element_with_size(placements, name->runtime_scenario_datum_index, size);
	palette = scenario_get_object_type_scenario_palette(scenario, _object_type_vehicle);
	if (placement->name_index != index ||
		!TEST_FLAG(placement->placement_flags, _scenario_object_placement_not_automatic_bit) ||
		!VALID_INDEX(placement->palette_entry_index, palette->count)) return FALSE;
	entry = TAG_BLOCK_GET_ELEMENT(palette, placement->palette_entry_index, struct scenario_object_palette_entry);
	path = entry->reference.index == NONE ? NULL : tag_get_name(entry->reference.index);
	if (!path || tag_loaded(VEHICLE_DEFINITION_TAG, path) != entry->reference.index ||
		!vehicle_definition_supports_hover(entry->reference.index)) return FALSE;
	definition = vehicle_definition_get(entry->reference.index);
	for (i = 0; i < definition->unit.seats.count; i++)
	{
		struct unit_seat const *seat = TAG_BLOCK_GET_ELEMENT(&definition->unit.seats, i, struct unit_seat);
		if (!TEST_FLAG(seat->flags, _unit_seat_driver_bit) && !TEST_FLAG(seat->flags, _unit_seat_gunner_bit))
			return TRUE;
	}
	return FALSE;
}

static boolean firefight_airlift_available(short team)
{
	short faction = firefight_flight_faction(team);
	if (faction == NONE) return TRUE;
	char const *const *route = firefight_flights[faction];
	short name = scenario_object_name_index_from_string(global_scenario_get(), route[0]);
	if (name == NONE) return !firefight.require_airlift;
	return object_index_from_name_index(name) == NONE && firefight_airframe(name) &&
		recorded_animation_can_play(firefight_recording(route[1])) &&
		recorded_animation_can_play(firefight_recording(route[2]));
}

static short firefight_population(long wave)
{
	/* Cap before multiplying, including endless runs at LONG_MAX. */
	long growth = PIN(wave - 1, 0, FIREFIGHT_MAX_TRACKED_ENEMIES);
	return (short)MIN(FIREFIGHT_MAX_TRACKED_ENEMIES,
		firefight.initial_enemies + growth * firefight.wave_growth);
}

static short firefight_spawn_pick(short number, long wave)
{
	if (!number && firefight.leader_every && wave % firefight.leader_every == 0 && firefight.leader != NONE)
		return firefight.leader;
	return firefight.mix && firefight.source_count ? number % firefight.source_count : NONE;
}

/* Keep additional starts separate from the variant rotation so repeated
 * instances of one Flood variant cannot bias the wave composition. */
static void firefight_add_flood_start(real_point3d const *origin, real facing)
{
	short i;
	if (firefight.flood_start_count >= NUMBEROF(firefight.flood_starts)) return;
	for (i = 0; i < firefight.flood_start_count; ++i)
		if (distance_squared3d(origin, &firefight.flood_starts[i].origin) < .01f) return;
	i = firefight.flood_start_count++;
	firefight.flood_starts[i].origin = *origin;
	firefight.flood_starts[i].facing = facing;
}

/* Retry only the location of the queued actor. Other factions' origins
 * may be boarding points, and explicit encounter starts have their own cursor.
 * Zero selects the normal origin. Each retry still runs native placement and
 * the full player exclusion checks before and after biped correction. */
static short firefight_next_origin(short pick)
{
	short offset;
	if (firefight.origin_mode != 1 || !firefight.source_count || firefight.spawn_encounter[0]) return 0;
	if (pick == NONE)
	{
		if (firefight.team != _game_team_flood) return 0;
	}
	else if (!VALID_INDEX(pick, firefight.source_count) || firefight.sources[pick].team != _game_team_flood)
		return 0;
	/* A mixed pick already used offset zero. The nearest default start
	 * can be any instance, so skip its position instead. */
	for (offset = firefight.retry_origin + (pick != NONE);
		offset < firefight.source_count + firefight.flood_start_count; ++offset)
	{
		struct firefight_source const *start;
		if (offset < firefight.source_count)
		{
			start = &firefight.sources[((pick == NONE ? 0 : pick) + offset) % firefight.source_count];
			if (start->team != _game_team_flood) continue;
		}
		else start = &firefight.flood_starts[offset - firefight.source_count];
		if (pick == NONE && distance_squared3d(&start->origin, &firefight.origin) < .01f) continue;
		return offset + (pick == NONE);
	}
	return 0;
}

static void firefight_apply_source(short pick, long *tag, short *team, real_point3d *origin, real *facing)
{
	struct firefight_source const *source = NULL;
	if (pick != NONE)
	{
		source = &firefight.sources[pick];
		*tag = source->variant;
		*team = source->team;
	}
	if (firefight.origin_mode == 1)
	{
		if (firefight.retry_origin && *team == _game_team_flood)
		{
			short offset = firefight.retry_origin - (pick == NONE);
			if (offset >= firefight.source_count)
				source = &firefight.flood_starts[offset - firefight.source_count];
			else
				source = &firefight.sources[((pick == NONE ? 0 : pick) + offset) % firefight.source_count];
		}
		if (!source) return;
		*origin = source->origin;
		*facing = source->facing;
	}
}

static short firefight_missing_flight(void)
{
	/* Population never shrinks. Check all reachable positions once, plus
	 * the first slot on a leader wave. Origin-only sources never board. */
	long last = firefight.wave_limit ? firefight.wave_limit : FIREFIGHT_MAX_TRACKED_ENEMIES + 1;
	short count = firefight_population(last);
	boolean checked[2] = { FALSE, FALSE };
	short i;
	for (i = 0; i <= count; ++i)
	{
		short pick, team, faction;
		if (i == count && (!firefight.leader_every || firefight.leader == NONE ||
			(firefight.wave_limit && firefight.leader_every > firefight.wave_limit))) break;
		pick = i == count ? firefight_spawn_pick(0, firefight.leader_every) : firefight_spawn_pick(i, 1);
		team = pick == NONE ? firefight.team : firefight.sources[pick].team;
		faction = firefight_flight_faction(team);
		if (faction == NONE || checked[faction]) continue;
		if (!firefight_airlift_available(team)) return faction;
		checked[faction] = TRUE;
	}
	return NONE;
}

static boolean firefight_prepare(void)
{
	struct actor_datum *actor;
	struct object_iterator enemies;
	real_point3d player_position;
	real nearest = 20.0f * 20.0f;
	boolean explicit_actor = firefight.actor_path[0] != 0;
	boolean found_origin = FALSE;
	boolean found_grunt = FALSE, nearby = FALSE;
	real farthest = -1;
	real_point3d far_origin = { 0 };
	real far_facing = 0;

	if (cinematic_in_progress() || !firefight_opening_ready(&player_position))
		return FALSE;
	if (!firefight.selection_valid || (firefight.spawn_encounter[0] && !explicit_actor))
	{
		firefight.phase = 4;
		firefight.deadline = game_time_get() + 5 * TICKS_PER_SECOND;
		firefight_notice("Firefight: invalid actor/spawn selection; encounter aborted");
		return FALSE;
	}
	firefight.variant = NONE;
	firefight.source_count = 0;
	firefight.flood_start_count = firefight.retry_origin = 0;
	firefight.leader = NONE;
	if (explicit_actor)
	{
		struct actor_variant_definition *variant;

		firefight.variant = tag_loaded(ACTOR_VARIANT_DEFINITION_TAG, firefight.actor_path);
		if (firefight.variant == NONE)
		{
			firefight.phase = 4;
			firefight.deadline = game_time_get() + 5 * TICKS_PER_SECOND;
			firefight_notice("Firefight: configured actor is not loaded; encounter aborted");
			return FALSE;
		}
		variant = actor_variant_definition_get(firefight.variant);
		if (variant->actor_reference.index == NONE || variant->unit_reference.index == NONE)
		{
			firefight.phase = 4;
			firefight.deadline = game_time_get() + 5 * TICKS_PER_SECOND;
			firefight_notice("Firefight: configured actor has missing dependencies; encounter aborted");
			return FALSE;
		}
		firefight.team = unit_definition_get(variant->unit_reference.index)->unit.default_team;
		if (!VALID_INDEX(firefight.team, NUMBER_OF_SOLO_CAMPAIGN_TEAMS) || !game_team_is_enemy(_game_team_player, firefight.team))
		{
			firefight.phase = 4;
			firefight.deadline = game_time_get() + 5 * TICKS_PER_SECOND;
			firefight_notice("Firefight: configured actor is not hostile; encounter aborted");
			return FALSE;
		}
	}
	/* Swarm actors have no single meta.unit_index. Inspect each real biped
	and its native actor binding so infection forms keep per-body identity. */
	object_iterator_new(&enemies, _object_mask_biped, 0);
	while (object_iterator_next(&enemies))
	{
		struct unit_datum *unit = unit_get(enemies.index);
		struct actor_variant_definition *variant;
		long actor_index = unit->unit.actor_index != NONE ? unit->unit.actor_index : unit->unit.swarm_actor_index;
		real x, y, z, distance;
		boolean grunt;

		if (unit->unit.player_index != NONE || actor_index == NONE || !game_team_is_enemy(_game_team_player, unit->object.owner_team_index) ||
			TEST_FLAG(unit->object.damage_flags, _object_dead_bit) || unit->object.parent_object_index != NONE)
			continue;
		actor = actor_try_and_get(actor_index);
		if (!actor || actor->meta.variant_definition_index == NONE)
			continue;
		variant = actor_variant_definition_get(actor->meta.variant_definition_index);
		x = unit->object.position.x - player_position.x;
		y = unit->object.position.y - player_position.y;
		z = unit->object.position.z - player_position.z;
		distance = x*x + y*y + z*z;
		if (variant->actor_reference.index == NONE || variant->unit_reference.index == NONE ||
			distance >= 20.0f * 20.0f ||
			(explicit_actor && actor->meta.variant_definition_index != firefight.variant))
			continue;
		nearby = TRUE;
		if (!explicit_actor && (firefight.mix || firefight.leader_every || firefight.origin_mode))
		{
			short type = actor_definition_get(variant->actor_reference.index)->type;
			short team = unit->object.owner_team_index;
			short i;

			if (!firefight_matches(firefight.mix, team, type)) continue;
			for (i = 0; i < firefight.source_count; i++)
				if (firefight.sources[i].variant == actor->meta.variant_definition_index &&
					firefight.sources[i].team == team) break;
			if (i == firefight.source_count && i < NUMBEROF(firefight.sources))
			{
				struct firefight_source *source = &firefight.sources[i];
				source->variant = actor->meta.variant_definition_index;
				source->team = team;
				source->origin = unit->object.position;
				source->facing = (real)atan2(unit->object.forward.j, unit->object.forward.i);
				if (type == _actor_hunter || (type == _actor_elite && firefight.leader == NONE))
					firefight.leader = i;
				firefight.source_count++;
			}
			else if (team == _game_team_flood && firefight.origin_mode == 1)
				firefight_add_flood_start(&unit->object.position, (real)atan2(unit->object.forward.j, unit->object.forward.i));
			if (distance > farthest)
			{
				farthest = distance;
				far_origin = unit->object.position;
				far_facing = (real)atan2(unit->object.forward.j, unit->object.forward.i);
			}
		}
		grunt = !explicit_actor && actor_definition_get(variant->actor_reference.index)->type == _actor_grunt;
		if ((grunt && !found_grunt) || (grunt == found_grunt && distance < nearest))
		{
			found_origin = TRUE;
			found_grunt = grunt;
			nearest = distance;
			firefight.variant = actor->meta.variant_definition_index;
			firefight.team = unit->object.owner_team_index;
			firefight.facing = (real)atan2(unit->object.forward.j, unit->object.forward.i);
			firefight.origin = unit->object.position;
		}
	}
	if (!explicit_actor && nearby && !found_origin)
	{
		firefight.phase = 4;
		firefight.deadline = game_time_get() + 5 * TICKS_PER_SECOND;
		firefight_notice("Firefight: no matching enemies nearby. Choose Default in Enemy Settings.");
		return FALSE;
	}
	if (firefight.origin_mode == 2 && farthest >= 0)
	{
		firefight.origin = far_origin;
		firefight.facing = far_facing;
	}
	if (firefight.spawn_encounter[0])
	{
		found_origin = firefight_authored_origin(&player_position);
		if (!found_origin)
		{
			firefight.phase = 4;
			firefight.deadline = game_time_get() + 5 * TICKS_PER_SECOND;
			firefight_notice("Firefight: no valid configured spawn in this BSP; encounter aborted");
			return FALSE;
		}
	}
	if (firefight.variant == NONE || !found_origin)
		return FALSE;
	if (!VALID_INDEX(firefight.team, NUMBER_OF_SOLO_CAMPAIGN_TEAMS))
		return FALSE;
	/* Both discovered and explicit starts use this arena's collision data. */
	firefight.spawn_bsp = global_structure_bsp_index_get();
	/* Validate selected routes before retiring any campaign actors. */
	{
		short missing = firefight_missing_flight();
		if (missing != NONE)
		{
			firefight.phase = 4;
			firefight.deadline = game_time_get() + 5 * TICKS_PER_SECOND;
			if (scenario_object_name_index_from_string(global_scenario_get(), firefight_flights[missing][0]) == NONE)
				firefight_notice(missing ? "Firefight: Spirit route unavailable. Set Airlift to Auto or change map."
					: "Firefight: Pelican route unavailable. Set Airlift to Auto or change map.");
			else
				firefight_notice(missing ? "Firefight: check ff_spirit, passenger seats and flight recordings."
					: "Firefight: check ff_pelican, passenger seats and flight recordings.");
			return FALSE;
		}
	}
	/* The campaign encounter gives way to the announced wave. These removals
	are setup, never credited as wave deaths or score. Walk the bodies again:
	a swarm may contain more bodies than the actor table has entries. Retire
	pending carrier bursts too, including those a world revert restored. */
	object_iterator_new(&enemies, _object_mask_biped, 0);
	while (object_iterator_next(&enemies))
	{
		struct unit_datum *unit = unit_get(enemies.index);
		long actor_index = unit->unit.actor_index != NONE ? unit->unit.actor_index : unit->unit.swarm_actor_index;

		if (unit->unit.player_index == NONE && unit->object.parent_object_index == NONE &&
			game_team_is_enemy(_game_team_player, unit->object.owner_team_index) &&
			((actor_index != NONE && actor_try_and_get(actor_index) &&
				!TEST_FLAG(unit->object.damage_flags, _object_dead_bit)) || firefight_spawn_pending(unit)))
			object_delete(enemies.index);
	}
	/* Reuse co-op's in-memory spawn positions for a team recovery. A full
	checkpoint revert would resurrect waves and restore spent lives. */
	players_note_checkpoint();
	return TRUE;
}

/* Refresh the exclusion zone at each dispatch, including players who
 * have changed vehicles or moved into the original encounter. */
static short firefight_player_positions(real_point3d *positions)
{
	struct data_iterator iterator;
	struct player_datum *player;
	short count = 0;
	data_iterator_new(&iterator, player_data);
	while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
	{
		struct unit_datum *unit;
		if (player->quit_out_of_game) continue;
		unit = (struct unit_datum *)object_try_and_get_and_verify_type(player->unit_index, _object_mask_biped);
		if (unit && unit->unit.player_index == iterator.datum_index &&
			!TEST_FLAG(unit->object.damage_flags, _object_dead_bit) && count < HALO_PORT_MAXIMUM_NETWORK_PLAYERS)
			object_get_origin(player->unit_index, &positions[count++]);
	}
	return count;
}

static boolean firefight_flood_clear(real_point3d const *spot, real_point3d const *players, short count)
{
	short i;
	/* Four world units (about twelve metres), including on slopes. */
	for (i = 0; i < count; i++)
		if (distance_squared3d(spot, &players[i]) < 4.f * 4.f) return FALSE;
	return TRUE;
}

/* Scaled campaign placement adapted from g0atbutt, OpenH1/goath1
   d6f9cc269959fe33e7fae7842359b3fd6b666229 (#829), AGPL-3.0-or-later. */
enum { MAXIMUM_SPREAD_LOCATIONS = 32, MAXIMUM_STANDERS = 512 };
struct coop_stander
{
	real_point3d position;
	real radius;
};

/* what is known while a squad's extra enemies are placed, in one tick
(encounter_create): who stands near, and the places found taken around
each starting location, which aren't tried again (placing enemies only
takes room) */
static struct
{
	long encounter_index;
	long time;
	short squad_index;
	/* the size the places were found taken for */
	real radius, height;
	unsigned long full;
	long taken[MAXIMUM_SPREAD_LOCATIONS][BIT_VECTOR_SIZE_IN_LONGS(COOP_ENEMIES_SPREAD_SPOTS)];
	short stander_count;
	struct coop_stander standers[MAXIMUM_STANDERS];
} coop_spread = { NONE, NONE, NONE };

struct coop_size;
static boolean coop_enemies_spread_clear(real_point3d const *origin, short number, long *taken,
	real_point3d *position, real_point3d const *players, short count, struct coop_size const *size);

/* Only the built-in director owns these optional, not-initially-placed
 * transports. Never borrow a campaign or Extraction aircraft. */
enum { ff_loading = 1, ff_inbound, ff_unloading, ff_outbound };

static short firefight_recording(char const *name)
{
	struct tag_block *block = &global_scenario_get()->recorded_animations;
	short found = NONE;
	long i;
	for (i = 0; i < block->count; i++)
	{
		struct recorded_animation_definition *r = TAG_BLOCK_GET_ELEMENT(block, i, struct recorded_animation_definition);
		if (strncmp(r->name, name, sizeof(r->name))) continue;
		if (found != NONE || r->length_in_ticks <= 0 || i > SHORT_MAX) return NONE;
		found = (short)i;
	}
	return found;
}

static boolean firefight_drop_has_riders(long ship)
{
	long child;
	for (child = object_get(ship)->object.first_child_object_index; child != NONE;
		child = object_get(child)->object.next_object_index)
		if (object_try_and_get_and_verify_type(child, _object_mask_biped)) return TRUE;
	return FALSE;
}

/* Negative means no binding, zero means retry, positive means board.
 * Fill all available passenger seats during this dispatch tick. */
static short firefight_drop_seats(struct firefight_drop *drop, short faction, short *seats)
{
	if (!drop->phase)
	{
		short name = scenario_object_name_index_from_string(global_scenario_get(), firefight_flights[faction][0]);
		if (name == NONE) return firefight.require_airlift ? -2 : NONE;
		drop->inbound = firefight_recording(firefight_flights[faction][1]);
		drop->outbound = firefight_recording(firefight_flights[faction][2]);
		/* Refuse an unreadable return leg before creating the craft or any passengers. */
		if (!recorded_animation_can_play(drop->inbound) || !recorded_animation_can_play(drop->outbound) ||
			object_index_from_name_index(name) != NONE)
			return -2;
		drop->ship = object_new_by_name(name);
		if (drop->ship == NONE) return -2;
		if (!object_try_and_get_and_verify_type(drop->ship, _object_mask_vehicle) ||
			!vehicle_is_human_plane(drop->ship))
		{
			object_delete(drop->ship);
			return -2;
		}
		vehicle_hover(drop->ship, TRUE);
		drop->deadline = game_time_get() + TICKS_PER_SECOND;
		drop->retry_flight = 0;
		drop->phase = ff_loading;
	}
	if (drop->phase != ff_loading) return 0;
	/* Dispatch runs before the flight tick. A recording-slot retry can
	 * outlive the original aircraft or overlap a scripted flight. */
	struct unit_datum *craft = object_try_and_get_and_verify_type(drop->ship, _object_mask_vehicle);
	if (!craft || TEST_FLAG(craft->object.damage_flags, _object_dead_bit)) return -2;
	if (recorded_animation_has_thread(drop->ship)) return 0;
	short passengers = vehicle_scripting_find_available_seats(drop->ship, "", _vehicle_seat_desire_passenger, seats, 16);
	if (!passengers && !firefight_drop_has_riders(drop->ship))
	{
		object_delete(drop->ship);
		drop->phase = 0;
		return -2;
	}
	return passengers;
}

/* Native recordings share a finite thread pool with scripted events.
 * Keep the hover and passenger roster intact until playback owns the
 * aircraft. Never replace another recording or renew a retry deadline. */
static boolean firefight_begin_leg(struct firefight_drop *drop, long now, boolean inbound)
{
	long ship = drop->ship;
	if (drop->retry_flight && now >= drop->deadline) return FALSE;
	if (now < drop->retry_flight || recorded_animation_has_thread(ship)) return now < drop->deadline;
	if (!(inbound ? recorded_animation_play_and_hover(ship, drop->inbound) :
		recorded_animation_play(ship, drop->outbound)))
	{
		/* The last seat may clear on the unload deadline. Give a valid
		 * departure the same minimum playback window as boarding, once. */
		if (!inbound && !drop->retry_flight && recorded_animation_can_play(drop->outbound) &&
			drop->deadline < now + TICKS_PER_SECOND)
			drop->deadline = now + TICKS_PER_SECOND;
		drop->retry_flight = now + TICKS_PER_SECOND / 2;
		return now < drop->deadline;
	}
	vehicle_hover(ship, FALSE);
	drop->retry_flight = 0;
	drop->deadline = now + recorded_animation_get_time_left(ship) + TICKS_PER_SECOND;
	drop->phase = inbound ? ff_inbound : ff_outbound;
	return TRUE;
}

static boolean firefight_drop_tick(struct firefight_drop *drop, long now)
{
	long ship = drop->ship;
	short i;
	struct unit_datum *vehicle;
	if (!drop->phase) return TRUE;
	vehicle = object_try_and_get_and_verify_type(ship, _object_mask_vehicle);
	if (!vehicle || TEST_FLAG(vehicle->object.damage_flags, _object_dead_bit))
	{
		/* port: post-deployment loss handling based on SutlabSol's OpenCE-Faber
		firefight_spawner.c, AGPL-3.0-or-later
		https://github.com/SutlabSol/OpenCE-Faber/commit/ea3c80fa521f4028e577f67472b980b92d5f45af
		Forerunner tracks real passengers. Keep their existing wave slots,
		damage and kill attribution when the transport is destroyed. */
		if (ship == NONE || drop->phase == ff_loading)
			return FALSE;
		if (drop->phase == ff_inbound || drop->phase == ff_unloading)
		{
			for (i = 0; i < firefight.unit_count; ++i)
			{
				long index = firefight.units[i];
				struct unit_datum *rider = object_try_and_get_and_verify_type(index, _object_mask_biped);
				if (!rider)
				{
					if (!firefight.killed[i]) return FALSE;
					continue;
				}
				if (rider->object.parent_object_index != ship) continue;
				/* Never dereference a vanished parent or force a player out. */
				if (!vehicle || rider->unit.player_index != NONE || rider->unit.parent_seat_index == NONE)
					return FALSE;
				unit_exit_seat_end(index);
			}
		}
		if (vehicle)
		{
			if (firefight_drop_has_riders(ship)) return FALSE;
			object_delete(ship);
		}
		drop->phase = 0;
		return TRUE;
	}
	/* Even a killed recording can leave the ship hovering. Do not
	 * unload or retire the aircraft short of its authored duration. */
	if (drop->phase == ff_inbound || drop->phase == ff_outbound)
	{
		if (recorded_animation_has_thread(ship)) return now < drop->deadline;
		if (now < drop->deadline - TICKS_PER_SECOND) return FALSE;
	}
	switch (drop->phase)
	{
	case ff_loading:
		if (!firefight_drop_has_riders(ship)) return FALSE;
		return firefight_begin_leg(drop, now, TRUE);
	case ff_inbound:
		drop->phase = ff_unloading;
		drop->deadline = now + 10 * TICKS_PER_SECOND;
		drop->next_exit = now;
		/* fall through */
	case ff_unloading:
		if (!vehicle_is_hovering(ship) || TEST_FLAG(vehicle->object.flags, _object_on_ground_bit) ||
			!(vehicle->object.up.k > 0.f)) return FALSE;
		/* Hover can start while the aircraft is still banking. Keep the
		 * original unload deadline and wait for safe native seat placement. */
		if (vehicle->object.up.k < .95f) return now < drop->deadline;
		if (firefight_drop_has_riders(ship))
		{
			if (now >= drop->deadline) return FALSE;
			if (now < drop->next_exit) break;
			for (i = 0; i < firefight.unit_count; i++)
			{
				struct unit_datum *rider = object_try_and_get_and_verify_type(firefight.units[i], _object_mask_biped);
				if (!rider || rider->object.parent_object_index != ship || rider->unit.player_index != NONE)
					continue;
				/* A casualty cannot play a voluntary exit. Release its seat
				 * through native placement before permitting departure. */
				if (TEST_FLAG(rider->object.damage_flags, _object_dead_bit))
				{
					if (rider->unit.parent_seat_index != NONE)
						unit_exit_seat_end(firefight.units[i]);
				}
				else if (!firefight.killed[i])
					unit_scripting_exit_vehicle(firefight.units[i]);
			}
			drop->next_exit = now + TICKS_PER_SECOND;
			break;
		}
		return firefight_begin_leg(drop, now, FALSE);
	case ff_outbound:
		if (firefight_drop_has_riders(ship)) return FALSE;
		object_delete(ship);
		drop->phase = 0;
		break;
	}
	return TRUE;
}

static boolean firefight_drop_update(long now)
{
	short i;
	for (i = 0; i < NUMBEROF(firefight.drop); i++)
	{
		struct firefight_drop *drop = &firefight.drop[i];
		short before = drop->phase;
		if (!before) continue;
		if (!firefight_drop_tick(drop, now))
		{
			platform_log("firefight: %s transfer failed in phase %d", i ? "Spirit" : "Pelican", drop->phase);
			firefight.phase = 4;
			firefight.deadline = now + 5 * TICKS_PER_SECOND;
			firefight_notice("Firefight: check flight path, hover and passenger seats");
			return FALSE;
		}
		if (drop->phase != before)
			platform_log("firefight: %s %08lx %s tick=%ld wave=%ld", i ? "Spirit" : "Pelican",
				(unsigned long)drop->ship, drop->phase == ff_inbound ? "inbound" :
				drop->phase == ff_unloading ? "unloading" : drop->phase == ff_outbound ? "outbound" : "removed",
				now, firefight.wave);
	}
	return TRUE;
}

/* A Flood body may still fail the native placement probe or be moved
 * into a player's exclusion zone. Retry before consuming a wave slot. */
static boolean firefight_place_biped(long unit, real_point3d const *spot, real_point3d const *players, short count)
{
	if (biped_fix_position(unit, NONE, spot, NULL, 1.0f, TRUE, FALSE, FALSE) &&
		(!count || firefight_flood_clear(&unit_get(unit)->object.position, players, count)))
		return TRUE;
	object_delete(unit);
	firefight.spawn_blocked = count > 0;
	return FALSE;
}

static long firefight_spawn(short number)
{
	struct actor_variant_definition *variant;
	long tag = firefight.variant;
	short team = firefight.team;
	real facing = firefight.facing;
	real_point3d origin = firefight.origin;
	short pick = firefight_spawn_pick(number, firefight.wave);
	struct object_placement_data placement;
	real_point3d position;
	long unit_index, actor_index;
	boolean swarm;

	if (pick != NONE || firefight.retry_origin)
		firefight_apply_source(pick, &tag, &team, &origin, &facing);
	variant = actor_variant_definition_get(tag);
	real_point3d players[HALO_PORT_MAXIMUM_NETWORK_PLAYERS];
	short count = team == _game_team_flood ? firefight_player_positions(players) : 0;
	short faction = firefight_flight_faction(team);
	struct firefight_drop *drop = faction != NONE ? &firefight.drop[faction] : NULL;
	short seats[16], seat_count = drop ? firefight_drop_seats(drop, faction, seats) : NONE;
	if (seat_count < NONE)
	{
		firefight_notice("Firefight: check transport placement and flight recordings");
		return NONE;
	}
	if (seat_count == 0)
	{
		firefight.spawn_blocked = TRUE;
		return NONE;
	}
	if (!coop_enemies_spread_clear(&origin, number + 1, NULL, &position, players, count, NULL))
	{
		if (count) firefight.spawn_blocked = TRUE;
		return NONE;
	}
	object_placement_data_new(&placement, variant->unit_reference.index, NONE);
	placement.position = position;
	vector3d_from_angle(&placement.forward, facing);
	placement.owner_team_index = team;
	unit_index = object_new(&placement);
	if (unit_index == NONE)
		return NONE;
	if (object_get(unit_index)->object.type != _object_type_biped)
	{
		object_delete(unit_index);
		return NONE;
	}
	if (!firefight_place_biped(unit_index, &position, players, count))
		return NONE;
	actor_customize_unit(tag, unit_index);
	/* Keep the native type/flag contract: Flood infection forms use real swarm
	attachment, while combat forms remain individual actors. Never rewrite tags. */
	swarm = TEST_FLAG(actor_definition_get(variant->actor_reference.index)->flags, _actor_definition_swarm_actor_bit);
	actor_index = actor_create_for_unit(swarm, unit_index, tag, NONE, NONE,
		FALSE, NONE, FALSE, 2, 0, NONE, 0);
	if (actor_index == NONE)
	{
		object_delete(unit_index);
		return NONE;
	}
	if (seat_count > 0)
	{
		short i;
		for (i = 0; i < seat_count; i++)
			if (unit_enter_seat(unit_index, drop->ship, seats[i])) break;
		if (i == seat_count)
		{
			object_delete(unit_index);
			firefight.spawn_blocked = firefight_drop_has_riders(drop->ship);
			if (!firefight.spawn_blocked)
			{
				object_delete(drop->ship);
				drop->phase = 0;
			}
			return NONE;
		}
	}
	firefight_wake_unit(unit_index, actor_index, team);
	return unit_index;
}

/* Faber's direct_actor_toward_unit, limited to the player target needed by
this encounter. Use the actor's perception/path machinery, not unit teleports. */
static void firefight_pursue(long unit_index)
{
	struct unit_datum *unit = unit_get(unit_index);
	struct actor_datum *actor;
	struct data_iterator iterator;
	struct player_datum *player;
	long target = NONE, prop_index;
	real_point3d target_position;
	long actor_index;
	real nearest = 0.0f;

	actor_index = unit->unit.actor_index != NONE ? unit->unit.actor_index : unit->unit.swarm_actor_index;
	if (actor_index == NONE || TEST_FLAG(unit->object.damage_flags, _object_dead_bit))
		return;
	actor = actor_get(actor_index);
	if (!actor->meta.active)
		return;
	data_iterator_new(&iterator, player_data);
	while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
	{
		struct unit_datum *candidate = (struct unit_datum *)object_try_and_get_and_verify_type(player->unit_index, _object_mask_biped);
		real distance;

		/* Native prop/allegiance updates own faction changes. Do not turn an
		 * ally back into an enemy through Faber's forced pursuit, or follow a
		 * departed player's body after its ownership has changed. */
		if (player->quit_out_of_game || !candidate || candidate->unit.player_index != iterator.datum_index ||
			TEST_FLAG(candidate->object.damage_flags, _object_dead_bit) ||
			!game_team_is_enemy(actor->meta.team_index, candidate->object.owner_team_index))
			continue;
		/* Mounted players store seat-local coordinates. The pursuer is on foot. */
		real_point3d origin;
		object_get_origin(player->unit_index, &origin);
		distance = distance_squared3d(&unit->object.position, &origin);
		if (target == NONE || distance < nearest)
		{
			target_position = origin;
			target = player->unit_index;
			nearest = distance;
		}
	}
	if (target == NONE)
		return;
	actor->external_orders.defending = FALSE;
	actor->emotions.currently_defending = FALSE;
	actor->emotions.forced_to_charge = TRUE;
	actor->state.artificial_combat_status = MAX(actor->state.artificial_combat_status, 4);
	prop_index = prop_get_base_by_unit_index(actor_index, target, TRUE, TRUE);
	if (prop_index != NONE)
	{
		struct prop_datum *prop = prop_try_and_get(prop_index);

		if (prop && prop->state >= _prop_state_uninspected_orphan && prop->state <= _prop_state_inspected_orphan)
		{
			prop_index = prop->parent_prop_index;
			prop = prop_index != NONE ? prop_try_and_get(prop_index) : NULL;
		}
		if (prop && (actor->target.target_prop_index != prop_index || prop->state != _prop_state_acknowledged))
		{
			/* Faber's AI_UNIT_EFFECT_MAGIC_SIGHT. */
			actor_handle_unit_effect(actor_index, prop_index, 3);
			prop = prop_try_and_get(prop_index);
		}
		if (prop && prop->state >= _prop_state_becoming_unacknowledged && prop->state <= _prop_state_acknowledged)
		{
			prop->enemy = TRUE;
			prop->ally = FALSE;
			prop->preferred_target = TRUE;
			prop->ineffability = 3;
			actor->target.target_prop_index = prop_index;
			actor->target.target_type = _actor_target_acknowledged_enemy;
		}
	}
	if (!actor->meta.swarm && !actor->control.path.path.valid && nearest > 3.5f * 3.5f)
	{
		if (prop_index != NONE)
			actor_move_to_prop(actor_index, prop_index, 5.0f);
		else
			actor_move_to_point(actor_index, &target_position, NONE, NONE);
	}
}

/* Recovered encounterless spawners keep their authored allegiance and
 * population. Reuse Faber's pursuit without enrolling a wave. */
void coop_enemies_direct_pursuer(long actor_index, boolean wake)
{
	struct actor_datum *actor = actor_get(actor_index);
	long unit_index = actor->meta.unit_index;
	if (actor->meta.swarm || unit_index == NONE)
		return;
	if (wake)
		firefight_wake_unit(unit_index, actor_index, actor->meta.team_index);
	if (player_data)
		firefight_pursue(unit_index);
}

/* Faber's reserve refill, applied once between waves instead of infinite-ammo
traits. Use the carried weapons' native capacities; normal inventory snapshots
already carry reserve ammunition and battery age to their owners. */
static void firefight_resupply_players(void)
{
	struct data_iterator iterator;
	struct player_datum *player;
	boolean changed = FALSE;

	if (!firefight.resupply)
		return;
	data_iterator_new(&iterator, player_data);
	while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
	{
		struct unit_datum *unit;
		struct game_modes_inventory inventory;
		short slot;

		if (player->quit_out_of_game)
			continue;
		unit = (struct unit_datum *)object_try_and_get_and_verify_type(player->unit_index, _object_mask_biped);
		/* Share the native inventory admission used by recovery: an owned
		 * stowed weapon can have no model parent. This also rejects pending
		 * deaths and stale/transferred slots before any ammunition changes. */
		if (!unit || !game_modes_inventory_capture(iterator.datum_index, &inventory))
			continue;
		for (slot = 0; slot < inventory.weapon_count; slot++)
		{
			struct weapon_datum *weapon = weapon_try_and_get(unit->unit.weapon_object_indices[inventory.weapons[slot].slot]);
			struct weapon_definition *definition;
			short magazine;
			boolean holds_rounds = FALSE;

			if (!weapon)
				continue;
			definition = weapon_definition_get(weapon->definition_index);
			for (magazine = 0; magazine < MIN(definition->weapon.magazines.count, NUMBEROF(weapon->weapon.magazines)); magazine++)
			{
				struct weapon_magazine_definition *capacity = TAG_BLOCK_GET_ELEMENT(
					&definition->weapon.magazines, magazine, struct weapon_magazine_definition);

				if (capacity->rounds_loaded_maximum > 0 || capacity->rounds_total_maximum > 0)
					holds_rounds = TRUE;
				if (capacity->rounds_total_maximum > 0 &&
					weapon->weapon.magazines[magazine].rounds_total < capacity->rounds_total_maximum)
				{
					weapon->weapon.magazines[magazine].rounds_total = capacity->rounds_total_maximum;
					changed = TRUE;
				}
			}
			if (!holds_rounds && weapon->weapon.age > 0.f)
			{
				weapon->weapon.age = 0.f;
				changed = TRUE;
			}
		}
	}
	if (changed)
		firefight_notice("Firefight: carried ammunition resupplied");
}

/* Recovery belongs to the shared Extraction path. Only actual banked returns
 * of every living player may finish the existing encounter early. */
static void firefight_try_evacuation(long now)
{
	if (!coop_enemies_firefight_gear_active() || firefight.phase >= 4 ||
		!extraction_survival_evacuation_ready() || firefight_respawn_pending()) return;
	firefight.phase = 4;
	firefight.victory = TRUE;
	firefight.wipe_deadline = 0;
	firefight.deadline = now + 5 * TICKS_PER_SECOND;
	firefight_notice("Survival: team evacuated - recovered gear secured");
}

/* Spark compiles these named HaloScript entry points into its native map.
 * Their presence reserves wave ownership before any engine director starts. */
char const *coop_enemies_authored_round(void)
{
	static char const *const names[] =
	{
		"gs_firefight", "gs_ff_reset", "gs_ff_bootstrap"
	};
	short script;
	for (script = 0; script < NUMBEROF(names); script++)
		if (hs_find_script_by_name(names[script]) != NONE)
			return names[script];
	return NULL;
}

/* Reuse only retired slots. Live carrier children count against the dispatch
budget, but never consume the remaining director quota. */
static boolean firefight_dispatch(long now, short active)
{
	/* Keep the queue and retry cursor intact across a BSP switch. The caller
	 * still services passengers, outbound flights and wave status. */
	if (global_structure_bsp_index_get() != firefight.spawn_bsp) return TRUE;
	while (firefight.queued && active < firefight.active_limit && now >= firefight.next_spawn)
	{
		short slot = firefight.unit_count;
		long unit;

		if (slot == NUMBEROF(firefight.units))
		{
			for (slot = 0; slot < firefight.unit_count; slot++)
				if (firefight.killed[slot] && firefight_slot_available(slot)) break;
			if (slot == firefight.unit_count) break;
		}
		firefight.spawn_blocked = FALSE;
		unit = firefight_spawn(firefight.dispatched);
		if (firefight.spawn_blocked)
		{
			/* An occupied drop zone is temporary. Keep the wave quota.
			 * Explicit encounters require a fixed actor, so this never
			 * changes a mixed roster or a transport waiting for a seat. */
			if (firefight.team == _game_team_flood && firefight.spawn_encounter[0])
				firefight_authored_origin(NULL);
			else
				firefight.retry_origin = firefight_next_origin(firefight_spawn_pick(firefight.dispatched, firefight.wave));
			firefight.next_spawn = now + TICKS_PER_SECOND;
			return TRUE;
		}
		if (unit == NONE)
		{
			/* Seat discovery can create a craft before placement or actor
			 * creation fails. Never delete an occupied or flying craft. */
			short i;
			for (i = 0; i < NUMBEROF(firefight.drop); ++i)
			{
				struct firefight_drop *drop = &firefight.drop[i];
				if (drop->phase != ff_loading) continue;
				struct unit_datum *craft = object_try_and_get_and_verify_type(drop->ship, _object_mask_vehicle);
				if (!craft || TEST_FLAG(craft->object.damage_flags, _object_dead_bit) ||
					recorded_animation_has_thread(drop->ship)) continue;
				if (!firefight_drop_has_riders(drop->ship))
				{
					object_delete(drop->ship);
					drop->phase = 0;
				}
			}
			firefight.phase = 4;
			firefight.deadline = now + 5 * TICKS_PER_SECOND;
			firefight_notice("Firefight: spawn failed; encounter aborted");
			return FALSE;
		}
		firefight.retry_origin = 0;
		firefight.units[slot] = unit;
		firefight.killed[slot] = FALSE;
		firefight.last_damage_player[slot] = NONE;
		if (slot == firefight.unit_count) firefight.unit_count++;
		firefight.queued--;
		firefight.dispatched++;
		active++;
		firefight.next_spawn = now + firefight.spawn_interval * TICKS_PER_SECOND;
		platform_log("firefight: spawned %08lx", (unsigned long)unit);
	}
	return TRUE;
}

/* Optional native scenario groups. Only the co-op host director owns these.
 * Scripted wave controllers never acquire these handles. */
enum
{
	ff_generator_lost, ff_hold, ff_wave_live, ff_wave_clear, ff_round_clear,
	ff_set_clear, ff_victory, ff_defeat, ff_group_count
};
static short firefight_groups[ff_group_count];
static boolean firefight_groups_bound;

static boolean firefight_bind_groups(void)
{
	static char const *const names[ff_group_count] = {
		"gs_ff_generator_lost", "gs_ff_hold", "gs_ff_wave_live", "gs_ff_wave_clear",
		"gs_ff_round_clear", "gs_ff_set_clear", "gs_ff_victory", "gs_ff_defeat"
	};
	short i;
	for (i = 0; i < ff_group_count; i++)
	{
		if (!device_group_find_named(names[i], &firefight_groups[i]))
		{
			platform_log("Firefight: cannot bind unique device group %s", names[i]);
			return FALSE;
		}
	}
	firefight_groups_bound = TRUE;
	return TRUE;
}

static boolean firefight_input(short input)
{
	short group = firefight_groups[input];
	return group != NONE && device_group_get_value(group) >= .5f;
}

static void firefight_publish_groups(void)
{
	short i;
	boolean cleared = firefight.phase == 3;
	boolean round = cleared && firefight.waves_per_round && firefight.wave % firefight.waves_per_round == 0;
	boolean values[] = { firefight.phase == 2, cleared, round,
		round && firefight.rounds_per_set && (firefight.wave / firefight.waves_per_round) % firefight.rounds_per_set == 0,
		firefight.phase >= 4 && firefight.victory, firefight.phase >= 4 && !firefight.victory };
	for (i = ff_wave_live; i < ff_group_count; i++)
	{
		short group = firefight_groups[i];
		real value = values[i - ff_wave_live] ? 1.f : 0.f;
		if (group != NONE && device_group_get_value(group) != value)
			device_group_set_actual_value(group, value);
	}
}

static void firefight_check_generator(long now)
{
	if (firefight.phase >= 1 && firefight.phase < 4 && firefight_input(ff_generator_lost))
	{
		firefight.phase = 4;
		firefight.victory = FALSE;
		firefight.deadline = now + 5 * TICKS_PER_SECOND;
		firefight_notice("Firefight: defeat - generator destroyed");
	}
}

static void firefight_update(void)
{
	long now = game_time_get();
	short index, dead = 0;

	if (!firefight.script_owner_checked)
	{
		char const *authored = coop_enemies_authored_round();
		firefight.script_owner_checked = TRUE;
		if (authored)
		{
			firefight.enabled = FALSE;
			if (!firefight.scripted_extras)
				coop_enemies.mode = _coop_enemies_none;
			platform_log("firefight: authored script %s found; built-in director disabled", authored);
		}
	}
	if (!firefight.enabled)
		return;
	if (!firefight.phase)
	{
		if (!firefight_groups_bound && !firefight_bind_groups())
		{
			firefight.phase = 4;
			firefight.deadline = now + 5 * TICKS_PER_SECOND;
			firefight_notice("Firefight: invalid objective groups - check map");
			return;
		}
		if (firefight_prepare())
		{
			firefight.phase = 1;
			firefight.wave = 1;
			firefight.deadline = now + 5 * TICKS_PER_SECOND;
			firefight_notice("Firefight: prepare for the wave");
			{
				char text[128];

				snprintf(text, sizeof(text), "Firefight: shared lives remaining %d", (int)firefight.lives);
				firefight_notice(text);
			}
		}
		return;
	}
	firefight_check_generator(now);
	firefight_try_evacuation(now);
	if (firefight.phase < 4 && firefight_check_defeat(now))
	{
		firefight.phase = 4;
		firefight.deadline = now + 5 * TICKS_PER_SECOND;
		firefight_notice("Firefight: defeat - team eliminated, no shared lives");
	}
	/* A wave-clear countdown must not award victory or start reinforcements
	while nobody can act. Recovery or a paid respawn clears this wait;
	actual elimination retains its separate defeat grace. */
	if (firefight.phase < 4 && firefight.wipe_deadline)
	{
		/* Native recordings and seat animations keep running while the
		 * team recovers. Service existing flights without dispatching more. */
		if (firefight.phase == 2) firefight_drop_update(now);
		return;
	}
	if (firefight.phase == 1 && now >= firefight.deadline && !firefight_input(ff_hold))
	{
		short count = firefight_population(firefight.wave);

		firefight.unit_count = 0;
		firefight.queued = count;
		firefight.dispatched = 0;
		firefight.retry_origin = 0;
		firefight.next_spawn = now;
		if (!firefight_dispatch(now, 0)) return;
		firefight.phase = 2;
		firefight.last_status[0] = 0;
		firefight.status_deadline = now + TICKS_PER_SECOND;
		{
			char text[128];

			if (firefight.waves_per_round)
			{
				char wave[64];

				firefight_wave_label(wave, sizeof(wave));
				snprintf(text, sizeof(text), "Firefight: %s - eliminate all enemies", wave);
			}
			else if (firefight.wave_limit)
				snprintf(text, sizeof(text), "Firefight: wave %ld of %ld - eliminate all enemies", firefight.wave, firefight.wave_limit);
			else
				snprintf(text, sizeof(text), "Firefight: survival wave %ld - eliminate all enemies", firefight.wave);
			firefight_notice(text);
		}
	}
	if (firefight.phase == 2)
	{
		boolean roster_cleared;

		for (index = 0; index < firefight.unit_count; index++)
		{
			struct unit_datum *unit = (struct unit_datum *)object_try_and_get_and_verify_type(firefight.units[index], _object_mask_biped);

			if (!firefight.killed[index] && !unit)
			{
				firefight.phase = 4;
				firefight.deadline = now + 5 * TICKS_PER_SECOND;
				firefight_notice("Firefight: enemy lost; encounter aborted");
				return;
			}
			if (!firefight.killed[index] && unit->object.parent_object_index == NONE && now % 15 == 0)
				firefight_pursue(firefight.units[index]);
			if (firefight.killed[index])
			{
				/* A carrier dies before its animation destroys it and releases
				children. Keep the wave open until that native spawn is resolved. */
				if (firefight_spawn_pending(unit))
					continue;
				dead++;
			}
		}
		/* Dispatch may replace a retired carrier slot without growing the
		 * roster. Compare deaths and queue state from the same snapshot. */
		roster_cleared = !firefight.queued && dead == firefight.unit_count;
		if (firefight.queued)
		{
			if (!firefight_dispatch(now, (short)(firefight.unit_count - dead))) return;
		}
		if (!firefight_drop_update(now)) return;
		if (roster_cleared && !firefight.drop[0].phase && !firefight.drop[1].phase)
		{
			long clear_seconds = firefight_wave_clear_seconds();
			char text[128];

			firefight.phase = 3;
			firefight.deadline = now + clear_seconds * TICKS_PER_SECOND;
			firefight_equipment_reports();
			if (clear_seconds > 3)
				snprintf(text, sizeof(text), "Firefight: %s cleared - team score %ld",
					clear_seconds == 7 ? "set" : "round", firefight.score);
			else
				snprintf(text, sizeof(text), "Firefight: wave %ld cleared - team score %ld", firefight.wave, firefight.score);
			firefight_notice(text);
		}
		else if (now >= firefight.status_deadline)
		{
			char text[128];

			/* Existing reliable notices reach every peer; send only changed
			counts, at most once a second, without a new HUD-state protocol. */
			firefight_format_status(text, sizeof(text));
			if (strcmp(text, firefight.last_status))
			{
				strcpy(firefight.last_status, text);
				firefight_notice(text);
			}
			firefight.status_deadline = now + TICKS_PER_SECOND;
		}
	}
	if (firefight_wave_clear_ready(now))
	{
		if (!firefight.wave_limit || firefight.wave < firefight.wave_limit)
		{
			firefight_resupply_players();
			if (firefight.wave < LONG_MAX)
				firefight.wave++;
			csmemset(firefight.killed, 0, sizeof(firefight.killed));
			firefight.unit_count = 0;
			firefight.phase = 1;
			firefight.deadline = now + 5 * TICKS_PER_SECOND;
			firefight_notice("Firefight: reinforcements incoming");
		}
		else
		{
			firefight.phase = 4;
			firefight.victory = TRUE;
			firefight.deadline = now + 5 * TICKS_PER_SECOND;
			{
				char text[128];

				if (firefight.wave_limit == 3)
					snprintf(text, sizeof(text), "Firefight: victory - three waves cleared, team score %ld", firefight.score);
				else
					snprintf(text, sizeof(text), "Firefight: victory - %ld waves cleared, team score %ld", firefight.wave, firefight.score);
				firefight_notice(text);
			}
		}
	}
	if (firefight.phase == 4)
	{
		/* Evacuation or defeat can interrupt an empty dropship on
		 * approach or after the final seat exit. Finish that flight while
		 * settlement waits, without changing the result or delaying return. */
		for (index = 0; index < NUMBEROF(firefight.drop); ++index)
		{
			struct firefight_drop *drop = &firefight.drop[index];
			if (drop->phase != ff_inbound && drop->phase != ff_unloading && drop->phase != ff_outbound) continue;
			if (!object_try_and_get_and_verify_type(drop->ship, _object_mask_vehicle) ||
				firefight_drop_has_riders(drop->ship) ||
				(drop->phase == ff_unloading && recorded_animation_has_thread(drop->ship))) continue;
			/* Settlement may outlast a failed departure. Allow recovery
			 * through the authored deadline, then retire only an idle,
			 * empty craft. Never interrupt a recording or move a rider. */
			if (!firefight_drop_tick(drop, now) && now >= drop->deadline &&
				!recorded_animation_has_thread(drop->ship) && !firefight_drop_has_riders(drop->ship))
			{
				object_delete(drop->ship);
				drop->phase = 0;
			}
		}
	}
	if (firefight.phase == 4 && now >= firefight.deadline && !extraction_survival_settlement_pending())
	{
		firefight.phase = 5;
		/* The main loop owns the world/lobby transition. */
		main_won_map();
	}
}

/* Local Bigger Battles adapted from erin.cena, OpenH1/goath1
 * 91ee2090d7e40c8456dd149202e3cbc4668a7afa (AGPL-3.0-or-later).
 * Local games must never inherit co-op host rules or run the wave director. */
static boolean coop_enemies_local_campaign(void)
{
	return game_connection() == _game_connection_local && !stubbs_mode_active() &&
		global_scenario_try_and_get() && global_scenario_get()->type == _scenario_type_solo &&
		!game_engine_running() && !extraction_owns_map();
}

static void coop_enemies_set_battles(long multiplier)
{
	coop_enemies.local_service_scale = 0;
	coop_enemies.multiplier = multiplier == 2 || multiplier == 3 ? (short)multiplier : 1;
	coop_enemies.mode = coop_enemies.multiplier > 1 ? _coop_enemies_multiplier : _coop_enemies_none;
}

static boolean coop_enemies_on(
	void)
{
	if (game_connection() == _game_connection_local)
	{
		if (coop_enemies.mode == _coop_enemies_none || !coop_enemies_local_campaign())
			return FALSE;
		/* The scheduler resolves script ownership once per level. Early
		 * placements still check directly until the scheduler has run. */
		if (coop_enemies.local_service_scale)
			return coop_enemies.local_service_scale > 1;
		return !coop_enemies_authored_round();
	}
	/* A startup script can place a squad before the first director tick. */
	return coop_enemies.mode != _coop_enemies_none && coop_enemies_host() &&
		(firefight.script_owner_checked || firefight.scripted_extras || !coop_enemies_authored_round());
}

/* the players in the game, every machine's: the network game's (a level
places its first enemies before the players' units are made, as it loads:
game_initialize_for_new_map) */
static short coop_enemies_player_count(
	void)
{
	struct network_game *game = network_game_get_game();
	short count = 0;
	short index;

	for (index = 0; game && index < HALO_PORT_MAXIMUM_NETWORK_PLAYERS; index++)
	{
		if (network_player_is_valid(&game->players[index]))
			count++;
	}
	return count;
}

/* what a spot is tested against: the level, and the objects that block
the way (crates and other scenery, machines, vehicles) */
#define SPREAD_COLLISION_FLAGS (FLAG(_collision_test_structure_bit) | FLAG(_collision_test_objects_bit) | \
	_collision_test_objects_sight_blocking_flags | FLAG(_collision_test_front_facing_surfaces_bit) | \
	FLAG(_collision_test_back_facing_surfaces_bit))

/* whether anything is in the way from `from`, along `vector` */
static boolean coop_enemies_blocked(
	real_point3d const *from,
	real_vector3d const *vector)
{
	struct collision_result collision;

	return collision_test_vector(SPREAD_COLLISION_FLAGS, from, vector, NONE, &collision);
}

/* the floor under a point, looked for from SPREAD_STEP_HEIGHT above it to
SPREAD_FLOOR_DIFFERENCE below it */
static boolean coop_enemies_floor(
	real_point3d const *point,
	real_point3d *floor)
{
	struct collision_result collision;
	real_point3d from = *point;
	real_vector3d down = { 0.0f, 0.0f, -(2.0f * SPREAD_STEP_HEIGHT + SPREAD_FLOOR_DIFFERENCE) };

	from.z += SPREAD_STEP_HEIGHT;
	if (!collision_test_vector(SPREAD_COLLISION_FLAGS, &from, &down, NONE, &collision))
		return FALSE;
	*floor = collision.point;
	return TRUE;
}

struct coop_size
{
	real radius;
	real height;
};

static void coop_enemies_unit_size(
	long unit_definition_index,
	struct coop_size *size)
{
	size->radius = SPREAD_DEFAULT_RADIUS;
	size->height = SPREAD_DEFAULT_HEIGHT;
	if (unit_definition_index != NONE &&
		object_definition_get(unit_definition_index)->object.type == _object_type_biped)
	{
		struct biped_definition *definition = biped_definition_get(unit_definition_index);

		if (definition->biped.collision_radius > 0.0f)
			size->radius = definition->biped.collision_radius;
		if (definition->biped.collision_height_standing > 0.0f)
			size->height = definition->biped.collision_height_standing;
	}
}

/* whether one of coop_spread's standers is in the way of an enemy of
`radius` standing at `point` */
static boolean coop_enemies_stander_near(
	real_point3d const *point,
	real radius)
{
	short index;

	for (index = 0; index < coop_spread.stander_count; index++)
	{
		struct coop_stander const *stander = &coop_spread.standers[index];
		real dx = stander->position.x - point->x;
		real dy = stander->position.y - point->y;
		real clearance = stander->radius + radius + SPREAD_MARGIN;

		if (fabsf(stander->position.z - point->z) < SPREAD_STANDER_HEIGHT &&
			dx * dx + dy * dy < clearance * clearance)
		{
			return TRUE;
		}
	}
	return FALSE;
}

static void coop_enemies_stander_add(
	real_point3d const *point,
	real radius)
{
	if (coop_spread.stander_count < MAXIMUM_STANDERS)
	{
		coop_spread.standers[coop_spread.stander_count].position = *point;
		coop_spread.standers[coop_spread.stander_count].radius = radius;
		coop_spread.stander_count++;
	}
}

/* Whether a spot on the floor is out of the level, inside a vehicle, or
too near a biped: with a size, coop_spread's (the bipeds near the
squad and the enemies placed since, whether or not they are in the
level's clusters yet); else the bipeds there, within SPREAD_SEARCH_RADIUS */
static boolean coop_enemies_occupied(
	real_point3d const *floor,
	struct coop_size const *size)
{
	real_point3d body = { floor->x, floor->y, floor->z + SPREAD_STEP_HEIGHT };
	struct location location;
	long object_indices[32];
	short object_count;
	short index;

	if (size && coop_enemies_stander_near(floor, size->radius))
		return TRUE;
	scenario_location_from_point(&location, &body);
	if (location.cluster_index == NONE)
		return TRUE;
	object_count = objects_in_sphere(0, (size ? 0 : _object_mask_biped) | _object_mask_vehicle, &location,
		&body, SPREAD_SEARCH_RADIUS + (size ? size->radius : 0.0f), object_indices, NUMBEROF(object_indices));
	/* A full query may omit another living actor; do not call that empty. */
	if (object_count >= NUMBEROF(object_indices))
		return TRUE;
	for (index = 0; index < object_count; index++)
	{
		struct object_datum *object = object_get(object_indices[index]);

		if (object->object.type == _object_type_vehicle)
		{
			if (point_in_sphere(&body, &object->object.bounding_sphere_center, object->object.bounding_sphere_radius))
				return TRUE;
		}
		else if (!TEST_FLAG(object->object.damage_flags, _object_dead_bit))
		{
			real dx = object->object.position.x - floor->x;
			real dy = object->object.position.y - floor->y;

			if (dx * dx + dy * dy < SPREAD_CLEARANCE * SPREAD_CLEARANCE)
				return TRUE;
		}
	}
	return FALSE;
}

/* Whether an enemy can stand at `spot`: reachable from `from` (beside the
starting location; NULL: not looked at, a firing position the AI walks to)
with nothing in the way, a floor within `SPREAD_FLOOR_DIFFERENCE` of
`floor_height`, room above it for the enemy, and nobody there. The floor
goes in `position`. */
static boolean coop_enemies_spot_free(
	real_point3d const *from,
	real_point3d const *spot,
	real floor_height,
	struct coop_size const *size,
	real_point3d *position)
{
	real_vector3d up = { 0.0f, 0.0f, size ? size->height : SPREAD_HEADROOM };
	real_point3d floor;
	real_point3d feet;

	/* (level, at step height: down to the starting location's floor, a spot
	whose floor is a little higher would end the look inside it) */
	if (from)
	{
		real_vector3d way = { spot->x - from->x, spot->y - from->y, 0.0f };

		if (coop_enemies_blocked(from, &way))
			return FALSE;
	}
	if (!coop_enemies_floor(spot, &floor) || fabsf(floor.z - floor_height) > SPREAD_FLOOR_DIFFERENCE)
		return FALSE;
	/* (headroom is checked from just above the floor, so the floor itself
	doesn't count as in the way) */
	feet = floor;
	feet.z += 0.1f;
	if (coop_enemies_blocked(&feet, &up) || coop_enemies_occupied(&floor, size))
		return FALSE;
	*position = floor;
	return TRUE;
}

static boolean coop_enemies_air_position(
	real_point3d const *origin,
	short number,
	struct coop_size const *size,
	real_point3d *position)
{
	real spacing = MAX(SPREAD_SPACING, 2.0f * size->radius + SPREAD_MARGIN);
	short ring;

	for (ring = 0; ring < SPREAD_RINGS; ring++)
	{
		short place_count = (short)(SPREAD_PLACES_PER_RING * (ring + 1));
		real radius = spacing * (real)(ring + 1);
		short place;

		for (place = 0; place < place_count; place++)
		{
			short around = (short)((number + place) % place_count);
			real angle = (real)around * (_pi * 2.0f / (real)place_count);
			real_vector3d way = { (real)cos(angle) * radius, (real)sin(angle) * radius, 0.0f };
			real_point3d spot = { origin->x + way.i, origin->y + way.j, origin->z };
			struct location location;

			scenario_location_from_point(&location, &spot);
			if (location.cluster_index == NONE || coop_enemies_blocked(origin, &way) ||
				coop_enemies_stander_near(&spot, size->radius))
			{
				continue;
			}
			*position = spot;
			return TRUE;
		}
	}
	return FALSE;
}

/* The nearest of an encounter's firing positions to `origin`, within
FIRING_POSITION_REACH and on its floor, with nobody there (coop_spread's
standers), for an enemy of `size`; where the level's structure is loaded,
with its floor and room to stand (coop_enemies_spot_free, but not the way
from `origin`: the AI's own places, which it walks between). FALSE if none. */
static boolean coop_enemies_firing_position(
	struct encounter_definition const *encounter_definition,
	real_point3d const *origin,
	struct coop_size const *size,
	real_point3d *position)
{
	real best_distance = FIRING_POSITION_REACH * FIRING_POSITION_REACH;
	boolean found = FALSE;
	short index;

	for (index = 0; index < encounter_definition->firing_positions.count; index++)
	{
		struct firing_position_definition const *firing_position = TAG_BLOCK_GET_ELEMENT(
			&encounter_definition->firing_positions, index, struct firing_position_definition);
		real dx = firing_position->position.x - origin->x;
		real dy = firing_position->position.y - origin->y;
		real distance = dx * dx + dy * dy;
		real_point3d spot;

		if (distance >= best_distance ||
			fabsf(firing_position->position.z - origin->z) > FIRING_POSITION_FLOOR_DIFFERENCE ||
			coop_enemies_stander_near(&firing_position->position, size->radius))
		{
			continue;
		}
		spot = firing_position->position;
		if (!coop_enemies_spot_free(NULL, &firing_position->position, firing_position->position.z,
			size, &spot))
		{
			continue;
		}
		best_distance = distance;
		*position = spot;
		found = TRUE;
	}
	return found;
}

/* coop_spread begun for a squad's extra enemies: the places found taken
forgotten, and the standers gathered (the living bipeds near the squad's
starting locations, and every starting location of the encounter, kept
free for the squads placed after this one) */
static void coop_enemies_spread_begin(
	long encounter_index,
	short squad_index,
	struct encounter_definition const *encounter_definition,
	struct squad_definition const *squad_definition)
{
	real_rectangle3d bounds;
	struct object_iterator iterator;
	struct unit_datum *unit;
	short squad_number, index;

	coop_spread.encounter_index = encounter_index;
	coop_spread.squad_index = squad_index;
	coop_spread.time = game_time_get();
	coop_spread.radius = 0.0f;
	coop_spread.full = 0;
	coop_spread.stander_count = 0;
	csmemset(coop_spread.taken, 0, sizeof(coop_spread.taken));

	bounds.x0 = bounds.y0 = bounds.z0 = 1e30f;
	bounds.x1 = bounds.y1 = bounds.z1 = -1e30f;
	for (index = 0; index < squad_definition->starting_locations.count; index++)
	{
		real_point3d const *point = &TAG_BLOCK_GET_ELEMENT(&squad_definition->starting_locations, index,
			struct actor_starting_location)->position;

		bounds.x0 = MIN(bounds.x0, point->x - SPREAD_NEARBY);
		bounds.x1 = MAX(bounds.x1, point->x + SPREAD_NEARBY);
		bounds.y0 = MIN(bounds.y0, point->y - SPREAD_NEARBY);
		bounds.y1 = MAX(bounds.y1, point->y + SPREAD_NEARBY);
		bounds.z0 = MIN(bounds.z0, point->z - SPREAD_NEARBY);
		bounds.z1 = MAX(bounds.z1, point->z + SPREAD_NEARBY);
	}
	object_iterator_new(&iterator, _object_mask_biped, 0);
	while ((unit = (struct unit_datum *)object_iterator_next(&iterator)) != NULL)
	{
		real_point3d const *point = &unit->object.position;
		struct coop_size size;

		if (TEST_FLAG(unit->object.damage_flags, _object_dead_bit) || unit->object.parent_object_index != NONE ||
			point->x < bounds.x0 || point->x > bounds.x1 || point->y < bounds.y0 || point->y > bounds.y1 ||
			point->z < bounds.z0 || point->z > bounds.z1)
		{
			continue;
		}
		coop_enemies_unit_size(unit->definition_index, &size);
		coop_enemies_stander_add(point, size.radius);
	}
	for (squad_number = 0; squad_number < encounter_definition->squads.count; squad_number++)
	{
		struct squad_definition const *squad = TAG_BLOCK_GET_ELEMENT(&encounter_definition->squads, squad_number,
			struct squad_definition);

		for (index = 0; index < squad->starting_locations.count; index++)
		{
			real_point3d const *start = &TAG_BLOCK_GET_ELEMENT(&squad->starting_locations, index,
				struct actor_starting_location)->position;

			if (start->x >= bounds.x0 && start->x <= bounds.x1 && start->y >= bounds.y0 &&
				start->y <= bounds.y1 && start->z >= bounds.z0 && start->z <= bounds.z1)
				coop_enemies_stander_add(start, SPREAD_DEFAULT_RADIUS);
		}
	}
}

/* Deterministic facing from g0atbutt, OpenH1/goath1 #829
 * 8487ec0de018c3484a23382ceee2f4a024de8655. No simulation RNG draw. */
static real coop_enemies_facing_offset(
	long encounter_index,
	short squad_index,
	short extra_number)
{
	unsigned int hash = ((unsigned int)DATUM_INDEX_TO_ABSOLUTE_INDEX(encounter_index) * 73856093U) ^
		((unsigned int)squad_index * 19349663U) ^ ((unsigned int)extra_number * 83492791U);

	hash *= 2654435761U;
	hash ^= hash >> 15;
	return FACING_VARIATION * (2.0f * (real)(hash % 1024) / 1023.0f - 1.0f);
}

boolean coop_enemies_extra_location(
	long encounter_index,
	short squad_index,
	short starting_location_index,
	short extra_number,
	struct actor_variant_definition const *variant,
	struct actor_starting_location *location)
{
	struct encounter_definition *encounter_definition = TAG_BLOCK_GET_ELEMENT(&global_scenario_get()->ai_encounters,
		DATUM_INDEX_TO_ABSOLUTE_INDEX(encounter_index), struct encounter_definition);
	struct squad_definition *squad_definition = TAG_BLOCK_GET_ELEMENT(&encounter_definition->squads, squad_index,
		struct squad_definition);
	short count = squad_definition->starting_locations.count;
	struct actor_starting_location *starting_location;
	struct coop_size size;
	real_point3d floor;
	short tried;

	if (!VALID_INDEX(starting_location_index, count))
		return FALSE;
	if (extra_number == 1 || coop_spread.encounter_index != encounter_index ||
		coop_spread.squad_index != squad_index || coop_spread.time != game_time_get())
	{
		coop_enemies_spread_begin(encounter_index, squad_index, encounter_definition, squad_definition);
	}
	starting_location = TAG_BLOCK_GET_ELEMENT(&squad_definition->starting_locations, starting_location_index,
		struct actor_starting_location);
	coop_enemies_unit_size(variant->unit_reference.index, &size);
	/* A full reservation table cannot safely account for another placement. */
	if (coop_spread.stander_count >= MAXIMUM_STANDERS)
		return FALSE;
	/* A lower ceiling may still fit a shorter actor of the same width. */
	if (size.radius != coop_spread.radius || size.height != coop_spread.height)
	{
		coop_spread.radius = size.radius;
		coop_spread.height = size.height;
		coop_spread.full = 0;
		csmemset(coop_spread.taken, 0, sizeof(coop_spread.taken));
	}
	*location = *starting_location;
	location->facing += coop_enemies_facing_offset(encounter_index, squad_index, extra_number);
	/* (one that starts in the air: on rings around it at its height) */
	if (!coop_enemies_floor(&starting_location->position, &floor))
	{
		if (!coop_enemies_air_position(&starting_location->position, extra_number, &size, &location->position) &&
			!coop_enemies_firing_position(encounter_definition, &starting_location->position, &size,
				&location->position))
		{
			return FALSE;
		}
		coop_enemies_stander_add(&location->position, size.radius);
		return TRUE;
	}
	/* (free ground around its starting location, else around the squad's
	others in turn) */
	for (tried = 0; tried < count; tried++)
	{
		short candidate_index = (short)((starting_location_index + tried) % count);
		struct actor_starting_location *candidate = TAG_BLOCK_GET_ELEMENT(&squad_definition->starting_locations,
			candidate_index, struct actor_starting_location);
		boolean tracked = candidate_index < MAXIMUM_SPREAD_LOCATIONS;

		if (tracked && TEST_FLAG(coop_spread.full, candidate_index))
			continue;
		if (coop_enemies_spread_clear(&candidate->position, extra_number,
			tracked ? coop_spread.taken[candidate_index] : NULL, &location->position, NULL, 0, &size))
		{
			break;
		}
		if (tracked)
			SET_FLAG(coop_spread.full, candidate_index, TRUE);
	}
	/* (else the nearest free firing position; else, for a swarm, free room
	around it, whatever the ground; else none) */
	if (tried == count &&
		!coop_enemies_firing_position(encounter_definition, &starting_location->position, &size, &location->position) &&
		!(variant->actor_reference.index != NONE &&
			TEST_FLAG(actor_definition_get(variant->actor_reference.index)->flags, _actor_definition_swarm_actor_bit) &&
			coop_enemies_air_position(&starting_location->position, extra_number, &size, &location->position)))
	{
		return FALSE;
	}
	coop_enemies_stander_add(&location->position, size.radius);
	return TRUE;
}

static struct coop_riding_vehicle *coop_enemies_riding_vehicle(
	long vehicle_index,
	boolean create)
{
	short index;

	for (index = 0; index < coop_enemies.vehicle_count; index++)
	{
		if (coop_enemies.vehicles[index].vehicle_index == vehicle_index)
			return &coop_enemies.vehicles[index];
	}
	if (!create || coop_enemies.vehicle_count >= MAXIMUM_RIDING_VEHICLES)
		return NULL;
	csmemset(&coop_enemies.vehicles[coop_enemies.vehicle_count], 0, sizeof(coop_enemies.vehicles[0]));
	coop_enemies.vehicles[coop_enemies.vehicle_count].vehicle_index = vehicle_index;
	return &coop_enemies.vehicles[coop_enemies.vehicle_count++];
}

/* the riders kept for a vehicle forgotten, and the vehicle with them */
static void coop_enemies_forget_vehicle(
	short vehicle_number)
{
	long vehicle_index = coop_enemies.vehicles[vehicle_number].vehicle_index;
	short index, kept = 0;

	for (index = 0; index < coop_enemies.rider_count; index++)
	{
		if (coop_enemies.riders[index].vehicle_index != vehicle_index)
			coop_enemies.riders[kept++] = coop_enemies.riders[index];
	}
	coop_enemies.rider_count = kept;
	coop_enemies.vehicles[vehicle_number] = coop_enemies.vehicles[--coop_enemies.vehicle_count];
}

/* whether a vehicle's seated riders have begun to get out: one alive and
out of it (one killed in its seat is not getting out) */
static boolean coop_enemies_riders_getting_out(
	struct coop_riding_vehicle const *vehicle)
{
	short index;

	for (index = 0; index < vehicle->seated_count; index++)
	{
		struct object_datum *unit = object_try_and_get_and_verify_type(vehicle->seated_unit_indices[index],
			_object_mask_unit);

		if (unit && !TEST_FLAG(unit->object.damage_flags, _object_dead_bit) &&
			unit->object.parent_object_index != vehicle->vehicle_index)
		{
			return TRUE;
		}
	}
	return FALSE;
}

/* where a vehicle's `number`th kept rider is placed: beside one of the
riders who got out of it (where it is now: out of the vehicle, in the
open), a ring further about them each round; else at a seat's marker, else
the vehicle's place */
static void coop_enemies_rider_place(
	struct coop_riding_vehicle const *vehicle,
	short number,
	real_point3d *position,
	real *facing)
{
	struct object_datum *object = object_get(vehicle->vehicle_index);
	struct unit_definition *definition = unit_definition_get(object->definition_index);
	long out_unit_indices[MAXIMUM_SEATED_RIDERS];
	short out_count = 0;
	short index, round;
	real angle;
	real_point3d spread;

	*position = object->object.position;
	*facing = (real)atan2(object->object.forward.j, object->object.forward.i);
	for (index = 0; index < vehicle->seated_count; index++)
	{
		struct object_datum *unit = object_try_and_get_and_verify_type(vehicle->seated_unit_indices[index],
			_object_mask_unit);

		if (unit && !TEST_FLAG(unit->object.damage_flags, _object_dead_bit) &&
			unit->object.parent_object_index != vehicle->vehicle_index)
		{
			out_unit_indices[out_count++] = vehicle->seated_unit_indices[index];
		}
	}
	if (out_count > 0)
	{
		*position = object_get(out_unit_indices[number % out_count])->object.position;
		round = (short)(number / out_count);
	}
	else
	{
		struct object_marker marker;

		round = number;
		if (vehicle->seated_count > 0 && VALID_INDEX(vehicle->seat_indices[0], definition->unit.seats.count))
		{
			struct unit_seat *seat = TAG_BLOCK_GET_ELEMENT(&definition->unit.seats, vehicle->seat_indices[0],
				struct unit_seat);

			if (seat->marker_name[0] &&
				object_get_marker_by_name(vehicle->vehicle_index, seat->marker_name, &marker, 1) > 0)
			{
				*position = marker.matrix.position;
			}
		}
	}
	/* free ground around that spot, as the squad's own extra enemies get;
	failing that, a ring around it, further out each round */
	if (coop_enemies_spread_position(position, (short)(number + 1), NULL, &spread))
	{
		*position = spread;
		return;
	}
	angle = (real)number * (_pi * 2.0f / SPREAD_PLACES_PER_RING);
	position->x += (real)cos(angle) * RIDER_SPACING * (real)(round / SPREAD_PLACES_PER_RING + 1);
	position->y += (real)sin(angle) * RIDER_SPACING * (real)(round / SPREAD_PLACES_PER_RING + 1);
}

/* ---------- public code */

void coop_enemies_new_game(
	void)
{
	char const *mode = config_string("network.coop_enemies_mode");
	char const *actor = config_string("network.firefight_actor");
	char const *spawn = config_string("network.firefight_spawn_encounter");
	long wave_limit = config_integer("network.firefight_wave_limit");
	long initial_enemies = config_integer("network.firefight_initial_enemies");
	long wave_growth = config_integer("network.firefight_wave_growth");
	long waves_per_round = config_integer("network.firefight_waves_per_round");
	long rounds_per_set = config_integer("network.firefight_rounds_per_set");

	profile_riders_pending = FALSE;
	saved_rider_tick = NONE;
	csmemset(&coop_enemies, 0, sizeof(coop_enemies));
	firefight_groups_bound = FALSE;
	csmemset(&firefight, 0, sizeof(firefight));
	csmemset(firefight.respawn_players, NONE, sizeof(firefight.respawn_players));
	if (game_connection() == _game_connection_local)
	{
		char const *choice = config_string("campaign.bigger_battles");
		coop_enemies_set_battles(choice && !strcmp(choice, "3x") ? 3 : choice && !strcmp(choice, "2x") ? 2 : 1);
		return;
	}
	firefight.enabled = config_boolean("network.firefight_encounter") != 0;
	firefight.resupply = config_boolean("network.firefight_resupply") != 0;
	firefight.scripted_extras = config_boolean("network.firefight_scripted_extras") != 0;
	/* Map-start host rules only. Invalid values retain the default encounter;
	   zero waves follows Faber's endless policy, not an empty free victory. */
	firefight.wave_limit = wave_limit >= 0 && wave_limit <= 999 ? wave_limit : 3;
	firefight.waves_per_round = waves_per_round > 0 && waves_per_round <= 32 ? (short)waves_per_round : 0;
	firefight.rounds_per_set = rounds_per_set > 0 && rounds_per_set <= 32 ? (short)rounds_per_set : 0;
	/* Extraction admits endless gear only with a valid native evacuation hub. */
	firefight.gear = config_boolean("network.firefight_gear");
	firefight.initial_enemies = initial_enemies >= 1 && initial_enemies <= FIREFIGHT_MAX_TRACKED_ENEMIES ?
		(short)initial_enemies : FIREFIGHT_INITIAL_ENEMIES;
	firefight.wave_growth = wave_growth >= 0 && wave_growth <= FIREFIGHT_MAX_TRACKED_ENEMIES ?
		(short)wave_growth : 0;
	firefight.mix = (short)PIN(config_integer("network.firefight_mix"), 0, 8);
	firefight.require_airlift = config_boolean("network.firefight_require_airlift") != 0;
	firefight.origin_mode = (short)PIN(config_integer("network.firefight_origin"), 0, 2);
	firefight.leader_every = (short)PIN(config_integer("network.firefight_leader_every"), 0, 999);
	firefight.active_limit = (short)PIN(config_integer("network.firefight_active_limit"), 1, FIREFIGHT_MAX_TRACKED_ENEMIES);
	firefight.spawn_interval = (short)PIN(config_integer("network.firefight_spawn_interval"), 0, 60);
	firefight.points_per_kill = (short)PIN(config_integer("network.firefight_points_per_kill"), 0, 10000);
	firefight.initial_lives = (short)PIN(config_integer("network.firefight_lives"), 0, 99);
	firefight.lives = firefight.initial_lives;
	firefight.selection_valid = strlen(actor) < sizeof(firefight.actor_path) && strlen(spawn) < sizeof(firefight.spawn_encounter);
	if (firefight.selection_valid)
	{
		strcpy(firefight.actor_path, actor);
		strcpy(firefight.spawn_encounter, spawn);
	}
	/* (an amount past Server Setup's, as it shows it: its nearest choice's
	end) */
	coop_enemies.percent = (short)PIN(config_integer("network.coop_enemies"), COOP_ENEMIES_MINIMUM_PERCENT,
		COOP_ENEMIES_MAXIMUM_PERCENT);
	coop_enemies.multiplier = (short)PIN(config_integer("network.coop_enemies_multiplier"),
		COOP_ENEMIES_MINIMUM_MULTIPLIER, COOP_ENEMIES_MAXIMUM_MULTIPLIER);
	coop_enemies.mode = !strcmp(mode, "per_player") ? _coop_enemies_per_player :
		!strcmp(mode, "multiplier") ? _coop_enemies_multiplier : _coop_enemies_none;
}

static void coop_enemies_copy_riders(struct coop_enemy_state *to, struct coop_enemy_state const *from)
{
	to->vehicle_count = from->vehicle_count;
	to->rider_count = from->rider_count;
	to->waiting_count = from->waiting_count;
	csmemcpy(to->waiting, from->waiting, from->waiting_count * sizeof(from->waiting[0]));
	csmemcpy(to->vehicles, from->vehicles, from->vehicle_count * sizeof(from->vehicles[0]));
	csmemcpy(to->riders, from->riders, from->rider_count * sizeof(from->riders[0]));
}

void coop_enemies_checkpoint_saved(void)
{
	/* Commit only after a successful world save. Even an empty queue
	 * supersedes the previous checkpoint, including a save at the same tick. */
	profile_riders_pending = FALSE;
	saved_rider_tick = NONE;
	if (coop_enemies_host() && !firefight.enabled && (coop_enemies.rider_count || coop_enemies.waiting_count))
	{
		coop_enemies_copy_riders(&saved_riders, &coop_enemies);
		saved_rider_tick = game_time_get();
	}
}

/* FRCOOP02 puts active passengers and deferred squads before vehicle homes.
 * Use aligned scalar copies, never actor pointers, padding or unused seats.
 * The host record already covers this section with its payload CRC. */
enum { RIDER_PROFILE_WORDS = 3 + MAXIMUM_RIDING_VEHICLES * (5 + 2 * MAXIMUM_SEATED_RIDERS)
	+ 4 * MAXIMUM_KEPT_RIDERS + 2 * MAXIMUM_WAITING_EXTRAS };

static long coop_enemies_queue_write(struct coop_enemy_state const *state, void *out, long capacity, long tick)
{
	long words[RIDER_PROFILE_WORDS], n = 1;
	short i, j;
	if (!state->rider_count && !state->waiting_count)
		return 0;
	words[n++] = state->vehicle_count;
	words[n++] = state->rider_count;
	for (i = 0; i < state->vehicle_count; ++i)
	{
		struct coop_riding_vehicle const *v = &state->vehicles[i];
		words[n++] = v->vehicle_index;
		words[n++] = v->releasing;
		words[n++] = v->released_count;
		words[n++] = v->releasing && v->next_release_time > tick ? v->next_release_time - tick : 0;
		words[n++] = v->seated_count;
		for (j = 0; j < v->seated_count; ++j)
		{
			words[n++] = v->seated_unit_indices[j];
			words[n++] = v->seat_indices[j];
		}
	}
	for (i = 0; i < state->rider_count; ++i)
	{
		struct coop_kept_rider const *r = &state->riders[i];
		words[n++] = r->vehicle_index;
		words[n++] = r->variant_definition_index;
		words[n++] = r->encounter_index;
		/* The low 15 bits are a nonnegative native squad index. */
		words[n++] = r->squad_index | (r->extra ? 0x8000L : 0);
	}
	/* Optional tail within the existing bounded, checksummed section. */
	for (i = 0; i < state->waiting_count; ++i)
	{
		struct coop_waiting_extra const *w = &state->waiting[i];
		words[n++] = w->encounter_index;
		words[n++] = ((long)w->squad_index << 16) | w->extra_number;
	}
	words[0] = n;
	if (capacity < (long)(n * sizeof(long)))
		return NONE;
	csmemcpy(out, words, n * sizeof(long));
	return (long)(n * sizeof(long));
}

long coop_enemies_profile_write(void *out, long capacity, long tick)
{
	if (saved_rider_tick == NONE || saved_rider_tick != tick || !coop_enemies_host())
		return 0;
	return coop_enemies_queue_write(&saved_riders, out, capacity, tick);
}

static boolean coop_rider_handle_valid(long index)
{
	return index != NONE && (index >> 16) != 0 &&
		DATUM_INDEX_TO_ABSOLUTE_INDEX(index) < MAXIMUM_OBJECTS_PER_MAP;
}

long coop_enemies_profile_read(void const *in, long bytes, long tick, boolean apply)
{
	struct coop_enemy_state queue;
	long words[RIDER_PROFILE_WORDS], count, n = 3;
	short i, j;
	if (!in || bytes < (long)(3 * sizeof(long)) || tick < 0 || tick > 0x7fffffffL - RIDER_RELEASE_TICKS ||
		(!coop_enemies_host() && !coop_enemies_local_campaign()))
		return NONE;
	csmemcpy(&count, in, sizeof(count));
	if (count < 3 || count > RIDER_PROFILE_WORDS || count > bytes / (long)sizeof(long))
		return NONE;
	csmemcpy(words, in, count * sizeof(long));
	if (words[1] < 0 || words[1] > MAXIMUM_RIDING_VEHICLES || words[2] < 0 || words[2] > MAXIMUM_KEPT_RIDERS ||
		(words[2] && !words[1]))
		return NONE;
	csmemset(&queue, 0, sizeof(queue));
	queue.vehicle_count = (short)words[1];
	queue.rider_count = (short)words[2];
	for (i = 0; i < queue.vehicle_count; ++i)
	{
		struct coop_riding_vehicle *v = &queue.vehicles[i];
		if (n + 5 > count || !coop_rider_handle_valid(words[n]) ||
			(words[n+1] != 0 && words[n+1] != 1) || words[n+2] < 0 || words[n+2] > 32767 - queue.rider_count ||
			words[n+3] < 0 || words[n+3] > RIDER_RELEASE_TICKS ||
			words[n+4] < 0 || words[n+4] > MAXIMUM_SEATED_RIDERS)
			return NONE;
		v->vehicle_index = words[n++];
		for (j = 0; j < i; ++j)
			if (queue.vehicles[j].vehicle_index == v->vehicle_index)
				return NONE;
		v->releasing = (boolean)words[n++];
		v->released_count = (short)words[n++];
		v->next_release_time = tick + words[n++];
		/* Legacy rosters could append a reboarding unit twice. Validate
		 * every row, retaining the last seat for each salted unit handle.
		 * Consume the original span so the next vehicle stays aligned. */
		{
			long end;
			short seats = (short)words[n++];
			end = n + 2 * seats;
			if (end > count)
				return NONE;
			for (; n < end; n += 2)
			{
				long later;
				if (!coop_rider_handle_valid(words[n]) || words[n+1] < NONE || words[n+1] > 32767)
					return NONE;
				for (later = n + 2; later < end; later += 2)
					if (words[later] == words[n])
						break;
				if (later == end)
				{
					v->seated_unit_indices[v->seated_count] = words[n];
					v->seat_indices[v->seated_count++] = (short)words[n+1];
				}
			}
		}
	}
	if (n + 4 * queue.rider_count > count)
		return NONE;
	for (i = 0; i < queue.rider_count; ++i)
	{
		struct coop_kept_rider *r = &queue.riders[i];
		struct encounter_definition *encounter;
		long row;
		r->vehicle_index = words[n++];
		r->variant_definition_index = words[n++];
		r->encounter_index = words[n++];
		row = DATUM_INDEX_TO_ABSOLUTE_INDEX(r->encounter_index);
		if (!(r->encounter_index >> 16) || !VALID_INDEX(row, global_scenario_get()->ai_encounters.count))
			return NONE;
		encounter = TAG_BLOCK_GET_ELEMENT(&global_scenario_get()->ai_encounters, row, struct encounter_definition);
		if (words[n] < 0 || words[n] > 0xffffL)
			return NONE;
		r->extra = (words[n] & 0x8000L) != 0;
		r->squad_index = (short)(words[n++] & 0x7fffL);
		if (!VALID_INDEX(r->squad_index, encounter->squads.count))
			return NONE;
		for (j = 0; j < queue.vehicle_count && queue.vehicles[j].vehicle_index != r->vehicle_index; ++j) {}
		if (j == queue.vehicle_count)
			return NONE;
		for (j = 0; j < i && queue.riders[j].variant_definition_index != r->variant_definition_index; ++j) {}
		if (j == i)
		{
			struct tag_iterator it;
			long tag;
			tag_iterator_new(&it, ACTOR_VARIANT_DEFINITION_TAG);
			while ((tag = tag_iterator_next(&it)) != NONE && tag != r->variant_definition_index) {}
			if (tag == NONE)
				return NONE;
		}
	}
	if ((count - n) % 2 || (count - n) / 2 > MAXIMUM_WAITING_EXTRAS || (!queue.rider_count && n == count))
		return NONE;
	while (n < count)
	{
		struct coop_waiting_extra *w = &queue.waiting[queue.waiting_count++];
		struct encounter_definition *definition;
		long row, packed;
		w->encounter_index = words[n++];
		row = DATUM_INDEX_TO_ABSOLUTE_INDEX(w->encounter_index);
		packed = words[n++];
		if (!(w->encounter_index >> 16) || !VALID_INDEX(row, global_scenario_get()->ai_encounters.count) ||
			packed < 0 || packed > 0x7fffffffL || !(packed & 0xffffL) || (packed & 0xffffL) > MAXIMUM_WAITING_EXTRAS)
			return NONE;
		definition = TAG_BLOCK_GET_ELEMENT(&global_scenario_get()->ai_encounters, row, struct encounter_definition);
		w->squad_index = (short)(packed >> 16);
		w->extra_number = (short)(packed & 0xffffL);
		if (!VALID_INDEX(w->squad_index, definition->squads.count))
			return NONE;
	}
	if (apply)
	{
		/* Only the accepted world owns these salted runtime handles. */
		if (tick != game_time_get())
			return NONE;
		for (i = 0; i < queue.rider_count; ++i)
			if (!encounter_try_and_get(queue.riders[i].encounter_index))
				return NONE;
		for (i = 0; i < queue.waiting_count; ++i)
			if (!encounter_try_and_get(queue.waiting[i].encounter_index))
				return NONE;
		coop_enemies_copy_riders(&saved_riders, &queue);
		saved_rider_tick = tick;
		profile_riders_pending = TRUE;
	}
	return (long)(n * sizeof(long));
}

static void coop_enemies_restore_riders(long restored_tick)
{
	short i;
	/* Continue restores the profile before establishing its first session save. */
	if (profile_riders_pending)
	{
		restored_tick = game_time_get();
		profile_riders_pending = FALSE;
	}
	coop_enemies.vehicle_count = 0;
	coop_enemies.rider_count = coop_enemies.waiting_count = 0;
	if (restored_tick == NONE || restored_tick != saved_rider_tick ||
		(!coop_enemies_host() && !coop_enemies_local_campaign()) || firefight.enabled)
		return;

	/* Preserve current host and script rules. Never shift the snapshot itself
	 * as repeated wipes may restore this checkpoint at later host times. */
	coop_enemies_copy_riders(&coop_enemies, &saved_riders);
	for (i = 0; i < coop_enemies.vehicle_count; ++i)
	{
		struct coop_riding_vehicle *vehicle = &coop_enemies.vehicles[i];
		if (vehicle->releasing)
		{
			long remaining = vehicle->next_release_time - restored_tick;
			vehicle->next_release_time = game_time_get() + (remaining > 0 ? remaining : 0);
		}
	}
}

/* Preserve the campaign session's scaling policy across host Continue.
   These four reserved words travel in both checksummed copies of the game
   header. The local campaign marker and the rider queues stay independent. */
enum { HOST_BATTLES_SIGNATURE = 0x46434231 };

/* Validate before replacing the live world. Older saves inherit lobby rules. */
boolean coop_enemies_host_checkpoint_valid(long const *header)
{
	return header[0] != HOST_BATTLES_SIGNATURE ||
		(header[1] >= _coop_enemies_none && header[1] <= _coop_enemies_multiplier &&
		 header[2] >= COOP_ENEMIES_MINIMUM_PERCENT && header[2] <= COOP_ENEMIES_MAXIMUM_PERCENT &&
		 header[3] >= COOP_ENEMIES_MINIMUM_MULTIPLIER && header[3] <= COOP_ENEMIES_MAXIMUM_MULTIPLIER);
}

boolean coop_enemies_host_checkpoint(long *header, boolean restore)
{
	if (!coop_enemies_host() || firefight.enabled)
		return TRUE;
	if (!restore)
	{
		long rules[4] = { HOST_BATTLES_SIGNATURE, coop_enemies.mode, coop_enemies.percent, coop_enemies.multiplier };
		int i;
		if (!coop_enemies_host_checkpoint_valid(rules))
			return FALSE;
		for (i = 0; i < 4; ++i)
			header[i] = rules[i];
		return TRUE;
	}
	/* Older profiles used the current lobby's choices. */
	if (header[0] != HOST_BATTLES_SIGNATURE)
		return TRUE;
	if (!coop_enemies_host_checkpoint_valid(header))
	{
		coop_enemies.mode = _coop_enemies_none;
		return FALSE;
	}
	coop_enemies.mode = (short)header[1];
	coop_enemies.percent = (short)header[2];
	coop_enemies.multiplier = (short)header[3];
	return TRUE;
}

/* Local campaign checkpoints keep the level choice in four reserved header
 * words. Only pending passengers need storage beyond the HUD extension.
 * No sidecar, pointer, change to allocation sizes or host profile writes. */
enum { LOCAL_BATTLES_SIGNATURE = 0x46424231 };

boolean coop_enemies_local_checkpoint(long *header, void *storage, long available, boolean restore)
{
	long bytes;
	unsigned long crc;
	if (!coop_enemies_local_campaign())
		return TRUE;
	if (!restore)
	{
		if (coop_enemies.mode == _coop_enemies_none)
		{
			if (header[0] == LOCAL_BATTLES_SIGNATURE)
				header[0] = 0;
			return TRUE;
		}
		bytes = coop_enemies_queue_write(&coop_enemies, storage, available, game_time_get());
		if (bytes == NONE)
		{
			platform_log("campaign: checkpoint too small for pending reinforcements, previous checkpoint retained");
			return FALSE;
		}
		if (bytes && coop_enemies_profile_read(storage, bytes, game_time_get(), FALSE) != bytes)
		{
			platform_log("campaign: invalid reinforcement queue, previous checkpoint retained");
			return FALSE;
		}
		header[0] = LOCAL_BATTLES_SIGNATURE;
		header[1] = coop_enemies.multiplier;
		header[2] = bytes;
	}
	else
	{
		coop_spread.encounter_index = NONE;
		/* Older saves had no multiplier, even if the current menu enables it. */
		coop_enemies_set_battles(1);
		coop_enemies.vehicle_count = coop_enemies.rider_count = coop_enemies.waiting_count = 0;
		profile_riders_pending = FALSE;
		saved_rider_tick = NONE;
		if (header[0] != LOCAL_BATTLES_SIGNATURE)
			return TRUE;
		bytes = header[2];
		if (bytes < 0 || bytes > available || bytes > (long)(RIDER_PROFILE_WORDS * sizeof(long)))
			return FALSE;
	}
	crc_new(&crc);
	crc_checksum_buffer(&crc, header, 3 * sizeof(long));
	if (bytes)
		crc_checksum_buffer(&crc, storage, bytes);
	if (!restore)
		header[3] = (long)crc;
	else
	{
		if ((unsigned long)header[3] != crc || (header[1] != 2 && header[1] != 3))
			return FALSE;
		if (bytes && coop_enemies_profile_read(storage, bytes, game_time_get(), TRUE) != bytes)
		{
			profile_riders_pending = FALSE;
			saved_rider_tick = NONE;
			return FALSE;
		}
		coop_enemies_set_battles(header[1]);
		if (bytes)
			coop_enemies_restore_riders(game_time_get());
	}
	return TRUE;
}

void coop_enemies_reset(long restored_tick)
{
	coop_spread.encounter_index = NONE;
	coop_enemies_restore_riders(restored_tick);
	/* A full world revert invalidates the wave handles. Restart the built-in
	encounter with its original allowance and score, preserving the map's
	frozen actor/spawn/wave/count settings. Respawn-only wipes do not call here. */
	csmemset(firefight.drop, 0, sizeof(firefight.drop));
	firefight.phase = 0;
	firefight.victory = FALSE;
	firefight_groups_bound = FALSE;
	firefight.script_owner_checked = FALSE;
	firefight.wave = 0;
	firefight.score = 0;
	firefight.deadline = 0;
	firefight.lives = firefight.initial_lives;
	firefight.variant = NONE;
	csmemset(firefight.respawn_players, NONE, sizeof(firefight.respawn_players));
	firefight.unit_count = 0;
	firefight.queued = 0;
	firefight.wipe_deadline = 0;
	firefight.outcome[0] = 0;
	firefight.last_status[0] = 0;
	firefight.status_deadline = 0;
	csmemset(firefight.killed, 0, sizeof(firefight.killed));
}

/* Adapted from erin.cena, OpenH1/goath1 e911dcb75b21276419dea849d2cd57abd5237e13.
 * Do not scan the scenario script table every tick. Local eligibility
 * lasts until the next map or checkpoint settings restore. */
short coop_enemies_scale(void)
{
	long growth;

	if (coop_enemies.mode == _coop_enemies_none)
		return 1;
	if (game_connection() == _game_connection_local)
	{
		if (!coop_enemies_local_campaign())
			return 1;
		if (!coop_enemies.local_service_scale)
			coop_enemies.local_service_scale = coop_enemies_authored_round() ? 1 : coop_enemies.multiplier;
		if (coop_enemies.local_service_scale > 1 && game_difficulty_level_get() == _game_difficulty_level_impossible)
			return 1 + coop_enemies.local_service_scale / 2;
		return coop_enemies.local_service_scale;
	}
	if (!coop_enemies_on())
		return 1;
	if (coop_enemies.mode == _coop_enemies_multiplier)
		return MAX(coop_enemies.multiplier, 1);
	growth = (long)coop_enemies.percent * (coop_enemies_player_count() - 1);
	growth = PIN(growth, 0, 100L * (COOP_ENEMIES_MAXIMUM_GROWTH - 1));
	return (short)(1 + (growth + 99) / 100);
}

short coop_enemies_extra_count(
	long encounter_index,
	short count)
{
	struct encounter_datum *encounter;
	long extra, room;
	short players;

	if (count <= 0 || !coop_enemies_on())
		return 0;
	encounter = encounter_get(encounter_index);
	if (!game_team_is_enemy(_game_team_player, encounter->team_index))
		return 0;
	if (coop_enemies.mode == _coop_enemies_multiplier)
	{
		extra = (long)count * (coop_enemies.multiplier - 1);
		if (game_connection() == _game_connection_local && game_difficulty_level_get() == _game_difficulty_level_impossible)
			extra = (extra + 1) / 2;
	}
	else
	{
		players = coop_enemies_player_count();
		if (players <= 1)
			return 0;
		extra = ((long)count * coop_enemies.percent * (players - 1) + 50) / 100;
		extra = MIN(extra, (long)count * (COOP_ENEMIES_MAXIMUM_GROWTH - 1));
	}
	room = MAXIMUM_ACTORS - COOP_ENEMIES_LEVEL_ACTORS - actor_data->actual_count - coop_enemies.waiting_count;
	return (short)PIN(extra, 0, MAX(room, 0));
}

boolean coop_enemies_spread_position(
	real_point3d const *origin,
	short number,
	long *taken,
	real_point3d *position)
{
	return coop_enemies_spread_clear(origin, number, taken, position, NULL, 0, NULL);
}

static boolean coop_enemies_spread_clear(real_point3d const *origin, short number, long *taken,
	real_point3d *position, real_point3d const *players, short count, struct coop_size const *size)
{
	real_point3d from = *origin;
	real_point3d floor;
	boolean grounded = coop_enemies_floor(origin, &floor);
	real floor_height = grounded ? floor.z : origin->z;
	real spacing = size ? MAX(SPREAD_SPACING, 2.0f * size->radius + SPREAD_MARGIN) : SPREAD_SPACING;
	short ring, first_spot = 0;

	if (size && !grounded)
		return FALSE;
	from.z = floor_height + SPREAD_STEP_HEIGHT;
	/* Only the Flood director (no taken bitmap) searches past the stock rings. */
	for (ring = 0; ring < (count && !taken ? SPREAD_RINGS * 2 : SPREAD_RINGS); ring++)
	{
		short place_count = (short)(SPREAD_PLACES_PER_RING * (ring + 1));
		real radius = spacing * (real)(ring + 1);
		short place;

		/* (each enemy starts at a different place on the ring, so a squad
		spreads all the way round rather than filling one side first) */
		for (place = 0; place < place_count; place++)
		{
			short around = (short)((number + place) % place_count);
			short spot_index = (short)(first_spot + around);
			real angle = (real)around * (_pi * 2.0f / (real)place_count);
			real_point3d spot = from;

			if (taken && BIT_VECTOR_TEST_FLAG(taken, spot_index))
				continue;
			spot.x += (real)cos(angle) * radius;
			spot.y += (real)sin(angle) * radius;
			spot.z = floor_height;
			if ((!count || firefight_flood_clear(&spot, players, count)) &&
				coop_enemies_spot_free(&from, &spot, floor_height, size, position) &&
				(!count || firefight_flood_clear(position, players, count)))
				return TRUE;
			if (taken)
				BIT_VECTOR_SET_FLAG(taken, spot_index, TRUE);
		}
		first_spot = (short)(first_spot + place_count);
	}
	return FALSE;
}

boolean coop_enemies_fallback_position(
	real_point3d const *origin,
	short number,
	real_point3d *position)
{
	real_point3d from = *origin;
	short place = (short)((number - 1) % SPREAD_PLACES_PER_RING);
	short ring = (short)((number - 1) / SPREAD_PLACES_PER_RING);
	short attempt;

	from.z += SPREAD_STEP_HEIGHT;
	for (attempt = 0; attempt < FALLBACK_RINGS; attempt++, ring++)
	{
		/* (each ring turned half a place from the last, so its places fall
		between the last's) */
		real angle = ((real)place + 0.5f * (real)(ring % 2)) * (_pi * 2.0f / SPREAD_PLACES_PER_RING);
		real radius = SPREAD_SPACING * (real)(ring + 1);
		real_point3d to = from;
		real_vector3d way = { 0.0f, 0.0f, 0.0f };
		real_vector3d down = { 0.0f, 0.0f, -(SPREAD_STEP_HEIGHT + FALLBACK_GROUND_DEPTH) };
		struct collision_result collision;

		way.i = (real)cos(angle) * radius;
		way.j = (real)sin(angle) * radius;
		to.x += way.i;
		to.y += way.j;
		/* (the level only: the way open, and ground below) */
		if (!collision_test_vector(FLAG(_collision_test_structure_bit) | FLAG(_collision_test_front_facing_surfaces_bit) |
				FLAG(_collision_test_back_facing_surfaces_bit), &from, &way, NONE, &collision) &&
			collision_test_vector(FLAG(_collision_test_structure_bit) | FLAG(_collision_test_front_facing_surfaces_bit),
				&to, &down, NONE, &collision))
		{
			*position = collision.point;
			return TRUE;
		}
	}
	return FALSE;
}

void coop_enemies_rider_seated(
	long vehicle_index,
	long unit_index)
{
	struct coop_riding_vehicle *vehicle;
	struct unit_datum *unit;

	if (!coop_enemies_on())
		return;
	vehicle = coop_enemies_riding_vehicle(vehicle_index, TRUE);
	unit = unit_get(unit_index);
	if (!vehicle)
		return;
	/* (a vehicle loaded again: the riders that got out of it before are not
	this load's) */
	{
		short index, kept = 0;

		for (index = 0; index < vehicle->seated_count; index++)
		{
			struct object_datum *seated = object_try_and_get_and_verify_type(vehicle->seated_unit_indices[index],
				_object_mask_unit);

			/* A passenger can reboard before the old roster is pruned.
			 * Append it just once below with its current seat. */
			if (vehicle->seated_unit_indices[index] != unit_index &&
				seated && seated->object.parent_object_index == vehicle_index)
			{
				vehicle->seated_unit_indices[kept] = vehicle->seated_unit_indices[index];
				vehicle->seat_indices[kept++] = vehicle->seat_indices[index];
			}
		}
		vehicle->seated_count = kept;
	}
	if (vehicle->seated_count >= MAXIMUM_SEATED_RIDERS)
		return;
	vehicle->seated_unit_indices[vehicle->seated_count] = unit_index;
	vehicle->seat_indices[vehicle->seated_count] = unit->unit.parent_seat_index;
	vehicle->seated_count++;
	/* (a vehicle loaded again, after its riders got out: they get out again) */
	vehicle->releasing = FALSE;
}

boolean coop_enemies_rider_unseated(
	long vehicle_index,
	long unit_index)
{
	struct unit_datum *unit;
	struct actor_datum *actor;
	struct coop_kept_rider *rider;
	struct coop_riding_vehicle *vehicle;
	struct encounter_definition *definition;
	long row;

	if (!coop_enemies_on() || coop_enemies.rider_count >= MAXIMUM_KEPT_RIDERS)
		return FALSE;
	unit = unit_get(unit_index);
	vehicle = coop_enemies_riding_vehicle(vehicle_index, FALSE);
	/* (kept only for a vehicle with riders seated, whose getting out places
	it: one of a load that seated nobody is left where it is) */
	if (unit->object.type != _object_type_biped || unit->unit.actor_index == NONE || !vehicle ||
		vehicle->seated_count == 0)
	{
		return FALSE;
	}
	actor = actor_get(unit->unit.actor_index);
	/* The caller erases a passenger on success. Keep the original alive if
	 * its encounter cannot reproduce it, including a detached squad. */
	row = DATUM_INDEX_TO_ABSOLUTE_INDEX(actor->meta.encounter_index);
	if (actor->meta.swarm || actor->meta.encounter_index == NONE || actor->meta.variant_definition_index == NONE ||
		!VALID_INDEX(row, global_scenario_get()->ai_encounters.count))
		return FALSE;
	definition = TAG_BLOCK_GET_ELEMENT(&global_scenario_get()->ai_encounters, row, struct encounter_definition);
	if (!VALID_INDEX(actor->meta.squad_index, definition->squads.count) ||
		!game_team_is_enemy(_game_team_player, encounter_get(actor->meta.encounter_index)->team_index))
	{
		return FALSE;
	}
	rider = &coop_enemies.riders[coop_enemies.rider_count++];
	rider->vehicle_index = vehicle_index;
	rider->variant_definition_index = actor->meta.variant_definition_index;
	rider->encounter_index = actor->meta.encounter_index;
	rider->squad_index = actor->meta.squad_index;
	rider->extra = unit->unit.campaign_extra_marker == CAMPAIGN_EXTRA_MARKER;
	return TRUE;
}

/* OpenH1/goath1 #829, g0atbutt, d6f9cc269959fe33e7fae7842359b3fd6b666229
 * (AGPL-3.0-or-later). Group adjacent rows to scan a squad once per pass. */
void coop_enemies_wait_for_bsp(long encounter_index, short squad_index, short number)
{
	if (coop_enemies.waiting_count < MAXIMUM_WAITING_EXTRAS)
	{
		struct coop_waiting_extra *w = &coop_enemies.waiting[coop_enemies.waiting_count++];
		w->encounter_index = encounter_index;
		w->squad_index = squad_index;
		w->extra_number = number;
	}
}

static void coop_enemies_place_waiting(void)
{
	long previous = NONE, changed = NONE;
	short squad = NONE, i, kept = 0;
	boolean alive = FALSE;
	for (i = 0; i < coop_enemies.waiting_count; ++i)
	{
		struct coop_waiting_extra w = coop_enemies.waiting[i];
		if (previous != w.encounter_index || squad != w.squad_index)
		{
			previous = w.encounter_index;
			squad = w.squad_index;
			alive = encounter_extra_squad_alive(previous, squad);
		}
		if (!alive)
			continue;
		if (actor_data->actual_count >= MAXIMUM_ACTORS - COOP_ENEMIES_LEVEL_ACTORS ||
			!encounter_retry_extra(previous, squad, w.extra_number))
		{
			coop_enemies.waiting[kept++] = w;
			continue;
		}
		if (changed != NONE && changed != previous)
			encounter_update_status(changed);
		changed = previous;
	}
	coop_enemies.waiting_count = kept;
	if (changed != NONE)
		encounter_update_status(changed);
}

void coop_enemies_update(
	void)
{
	long now = game_time_get();
	short vehicle_number;

	if (coop_enemies_host())
	{
		firefight_update();
		if (firefight.enabled && firefight_groups_bound) firefight_publish_groups();
	}
	else if ((!coop_enemies.vehicle_count && !coop_enemies.waiting_count) || !coop_enemies_local_campaign())
		return;
	if (coop_enemies.waiting_count && now % WAITING_EXTRAS_TICKS == 0)
		coop_enemies_place_waiting();
	for (vehicle_number = coop_enemies.vehicle_count - 1; vehicle_number >= 0; vehicle_number--)
	{
		struct coop_riding_vehicle *vehicle = &coop_enemies.vehicles[vehicle_number];
		struct object_datum *object = object_try_and_get_and_verify_type(vehicle->vehicle_index, _object_mask_unit);
		short index;

		/* (the vehicle's next kept rider) */
		for (index = 0; index < coop_enemies.rider_count; index++)
		{
			if (coop_enemies.riders[index].vehicle_index == vehicle->vehicle_index)
				break;
		}
		/* (a vehicle gone, or destroyed, takes its kept riders with it; one
		with none kept, every one loaded seated or all placed, is done with) */
		if (!object || TEST_FLAG(object->object.damage_flags, _object_dead_bit) || index >= coop_enemies.rider_count)
		{
			coop_enemies_forget_vehicle(vehicle_number);
			continue;
		}
		if (!vehicle->releasing)
		{
			if (!coop_enemies_riders_getting_out(vehicle))
				continue;
			vehicle->releasing = TRUE;
			vehicle->released_count = 0;
			vehicle->next_release_time = now;
		}
		if (now < vehicle->next_release_time)
			continue;
		{
			struct coop_kept_rider rider = coop_enemies.riders[index];
			struct encounter_definition *encounter_definition;
			struct squad_definition *squad_definition;
			struct actor_starting_location location;

			encounter_definition = TAG_BLOCK_GET_ELEMENT(&global_scenario_get()->ai_encounters,
				DATUM_INDEX_TO_ABSOLUTE_INDEX(rider.encounter_index), struct encounter_definition);
			squad_definition = TAG_BLOCK_GET_ELEMENT(&encounter_definition->squads, rider.squad_index,
				struct squad_definition);
			/* (as the squad's: its states, no command list of a starting
			location's) */
			csmemset(&location, 0, sizeof(location));
			coop_enemies_rider_place(vehicle, vehicle->released_count, &location.position, &location.facing);
			location.cluster_index = NONE;
			location.noncombat_sequence_id = NONE;
			location.default_state = squad_definition->default_state;
			location.initial_state = squad_definition->initial_state;
			location.actor_variant_index = NONE;
			location.command_list_index = NONE;
			/* Native object/actor pools can be full. Keep the queued rider and
			 * release position until placement succeeds; the existing interval
			 * bounds retries and a destroyed craft still discards its own queue. */
			if (actor_place_squad_member(rider.variant_definition_index, rider.encounter_index,
				rider.squad_index, &location, FALSE, 0, rider.extra) != NONE)
			{
				coop_enemies.riders[index] = coop_enemies.riders[--coop_enemies.rider_count];
				vehicle->released_count++;
				encounter_update_status(rider.encounter_index);
			}
		}
		vehicle->next_release_time = now + RIDER_RELEASE_TICKS;
	}
}
