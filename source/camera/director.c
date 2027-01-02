/*
DIRECTOR.C

symbols in this file:
000747D0 0040:
	_director_get (0000)
00074810 0020:
	_director_initialize (0000)
00074830 0010:
	_director_dispose (0000)
00074840 0050:
	_director_inhibit_facing (0000)
00074890 0050:
	_director_inhibit_input (0000)
000748E0 0050:
	_director_inhibited_facing (0000)
00074930 0050:
	_director_inhibited_input (0000)
00074980 0050:
	_director_set_mode (0000)
000749D0 00b0:
	_director_save_camera (0000)
00074A80 00a0:
	_director_get_perspective (0000)
00074B20 00f0:
	_director_desired_perspective (0000)
00074C10 0060:
	_director_set_camera (0000)
00074C70 0070:
	_director_initialize_variables (0000)
00074CE0 0220:
	_director_process_variables (0000)
00074F00 0070:
	_director_dispose_from_old_map (0000)
00074F70 0150:
	_director_load_camera (0000)
000750C0 0130:
	_director_rotate_cameras (0000)
000751F0 0060:
	_director_camera_deterministic (0000)
00075250 00d0:
	_director_choose_game_perspective (0000)
00075320 0130:
	_director_script_camera (0000)
00075450 01c0:
	_director_choose_camera_game (0000)
00075610 00b0:
	_director_choose_camera_editor (0000)
000756C0 00c0:
	_director_choose_camera_script_camera_record (0000)
00075780 03c0:
	_director_update_controls (0000)
00075B40 0050:
	_director_choose_camera (0000)
00075B90 00d0:
	_director_initialize_for_new_map (0000)
00075C60 01f0:
	_director_update (0000)
00075E50 0020:
	_director_initialize_for_saved_game (0000)
00256B18 0008:
	_director_game_camera_modes (0000)
00256B20 0008:
	_director_script_camera_record_camera_modes (0000)
00256B28 0004:
	_ticks_per_millisecond (0000)
00256B2C 0004:
	_friction (0000)
00256B30 0004:
	_acceleration_scale (0000)
00256B34 0004:
	_genius_boy (0000)
00256B38 000d:
	??_C@_0N@PCFDPHGK@first?5person?$AA@ (0000)
00256B48 0007:
	??_C@_06GIFLLBB@editor?$AA@ (0000)
00256B50 0007:
	??_C@_06CPNKLHAC@flying?$AA@ (0000)
00256B58 0009:
	??_C@_08GFACNFFL@orbiting?$AA@ (0000)
00256B64 000a:
	??_C@_09BEIPBMDN@following?$AA@ (0000)
00256B70 004c:
	??_C@_0EM@JCKEKCNI@local_player_index?$DO?$DN0?5?$CG?$CG?5local_p@ (0000)
00256BBC 0021:
	??_C@_0CB@MLDELAOE@c?3?2halo?2SOURCE?2camera?2director?4c@ (0000)
00256BE0 0013:
	??_C@_0BD@CNMFAHOJ@director?5scripting?$AA@ (0000)
00256BF4 002e:
	??_C@_0CO@JGFKNOPP@mode?$DO?$DN0?5?$CG?$CG?5mode?$DMNUMBER_OF_DIRECT@ (0000)
00256C24 0004:
	??_C@_03PPOCCAPH@?$CFf?6?$AA@ (0000)
00256C28 000a:
	??_C@_09MALOBAAJ@?$CFf?5?$CFf?5?$CFf?6?$AA@ (0000)
00256C34 000e:
	??_C@_0O@EOBEHDJM@d?3?2camera?4txt?$AA@ (0000)
00256C44 000a:
	??_C@_09LKGGBKMJ@?$CFs?5camera?$AA@ (0000)
00256C50 0004:
	__real@bb4de32e (0000)
00256C54 0004:
	__real@b851b717 (0000)
00256C58 0004:
	__real@3851b717 (0000)
00256C5C 0004:
	__real@37a4b5be (0000)
00256C60 0004:
	__real@b824b5be (0000)
002DCBA0 0018:
	_director_camera_mode_names (0000)
002DCBB8 0070:
	_variables (0000)
0031D048 03ea:
	_director_globals (0000)
	_director_camera_switch_fast (03e8)
*/

/* ---------- headers */

#include "controller_remap.h" /* port: port/linux/game/controller_remap_game.c */
#include "director.h"
#ifndef HALO_CONSOLE_NO_FORGE
#include "forge.h" /* port: port/common/modes/forge/game/forge.c */
#endif
#include "mcc_camera.h" /* port: port/linux/game/mcc_camera.c */
#include "stubbs_mode.h" /* port: port/linux/game/stubbs_mode.c */
#include "stubbs_player.h" /* port: port/linux/game/stubbs_player.c */

#include "camera_scripting.h"
#include "dead_camera.h"
#include "coop_spectate.h" /* port: port/linux/game/coop_spectate.c */
#include "network_coop.h"
#include "sightjack.h" /* port (this fork): port/linux/game/sightjack.c */
#include "follow_camera.h" /* port: port/linux/game/follow_camera.c */
#include "late_join.h" /* port: port/linux/game/late_join.c */
#include "editor_flying_camera.h"
#include "first_person_camera.h"
#include "items/weapons.h"
#include <math.h>
#include "flying_camera.h"
#include "following_camera.h"
#include "passenger_camera.h" /* port: port/linux/game/passenger_camera.c */
#include "../../port/linux/src/port_config.h"
#include "observer.h"
#include "orbiting_camera.h"

#include "editor/editor_stubs.h"
#include "game/game.h" /* port: game_connection */
#include "game/players.h"
#include "input/input.h"
#include "main/console.h"
#include "saved games/game_state.h"

#include "units/unit_definitions.h"
#include "units/units.h"
#if defined(HALO_GAME_BROWSER) && !defined(HALO_WEB)
#include "cutscene/cinematics.h"
#include "interface/hud_messaging.h"
#include "interface/ui_widget.h"
#include "networking/network_game_globals.h"
#include "networking/network_server_manager.h"
#include "physics/collision_features.h"
#include "physics/collisions.h"
#include "scenario/scenario.h"
#include "static_camera.h"
#include "tag_files/tag_files.h"
#include "units/biped_definitions.h"
#include "network_chat.h"
#include "halo_keyboard.h"
#ifndef HALO_SERVER
#include "network_recording.h"
#endif
#ifdef HALO_OPENXR
#include "../../port/linux/game/vr_render.h"
#endif
#endif

/* port: the player's movement and turn before the director's inhibit zeroes
them (player_control.c), which move the debug camera */
extern real_vector2d player_control_port_debug_throttle[];
extern real_euler_angles2d player_control_port_debug_facing[];

/* network_game_globals.c's */
boolean network_game_distributed_client(void);

/* ---------- constants */

/* ---------- macros */

/* ---------- structures */

struct camera_control
{
	short local_player_index;
	boolean active;
	boolean hold_zoom;
	real seconds_elapsed;
	real_euler_angles3d facing_delta;
	real_vector3d position_delta;
	real wheel_delta;
};

struct mouse_state
{
	long x;
	long y;
	long wheel_delta;
	byte buttons[2];
};

enum camera_control_flags
{
	_camera_control_forward_bit = 0,
	_camera_control_reverse_bit,
	_camera_control_left_bit,
	_camera_control_right_bit,
	_camera_control_up_bit,
	_camera_control_down_bit,
	_camera_control_roll_left_bit,
	_camera_control_roll_right_bit
};

static void director_process_variables(
	short local_player_index,
	unsigned long control_flags,
	real speed_delta);
static boolean director_update_controls(
	short local_player_index,
	struct camera_control *controls);

/* ---------- globals */

#if defined(HALO_GAME_BROWSER) && !defined(HALO_WEB)
static long forge_flight_unit = NONE;
static long forge_monitor_biped = NONE;
static boolean machinima_active;
static short machinima_bsp = NONE;
#ifndef HALO_SERVER
static boolean machinima_reviewing;
static boolean machinima_review_was_paused;
static boolean machinima_review_requested;
static boolean machinima_review_controls;
#endif
static boolean machinima_character_input;
static unsigned int machinima_previous_buttons;
static real machinima_speed;
static real machinima_boost;
static real machinima_smoothing;
static boolean machinima_collision;
static boolean machinima_bookmark_cut;
static real_vector2d machinima_throttle;
static void director_forge_flight_update(struct flying_camera *camera,
	struct flying_camera_action const *controls, struct camera_command *command);
#endif

static char const *director_camera_mode_names[NUMBER_OF_DIRECTOR_CAMERA_MODES] =
{
	"following",
	"orbiting",
	"flying",
	"editor",
	"first person"
};

static short const director_game_camera_modes[3] =
{
	_camera_first_person,
	_camera_flying,
	_camera_following
};

static short const director_script_camera_record_camera_modes[4] =
{
	_camera_first_person,
	_camera_flying,
	_camera_following,
	_camera_orbiting
};

static real const ticks_per_millisecond = 0.03f;
static real const friction = 5.f;
static real const acceleration_scale = 25.f;
static real const genius_boy = 1.3f;

