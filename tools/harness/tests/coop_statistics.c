/* Network co-op's count of the enemies killed, and the counts through a revert. */
#include "harness.h"
#include <string.h>

#define SHORT_MAX 32767
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define HALO_PORT_MAXIMUM_NETWORK_PLAYERS 4
#define csmemset memset
enum { _object_mask_biped = 1, _object_mask_vehicle = 2 };
enum { PLAYER_TEAM = 1, ENEMY_TEAM, MARINE_TEAM };

struct game_statistics { short kills[4]; short deaths, suicides; };
struct player_datum { long team_index, unit_index; boolean quit_out_of_game; struct game_statistics statistics; };
struct unit_datum
{
	struct { short owner_team_index; } object;
	struct { long actor_index, swarm_actor_index; } unit;
	int mask;
};

static struct player_datum players[4];
static boolean present[4] = { TRUE, TRUE, TRUE, FALSE };
static struct unit_datum target = { { ENEMY_TEAM }, { 5, NONE }, _object_mask_biped };
static boolean coop = TRUE, client = FALSE;

static boolean coop_host(void) { return coop && !client; }
static boolean firefight;
static boolean coop_enemies_firefight_active(void) { return firefight; }
static long handles[4] = { 0, 1, 2, 3 };
static long distributed_player_from_byte(byte slot) { return present[slot] ? handles[slot] : NONE; }
static struct player_datum *player_try_and_get(long index)
{
	short slot = (short)DATUM_INDEX_TO_ABSOLUTE_INDEX(index);
	return index != NONE && slot >= 0 && slot < 4 && distributed_player_from_byte((byte)slot) == index ?
		&players[slot] : NULL;
}
static struct player_datum *distributed_player(short slot) { return present[slot] ? &players[slot] : NULL; }
static void *object_try_and_get_and_verify_type(long index, int mask) { return index == 7 && (target.mask & mask) ? &target : NULL; }
static boolean game_team_is_enemy(short ours, short theirs) { return ours != theirs && theirs != MARINE_TEAM; }

#include "under_test.inc"

static short kill(void)
{
	network_coop_record_kill(7, 1);
	return players[1].statistics.kills[0];
}

