// bnunu, OpenCE b05758da89 (AGPL-3.0)
// Grenade coverage adapted from Guven and chestahh, OpenCE #978 (AGPL-3.0).
/* A network game's client drives the host's units that no player has with
the control the host sent (network_actors.c, network_actors_drive): a
vehicle a recording drives as well as an actor's biped, so what the vehicle
makes of the control (its speed, its seat's power: its functions) is what
the host's makes of it. The real drive loop, in a world of a vehicle and a
biped. */
#include "harness.h"

typedef struct { real i, j; } real_vector2d;
#define SET_FLAG(flags, bit, value) ((value) ? ((flags) |= FLAG(bit)) : ((flags) &= ~FLAG(bit)))
struct unit_control_data { real_vector3d throttle; unsigned short control_flags; };
enum { _unit_grenade_throw_idle, _unit_grenade_throw_wind_up, _unit_grenade_throw_in_hand, _unit_grenade_throw_ending };
enum { _unit_control_throw_grenade_bit = 13 };
enum { _object_type_biped, _object_type_vehicle };
enum { _object_dead_bit };
enum { _object_outside_of_map_bit = 3 };
#define _object_mask_unit 3
enum { _actor_action_melee = 100, _actor_action_leap };
#define TICKS_PER_SECOND 30
#define MAXIMUM_NETWORK_ACTORS 8
#define HALO_PORT_MAXIMUM_OBJECTS_PER_MAP 2048

struct fake_unit
{
	struct { short type; long parent_object_index; unsigned long flags; unsigned long damage_flags; boolean kept_active; } object;
	struct
	{
		long player_index, parent_seat_index;
		long driver_object_index;
		boolean actively_controlled;
		boolean possessed;
		int controls;
		int throws;
		short grenade_throw_state;
		real throttle;
	} unit;
};
#define unit_datum fake_unit
static struct fake_unit units[256];
static long now;
static boolean has_grenade;

static void *object_try_and_get_and_verify_type(long index, unsigned long mask)
{
	return index >= 0 && index < 256 ? &units[index] : NULL;
}
static struct fake_unit *unit_get(long index) { return &units[index]; }
static struct fake_unit *object_get(long index) { return &units[index]; }
static long game_time_get(void) { return now; }
static void unit_set_actively_controlled(long index, boolean on) { units[index].unit.actively_controlled = on; }
/* (an object not automatically deactivated stays active away from the players) */
static void object_set_automatic_deactivation(long index, boolean automatic)
{
	units[index].object.kept_active = !automatic;
}
static void unit_set_possessed(long index, boolean on) { units[index].unit.possessed = on; }
static void unit_control(long index, struct unit_control_data const *control)
{
	units[index].unit.controls++;
	units[index].unit.throttle = control->throttle.i;
	/* The native animation can only start with a grenade in inventory. */
	if (TEST_FLAG(control->control_flags, _unit_control_throw_grenade_bit) && has_grenade &&
		units[index].unit.grenade_throw_state == _unit_grenade_throw_idle)
	{
		units[index].unit.grenade_throw_state = _unit_grenade_throw_wind_up;
		units[index].unit.throws++;
	}
}
static void unit_melee_attack_begin(long unit, boolean player, real_vector2d *alignment) {}
static void unit_leap_begin(long unit, real_vector2d *alignment) {}
static void unit_start_animation_impulse(long unit, short impulse, real_vector2d *alignment) {}
static void speech_play(long unit, long sound) {}
static void unit_port_play_user_animation(long unit, long graph, short animation, boolean interpolate, long flags) {}

typedef unsigned short word;
#define csmemset memset
#define _game_connection_network_server 1
#define game_connection() _game_connection_network_server
#define network_coop_active() FALSE
#include "client_actor.inc"
static struct host_actor host_actors[MAXIMUM_NETWORK_ACTORS];
static short host_actor_count;
static byte host_event_number;
static struct client_actor client_actors[MAXIMUM_NETWORK_ACTORS];
static short client_actor_count;
enum { _distributed_actor_rides_bit, _distributed_actor_shield_depleted_bit,
	_distributed_actor_shield_charging_bit, _distributed_actor_shield_over_charging_bit };