static struct director_variable_definition variables[NUMBER_OF_DIRECTOR_VARIABLES] =
{
	{ 5, 4, NONE, { 0, 0 }, 0.15f, 0.f, -REAL_MAX, REAL_MAX, TRUE, { 0, 0, 0 } },
	{ 6, 7, NONE, { 0, 0 }, 0.075f, 0.f, -REAL_MAX, REAL_MAX, FALSE, { 0, 0, 0 } },
	{ 1, 0, NONE, { 0, 0 }, 0.075f, 0.f, -REAL_MAX, REAL_MAX, TRUE, { 0, 0, 0 } },
	{ 3, 2, NONE, { 0, 0 }, 0.075f, 0.f, -REAL_MAX, REAL_MAX, TRUE, { 0, 0, 0 } }
};

static struct director_globals director_globals = {0};
boolean director_camera_switch_fast = FALSE;
static boolean hyper_key_down = FALSE;
boolean *director_camera_scripted;

/* ---------- public code */

static struct director *director_get(
	short local_player_index)
{
	match_assert("c:\\halo\\SOURCE\\camera\\director.c", 179, local_player_index>=0 && local_player_index<MAXIMUM_NUMBER_OF_LOCAL_PLAYERS);
	return &director_globals.local_players[local_player_index];
}

void director_initialize(
	void)
{
	director_camera_scripted = game_state_malloc("director scripting", NULL, 4);
	*director_camera_scripted = FALSE;
	return;
}

void director_dispose(
	void)
{
	return;
}

void director_dispose_from_old_map(
	void)
{
	short local_player_index;

	controller_remap_reset(); /* port: release held actions and camera context between maps */
	sound_listener_motion_reset(NONE); /* port: discard motion across map unload */

	for (local_player_index = 0; local_player_index < MAXIMUM_NUMBER_OF_LOCAL_PLAYERS; local_player_index++)
	{
		struct director *director = director_get(local_player_index);

		director->camera_proc = NULL;
		director->debug_input_scale = 1.f;
		director->debug_controls = FALSE;
	}

	*director_camera_scripted = FALSE;
	return;
}

void director_inhibit_facing(
	short local_player_index)
{
	director_get(local_player_index)->inhibited_facing = TRUE;
	return;
}

void director_inhibit_input(
	short local_player_index)
{
	director_get(local_player_index)->inhibited_input = TRUE;
	return;
}

boolean director_inhibited_facing(
	short local_player_index)
{
	return director_get(local_player_index)->inhibited_facing;
}

boolean director_inhibited_input(
	short local_player_index)
{
	return director_get(local_player_index)->inhibited_input;
}

/* g0atbutt, OpenH1/goath1 1ba05b6c812a56e13387764e3c5c64c35d0f93bb
 * (#948, AGPL-3.0-or-later). Use the observed unit's lens. */
static real spectator_eye_fov(long index)
{
	struct unit_datum const *unit = unit_get(index);
	long weapon = unit_inventory_get_weapon(index, unit->unit.current_weapon_index);
	real fov = unit_definition_get(unit->definition_index)->unit.camera_field_of_view;

	if (weapon != NONE)
		fov = weapon_get_field_of_view(weapon, fov, (short)unit->unit.current_zoom_level);
	return fov >= 0.001f && fov <= _pi / 2.f ? fov : DEGREES_TO_RADIANS(70.f);
}

/* Per viewport, only while its actual command is an ally's eye view. */
static long spectator_eyes[MAXIMUM_NUMBER_OF_LOCAL_PLAYERS] = { NONE, NONE, NONE, NONE };

/* g0atbutt, OpenH1/goath1 #948, 1ba05b6c812a56e13387764e3c5c64c35d0f93bb
 * (AGPL-3.0-or-later). Remote aim updates can span several ticks.
 * On foot the camera has no roll. Rebuild its up axis after easing. */
static real_vector3d spectator_forward[MAXIMUM_NUMBER_OF_LOCAL_PLAYERS];

static void spectator_ease_aim(short local, long previous, long target,
	real seconds, struct observer_command *command)
{
	real_vector3d *last = &spectator_forward[local];
	real_vector3d aim = command->forward;

	if (previous == target && dot_product3d(last, &aim) > -0.99f)
	{
		real fraction = seconds > 0.f ? 1.f - (real)exp(-seconds / 0.06f) : 0.f;
		aim.i = last->i + (aim.i - last->i) * fraction;
		aim.j = last->j + (aim.j - last->j) * fraction;
		aim.k = last->k + (aim.k - last->k) * fraction;
		if (normalize3d(&aim) > 0.0001f)
		{
			command->forward = aim;
			observer_up_from_forward(&command->forward, &command->up);
		}
	}
	*last = command->forward;
}

long director_spectator_eyes(short local_player_index)
{
	return local_player_index >= 0 && local_player_index < MAXIMUM_NUMBER_OF_LOCAL_PLAYERS ?
		spectator_eyes[local_player_index] : NONE;
}

/* port: the unit whose motion the camera follows: the player's own in first
person or behind it, the one a dead player watches; NONE for a scripted,
editor or flying camera. For the sounds' Doppler effect (sound_manager.c). */
long director_get_followed_unit(
	short local_player_index)
{
	struct director *director = director_get(local_player_index);

	if (*director_camera_scripted)
		return NONE;
	if (director->camera_proc == (director_camera_update_proc)first_person_camera_update ||
		director->camera_proc == (director_camera_update_proc)following_camera_update)
		return player_control_get_unit_index(local_player_index);
	if (director->camera_proc == (director_camera_update_proc)dead_camera_update)
		return ((struct dead_camera *)director->camera_data)->unit_index;
	return NONE;
}

director_perspective director_get_perspective(
	short local_player_index)
{
	struct director *camera;

	camera = director_get(local_player_index);

	if (camera->camera_proc == first_person_camera_update)
	{
		if (camera->camera_change_pause == 0.f)
			camera->perspective = 0;
	}
	else if (camera->camera_proc == following_camera_update)
	{
		camera->perspective = 1;
	}
	else if (camera->camera_proc == (director_camera_update_proc)scripted_camera_update)
	{
		camera->perspective = 2;
	}
	else
	{
		camera->perspective = 3;
	}

	return camera->perspective;
}

short director_desired_perspective(
	long unit_index,
	director_perspective *perspective)
{
	short following = FALSE;

	/* OpenH1/goath1 bdfaf8cd5e, erin.cena. Do not follow a recycled unit. */
	struct unit_datum *unit = unit_index != NONE ? unit_try_and_get(unit_index) : NULL;
	*perspective = 0;
	if (!unit)
		return FALSE;
	if (unit->object.parent_object_index != NONE)
	{
		struct object_datum *parent_object = object_try_and_get(unit->object.parent_object_index);
		struct unit_seat *seat = parent_object && TEST_FLAG(_object_mask_unit, parent_object->object.type) ?
			unit_camera_seat(parent_object->definition_index, unit->unit.parent_seat_index) : NULL;
		if (seat)
		{
			boolean third_person_on_enter;

			third_person_on_enter = TEST_FLAG(seat->flags, _unit_seat_third_person_on_enter_bit);
			if (TEST_FLAG(seat->flags, _unit_seat_third_person_camera_bit))
				following = TRUE;
#ifdef HALO_HALO2
				HALO2({ /* port: every seat of a Halo 3 vehicle is third person (the Mongoose's
					passenger seat, its stand-in's, was first person) */ boolean h3_vehicle_seat_third_person(long vehicle_index);
					if (h3_vehicle_seat_third_person(unit->object.parent_object_index)) following = TRUE; })
#endif
			if (third_person_on_enter)
			{
				if (unit->unit.animation.state == _unit_state_entering_seat)
					*perspective = 1;
				else if (unit->unit.animation.state == _unit_state_exiting_seat)
					*perspective = 3;
				else
					*perspective = 2;
			}
			else
			{
				*perspective = 2;
			}
		}
		else if (parent_object && !TEST_FLAG(_object_mask_unit, parent_object->object.type))
		{
			*perspective = 2;
		}
	}

	if (*perspective == 1 || *perspective == 3)
		following = TRUE;

	/* port: MCC weapon cameras must select the same perspective for display
	 * and deterministic aiming. The adapter leaves legacy maps and seats alone. */
	if (mcc_camera_weapon_following(unit_index))
	{
		*perspective = _director_perspective_third_person;
		following = TRUE;
	}
#ifdef HALO_HALO2
	/* port: a Halo 3 turret carried off its mount (missile pod,
	flamethrower) seen from behind, as Halo 3 shows it: no first-person model
	for it in the maps (h3_weapon_camera.c) */
	HALO2({ boolean h3_weapon_camera_following(long unit_index); if (h3_weapon_camera_following(unit_index)) {
		*perspective = _director_perspective_third_person; following = TRUE; } })
#endif
	/* port: Stubbs mode's camera behind Stubbs, the same for drawing and
	aiming (port/linux/game/stubbs_player.c) */
	if (stubbs_mode_active() && stubbs_player_camera_following(unit_index, perspective))
		following = TRUE;

	return following;
}

void director_set_mode(
	short mode)
{
	match_assert("c:\\halo\\SOURCE\\camera\\director.c", 384, mode>=0 && mode<NUMBER_OF_DIRECTOR_GAME_MODES);
	if (director_globals.game_mode != mode)
	{
		director_globals.game_mode = mode;
		director_globals.initialize_camera = TRUE;
	}

	return;
}