int main(int argc, char **argv)
{
	char const *case_name = argv[1];
	short index;

	for (index = 0; index < 4; index++)
		players[index].team_index = PLAYER_TEAM;
	CASE("enemy")
	{
		CHECK(kill() == 1 && kill() == 2, "an enemy's death counts");
		CHECK(!players[0].statistics.kills[0], "for its killer only");
		target.unit.actor_index = NONE;
		target.unit.swarm_actor_index = 3;
		CHECK(kill() == 3, "an infection form's too");
		players[1].statistics.kills[0] = SHORT_MAX;
		CHECK(kill() == SHORT_MAX, "no wrap");
	}
	CASE("not-counted")
	{
		network_coop_record_kill(7, NONE);
		target.object.owner_team_index = PLAYER_TEAM;
		CHECK(kill() == 0, "an ally of the same team");
		target.object.owner_team_index = MARINE_TEAM;
		CHECK(kill() == 0, "a marine");
		target.object.owner_team_index = ENEMY_TEAM;
		target.unit.actor_index = NONE;
		CHECK(kill() == 0, "a corpse");
		target.unit.actor_index = 5;
		target.mask = _object_mask_vehicle;
		CHECK(kill() == 0, "a vehicle");
	}
	CASE("elsewhere")
	{
		firefight = TRUE;
		CHECK(kill() == 0, "the Firefight director owns this kill");
		firefight = FALSE;
		players[1].quit_out_of_game = TRUE;
		CHECK(kill() == 0, "a departed player");
		players[1].quit_out_of_game = FALSE;
		present[1] = FALSE;
		CHECK(kill() == 0, "a stale damage owner");
		present[1] = TRUE;
		client = TRUE;
		CHECK(kill() == 0, "a client counts nothing");
		client = FALSE;
		coop = FALSE;
		CHECK(kill() == 0, "nor does another game");
	}
	CASE("late-spawn")
	{
		players[1].statistics.deaths = 5;
		players[2].statistics.deaths = 3;
		network_coop_reverting();
		memset(players, 0, sizeof(players));
		handles[1] += 0x10000; /* roster repair recreated this late joiner */
		coop_rebind_statistics(1, handles[1] - 0x10000, handles[1]);
		players[1].unit_index = players[2].unit_index = NONE;
		coop_restore_statistics();
		coop_finish_spawn_deaths(FALSE);
		CHECK(!players[1].statistics.deaths && !players[2].statistics.deaths, "first spawn blocked");
		players[2].statistics.deaths = 1; /* died on the first tick */
		coop_finish_spawn_deaths(FALSE);
		CHECK(players[2].statistics.deaths == 4 && pending_spawn_count == 1, "spawn tick death lost");
		network_coop_reverting(); /* another wipe before player 1 spawns */
		handles[1] += 0x10000;
		coop_rebind_statistics(1, handles[1] - 0x10000, handles[1]);
		coop_restore_statistics();
		CHECK(!players[1].statistics.deaths && pending_spawn_count == 1, "second revert blocked first spawn");
		players[1].unit_index = 7;
		coop_finish_spawn_deaths(FALSE);
		coop_finish_spawn_deaths(FALSE);
		CHECK(players[1].statistics.deaths == 5 && !pending_spawn_count, "deferred deaths applied once");
	}
	CASE("replaced-at-restore")
	{
		players[0].statistics.kills[0] = 6;
		players[1].statistics.kills[0] = players[2].statistics.kills[0] = 8;
		players[1].statistics.deaths = players[2].statistics.deaths = 3;
		network_coop_reverting();
		memset(players, 0, sizeof(players));
		handles[1] += 0x10000;
		handles[2] += 0x10000;
		coop_rebind_statistics(1, handles[0], handles[1]);
		coop_rebind_statistics(2, NONE, handles[2]);
		players[1].statistics.kills[0] = 2;
		players[1].statistics.deaths = 1;
		players[2].unit_index = NONE;
		coop_restore_statistics();
		CHECK(players[0].statistics.kills[0] == 6, "unchanged player lost score");
		CHECK(players[1].statistics.kills[0] == 2 && players[1].statistics.deaths == 1,
			"recycled checkpoint slot inherited score");
		CHECK(!players[2].statistics.kills[0] && !pending_spawn_count,
			"replacement awaiting first spawn inherited score");
	}
	CASE("reused-slot")
	{
		players[1].statistics.deaths = players[2].statistics.deaths = 3;
		network_coop_reverting();
		memset(players, 0, sizeof(players));
		players[1].unit_index = players[2].unit_index = NONE;
		coop_restore_statistics();
		handles[1] += 0x10000; /* replacement player in the same slot */
		players[1].unit_index = 7;
		players[2].quit_out_of_game = TRUE;
		coop_finish_spawn_deaths(FALSE);
		CHECK(!players[1].statistics.deaths && !players[2].statistics.deaths && !pending_spawn_count,
			"departed or replaced player inherited deaths");
	}
	CASE("revert")
	{
		for (index = 0; index < 4; index++)
		{
			players[index].statistics.kills[0] = (short)(10 + index);
			players[index].statistics.deaths = (short)(3 + index);
		}
		players[0].statistics.suicides = 2;
		network_coop_reverting();
		/* the checkpoint's: 0 plays, 1 lay dead, 2 has not spawned yet, 3 is new */
		memset(players, 0, sizeof(players));
		present[3] = TRUE;
		players[1].unit_index = players[2].unit_index = NONE;
		players[1].statistics.deaths = 1;
		players[0].statistics.suicides = 1;
		coop_restore_statistics();
		CHECK(players[0].statistics.suicides == 1, "unrelated statistics come from the checkpoint");
		CHECK(players[0].statistics.kills[0] == 10 && players[0].statistics.deaths == 3, "one playing");
		CHECK(players[1].statistics.kills[0] == 11 && players[1].statistics.deaths == 4, "one dead");
		CHECK(players[2].statistics.kills[0] == 12 && players[2].statistics.deaths == 0, "a first spawn stays one");
		CHECK(!players[3].statistics.kills[0] && !players[3].statistics.deaths, "nobody else's counts");
		players[0].statistics.kills[0] = 20;
		coop_restore_statistics();
		CHECK(players[0].statistics.kills[0] == 20, "used once");
	}
	return 0;
}