struct incoming { long unit_index, flags, vehicle_index, seat_index; real body_vitality, shield_vitality; };
static struct vitality { int shield_depleted, shield_charging, shield_over_charging; real body_vitality, shield_vitality; } health[256];
#define damage_get_network_state(i,d) (*(d) = health[i])
#define damage_set_network_state(i,d) (health[i] = *(d))
#define distributed_vitality_unpack(x) (x)
static void network_objects_set_seat(long i, long vehicle, long seat) {
	units[i].object.parent_object_index = vehicle;
	units[i].unit.parent_seat_index = seat;
}
static void unit_exit_seat_end_without_placement(long i) { network_objects_set_seat(i, NONE, NONE); }
#include "drive.inc"

enum { VEHICLE = 1, BIPED = 2, DRIVER = 3 };

static void reset(void)
{
	memset(units, 0, sizeof(units));
	for (int i = 4; i < 256; ++i) units[i].unit.player_index = NONE;
	memset(client_actors, 0, sizeof(client_actors));
	units[VEHICLE].object.type = _object_type_vehicle;
	units[BIPED].object.type = units[DRIVER].object.type = _object_type_biped;
	units[VEHICLE].unit.player_index = units[BIPED].unit.player_index = units[DRIVER].unit.player_index = NONE;
	/* (the vehicle's AI driver, idle while the recording drives) */
	units[VEHICLE].unit.driver_object_index = DRIVER;
	units[BIPED].unit.driver_object_index = units[DRIVER].unit.driver_object_index = NONE;
	client_actor_count = 0;
	has_grenade = FALSE;
	now = 1000;
}

/* units.c's unit_update: a vehicle not possessed by a recording takes its
driver's throttle */
static void units_update(void)
{
	if (!units[VEHICLE].unit.possessed && units[VEHICLE].unit.driver_object_index != NONE)
		units[VEHICLE].unit.throttle = units[units[VEHICLE].unit.driver_object_index].unit.throttle;
}

/* the host's control for a unit, received this tick */
static struct client_actor *received(long unit_index, real throttle)
{
	struct client_actor *actor = &client_actors[client_actor_count++];

	actor->unit_index = unit_index;
	actor->received_time = now;
	actor->control.throttle.i = throttle;
	actor->throw_time = actor->throw_host_time = NONE;
	actor->impulse = NONE;
	actor->speech_sound = NONE;
	actor->user_animation_graph = NONE;
	return actor;
}