void director_save_camera(
	void)
{
	FILE *file;
	/* port: the first local player's camera, not local player 0's: a game
	started from a controller's menus may have no local player 0 */
	short local_player_index = local_player_get_next(NONE);

	if (local_player_index == NONE)
		return;
	/* The port maps this special path into the active save root. */
	file = fopen("d:\\camera.txt", "w");
	if (file)
	{
		struct observer_result const *camera;

		camera = observer_get_camera(local_player_index);
		fprintf(file, "%f %f %f\n", camera->position.x, camera->position.y, camera->position.z);
		fprintf(file, "%f %f %f\n", camera->forward.i, camera->forward.j, camera->forward.k);
		fprintf(file, "%f %f %f\n", camera->up.i, camera->up.j, camera->up.k);
		fprintf(file, "%f\n", camera->field_of_view);
		fclose(file);
	}

	return;
}

static unsigned long render_camera_epoch;

unsigned long director_render_camera_epoch(void)
{
	return render_camera_epoch;
}

void director_mark_render_camera_cut(void)
{
	++render_camera_epoch;
}

static void director_set_camera(
	short local_player_index,
	director_camera_update_proc camera_proc,
	boolean interpolate)
{
	struct director *director = director_get(local_player_index);

	director->camera_proc = camera_proc;
	director_mark_render_camera_cut();
	sound_listener_motion_reset(local_player_index); /* port: camera selection is not listener motion */
	director->debug_input_scale = 1.f;
	director->debug_controls = FALSE;
	if (interpolate)
		director->camera_change_pause = 1.f;

	return;
}

static void director_apply_flying_pose(struct flying_camera *camera, real_point3d const *position,
	real_vector3d const *forward, real_vector3d const *up, real field_of_view)
{
	real_vector3d derived_up, cross_product;

	flying_camera_new_from_point_and_vector(camera, position, forward);
	observer_up_from_forward(forward, &derived_up);
	camera->roll = angle_between_vectors3d(up, &derived_up);
	cross_product3d(up, &derived_up, &cross_product);
	if (dot_product3d(&cross_product, forward) > 0.f)
		camera->roll = -camera->roll;
	camera->field_of_view = PIN(field_of_view, 0.001f, _pi / 2.f);
}

void director_load_camera(
	void)
{
	/* port: the first local player's (director_save_camera) */
	short local_player_index = local_player_get_next(NONE);
	FILE *file;

	if (local_player_index == NONE)
		return;
	file = fopen("d:\\camera.txt", "r");
	/* Older desktop builds wrote bookmarks in the data directory. */
	if (!file)
		file = fopen("camera.txt", "r");
	if (file)
	{
		real_point3d position;
		real_vector3d forward;
		real_vector3d stored_up;
		real field_of_view;
		struct director *director = director_get(local_player_index);
		struct flying_camera *camera =
			(struct flying_camera *)director->camera_data;

		int fields = fscanf(file, "%f %f %f %f %f %f %f %f %f %f",
			&position.x, &position.y, &position.z,
			&forward.i, &forward.j, &forward.k,
			&stored_up.i, &stored_up.j, &stored_up.k, &field_of_view);
		fclose(file);
		if (fields != 10 || !valid_real_point3d(&position) ||
			position.x < -5000.f || position.x > 5000.f ||
			position.y < -5000.f || position.y > 5000.f ||
			position.z < -5000.f || position.z > 5000.f ||
			!valid_real_vector3d_axes2(&forward, &stored_up) ||
			!valid_real(field_of_view) || field_of_view < 0.001f || field_of_view > _pi / 2.f)
			return;

		director_apply_flying_pose(camera, &position, &forward, &stored_up, field_of_view);
#if defined(HALO_GAME_BROWSER) && !defined(HALO_WEB)
		if (machinima_active && local_player_index == 0)
		{
			machinima_bookmark_cut = TRUE;
			director->camera_change_pause = 0.f;
			csmemset(&machinima_throttle, 0, sizeof(machinima_throttle));
		}
#endif
		director_set_camera(
			local_player_index,
			#if defined(HALO_GAME_BROWSER) && !defined(HALO_WEB)
			machinima_active && local_player_index == 0 ?
				(director_camera_update_proc)director_forge_flight_update :
#endif
				(director_camera_update_proc)flying_camera_update,
			FALSE);
		director->camera_mode_index = _camera_flying;
	}

	return;
}

/* port: the debug camera of director_load_camera at a position and facing of
the caller's, for the audio probe (port/linux/game/audio_probe.c) */
void director_set_flying_camera(
	short local_player_index,
	real_point3d const *position,
	real_vector3d const *forward)
{
	struct director *director = director_get(local_player_index);

	flying_camera_new_from_point_and_vector(
		(struct flying_camera *)director->camera_data,
		position,
		forward);
	director_set_camera(
		local_player_index,
		(director_camera_update_proc)flying_camera_update,
		FALSE);
	director->camera_mode_index = _camera_flying;

	return;
}

static void director_initialize_variables(
	short local_player_index)
{
	short variable_index;
	struct director *director = director_get(local_player_index);

	for (variable_index = 0;
		variable_index < NUMBER_OF_DIRECTOR_VARIABLES;
		variable_index++)
	{
		director->debug_variables[variable_index].value = variables[variable_index].initial_value;
		director->debug_variables[variable_index].delta = 0.f;
		director->debug_variables[variable_index].velocity = 0.f;
	}

	return;
}

static void director_process_variables(
	short local_player_index,
	unsigned long control_flags,
	real speed_delta)
{
	short variable_index;
	struct director *director = director_get(local_player_index);

	director->debug_input_scale *=
		(real)pow((double)genius_boy, (double)speed_delta);
	director->debug_input_scale =
		PIN(director->debug_input_scale, 0.01f, 50.f);

	for (variable_index = 0;
		variable_index < NUMBER_OF_DIRECTOR_VARIABLES;
		variable_index++)
	{
		struct director_variable_definition const *definition =
			&variables[variable_index];
		struct director_variable_instance *instance =
			&director->debug_variables[variable_index];
		real hyper_scale = definition->has_hyper_scale
			? director->debug_input_scale
			: 1.f;
		real velocity_scale =
			1.f - PIN(friction * director_globals.dtime, 0.f, 1.f);
		boolean negative = definition->negative_bit != NONE &&
			TEST_FLAG(control_flags, definition->negative_bit);
		boolean positive = definition->positive_bit != NONE &&
			TEST_FLAG(control_flags, definition->positive_bit);
		boolean reset = definition->reset_bit != NONE &&
			TEST_FLAG(control_flags, definition->reset_bit);

		instance->velocity *= velocity_scale;
		if (negative && !positive)
		{
			instance->velocity -=
				definition->scale * director_globals.dtime * hyper_scale * acceleration_scale;
		}
		else if (positive && !negative)
		{
			instance->velocity +=
				definition->scale * director_globals.dtime * hyper_scale * acceleration_scale;
		}
		else if (game_in_editor())
		{
			instance->velocity = 0.f;
		}

		instance->delta = director_globals.dtime * instance->velocity;
		if (reset)
			instance->value = definition->initial_value;
		else
			instance->value += instance->delta;
		instance->value =
			PIN(instance->value, definition->minimum, definition->maximum);
	}

	return;
}

static void director_rotate_cameras(
	short local_player_index,
	short const *camera_modes,
	short camera_mode_count)
{
	short camera_mode;
	struct director *director = director_get(local_player_index);

	director->camera_mode_index = (director->camera_mode_index + 1) % camera_mode_count;
	camera_mode = camera_modes[director->camera_mode_index];
	switch (camera_mode)
	{
	case _camera_following:
		following_camera_new((struct following_camera *)director->camera_data);
		director_set_camera(
			local_player_index,
			(director_camera_update_proc)following_camera_update,
			TRUE);
		break;

	case _camera_orbiting:
		orbiting_camera_new(
			(struct orbiting_camera *)director->camera_data,
			director->command.focus_distance,
			&director->command.forward);
		director_set_camera(
			local_player_index,
			(director_camera_update_proc)orbiting_camera_update,
			TRUE);
		break;

	case _camera_flying:
		flying_camera_new_from_point_and_vector(
			(struct flying_camera *)director->camera_data,
			&director->command.focus_position,
			&director->command.forward);
		director_set_camera(
			local_player_index,
			(director_camera_update_proc)flying_camera_update,
			TRUE);
		break;

	case _camera_editor:
		break;

	case _camera_first_person:
		first_person_camera_new((struct first_person_camera *)director->camera_data);
		director_set_camera(
			local_player_index,
			(director_camera_update_proc)first_person_camera_update,
			TRUE);
		break;

	default:
		display_assert(NULL, "c:\\halo\\SOURCE\\camera\\director.c", 512, TRUE);
		system_exit(NONE);
		break;
	}

	console_printf(
		FALSE,
		"%s camera",
		director_camera_mode_names[camera_modes[director->camera_mode_index]]);
	return;
}

