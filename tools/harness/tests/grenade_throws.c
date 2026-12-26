/* OpenCE #978 (Guven and chestahh, eb6a865c96 and 7dcaf5b51d, AGPL-3.0-or-later) */
/* A client's copy of another player's unit throws the grenades the host's
does (network_objects.c, network_objects_client_grenade_count): one the
host's count says is gone, and no throw here accounts for, is thrown then.
The real count and note, in a world of one unit. */
#include "harness.h"
#include "config.inc"

#define MAXIMUM_TRACKED_OBJECTS 64
#define DATUM_INDEX_TO_ABSOLUTE_INDEX(index) ((index) & 0xFFFF)
struct unit_datum
{
	struct
	{
		long player_index;
		unsigned long flags;
		char grenade_counts[NUMBER_OF_UNIT_GRENADE_TYPES];
		char current_grenade_index;
		short grenade_throw_state;
	} unit;
};
static struct unit_datum unit;
static short extra_counts[2];
#define HALO_GAME_BROWSER 1
static boolean client, zombie, busy, bank;
static boolean extraction_map_can_bank(void) { return bank; }
enum { _unit_suspended_bit = 3 };
static boolean input_disabled, cinematic;
static boolean player_input_enabled(void) { return !input_disabled; }
static boolean cinematic_in_progress(void) { return cinematic; }
static boolean network_coop_active(void) { return TRUE; }
enum { _object_change_create, _object_change_delete };
struct distributed_object_change { long object_index; short change; };
static struct { int deletes; } objects_statistics;
static long objects_client_has[MAXIMUM_TRACKED_OBJECTS], forgotten = NONE;
static boolean distributed_object_index_valid(long index) { return index != NONE; }
static boolean network_regional_independent_bsp_ready(void) { return TRUE; }
static boolean delta_client_defer_delete(long index) { return FALSE; }
static void distributed_client_delete(long index) {}
static void distributed_client_create(struct distributed_object_change const *change) {}
static void distributed_client_forget_retried_inventory(long index) { forgotten = index; }
static long now;
static int throws;

static struct unit_datum *unit_get(long index) { return &unit; }
static long game_time_get(void) { return now; }
static boolean network_game_distributed_client(void) { return client; }
static boolean infection_unit_is_zombie(long index) { return zombie; }
static void mcc_grenades_set(long index, short type, short count) { extra_counts[type - 2] = count; }
static short carried(short type) { return type < 2 ? unit.unit.grenade_counts[type] : extra_counts[type - 2]; }
void network_objects_note_grenade_throw(long unit_index, short grenade_type);
/* units.c's: refused with no grenade, or while the unit does something else */
static boolean unit_throw_grenade_begin(long index, real_vector2d const *alignment)
{
	if (busy || carried(unit.unit.current_grenade_index) <= 0)
		return FALSE;
	unit.unit.grenade_throw_state = _unit_grenade_throw_wind_up;
	network_objects_note_grenade_throw(index, unit.unit.current_grenade_index);
	throws++;
	return TRUE;
}
#include "under_test.inc"

enum { UNIT = 0x10005 };

static void set(short type, short count)
{
	if (type < 2)
		unit.unit.grenade_counts[type] = (char)count;
	else
		extra_counts[type - 2] = count;
}
/* the host's word, as distributed_client_apply_inventory takes it */
static void host_says(short type, short count, boolean may_have_thrown)
{
	set(type, network_objects_client_grenade_count(UNIT, type, count, may_have_thrown));
}
/* the relayed button */
static void button(short type)
{
	if (unit.unit.grenade_throw_state == _unit_grenade_throw_idle)
	{
		unit.unit.current_grenade_index = (char)type;
		unit_throw_grenade_begin(UNIT, NULL);
	}
}
/* the grenade reaches the hand (unit_throw_grenade_move_to_hand), and the throw ends */
static void hand(void)
{
	short type = unit.unit.current_grenade_index;

	if (unit.unit.grenade_throw_state == _unit_grenade_throw_wind_up)
	{
		if (carried(type) > 0)
			set(type, (short)(carried(type) - 1));
		unit.unit.grenade_throw_state = _unit_grenade_throw_in_hand;
	}
}
static void finish(void) { unit.unit.grenade_throw_state = _unit_grenade_throw_idle; }

