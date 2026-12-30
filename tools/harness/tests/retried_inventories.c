#include "harness.h"
#include <math.h>

typedef unsigned short word;
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#include "config.inc"
#define csmemset memset
#define csmemcpy memcpy
#define SET_FLAG(v,b,on) ((v) = (on) ? (v)|FLAG(b) : (v)&~FLAG(b))
static boolean coop = TRUE;
static boolean network_coop_active(void) { return coop; }

/* A client's world: the host's objects, each here or not yet (the stream
makes them, and can trail the host's inventories, which go as datagrams);
units that carry weapons of one magazine. */
#define OBJECT_COUNT 256
#define OBJECT(n) (0x10000L | (n))
#define TAG_BLOCK_GET_ELEMENT(block, index, type) (&((type *)(block)->address)[index])
struct tag_block { long count; void *address; };
struct weapon_magazine_definition { short rounds_total_initial, rounds_total_maximum, rounds_loaded_maximum; };
struct weapon_definition { struct { struct tag_block magazines; } weapon; };
struct weapon_magazine { short rounds_total, rounds_loaded; };
struct weapon_datum { long definition_index; struct {long parent_object_index,owner_player_index;unsigned long flags;} object;
 struct {unsigned long flags;} item;
 struct { unsigned flags; struct weapon_magazine magazines[2]; real age; } weapon; };
struct unit_datum
{
	struct { unsigned long damage_flags; } object;
	struct
	{
		long player_index;
		long weapon_object_indices[MAXIMUM_WEAPONS_PER_UNIT];
		short current_weapon_index, desired_weapon_index;
		char grenade_counts[NUMBER_OF_UNIT_GRENADE_TYPES];
		short grenade_throw_state, current_grenade_index, desired_grenade_index;
	} unit;
};
struct player_datum { short local_player_index; };
static struct { boolean here; short type; } objects[OBJECT_COUNT];
static struct unit_datum units[OBJECT_COUNT];
static struct weapon_datum weapons[OBJECT_COUNT];
static struct weapon_magazine_definition magazine_definition = {0, 500, 100};
static struct weapon_definition weapon_definition = {{{1, &magazine_definition}}};
static struct player_datum player;
static long now;

static boolean here(long index)
{
	return index != NONE && (index >> 16) == 1 && (index & 0xFFFF) < OBJECT_COUNT && objects[index & 0xFFFF].here;
}
static boolean network_objects_client_has(long index) { return here(index); }
static void *object_try_and_get_and_verify_type(long index, unsigned long mask)
{
	if (!here(index) || !TEST_FLAG(mask, objects[index & 0xFFFF].type))
		return NULL;
	return objects[index & 0xFFFF].type == _object_type_weapon ? (void *)&weapons[index & 0xFFFF] : (void *)&units[index & 0xFFFF];
}
static struct unit_datum *unit_get(long index)
{
	CHECK(object_try_and_get_and_verify_type(index, _object_mask_unit), "not a unit here: %lx", index);
	return &units[index & 0xFFFF];
}
static struct weapon_datum *weapon_try_and_get(long index) { return object_try_and_get_and_verify_type(index, _object_mask_weapon); }
static struct weapon_definition *weapon_definition_get(long index) { return &weapon_definition; }
static long game_time_get(void) { return now; }
static struct player_datum *player_get(long index) { return &player; }
static boolean distributed_player_is_local(long player_index) { return player_index == 7; }
static boolean distributed_client_own_settled(long time) { return TRUE; }
/* Native release transfers one real item out of its previous owner's slots.
 * This fixture models that contract; it does not simulate pickup physics. */