#ifdef HALO_HALO2
HALO2(boolean h3_chase_camera_cut(long unit_index);)
#endif
static void director_choose_game_perspective(
	short local_player_index,
	boolean force)
{
#ifdef HALO_OPENXR
	static boolean seat_views[MAXIMUM_NUMBER_OF_LOCAL_PLAYERS];
	boolean visor;
#endif
	/* port: remember only local display choices, never a shared seat flag */
	static boolean local_following_views[MAXIMUM_NUMBER_OF_LOCAL_PLAYERS];
	boolean local_following = passenger_camera_enabled(local_player_index) ||
		on_foot_camera_enabled(local_player_index);
	director_perspective perspective;
	short following;
	long unit_index;
	struct director *director = director_get(local_player_index);

	unit_index = player_control_get_unit_index(local_player_index);
	following = director_desired_perspective(unit_index, &perspective);
	/* Local third-person views use the same deterministic aiming camera.
	 * Reconsider setting and zoom changes even when the seat state agrees. */
	if (local_following)
		following = TRUE;
#ifdef HALO_OPENXR
	visor = local_player_index == 0 && vr_render_vehicle_head(unit_index, NULL);
	if (visor)
		following = FALSE;
	if (visor != seat_views[local_player_index])
		force = TRUE;
	seat_views[local_player_index] = visor;
#endif
	if (force || director->seat_state != perspective ||
		local_following != local_following_views[local_player_index])
	{
		if (following == TRUE)
		{
			if (force || director->camera_proc == (director_camera_update_proc)first_person_camera_update)
			{
				following_camera_new((struct following_camera *)director->camera_data);
				director_set_camera(
					local_player_index,
					(director_camera_update_proc)following_camera_update,
#ifdef HALO_HALO2
					!force HALO2(&& !h3_chase_camera_cut(unit_index)));
#else
					!force);
#endif
			}
		}
		else if (force || director->camera_proc == (director_camera_update_proc)following_camera_update)
		{
			first_person_camera_new((struct first_person_camera *)director->camera_data);
			director_set_camera(
				local_player_index,
				(director_camera_update_proc)first_person_camera_update,
				!force);
		}

		director->seat_state = perspective;
	}

	/* port: a menu toggle can change the view without changing seats */
	local_following_views[local_player_index] = local_following;
	return;
}

void director_script_camera(
	boolean scripted)
{
	short local_player_index;

	*director_camera_scripted = scripted;
	for (local_player_index = 0;
		local_player_index < MAXIMUM_NUMBER_OF_LOCAL_PLAYERS;
		local_player_index++)
	{
		director_get(local_player_index);

		if (scripted)
		{
			director_set_camera(
				local_player_index,
				(director_camera_update_proc)scripted_camera_update,
				FALSE);
		}
		else
		{
			director_choose_game_perspective(local_player_index, TRUE);
		}

		scripted_camera_enable(scripted);
	}

	return;
}

#if defined(HALO_GAME_BROWSER) && !defined(HALO_WEB)
/* Adapt Faber/OpenCE-Forge's Play/Monitor split and native collision
 * checks. In Forge, the host's player stays parked while the camera flies. */
static boolean director_forge_flight_allowed(long unit_index)
{
	struct unit_datum const *unit;

	if (!network_game_forge_hosting() || network_game_host_cheats_refused() || !game_in_progress() ||
		cinematic_in_progress() || *director_camera_scripted || local_player_get_next(0) != NONE)
		return FALSE;
#ifdef HALO_OPENXR
	if (vr_openxr_running())
		return FALSE;
#endif
	unit = unit_try_and_get(unit_index);
	return unit && unit->object.parent_object_index == NONE &&
		!TEST_FLAG(unit->object.damage_flags, _object_dead_bit);
}

static void director_forge_flight_update(struct flying_camera *camera,
	struct flying_camera_action const *controls, struct camera_command *command)
{
	real_point3d origin = camera->position;
	struct collision_plane contact;
	real_vector3d displacement, clipped_velocity;

	flying_camera_update(camera, controls, command);
	if (controls->active && (!machinima_active || machinima_collision))
	{
		short bsp = machinima_active ? observer_get_camera_bsp(0, &origin, TRUE) : NONE;
		vector_from_points3d(&origin, &camera->position, &displacement);
		if (bsp != NONE && bsp != global_structure_bsp_index_get())
		{
			collision_move_structure_sphere(scenario_structure_bsp_preview(bsp, FALSE), bsp,
				&origin, &displacement, 0.20f, &camera->position);
		}
		else
		{
			collision_move_sphere(FLAG(_collision_test_structure_bit), &origin, &displacement, 0.20f,
				NONE, &camera->position, &clipped_velocity, 1, &contact);
		}
		command->position = camera->position;
	}
	if (machinima_active)
	{
		if (controls->active && scenario_uses_regional_gameplay(global_scenario_get()))
		{
			short bsp = observer_get_camera_bsp(0, &origin, TRUE);
			vector_from_points3d(&origin, &camera->position, &displacement);
			if (normalize3d(&displacement) > 0.f)
			{
				short next = players_visible_bsp_neighbor(bsp, &origin, &displacement, TRUE, NONE);
				/* The authored, same-coordinate switch disambiguates overlap.
				 * Starting inside its volume does not immediately switch back. */
				if (next != NONE && players_position_crosses_bsp_route(bsp, next, &camera->position) &&
					!players_position_crosses_bsp_route(bsp, next, &origin) &&
					scenario_structure_bsp_contains_point(scenario_structure_bsp_preview(next, FALSE), &camera->position))
					machinima_bsp = next;
				else
					machinima_bsp = observer_get_camera_bsp(0, &camera->position, TRUE);
			}
		}
		command->timer = machinima_character_input ? 0.f : machinima_smoothing;
		/* Recall is a cut. Don't record a flight through intervening geometry. */
		if (machinima_bookmark_cut)
		{
			command->timer = 0.f;
			SET_FLAG(command->flags, _observer_command_force_time_bit, TRUE);
			machinima_bookmark_cut = FALSE;
		}
	}
	if (forge_monitor_biped != NONE)
	{
		/* Keep the Monitor below and just to the left of the placement ray. */
		command->depth = 1.45f;
		set_real_vector3d(&command->offset, 0.f, 0.33f, 0.22f);
	}
}

void director_toggle_forge_flight(void)
{
	long unit_index = player_control_get_unit_index(0);

	if (machinima_active)
		return;
	if (forge_flight_unit != NONE)
	{
		forge_flight_unit = NONE;
		forge_monitor_biped = NONE;
		director_choose_game_perspective(0, TRUE);
		hud_print_notice(0, "Play mode");
	}
	else if (director_forge_flight_allowed(unit_index))
	{
		struct director *director = director_get(0);
		real_point3d origin;
		real_vector3d forward;
		unit_get_camera_position(unit_index, &origin);
		unit_get_aiming_vector(unit_index, &forward);
		flying_camera_new_from_point_and_vector((struct flying_camera *)director->camera_data, &origin, &forward);
		director_set_camera(0, (director_camera_update_proc)director_forge_flight_update, FALSE);
		forge_flight_unit = unit_index;
		forge_monitor_biped = tag_loaded(BIPED_DEFINITION_TAG, "characters\\monitor\\monitor");
		if (forge_monitor_biped != NONE && biped_definition_get(forge_monitor_biped)->object.model.index == NONE)
			forge_monitor_biped = NONE;
		hud_print_notice(0, forge_monitor_biped != NONE ?
			"Monitor | RMB / E / X: objects | Click / A: grab | R: rotate" :
			"Forge flight | RMB / E / X: objects | Click / A: grab | R: rotate");
	}
}

boolean director_forge_flight_active(short local_player_index)
{
	return local_player_index == 0 && forge_flight_unit != NONE;
}

long director_forge_monitor_biped(short local_player_index)
{
	return director_forge_flight_active(local_player_index) ? forge_monitor_biped : NONE;
}

boolean director_forge_flight_aim(long unit_index, real_point3d *position, real_vector3d *forward)
{
	struct observer_result const *view;
	if (unit_index == NONE || unit_index != forge_flight_unit ||
		player_control_get_unit_index(0) != unit_index ||
		!director_forge_flight_allowed(unit_index))
		return FALSE;
	view = observer_get_camera(0);
	*position = view->position;
	*forward = view->forward;
	return TRUE;
}

boolean director_machinima_active(short local_player_index)
{
	return local_player_index == 0 && machinima_active;
}

boolean director_machinima_flying(void)
{
	return machinima_active && !machinima_character_input;
}

short director_machinima_camera_bsp(short local_player_index)
{
	return director_machinima_active(local_player_index) ? machinima_bsp : NONE;
}

boolean director_machinima_reviewing(short local_player_index)
{
#ifdef HALO_SERVER
	return FALSE;
#else
	return local_player_index == 0 && machinima_reviewing;
#endif
}

static boolean director_private_camera_session(void)
{
	return (game_connection() == _game_connection_local && !network_game_is_active()) ||
		(game_connection() == _game_connection_network_server && network_game_port_hosting_local() &&
			network_game_is_splitscreen_local() &&
			network_game_server_port_remote_machine_count(global_network_game_server_get(), FALSE) == 0 &&
			!network_game_host_cheats_refused());
}

#ifndef HALO_SERVER
boolean director_camera_review_offered(void)
{
	return !network_game_forge_hosting() && director_private_camera_session();
}
#endif

static boolean director_machinima_allowed(void)
{
	struct scenario const *scenario = global_scenario_try_and_get();

	if (!scenario || !game_in_progress() || cinematic_in_progress() ||
		*director_camera_scripted || forge_flight_unit != NONE)
		return FALSE;
#ifdef HALO_OPENXR
	if (vr_openxr_running())
		return FALSE;
#endif
	/* Live flight owns only this view and its input. It works on clients too. */
	return TRUE;
}

/* Only the keyboard player's live, unscoped on-foot follow view. */
boolean director_third_person_adjustable(void)
{
	return !machinima_active && !director_machinima_reviewing(0) && director_machinima_allowed() &&
		director_get(0)->camera_proc == (director_camera_update_proc)following_camera_update &&
		sightjack_watched_unit(0) == NONE && on_foot_camera_enabled(0);
}

/* Adapted from thelinkin3000's SlipstreamCE playback_free_camera_speed
 * (75dd78a44c53, AGPL-3.0-or-later). Square the stick radius and ease
 * toward the requested velocity, with faster braking than acceleration. */