int main(int argc, char **argv)
{
	char const *case_name = argv[1];
	short type;

	client = TRUE;
	now = 1000;
	memset(objects_client_unit_grenades, 0xFF, sizeof(objects_client_unit_grenades));

	CASE("quick-return")
	{
		struct distributed_object_change change = { UNIT + 0x10000, _object_change_delete };
		long slot = DATUM_INDEX_TO_ABSOLUTE_INDEX(UNIT);
		objects_client_has[slot] = UNIT;
		host_says(0, 3, TRUE);
		network_objects_handle_changes(&change, 1);
		CHECK(forgotten == NONE && objects_client_unit_grenades[slot].unit_index == UNIT, "wrong life removed");
		change.object_index = UNIT;
		network_objects_handle_changes(&change, 1);
		CHECK(forgotten == UNIT && objects_statistics.deletes == 1, "stale inventory survived departure");
		now += 3;
		objects_client_has[slot] = UNIT;
		host_says(0, 2, TRUE);
		CHECK(!throws && carried(0) == 2, "replayed another region's throw");
		host_says(0, 1, TRUE);
		CHECK(throws == 1, "new throw missed after reunion");
	}
	CASE("scripted")
	{
		host_says(0, 4, TRUE);
		input_disabled = TRUE;
		host_says(0, 3, TRUE);
		input_disabled = FALSE;
		unit.unit.flags = FLAG(_unit_suspended_bit);
		host_says(0, 2, TRUE);
		unit.unit.flags = 0;
		cinematic = TRUE;
		host_says(0, 1, TRUE);
		CHECK(!throws && carried(0) == 1, "scripted equipment loss caused a throw");
		cinematic = FALSE;
		host_says(0, 0, TRUE);
		CHECK(throws == 1, "lost the first real throw after the cinematic");
	}
	CASE("reunion")
	{
		host_says(0, 3, TRUE);
		now += EMPTY_INVENTORY_TICKS;
		host_says(0, 2, TRUE);
		CHECK(!throws && carried(0) == 2, "replayed a throw from another region");
		now -= 1;
		host_says(0, 1, TRUE);
		CHECK(!throws && carried(0) == 1, "replayed a throw from before rewind");
		now++;
		host_says(0, 0, TRUE);
		CHECK(throws == 1, "lost a new throw after a baseline change");
	}
	/* the last grenade's count comes before its button: thrown once, of its
	type (MCC's as well), none left */
	CASE("count-first")
	{
		for (type = 0; type < MAXIMUM_CLIENT_GRENADE_TYPES; type++)
		{
			throws = 0;
			host_says(type, 1, TRUE);
			unit.unit.current_grenade_index = (char)(type ^ 1);
			host_says(type, 0, TRUE);
			CHECK(throws == 1 && unit.unit.current_grenade_index == type, "type %d: thrown %d times, type %d", type,
				throws, unit.unit.current_grenade_index);
			button(type);
			hand();
			host_says(type, 0, TRUE);
			finish();
			button(type);
			CHECK(throws == 1 && carried(type) == 0, "type %d: thrown %d times, %d left", type, throws, carried(type));
		}
	}
	/* Several inventories can arrive before one tick moves the grenade to
	the hand. Only the first drop accounts for the throw. */
	CASE("repeated-count")
	{
		for (type = 0; type < MAXIMUM_CLIENT_GRENADE_TYPES; type++)
		{
			throws = 0;
			host_says(type, 2, TRUE);
			if (type & 1)
				button(type);
			host_says(type, 1, TRUE);
			host_says(type, 1, TRUE);
			host_says(type, 1, TRUE);
			hand();
			CHECK(throws == 1 && carried(type) == 1, "type %d: %d throws, %d left", type, throws, carried(type));
			host_says(type, 1, TRUE);
			finish();
			button(type);
			host_says(type, 1, TRUE);
			hand();
			CHECK(throws == 2 && !carried(type), "type %d: the next throw was already counted", type);
			finish();
		}
	}
	/* the button first, as most come: the host's count is that throw's,
	before the grenade is in the hand or after */
	CASE("button-first")
	{
		host_says(1, 3, TRUE);
		button(1);
		host_says(1, 2, TRUE);
		hand();
		CHECK(throws == 1 && carried(1) == 2, "winding up: thrown %d times, %d left", throws, carried(1));
		finish();
		now += 40;
		button(1);
		hand();
		now += 5;
		host_says(1, 2, TRUE);
		finish();
		now += 25;
		host_says(1, 1, TRUE);
		CHECK(throws == 2 && carried(1) == 1, "thrown: thrown %d times, %d left", throws, carried(1));
		/* (accounted for once: the next is another's) */
		host_says(1, 0, TRUE);
		CHECK(throws == 3, "the next, missed, not thrown: %d", throws);
	}
	/* a throw of long ago does not account for one missed now */
	CASE("old-throw")
	{
		host_says(0, 2, TRUE);
		button(0);
		hand();
		finish();
		now += GRENADE_THROW_TICKS + 1;
		host_says(0, 1, TRUE);
		CHECK(throws == 2, "thrown %d times", throws);
	}
	/* what is no throw: the first count, a pickup, more than one gone, the
	weapons changed too, a zombie's, a unit of another life, an AI unit's */
	CASE("no-throw")
	{
		host_says(0, 0, TRUE);
		host_says(0, 4, TRUE);
		host_says(0, 2, TRUE);
		host_says(0, 1, FALSE);
		CHECK(!throws && carried(0) == 1, "thrown %d times, %d left", throws, carried(0));
		bank = TRUE;
		host_says(0, 0, TRUE);
		CHECK(!throws && carried(0) == 0, "threw a deposited grenade");
		bank = FALSE;
		host_says(0, 1, TRUE);
		zombie = TRUE;
		host_says(0, 0, TRUE);
		zombie = FALSE;
		CHECK(!throws, "a zombie threw");
		host_says(0, 1, TRUE);
		CHECK(network_objects_client_grenade_count(UNIT + 0x10000, 0, 0, TRUE) == 0 && !throws, "another life's throw");
		host_says(0, 1, TRUE);
		unit.unit.player_index = NONE;
		host_says(0, 0, TRUE);
		CHECK(!throws, "an AI unit threw");
	}
	/* a unit that can not throw now: its count is the host's, its type its own */
	CASE("busy")
	{
		host_says(1, 1, TRUE);
		busy = TRUE;
		unit.unit.current_grenade_index = 0;
		host_says(1, 0, TRUE);
		CHECK(!throws && carried(1) == 0 && unit.unit.current_grenade_index == 0, "thrown %d, %d left, type %d", throws,
			carried(1), unit.unit.current_grenade_index);
	}
	return 0;
}