static void distributed_client_release_item(long index, boolean dropped, boolean corpses_only)
{
	short object, slot;
	(void)dropped;
	CHECK(!corpses_only,"living inventory fixture received corpse-only release");
	for (object = 0; object < OBJECT_COUNT; object++)
		for (slot = 0; slot < MAXIMUM_WEAPONS_PER_UNIT; slot++)
			if (units[object].unit.weapon_object_indices[slot] == index)
				units[object].unit.weapon_object_indices[slot] = NONE;
	weapons[index & 0xFFFF].object.parent_object_index=NONE;
}
static void unit_network_forget_weapon(long unit_index, short slot) { unit_get(unit_index)->unit.weapon_object_indices[slot] = NONE; }
static void unit_network_drop_weapon(long unit_index, short slot) {
 long weapon=unit_get(unit_index)->unit.weapon_object_indices[slot];
 if(weapon!=NONE)weapons[weapon & 0xFFFF].object.parent_object_index=NONE;
 unit_network_forget_weapon(unit_index,slot);
}
static void unit_network_add_weapon(long unit_index, long weapon_index, short slot)
{
	unit_get(unit_index)->unit.weapon_object_indices[slot] = weapon_index;
	weapons[weapon_index & 0xFFFF].object.parent_object_index=unit_index;
}
/* (test_grenade_throws.py's) */
static short network_objects_client_grenade_count(long unit_index, short type, short count, boolean may_have_thrown)
{
	return count;
}
struct distributed_own_inventory;
static void distributed_client_note_own_inventory(struct distributed_own_inventory *own, long unit_index, boolean compare) {}
static boolean checkpoint_ready = TRUE;
static boolean distributed_checkpoint_ready(void) {return checkpoint_ready;}
struct profile_weapon {struct {long index;} weapon;short rounds_total;};
struct scenario_starting_profile {struct profile_weapon primary_weapon,secondary_weapon;};
static struct scenario {struct tag_block starting_profiles;} scenario;
static struct scenario *global_scenario_get(void) {return &scenario;}
#include "under_test.inc"

/* the stream makes one of the host's objects here: a unit carrying nothing,
or a weapon */
static void arrive(long index, short type)
{
	struct unit_datum *unit = &units[index & 0xFFFF];
	short slot;

	objects[index & 0xFFFF].here = TRUE;
	objects[index & 0xFFFF].type = type;
	memset(unit, 0, sizeof(*unit));
	unit->unit.player_index = NONE;
	unit->unit.current_weapon_index = NONE;
	unit->unit.current_grenade_index = NONE;
	for (slot = 0; slot < MAXIMUM_WEAPONS_PER_UNIT; slot++)
		unit->unit.weapon_object_indices[slot] = NONE;
}

/* the host's inventory of a unit carrying two weapons (NONE: none) */
static struct distributed_inventory carrying(long unit_index, long first, long second, char grenades)
{
	struct distributed_inventory inventory;
	short slot;

	memset(&inventory, 0, sizeof(inventory));
	inventory.unit_index = unit_index;
	inventory.grenade_counts[0] = grenades;
	inventory.current_weapon_index = 0;
	for (slot = 0; slot < MAXIMUM_WEAPONS_PER_UNIT; slot++)
	{
		inventory.weapon_indices[slot] = slot == 0 ? first : slot == 1 ? second : NONE;
		inventory.rounds_total[slot][0] = (short)(100 * (slot + 1));
		inventory.rounds_loaded[slot][0] = (short)(10 * (slot + 1));
	}
	return inventory;
}

/* the host's inventory comes, as network_objects_handle_inventories takes it */
static void receive(struct distributed_inventory inventory)
{
	network_objects_handle_inventories(&inventory, 1);
}

static boolean kept(long unit_index)
{
	short index;

	for (index = 0; index < objects_client_retried_inventory_count; index++)
	{
		if (objects_client_retried_inventories[index].inventory.unit_index == unit_index)
			return TRUE;
	}
	return FALSE;
}

static long held(long unit_index, short slot) { return unit_get(unit_index)->unit.weapon_object_indices[slot]; }

static void reset(void)
{
	memset(objects, 0, sizeof(objects));
	memset(&player, 0, sizeof(player));
	memset(objects_client_retried_inventories, 0, sizeof(objects_client_retried_inventories));
	objects_client_retried_inventory_count = 0;
	now = 1000;
}