static void director_machinima_ease(real_vector2d input, real seconds)
{
	real magnitude = square_root(input.i * input.i + input.j * input.j);
	real radius = MIN(magnitude, 1.f);
	real_vector2d target = {{0.f, 0.f}};
	real_vector2d delta;
	real difference, step;

	if (magnitude > 0.f)
	{
		target.i = input.i * radius * radius / magnitude;
		target.j = input.j * radius * radius / magnitude;
	}
	delta.i = target.i - machinima_throttle.i;
	delta.j = target.j - machinima_throttle.j;
	difference = square_root(delta.i * delta.i + delta.j * delta.j);
	step = seconds / (radius * radius * radius * radius >=
		machinima_throttle.i * machinima_throttle.i + machinima_throttle.j * machinima_throttle.j ?
		0.2f : 0.08f);
	if (difference <= step)
		machinima_throttle = target;
	else
	{
		machinima_throttle.i += delta.i * step / difference;
		machinima_throttle.j += delta.j * step / difference;
	}
}

#ifndef HALO_SERVER
boolean director_request_camera_review(void)
{
	if (!director_machinima_allowed())
		return FALSE;
	machinima_review_requested = TRUE;
	return TRUE;
}

boolean director_camera_review_panel(void)
{
	return machinima_reviewing && machinima_review_controls && director_machinima_allowed() &&
		!ui_widgets_take_input() && !console_is_active() && !network_chat_typing();
}

static boolean director_update_camera_review(unsigned int pressed, real seconds)
{
	boolean toggle = (pressed & HALO_MACHINIMA_REVIEW) != 0 || machinima_review_requested;
	/* The review owns only the view. Keep the active simulation paused. */
	boolean allowed = (toggle || machinima_reviewing) && director_machinima_allowed() &&
		local_player_get_next(0) == NONE && director_camera_review_offered();

	if (machinima_review_requested && allowed && ui_widgets_take_input())
		ui_widgets_close_all_for_local_player(0);
	machinima_review_requested = FALSE;

	if (machinima_reviewing && (toggle || !allowed))
	{
		network_recording_review_close();
		machinima_reviewing = FALSE;
		game_time_set_paused(machinima_review_was_paused);
		if (!*director_camera_scripted)
			director_choose_game_perspective(0, TRUE);
		return TRUE;
	}
	if (!machinima_reviewing && toggle && allowed)
	{
		if (!network_recording_review_open())
		{
			hud_print_notice(0, "Camera Review needs a private camera track from this exact map.");
			return FALSE;
		}
		machinima_active = FALSE;
		machinima_character_input = FALSE;
		director_choose_game_perspective(0, TRUE);
		machinima_review_was_paused = game_time_get_paused();
		machinima_reviewing = TRUE;
		machinima_review_controls = TRUE;
		game_time_set_paused(TRUE);
	}
	if (!machinima_reviewing)
		return FALSE;
	if (!game_time_get_paused())
		game_time_set_paused(TRUE);
	if (pressed & HALO_MACHINIMA_REVIEW_CONTROLS)
		machinima_review_controls = !machinima_review_controls;
	network_recording_review_change(!!(pressed & HALO_MACHINIMA_REVIEW_NEWER) -
		!!(pressed & HALO_MACHINIMA_REVIEW_OLDER));
	director_inhibit_input(0);
	director_inhibit_facing(0);
	if (pressed & (HALO_MACHINIMA_REVIEW_PREV_CUT | HALO_MACHINIMA_REVIEW_NEXT_CUT))
	{
		network_recording_review_cut(!!(pressed & HALO_MACHINIMA_REVIEW_NEXT_CUT) -
			!!(pressed & HALO_MACHINIMA_REVIEW_PREV_CUT));
		return TRUE;
	}
	network_recording_review_update(seconds, (pressed & HALO_MACHINIMA_REVIEW_PLAY) != 0,
		!!(pressed & HALO_MACHINIMA_REVIEW_NEXT) - !!(pressed & HALO_MACHINIMA_REVIEW_PREVIOUS),
		!!(pressed & HALO_MACHINIMA_REVIEW_FASTER) - !!(pressed & HALO_MACHINIMA_REVIEW_SLOWER),
		!!(pressed & HALO_MACHINIMA_REVIEW_LAST) - !!(pressed & HALO_MACHINIMA_REVIEW_FIRST));
	return TRUE;
}
#endif

static boolean director_update_machinima(short local_player_index, struct camera_control *controls, boolean middle)
{
	struct director *director = director_get(local_player_index);
	struct flying_camera *camera = (struct flying_camera *)director->camera_data;
	unsigned int buttons, pressed;
	int raise, roll, zoom, speed, boost;
	float wheel;
	boolean keyboard_available;

	if (local_player_index != 0)
		return FALSE;

	buttons = halo_linux_machinima_keys(director_machinima_reviewing(0), &roll, &zoom, &speed, &wheel, &boost);
	keyboard_available = !ui_widgets_take_input() && !console_is_active() && !network_chat_typing();
	if (input_has_gamepad(0))
	{
		struct gamepad_state const *pad = input_get_gamepad_state(0);
		int up = !!pad->buttons[_gamepad_binary_button_dpad_up];
		int down = !!pad->buttons[_gamepad_binary_button_dpad_down];
		int left = !!pad->buttons[_gamepad_binary_button_dpad_left];
		int right = !!pad->buttons[_gamepad_binary_button_dpad_right];

#ifndef HALO_SERVER
		if (machinima_reviewing)
		{
			if (left) buttons |= HALO_MACHINIMA_REVIEW_PREVIOUS;
			if (right) buttons |= HALO_MACHINIMA_REVIEW_NEXT;
			if (down) buttons |= HALO_MACHINIMA_REVIEW_SLOWER;
			if (up) buttons |= HALO_MACHINIMA_REVIEW_FASTER;
			if (pad->buttons[_gamepad_analog_button_a]) buttons |= HALO_MACHINIMA_REVIEW_PLAY;
			if (pad->buttons[_gamepad_analog_button_b]) buttons |= HALO_MACHINIMA_REVIEW;
			if (pad->buttons[_gamepad_analog_button_x]) buttons |= HALO_MACHINIMA_REVIEW_CONTROLS;
			if (pad->buttons[_gamepad_analog_button_white]) buttons |= HALO_MACHINIMA_REVIEW_OLDER;
			if (pad->buttons[_gamepad_analog_button_black]) buttons |= HALO_MACHINIMA_REVIEW_NEWER;
		}
		else
#endif
		if (pad->buttons[_gamepad_binary_button_right_thumb])
		{
			if (up) buttons |= HALO_MACHINIMA_TOGGLE;
			if (down) buttons |= HALO_MACHINIMA_FOCUS;
			if (left) buttons |= HALO_MACHINIMA_SAVE;
			if (right) buttons |= HALO_MACHINIMA_LOAD;
		}
		else if (pad->buttons[_gamepad_binary_button_left_thumb])
		{
			zoom += up - down;
			if (left) buttons |= HALO_MACHINIMA_SMOOTHING;
			if (right) buttons |= HALO_MACHINIMA_COLLISION;
		}
		else
		{
			speed += up - down;
			roll += right - left;
		}
	}
	pressed = buttons & ~machinima_previous_buttons;
	machinima_previous_buttons = buttons;
	if (!keyboard_available)
		pressed = 0;

#ifndef HALO_SERVER
	if (director_update_camera_review(pressed, controls->seconds_elapsed))
		return TRUE;
#endif
	if (machinima_active && (!director_machinima_allowed() ||
		(pressed & HALO_MACHINIMA_TOGGLE)))
	{
		machinima_active = FALSE;
		machinima_character_input = FALSE;
		if (!*director_camera_scripted)
			director_choose_game_perspective(0, TRUE);
		return TRUE;
	}
	if (!machinima_active)
	{
		struct unit_datum const *unit;

		if ((pressed & HALO_CAMERA_TOGGLE_THIRD_PERSON) && director_machinima_allowed() &&
			sightjack_watched_unit(local_player_index) == NONE)
		{
			unit = unit_try_and_get(player_control_get_unit_index(local_player_index));
			if (unit && unit->object.type == _object_type_biped && unit->object.parent_object_index == NONE &&
				!TEST_FLAG(unit->object.damage_flags, _object_dead_bit))
			{
				char const *setting = "display.on_foot_third_person";
				boolean enabled = !config_boolean(setting);

				if (config_set(setting, enabled ? "true" : "false"))
				{
					director_choose_game_perspective(local_player_index, FALSE);
					hud_print_notice(local_player_index, enabled ? "Third person: Alt + wheel to zoom, Alt + arrows to pan" : "Third-person camera off");
				}
			}
			return FALSE;
		}

		if (!(pressed & HALO_MACHINIMA_TOGGLE))
			return FALSE;
		if (!director_machinima_allowed())
		{
			hud_print_notice(0, "Free camera is unavailable while another camera owns the view.");
			return FALSE;
		}
		unit = unit_try_and_get(player_control_get_unit_index(0));
		if (!unit || TEST_FLAG(unit->object.damage_flags, _object_dead_bit))
			return FALSE;

		{
			struct observer_result const *view = observer_get_camera(0);
			director_apply_flying_pose(camera, &view->position, &view->forward, &view->up, view->field_of_view);
		}
		director_set_camera(0, (director_camera_update_proc)director_forge_flight_update, FALSE);
		machinima_bsp = observer_get_camera_bsp(0, &camera->position, TRUE);
		machinima_active = TRUE;
		machinima_bookmark_cut = FALSE;
		machinima_character_input = FALSE;
		machinima_speed = 5.f;
		machinima_boost = 1.f;
		machinima_smoothing = 0.3f;
		machinima_collision = FALSE;
		hud_print_notice(0, "Free camera: wheel speed, Shift boost, Alt+X collision");
		csmemset(&machinima_throttle, 0, sizeof(machinima_throttle));
	}

	if (pressed & HALO_MACHINIMA_FOCUS)
	{
		machinima_character_input = !machinima_character_input;
		csmemset(&machinima_throttle, 0, sizeof(machinima_throttle));
		if (machinima_character_input)
		{
			/* Park at the actual visible pose, even mid-smoothing. */
			struct observer_result const *view = observer_get_camera(0);
			director_apply_flying_pose(camera, &view->position, &view->forward, &view->up, view->field_of_view);
		}
		/* The focus chord itself belongs to the camera, whichever way it went. */
		director_inhibit_input(0);
		director_inhibit_facing(0);
	}
	if (pressed & HALO_MACHINIMA_SAVE)
		director_save_camera();
	if (pressed & HALO_MACHINIMA_LOAD)
	{
		machinima_bsp = NONE;
		director_load_camera();
		machinima_bsp = observer_get_camera_bsp(0, &camera->position, TRUE);
	}
	if (pressed & HALO_MACHINIMA_SMOOTHING)
		machinima_smoothing = machinima_smoothing > 0.f ? 0.f : 0.3f;

	if (pressed & HALO_MACHINIMA_COLLISION)
	{
		machinima_collision = !machinima_collision;
		hud_print_notice(0, machinima_collision ? "Camera collision on" : "Camera collision off");
	}

	/* A held shortcut can also be a gameplay key (C, S or X). */
	if (machinima_character_input)
	{
		if (keyboard_available && buttons)
		{
			director_inhibit_input(0);
			director_inhibit_facing(0);
		}
		return TRUE;
	}

	director_inhibit_input(0);
	director_inhibit_facing(0);
	if (keyboard_available)
	{
		real seconds = PIN(controls->seconds_elapsed, 0.f, 0.05f);
		int tools_key, flight_key;
		real travel;
		halo_linux_forge_keys(&tools_key, &flight_key, &raise);
		if (input_has_gamepad(0))
		{
			struct gamepad_state const *pad = input_get_gamepad_state(0);
			raise += !!pad->buttons[_gamepad_analog_button_right_trigger] -
				!!pad->buttons[_gamepad_analog_button_left_trigger];
		}

		if (wheel != 0.f)
		{
			real scale = (real)pow(1.25, (double)PIN(wheel, -32.f, 32.f));
			machinima_speed = PIN(machinima_speed * scale, 0.5f, 35.f);
		}
		machinima_speed = PIN(machinima_speed * (1.f + PIN(speed, -1, 1) * seconds * 2.f), 0.5f, 35.f);
		/* Ease the speed modifier without changing the saved wheel speed. */
		machinima_boost += PIN((boost ? 3.f : 1.f) - machinima_boost, -16.f * seconds, 16.f * seconds);
		travel = machinima_speed * seconds * machinima_boost;
		camera->field_of_view = PIN(camera->field_of_view + PIN(zoom, -1, 1) * seconds, _pi / 9.f, _pi / 2.f);
		controls->hold_zoom = middle;
		director_machinima_ease(player_control_port_debug_throttle[0], seconds);
		controls->facing_delta.yaw = player_control_port_debug_facing[0].yaw;
		controls->facing_delta.pitch = player_control_port_debug_facing[0].pitch;
		controls->facing_delta.roll = PIN(roll, -1, 1) * seconds;
		controls->position_delta.i = machinima_throttle.i * travel;
		controls->position_delta.j = machinima_throttle.j * travel;
		controls->position_delta.k = PIN(raise, -1, 1) * travel;
		controls->active = TRUE;
	}
	return TRUE;
}

