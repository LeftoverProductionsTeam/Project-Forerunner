/* Guven, OpenCE 8428d8369f. Exercise both death carriers, including the
 * local silent Bomb sentinel and the existing vehicle push flag. */
#include "harness.h"
#include "enums.inc"

#define MAXIMUM_TRACKED_PLAYERS 4
#define NO_PLAYER 0xFF
#define SET_FLAG(flags, bit, value) ((flags) = (byte)((value) ? (flags) | FLAG(bit) : (flags) & ~FLAG(bit)))
#define DATUM_INDEX_NEW(index, identifier) (index)
#define HALO_GAME_BROWSER 1

struct distributed_unit_state { byte player_index, killing_player_index, flags; };
struct distributed_damage_event { byte kind, player_index, kill_flags; };
struct object_datum { struct { short type; } object; };
struct player_datum { short identifier; long unit_index; short telefrag_timeout; };
struct unit_datum { struct { long player_index; } unit; };
enum { _object_type_biped, _object_type_vehicle };

static short connection;
static struct object_datum objects[3] = { { { _object_type_biped } }, { { _object_type_vehicle } },
	{ { _object_type_biped } } };
static struct player_datum killer = { 0, 2, 0 };
static boolean distributed_statistics_due, silent_bomb;
static int recordings;
static short game_connection(void) { return connection; }
static struct object_datum *object_try_and_get(long index) { return index >= 0 && index < 3 ? &objects[index] : NULL; }
static struct object_datum *object_get(long index) { return &objects[index]; }
static struct player_datum *distributed_player(short index) { return &killer; }
static struct player_datum *player_get(long index) { return &killer; }
static void server_event_player_killed(long player, long object, long dead, boolean friendly) {}
static boolean game_engine_bomb_silent_death(long player, long dead, boolean friendly)
{
	return silent_bomb && player == dead;
}
static void network_recording_kill_seen(long player, long dead) { recordings++; }

#include "under_test.inc"

static void host_death(long player_index, long object_index)
{
	boolean friendly = FALSE;
	connection = _game_connection_network_server;
	distributed_statistics_due = FALSE;
	network_distributed_player_killed(&player_index, &object_index, 1, &friendly);
	CHECK(distributed_statistics_due, "no statistics sent");
	CHECK(!network_distributed_player_killed_by_biped(1), "the host read its own client hint");
}

static void to_client(boolean blow, byte expected_flags)
{
	struct distributed_unit_state state = { 1, NO_PLAYER, 0 };
	struct distributed_damage_event event = { 0 };
	struct unit_datum victim = { { 1 } };

	if (blow)
	{
		blow_write(&event, 1);
		CHECK(event.kind == _damage_event_kill && event.kill_flags == expected_flags, "wrong killing blow flags");
	}
	else
	{
		state_write(&state, 1, NONE);
		CHECK(state.flags == expected_flags, "wrong death state flags");
	}
	memset(distributed_deaths, 0, sizeof(distributed_deaths));
	connection = _game_connection_network_client;
	if (blow)
		blow_read(&event, &victim);
	else
		state_read(&state);
}

int main(int argc, char **argv)
{
	const char *case_name = argv[1];
	long player_index = NONE, object_index = NONE;
	boolean friendly = FALSE;

	CHECK(_damage_event_vehicle_push_bit == 4 && _damage_event_telefragged_bit == 2, "shifted existing damage bits");
	CASE("actor")
	{
		host_death(NONE, 0);
		to_client(FALSE, FLAG(4));
		network_distributed_player_killed(&player_index, &object_index, 1, &friendly);
		CHECK(player_index == NONE && object_index == NONE, "a killer of the client's own");
		CHECK(network_distributed_player_killed_by_biped(1) && recordings == 1, "actor kill lost");
		CHECK(!network_distributed_player_killed_by_biped(2), "another player's death");
	}
	CASE("blow")
	{
		host_death(NONE, 0);
		to_client(TRUE, FLAG(3));
		CHECK(network_distributed_player_killed_by_biped(1), "killing blow lost the actor");
		CHECK(!distributed_deaths[1].killed_by_vehicle, "actor reported as a vehicle");
	}
	CASE("blow-lost")
	{
		host_death(NONE, 0);
		to_client(FALSE, FLAG(4));
		object_index = 2; /* the fallback fall names the dead player's own unit */
		network_distributed_player_killed(&player_index, &object_index, 1, &friendly);
		CHECK(network_distributed_player_killed_by_biped(1), "actor lost when the blow is missing");
	}
	CASE("vehicle")
	{
		host_death(NONE, 1);
		to_client(FALSE, FLAG(3));
		CHECK(!network_distributed_player_killed_by_biped(1), "vehicle reported as an actor");
		CHECK(distributed_deaths[1].killed_by_vehicle && !network_distributed_death_silent(1), "vehicle kill lost");
	}
	CASE("player")
	{
		host_death(2, 2);
		to_client(TRUE, 0);
		CHECK(distributed_deaths[1].killing_player_index == 2 && !distributed_deaths[1].killed_by_biped,
			"player's own unit reported as an actor");
	}
	CASE("alive")
	{
		struct distributed_unit_state state = { 1, NO_PLAYER, FLAG(_distributed_unit_alive_bit) |
			FLAG(_distributed_unit_shield_depleted_bit) };
		connection = _game_connection_network_client;
		state_read(&state);
		CHECK(!distributed_deaths[1].killed_by_biped && !distributed_deaths[1].valid, "live shields read as a death");
	}
	CASE("next-life")
	{
		host_death(NONE, 0);
		host_death(NONE, NONE);
		to_client(FALSE, 0);
		CHECK(!network_distributed_player_killed_by_biped(1), "previous death's killer retained");
	}
	CASE("silent")
	{
		silent_bomb = TRUE;
		host_death(1, 2);
		to_client(TRUE, FLAG(1));
		network_distributed_player_killed(&player_index, &object_index, 1, &friendly);
		CHECK(network_distributed_death_silent(1) && recordings == 0, "silent Bomb death recorded");
		CHECK(!network_distributed_player_killed_by_biped(1), "silent Bomb death reported as an actor");
	}
	return 0;
}