int main(int argc, char **argv)
{
	char const *case_name = argc > 1 ? argv[1] : "";

	CASE("lookup")
	{
		for (int i = 0; i < MAXIMUM_NETWORK_ACTORS; i++)
		{
			host_actor_for(100+i)->speech_sound = 30+i;
			client_actor_for(100+i)->speech_sound = 30+i;
		}
		/* Mirror packed-array removal and immediate reuse with a new salt. */
		host_actors[1] = host_actors[--host_actor_count];
		client_actors[1] = client_actors[--client_actor_count];
		CHECK(host_actor_for(0x10065)->speech_sound == NONE &&
		      client_actor_for(0x10065)->speech_sound == NONE, "reused slot inherited speech");
		CHECK(host_actor_for(107) == &host_actors[1] && client_actor_for(107) == &client_actors[1],
		      "swapped entry lost");
		CHECK(host_actor_for(107)->speech_sound == 37 && client_actor_for(107)->speech_sound == 37,
		      "swapped entry changed");
		host_actor_count = client_actor_count = 0;
		CHECK(host_actor_for(107) == host_actors && client_actor_for(107) == client_actors,
		      "stale entry after new game");
		CHECK(host_actors[0].speech_sound == NONE && client_actors[0].speech_sound == NONE,
		      "new game inherited speech");
		return 0;
	}
	CASE("event-wrap")
	{
		struct host_actor *actor = host_actor_for(BIPED);
		byte previous;
		int i;
		reset();
		note_action(BIPED, _actor_action_melee, NULL);
		previous = actor->impulse_number;
		for (i = 0; i < 254; i++) network_actors_note_speech(DRIVER, i);
		note_action(BIPED, _actor_action_leap, NULL);
		CHECK(actor->impulse_number && actor->impulse_number != previous, "leap mistaken for old melee");
		network_actors_note_speech(BIPED, 3);
		previous = actor->speech_number;
		for (i = 0; i < 254; i++) note_action(DRIVER, _actor_action_melee, NULL);
		network_actors_note_speech(BIPED, 4);
		CHECK(actor->speech_number && actor->speech_number != previous, "new dialogue suppressed");
		network_actors_note_user_animation(BIPED, 5, 6, FALSE);
		previous = actor->user_animation_number;
		for (i = 0; i < 254; i++) network_actors_note_speech(DRIVER, i);
		network_actors_note_user_animation(BIPED, 5, 7, TRUE);
		CHECK(actor->user_animation_number && actor->user_animation_number != previous, "new animation suppressed");
		return 0;
	}
	CASE("state-capacity")
	{
		reset();
		for (int i = 0; i < MAXIMUM_NETWORK_ACTORS; ++i) received(100+i, 0.25f);
		struct incoming state = { DRIVER, FLAG(_distributed_actor_rides_bit), VEHICLE, 1, .58f, .2f };
		CHECK(apply_at_capacity(&state) && health[DRIVER].body_vitality == .58f &&
			units[DRIVER].object.parent_object_index == VEHICLE, "full controls lost damage or boarding");
		state.flags = 0;
		state.shield_vitality = .8f;
		CHECK(apply_at_capacity(&state) && health[DRIVER].shield_vitality == .8f &&
			units[DRIVER].object.parent_object_index == NONE, "full controls lost recovery or dismount");
		CHECK(!client_actor_for(DRIVER), "displaced live control");
		return 0;
	}
	CASE("replacement-capacity")
	{
		reset();
		host_actor_for(VEHICLE)->state_change_sends = 2;
		received(VEHICLE, 0.75f);
		for (int i = 1; i < MAXIMUM_NETWORK_ACTORS; ++i)
		{
			host_actor_for(100+i)->speech_sound = 27;
			received(100+i, 0.25f);
		}
		network_actors_drive();
		CHECK(!host_actor_for(DRIVER) && !client_actor_for(DRIVER), "live entry evicted");
		units[VEHICLE].object.damage_flags = FLAG(_object_dead_bit);
		struct host_actor *host = host_actor_for(DRIVER);
		struct client_actor *guest = client_actor_for(DRIVER);
		CHECK(host && !host->state_change_sends && host->impulse == NONE, "replacement lost host slot or inherited events");
		CHECK(guest && !guest->driven && guest->throw_time == NONE, "replacement lost guest slot or inherited control");
		CHECK(!units[VEHICLE].unit.possessed && !units[VEHICLE].object.kept_active, "dead vehicle still driven");
		CHECK(host_actor_for(101)->speech_sound == 27 && client_actor_for(101)->driven, "lost surviving actor");
		return 0;
	}
	CASE("expired-capacity")
	{
		reset();
		received(VEHICLE, 0.75f)->played_speech_number = 19;
		++now;
		for (int i = 1; i < MAXIMUM_NETWORK_ACTORS; ++i) received(100+i, 0.25f);
		network_actors_drive();
		now += CONTROL_HELD_TICKS - 1;
		CHECK(!client_actor_for(DRIVER) && units[VEHICLE].unit.possessed, "released before timeout");
		++now;
		struct client_actor *guest = client_actor_for(DRIVER);
		CHECK(guest && !guest->played_speech_number && !guest->driven, "new actor missed expired slot");
		CHECK(!units[VEHICLE].unit.possessed && !units[VEHICLE].object.kept_active, "expired vehicle remained controlled");
		CHECK(client_actor_for(101)->driven, "released current control");
		return 0;
	}
	CASE("handoff-capacity")
	{
		struct client_actor *actor;
		int i;
		reset();
		received(VEHICLE, 0.75f);
		received(BIPED, 0.5f)->played_speech_number = 27;
		network_actors_drive();
		for (i = 2; i < MAXIMUM_NETWORK_ACTORS; i++) received(100 + i, 0.25f);
		CHECK(!client_actor_for(DRIVER), "displaced active control at capacity");
		network_actors_client_bsp_changed();
		CHECK(!units[VEHICLE].unit.possessed, "source vehicle still possessed");
		actor = client_actor_for(BIPED);
		CHECK(actor && actor->played_speech_number == 27, "lost persistent unit history");
		actor->control_invalidated = FALSE;
		for (i = 1; i < MAXIMUM_NETWORK_ACTORS; ++i)
		{
			actor = client_actor_for(200 + i);
			CHECK(actor && actor->unit_index == 200 + i && !actor->driven && !actor->control_invalidated &&
				!actor->played_speech_number && actor->speech_sound == NONE && actor->impulse == NONE &&
				actor->user_animation_graph == NONE, "destination slot %d lost or inherited a control", i);
			actor->received_time = now;
		}
		CHECK(!client_actor_for(DRIVER) && client_actor_count == MAXIMUM_NETWORK_ACTORS &&
			client_actor_for(BIPED)->played_speech_number == 27, "replaced destination control");
		return 0;
	}
	CASE("vehicle")
	{
		/* a recording's vehicle: actively controlled, possessed, kept
		active, and driven with the host's control each tick, which it keeps
		over its idle driver's */
		reset();
		received(VEHICLE, 0.75f);
		network_actors_drive();
		units_update();
		now++;
		network_actors_drive();
		units_update();
		CHECK(units[VEHICLE].unit.actively_controlled && units[VEHICLE].unit.possessed,
			"the vehicle is not actively controlled (%d) or possessed (%d)", units[VEHICLE].unit.actively_controlled,
			units[VEHICLE].unit.possessed);
		CHECK(units[VEHICLE].object.kept_active, "the vehicle is not kept active away from the players");
		CHECK(units[VEHICLE].unit.controls == 2 && units[VEHICLE].unit.throttle == 0.75f,
			"the vehicle was driven %d times, throttle %.2f", units[VEHICLE].unit.controls, units[VEHICLE].unit.throttle);
		return 0;
	}
	CASE("biped")
	{
		/* an actor's biped, as before */
		reset();
		received(BIPED, 0.5f);
		network_actors_drive();
		CHECK(units[BIPED].unit.actively_controlled && units[BIPED].unit.controls == 1, "the biped was not driven");
		CHECK(!units[BIPED].unit.possessed && !units[BIPED].object.kept_active,
			"an actor's biped was taken for a recording's");
		return 0;
	}
	CASE("released")
	{
		/* the host stopped sending (the recording ended): once the control
		has been held its while, the vehicle is let go of */
		reset();
		received(VEHICLE, 0.75f);
		network_actors_drive();
		now += 2 * TICKS_PER_SECOND + 1;
		network_actors_drive();
		CHECK(!units[VEHICLE].unit.actively_controlled && !units[VEHICLE].unit.possessed &&
			!units[VEHICLE].object.kept_active && client_actor_count == 0,
			"the vehicle is still held: actively %d, possessed %d, kept active %d, %d entries",
			units[VEHICLE].unit.actively_controlled, units[VEHICLE].unit.possessed, units[VEHICLE].object.kept_active,
			client_actor_count);
		CHECK(units[VEHICLE].unit.controls == 1, "the vehicle was driven after it was let go of");
		return 0;
	}
	CASE("outside")
	{
		/* a recording's vehicle out of the map, where the host sends no place
		of it: left as it was, not flown by itself */
		reset();
		units[VEHICLE].object.flags |= FLAG(_object_outside_of_map_bit);
		received(VEHICLE, 0.75f);
		network_actors_drive();
		CHECK(!units[VEHICLE].unit.actively_controlled && !units[VEHICLE].unit.possessed &&
			!units[VEHICLE].object.kept_active && units[VEHICLE].unit.controls == 0,
			"a vehicle out of the map was driven: actively %d, possessed %d, kept active %d, %d controls",
			units[VEHICLE].unit.actively_controlled, units[VEHICLE].unit.possessed, units[VEHICLE].object.kept_active,
			units[VEHICLE].unit.controls);
		CHECK(client_actor_count == 1, "the host's control was dropped");
		return 0;
	}
	CASE("leaves")
	{
		/* driven in the map, let go of as it leaves it, and taken again once
		the host's states bring it back */
		reset();
		received(VEHICLE, 0.75f);
		network_actors_drive();
		units[VEHICLE].object.flags |= FLAG(_object_outside_of_map_bit);
		now++;
		network_actors_drive();
		CHECK(!units[VEHICLE].unit.actively_controlled && !units[VEHICLE].unit.possessed &&
			!units[VEHICLE].object.kept_active && units[VEHICLE].unit.controls == 1,
			"a vehicle that left the map is still driven: actively %d, possessed %d, kept active %d, %d controls",
			units[VEHICLE].unit.actively_controlled, units[VEHICLE].unit.possessed, units[VEHICLE].object.kept_active,
			units[VEHICLE].unit.controls);
		units[VEHICLE].object.flags &= ~FLAG(_object_outside_of_map_bit);
		now++;
		network_actors_drive();
		CHECK(units[VEHICLE].unit.actively_controlled && units[VEHICLE].unit.possessed &&
			units[VEHICLE].object.kept_active && units[VEHICLE].unit.controls == 2,
			"a vehicle back in the map was not taken again");
		return 0;
	}
	CASE("throw-host")
	{
		struct host_actor *actor;
		word button = FLAG(_unit_control_throw_grenade_bit);
		int tick;
		reset();
		actor = host_actor_for(BIPED);
		CHECK(actor_control_flags_for_send(actor, button | 1, _unit_grenade_throw_idle) == 1,
			"a refused throw reached the client");
		for (tick = 0; tick < 7; ++tick)
		{
			word flags = actor_control_flags_for_send(actor, 1, _unit_grenade_throw_wind_up);
			CHECK(flags == (tick < 3 ? button | 1 : 1), "unexpected throw flags at tick %d", tick);
		}
		CHECK(!actor_control_flags_for_send(actor, 0, _unit_grenade_throw_ending), "repeated during release");
		CHECK(actor_control_flags_for_send(actor, 0, _unit_grenade_throw_wind_up) == button, "lost a new throw");
		return 0;
	}
	CASE("throw")
	{
		/* Lose the first two packets. The third and its clear arrive in the
		 * same tick, followed by the inventory two ticks later. */
		struct client_actor *actor;
		word button = FLAG(_unit_control_throw_grenade_bit);
		int tick;
		reset();
		actor = client_actor_for(BIPED);
		actor->received_time = now;
		actor_receive_control_flags(actor, button, now, 102);
		actor_receive_control_flags(actor, 1, now, 103);
		for (tick = 0; tick < 30; tick++, now++)
		{
			has_grenade = tick >= 2;
			if (tick == 20)
				units[BIPED].unit.grenade_throw_state = _unit_grenade_throw_idle;
			if (tick == 21)
				actor_receive_control_flags(actor, button, now, 101);
			network_actors_drive();
			if (tick == 2)
			{
				CHECK(units[BIPED].unit.throws == 1, "throw missed after the inventory arrived");
				CHECK(actor->control.control_flags == 1, "the host's control changed");
			}
		}
		CHECK(units[BIPED].unit.throws == 1, "thrown %d times", units[BIPED].unit.throws);
		actor_receive_control_flags(actor, button, now, 130);
		network_actors_drive();
		CHECK(units[BIPED].unit.throws == 2, "next throw suppressed");
		return 0;
	}
	CASE("throw-late")
	{
		struct client_actor *actor;
		word button = FLAG(_unit_control_throw_grenade_bit);
		reset();
		actor = received(BIPED, 0.5f);
		actor_receive_control_flags(actor, button, now, 100);
		network_actors_drive();
		now += THROW_HELD_TICKS;
		/* A repeated entry cannot refresh an expired retry window. */
		actor_receive_control_flags(actor, button, now, 102);
		has_grenade = TRUE;
		network_actors_drive();
		now++;
		network_actors_drive();
		CHECK(!units[BIPED].unit.throws, "a throw after the retry window");
		return 0;
	}
	CASE("throw-busy")
	{
		struct client_actor *actor;
		reset();
		actor = received(BIPED, 0.5f);
		actor_receive_control_flags(actor, FLAG(_unit_control_throw_grenade_bit), now, 100);
		has_grenade = TRUE;
		units[BIPED].unit.grenade_throw_state = _unit_grenade_throw_ending;
		network_actors_drive();
		units[BIPED].unit.grenade_throw_state = _unit_grenade_throw_idle;
		now++;
		network_actors_drive();
		CHECK(!units[BIPED].unit.throws, "replayed a throw already ending");
		return 0;
	}
	CASE("throw-handoff")
	{
		struct client_actor *actor;
		reset();
		actor = received(BIPED, 0.5f);
		actor_receive_control_flags(actor, FLAG(_unit_control_throw_grenade_bit), now, 100);
		network_actors_drive();
		network_actors_client_bsp_changed();
		now++;
		has_grenade = TRUE;
		actor_receive_control_flags(actor, 0, now, 103);
		network_actors_drive();
		CHECK(!units[BIPED].unit.throws && units[BIPED].unit.controls == 2,
			"old throw survived the BSP handoff or actor stayed inactive");
		return 0;
	}
	fprintf(stderr, "no case %s\n", case_name);
	return 2;
}