static boolean director_update_forge_controls(short local_player_index, struct camera_control *controls)
{
	if (local_player_index != 0 || forge_flight_unit == NONE)
		return FALSE;
	if (player_control_get_unit_index(0) != forge_flight_unit ||
		!director_forge_flight_allowed(forge_flight_unit))
	{
		forge_flight_unit = NONE;
		forge_monitor_biped = NONE;
		if (!*director_camera_scripted)
			director_choose_game_perspective(0, TRUE);
		return FALSE;
	}

	director_inhibit_input(0);
	director_inhibit_facing(0);
	if (!ui_widgets_take_input() && !console_is_active() && !network_chat_typing())
	{
		real_vector2d throttle = player_control_port_debug_throttle[0];
		/* ChupathingyCE Forge's native flight uses seconds-based motion and
		 * four-times thrust while the alternate flight key is held. */
		extern int halo_linux_forge_thrust(void);
		real speed = PIN(controls->seconds_elapsed, 0.f, 0.05f) * 5.f;
		int tools_key, flight_key, vertical;
		int thrust = halo_linux_forge_thrust();

		halo_linux_forge_keys(&tools_key, &flight_key, &vertical);
		if (input_has_gamepad(0))
		{
			struct gamepad_state const *pad = input_get_gamepad_state(0);
			vertical += !!pad->buttons[_gamepad_analog_button_black] -
				!!pad->buttons[_gamepad_analog_button_white];
			thrust |= pad->buttons[_gamepad_analog_button_left_trigger] != 0;
		}
		if (thrust)
			speed *= 4.f;
		controls->facing_delta.yaw = player_control_port_debug_facing[0].yaw;
		controls->facing_delta.pitch = player_control_port_debug_facing[0].pitch;
		controls->position_delta.i = throttle.i * speed;
		controls->position_delta.j = throttle.j * speed;
		controls->position_delta.k = PIN(vertical, -1, 1) * speed;
		controls->active = TRUE;
	}
	return TRUE;
}
#endif

static void director_choose_camera_game(
	short local_player_index,
	boolean initialize,
	boolean key)
{
	struct director *director = director_get(local_player_index);

	if (initialize)
	{
		first_person_camera_new((struct first_person_camera *)director->camera_data);
		director_set_camera(
			local_player_index,
			(director_camera_update_proc)first_person_camera_update,
			FALSE);
		return;
	}
	else
	{
		long player_index = local_player_get_player_index(local_player_index);
		struct player_datum *player = player_get(player_index);
		/* port: and a network co-op player who hasn't spawned yet, waiting for
		the level's first checkpoint, watches too */
		boolean use_dead_camera = player->unit_index == NONE &&
			(player->statistics.deaths > 0 || players_coop_waiting_to_start(player_index) ||
				late_join_waiting(player_index));

		/* port (this fork): a moderator watching a player sees through their
		eyes (port/linux/game/sightjack.c), their own player held still and
		its first-person weapon not drawn */
		if (sightjack_watched_unit(local_player_index) != NONE)
		{
			director->inhibited_input = TRUE;
			director->inhibited_facing = TRUE;
			director->perspective = _director_perspective_third_person;
			if (director->camera_proc != (director_camera_update_proc)sightjack_camera_update)
			{
				director_set_camera(
					local_player_index,
					(director_camera_update_proc)sightjack_camera_update,
					FALSE);
			}
			return;
		}
		if (director->camera_proc == (director_camera_update_proc)sightjack_camera_update)
			director_choose_game_perspective(local_player_index, TRUE);

#if defined(HALO_GAME_BROWSER) && !defined(HALO_WEB)
		if (local_player_index == 0 && (forge_flight_unit != NONE || machinima_active))
		{
			director->perspective = _director_perspective_third_person;
			return;
		}
#endif
		/* (port: not a client in another's game, the host's rules: a flying
		camera would see all of it, and one behind the player round its
		corners) */
		if (key && !network_game_distributed_client())
			director_rotate_cameras(local_player_index, director_game_camera_modes, 3);
		if (!*director_camera_scripted)
		{
			director_choose_game_perspective(local_player_index, initialize);
			if (use_dead_camera)
			{
				/* port: a dead network co-op player watches a living teammate
				(port/linux/game/coop_spectate.c), or its own body if nobody is
				alive; in multiplayer, one with a long wait to respawn follows a
				living player once the death camera is done
				(port/linux/game/follow_camera.c) */
				boolean cooperative = coop_spectating();
				boolean owned_death_view = cooperative || network_regional_bsp_active();
				long watched_unit_index = cooperative ? coop_spectate_unit(local_player_index) :
					follow_camera_unit(local_player_index);
				/* An invalid teammate target falls back to the player's own body. */
				long camera_unit_index = owned_death_view && watched_unit_index == NONE ? player->dead_unit_index : watched_unit_index;

				if (director->camera_proc != (director_camera_update_proc)dead_camera_update ||
					((owned_death_view || watched_unit_index != NONE) &&
						((struct dead_camera *)director->camera_data)->unit_index != camera_unit_index))
				{
					dead_camera_new(
						(struct dead_camera *)director->camera_data,
						local_player_index,
						watched_unit_index);
					director_set_camera(
						local_player_index,
						(director_camera_update_proc)dead_camera_update,
						TRUE);
				}
				if (watched_unit_index != NONE)
					coop_spectate_camera((struct dead_camera *)director->camera_data);
			}
			else if (director->camera_proc == (director_camera_update_proc)dead_camera_update)
			{
				director_choose_game_perspective(local_player_index, TRUE);
			}
		}
	}

	return;
}