int main(int argc, char **argv)
{
	char const *case_name = argv[1];
	long unit = OBJECT(1), first = OBJECT(2), second = OBJECT(3);
	if (!strcmp(case_name, "trade-pose"))
	{
		struct distributed_inventory snapshot;
		reset();
		arrive(unit, _object_type_biped);
		arrive(first, _object_type_weapon);
		arrive(second, _object_type_weapon);
		units[1].unit.weapon_object_indices[0] = first;
		units[1].unit.weapon_object_indices[1] = second;
		weapons[3].weapon.flags = FLAG(_weapon_ally_swap_given_bit);
		distributed_inventory_from_unit(unit, &snapshot);
		CHECK(sizeof(snapshot)==64 && (byte *)&snapshot.swap_given-(byte *)&snapshot==7,
			"CE inventory wire layout changed");
		CHECK(snapshot.swap_given == 2, "incorrect GoatH1 NPC slot mask");
		coop = FALSE;
		struct distributed_inventory classic;
		distributed_inventory_from_unit(unit, &classic);
		CHECK(!classic.swap_given, "changed classic inventory");
		coop = TRUE;
		reset();
		weapons[3].weapon.flags = FLAG(_weapon_overheated_bit);
		arrive(unit, _object_type_biped);
		arrive(first, _object_type_weapon);
		receive(snapshot);
		CHECK(kept(unit) && !TEST_FLAG(weapons[2].weapon.flags,_weapon_ally_swap_given_bit), "wrong early weapon");
		arrive(second, _object_type_weapon);
		distributed_client_apply_retried_inventories();
		CHECK(!kept(unit) && held(unit,1)==second && TEST_FLAG(weapons[3].weapon.flags,_weapon_ally_swap_given_bit), "lost late pose");
		CHECK(TEST_FLAG(weapons[3].weapon.flags,_weapon_overheated_bit), "changed other weapon flags");
		receive(classic);
		now++;
		distributed_client_apply_retried_inventories();
		CHECK(!TEST_FLAG(weapons[3].weapon.flags,_weapon_ally_swap_given_bit), "legacy update retained pose");
		units[1].unit.player_index=7;
		receive(snapshot);
		CHECK(!TEST_FLAG(weapons[3].weapon.flags,_weapon_ally_swap_given_bit), "player received pose");
		return 0;
	}
	if (!strncmp(case_name, "ammo-", 5))
	{
		struct distributed_inventory snapshot;
		reset();
		arrive(unit, _object_type_biped);
		arrive(first, _object_type_weapon);
		arrive(second, _object_type_weapon);
		receive(carrying(unit, first, NONE, 2));
		unit_get(unit)->unit.current_weapon_index = 0;
		unit_get(unit)->unit.player_index = !strcmp(case_name, "ammo-own") ? 7 : 8;
		snapshot = carrying(unit, first, NONE, 2);
		if (!strcmp(case_name, "ammo-checkpoint"))
		{
			struct scenario_starting_profile profile = {0};
			struct weapon_magazine *saved = &weapon_try_and_get(first)->weapon.magazines[0];
			coop = TRUE;
			profile.primary_weapon.weapon.index = weapon_try_and_get(first)->definition_index;
			profile.primary_weapon.rounds_total = 620;
			scenario.starting_profiles.count = 1;
			scenario.starting_profiles.address = &profile;
			saved->rounds_total = 620;
			saved->rounds_loaded = 9;
			distributed_inventory_from_unit(unit, &snapshot);
			saved->rounds_total = 12;
			saved->rounds_loaded = 1;
			checkpoint_ready = FALSE;
			receive(snapshot);
			CHECK(!kept(unit) && saved->rounds_total == 620 && saved->rounds_loaded == 9,
				"remote checkpoint still has future ammo before simulation resumes");
			return 0;
		}
		snapshot.rounds_loaded[0][0] = 9;
		network_objects_handle_inventories(&snapshot, 1);
		struct weapon_magazine *mag = &weapon_try_and_get(first)->weapon.magazines[0];
		if (!strcmp(case_name, "ammo-own"))
		{
			CHECK(!kept(unit) && mag->rounds_loaded == 9, "local prediction delayed");
			return 0;
		}
		CHECK(kept(unit) && mag->rounds_loaded == 10, "post-shot snapshot applied before shot");
		if (!strcmp(case_name, "ammo-swap"))
		{
			snapshot = carrying(unit, second, NONE, 2);
			network_objects_handle_inventories(&snapshot, 1);
			CHECK(!kept(unit) && held(unit, 0) == second, "weapon swap delayed or superseded");
			return 0;
		}
		distributed_client_apply_retried_inventories();
		CHECK(mag->rounds_loaded == 10, "early retry applied");
		if (!strcmp(case_name, "ammo-shot")) --mag->rounds_loaded;
		now++;
		distributed_client_apply_retried_inventories();
		CHECK(!kept(unit) && mag->rounds_loaded == 9, "host correction lost or twice spent");
		return 0;
	}
	/* An old partial inventory must not reclaim an item after a newer host
	   inventory gave it to another unit, even when the missing tag arrives. */
	if (!strcmp(case_name, "ownership-transfer") || !strcmp(case_name, "ownership-recipient-late"))
	{
		long recipient = OBJECT(4);
		boolean recipient_late = !strcmp(case_name, "ownership-recipient-late");

		reset();
		arrive(unit, _object_type_biped);
		if (!recipient_late) arrive(recipient, _object_type_biped);
		arrive(first, _object_type_weapon);
		receive(carrying(unit, first, second, 2));
		CHECK(held(unit, 0) == first && kept(unit), "old partial inventory was not staged");
		now++;
		receive(carrying(recipient, first, NONE, 1));
		if (recipient_late)
		{
			arrive(recipient, _object_type_biped);
			distributed_client_apply_retried_inventories();
		}
		CHECK(held(recipient, 0) == first && held(unit, 0) == NONE, "fresh host transfer did not own the item");
		arrive(second, _object_type_weapon);
		now++;
		distributed_client_apply_retried_inventories();
		CHECK(held(recipient, 0) == first && held(unit, 0) != first, "queued inventory stole the transferred item back");
		CHECK(held(unit, 1) == second && !kept(unit), "transfer discarded the other weapon until host refresh");
		receive(carrying(unit, NONE, second, 2));
		CHECK(held(unit, 1) == second && held(recipient, 0) == first, "fresh host refresh did not recover the remaining gear");
		return 0;
	}
	short index;

	reset();
	/* a player spawned: its inventory comes before its unit and its weapon,
	is kept, and is applied in full the tick they have all come */
	CASE("unit-late")
	{
		receive(carrying(unit, first, NONE, 3));
		CHECK(kept(unit) && objects_client_retried_inventory_count == 1, "unit-late: not kept");
		arrive(first, _object_type_weapon);
		now++;
		distributed_client_apply_retried_inventories();
		CHECK(kept(unit), "unit-late: let go of before its unit came");
		arrive(unit, _object_type_biped);
		now++;
		distributed_client_apply_retried_inventories();
		CHECK(held(unit, 0) == first, "unit-late: its weapon not given once it came");
		CHECK(units[1].unit.grenade_counts[0] == 3 && weapons[2].weapon.magazines[0].rounds_total == 100 &&
			weapons[2].weapon.magazines[0].rounds_loaded == 10, "unit-late: its grenades or rounds not given");
		CHECK(!kept(unit) && objects_client_retried_inventory_count == 0, "unit-late: kept once applied");
	}
	/* its unit here, one of its weapons not: what is here is given at once,
	the rest once it comes */
	CASE("weapon-late")
	{
		arrive(unit, _object_type_biped);
		arrive(first, _object_type_weapon);
		receive(carrying(unit, first, second, 2));
		CHECK(held(unit, 0) == first && held(unit, 1) == NONE, "weapon-late: what is here not given at once");
		CHECK(kept(unit), "weapon-late: not kept for the weapon to come");
		now++;
		distributed_client_apply_retried_inventories();
		CHECK(kept(unit) && held(unit, 1) == NONE, "weapon-late: applied before its weapon came");
		arrive(second, _object_type_weapon);
		now++;
		distributed_client_apply_retried_inventories();
		CHECK(held(unit, 1) == second && weapons[3].weapon.magazines[0].rounds_total == 200,
			"weapon-late: the weapon not given once it came");
		CHECK(!kept(unit), "weapon-late: kept once applied");
	}
	/* a unit's newer inventory takes its older one's place */
	CASE("newest")
	{
		receive(carrying(unit, first, NONE, 1));
		now++;
		receive(carrying(unit, first, NONE, 4));
		CHECK(objects_client_retried_inventory_count == 1, "newest: %d kept of one unit", objects_client_retried_inventory_count);
		arrive(unit, _object_type_biped);
		arrive(first, _object_type_weapon);
		now++;
		distributed_client_apply_retried_inventories();
		CHECK(units[1].unit.grenade_counts[0] == 4, "newest: not the newest applied");
	}
	/* the list full: one more takes the oldest's place, and a kept unit's
	newer one its own */
	CASE("full")
	{
		for (index = 0; index < MAXIMUM_CLIENT_RETRIED_INVENTORIES; index++)
		{
			now++;
			receive(carrying(OBJECT(17 + index), NONE, NONE, 1));
		}
		CHECK(objects_client_retried_inventory_count == MAXIMUM_CLIENT_RETRIED_INVENTORIES,
			"full: %d kept of %d", objects_client_retried_inventory_count, MAXIMUM_CLIENT_RETRIED_INVENTORIES);
		now++;
		receive(carrying(OBJECT(200), NONE, NONE, 1));
		CHECK(!kept(OBJECT(17)) && kept(OBJECT(18)) && kept(OBJECT(200)), "full: not the oldest's place taken");
		now++;
		receive(carrying(OBJECT(201), NONE, NONE, 1));
		CHECK(!kept(OBJECT(18)) && kept(OBJECT(19)) && kept(OBJECT(201)), "full: not the next oldest's taken");
		now++;
		receive(carrying(OBJECT(19), NONE, NONE, 2));
		CHECK(kept(OBJECT(19)) && kept(OBJECT(20)), "full: a kept unit's newer one took another's place");
		CHECK(objects_client_retried_inventory_count == MAXIMUM_CLIENT_RETRIED_INVENTORIES, "full: %d kept",
			objects_client_retried_inventory_count);
	}
	/* a unit's whole inventory, come once all it names is here: its kept one
	is let go of, and never applied over it */
	CASE("forget")
	{
		long other = OBJECT(6);

		receive(carrying(unit, first, NONE, 1));
		receive(carrying(other, NONE, NONE, 1));
		arrive(unit, _object_type_biped);
		arrive(first, _object_type_weapon);
		receive(carrying(unit, first, NONE, 5));
		CHECK(!kept(unit) && kept(other) && objects_client_retried_inventory_count == 1, "forget: not let go of");
		now++;
		distributed_client_apply_retried_inventories();
		CHECK(units[1].unit.grenade_counts[0] == 5, "forget: the older applied over the newer");
	}
	/* let go of EMPTY_INVENTORY_TICKS after the newest of its unit's came,
	and not applied when its unit comes after */
	CASE("expiry")
	{
		long newest = now + EMPTY_INVENTORY_TICKS / 2;

		receive(carrying(unit, first, NONE, 1));
		now = newest;
		receive(carrying(unit, first, NONE, 1));
		now = newest + EMPTY_INVENTORY_TICKS - 1;
		distributed_client_apply_retried_inventories();
		CHECK(kept(unit), "expiry: let go of %d ticks after the newest", EMPTY_INVENTORY_TICKS - 1);
		now = newest + EMPTY_INVENTORY_TICKS;
		distributed_client_apply_retried_inventories();
		CHECK(!kept(unit), "expiry: kept %d ticks after the newest", EMPTY_INVENTORY_TICKS);
		arrive(unit, _object_type_biped);
		arrive(first, _object_type_weapon);
		now++;
		distributed_client_apply_retried_inventories();
		CHECK(held(unit, 0) == NONE, "expiry: applied after it was let go of");
	}
	return 0;
}