static void director_choose_camera_editor(
	short local_player_index,
	boolean initialize,
	boolean key)
{
	struct director *director = director_get(local_player_index);

	if (initialize || director->camera_proc != (director_camera_update_proc)editor_camera_update)
	{
		editor_camera_new(
			(struct flying_camera *)director->camera_data,
			local_player_index);
		director_set_camera(
			local_player_index,
			(director_camera_update_proc)editor_camera_update,
			FALSE);
	}

	return;
}

static void director_choose_camera_script_camera_record(
	short local_player_index,
	boolean initialize,
	boolean key)
{
	if (initialize)
	{
		struct director *director = director_get(local_player_index);

		first_person_camera_new((struct first_person_camera *)director->camera_data);
		director_set_camera(
			local_player_index,
			(director_camera_update_proc)first_person_camera_update,
			FALSE);
	}
	else if (key)
	{
		director_rotate_cameras(
			local_player_index,
			director_script_camera_record_camera_modes,
			4);
	}

	return;
}

static boolean director_update_controls(
	short local_player_index,
	struct camera_control *controls)
{
	boolean switch_camera = FALSE;
	long player_index;
	/* port: the remapper receives camera availability, never enables it. */
	unsigned int pad_held, pad_pressed;
	int remapped;
	struct director *director = director_get(local_player_index);
	/* port: the debug camera's mouse button and keys (xinput_sdl.c) */
	int middle;
	int key_up;
	int key_down;
	float wheel;

	remapped = controller_remap_camera(local_player_index,
		director->camera_proc == (director_camera_update_proc)flying_camera_update ||
		director->camera_proc == (director_camera_update_proc)editor_camera_update ||
		director->camera_proc == (director_camera_update_proc)orbiting_camera_update,
		director->debug_controls, &pad_held, &pad_pressed);
	csmemset(controls, 0, sizeof(*controls));
	halo_linux_debug_camera_input(&middle, &key_up, &key_down, &wheel);
	controls->local_player_index = local_player_index;
	controls->seconds_elapsed = director_globals.dtime;
#ifndef HALO_CONSOLE_NO_FORGE
	/* port: Forge's monitor (port/common/modes/forge/game/forge.c) flies the flying
	camera by its own controls; the player's are not read */
	{
		struct forge_camera_input forge_input;

		if (forge_camera_input(local_player_index, director_globals.dtime, &forge_input))
		{
			controls->facing_delta.yaw = forge_input.facing_delta.yaw;
			controls->facing_delta.pitch = forge_input.facing_delta.pitch;
			controls->position_delta = forge_input.translation;
			controls->active = TRUE;
			director_inhibit_input(local_player_index);
			director_inhibit_facing(local_player_index);
			return FALSE;
		}
	}
#endif
#if defined(HALO_GAME_BROWSER) && !defined(HALO_WEB)
	if (director_update_machinima(local_player_index, controls, middle != 0) ||
		director_update_forge_controls(local_player_index, controls))
		return FALSE;
#endif
	player_index = player_get(
		local_player_get_player_index(local_player_index))->local_player_index;
	if (player_index != NONE && input_has_gamepad((short)player_index))
	{
		unsigned long control_flags;
		struct gamepad_state const *gamepad =
			input_get_gamepad_state((short)player_index);

		if (director_camera_switch_fast)
		{
			switch_camera =
				gamepad->buttons[_gamepad_analog_button_black] == 1;
		}
		else
		{
			byte ticks = gamepad->buttons[_gamepad_analog_button_black];
			/* The hold count is in 30 Hz ticks (input_xbox.c) and this runs
			once a frame, several frames a tick: switch once per second held,
			on the frame the count reaches it. */
			static byte last_ticks[MAXIMUM_NUMBER_OF_LOCAL_PLAYERS];

			switch_camera = ticks > 0 && ticks % TICKS_PER_SECOND == 0 &&
				ticks != last_ticks[local_player_index];
			last_ticks[local_player_index] = ticks;
		}

		/* port: cycle the camera from its physical binding in every context;
		 * the director's existing camera selection still enforces permissions. */
#ifdef HALO_HALO2
		{ boolean h3_camera_switch_by_pad(void); if (!h3_camera_switch_by_pad()) switch_camera = FALSE; }
#endif
		if (remapped) switch_camera = controller_remap_camera_cycle((short)player_index, director_camera_switch_fast);
		if (director->camera_proc !=
				(director_camera_update_proc)first_person_camera_update &&
			director->camera_proc !=
				(director_camera_update_proc)following_camera_update)
		{
			/* port: separate camera context, with stock input as the fallback. */
			if (remapped ? (pad_pressed & (1u << PAD_CAMERA_SWITCH)) != 0 :
				gamepad->buttons[_gamepad_binary_button_right_thumb] == 1)
				director->debug_controls = !director->debug_controls;
			/* port: the mouse takes priority; menus and chat retain their input. */
			if (director->debug_controls && !middle &&
				(!remapped || controller_remap_playing((short)player_index)))
			{
				/* port: moved and turned by the player's input (the sticks,
				the keys and the mouse, with their settings), not the raw sticks;
				raised and lowered by R and F too */
				real_vector2d throttle = player_control_port_debug_throttle[local_player_index];
				real_euler_angles2d facing = player_control_port_debug_facing[local_player_index];
				control_flags = 0;
				SET_FLAG(
					control_flags,
					_camera_control_up_bit,
					(remapped ? (pad_held & (1u << PAD_CAMERA_UP)) != 0 :
						gamepad->buttons[_gamepad_analog_button_right_trigger] != 0) || key_up);
				SET_FLAG(
					control_flags,
					_camera_control_down_bit,
					(remapped ? (pad_held & (1u << PAD_CAMERA_DOWN)) != 0 :
						gamepad->buttons[_gamepad_analog_button_left_trigger] != 0) || key_down);
				controls->wheel_delta = remapped ?
					(real)(!!(pad_held & (1u << PAD_CAMERA_FASTER)) - !!(pad_held & (1u << PAD_CAMERA_SLOWER))) * 0.4f :
					(real)((gamepad->buttons[_gamepad_binary_button_dpad_up] > 1) -
						(gamepad->buttons[_gamepad_binary_button_dpad_down] > 1)) * 0.4f;
				director_process_variables(
					local_player_index,
					control_flags,
					controls->wheel_delta);
				controls->facing_delta.yaw = facing.yaw;
				controls->facing_delta.pitch = facing.pitch;
				controls->position_delta.i =
					throttle.i * director->debug_input_scale * director_globals.dtime * 1.638f;
				controls->position_delta.j =
					throttle.j * director->debug_input_scale * director_globals.dtime * 1.638f;
				controls->position_delta.k +=
					director->debug_variables[_variable_height].delta;
				controls->active = TRUE;
				director_inhibit_input(local_player_index);
				director_inhibit_facing(local_player_index);
			}
		}
	}
	else if (input_get_mouse_state())
	{
		unsigned long control_flags = 0;
		struct mouse_state const *mouse = input_get_mouse_state();

		switch_camera = input_key_is_down(_key_backspace) == TRUE;
		/* Local follow views stay aligned with normal aim input. */
		if (!passenger_camera_enabled(local_player_index) && !on_foot_camera_enabled(local_player_index) &&
			((director->camera_proc !=
				(director_camera_update_proc)first_person_camera_update &&
			mouse->buttons[1]) || input_key_is_down(_key_tab)))
		{
			SET_FLAG(control_flags, _camera_control_forward_bit,
				input_key_is_down(_key_w));
			SET_FLAG(control_flags, _camera_control_reverse_bit,
				input_key_is_down(_key_s));
			SET_FLAG(control_flags, _camera_control_left_bit,
				input_key_is_down(_key_a));
			SET_FLAG(control_flags, _camera_control_right_bit,
				input_key_is_down(_key_d));
			SET_FLAG(control_flags, _camera_control_up_bit,
				input_key_is_down(_key_r));
			SET_FLAG(control_flags, _camera_control_down_bit,
				input_key_is_down(_key_f));
			SET_FLAG(control_flags, _camera_control_roll_left_bit,
				input_key_is_down(_key_t));
			SET_FLAG(control_flags, _camera_control_roll_right_bit,
				input_key_is_down(_key_g));
			director_process_variables(
				local_player_index,
				control_flags,
				(real)mouse->wheel_delta);
			controls->facing_delta.yaw =
				(real)mouse->x * -0.0031415927f;
			controls->facing_delta.pitch =
				(real)mouse->y * -0.0031415927f;
			controls->facing_delta.roll +=
				director->debug_variables[_variable_roll].delta;
			controls->wheel_delta = (real)mouse->wheel_delta;
			controls->position_delta.i +=
				director->debug_variables[_variable_forward].delta;
			controls->position_delta.j +=
				director->debug_variables[_variable_right].delta;
			controls->position_delta.k +=
				director->debug_variables[_variable_height].delta;
			controls->active = TRUE;
			director_inhibit_input(local_player_index);
			director_inhibit_facing(local_player_index);
		}
	}
	/* port: the debug camera flies while the middle mouse button is held, as
	Custom Edition's and Sapien's: WASD and the mouse move it, R and F raise
	and lower it, the wheel sets its speed. The controller's debug controls
	(the right stick's click) are left as they are, and give way to it while
	the button is held */
	if (middle && !controls->active &&
		(!remapped || controller_remap_playing((short)player_index)) &&
		director->camera_proc !=
			(director_camera_update_proc)first_person_camera_update &&
		director->camera_proc !=
			(director_camera_update_proc)following_camera_update)
	{
		unsigned long control_flags = 0;
		real_vector2d throttle = player_control_port_debug_throttle[local_player_index];
		real_euler_angles2d facing = player_control_port_debug_facing[local_player_index];

		SET_FLAG(control_flags, _camera_control_up_bit, key_up);
		SET_FLAG(control_flags, _camera_control_down_bit, key_down);
		controls->wheel_delta = -(real)wheel;
		director_process_variables(
			local_player_index,
			control_flags,
			controls->wheel_delta);
		controls->facing_delta.yaw = facing.yaw;
		controls->facing_delta.pitch = facing.pitch;
		controls->position_delta.i =
			throttle.i * director->debug_input_scale * director_globals.dtime * 1.638f;
		controls->position_delta.j =
			throttle.j * director->debug_input_scale * director_globals.dtime * 1.638f;
		controls->position_delta.k +=
			director->debug_variables[_variable_height].delta;
		controls->active = TRUE;
		director_inhibit_input(local_player_index);
		director_inhibit_facing(local_player_index);
	}
	return switch_camera;
}

static void director_choose_camera(
	short local_player_index,
	boolean initialize,
	boolean key)
{
	switch (director_globals.game_mode)
	{
	case _director_mode_game:
	case _director_mode_netgame:
		director_choose_camera_game(local_player_index, initialize, key);
		return;

	case _director_mode_editor:
		director_choose_camera_editor(local_player_index, initialize, key);
		return;

	case _director_mode_script_camera_record:
		director_choose_camera_script_camera_record(local_player_index, initialize, key);
		return;
	}

	return;
}

void director_initialize_for_new_map(
	void)
{
	short local_player_index;

	csmemset(spectator_eyes, NONE, sizeof(spectator_eyes));

#if defined(HALO_GAME_BROWSER) && !defined(HALO_WEB)
	forge_flight_unit = NONE;
	forge_monitor_biped = NONE;
	machinima_active = FALSE;
	machinima_character_input = FALSE;
#ifndef HALO_SERVER
	machinima_reviewing = FALSE;
	machinima_review_requested = FALSE;
	network_recording_review_close();
#endif
#endif
	director_mark_render_camera_cut();
	sound_listener_motion_reset(NONE); /* port: also called when restoring a saved game */
	controller_remap_reset(); /* port: release held actions and camera context between maps */

	director_globals.game_mode = game_in_editor() ? _director_mode_editor : _director_mode_game;
	director_globals.initialize_camera = FALSE;
	for (local_player_index = 0;
		local_player_index < MAXIMUM_NUMBER_OF_LOCAL_PLAYERS;
		local_player_index++)
	{
		struct director *director = director_get(local_player_index);

		director->bored = FALSE;
		director->bored_time = 0;
		director->camera_change_pause = 0.f;
		director_choose_camera(local_player_index, TRUE, FALSE);
		director_initialize_variables(local_player_index);
	}

	return;
}

void director_update(
	real time_delta_sec)
{
	short local_player_index;

	director_globals.dtime = time_delta_sec;
	for (local_player_index = 0;
		local_player_index < MAXIMUM_NUMBER_OF_LOCAL_PLAYERS;
		local_player_index++)
	{
		long previous_eyes = spectator_eyes[local_player_index];
		spectator_eyes[local_player_index] = NONE;
		if (local_player_get_player_index(local_player_index) != NONE)
		{
			boolean switch_camera;
			struct camera_control controls;
			struct observer_command command;
			struct director *director = director_get(local_player_index);

			director->inhibited_facing = FALSE;
			director->inhibited_input = FALSE;
			switch_camera =
				director_update_controls(local_player_index, &controls);
			director_choose_camera(
				local_player_index,
				director_globals.initialize_camera,
				switch_camera);
			director_globals.initialize_camera = FALSE;
			csmemset(&command, 0, sizeof(command));

			if (director->camera_proc &&
				(director->camera_proc !=
					(director_camera_update_proc)scripted_camera_update ||
				local_player_index == local_player_get_next(NONE)))
			{
				long target = director->camera_proc == (director_camera_update_proc)dead_camera_update ?
					director_get_followed_unit(local_player_index) : NONE;
				if (coop_spectate_eyes(local_player_index, target))
				{
					first_person_camera_fake(target, (struct camera_command *)&command);
					spectator_ease_aim(local_player_index, previous_eyes, target, time_delta_sec, &command);
					command.field_of_view = spectator_eye_fov(target);
					spectator_eyes[local_player_index] = target;
					director->camera_change_pause = 0.f;
				}
				else
					director->camera_proc(director->camera_data, &controls, &command);
			}

			if (TEST_FLAG(command.flags, _observer_command_valid_bit))
			{
				/* Only the displayed FOV changes. Bookmarks and manual FOV keep the lens setting. */
				if (controls.hold_zoom)
					command.field_of_view = MAX(command.field_of_view * 0.65f, 0.001f);
				if (director->camera_change_pause != 0.f)
				{
					if (director->camera_change_pause < 0.2f &&
						director->camera_proc ==
							(director_camera_update_proc)first_person_camera_update)
					{
						director->camera_change_pause = 0.f;
						command.parameter_timers[0] = 0.f;
						command.parameter_flags[0] =
							FLAG(_observer_time_valid_bit) |
							FLAG(_observer_time_force_bit);
						command.parameter_timers[2] = 0.f;
						command.parameter_flags[2] =
							FLAG(_observer_time_valid_bit) |
							FLAG(_observer_time_force_bit);
					}
					else
					{
						command.timer = MAX(
							command.timer,
							director->camera_change_pause);
					}

					director->camera_change_pause = MAX(
						0.f,
						director->camera_change_pause - time_delta_sec);
				}

				director->command = command;
			}
			else
			{
				SET_FLAG(
					director->command.flags,
					_observer_command_valid_bit,
					FALSE);
			}

#ifdef HALO_HALO2
			HALO2(if (__extension__ ({ boolean halo3_mode_active(void); boolean halo3odst_mode_active(void); halo3_mode_active() || halo3odst_mode_active(); }) && __extension__ ({ boolean h3_theater_camera(short, struct observer_command const *); h3_theater_camera(local_player_index, &director->command); })) continue; /* port: a Halo 3 film's Theater camera; the director as recorded (port/linux/game/halo3/h3_theater.c) */)
#endif
			observer_set_camera(local_player_index, &director->command);
		}
		/* port: a host with no player of its own runs the scripts' camera all
		the same, without a player's controls or choice of camera
		(director_unattended_scripted_camera) */
		else if (director_unattended_scripted_camera(local_player_index))
		{
			struct camera_control controls;
			struct observer_command command;
			struct director *director = director_get(local_player_index);

			csmemset(&controls, 0, sizeof(controls));
			controls.local_player_index = local_player_index;
			controls.seconds_elapsed = time_delta_sec;
			csmemset(&command, 0, sizeof(command));
			if (director->camera_proc == (director_camera_update_proc)scripted_camera_update)
			{
				director->camera_proc(
					director->camera_data,
					&controls,
					&command);
			}
			if (TEST_FLAG(command.flags, _observer_command_valid_bit))
				director->command = command;
			else
				SET_FLAG(director->command.flags, _observer_command_valid_bit, FALSE);
			observer_set_camera(local_player_index, &director->command);
		}
	}

	return;
}

/* port: a dedicated server has no local player, so no director or observer
ran for it, and a cutscene's camera never left the world's origin: its co-op
clients, shown the host's camera (network_coop.c), watched that. The first
observer films the scripts' camera for it, as a host's first local player's
does, while they have the camera (camera_control) */
boolean director_unattended_scripted_camera(
	short local_player_index)
{
	return local_player_index == 0 && *director_camera_scripted &&
		local_player_get_next(NONE) == NONE &&
		game_connection() == _game_connection_network_server;
}

/* port: (director.h) */
boolean director_port_first_person(
	short local_player_index)
{
	if (local_player_index < 0 || local_player_index >= MAXIMUM_NUMBER_OF_LOCAL_PLAYERS)
		return FALSE;
	return director_globals.local_players[local_player_index].camera_proc == first_person_camera_update;
}

#ifndef HALO_CONSOLE_NO_FORGE
/* port: Forge's monitor (port/common/modes/forge/game/forge.c): the flying camera at
position looking along forward, as debug_camera_load puts it (fly), or the
player's own camera again */
void director_forge_camera(
	short local_player_index,
	boolean fly,
	real_point3d const *position,
	real_vector3d const *forward)
{
	struct director *director = director_get(local_player_index);

	if (fly)
	{
		flying_camera_new_from_point_and_vector(
			(struct flying_camera *)director->camera_data,
			position,
			forward);
		director_set_camera(
			local_player_index,
			(director_camera_update_proc)flying_camera_update,
			FALSE);
		director->camera_mode_index = _camera_flying;
	}
	else
	{
		director_choose_game_perspective(local_player_index, TRUE);
	}

	return;
}

#endif
void director_initialize_for_saved_game(
	void)
{
	director_initialize_for_new_map();
	director_script_camera(*director_camera_scripted);

	return;
}

short director_camera_deterministic(
	long unit_index,
	real_point3d *position,
	real_vector3d *forward)
{
	director_perspective perspective;
	short following;

	following = director_desired_perspective(unit_index, &perspective);
	if (!following)
		first_person_camera_deterministic(unit_index, position, forward);
	else
		following_camera_deterministic(unit_index, position, forward);

	return following;
}

/* ---------- private code */
