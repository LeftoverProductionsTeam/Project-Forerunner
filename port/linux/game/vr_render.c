/*
 * OpenXR stereo camera adapter, using Halo's existing render_frame/window
 * traversal and bgfx Vulkan eye targets. Headset gameplay UNVERIFIED.
 * Quaternion rotation, OpenXR -> Halo axes, metre scale and asymmetric
 * frustum normalization adapted from OpenH1/goath1 port/linux/src/vr.c and
 * port/linux/game/vr_render.c, baed77571d53abe32b27434b4ba869f11db00fe9,
 * AGPL-3.0-or-later. The OpenH1 renderer/host is not duplicated here.
 * Controller weapon-camera placement and vr.weapon_offset defaults also
 * adapt that pin's vr_render_weapon_camera and port_config.c. UNVERIFIED.
 * Per-eye world-hit reticle projection adapts vr_render_crosshairs, using
 * this runtime's native firing preview and HUD instead of a second HUD layer.
 * Audio head clearance adapts that pin's game_sound.c::sound_vr_ears_get.
 * Optional snap turning adapts vr.c's snap latch and threshold policy.
 * Offered-weapon grip pickup adapts vr_grab.c's native swap input and vr.c's
 * grip thresholds/reach. Native ownership/range and multiplayer stay authoritative.
 * Two-handed bracing adapts vr.c::two_handed_update/weapon_pointing and
 * vr_render.c::vr_render_long_gun at the same pin, through native input/posing.
 */
#include "cseries.h"
#ifdef HALO_OPENXR
#include "cseries/cseries_windows.h"
#include "../../include/halo_math.h"
#include "vr_render.h"
#include "network_coop.h"
#include "infection.h"
#include "host_rules.h"
#include "camera/observer.h"
#include "camera/director.h"
#include "cutscene/cinematics.h"
#include "game/players.h"
#include "game/game_allegiance.h"
#include "game/game.h"
#include "items/weapons.h"
#include "items/items.h"
#include "objects/object_definitions.h"
#include "items/weapon_definitions.h"
#include "models/models.h"
#include "models/model_definitions.h"
#include "objects/objects.h"
#include "physics/collisions.h"
#include "physics/collision_usage.h"
#include "render/render_cameras.h"
#include "render/render_cameras_internal.h"
#include "scenario/scenario.h"
#include "tag_files/tag_files.h"
#include "units/units.h"
#include "units/vehicles.h"
#include "units/unit_definitions.h"
#include "units/bipeds.h"
#include "units/biped_definitions.h"
#include "../src/vr_openxr.h"
#include "../src/port_config.h"
#include <string.h>
#include <stdio.h>
#include <math.h>

#define METRES_PER_WORLD_UNIT 3.048f

static struct
{
	struct render_window windows[4], scope;
	boolean inset, readouts;
	float scope_rect[2][4];
	real_rectangle2d bounds[2];
	float hud_transform[2][4], waypoint_transform[4];
	float readout_size, waypoint_pixels[2][2];
	boolean hud_fit_valid, hud_curved, hud_drawing;
	float hud_centre[2], hud_inverse_width, hud_bend, hud_disparity;
	boolean active, origin_valid, floor_space;
	boolean listener_valid;
	unsigned long listener_time;
	boolean listener_path_valid, listener_path_clear;
	long listener_path_tick;
	short listener_path_bsp;
	real_point3d listener_path_eye, listener_path_head;
	short eye;
	unsigned int reference_serial;
	real origin[3], yaw_cos, yaw_sin, origin_yaw;
	int64_t zoom_time;
	long zoom_weapon;
	unsigned int zoom_reference;
	real_vector3d zoom_direction;
	boolean zoom_braced;
	short filter_zoom_level;
	real filter_ms;
	boolean aim_synced;
	boolean snap_armed, height_armed;
	real jump_height;
	int64_t jump_time;
	int jump_armed, height_locked;
	real height_candidate, height_blend;
	int64_t height_since, height_time;
	long aim_unit;
	int aim_hand, turn_hand;
	real body_yaw;
	boolean weapon_camera_valid, weapon_mirrored, weapon_tracking_required, cinematic;
	struct render_camera weapon_camera;
	real_point3d scope_hand;
	boolean support_pose_valid, free_pose_valid;
	real_matrix4x3 support_pose, reload_free_pose;
	real_point3d hand_view_origin;
	real_vector3d hand_body_forward, hand_body_left;
	real support_curl[5], free_curl[5];
	boolean reticle_checked, reticle_valid, reticle_scoped, reticle_visible;
	long reticle_unit, reticle_weapon;
	real_point3d reticle_target;
	unsigned long reticle_tint;
	real_point2d reticle_offset;
	real reticle_range, reticle_scale;
	boolean grip_active, grip_down, grip_held, grip_switch, grip_toggle, grip_neutral;
	long grip_unit;
	int grip_hand;
	unsigned int grip_reference;
	boolean grab_armed;
	long grab_unit, grab_object, grab_until, grab_target;
	unsigned int grab_reference;
	int grab_hand;
	boolean holster_armed, holster_sample;
	long holster_unit;
	unsigned int holster_reference;
	unsigned long holster_time;
	int holster_hand;
	real_vector3d holster_position;
	boolean support_armed, support_held;
	long support_unit, support_weapon, support_tick;
	unsigned int support_reference;
	int support_hand;
	boolean muzzle_valid;
	long muzzle_unit, muzzle_weapon, muzzle_tick;
	unsigned int muzzle_reference;
	int muzzle_hand;
	real_vector3d muzzle_offset, muzzle_aim, muzzle_up;
	boolean support_sidearm;
	real support_weight;
	real_vector3d support_line;
	boolean support_grip_valid;
	long support_grip_weapon, support_grip_unit, support_grip_tick;
	unsigned int support_grip_reference;
	int support_grip_hand;
	real_point3d support_grip;
	boolean crouch_armed, crouch_held, crouch_from_head;
	long crouch_unit;
	unsigned int crouch_reference;
	boolean reload_armed, reload_held, reload_pending, reload_well_valid;
	boolean rack_wait, rack_gripped, rack_complete;
	real_vector3d rack_start;
	real rack_travel;
	short reload_eject_hand;
	boolean reload_button_armed, reload_button_wait;
	long reload_button_tick;
	unsigned int reload_hands_armed;
	boolean reload_ejected, reload_spent_held, reload_spent_removed, reload_release_armed, reload_grip_lost;
	boolean discard_magazine;
	int64_t render_time;
	long reload_magazine_weapon, reload_magazine_model;
	short reload_magazine_node, rack_node;
	boolean rack_anchor_valid;
	real_vector3d rack_anchor, magazine_offset;
	long reload_unit, reload_weapon, reload_tick, reload_press_tick;
	long reload_well_weapon, reload_well_tick;
	int reload_hand, reload_well_hand;
	unsigned int reload_reference;
	real_vector3d reload_well;
	int64_t melee_sample_time;
	long melee_unit, melee_weapon, melee_press_tick;
	unsigned int melee_reference;
	int melee_hand, melee_fast_samples;
	boolean paired, pair_armed, pair_release, pair_reload, pair_grip_neutral;
	long pair_unit, pair_weapon, pair_tick;
	short pair_slot, pair_hand;
	real pair_pressure;
	real_vector3d pair_aim, pair_up, pair_grip_offset;
	boolean melee_latched;
	float melee_world[3], melee_relative[3];
} stereo;

/* Spent magazines are cosmetic copies of the held model's own subtree.
 * At most one loose magazine. No inventory, damage or network entity. */
static struct
{
	long weapon, model;
	int64_t time, born;
	boolean sampled, held, loose, asleep;
	real_matrix4x3 pose;
	real_vector3d velocity;
} spent_mag;

static real wrapped_yaw(real yaw)
{
	while (yaw < 0.0f) yaw += 2.0f * _pi;
	while (yaw >= 2.0f * _pi) yaw -= 2.0f * _pi;
	return yaw;
}

static void controller_support_reset(void)
{
	stereo.support_armed = stereo.support_held = stereo.support_sidearm = FALSE;
	stereo.support_weight = 0.f;
	stereo.support_unit = stereo.support_weapon = NONE;
}

static void physical_crouch_reset(void)
{
	stereo.crouch_armed = stereo.crouch_held = stereo.crouch_from_head = FALSE;
	stereo.crouch_unit = NONE;
	stereo.jump_time = 0;
	stereo.jump_armed = FALSE;
}

static void controller_reload_reset(void)
{
	stereo.reload_grip_lost = stereo.reload_release_armed = FALSE;
	stereo.reload_armed = stereo.reload_held = stereo.reload_pending = FALSE;
	stereo.reload_button_wait = FALSE;
	stereo.reload_eject_hand = NONE;
	stereo.discard_magazine = FALSE;
	stereo.rack_wait = stereo.rack_gripped = stereo.rack_complete = FALSE;
	stereo.reload_ejected = FALSE;
	stereo.reload_spent_held = stereo.reload_spent_removed = FALSE;
	stereo.reload_unit = stereo.reload_weapon = NONE;
}

static void controller_melee_reset(void)
{
	stereo.melee_sample_time = 0;
	stereo.melee_press_tick = NONE;
	stereo.melee_fast_samples = 0;
	stereo.melee_latched = FALSE;
}

/* Adapted from OpenH1/goath1 6a9a51f56e vr_feel.c. Use native fire
 * and damage events so dry triggers and remote players stay silent. */
void vr_render_shot(long player, long weapon)
{
	int hand;
	if (player == NONE || !vr_openxr_running() || player != local_player_get_player_index(0))
		return;
	hand = vr_openxr_weapon_hand();
	if (stereo.paired && stereo.pair_weapon == weapon)
		hand = 1 - hand;
	vr_openxr_haptic(hand, .65f, .05f);
	if (stereo.support_held && stereo.support_weapon == weapon)
		vr_openxr_haptic(1 - hand, .32f, .04f);
}

void vr_render_hit(short local, real amount)
{
	if (local == 0 && amount > 0.f && vr_openxr_running())
	{
		real strength = PIN(amount / 40.f, .2f, 1.f);
		vr_openxr_haptic(0, strength, .105f);
		vr_openxr_haptic(1, strength, .105f);
	}
}

void vr_render_reset_aim(void)
{
	vr_openxr_reserve_sidearm_grip(FALSE);
	stereo.paired = stereo.pair_armed = stereo.pair_release = stereo.pair_reload = FALSE;
	controller_melee_reset();
	stereo.aim_synced = FALSE;
	stereo.snap_armed = FALSE;
	stereo.aim_unit = NONE;
	stereo.weapon_camera_valid = FALSE;
	stereo.muzzle_valid = FALSE;
	stereo.weapon_mirrored = FALSE;
	stereo.reticle_checked = stereo.reticle_scoped = FALSE;
	stereo.listener_valid = stereo.listener_path_valid = FALSE;
	physical_crouch_reset();
	stereo.grip_active = stereo.grip_down = stereo.grip_held = FALSE;
	stereo.grab_armed = FALSE;
	stereo.grab_unit = stereo.grab_object = NONE;
	stereo.holster_armed = stereo.holster_sample = FALSE;
	controller_support_reset();
	stereo.support_grip_valid = FALSE;
	controller_reload_reset();
	stereo.reload_well_valid = FALSE;
	stereo.reload_magazine_weapon = stereo.reload_magazine_model = NONE;
	stereo.reload_magazine_node = NONE;
	spent_mag.sampled = spent_mag.loose = FALSE;
}

static void quaternion_rotate(float const q[4], float const v[3], float out[3])
{
	float tx = 2.0f * (q[1] * v[2] - q[2] * v[1]);
	float ty = 2.0f * (q[2] * v[0] - q[0] * v[2]);
	float tz = 2.0f * (q[0] * v[1] - q[1] * v[0]);

	out[0] = v[0] + q[3] * tx + q[1] * tz - q[2] * ty;
	out[1] = v[1] + q[3] * ty + q[2] * tx - q[0] * tz;
	out[2] = v[2] + q[3] * tz + q[0] * ty - q[1] * tx;
}

/* OpenH1's game_axes, using the game's maths and a cached recenter yaw. */
static void world_axes(float const v[3], real_vector3d const *forward,
	real_vector3d const *left, real_vector3d const *up, real_vector3d *out)
{
	real x = v[0] * stereo.yaw_cos + v[2] * stereo.yaw_sin;
	real z = -v[0] * stereo.yaw_sin + v[2] * stereo.yaw_cos;

	out->i = -z * forward->i - x * left->i + v[1] * up->i;
	out->j = -z * forward->j - x * left->j + v[1] * up->j;
	out->k = -z * forward->k - x * left->k + v[1] * up->k;
}

/* Looking straight down at a hand erases horizontal forward, but the
 * headset's lateral axis still carries yaw. Recenter and walk in the same
 * basis, averaging both views to cancel symmetric eye cant. */
static void headset_horizontal(struct vr_openxr_frame const *frame, float out[3])
{
	static float const forward[3] = { 0.f, 0.f, -1.f };
	static float const right[3] = { 1.f, 0.f, 0.f };
	float a[3], b[3], horizontal, vertical;

	quaternion_rotate(frame->eye[0].orientation, forward, a);
	quaternion_rotate(frame->eye[1].orientation, forward, b);
	out[0] = a[0] + b[0];
	out[1] = 0.f;
	out[2] = a[2] + b[2];
	horizontal = out[0] * out[0] + out[2] * out[2];
	vertical = a[1] + b[1];
	if (vertical * vertical > horizontal)
	{
		quaternion_rotate(frame->eye[0].orientation, right, a);
		quaternion_rotate(frame->eye[1].orientation, right, b);
		/* Past vertical, projected forward grows again pointing backwards.
		 * Keep the lateral heading until forward agrees with it again. */
		if (horizontal <= 0.04f || out[0] * (a[2] + b[2]) - out[2] * (a[0] + b[0]) < 0.f)
		{
			out[0] = a[2] + b[2];
			out[2] = -(a[0] + b[0]);
		}
	}
}

static void recenter(struct vr_openxr_frame const *frame)
{
	float forward[3];
	real yaw;
	short axis;

	stereo.snap_armed = FALSE;
	stereo.height_since = stereo.height_time = 0;
	stereo.height_locked = FALSE;
	stereo.height_blend = 0.f;
	controller_support_reset();
	physical_crouch_reset();
	controller_reload_reset();
	stereo.reload_well_valid = FALSE;
	headset_horizontal(frame, forward);
	yaw = ABS(forward[0]) + ABS(forward[2]) > _real_epsilon ?
		arctangent(-forward[0], -forward[2]) : 0.0f;
	/* OpenH1 keeps world heading stable when the XR reference is recentered. */
	if (stereo.origin_valid && stereo.aim_synced)
		stereo.body_yaw = wrapped_yaw(stereo.body_yaw + yaw - stereo.origin_yaw);
	stereo.origin_yaw = yaw;
	stereo.yaw_cos = cosine(-yaw);
	stereo.yaw_sin = sine(-yaw);
	for (axis = 0; axis < 3; axis++)
		stereo.origin[axis] = (frame->eye[0].position[axis] + frame->eye[1].position[axis]) * 0.5f;
	stereo.floor_space = frame->floor_space;
	stereo.reference_serial = frame->reference_serial;
	stereo.origin_valid = TRUE;
}

/* GoatH1 6a9a51f56e vr_vehicle.c inspired the wheel/bar split.
 * Use the player's grip baseline in tracking space. Native yaw remains
 * the sole steering input, including the normal seat and network limits. */
void vr_render_vehicle_steer(long rider, real seconds, real_euler_angles2d *delta, real_vector2d *throttle)
{
	static long last_rider = NONE, last_parent;
	static unsigned int reference;
	static unsigned long previous;
	static boolean armed, held;
	static real neutral, center_x, center_z, forward_x, forward_z;
	static boolean driving;
	struct vr_openxr_frame frame;
	struct unit_datum const *unit;
	unsigned long now;
	short type;
	real x, y, z, width, angle, turn, mid_x, mid_z;
	boolean drive;
	if (rider == NONE || !config_boolean("vr.grip_steering") ||
		!(seconds > 0.f && seconds <= .1f) || !vr_openxr_tracking_read(&frame) ||
		!frame.focused || !frame.should_render || !frame.hand[0].grip.valid || !frame.hand[1].grip.valid ||
		(!strcmp(config_string("audio.voice_chat"), "push_to_talk") &&
		 (!strcmp(config_string("vr.push_to_talk"), "left_grip") ||
		  !strcmp(config_string("vr.push_to_talk"), "right_grip"))))
		goto reset;
	unit = object_try_and_get_and_verify_type(rider, _object_mask_biped);
	if (!unit || unit->object.parent_object_index == NONE || TEST_FLAG(unit->object.damage_flags, _object_dead_bit) ||
		unit->unit.animation.state == _unit_state_entering_seat || unit->unit.animation.state == _unit_state_exiting_seat)
		goto reset;
	type = vehicle_grip_steering_type(unit->object.parent_object_index, unit->unit.parent_seat_index);
	if (type == _grip_steering_none)
		goto reset;
	if (!(frame.hand[0].squeeze >= 0.f && frame.hand[0].squeeze <= 1.f &&
		frame.hand[1].squeeze >= 0.f && frame.hand[1].squeeze <= 1.f))
		goto reset;
	drive = config_boolean("vr.grip_throttle");
	vr_openxr_reserve_driver_grips(TRUE);
	now = system_milliseconds();
	if (driving != drive || last_rider != rider || last_parent != unit->object.parent_object_index ||
		reference != frame.reference_serial || now - previous > 100)
		armed = held = FALSE;
	driving = drive;
	last_rider = rider;
	last_parent = unit->object.parent_object_index;
	reference = frame.reference_serial;
	previous = now;
	if (frame.hand[0].squeeze < .35f || frame.hand[1].squeeze < .35f)
	{
		held = FALSE;
		armed = TRUE;
		return;
	}
	if (!armed || !(frame.hand[0].squeeze >= (held ? .35f : .65f) &&
		frame.hand[1].squeeze >= (held ? .35f : .65f)))
		return;
	x = frame.hand[1].grip.position[0] - frame.hand[0].grip.position[0];
	y = frame.hand[1].grip.position[1] - frame.hand[0].grip.position[1];
	z = frame.hand[1].grip.position[2] - frame.hand[0].grip.position[2];
	width = sqrtf(x*x + z*z);
	if (!(width >= .10f && width*width + y*y <= 1.44f))
		goto reset;
	mid_x = frame.hand[0].grip.position[0] + x * .5f;
	mid_z = frame.hand[0].grip.position[2] + z * .5f;
	angle = type == _grip_steering_wheel ? atan2f(y, width) : atan2f(-z, x);
	if (!held)
	{
		held = TRUE;
		neutral = angle;
		/* Capture forward perpendicular to the initial grip line in tracking space. */
		center_x = mid_x;
		center_z = mid_z;
		forward_x = z / width;
		forward_z = -x / width;
		return;
	}
	turn = angle - neutral;
	if (turn > 3.14159265f) turn -= 6.28318531f;
	if (turn < -3.14159265f) turn += 6.28318531f;
	if (fabsf(turn) > 1.57f) goto reset;
	if (drive)
	{
		real travel = (mid_x - center_x) * forward_x + (mid_z - center_z) * forward_z;
		if (!(fabsf(travel) <= .45f)) goto reset;
		/* Leave active native movement alone. Neutral through 3 cm, full at 15 cm. */
		if (throttle->i == 0.f && throttle->j == 0.f && fabsf(travel) > .03f)
			throttle->i = (travel > 0.f ? 1.f : -1.f) * MIN(1.f, (fabsf(travel) - .03f) / .12f);
	}
	/* Four-degree dead zone. Stick turning always takes priority. */
	if (fabsf(turn) > .07f && delta->yaw == 0.f)
		delta->yaw = (turn > 0.f ? 1.f : -1.f) * MIN(1.f, (fabsf(turn) - .07f) / .54f) * 1.57f * seconds;
	return;
reset:
	if (last_rider != NONE) vr_openxr_reserve_driver_grips(FALSE);
	last_rider = NONE;
	armed = held = FALSE;
}

void vr_render_vehicle_look(real_euler_angles2d *delta)
{
	real yaw = (real)config_real("vr.vehicle_yaw"), pitch = (real)config_real("vr.vehicle_pitch");
	if (yaw >= .5f && yaw <= 2.f) delta->yaw *= yaw;
	if (pitch >= .5f && pitch <= 2.f) delta->pitch *= pitch;
}

/* A proximity edge beside the visor, with a wider release radius.
 * Submit the same action as the flashlight button once per approach. */
void vr_render_light(short local, boolean tracked, unsigned long *flags)
{
	static boolean armed[2];
	static unsigned int reference;
	static int last_weapon;
	struct vr_openxr_frame frame;
	int weapon, pulse = NONE;
	if (local != 0) return;
	if (!tracked || !config_boolean("vr.head_light") || stereo.support_held || stereo.paired ||
		stereo.reload_held || stereo.reload_ejected || !vr_openxr_tracking_read(&frame) ||
		!frame.focused || !frame.should_render || frame.reference_serial != stereo.reference_serial ||
		!frame.eye[0].valid || !frame.eye[1].valid)
	{
		armed[0] = armed[1] = FALSE;
		return;
	}
	weapon = vr_openxr_weapon_hand();
	if (reference != frame.reference_serial || last_weapon != weapon)
		armed[0] = armed[1] = FALSE;
	reference = frame.reference_serial;
	last_weapon = weapon;
	for (int hand = 0; hand < 2; ++hand)
	{
		float radius = (float)config_real(hand ? "vr.right_light_radius" : "vr.left_light_radius");
		float squared = 0.f;
		if (radius == -1.f && hand != weapon) radius = .22f;
		if (!(radius >= .1f && radius <= .35f) || !frame.hand[hand].grip.valid)
		{
			armed[hand] = FALSE;
			continue;
		}
		for (int axis = 0; axis < 3; ++axis)
		{
			float d = frame.hand[hand].grip.position[axis] -
				.5f * (frame.eye[0].position[axis] + frame.eye[1].position[axis]);
			squared += d*d;
		}
		if (!isfinite(squared)) armed[hand] = FALSE;
		else if (squared > (radius+.14f)*(radius+.14f)) armed[hand] = TRUE;
		else if (armed[hand] && squared < radius*radius)
		{
			armed[hand] = FALSE;
			if (pulse == NONE) pulse = hand;
		}
	}
	if (pulse != NONE)
	{
		*flags |= FLAG(_unit_control_integrated_light_bit);
		vr_openxr_haptic(pulse, .2f, .03f);
	}
}

static boolean room_avatar_enabled(void)
{
	return stereo.floor_space && !strcmp(config_string("vr.height"), "real_size") &&
		(game_connection() == _game_connection_local || network_coop_active());
}

/* GoatH1 vr.c::crouch_update and vr_render.c::crouch_lift at 28f7932d
 * (AGPL-3.0-or-later). Reuse the standing threshold and hysteresis around
 * the existing OpenXR recenter pose. Halo still owns the collision capsule,
 * biped animation and the crouch input sent to the host. */
void vr_render_player_crouch(short local, long unit_index, boolean tracked, unsigned long *flags)
{
	struct vr_openxr_frame frame;
	struct biped_datum const *biped;
	real drop;

	if (local != 0)
		return;
	boolean crouch = config_boolean("vr.physical_crouch");
	boolean jump = config_boolean("vr.physical_jump");
	if (!tracked || (!crouch && !jump) ||
		(!stereo.height_locked && room_avatar_enabled()) ||
		!vr_openxr_tracking_read(&frame) || !frame.focused || !frame.should_render ||
		!frame.eye[0].valid || !frame.eye[1].valid || frame.reference_serial != stereo.reference_serial)
		goto unavailable;
	biped = biped_try_and_get(unit_index);
	if (!biped || biped->object.parent_object_index != NONE)
		goto unavailable;
	drop = stereo.origin[1] - (frame.eye[0].position[1] + frame.eye[1].position[1]) * 0.5f;
	if (!isfinite(drop))
		goto unavailable;
	if (unit_index != stereo.crouch_unit || frame.reference_serial != stereo.crouch_reference)
	{
		physical_crouch_reset();
		stereo.crouch_unit = unit_index;
		stereo.crouch_reference = frame.reference_serial;
	}

	/* Estimate the neck pivot instead of interpreting a nod as a squat.
	 * Only gesture recognition uses this estimate. Never alter eye poses. */
	float const neck_to_eye[3] = { 0.f, .10f, -.10f };
	float a[3], b[3];
	quaternion_rotate(frame.eye[0].orientation, neck_to_eye, a);
	quaternion_rotate(frame.eye[1].orientation, neck_to_eye, b);
	real nod = PIN(.10f - .5f * (a[1] + b[1]), 0.f, .20f);
	drop -= nod;
	/* A brisk rise through standing height is one native jump edge.
	 * Require a return to standing before another. Reject pose gaps. */
	if (jump && stereo.floor_space && frame.floor_space && frame.sample_time > 0 &&
		strcmp(config_string("vr.height"), "seated"))
	{
		real rise = -drop;
		if (frame.sample_time != stereo.jump_time)
		{
			real dt = (real)((frame.sample_time - stereo.jump_time) / 1.e9);
			if (!stereo.jump_time || dt <= 0.f || dt > .12f)
				stereo.jump_armed = FALSE;
			else if (stereo.jump_armed && rise >= .085f)
			{
				real speed = (rise - stereo.jump_height) / dt;
				if (nod < .045f && speed > .65f && speed < 5.f)
					*flags |= FLAG(_unit_control_jump_bit);
				stereo.jump_armed = FALSE;
			}
			if (ABS(rise) < .04f && nod < .045f) stereo.jump_armed = TRUE;
			stereo.jump_time = frame.sample_time;
			stereo.jump_height = rise;
		}
	}
	else stereo.jump_time = 0;
	if (!crouch)
	{
		stereo.crouch_from_head = stereo.crouch_held = stereo.crouch_armed = FALSE;
		return;
	}
	real threshold = (real)config_real("vr.crouch_drop");
	if (!(threshold >= .15f && threshold <= .50f)) threshold = .35f;
	if (drop < .8f * threshold)
	{
		stereo.crouch_armed = TRUE;
		stereo.crouch_held = FALSE;
	}
	else if (stereo.crouch_armed && drop > threshold)
		stereo.crouch_held = TRUE;

	if (stereo.crouch_held)
	{
		stereo.crouch_from_head = TRUE;
		*flags |= FLAG(_unit_control_crouch_modifier_bit);
	}
	else if (TEST_FLAG(*flags, _unit_control_crouch_modifier_bit) || biped->biped.crouch <= 0.f)
		stereo.crouch_from_head = FALSE;
	return;

unavailable:
	physical_crouch_reset();
}

/* The native camera has already lowered with the biped. The tracked view
 * and hands apply the physical displacement, so add back the native drop. */
static real physical_crouch_lift(long unit_index)
{
	struct biped_datum const *biped;
	struct biped_definition const *definition;

	if (!stereo.crouch_from_head || stereo.crouch_unit != unit_index ||
		!config_boolean("vr.physical_crouch"))
		return 0.f;
	biped = biped_try_and_get(unit_index);
	if (!biped || biped->object.parent_object_index != NONE ||
		TEST_FLAG(biped->object.damage_flags, _object_dead_bit))
		return 0.f;
	definition = biped_definition_get(biped->definition_index);
	return biped->biped.crouch *
		(definition->biped.standing_camera_height - definition->biped.crouching_camera_height);
}

/* Real Size is opt-in. Only a settled, upright STAGE reference defines
 * stature. Never derive it from the instantaneous eye or hand positions.
 * A competitive match always presents the native player silhouette. */
real vr_render_avatar_scale(long unit_index)
{
	if (!stereo.height_locked || !vr_openxr_running() || !room_avatar_enabled()) return 1.f;
	struct biped_datum const *biped = biped_try_and_get(unit_index);
	if (!biped || biped->object.parent_object_index != NONE ||
		TEST_FLAG(biped->object.damage_flags, _object_dead_bit)) return 1.f;
	real native = METRES_PER_WORLD_UNIT *
		biped_definition_get(biped->definition_index)->biped.standing_camera_height;
	if (!(native > _real_epsilon) || !isfinite(stereo.origin[1])) return 1.f;
	return PIN(stereo.origin[1] / native, .50f, 1.25f);
}

/* Correct a headset-on-desk reference without rotating the world, resetting
 * a held weapon or moving the calibrated STAGE floor. */
static void sample_standing_height(long unit_index, struct vr_openxr_frame const *frame)
{
	boolean armed = stereo.height_armed;
	stereo.height_armed = FALSE;
	if (!frame->focused || !frame->should_render || !stereo.floor_space ||
		!frame->floor_space || frame->reference_serial != stereo.reference_serial ||
		!frame->eye[0].valid || !frame->eye[1].valid ||
		!strcmp(config_string("vr.height"), "seated"))
	{
		stereo.height_since = 0;
		return;
	}
	boolean pressed = (vr_openxr_face_actions(frame) & _vr_face_set_height) != 0;
	stereo.height_armed = !pressed;
	if (stereo.height_blend > 0.f && frame->sample_time > stereo.height_time)
	{
		real seconds = (real)((frame->sample_time - stereo.height_time) / 1.e9);
		stereo.height_blend = MAX(0.f, stereo.height_blend - MIN(.05f, seconds) * 2.f);
		stereo.height_time = frame->sample_time;
	}
	struct biped_datum const *biped = biped_try_and_get(unit_index);
	if (!biped || biped->object.parent_object_index != NONE ||
		TEST_FLAG(biped->object.damage_flags, _object_dead_bit))
	{
		stereo.height_since = 0;
		return;
	}
	real height = .5f * (frame->eye[0].position[1] + frame->eye[1].position[1]);
	real crouched = METRES_PER_WORLD_UNIT *
		biped_definition_get(biped->definition_index)->biped.crouching_camera_height;
	/* A shorter player's upright eyes can be below a native crouched visor. */
	if (room_avatar_enabled()) crouched = MIN(crouched, .85f);
	if (!isfinite(height) || height <= crouched)
	{
		stereo.height_since = 0;
		return;
	}
	/* Menus can acquire STAGE at a different height than play, including
	 * a headset propped above the crouch threshold. Lock one steady,
	 * forward-looking sample on foot instead of trusting the menu pose.
	 * Keep the old calibration through normal play until a recenter. */
	if (!(pressed && armed))
	{
		if (stereo.height_locked || frame->sample_time <= 0) return;
		float horizontal[3], direction[3] = { 0.f, 0.f, -1.f };
		quaternion_rotate(frame->eye[0].orientation, direction, horizontal);
		if (ABS(horizontal[1]) > .35f)
		{
			stereo.height_since = 0;
			return;
		}
		if (!stereo.height_since || frame->sample_time < stereo.height_time ||
			frame->sample_time - stereo.height_time > 100000000 ||
			ABS(height - stereo.height_candidate) > .025f)
		{
			stereo.height_since = frame->sample_time;
			stereo.height_candidate = height;
		}
		stereo.height_time = frame->sample_time;
		if (frame->sample_time - stereo.height_since < 500000000) return;
		/* A valid menu pose already included visor mapping. Do not
		 * remove it for a frame when confirming the same height. */
		stereo.height_blend = stereo.origin[1] > crouched ? 0.f : 1.f;
	}
	else stereo.height_blend = 0.f;
	stereo.height_since = 0;
	stereo.origin[1] = height;
	stereo.height_locked = TRUE;
	physical_crouch_reset();
}

/* Map the two STAGE landmarks together. At zero the view is on the
 * biped floor. At the standing reference it is at the native visor.
 * Use one shared adjustment for both eyes and the tracked weapon so
 * IPD, hand reach and the full-size biped are unchanged. */
static real tracked_frame_lift(long unit_index, struct vr_openxr_frame const *frame)
{
	real lift = physical_crouch_lift(unit_index);
	struct biped_datum const *biped = biped_try_and_get(unit_index);
	if (!biped || biped->object.parent_object_index != NONE ||
		TEST_FLAG(biped->object.damage_flags, _object_dead_bit))
		return 0.f;
	/* Retain the original profile key. The offset belongs to the player
	 * rig, never to the physical jump/crouch thresholds or vehicle camera. */
	real trim = (real)config_real("vr.standing_trim");
	if (!isfinite(trim)) trim = 0.f;
	trim = PIN(trim, -.20f, .60f) / METRES_PER_WORLD_UNIT;
	if (!stereo.floor_space || !strcmp(config_string("vr.height"), "seated"))
		return lift + trim;
	struct biped_definition const *def = biped_definition_get(biped->definition_index);
	real standing = def->biped.standing_camera_height;
	real reference = stereo.origin[1] / METRES_PER_WORLD_UNIT;
	/* Fit the calibrated physical floor and the visor as two separate
	 * landmarks. A positive trim raises the virtual floor under the hand. */
	real floor_trim = (real)config_real("vr.floor_trim");
	floor_trim = isfinite(floor_trim) ? PIN(floor_trim, -.10f, .10f) : 0.f;
	real correction = reference - standing - floor_trim / METRES_PER_WORLD_UNIT;
	/* While measuring stature, use the tracked floor directly. Until the
	 * sample settles, mapping the eyes to a stock visor would snap the
	 * view vertically when the new body size becomes available. */
	if (!stereo.height_locked && room_avatar_enabled()) return lift + correction;
	/* A reference captured with the headset down is not a standing pose. */
	if (frame && frame->reference_serial == stereo.reference_serial &&
		frame->eye[0].valid && frame->eye[1].valid &&
		(reference > MAX(_real_epsilon, def->biped.crouching_camera_height) ||
			(stereo.height_locked && room_avatar_enabled() && reference > _real_epsilon)))
	{
		real height = .5f * (frame->eye[0].position[1] + frame->eye[1].position[1]);
		if (isfinite(height))
		{
			real fraction = PIN((height - floor_trim) / (stereo.origin[1] - floor_trim), 0.f, 1.f);
			real visor = standing * (vr_render_avatar_scale(unit_index) - 1.f);
			correction += fraction * (visor + trim - correction) * (1.f - stereo.height_blend);
		}
	}
	return lift + correction;
}

/* The controller normally shares the headset's rigid adjustment.
 * A real controller on the STAGE floor must also touch the biped floor,
 * even when the standing visor and real eye heights differ. */
static real controller_floor_delta(long unit_index, struct vr_openxr_frame const *frame, real y)
{
	if (!stereo.floor_space || !frame->floor_space || frame->reference_serial != stereo.reference_serial ||
		y >= .40f || !isfinite(y) || !strcmp(config_string("vr.height"), "seated")) return 0.f;
	real floor_trim = (real)config_real("vr.floor_trim");
	floor_trim = isfinite(floor_trim) ? PIN(floor_trim, -.10f, .10f) : 0.f;
	real weight = PIN((.40f - y) / (.40f - floor_trim), 0.f, 1.f);
	return weight * (tracked_frame_lift(unit_index, NULL) - tracked_frame_lift(unit_index, frame));
}

/* Signed tangent offset for the left eye. The right uses its opposite.
 * Measure IPD once per panel, independent of head roll and yaw. */
static float hud_convergence(struct vr_openxr_frame const *frame)
{
	real depth = (real)config_real("vr.hud_distance"), squared = 0.f;
	if (!(depth >= 1.f && depth <= 5.f) || !frame->eye[0].valid || !frame->eye[1].valid)
		return 0.f;
	for (int axis = 0; axis < 3; ++axis)
	{
		real delta = frame->eye[1].position[axis] - frame->eye[0].position[axis];
		squared += delta * delta;
	}
	return squared > 0.f && squared < .01f ? .5f * sqrtf(squared) / depth : 0.f;
}

/* Keep the runtime's angles intact. Share this frame's projection between
   the eye cameras, HUD and zoom window, including runtime FOV changes. */
static void eye_tangents(const struct vr_openxr_frame *frame, float fov[2][4])
{
	for (int eye = 0; eye < 2; ++eye)
		for (int edge = 0; edge < 4; ++edge)
			fov[eye][edge] = tanf(frame->fov[eye][edge]);
}

/* Fit the native flat readouts into the central binocular FOV. Work in
   tangent space so their size, aspect and direction agree in both eyes. */
static boolean hud_view_fit(const float fov[2][4], float convergence, boolean curve, short width, short height,
	float degrees, float transform[2][4])
{
	float half_width, half_height, binocular_fit, units_per_pixel;
	int eye, edge;

	if (width <= 0 || height <= 0)
		return FALSE;
	/* Reserve the horizontal disparity inside the 80% edge margin. */
	half_width = MIN(MIN(-fov[0][0], fov[0][1]), MIN(-fov[1][0], fov[1][1])) - convergence * (curve ? 1.414214f : 1.f) / .8f;
	half_height = MIN(MIN(-fov[0][3], fov[0][2]), MIN(-fov[1][3], fov[1][2]));
	binocular_fit = MIN(half_width / width, half_height / height);
	if (!(binocular_fit > 0.f) || !isfinite(binocular_fit))
		return FALSE;
	/* Keep corner readouts inside a central 76-degree panel even on wide
	 * headsets. Explicit sizes retain the shared binocular safety margin. */
	units_per_pixel = degrees >= 20.f && degrees <= 120.f ?
		MIN(2.f * tanf(degrees * ((float)_pi / 360.f)) / width, 1.6f * binocular_fit) :
		MIN(2.f * tanf(38.f * (float)_pi / 180.f) / width, 1.6f * binocular_fit);
	/* At the left and right edges vr_render_hud_vertex multiplies the
	 * vertical offset by 1+k^2. Limit both axes together. A smaller
	 * radius can only reduce the bend, so one bound suffices. */
	if (curve)
	{
		float radius = MIN(.5f * width * units_per_pixel, 1.f);
		float k = radius / (1.f + sqrtf(1.f + radius * radius));
		units_per_pixel = MIN(units_per_pixel, 1.6f * half_height / (height * (1.f + k * k)));
	}
	for (eye = 0; eye < 2; ++eye)
	{
		transform[eye][0] = (fov[eye][1] - fov[eye][0]) / (2.f * units_per_pixel);
		transform[eye][1] = (fov[eye][3] - fov[eye][2]) / (2.f * units_per_pixel);
		transform[eye][2] = (fov[eye][1] + fov[eye][0]) / (2.f * units_per_pixel);
		transform[eye][3] = -(fov[eye][2] + fov[eye][3]) / (2.f * units_per_pixel);
		transform[eye][2] += (eye ? convergence : -convergence) / units_per_pixel;
		for (edge = 0; edge < 4; ++edge)
			if (!isfinite(transform[eye][edge]))
				return FALSE;
	}
	return TRUE;
}

static void eye_camera(struct render_camera const *base, struct vr_openxr_frame const *frame,
	short eye, const float tangents[4], boolean preserve_base_orientation, struct render_camera *camera)
{
	static const float xr_forward[3] = { 0.0f, 0.0f, -1.0f };
	static const float xr_up[3] = { 0.0f, 1.0f, 0.0f };
	real_vector3d forward = base->forward, up = *global_up3d, left, offset;
	float rotated[3], translation[3];
	real half_fov_tangent, aspect;
	short axis;

	/* Keep body turning separate from the native weapon's tracked facing. */
	if (preserve_base_orientation)
		up = base->up;
	else
	{
		if (stereo.aim_synced)
		{
			forward.i = cosine(stereo.body_yaw);
			forward.j = sine(stereo.body_yaw);
		}
		forward.k = 0.0f;
		if (ABS(forward.i) + ABS(forward.j) < _real_epsilon)
			forward = *global_forward3d;
	}
	normalize3d(&forward);
	cross_product3d(&up, &forward, &left);
	normalize3d(&left);
	cross_product3d(&forward, &left, &up);
	normalize3d(&up);
	*camera = *base;
	for (axis = 0; axis < 3; axis++)
		translation[axis] = frame->eye[eye].position[axis] - stereo.origin[axis];
	world_axes(translation, &forward, &left, &up, &offset);
	camera->position.x += offset.i / METRES_PER_WORLD_UNIT;
	camera->position.y += offset.j / METRES_PER_WORLD_UNIT;
	camera->position.z += offset.k / METRES_PER_WORLD_UNIT;
	quaternion_rotate(frame->eye[eye].orientation, xr_forward, rotated);
	world_axes(rotated, &forward, &left, &up, &camera->forward);
	quaternion_rotate(frame->eye[eye].orientation, xr_up, rotated);
	world_axes(rotated, &forward, &left, &up, &camera->up);
	normalize3d(&camera->forward);
	normalize3d(&camera->up);
	half_fov_tangent = MAX(tangents[2], -tangents[3]);
	camera->vertical_field_of_view = 2.0f * arctangent(half_fov_tangent, 1.0f);
	aspect = (real)(camera->viewport_bounds.x1 - camera->viewport_bounds.x0) /
		(real)(camera->viewport_bounds.y1 - camera->viewport_bounds.y0);
	stereo.bounds[eye].x0 = tangents[0] / (aspect * half_fov_tangent);
	stereo.bounds[eye].x1 = tangents[1] / (aspect * half_fov_tangent);
	stereo.bounds[eye].y0 = tangents[3] / half_fov_tangent;
	stereo.bounds[eye].y1 = tangents[2] / half_fov_tangent;
	camera->mirrored = FALSE;
	camera->z_near = MIN(camera->z_near, 0.05f / METRES_PER_WORLD_UNIT);
}

/* OpenH1's game-hands offset is the grip from the original animation camera,
   in metres, right/up/forward. Invalid/out-of-range settings use its defaults. */
static real_vector3d const *tracked_offset(boolean shoulder)
{
	static boolean initialized[2];
	static unsigned long read_at[2];
	static real_vector3d offset[2];
	unsigned long changes = config_changes();
	real_vector3d parsed;
	char extra;

	if (!initialized[shoulder] || changes != read_at[shoulder])
	{
		offset[shoulder].i = shoulder ? .19f : .15f;
		offset[shoulder].j = shoulder ? -.20f : -.22f;
		offset[shoulder].k = shoulder ? -.07f : .30f;
		if (sscanf(config_string(shoulder ? "vr.shoulders" : "vr.weapon_offset"), " %f , %f , %f %c", &parsed.i, &parsed.j, &parsed.k, &extra) == 3 &&
			parsed.i >= -1.f && parsed.i <= 1.f && parsed.j >= -1.f && parsed.j <= 1.f &&
			parsed.k >= -1.f && parsed.k <= 1.f)
			offset[shoulder] = parsed;
		initialized[shoulder] = TRUE;
		read_at[shoulder] = changes;
	}
	return &offset[shoulder];
}

static real_vector3d const *weapon_offset(void)
{
	return tracked_offset(FALSE);
}

/* Calibrate in the physical controller's local OpenXR aim space. Keep
 * tracking, pointer rays, bare hands and grenade directions unmodified.
 * Cache the orthogonal forward/up pair across input ticks and both eyes. */
static void weapon_axis(int hand, float const orientation[4], boolean vertical, float out[3])
{
	static boolean initialized[2];
	static unsigned long revision[2];
	static float axes[2][2][3];
	unsigned long current = config_changes();

	if (!initialized[hand] || revision[hand] != current)
	{
		double pitch = config_real(hand ? "vr.right_gun_pitch" : "vr.left_gun_pitch");
		double yaw = config_real(hand ? "vr.right_gun_yaw" : "vr.left_gun_yaw");
		double roll = config_real(hand ? "vr.right_gun_roll" : "vr.left_gun_roll");
		real cp, sp, cy, sy, cr, sr;
		float *forward = axes[hand][0], *up = axes[hand][1];
		pitch = pitch >= -45. && pitch <= 45. ? pitch * (_pi / 180.) : 0.;
		yaw = yaw >= -45. && yaw <= 45. ? yaw * (_pi / 180.) : 0.;
		roll = roll >= -45. && roll <= 45. ? roll * (_pi / 180.) : 0.;
		cp = (real)cos(pitch); sp = (real)sin(pitch);
		cy = (real)cos(yaw); sy = (real)sin(yaw);
		cr = (real)cos(roll); sr = (real)sin(roll);
		/* +X right, +Y up, -Z forward. Positive roll tips the sight right. */
		forward[0] = sy * cp;
		forward[1] = sp;
		forward[2] = -cy * cp;
		up[0] = cy * sr - sy * sp * cr;
		up[1] = cp * cr;
		up[2] = sy * sr + cy * sp * cr;
		revision[hand] = current;
		initialized[hand] = TRUE;
	}
	quaternion_rotate(orientation, axes[hand][vertical ? 1 : 0], out);
}

static void controller_grip_world_position(long unit_index, struct vr_openxr_frame const *frame, int side,
	real_point3d *position);

/* Only the existing input tick advances the latch/filter. Lost rendering can
 * cancel it; two eyes or extra draw passes cannot advance it twice. */
static void controller_support_update(struct vr_openxr_frame const *frame, long unit_index, struct unit_datum const *unit)
{
	static char const *const one_handed[] = { "flag", "ball" };
	struct object_datum *weapon;
	char const *name;
	real_vector3d line, pointing;
	float rotated[3];
	real along, across, length, seconds, amount;
	long weapon_index, now;
	unsigned long elapsed;
	short index;
	int hand = vr_openxr_weapon_hand(), offhand = 1 - hand;
	boolean fresh;

	if (vr_render_stowed(unit_index) || stereo.paired || stereo.reload_held || stereo.reload_ejected || stereo.reload_pending || !config_boolean("vr.two_handed") ||
		(!strcmp(config_string("audio.voice_chat"), "push_to_talk") &&
		 !strcmp(config_string("vr.push_to_talk"), offhand ? "right_grip" : "left_grip")) ||
		!frame->hand[hand].grip.valid || !frame->hand[offhand].grip.valid ||
		!(frame->hand[offhand].squeeze >= 0.f && frame->hand[offhand].squeeze <= 1.f) ||
		!VALID_INDEX(unit->unit.current_weapon_index, MAXIMUM_WEAPONS_PER_UNIT)) goto unavailable;
	weapon_index = unit->unit.weapon_object_indices[unit->unit.current_weapon_index];
	weapon = object_try_and_get_and_verify_type(weapon_index, _object_mask_weapon);
	if (!weapon || weapon->object.parent_object_index != unit_index) goto unavailable;
	name = tag_get_name(weapon->definition_index);
	if (!name) goto unavailable;
	for (index = 0; index < NUMBEROF(one_handed); index++)
		if (strstr(name, one_handed[index])) goto unavailable;
	weapon_axis(hand, frame->hand[hand].aim.orientation, FALSE, rotated);
	pointing.i = rotated[0]; pointing.j = rotated[1]; pointing.k = rotated[2];
	line.i = frame->hand[offhand].grip.position[0] - frame->hand[hand].grip.position[0];
	line.j = frame->hand[offhand].grip.position[1] - frame->hand[hand].grip.position[1];
	line.k = frame->hand[offhand].grip.position[2] - frame->hand[hand].grip.position[2];
	if (!valid_real_vector3d(&pointing) || !valid_real_vector3d(&line) || normalize3d(&pointing) <= 0.f) goto unavailable;
	along = dot_product3d(&line, &pointing);
	across = (real)sqrt(MAX(0.f, magnitude_squared3d(&line) - along * along));
	length = normalize3d(&line);
	now = game_time_get();
	elapsed = (unsigned long)now - (unsigned long)stereo.support_tick;
	fresh = stereo.support_unit != unit_index || stereo.support_weapon != weapon_index ||
		stereo.support_hand != hand || stereo.support_reference != frame->reference_serial || elapsed > 3;
	if (fresh)
	{
		controller_support_reset();
		stereo.support_unit = unit_index; stereo.support_weapon = weapon_index;
		stereo.support_hand = hand; stereo.support_reference = frame->reference_serial;
		stereo.support_line = pointing;
		elapsed = 1;
	}
	stereo.support_tick = now;
	stereo.support_sidearm = strstr(name, "pistol") || strstr(name, "needler");
	/* A held grip cannot reattach after tracking/body/weapon/layout changes. */
	if (frame->hand[offhand].squeeze <= 0.3f)
	{
		stereo.support_armed = TRUE;
		if (!config_boolean("vr.grip_toggle"))
			stereo.support_held = FALSE;
	}
	else if (stereo.support_armed && stereo.support_held && frame->hand[offhand].squeeze > .6f)
	{
		stereo.support_armed = stereo.support_held = FALSE;
	}
	else if (stereo.support_armed && !stereo.support_held && frame->hand[offhand].squeeze > 0.6f)
	{
		/* Toggle reaches only on the squeeze edge, even on a miss. */
		if (config_boolean("vr.grip_toggle")) stereo.support_armed = FALSE;
		/* Cup a sidearm with the palm near the firing hand. The small
		 * separation between controllers is not a rifle sight line. */
		if (stereo.support_sidearm)
			stereo.support_held = length > .04f && length <= .32f && along > -.18f;
		else if (stereo.support_grip_valid && stereo.support_grip_weapon == weapon_index &&
			stereo.support_grip_unit == unit_index && stereo.support_grip_hand == hand &&
			stereo.support_grip_reference == frame->reference_serial)
		{
			real_point3d hand_position;
			/* A stale pose must not move an authored grip back to the stock reach. */
			if ((unsigned long)now - (unsigned long)stereo.support_grip_tick <= 4 && length > 0.04f)
			{
				controller_grip_world_position(unit_index, frame, offhand, &hand_position);
				stereo.support_held = valid_real_point3d(&hand_position) &&
					distance3d(&hand_position, &stereo.support_grip) <= 0.18f / METRES_PER_WORLD_UNIT;
			}
		}
		else if (along > 0.08f && across < 0.18f)
		{
			/* Only calibrate the generic foregrip. Zero retains the original
			   axial reach. Explicit distances measure grip to grip in metres. */
			real reach = (real)config_real("vr.brace_reach");
			stereo.support_held = reach >= .2f && reach <= 1.2f ?
				length <= reach : along < .70f;
		}
		/* Confirm only a newly accepted grip, once across both eyes. */
		if (stereo.support_held)
		{
			stereo.support_armed = FALSE;
			vr_openxr_haptic(offhand, 0.3f, 0.025f);
		}
	}
	seconds = (real)elapsed / TICKS_PER_SECOND;
	if (stereo.support_held)
	{
		/* Collapsed grips no longer define a direction. Require a new
		 * squeeze before the hands can cross and steer the brace again. */
		if (length <= 0.04f) goto unavailable;
		if (stereo.support_sidearm)
		{
			if (length > .39f) goto unavailable;
			/* Stabilize the wrist, without aiming along a lateral palm. */
			line = pointing;
		}
		amount = (real)(1.0 - exp(-seconds / 0.05f));
		stereo.support_line.i += (line.i - stereo.support_line.i) * amount;
		stereo.support_line.j += (line.j - stereo.support_line.j) * amount;
		stereo.support_line.k += (line.k - stereo.support_line.k) * amount;
		if (normalize3d(&stereo.support_line) <= 0.f) goto unavailable;
		stereo.support_weight = MIN(1.f, stereo.support_weight + seconds / 0.15f);
	}
	else
	{
		stereo.support_weight = 0.f;
		stereo.support_line = pointing;
	}
	return;
unavailable:
	controller_support_reset();
}

static void controller_weapon_forward(struct vr_openxr_frame const *frame, float rotated[3])
{
	int hand = vr_openxr_weapon_hand();
	real weight = stereo.support_weight;
	weapon_axis(hand, frame->hand[hand].aim.orientation, FALSE, rotated);
	if (weight > 0.f && stereo.support_hand == vr_openxr_weapon_hand() &&
		stereo.support_reference == frame->reference_serial && frame->focused &&
		frame->hand[1 - vr_openxr_weapon_hand()].grip.valid)
	{
		weight = weight * weight * (3.f - 2.f * weight);
		rotated[0] += (stereo.support_line.i - rotated[0]) * weight;
		rotated[1] += (stereo.support_line.j - rotated[1]) * weight;
		rotated[2] += (stereo.support_line.k - rotated[2]) * weight;
	}
}

/* Only input advances history. Both eyes may evaluate a newer pose
 * without feeding it back into the next tick. Never filter head motion. */
static void controller_zoom_direction(struct vr_openxr_frame const *frame,
	struct unit_datum const *unit, float rotated[3], boolean update)
{
	real_vector3d direction;
	real ms, seconds, mix;
	long weapon;
	short zoom = player_control_get_zoom_level(0);
	if (frame->sample_time <= 0 || !VALID_INDEX(unit->unit.current_weapon_index, MAXIMUM_WEAPONS_PER_UNIT))
		goto reset;
	if (zoom == NONE)
	{
		ms = vr_openxr_controller_mode() == _vr_direction_aim ? (real)config_real("vr.direction_smoothing") : -1.f;
		if (!(ms >= 0.f && ms <= 100.f)) ms = (real)config_real("vr.hip_smoothing");
	}
	else
	{
		ms = zoom > 0 ? (real)config_real("vr.second_zoom_smoothing") : -1.f;
		if (ms == -1.f) ms = (real)config_real("vr.zoom_smoothing");
	}
	weapon = unit->unit.weapon_object_indices[unit->unit.current_weapon_index];
	if (!(ms > 0.f && ms <= 100.f) || weapon == NONE) goto reset;
	direction.i = rotated[0]; direction.j = rotated[1]; direction.k = rotated[2];
	if (!valid_real_vector3d(&direction) || normalize3d(&direction) <= 0.f) goto reset;
	seconds = (real)((frame->sample_time - stereo.zoom_time) / 1.e9);
	if (stereo.zoom_time && seconds >= 0.f && seconds <= .1f &&
		stereo.zoom_reference == frame->reference_serial && stereo.zoom_weapon == weapon &&
		stereo.filter_zoom_level == zoom && stereo.filter_ms == ms &&
		stereo.zoom_braced == stereo.support_held &&
		dot_product3d(&direction, &stereo.zoom_direction) > .98f)
	{
		mix = (real)exp(-1000.f * seconds / ms);
		direction.i += (stereo.zoom_direction.i - direction.i) * mix;
		direction.j += (stereo.zoom_direction.j - direction.j) * mix;
		direction.k += (stereo.zoom_direction.k - direction.k) * mix;
		normalize3d(&direction);
		rotated[0] = direction.i; rotated[1] = direction.j; rotated[2] = direction.k;
	}
	if (update)
	{
		stereo.zoom_direction = direction;
		stereo.zoom_time = frame->sample_time;
		stereo.zoom_weapon = weapon;
		stereo.zoom_reference = frame->reference_serial;
		stereo.zoom_braced = stereo.support_held;
		stereo.filter_zoom_level = zoom;
		stereo.filter_ms = ms;
	}
	return;
reset:
	if (update) stereo.zoom_time = 0;
}

/* Use the same controller frame for the local view and the co-op avatar.
 * A missing aim space can still pose a hand, never authorize a shot. */
static void controller_hand_axes(struct vr_openxr_hand const *support, int side, boolean armed,
	real_vector3d const *body, real_vector3d const *left, real_vector3d *forward, real_vector3d *hand_up)
{
	static const float xr_up[3] = { 0.f, 1.f, 0.f };
	static const float xr_forward[3] = { 0.f, 0.f, -1.f };
	float const *orientation = support->aim.valid ? support->aim.orientation : support->grip.orientation;
	boolean holding_gun = armed && support->aim.valid;
	float rotated[3];
	if (holding_gun) weapon_axis(side, orientation, FALSE, rotated);
	else quaternion_rotate(orientation, xr_forward, rotated);
	world_axes(rotated, body, left, global_up3d, forward);
	if (holding_gun) weapon_axis(side, orientation, TRUE, rotated);
	else quaternion_rotate(orientation, xr_up, rotated);
	world_axes(rotated, body, left, global_up3d, hand_up);
	/* Preserve the pointing axis. Resolve free-palm twist from the
	 * tracked grip, without importing the grip's handle pitch. */
	if (side == 0 && !armed && !stereo.support_held && !stereo.reload_held &&
		!stereo.reload_spent_held && !stereo.rack_gripped && support->aim.valid)
	{
		real_vector3d palm_up, palm_right;
		quaternion_rotate(support->grip.orientation, xr_up, rotated);
		world_axes(rotated, body, left, global_up3d, &palm_up);
		cross_product3d(forward, &palm_up, &palm_right);
		if (normalize3d(&palm_right) > .25f)
			cross_product3d(&palm_right, forward, hand_up);
	}
}

/* Render and pose publication read the same stabilized firing frame.
 * Only controller input advances the zoom or support filters. */
static boolean controller_gun_axes(struct vr_openxr_frame const *frame, struct unit_datum const *unit,
	int hand, real_vector3d const *body, real_vector3d const *left,
	real_vector3d *forward, real_vector3d *hand_up, real_vector3d *right)
{
	float rotated[3];
	controller_weapon_forward(frame, rotated);
	controller_zoom_direction(frame, unit, rotated, FALSE);
	world_axes(rotated, body, left, global_up3d, forward);
	weapon_axis(hand, frame->hand[hand].aim.orientation, TRUE, rotated);
	world_axes(rotated, body, left, global_up3d, hand_up);
	if (!valid_real_vector3d(forward) || !valid_real_vector3d(hand_up) || normalize3d(forward) <= 0.f)
		return FALSE;
	cross_product3d(forward, hand_up, right);
	if (normalize3d(right) <= 0.f) return FALSE;
	cross_product3d(right, forward, hand_up);
	return TRUE;
}

/* Single-handed animations have no support socket. Cup the weapon hand
 * without changing wrist rotation or finger tracking. Use the same fit
 * for the visor and the outgoing avatar, independent of eye draw order. */
static void sidearm_support_point(real_point3d gun, real_vector3d const *forward,
	real_vector3d const *up, int hand, real_point3d *palm)
{
	real_vector3d delta, side;
	cross_product3d(up, forward, &side);
	point_from_line3d(&gun, &side, (hand ? .065f : -.065f) / METRES_PER_WORLD_UNIT, &gun);
	point_from_line3d(&gun, forward, .045f / METRES_PER_WORLD_UNIT, &gun);
	point_from_line3d(&gun, up, -.025f / METRES_PER_WORLD_UNIT, &gun);
	vector_from_points3d(palm, &gun, &delta);
	point_from_line3d(palm, &delta, stereo.support_weight, palm);
}

static void controller_fingers(struct vr_openxr_frame const *frame, int hand, real out[5])
{
	float curls[5];
	unsigned int tracked = vr_openxr_finger_curls(hand, curls);
	for (int finger = 0; finger < 5; ++finger)
		out[finger] = PIN(tracked & (1u << finger) ? curls[finger] :
			(finger == 0 ? frame->hand[hand].trigger : frame->hand[hand].squeeze), 0.f, 1.f);
}

static void prepare_weapon_camera(struct render_camera const *base, struct vr_openxr_frame const *frame)
{
	struct unit_datum *unit;
	long player_index = local_player_get_player_index(0);
	struct player_datum *player = player_index != NONE ? player_try_and_get(player_index) : NULL;
	real_vector3d body, left, up = *global_up3d, translation, forward, hand_up, right;
	real_vector3d const *offset;
	float rotated[3], relative[3];
	short axis;
	int hand = vr_openxr_weapon_hand();
	real across = hand == 0 ? -1.f : 1.f;

	stereo.weapon_mirrored = FALSE;
	stereo.support_pose_valid = stereo.free_pose_valid = FALSE;
	stereo.weapon_tracking_required = FALSE;
	if (!player || cinematic_in_progress() || director_get_perspective(0) != _director_perspective_first_person)
		return;
	unit = (struct unit_datum *)object_try_and_get_and_verify_type(player->unit_index, _object_mask_biped);
	if (!unit || unit->unit.player_index != player_index ||
		unit->object.parent_object_index != NONE || TEST_FLAG(unit->object.damage_flags, _object_dead_bit))
		return;
	if (vr_openxr_controller_mode() == _vr_stick_aim)
	{
		/* OpenH1's gamepad path poses the weapon from the native body camera,
		   before headset turning/leaning, so looking aside does not aim it. */
		stereo.weapon_camera = *base;
		stereo.weapon_camera_valid = TRUE;
		return;
	}
	stereo.weapon_tracking_required = TRUE;
	if (!stereo.aim_synced || stereo.aim_unit != player->unit_index || stereo.aim_hand != hand ||
		!frame->focused || !frame->hand[hand].aim.valid)
		return;
	body.i = cosine(stereo.body_yaw);
	body.j = sine(stereo.body_yaw);
	body.k = 0.f;
	cross_product3d(&up, &body, &left);
	for (axis = 0; axis < 3; axis++)
		relative[axis] = frame->hand[hand].aim.position[axis] - stereo.origin[axis];
	world_axes(relative, &body, &left, &up, &translation);
	translation.k += METRES_PER_WORLD_UNIT * controller_floor_delta(player->unit_index, frame,
		frame->hand[hand].aim.position[1]);
	if (!valid_real_vector3d(&translation) ||
		!controller_gun_axes(frame, unit, hand, &body, &left, &forward, &hand_up, &right))
		return;
	point_from_line3d(&base->position, &translation, 1.f / METRES_PER_WORLD_UNIT, &stereo.scope_hand);
	offset = weapon_offset();
	stereo.weapon_camera = *base;
	stereo.weapon_camera.forward = forward;
	stereo.weapon_camera.up = hand_up;
	stereo.weapon_camera.position.x += (translation.i -
		right.i * offset->i * across - hand_up.i * offset->j - forward.i * offset->k) / METRES_PER_WORLD_UNIT;
	stereo.weapon_camera.position.y += (translation.j -
		right.j * offset->i * across - hand_up.j * offset->j - forward.j * offset->k) / METRES_PER_WORLD_UNIT;
	stereo.weapon_camera.position.z += (translation.k -
		right.k * offset->i * across - hand_up.k * offset->j - forward.k * offset->k) / METRES_PER_WORLD_UNIT;
	stereo.weapon_camera_valid = valid_real_point3d(&stereo.weapon_camera.position);
	stereo.weapon_mirrored = stereo.weapon_camera_valid && hand == 0;
	if (vr_render_stowed(player->unit_index) && frame->hand[hand].grip.valid)
	{
		/* Use the free controller's grip origin and pointing axis, matching
		 * the magazine insertion test rather than the hidden rifle. */
		real_point3d origin;
		for (axis = 0; axis < 3; axis++)
			relative[axis] = frame->hand[hand].grip.position[axis] - stereo.origin[axis];
		world_axes(relative, &body, &left, &up, &translation);
		point_from_line3d(&base->position, &translation, 1.f / METRES_PER_WORLD_UNIT, &origin);
		origin.z += controller_floor_delta(player->unit_index, frame, frame->hand[hand].grip.position[1]);
		controller_hand_axes(&frame->hand[hand], hand, FALSE, &body, &left, &forward, &hand_up);
		if (valid_real_point3d(&origin) && valid_real_vector3d_axes2(&forward, &hand_up))
		{
			matrix4x3_from_point_and_vectors(&stereo.reload_free_pose, &origin, &forward, &hand_up);
			controller_fingers(frame, hand, stereo.free_curl);
			stereo.free_pose_valid = TRUE;
		}
	}
	/* As in GoatH1 shoulders_place, include physical heading in addition
	 * to virtual turning. The tracking basis itself must stay unchanged. */
	headset_horizontal(frame, rotated);
	world_axes(rotated, &body, &left, &up, &stereo.hand_body_forward);
	if (normalize3d(&stereo.hand_body_forward) <= _real_epsilon)
		stereo.hand_body_forward = body;
	cross_product3d(&up, &stereo.hand_body_forward, &stereo.hand_body_left);
	stereo.hand_view_origin = base->position;
	for (axis = 0; axis < 3; axis++)
		relative[axis] = (frame->eye[0].position[axis] + frame->eye[1].position[axis]) * .5f -
			stereo.origin[axis];
	world_axes(relative, &body, &left, &up, &translation);
	point_from_line3d(&stereo.hand_view_origin, &translation, 1.f / METRES_PER_WORLD_UNIT,
		&stereo.hand_view_origin);
	if (stereo.weapon_camera_valid && frame->hand[1 - hand].grip.valid)
	{
		struct vr_openxr_hand const *support = &frame->hand[1 - hand];
		real_point3d origin = base->position;

		for (axis = 0; axis < 3; axis++)
			relative[axis] = support->grip.position[axis] - stereo.origin[axis];
		world_axes(relative, &body, &left, &up, &translation);
		point_from_line3d(&origin, &translation, 1.f / METRES_PER_WORLD_UNIT, &origin);
		origin.z += controller_floor_delta(player->unit_index, frame, support->grip.position[1]);
		if (stereo.support_sidearm && stereo.support_held)
			sidearm_support_point(stereo.scope_hand, &forward, &hand_up, hand, &origin);
		controller_hand_axes(support, 1 - hand, stereo.paired && stereo.pair_hand == 1 - hand,
			&body, &left, &forward, &hand_up);
		if (valid_real_point3d(&origin) && valid_real_vector3d_axes2(&forward, &hand_up))
		{
			matrix4x3_from_point_and_vectors(&stereo.support_pose, &origin, &forward, &hand_up);
			controller_fingers(frame, 1 - hand, stereo.support_curl);
			stereo.support_pose_valid = TRUE;
		}
	}
}

/* The wrist subtree and squeeze curl adapt OpenH1 vr_hands.c::hands_learn,
 * left_fingers_free and support_hold, dae8c8d6 (AGPL-3.0-or-later).
 * Work on the remapped hands model so no weapon node or simulation pose is edited. */
static short hand_node_find(struct model const *model, char const *name)
{
	short index;
	for (index = 0; index < model->nodes.count; index++)
	{
		struct model_node const *node = TAG_BLOCK_GET_ELEMENT(&model->nodes, index, struct model_node);
		char lower[sizeof(node->name) + 1];
		size_t i;
		for (i = 0; i < sizeof(node->name) && node->name[i]; ++i)
		{
			char c = node->name[i];
			lower[i] = c >= 'A' && c <= 'Z' ? (char)(c - 'A' + 'a') : c;
		}
		lower[i] = 0;
		if (strstr(lower, name))
			return index;
	}
	return NONE;
}

static boolean hand_node_descends(struct model const *model, short index, short root)
{
	short limit = (short)model->nodes.count;
	while (limit-- > 0 && VALID_INDEX(index, model->nodes.count))
	{
		if (index == root)
			return TRUE;
		index = TAG_BLOCK_GET_ELEMENT(&model->nodes, index, struct model_node)->parent_node_index;
	}
	return FALSE;
}

/* Blend in a proper rotation basis even when the existing draw is reflected. */
static void hand_pose_blend(real_matrix4x3 *animated, real_matrix4x3 target, real weight, boolean mirrored)
{
	real_quaternion before, after, rotation;
	real_point3d start = animated->position;
	real scale = animated->scale;

	if (mirrored)
	{
		negate_vector3d(&animated->left, &animated->left);
		negate_vector3d(&target.left, &target.left);
	}
	matrix4x3_rotation_to_quaternion(animated, &before);
	matrix4x3_rotation_to_quaternion(&target, &after);
	quaternions_interpolate_and_normalize(&before, &after, weight, &rotation);
	matrix4x3_from_point_and_quaternion(animated, &start, &rotation);
	if (mirrored)
		negate_vector3d(&animated->left, &animated->left);
	animated->position.x += (target.position.x - start.x) * weight;
	animated->position.y += (target.position.y - start.y) * weight;
	animated->position.z += (target.position.z - start.z) * weight;
	animated->scale = scale;
}

static void hand_pose_turn(real_matrix4x3 *pose, real_point3d const *pivot,
	real_vector3d const *axis, real angle)
{
	real_matrix4x3 rotation;
	real_vector3d offset;
	matrix4x3_rotation_from_axis_and_angle(&rotation, axis, sine(angle), cosine(angle));
	vector_from_points3d(pivot, &pose->position, &offset);
	matrix4x3_transform_vector(&rotation, &offset, &offset);
	matrix4x3_multiply(&rotation, pose, pose);
	point_from_line3d(pivot, &offset, 1.f, &pose->position);
}

static void hand_pose_fingers(struct model const *model, short wrist, real_matrix4x3 *nodes, real const curls[5])
{
	static char const *const names[] = { "index", "middle", "ring", "pinky", "thumb" };
	short roots[NUMBEROF(names)] = { NONE, NONE, NONE, NONE, NONE };
	real_vector3d across, along, toward, thumbward;
	real sign;
	short index, finger;

	for (index = 0; index < model->nodes.count; index++)
	{
		struct model_node const *node = TAG_BLOCK_GET_ELEMENT(&model->nodes, index, struct model_node);
		if (node->parent_node_index != wrist)
			continue;
		for (finger = 0; finger < NUMBEROF(names); finger++)
			if (strstr(node->name, names[finger]))
				roots[finger] = index;
	}
	if (roots[0] == NONE || roots[3] == NONE || roots[4] == NONE)
		return;
	vector_from_points3d(&nodes[roots[0]].position, &nodes[roots[3]].position, &across);
	if (normalize3d(&across) <= 0.0001f)
		return;
	vector_from_points3d(&nodes[wrist].position, &nodes[roots[0]].position, &along);
	cross_product3d(&across, &along, &toward);
	vector_from_points3d(&nodes[roots[0]].position, &nodes[roots[4]].position, &thumbward);
	sign = dot_product3d(&toward, &thumbward) >= 0.f ? 1.f : -1.f;
	for (finger = 0; finger < NUMBEROF(names); finger++)
	{
		short joint = roots[finger], depth;
		for (depth = 0; depth < 3 && VALID_INDEX(joint, model->nodes.count); depth++)
		{
			real_point3d pivot = nodes[joint].position;
			real curl = curls[finger] * (finger == 4 ? 0.35f : 0.85f) * sign;
			for (index = 0; index < model->nodes.count; index++)
				if (hand_node_descends(model, index, joint))
					hand_pose_turn(&nodes[index], &pivot, &across, curl);
			joint = TAG_BLOCK_GET_ELEMENT(&model->nodes, joint, struct model_node)->first_child_node_index;
		}
	}
}

static void hand_align_bone(real_matrix4x3 *node, real_point3d const *old_end,
	real_point3d const *new_start, real_point3d const *new_end)
{
	real_matrix4x3 rotation;
	real_vector3d before, after, axis;
	real sine_angle, cosine_angle;
	vector_from_points3d(&node->position, old_end, &before);
	vector_from_points3d(new_start, new_end, &after);
	if (normalize3d(&before) <= 0.0001f || normalize3d(&after) <= 0.0001f)
		return;
	cross_product3d(&before, &after, &axis);
	sine_angle = MIN(normalize3d(&axis), 1.f);
	cosine_angle = PIN(dot_product3d(&before, &after), -1.f, 1.f);
	if (sine_angle > 0.0001f || cosine_angle < 0.f)
	{
		if (sine_angle <= 0.0001f)
		{
			cross_product3d(&before, &node->up, &axis);
			if (normalize3d(&axis) <= 0.0001f)
			{
				cross_product3d(&before, &node->left, &axis);
				if (normalize3d(&axis) <= 0.0001f)
					return;
			}
		}
		matrix4x3_rotation_from_axis_and_angle(&rotation, &axis, sine_angle, cosine_angle);
		matrix4x3_multiply(&rotation, node, node);
	}
	node->position = *new_start;
}


/* Adapted from OpenH1 / GoatH1 6a9a51f56e vr_hands.c, vector_across,
 * matrix_reframe and arm_reach (AGPL-3.0-or-later). Use the already
 * animated, possibly mirrored source frame for both local and peer rigs.
 * A direction alone leaves roll unconstrained when the palm turns. */
static boolean arm_across(real_vector3d const *v, real_vector3d const *axis, real_vector3d *out)
{
	real d = dot_product3d(v, axis);
	*out = (real_vector3d){v->i - d * axis->i, v->j - d * axis->j, v->k - d * axis->k};
	return normalize3d(out) > .0001f;
}

static void arm_reframe(real_matrix4x3 *node, real_point3d const *old_end,
	real_point3d const *start, real_point3d const *end,
	real_matrix4x3 const *old_wrist, real_matrix4x3 const *wrist, boolean forearm)
{
	real_vector3d from, to, a, b, c, d;
	vector_from_points3d(&node->position, old_end, &from);
	vector_from_points3d(start, end, &to);
	if (normalize3d(&from) <= .0001f || normalize3d(&to) <= .0001f) return;
	if (forearm)
	{
		/* Forearm follows wrist twist. Use the same reference for both
		 * ends when the palm normal is parallel to the forearm. */
		if ((!arm_across(&old_wrist->up, &from, &a) || !arm_across(&wrist->up, &to, &b)) &&
			(!arm_across(&old_wrist->forward, &from, &a) || !arm_across(&wrist->forward, &to, &b)))
			goto straight;
	}
	else
	{
		/* The upper arm faces the elbow bend, independent of palm roll. */
		real_vector3d before, after;
		vector_from_points3d(&old_wrist->position, old_end, &before);
		vector_from_points3d(&wrist->position, end, &after);
		if (!arm_across(&before, &from, &a) || !arm_across(&after, &to, &b))
			goto straight;
	}
	cross_product3d(&from, &a, &c);
	cross_product3d(&to, &b, &d);
	real_vector3d *axes[] = { &node->forward, &node->left, &node->up };
	for (short i = 0; i < 3; ++i)
	{
		real x = dot_product3d(axes[i], &from), y = dot_product3d(axes[i], &a), z = dot_product3d(axes[i], &c);
		*axes[i] = (real_vector3d){to.i*x + b.i*y + d.i*z, to.j*x + b.j*y + d.j*z, to.k*x + b.k*y + d.k*z};
	}
	node->position = *start;
	return;
straight:
	hand_align_bone(node, old_end, start, end);
}

/* Fit the optional arm rig to the same stature as the biped. Controller
 * poses, weapon mounts and the distance between the eyes stay in metres. */
static real_point3d hand_shoulder(real side, real scale)
{
	real_point3d shoulder;
	real_vector3d const *fit = tracked_offset(TRUE);
	real factor = scale / METRES_PER_WORLD_UNIT;
	point_from_line3d(&stereo.hand_view_origin, &stereo.hand_body_left, side * fit->i * factor, &shoulder);
	point_from_line3d(&shoulder, &stereo.hand_body_forward, fit->k * factor, &shoulder);
	shoulder.z += fit->j * factor;
	return shoulder;
}

static void avatar_reach(real_matrix4x3 *nodes, short shoulder_node, short forearm,
	real_matrix4x3 const *animated_wrist, real_matrix4x3 const *wrist, real_point3d shoulder,
	real upper, real lower, real side, real_vector3d const *forward, real_vector3d const *left)
{
	real_point3d const *hand = &wrist->position;
	real_point3d old_elbow = nodes[forearm].position, elbow;
	real_vector3d along, bend;
	real reach, projection, height;
	vector_from_points3d(&shoulder, hand, &along);
	reach = normalize3d(&along);
	if (upper <= 0.0001f || lower <= 0.0001f)
		return;
	if (reach <= .0001f) along = *forward;
	/* OpenH1/goath1 6a9a51f56e vr_hands.c, AGPL-3.0-or-later.
	 * Limit shoulder travel to 5 cm. Distribute excess reach over both
	 * segments rather than dragging the shoulder into the visor. */
	if (reach > (upper + lower) * .999f)
	{
		real advance = MIN(.05f / METRES_PER_WORLD_UNIT, reach - (upper + lower) * .999f);
		real stretch;
		point_from_line3d(&shoulder, &along, advance, &shoulder);
		reach -= advance;
		stretch = reach / ((upper + lower) * .999f);
		upper *= stretch;
		lower *= stretch;
	}
	else if (reach < ABS(upper - lower) + .05f * upper)
	{
		reach = ABS(upper - lower) + .05f * upper;
		point_from_line3d(hand, &along, -reach, &shoulder);
	}
	bend.i = side * .6f * left->i - .3f * forward->i;
	bend.j = side * .6f * left->j - .3f * forward->j;
	bend.k = -1.f;
	projection = dot_product3d(&along, &bend);
	bend.i -= along.i * projection;
	bend.j -= along.j * projection;
	bend.k -= along.k * projection;
	/* When the wrist points straight along the preferred bend, keep
	 * the elbow on its own side instead of reverting to the gun pose. */
	if (normalize3d(&bend) <= 0.0001f)
	{
		cross_product3d(forward, &along, &bend);
		if (normalize3d(&bend) <= .0001f) return;
		if (dot_product3d(&bend, left) * side < 0.f) negate_vector3d(&bend, &bend);
	}
	projection = (upper * upper + reach * reach - lower * lower) / (2.f * reach);
	height = square_root(MAX(0.f, upper * upper - projection * projection));
	point_from_line3d(&shoulder, &along, projection, &elbow);
	point_from_line3d(&elbow, &bend, height, &elbow);
	arm_reframe(&nodes[shoulder_node], &old_elbow, &shoulder, &elbow, animated_wrist, wrist, FALSE);
	arm_reframe(&nodes[forearm], &animated_wrist->position, &elbow, hand, animated_wrist, wrist, TRUE);
}

/* OpenH1 vr_hands.c::arm_reach: anchor at the torso and bend down and
 * outward in body axes, independent of the current weapon animation. */
static void hand_pose_reach(struct model const *model, real_matrix4x3 *nodes,
	real_matrix4x3 const *idle, short wrist, short other, real side,
	real_matrix4x3 const *animated_wrist)
{
	short forearm = TAG_BLOCK_GET_ELEMENT(&model->nodes, wrist, struct model_node)->parent_node_index;
	short shoulder_node;
	real_point3d shoulder;
	real upper, lower;
	real_matrix4x3 const *hand = &nodes[wrist];
	real_vector3d const *left = &stereo.hand_body_left, *forward = &stereo.hand_body_forward;

	if (!VALID_INDEX(forearm, model->nodes.count))
		return;
	shoulder_node = TAG_BLOCK_GET_ELEMENT(&model->nodes, forearm, struct model_node)->parent_node_index;
	if (!VALID_INDEX(shoulder_node, model->nodes.count) || shoulder_node == 0 ||
		shoulder_node == forearm || forearm == wrist || shoulder_node == wrist ||
		hand_node_descends(model, other, shoulder_node))
		return;
	/* GoatH1 vr_hands.c: collapse each arm at its own wrist, keeping
	 * a nonsingular normal transform and all tracked fingers intact. */
	if (strcmp(config_string("vr.hands"), "arms"))
	{
		for (short i = 0; i < model->nodes.count; ++i)
			if (hand_node_descends(model, i, shoulder_node) && !hand_node_descends(model, i, wrist))
			{
				nodes[i] = nodes[wrist];
				nodes[i].scale = .0001f;
			}
		return;
	}
	real scale = vr_render_avatar_scale(stereo.aim_unit);
	upper = scale * distance3d(&idle[shoulder_node].position, &idle[forearm].position);
	lower = scale * distance3d(&idle[forearm].position, &idle[wrist].position);
	shoulder = hand_shoulder(side, scale);
	avatar_reach(nodes, shoulder_node, forearm, animated_wrist, hand, shoulder, upper, lower, side, forward, left);
	nodes[shoulder_node].scale *= scale;
	nodes[forearm].scale *= scale;
}

boolean vr_render_hands_tracked(void)
{
	return vr_render_eye_pass() && stereo.weapon_tracking_required && stereo.weapon_camera_valid;
}

/* Use the same tracked palm for the empty hand and its held magazine.
 * A holstered gun still supplies an animation graph, not a wrist pose. */
static void hand_pose_controller(struct model const *model, real_matrix4x3 const *idle,
	real_matrix4x3 *nodes, short wrist, short other, real side, boolean support)
{
	short index, children = 1;
	real_matrix4x3 animated_wrist = nodes[wrist];
	boolean empty = !support && vr_render_stowed(stereo.aim_unit);
	if (support ? !stereo.support_pose_valid : empty && !stereo.free_pose_valid)
	{
		/* Tracking loss must not leave an animated arm across the sight. */
		short root = wrist;
		for (index = 0; index < model->nodes.count; ++index)
		{
			short parent = TAG_BLOCK_GET_ELEMENT(&model->nodes, root, struct model_node)->parent_node_index;
			if (!VALID_INDEX(parent, model->nodes.count) || !parent || hand_node_descends(model, other, parent))
				break;
			root = parent;
		}
		for (index = 0; index < model->nodes.count; ++index)
			if (hand_node_descends(model, index, root))
			{
				nodes[index] = nodes[wrist];
				nodes[index].scale = .0001f;
			}
		return;
	}

	real weight = support ? (stereo.support_sidearm ? 1.f : 1.f - stereo.support_weight) : (empty ? 1.f : 0.f);
	if (weight > .001f)
	{
		real_matrix4x3 poised[MAXIMUM_NODES_PER_MODEL], rest_inverse, wrist_pose, move;
		real_matrix4x3 basis = support ? stereo.support_pose : stereo.reload_free_pose;
		real_vector3d centre = { 0.f, 0.f, 0.f };
		if (stereo.weapon_mirrored)
			negate_vector3d(&basis.left, &basis.left);
		/* GoatH1 centres the stock idle hand on its grip using the wrist
		   and its knuckles. Its orientation comes from controller aim. */
		for (index = 0; index < model->nodes.count; index++)
		{
			struct model_node const *node = TAG_BLOCK_GET_ELEMENT(&model->nodes, index, struct model_node);
			if (node->parent_node_index == wrist)
			{
				centre.i += idle[index].position.x - idle[wrist].position.x;
				centre.j += idle[index].position.y - idle[wrist].position.y;
				centre.k += idle[index].position.z - idle[wrist].position.z;
				children++;
			}
		}
		/* Neutralize the free left hand's inward yaw from the gun pose.
		 * Apply palm roll about its long axis without moving the grip centre. */
		if (support && !stereo.weapon_mirrored && !stereo.paired && !stereo.reload_held &&
			!stereo.reload_spent_held && !stereo.rack_wait && !stereo.support_held &&
			centre.i > _real_epsilon && centre.j < 0.f)
		{
			real_matrix4x3 yaw, grip = basis;
			real angle = arctangent(-centre.j, centre.i);
			matrix4x3_rotation_from_axis_and_angle(&yaw, global_up3d, sine(angle), cosine(angle));
			matrix4x3_multiply(&grip, &yaw, &basis);
		}
		if (support && !stereo.weapon_mirrored && !stereo.paired && !stereo.support_held &&
			!stereo.reload_held && !stereo.reload_spent_held && !stereo.rack_gripped)
		{
			real roll = (real)config_real("vr.left_palm_roll");
			if (isfinite(roll) && roll != 0.f)
			{
				real_matrix4x3 correction, original = basis;
				roll = PIN(roll, -45.f, 45.f) * .01745329252f;
				matrix4x3_rotation_from_axis_and_angle(&correction, global_forward3d, sine(roll), cosine(roll));
				matrix4x3_multiply(&original, &correction, &basis);
			}
		}
		matrix4x3_transform_vector(&basis, &centre, &centre);
		matrix4x3_multiply(&basis, &idle[wrist], &wrist_pose);
		point_from_line3d(&basis.position, &centre, -1.f / children, &wrist_pose.position);
		matrix4x3_inverse(&idle[wrist], &rest_inverse);
		matrix4x3_multiply(&wrist_pose, &rest_inverse, &move);
		for (index = 0; index < model->nodes.count; index++)
			if (hand_node_descends(model, index, wrist))
				matrix4x3_multiply(&move, &idle[index], &poised[index]);
		hand_pose_fingers(model, wrist, poised, support ? stereo.support_curl : stereo.free_curl);
		for (index = 0; index < model->nodes.count; index++)
			if (hand_node_descends(model, index, wrist))
			{
				if (weight >= 1.f) nodes[index] = poised[index];
				else hand_pose_blend(&nodes[index], poised[index], weight, stereo.weapon_mirrored);
			}
	}
	hand_pose_reach(model, nodes, idle, wrist, other, side, &animated_wrist);
}

void vr_render_hands_pose(long hands_model, real_matrix4x3 const *idle, real_matrix4x3 *nodes)
{
	struct model const *model = model_definition_get(hands_model);
	if (!model || model->nodes.count <= 0 || model->nodes.count > MAXIMUM_NODES_PER_MODEL)
		return;
	short wrist = hand_node_find(model, "l wrist");
	short right_wrist = hand_node_find(model, "r wrist");
	if (wrist == NONE || right_wrist == NONE)
		return;
	real side = stereo.weapon_mirrored ? -1.f : 1.f;
	hand_pose_controller(model, idle, nodes, right_wrist, wrist, -side, FALSE);
	hand_pose_controller(model, idle, nodes, wrist, right_wrist, side, TRUE);
}

/* OpenH1 vr_hands.c::vr_hands_mirror at the retained pin: reflect each
 * finished native node about the weapon camera's forward/up plane. Keep the
 * negative handedness; rebuilding left from forward/up would undo reflection. */
void vr_render_weapon_nodes(short local_player_index, real_matrix4x3 *nodes, short count)
{
	real_vector3d normal, relative;
	short index, axis;
	if (local_player_index != 0 || !stereo.active || stereo.eye == NONE ||
		!stereo.weapon_camera_valid || !stereo.weapon_mirrored || !nodes) return;
	cross_product3d(&stereo.weapon_camera.up, &stereo.weapon_camera.forward, &normal);
	if (normalize3d(&normal) <= 0.f) return;
	for (index = 0; index < count; index++)
	{
		real_matrix4x3 *node = &nodes[index];
		real along;
		real_vector3d *basis[3];
		vector_from_points3d(&stereo.weapon_camera.position, &node->position, &relative);
		along = 2.f * dot_product3d(&relative, &normal);
		node->position.x -= along * normal.i;
		node->position.y -= along * normal.j;
		node->position.z -= along * normal.k;
		basis[0] = &node->forward; basis[1] = &node->left; basis[2] = &node->up;
		for (axis = 0; axis < 3; axis++)
		{
			along = 2.f * dot_product3d(basis[axis], &normal);
			basis[axis]->i -= along * normal.i;
			basis[axis]->j -= along * normal.j;
			basis[axis]->k -= along * normal.k;
		}
	}
}

/* One observation of the animated, dominant-hand-reflected model per frame. */
void vr_render_support_grip(short local, long weapon, real_point3d const *point)
{
	if (local != 0 || !stereo.active || stereo.eye != 0 || !stereo.weapon_camera_valid ||
		!stereo.aim_synced || !config_boolean("vr.two_handed")) return;
	stereo.support_grip_valid = point && valid_real_point3d(point);
	if (!stereo.support_grip_valid) return;
	stereo.support_grip = *point;
	stereo.support_grip_weapon = weapon;
	stereo.support_grip_unit = stereo.aim_unit;
	stereo.support_grip_tick = game_time_get();
	stereo.support_grip_reference = stereo.reference_serial;
	stereo.support_grip_hand = stereo.aim_hand;
}

/* Capture visible nodes before gesture animation, relative to the
 * controller in metres. The mirrored transform already reflects left aim. */
static boolean reload_local_point(real_point3d const *point, real_vector3d *local)
{
	real_vector3d right, position;
	real_vector3d const *offset;
	if (!point || !valid_real_point3d(point)) return FALSE;
	if (stereo.paired && vr_render_stowed(stereo.pair_unit))
	{
		if (!stereo.support_pose_valid) return FALSE;
		vector_from_points3d(&stereo.support_pose.position, point, &position);
		local->i = -dot_product3d(&position, &stereo.support_pose.left) * METRES_PER_WORLD_UNIT;
		local->j = dot_product3d(&position, &stereo.support_pose.up) * METRES_PER_WORLD_UNIT;
		local->k = dot_product3d(&position, &stereo.support_pose.forward) * METRES_PER_WORLD_UNIT;
		return valid_real_vector3d(local);
	}
	cross_product3d(&stereo.weapon_camera.forward, &stereo.weapon_camera.up, &right);
	vector_from_points3d(&stereo.weapon_camera.position, point, &position);
	offset = weapon_offset();
	local->i = dot_product3d(&position, &right) * METRES_PER_WORLD_UNIT -
		offset->i * (stereo.weapon_mirrored ? -1.f : 1.f);
	local->j = dot_product3d(&position, &stereo.weapon_camera.up) * METRES_PER_WORLD_UNIT - offset->j;
	local->k = dot_product3d(&position, &stereo.weapon_camera.forward) * METRES_PER_WORLD_UNIT - offset->k;
	return valid_real_vector3d(local);
}

void vr_render_reload_well(short local, long weapon, real_point3d const *point)
{
	if (local != 0 || !stereo.active || stereo.eye != 0 || !stereo.weapon_camera_valid ||
		!stereo.aim_synced || !config_boolean("vr.manual_reload")) return;
	boolean sidearm = stereo.paired && vr_render_stowed(stereo.pair_unit);
	if (sidearm && weapon != stereo.pair_weapon) return;
	stereo.rack_anchor_valid = FALSE;
	stereo.reload_well_valid = reload_local_point(point, &stereo.reload_well);
	if (!stereo.reload_well_valid) return;
	stereo.reload_well_weapon = weapon;
	stereo.reload_well_tick = game_time_get();
	stereo.reload_well_hand = sidearm ? stereo.pair_hand : stereo.aim_hand;
}

static void reload_action_anchor(long weapon, real_point3d const *point)
{
	real_vector3d action;
	if (stereo.eye != 0 || !stereo.reload_well_valid || stereo.reload_well_weapon != weapon ||
		stereo.reload_well_tick != game_time_get() || !reload_local_point(point, &action)) return;
	subtract_vectors3d(&action, &stereo.reload_well, &stereo.rack_anchor);
	stereo.rack_anchor_valid = valid_real_vector3d(&stereo.rack_anchor);
}

/* Sweep at headset cadence, once per stereo pair. Simulate in Halo
 * world space so turning the controller cannot steer a released object. */
static void spent_mag_step(real dt)
{
	real_vector3d step, normal;
	struct collision_result hit;
	if (spent_mag.asleep || global_current_collision_user_depth < 0 ||
		global_current_collision_user_depth >= MAXIMUM_COLLISION_USER_STACK_DEPTH) return;
	spent_mag.velocity.k -= (9.81f / METRES_PER_WORLD_UNIT) * dt;
	scale_vector3d(&spent_mag.velocity, dt, &step);
	global_current_collision_users[global_current_collision_user_depth++] = _collision_user_aim_assist;
	boolean contact = collision_test_vector(_collision_test_for_projectiles_flags,
		&spent_mag.pose.position, &step, stereo.aim_unit, &hit);
	--global_current_collision_user_depth;
	if (!contact)
	{
		point_from_line3d(&spent_mag.pose.position, &step, 1.f, &spent_mag.pose.position);
		return;
	}
	normal = hit.plane.n;
	if (!valid_real_point3d(&hit.point) || !valid_real_vector3d(&normal) || normalize3d(&normal) < .5f)
	{
		spent_mag.loose = FALSE;
		return;
	}
	real v = dot_product3d(&normal, &spent_mag.velocity);
	if (v > 0.f) { scale_vector3d(&normal, -1.f, &normal); v = -v; }
	point_from_line3d(&hit.point, &normal, .003f, &spent_mag.pose.position);
	real bounce = -v > .28f ? .32f : 0.f;
	real impulse = (.78f + bounce) * v;
	spent_mag.velocity.i = .78f * spent_mag.velocity.i - impulse * normal.i;
	spent_mag.velocity.j = .78f * spent_mag.velocity.j - impulse * normal.j;
	spent_mag.velocity.k = .78f * spent_mag.velocity.k - impulse * normal.k;
	spent_mag.asleep = normal.k > .7f && magnitude_squared3d(&spent_mag.velocity) < .0025f;
}

static void spent_mag_track(long weapon, long model, real_matrix4x3 const *pose)
{
	if (stereo.eye != 0 || !stereo.render_time) return;
	real dt = (real)((stereo.render_time - spent_mag.time) / 1.e9);
	if (spent_mag.weapon != weapon || spent_mag.model != model || dt < 0.f || dt > .15f)
		spent_mag.sampled = spent_mag.loose = FALSE;
	if (!dt && (spent_mag.sampled || spent_mag.loose)) return;
	spent_mag.time = stereo.render_time;
	if (stereo.reload_weapon == weapon && stereo.reload_ejected &&
		(!stereo.reload_spent_removed || stereo.discard_magazine))
	{
		boolean held = stereo.reload_spent_held;
		if (!stereo.discard_magazine)
		{
			real_vector3d v = {0};
			if (spent_mag.sampled && held == spent_mag.held && dt > .001f)
			{
				vector_from_points3d(&spent_mag.pose.position, &pose->position, &v);
				scale_vector3d(&v, 1.f / dt, &v);
				if (magnitude_squared3d(&v) > 16.f) v = (real_vector3d){0};
			}
			spent_mag.pose = *pose;
			spent_mag.weapon = weapon;
			spent_mag.model = model;
			spent_mag.velocity = v;
			spent_mag.held = held;
			spent_mag.sampled = TRUE;
			spent_mag.loose = FALSE;
			/* An outward flick only works after explicit ejection. */
			if (held || dot_product3d(&v, stereo.paired && weapon == stereo.pair_weapon ? &stereo.support_pose.up : &stereo.weapon_camera.up) > -1.5f / METRES_PER_WORLD_UNIT) return;
			stereo.reload_spent_removed = TRUE;
		}
		stereo.discard_magazine = FALSE;
		if (!spent_mag.sampled) return;
		spent_mag.born = stereo.render_time;
		spent_mag.asleep = spent_mag.sampled = FALSE;
		spent_mag.loose = TRUE;
	}
	else spent_mag.sampled = FALSE;
	if (stereo.render_time - spent_mag.born > 5000000000LL) spent_mag.loose = FALSE;
	while (spent_mag.loose && dt > 0.f)
	{
		real step = MIN(dt, 1.f / 90.f);
		spent_mag_step(step);
		dt -= step;
	}
}

/* GoatH1 vr_reload_weapon_nodes: move only the magazine's model subtree.
   The native weapon and its animation graph keep their original transforms. */
void vr_render_reload_magazine(long weapon, long model_index, real_matrix4x3 *nodes)
{
	static char const *const names[] = { "magazine", "clip", "tubes", "ammo" };
	struct model const *model;
	short index, root;

	if (!vr_render_hands_tracked() || !config_boolean("vr.manual_reload"))
		return;
	model = model_definition_get(model_index);
	if (!model || model->nodes.count <= 1 || model->nodes.count > MAXIMUM_NODES_PER_MODEL)
		return;
	if (stereo.reload_magazine_model != model_index || stereo.reload_magazine_weapon != weapon)
	{
		short name;
		stereo.reload_magazine_model = model_index;
		stereo.reload_magazine_weapon = weapon;
		stereo.reload_magazine_node = NONE;
		for (name = 0; name < NUMBEROF(names) && stereo.reload_magazine_node == NONE; name++)
		{
			index = hand_node_find(model, names[name]);
			if (index > 0)
				stereo.reload_magazine_node = index;
		}
		static char const *const parts[] = { "ophandle", "charging handle", "charging_handle", "slide", "bolt" };
		stereo.rack_node = NONE;
		for (short part = 0; part < NUMBEROF(parts); ++part)
		{
			short action = hand_node_find(model, parts[part]);
			if (action <= 0 || (stereo.reload_magazine_node > 0 &&
				(hand_node_descends(model, stereo.reload_magazine_node, action) ||
				 hand_node_descends(model, action, stereo.reload_magazine_node)))) continue;
			stereo.rack_node = action;
			break;
		}
	}
	root = stereo.reload_magazine_node;
	boolean sidearm = stereo.paired && weapon == stereo.pair_weapon;
	if (stereo.eye == 0 && root > 0 && (sidearm || !stereo.reload_well_valid || stereo.reload_well_weapon != weapon))
		vr_render_reload_well(0, weapon, &nodes[root].position);
	if (stereo.rack_wait && stereo.reload_weapon == weapon && stereo.rack_node > 0)
	{
		short action = stereo.rack_node;
		reload_action_anchor(weapon, &nodes[action].position);
		if (stereo.rack_gripped && stereo.rack_travel > 0.f)
			for (index = 1; index < model->nodes.count; ++index)
				if (hand_node_descends(model, index, action))
					point_from_line3d(&nodes[index].position, sidearm ? &stereo.support_pose.forward : &stereo.weapon_camera.forward,
						-stereo.rack_travel / METRES_PER_WORLD_UNIT, &nodes[index].position);
	}
	if (root == NONE) return;
	if (stereo.eye == 0 && stereo.reload_well_valid && stereo.reload_well_weapon == weapon)
	{
		real_vector3d centre;
		stereo.magazine_offset = (real_vector3d){0};
		if (reload_local_point(&nodes[root].position, &centre))
			subtract_vectors3d(&centre, &stereo.reload_well, &stereo.magazine_offset);
	}
	if (stereo.reload_weapon != weapon || !stereo.reload_ejected)
	{
		spent_mag_track(weapon, model_index, &nodes[root]);
		return;
	}
	if ((stereo.reload_spent_held || stereo.reload_held) && (sidearm ? stereo.free_pose_valid : stereo.support_pose_valid))
	{
		real_matrix4x3 placement = sidearm ? stereo.reload_free_pose : stereo.support_pose, inverse, move;

		if (!sidearm && stereo.weapon_mirrored)
			negate_vector3d(&placement.left, &placement.left);
		point_from_line3d(&placement.position, &placement.forward, .08f / METRES_PER_WORLD_UNIT,
			&placement.position);
		matrix4x3_inverse(&nodes[root], &inverse);
		matrix4x3_multiply(&placement, &inverse, &move);
		for (index = root; index < model->nodes.count; index++)
			if (hand_node_descends(model, index, root))
				matrix4x3_multiply(&move, &nodes[index], &nodes[index]);
	}
	else
	{
		for (index = root; index < model->nodes.count; index++)
		{
			if (hand_node_descends(model, index, root))
			{
				if (stereo.reload_spent_removed)
					nodes[index].scale = 0.f;
				else
					point_from_line3d(&nodes[index].position, sidearm ? &stereo.support_pose.up : &stereo.weapon_camera.up,
						-.04f / METRES_PER_WORLD_UNIT, &nodes[index].position);
			}
		}
	}
	spent_mag_track(weapon, model_index, &nodes[root]);
	if (stereo.reload_spent_removed && !stereo.reload_held)
		for (index = root; index < model->nodes.count; index++)
			if (hand_node_descends(model, index, root)) nodes[index].scale = 0.f;
}

/* Called after submitting the weapon. Restore only the magazine mesh
 * from the unmodified animation matrices for a separate world-depth draw. */
boolean vr_render_loose_magazine_active(long weapon, long model_index)
{
	return spent_mag.loose && vr_render_hands_tracked() && spent_mag.weapon == weapon &&
		spent_mag.model == model_index && config_boolean("vr.manual_reload");
}

boolean vr_render_loose_magazine(long weapon, long model_index, real_matrix4x3 *nodes)
{
	short root = stereo.reload_magazine_node;
	if (root <= 0 || !vr_render_loose_magazine_active(weapon, model_index)) return FALSE;
	struct model const *model = model_definition_get(model_index);
	if (root >= model->nodes.count || nodes[root].scale <= .001f) return FALSE;
	real_matrix4x3 inverse, move;
	matrix4x3_inverse(&nodes[root], &inverse);
	matrix4x3_multiply(&spent_mag.pose, &inverse, &move);
	for (short i = 0; i < model->nodes.count; ++i)
	{
		if (hand_node_descends(model, i, root)) matrix4x3_multiply(&move, &nodes[i], &nodes[i]);
		else
		{
			nodes[i] = spent_mag.pose;
			nodes[i].scale = 0.f;
		}
	}
	return TRUE;
}

static boolean tracked_magazine_ready(long weapon)
{
	/* Simulation runs between eye passes, when stereo.active is false.
	 * Use the input and rendered-well tick stamps for freshness. */
	if (weapon == NONE || stereo.reload_weapon != weapon ||
		!stereo.aim_synced || !stereo.reload_well_valid ||
		(stereo.paired && (weapon != stereo.pair_weapon || !vr_render_stowed(stereo.pair_unit))) ||
		(!stereo.reload_pending && (stereo.reload_magazine_weapon != weapon || stereo.reload_magazine_node == NONE)) ||
		stereo.reload_well_weapon != weapon || stereo.reload_well_hand != stereo.reload_hand ||
		!config_boolean("vr.manual_reload"))
		return FALSE;
	unsigned long now = (unsigned long)game_time_get();
	return now - (unsigned long)stereo.reload_tick <= VR_MAGAZINE_TRACKING_TICKS &&
		now - (unsigned long)stereo.reload_well_tick <= 4;
}

boolean vr_render_manual_reload_ready(long weapon)
{
	/* Instant physical transfers remain strictly offline. */
	return game_connection() == _game_connection_local && tracked_magazine_ready(weapon);
}

boolean vr_render_defer_auto_reload(long weapon)
{
	if (game_connection() == _game_connection_local) return tracked_magazine_ready(weapon);
	if (!network_coop_active()) return FALSE;
	if (game_connection() == _game_connection_network_client)
		return host_rules_vr_manual() && tracked_magazine_ready(weapon);
	if (game_connection() != _game_connection_network_server) return FALSE;
	if (tracked_magazine_ready(weapon)) return TRUE;
	struct weapon_datum const *w = weapon_try_and_get(weapon);
	if (!w) return FALSE;
	/* A drawn second weapon remains attached to inventory. Verify the
	 * owner, selected primary and slot without consuming trigger input. */
	long owner = w->object.parent_object_index;
	if (owner == NONE) owner = vr_render_pair_owner(weapon, NULL, NULL);
	return owner != NONE && network_vr_manual_reload(owner, weapon);
}

boolean vr_render_physical_reload(long weapon)
{
	return stereo.reload_pending && !stereo.rack_wait && stereo.reload_weapon == weapon &&
		(unsigned long)game_time_get() - (unsigned long)stereo.reload_press_tick <= 15;
}

boolean vr_render_take_physical_reload(long weapon)
{
	if (!vr_render_physical_reload(weapon) || !vr_render_manual_reload_ready(weapon))
		return FALSE;
	controller_reload_reset();
	return TRUE;
}

boolean vr_render_reload_blocks_fire(void)
{
	return stereo.reload_ejected || stereo.reload_pending;
}

void vr_render_weapon_draw_begin(void)
{
	xgpu_openxr_mirrored_draws(stereo.active && stereo.eye != NONE &&
		stereo.weapon_camera_valid && stereo.weapon_mirrored);
}

void vr_render_weapon_draw_end(void)
{
	xgpu_openxr_mirrored_draws(FALSE);
}

boolean vr_render_eye_pass(void)
{
	return stereo.active && stereo.eye != NONE;
}

/* Bend the existing text and artwork together. Parameterize the cylinder
   by tan(angle/2), avoiding per-glyph trigonometry. Keep its outer edges
   within the fitted panel and leave overscan on the edge tangent. */
static void hud_bend_setup(float width, float height, float units, float convergence, float strength)
{
	float radius = .5f * width * units;
	float half = MIN(radius, 1.f);
	float k = half / (1.f + sqrtf(1.f + half * half));
	stereo.hud_centre[0] = .5f * width;
	stereo.hud_centre[1] = .5f * height;
	stereo.hud_inverse_width = 2.f / width;
	/* Full bend is the upper bound already reserved by hud_view_fit.
	   A shallower arc leaves the centre and both horizontal edges fixed. */
	stereo.hud_bend = k * k * (strength >= 0.f && strength <= 1.f ? strength : 1.f);
	stereo.hud_disparity = convergence / units;
}

boolean vr_render_hud_curved(void)
{
	return stereo.hud_drawing && stereo.hud_curved;
}

void vr_render_hud_vertex(float *x, float *y)
{
	float dx = *x - stereo.hud_centre[0];
	float dy = *y - stereo.hud_centre[1];
	float u = dx * stereo.hud_inverse_width;
	float q = stereo.hud_bend * MIN(u * u, 1.f);
	float inverse = 1.f / (1.f - q);
	float scale = (1.f - stereo.hud_bend) * inverse;
	float shift = stereo.eye ? -stereo.hud_disparity : stereo.hud_disparity;
	*x = stereo.hud_centre[0] + dx * scale + shift * (2.f * q * inverse);
	*y = stereo.hud_centre[1] + dy * scale * (1.f + q);
}

/* A world marker has already been projected for this eye. Scale around
 * its own anchor so the direction and true depth disparity survive. The
 * native arrow and distance digits share the same angular pixel size. */
static void waypoint_size(const float fov[2][4], real w, real h, real scale, float pixels[2][2])
{
	/* Use one angular pixel pitch for BOTH eyes, including asymmetric FOVs.
	 * Each axis has a different number of native pixels per tangent unit. */
	int eye;
	real pitch = 0.f;
	if (!(scale >= .25f && scale <= 1.f)) scale = .45f;
	for (eye = 0; eye < 2; ++eye)
	{
		pixels[eye][0] = w > 0.f ? (fov[eye][1] - fov[eye][0]) / w : 0.f;
		pixels[eye][1] = h > 0.f ? (fov[eye][2] - fov[eye][3]) / h : 0.f;
		real limit = MIN(pixels[eye][0], pixels[eye][1]);
		pitch = eye ? MIN(pitch, limit) : limit;
	}
	for (eye = 0; eye < 2; ++eye)
		for (int axis = 0; axis < 2; ++axis)
			pixels[eye][axis] = pixels[eye][axis] > 0.f ? scale * pitch / pixels[eye][axis] : 0.f;
}

static boolean waypoint_fit(real x, real y, real w, real h, float const pixels[2], float out[4])
{
	real sx = pixels[0], sy = pixels[1];
	if (!(w > 0.f && h > 0.f && sx > 0.f && sy > 0.f && isfinite(sx) && isfinite(sy))) return FALSE;
	out[0] = .5f * w / sx;
	out[1] = -.5f * h / sy;
	out[2] = (.5f * w - x) * (1.f / sx - 1.f);
	out[3] = (.5f * h - y) * (1.f / sy - 1.f);
	return TRUE;
}

void vr_render_waypoint_begin(real x, real y, real w, real h)
{
	if (!vr_render_eye_pass() || !stereo.hud_fit_valid) return;
	if (waypoint_fit(x, y, w, h, stereo.waypoint_pixels[stereo.eye], stereo.waypoint_transform))
		xgpu_openxr_hud_transform(stereo.waypoint_transform);
}

real vr_render_readout_size(void)
{
	return stereo.hud_drawing ? stereo.readout_size : 1.f;
}

void vr_render_hud_begin(void)
{
	stereo.hud_drawing = vr_render_eye_pass() && stereo.hud_fit_valid;
	if (stereo.hud_drawing)
		xgpu_openxr_hud_transform(stereo.hud_transform[stereo.eye]);
}

void vr_render_hud_end(void)
{
	stereo.hud_drawing = FALSE;
	if (vr_render_eye_pass() && stereo.hud_fit_valid)
		xgpu_openxr_hud_transform(NULL);
}

boolean vr_render_weapon_visible(void)
{
	return !stereo.cinematic && (!vr_render_eye_pass() ||
		!stereo.weapon_tracking_required || stereo.weapon_camera_valid);
}

boolean vr_render_weapon_camera(struct render_camera *camera)
{
	if (!camera || !vr_render_eye_pass() || !stereo.weapon_camera_valid)
		return FALSE;
	camera->position = stereo.weapon_camera.position;
	camera->forward = stereo.weapon_camera.forward;
	camera->up = stereo.weapon_camera.up;
	return TRUE;
}

/* Comfort depth limits binocular convergence, not what the gun hits. */
static real reticle_projection_range(real range, real depth)
{
	return depth >= 1.f && depth <= 100.f ? MIN(range, depth / METRES_PER_WORLD_UNIT) : range;
}

static boolean reticle_target(long unit_index, long weapon_index, real depth)
{
	real_point3d origin;
	real_vector3d direction, ray;
	struct collision_result collision;
	struct weapon_datum *weapon;
	boolean hit;

	if (global_current_collision_user_depth <= 0 ||
		global_current_collision_user_depth >= MAXIMUM_COLLISION_USER_STACK_DEPTH)
		return FALSE;
	if (weapon_index != NONE)
	{
		weapon = weapon_try_and_get(weapon_index);
		if (!weapon || weapon->object.parent_object_index != unit_index ||
			!weapon_get_projectile_ray(weapon_index, 0, &origin, &direction))
			return FALSE;
	}
	else
		director_camera_deterministic(unit_index, &origin, &direction);
	if (!valid_real_point3d(&origin) || !valid_real_vector3d(&direction) || normalize3d(&direction) <= 0.f)
		return FALSE;
	real range = 100.f;
	scale_vector3d(&direction, range, &ray);
	global_current_collision_users[global_current_collision_user_depth++] = _collision_user_aim_assist;
	hit = collision_test_vector(_collision_test_for_projectiles_flags, &origin, &ray,
		object_get_ultimate_parent(unit_index), &collision);
	--global_current_collision_user_depth;
	stereo.reticle_tint = 0;
	if (hit && collision.type == _collision_result_object && collision.object_index != NONE)
	{
		struct unit_datum const *target = object_try_and_get_and_verify_type(collision.object_index, _object_mask_unit);
		if (target && !TEST_FLAG(target->object.damage_flags, _object_dead_bit) &&
			!TEST_FLAG(target->object.flags, _object_invisible_bit) && target->unit.active_camouflage < 1.f)
		{
			short own = unit_get(unit_index)->object.owner_team_index;
			short other = target->object.owner_team_index;
			if (own != NONE && other != NONE)
			{
				if (game_team_is_enemy(own, other)) stereo.reticle_tint = 0xff4646;
				else if (game_team_is_ally(own, other)) stereo.reticle_tint = 0x62ff85;
			}
		}
	}
	if (hit)
	{
		if (!valid_real_point3d(&collision.point)) return FALSE;
		range = distance3d(&origin, &collision.point);
	}
	stereo.reticle_range = range * METRES_PER_WORLD_UNIT;
	point_from_line3d(&origin, &direction, reticle_projection_range(range, depth), &stereo.reticle_target);
	return valid_real_point3d(&stereo.reticle_target);
}

real vr_render_body_ceiling(void)
{
	return MIN(stereo.windows[0].render_camera.position.z, stereo.windows[2].render_camera.position.z)
		- .25f / METRES_PER_WORLD_UNIT;
}

/* A shared horizontal head frame stays defined even looking straight down.
 * Only transform the local render copy, retaining the animated floor height. */
boolean vr_render_leg_frame(long unit_index, real_point3d const *waist, real_vector3d const *body,
	real_point3d const *left_hip, real_point3d const *right_hip, real_point3d const *neck, real_matrix4x3 *transform)
{
	struct render_camera const *a = &stereo.windows[0].render_camera;
	struct render_camera const *b = &stereo.windows[2].render_camera;
	real_vector3d left, right, facing, source = *body;
	real_point3d pivot, centre = *waist;
	if (!vr_render_eye_pass())
		return FALSE;
	/* The animated pelvis can yaw relative to the collision body. Derive its
	 * horizontal axis from the posed thigh sockets, keeping gait and floor Z. */
	if (left_hip && right_hip && valid_real_point3d(left_hip) && valid_real_point3d(right_hip))
	{
		real_vector3d hips = { left_hip->y - right_hip->y, right_hip->x - left_hip->x, 0.f };
		if (normalize3d(&hips) > .001f && dot_product3d(&hips, body) > 0.f)
		{
			source = hips;
			centre.x = .5f * (left_hip->x + right_hip->x);
			centre.y = .5f * (left_hip->y + right_hip->y);
		}
	}
	cross_product3d(&a->up, &a->forward, &left);
	cross_product3d(&b->up, &b->forward, &right);
	facing.i = left.j + right.j;
	facing.j = -left.i - right.i;
	facing.k = source.k = 0.f;
	if (!normalize3d(&facing) || !normalize3d(&source))
		return FALSE;
	matrix4x3_rotation_from_axis_and_angle(transform, global_up3d,
		source.i * facing.j - source.j * facing.i, dot_product3d(&source, &facing));
	matrix4x3_transform_point(transform, &centre, &pivot);
	/* Place the visor in front of the animated neck, rather than
	 * directly over the hips of a forward-leaning combat stance. Retain
	 * gait, scale and floor height. Looking down rotates the eyes forward
	 * about the same neck pivot used for physical crouch recognition. */
	real scale = vr_render_avatar_scale(unit_index);
	real set_back = .04f * scale;
	if (neck && valid_real_point3d(neck))
	{
		real lean = (neck->x - centre.x) * source.i + (neck->y - centre.y) * source.j;
		set_back += PIN(lean, 0.f, .12f * scale);
	}
	real down = PIN(-.5f * (a->forward.k + b->forward.k), 0.f, 1.f);
	set_back += down * .10f * scale / METRES_PER_WORLD_UNIT;
	transform->position.x = (a->position.x + b->position.x) * .5f - set_back * facing.i - pivot.x;
	transform->position.y = (a->position.y + b->position.y) * .5f - set_back * facing.j - pivot.y;
	return TRUE;
}

real vr_render_reticle_aspect(void)
{
	real width, height;
	if (!vr_render_eye_pass() || !stereo.reticle_scoped || !stereo.reticle_visible)
		return 1.f;
	width = stereo.bounds[stereo.eye].x1 - stereo.bounds[stereo.eye].x0;
	height = stereo.bounds[stereo.eye].y1 - stereo.bounds[stereo.eye].y0;
	return isfinite(width) && isfinite(height) && width > .001f && height > .001f ? height / width : 1.f;
}

static real reticle_distance_scale(real metres)
{
	return .30f + .70f / sqrtf(1.f + .25f * metres);
}

void vr_render_reticle_begin(short local_player_index, long weapon_index,
	struct render_camera const *camera, struct render_frustum const *frustum)
{
	long player_index;
	struct player_datum *player;
	struct unit_datum *unit;
	real_point2d screen;

	stereo.reticle_scoped = stereo.reticle_visible = FALSE;
	if (!vr_render_eye_pass() || local_player_index != 0 || !camera || !frustum ||
		cinematic_in_progress() || director_get_perspective(0) != _director_perspective_first_person ||
		player_control_get_zoom_level(0) != NONE)
		return;
	player_index = local_player_get_player_index(0);
	player = player_index != NONE ? player_try_and_get(player_index) : NULL;
	unit = player ? (struct unit_datum *)object_try_and_get_and_verify_type(player->unit_index, _object_mask_biped) : NULL;
	if (!unit || unit->unit.player_index != player_index || unit->object.parent_object_index != NONE ||
		TEST_FLAG(unit->object.damage_flags, _object_dead_bit))
		return;
	stereo.reticle_scoped = TRUE;
	if (!stereo.reticle_checked || stereo.reticle_unit != player->unit_index || stereo.reticle_weapon != weapon_index)
	{
		/* Share settings and hit test across the stereo pair. Projection
		   below remains per eye, including asymmetric view frusta. */
		real depth = (real)config_real("vr.reticle_distance");
		stereo.reticle_unit = player->unit_index;
		stereo.reticle_weapon = weapon_index;
		stereo.reticle_valid = depth >= 0.f && reticle_target(player->unit_index, weapon_index, depth);
		if (stereo.reticle_valid)
		{
			stereo.reticle_scale = (real)config_real("vr.reticle_scale");
			if (!(stereo.reticle_scale >= .25f && stereo.reticle_scale <= 2.f))
				stereo.reticle_scale = .5f;
			/* The same ray and angular scale for both eyes. Preserve the
			 * chosen close-range size and a readable long-range minimum. */
			stereo.reticle_scale *= reticle_distance_scale(stereo.reticle_range);
		}
		stereo.reticle_checked = TRUE;
	}
	if (!stereo.reticle_valid || !render_camera_world_to_screen(camera, frustum, &stereo.reticle_target, &screen))
		return;
	stereo.reticle_offset.x = screen.x - (real)((camera->window_bounds.x0 + camera->window_bounds.x1) / 2);
	stereo.reticle_offset.y = screen.y - (real)((camera->window_bounds.y0 + camera->window_bounds.y1) / 2);
	stereo.reticle_visible = TRUE;
}

boolean vr_render_reticle_place(real_point2d *point, real *reticle_scale)
{
	if (!stereo.reticle_scoped)
		return TRUE;
	if (!stereo.reticle_visible)
		return FALSE;
	point->x = PIN(point->x + stereo.reticle_offset.x, SHORT_MIN, SHORT_MAX);
	point->y = PIN(point->y + stereo.reticle_offset.y, SHORT_MIN, SHORT_MAX);
	/* Headset projection already places the world; flat FOV scaling would
	   move the projected reticle a second time about the HUD's centre. */
	*reticle_scale = stereo.reticle_scale;
	return TRUE;
}

void vr_render_reticle_pivot(real *x, real *y)
{
	if (stereo.reticle_scoped && stereo.reticle_visible)
	{
		*x += stereo.reticle_offset.x;
		*y += stereo.reticle_offset.y;
	}
}

unsigned long vr_render_reticle_color(unsigned long color)
{
	if (!stereo.reticle_scoped || !stereo.reticle_visible || !stereo.reticle_tint)
		return color;
	return (color & 0xff000000UL) | stereo.reticle_tint;
}

void vr_render_reticle_end(void)
{
	stereo.reticle_scoped = FALSE;
}

/* OpenH1/goath1 6a9a51f56e vr_seat.c (AGPL-3.0-or-later): follow
 * the animated rider's head during entry, then retain its vehicle-local
 * position. Never alter the seat tag, aiming camera or replicated pose. */
boolean vr_render_vehicle_head(long unit_index, real_point3d *head)
{
	struct unit_datum *unit;
	struct object_marker marker;
	if (!vr_openxr_running() || unit_index == NONE)
		return FALSE;
	unit = object_try_and_get_and_verify_type(unit_index, _object_mask_biped);
	if (!unit || unit->object.parent_object_index == NONE || unit->unit.parent_seat_index == NONE ||
		TEST_FLAG(unit->object.damage_flags, _object_dead_bit) ||
		!object_try_and_get_and_verify_type(unit->object.parent_object_index, _object_mask_vehicle) ||
		object_get_marker_by_name(unit_index, "head", &marker, 1) != 1 ||
		!valid_real_point3d(&marker.matrix.position))
		return FALSE;
	if (head) *head = marker.matrix.position;
	return TRUE;
}

static void seat_camera(long index, real_point3d *head, struct vr_openxr_frame *frame)
{
	static long rider = NONE, parent;
	static short slot;
	static real_point3d anchor;
	static float neutral[3];
	static unsigned int reference;
	static boolean entering;
	struct unit_datum *unit;
	struct object_datum *vehicle;
	real_matrix4x3 pose;
	short axis, eye;
	if (index == NONE)
	{
		rider = NONE;
		return;
	}
	unit = unit_get(index);
	vehicle = object_get(unit->object.parent_object_index);
	matrix4x3_from_point_and_vectors(&pose, &vehicle->object.position, &vehicle->object.forward, &vehicle->object.up);
	if (rider != index || parent != unit->object.parent_object_index ||
		slot != unit->unit.parent_seat_index || reference != frame->reference_serial)
	{
		rider = index;
		parent = unit->object.parent_object_index;
		slot = unit->unit.parent_seat_index;
		reference = frame->reference_serial;
		for (axis = 0; axis < 3; ++axis)
			neutral[axis] = .5f * (frame->eye[0].position[axis] + frame->eye[1].position[axis]);
		matrix4x3_inverse_transform_point(&pose, head, &anchor);
	}
	if (entering || unit->unit.animation.state == _unit_state_entering_seat ||
		unit->unit.animation.state == _unit_state_exiting_seat)
		matrix4x3_inverse_transform_point(&pose, head, &anchor);
	else
		matrix4x3_transform_point(&pose, &anchor, head);
	entering = unit->unit.animation.state == _unit_state_entering_seat;
	/* Enter at visor height regardless of standing/seated calibration.
	 * Preserve IPD and all physical leaning after boarding. */
	for (eye = 0; eye < 2; ++eye)
		for (axis = 0; axis < 3; ++axis)
			frame->eye[eye].position[axis] += stereo.origin[axis] - neutral[axis];
}

/* Snapshot once for the stereo pair. Direction-only aiming has a
 * cosmetic hand position, so project the native scope on the shot ray. */
static real scope_layout(short zoom, boolean *use_lens)
{
	*use_lens = FALSE;
	if (zoom == NONE || !config_boolean("vr.scope_window")) return 0.f;
	int mode = vr_openxr_controller_mode();
	*use_lens = mode == _vr_hand_aim && config_boolean("vr.tracked_scope");
	real scale = mode == _vr_direction_aim ? (real)config_real("vr.direction_scope_size") : 0.f;
	if (!(scale >= .75f && scale <= 1.5f)) scale = (real)config_real("vr.scope_size");
	return scale >= .75f && scale <= 1.5f ? scale : 1.f;
}

/* OpenH1 6a9a51f56e vr_scope.c smart-link concept. Render the native
 * camera once before both eyes; leave their OpenXR projections intact.
 * Position the inset on the native aim ray in each asymmetric eye. */
static boolean scope_rect(real_vector3d const *aim, real_vector3d const *forward, real_vector3d const *up,
	float const fov[4], real aspect, real convergence, real width, float rect[4])
{
	real_vector3d right;
	real z = dot_product3d(aim, forward);
	real l = fov[0], r = fov[1], t = fov[2], b = fov[3];
	if (!(z > .1f && r > l && t > b && aspect > 0.f)) return FALSE;
	cross_product3d(forward, up, &right);
	rect[2] = width / (r-l);
	rect[3] = width / (aspect*(t-b));
	rect[0] = (dot_product3d(aim, &right)/z+convergence-l)/(r-l) - .5f*rect[2];
	rect[1] = (t-dot_product3d(aim, up)/z)/(t-b) - .5f*rect[3];
	return rect[0] >= 0.f && rect[1] >= 0.f && rect[0]+rect[2] <= 1.f && rect[1]+rect[3] <= 1.f;
}

/* Tracked placement keeps the native zoom camera and hit ray. These
   initial offsets are relative to the controller aim pose, in metres. */
static void scope_lens_position(char const *name, real_point3d const *hand, real_vector3d const *forward,
	real_vector3d const *up, boolean mirrored, real_point3d *lens)
{
	real advance = .08f, height = .085f, lateral = 0.f;
	real_vector3d right;
	static const char *const keys[3][3] = {
		{ "vr.pistol_forward", "vr.pistol_up", "vr.pistol_right" },
		{ "vr.sniper_forward", "vr.sniper_up", "vr.sniper_right" },
		{ "vr.rocket_forward", "vr.rocket_up", "vr.rocket_right" }
	};
	int gun = NONE;
	if (strstr(name, "pistol")) { gun = 0; advance = .04f; height = .065f; }
	else if (strstr(name, "sniper")) { gun = 1; advance = .10f; height = .115f; }
	else if (strstr(name, "rocket")) { gun = 2; advance = .12f; lateral = -.08f; }
	if (gun != NONE)
	{
		real *axes[] = { &advance, &height, &lateral };
		for (int i = 0; i < 3; ++i)
		{
			real cm = (real)config_real(keys[gun][i]);
			if (cm >= -10.f && cm <= 10.f) *axes[i] += .01f * cm;
		}
	}
	if (mirrored) lateral = -lateral;
	cross_product3d(forward, up, &right);
	point_from_line3d(hand, forward, advance / METRES_PER_WORLD_UNIT, lens);
	point_from_line3d(lens, up, height / METRES_PER_WORLD_UNIT, lens);
	point_from_line3d(lens, &right, lateral / METRES_PER_WORLD_UNIT, lens);
}

static boolean tracked_scope_rect(real_point3d const *lens, struct render_camera const *view,
	float const fov[4], real aspect, real scale, float rect[4])
{
	real_vector3d ray;
	vector_from_points3d(&view->position, lens, &ray);
	real depth = dot_product3d(&ray, &view->forward) * METRES_PER_WORLD_UNIT;
	if (!(depth >= .20f && depth <= 1.5f) || !(normalize3d(&ray) > 0.f)) return FALSE;
	/* The physical eyes already supply disparity. */
	return scope_rect(&ray, &view->forward, &view->up, fov, aspect, 0.f, .16f * scale / depth, rect);
}

static boolean tracked_scope_lens(real_point3d *lens)
{
	if (!stereo.weapon_camera_valid || !stereo.weapon_tracking_required || !stereo.aim_synced) return FALSE;
	struct unit_datum *unit = (struct unit_datum *)object_try_and_get_and_verify_type(stereo.aim_unit, _object_mask_biped);
	if (!unit || !VALID_INDEX(unit->unit.current_weapon_index, MAXIMUM_WEAPONS_PER_UNIT)) return FALSE;
	struct object_datum *weapon = object_try_and_get_and_verify_type(
		unit->unit.weapon_object_indices[unit->unit.current_weapon_index], _object_mask_weapon);
	if (!weapon || weapon->object.parent_object_index != stereo.aim_unit) return FALSE;
	char const *name = tag_get_name(weapon->definition_index);
	if (!name) return FALSE;
	scope_lens_position(name, &stereo.scope_hand, &stereo.weapon_camera.forward,
		&stereo.weapon_camera.up, stereo.weapon_mirrored, lens);
	return valid_real_point3d(lens);
}

struct render_window *vr_render_scope_window(struct render_window *windows)
{
	return stereo.active && stereo.inset && windows == stereo.windows ? &stereo.scope : NULL;
}

/* The optional native zoom pass precedes the two tracked eye passes. */
boolean vr_render_scope_pass(void)
{
	return stereo.active && stereo.inset && stereo.eye == NONE;
}

boolean vr_render_readouts(boolean sight)
{
	if (vr_render_scope_pass()) return sight && stereo.readouts;
	return !vr_render_eye_pass() || (stereo.readouts && !(sight && stereo.inset));
}

short vr_render_prepare(struct render_window *windows, short count, struct render_window **prepared)
{
	struct vr_openxr_frame frame;
	struct render_camera base;
	long rider = NONE;
	short eye;
	boolean cinematic = cinematic_in_progress();

	stereo.active = FALSE;
	stereo.cinematic = FALSE;
	stereo.listener_valid = FALSE;
	stereo.weapon_camera_valid = FALSE;
	stereo.reticle_checked = stereo.reticle_scoped = FALSE;
	stereo.eye = NONE;
	boolean height_armed = stereo.height_armed;
	stereo.height_armed = FALSE;
	*prepared = windows;
	if (!xgpu_openxr_frame_begin(&frame, cinematic))
	{
		stereo.snap_armed = FALSE;
		controller_support_reset();
		return count;
	}
	stereo.cinematic = cinematic;
	stereo.render_time = frame.sample_time;
	if (!frame.focused || !frame.hand[0].grip.valid || !frame.hand[1].grip.valid)
		controller_support_reset();
	if (!frame.focused)
		stereo.snap_armed = FALSE;
	/* A single local 3D view and its existing console/interface view. Keep
	   split-screen and screenshot paths intact; never submit half an eye pair. */
	if (!frame.should_render || count != 2 || windows[0].console_window || !windows[1].console_window)
	{
		stereo.snap_armed = FALSE;
		controller_support_reset();
		return count;
	}
	if (stereo.aim_synced)
	{
		long player_index = windows[0].local_player_index != NONE ?
			local_player_get_player_index(windows[0].local_player_index) : NONE;
		struct player_datum *player = player_index != NONE ? player_try_and_get(player_index) : NULL;

		if (!player || player->unit_index != stereo.aim_unit)
		{
			stereo.aim_synced = FALSE;
			controller_support_reset();
		}
	}
	if (!stereo.origin_valid || stereo.reference_serial != frame.reference_serial)
	{
		height_armed = FALSE;
		recenter(&frame);
	}
	base = windows[0].render_camera;
	float fov[2][4], convergence = hud_convergence(&frame);
	float hud_size = (float)config_real("vr.hud_size");
	eye_tangents(&frame, fov);
	/* At the maximum bend the outermost disparity is sqrt(2) times the centre. */
	float bend = config_boolean("vr.curved_hud") ? (float)config_real("vr.hud_curvature") : 0.f;
	boolean curve = bend != 0.f;
	stereo.hud_fit_valid = hud_view_fit(fov, convergence, curve, base.viewport_bounds.x1 - base.viewport_bounds.x0,
		base.viewport_bounds.y1 - base.viewport_bounds.y0, hud_size, stereo.hud_transform);
	stereo.readout_size = (real)config_real("vr.readout_size");
	if (!(stereo.readout_size >= 1.f && stereo.readout_size <= 1.5f)) stereo.readout_size = 1.25f;
	waypoint_size(fov, base.viewport_bounds.x1 - base.viewport_bounds.x0,
		base.viewport_bounds.y1 - base.viewport_bounds.y0, (real)config_real("vr.waypoint_size"), stereo.waypoint_pixels);
	stereo.hud_curved = stereo.hud_fit_valid && curve;
	if (stereo.hud_curved)
		hud_bend_setup(base.viewport_bounds.x1 - base.viewport_bounds.x0,
			base.viewport_bounds.y1 - base.viewport_bounds.y0,
			(fov[0][1] - fov[0][0]) / (2.f * stereo.hud_transform[0][0]), convergence, bend);
	if (windows[0].local_player_index == 0)
	{
		if (!cinematic && director_get_perspective(0) == _director_perspective_first_person)
		{
			long index = local_player_get_player_index(0);
			struct player_datum *local = index != NONE ? player_try_and_get(index) : NULL;
			if (local && vr_render_vehicle_head(local->unit_index, &base.position))
				rider = local->unit_index;
			else if (local && local->unit_index != NONE)
			{
				stereo.height_armed = height_armed;
				sample_standing_height(local->unit_index, &frame);
				/* Do not subtract a tick's crouch from an interpolated camera.
				 * Reconstruct its native reference from the same biped sample
				 * as physical_crouch_lift. Both eyes and hands share it. */
				struct biped_datum const *biped = biped_try_and_get(local->unit_index);
				if (biped && stereo.floor_space && frame.floor_space &&
					frame.reference_serial == stereo.reference_serial &&
					(biped->biped.crouch <= 0.f || (stereo.crouch_from_head &&
						stereo.crouch_unit == local->unit_index)) &&
					biped->object.parent_object_index == NONE &&
					!TEST_FLAG(biped->object.damage_flags, _object_dead_bit) &&
					strcmp(config_string("vr.height"), "seated"))
				{
					struct biped_definition const *def = biped_definition_get(biped->definition_index);
					base.position.z = biped->object.position.z + def->biped.standing_camera_height -
						physical_crouch_lift(local->unit_index);
				}
				base.position.z += tracked_frame_lift(local->unit_index, &frame);
			}
		}
		prepare_weapon_camera(&base, &frame);
	}
	stereo.readouts = hud_size >= 0.f;
	boolean use_lens = FALSE;
	real scale = 0.f, aspect = 0.f;
	if (rider == NONE && windows[0].local_player_index == 0 && !cinematic &&
		director_get_perspective(0) == _director_perspective_first_person &&
		base.viewport_bounds.y1 > base.viewport_bounds.y0 && base.viewport_bounds.x1 > base.viewport_bounds.x0)
		scale = scope_layout(player_control_get_zoom_level(0), &use_lens);
	stereo.inset = scale > 0.f;
	if (stereo.inset)
	{
		stereo.scope = windows[0];
		aspect = (real)(base.viewport_bounds.x1-base.viewport_bounds.x0) /
			(base.viewport_bounds.y1-base.viewport_bounds.y0);
	}
	real_point3d lens;
	boolean tracked = use_lens && tracked_scope_lens(&lens);
	seat_camera(rider, &base.position, &frame);
	for (eye = 0; eye < 2; eye++)
	{
		stereo.windows[eye * 2] = windows[0];
		stereo.windows[eye * 2 + 1] = windows[1];
		eye_camera(&base, &frame, eye, fov[eye], windows[0].local_player_index == NONE,
			&stereo.windows[eye * 2].render_camera);
		stereo.windows[eye * 2].rasterizer_camera = stereo.windows[eye * 2].render_camera;
		if (stereo.inset)
		{
			struct render_camera const *view = &stereo.windows[eye * 2].render_camera;
			stereo.inset = tracked ? tracked_scope_rect(&lens, view, fov[eye], aspect, scale, stereo.scope_rect[eye]) :
				scope_rect(&base.forward, &view->forward, &view->up, fov[eye], aspect,
					eye ? -convergence : convergence, .60f * scale, stereo.scope_rect[eye]);
		}
	}
	stereo.active = TRUE;
	stereo.listener_valid = windows[0].local_player_index != NONE;
	stereo.listener_time = system_milliseconds();
	*prepared = stereo.windows;
	return 4;
}

static short window_number(struct render_window const *window)
{
	short index;

	if (stereo.active)
		for (index = 0; index < 4; index++)
			if (window == &stereo.windows[index])
				return index;
	return NONE;
}

boolean vr_render_window_begin(struct render_window *window, short *native_window_index)
{
	short index = window_number(window);

	if (index == NONE)
		return TRUE;
	/* Both eyes are the same local player, not invented split-screen slots.
	   Native dynamic geometry requires its index < main_get_window_count(). */
	*native_window_index = index & 1;
	if (!(index & 1))
		stereo.eye = xgpu_openxr_eye_begin(index / 2) ? index / 2 : NONE;
	return stereo.eye == index / 2;
}

void vr_render_window_end(struct render_window *window)
{
	short index = window_number(window);

	if (index != NONE && (index & 1))
	{
		if (stereo.inset && stereo.eye != NONE)
			xgpu_openxr_scope_draw(stereo.scope_rect[stereo.eye]);
		xgpu_openxr_eye_end();
		stereo.eye = NONE;
	}
}

void vr_render_finish(void)
{
	stereo.hud_drawing = FALSE;
	xgpu_openxr_eye_end();
	stereo.active = FALSE;
	stereo.eye = NONE;
	stereo.reticle_scoped = FALSE;
}

/* OpenH1's eye-to-head clearance, shared by audio positioning and obstruction.
   Also key the native tick/BSP so moving doors and changed geometry are retried. */
static boolean listener_head_clear(real_point3d const *eye, real_point3d const *head)
{
	real_vector3d eye_to_head;
	struct collision_result collision;
	long now = game_time_get();

	if (stereo.listener_path_valid && stereo.listener_path_tick == now &&
		stereo.listener_path_bsp == global_structure_bsp_index &&
		distance_squared3d(eye, &stereo.listener_path_eye) == 0.f &&
		distance_squared3d(head, &stereo.listener_path_head) == 0.f)
		return stereo.listener_path_clear;
	if (global_current_collision_user_depth <= 0 ||
		global_current_collision_user_depth >= MAXIMUM_COLLISION_USER_STACK_DEPTH)
		return FALSE;
	vector_from_points3d(eye, head, &eye_to_head);
	global_current_collision_users[global_current_collision_user_depth++] = _collision_user_sounds;
	stereo.listener_path_clear = magnitude_squared3d(&eye_to_head) == 0.f ||
		!collision_test_vector(FLAG(_collision_test_front_facing_surfaces_bit) | FLAG(_collision_test_structure_bit) |
			FLAG(_collision_test_objects_bit) | FLAG(_collision_test_objects_scenery_bit) |
			FLAG(_collision_test_objects_machines_bit), eye, &eye_to_head, NONE, &collision);
	--global_current_collision_user_depth;
	stereo.listener_path_valid = TRUE;
	stereo.listener_path_tick = now;
	stereo.listener_path_bsp = global_structure_bsp_index;
	stereo.listener_path_eye = *eye;
	stereo.listener_path_head = *head;
	return stereo.listener_path_clear;
}

boolean vr_render_listener(short local_player_index, struct observer_result const *base,
	struct observer_result *listener)
{
	struct render_camera const *left = &stereo.windows[0].render_camera;
	struct render_camera const *right = &stereo.windows[2].render_camera;
	real_vector3d side;

	if (!base || !listener || !stereo.listener_valid || !vr_openxr_running() ||
		local_player_index != stereo.windows[0].local_player_index ||
		system_milliseconds() - stereo.listener_time > 250)
		return FALSE;
	*listener = *base;
	listener->position.x = (left->position.x + right->position.x) * 0.5f;
	listener->position.y = (left->position.y + right->position.y) * 0.5f;
	listener->position.z = (left->position.z + right->position.z) * 0.5f;
	listener->forward.i = left->forward.i + right->forward.i;
	listener->forward.j = left->forward.j + right->forward.j;
	listener->forward.k = left->forward.k + right->forward.k;
	listener->up.i = left->up.i + right->up.i;
	listener->up.j = left->up.j + right->up.j;
	listener->up.k = left->up.k + right->up.k;
	if (magnitude_squared3d(&listener->forward) < _real_epsilon ||
		magnitude_squared3d(&listener->up) < _real_epsilon)
		return FALSE;
	normalize3d(&listener->forward);
	cross_product3d(&listener->up, &listener->forward, &side);
	if (magnitude_squared3d(&side) < _real_epsilon)
		return FALSE;
	normalize3d(&side);
	cross_product3d(&listener->forward, &side, &listener->up);
	normalize3d(&listener->up);
	/* Never pair the moved head with the body's old acoustic/underwater
	   location. Outside the loaded BSP, retain the native listener. */
	scenario_location_from_point(&listener->location, &listener->position);
	if (listener->location.cluster_index == NONE || base->location.cluster_index == NONE)
		return FALSE;
	if (!listener_head_clear(&base->position, &listener->position))
	{
		/* Retain head orientation, but do not hear from across a solid wall. */
		listener->position = base->position;
		listener->location = base->location;
	}
	return TRUE;
}

/* OpenH1's physical-right-stick hysteresis. Native look remains available
   when the XR stick is centered; a deflected stick owns snap-mode turning. */
static real controller_turn_delta(struct vr_openxr_frame const *frame, real native_delta)
{
	int hand = vr_openxr_turn_hand();
	real x = frame->hand[hand].stick[0];
	double degrees;
	if (hand != stereo.turn_hand) stereo.snap_armed = FALSE;
	stereo.turn_hand = hand;

	if (strcmp(config_string("vr.turn"), "snap"))
	{
		stereo.snap_armed = FALSE;
		/* Preserve native acceleration and elapsed time. Centered XR input
		 * must leave mouse or gamepad turning alone. */
		if (x >= -1.f && x <= 1.f && ABS(x) > .001f && native_delta != 0.f)
		{
			double speed = config_real("vr.smooth_turn_speed");
			if (speed >= .25 && speed <= 2.) return native_delta * (real)speed;
		}
		return native_delta;
	}
	if (!(x >= -1.f && x <= 1.f))
	{
		stereo.snap_armed = FALSE;
		return 0.f;
	}
	if (ABS(x) < 0.3f)
		stereo.snap_armed = TRUE;
	if (ABS(x) <= 0.001f)
		return native_delta;
	if (ABS(x) > 0.7f && stereo.snap_armed)
	{
		stereo.snap_armed = FALSE;
		degrees = config_real("vr.snap_turn_angle");
		if (!(degrees >= 1.0 && degrees <= 180.0))
			degrees = 30.0;
		return (real)(degrees * (_pi / 180.0)) * (x > 0.f ? -1.f : 1.f);
	}
	return 0.f;
}

/* Match tracked grip positions to native object geometry in Halo units. */
static void controller_grip_world_position(long unit_index, struct vr_openxr_frame const *frame, int side,
	real_point3d *position)
{
	real_vector3d forward = {cosine(stereo.body_yaw), sine(stereo.body_yaw), 0.f};
	real_vector3d left, up = *global_up3d, offset, facing;
	float translation[3];
	int axis;
	struct vr_openxr_pose const *grip = &frame->hand[side].grip;

	cross_product3d(&up, &forward, &left);
	director_camera_deterministic(unit_index, position, &facing);
	for (axis = 0; axis < 3; axis++) translation[axis] = grip->position[axis] - stereo.origin[axis];
	world_axes(translation, &forward, &left, &up, &offset);
	position->x += offset.i / METRES_PER_WORLD_UNIT;
	position->y += offset.j / METRES_PER_WORLD_UNIT;
	/* The eyes, controller and floor correction must use the same sample. */
	position->z += tracked_frame_lift(unit_index, frame) + offset.k / METRES_PER_WORLD_UNIT +
		controller_floor_delta(unit_index, frame, grip->position[1]);
}

static boolean controller_grenade_pose(long unit_index, struct vr_openxr_frame const *frame,
	real_point3d *position, real_vector3d *aim)
{
	static float const pointing[3] = {0.f, 0.f, -1.f};
	struct collision_result collision;
	real_vector3d forward, left, up = *global_up3d, offset, direction;
	real_point3d target;
	float rotated[3];
	int hand;
	boolean blocked;
	if (!stereo.aim_synced || stereo.aim_unit != unit_index || stereo.paired || stereo.support_held ||
		stereo.reload_held || stereo.reload_ejected ||
		!config_boolean("vr.grenade_hand") ||
		!frame->focused || !frame->should_render || frame->reference_serial != stereo.reference_serial ||
		global_current_collision_user_depth >= MAXIMUM_COLLISION_USER_STACK_DEPTH)
		return FALSE;
	hand = 1 - vr_openxr_weapon_hand();
	if (!frame->hand[hand].aim.valid || !frame->hand[hand].grip.valid) return FALSE;
	controller_grip_world_position(unit_index, frame, hand, &target);
	if (!valid_real_point3d(&target) || distance3d(position, &target) > 1.25f / METRES_PER_WORLD_UNIT)
		return FALSE;
	forward = (real_vector3d){cosine(stereo.body_yaw), sine(stereo.body_yaw), 0.f};
	cross_product3d(&up, &forward, &left);
	quaternion_rotate(frame->hand[hand].aim.orientation, pointing, rotated);
	world_axes(rotated, &forward, &left, &up, &direction);
	if (!valid_real_vector3d(&direction) || normalize3d(&direction) <= .0001f) return FALSE;
	vector_from_points3d(position, &target, &offset);
	global_current_collision_users[global_current_collision_user_depth++] = _collision_user_aim_assist;
	blocked = collision_test_vector(_collision_test_for_line_of_sight_flags, position, &offset,
		object_get_ultimate_parent(unit_index), &collision);
	--global_current_collision_user_depth;
	if (blocked) return FALSE;
	*position = target;
	*aim = direction;
	return TRUE;
}

/* Only a local game may move the release point. Remote games
 * always use Halo's native authoritative projectile and origin. */
boolean vr_render_throw(long unit_index, real_point3d *position, real_vector3d *aim)
{
	struct vr_openxr_frame frame;
	if (game_connection() != _game_connection_local || !stereo.aim_synced ||
		stereo.aim_unit != unit_index || !config_boolean("vr.grenade_hand") ||
		!vr_openxr_tracking_read(&frame) || !controller_grenade_pose(unit_index, &frame, position, aim))
		return FALSE;
	vr_openxr_haptic(1 - vr_openxr_weapon_hand(), .4f, .045f);
	return TRUE;
}

/* The world model may have a rotated and translated bind root. Use
 * the same transforms for the rendered gun and authoritative shot. */
void vr_render_mount_weapon(struct model const *model, real_matrix4x3 const *grip, real_matrix4x3 *nodes)
{
	real_matrix4x3 inverse, mount;
	model_get_node_matrices(model, nodes, NULL, NULL, NULL);
	matrix4x3_inverse(&nodes[0], &inverse);
	matrix4x3_multiply(grip, &inverse, &mount);
	for (short node = 0; node < model->nodes.count; ++node)
		matrix4x3_multiply(&mount, &nodes[node], &nodes[node]);
}

static boolean mounted_weapon_tip(long weapon, real_matrix4x3 const *grip, real_point3d *tip)
{
	long model_index = weapon_definition_get(weapon_get(weapon)->definition_index)->object.model.index;
	if (model_index == NONE) return FALSE;
	struct model const *model = model_definition_get(model_index);
	real_matrix4x3 nodes[MAXIMUM_NODES_PER_MODEL];
	struct object_marker markers[2];
	if (!model || model->nodes.count <= 0 || model->nodes.count > NUMBEROF(nodes)) return FALSE;
	vr_render_mount_weapon(model, grip, nodes);
	if (model_get_marker_by_name(model_index, "primary trigger", NULL, NULL,
		(short)model->nodes.count, nodes, FALSE, markers, NUMBEROF(markers)) != 1) return FALSE;
	*tip = markers[0].matrix.position;
	return TRUE;
}

static boolean tracked_muzzle_current(long weapon, long unit)
{
	return stereo.muzzle_valid && unit == stereo.muzzle_unit && weapon == stereo.muzzle_weapon &&
		stereo.aim_synced && stereo.aim_unit == unit && stereo.aim_hand == stereo.muzzle_hand &&
		stereo.reference_serial == stereo.muzzle_reference && stereo.weapon_camera_valid &&
		stereo.weapon_tracking_required && !stereo.cinematic && !vr_render_stowed(unit) &&
		(game_connection() != _game_connection_network_client || (network_coop_active() && host_rules_vr_muzzle())) &&
		(unsigned long)game_time_get() - (unsigned long)stereo.muzzle_tick <= 2;
}

/* Fit the world-model grip to the actual animated viewmodel muzzle.
 * Send a grip, never a proposed hit or projectile position. The host
 * independently resolves the same marker on its own weapon. */
static boolean primary_grip_sample(struct unit_datum const *unit, long weapon,
	real_point3d *position, real_vector3d *forward, real_vector3d *up)
{
	real_matrix4x3 grip;
	real_point3d tip, muzzle;
	real_vector3d adjustment;
	matrix4x3_from_point_and_vectors(&grip, position, &stereo.muzzle_aim, &stereo.muzzle_up);
	grip.scale = network_coop_avatar_scale(unit->unit.player_index);
	if (!mounted_weapon_tip(weapon, &grip, &tip)) return FALSE;
	point_from_line3d(&unit->object.position, &stereo.muzzle_offset, 1.f, &muzzle);
	vector_from_points3d(&tip, &muzzle, &adjustment);
	point_from_line3d(position, &adjustment, 1.f, position);
	*forward = grip.forward;
	*up = grip.up;
	return TRUE;
}

/* Same axes and metre conversion as the native local rig. Only the three
 * biped-relative transforms leave the machine, never the playspace origin. */
boolean vr_render_sample(long index, struct vr_player_pose *pose)
{
	struct vr_openxr_frame frame;
	if (index == NONE || !stereo.aim_synced || stereo.aim_unit != index || !stereo.origin_valid ||
		!vr_openxr_tracking_read(&frame) || !frame.focused || !frame.should_render ||
		frame.reference_serial != stereo.reference_serial || !frame.eye[0].valid || !frame.eye[1].valid ||
		!frame.hand[0].grip.valid || !frame.hand[1].grip.valid) return FALSE;
	struct unit_datum *unit = object_try_and_get_and_verify_type(index, _object_mask_biped);
	if (!unit || unit->object.parent_object_index != NONE) return FALSE;
	int main = vr_openxr_weapon_hand();
	pose->unit = index;
	pose->weapon = unit_inventory_get_weapon(index, unit->unit.current_weapon_index);
	pose->sidearm = NONE;
	pose->trigger = 0;
	pose->reserved = 0;
	pose->flags = (main ? 0 : VR_LEFT) | (vr_render_stowed(index) ? VR_STOWED : 0);
	if (game_connection() == _game_connection_network_client && !(pose->flags & VR_STOWED) &&
		vr_render_defer_auto_reload(pose->weapon))
		pose->flags |= VR_MANUAL;
	if (game_connection() == _game_connection_network_client && network_coop_active() &&
		config_boolean("vr.world_grip") && host_rules_vr_touch() && !stereo.support_held &&
		!stereo.reload_held && !stereo.reload_ejected && !stereo.reload_spent_held && !stereo.rack_wait && !stereo.reload_pending)
	{
		for (int side = 0; side < 2; ++side)
			if ((side == main ? pose->weapon == NONE || (pose->flags & VR_STOWED) : !stereo.paired) &&
				frame.hand[side].squeeze >= 0.f && frame.hand[side].squeeze <= .3f)
				pose->flags |= side ? VR_OPEN_RIGHT : VR_OPEN_LEFT;
	}
	/* Tracking may change between the input tick and pose publication.
	 * Grip fallback is visual only, never a substitute for a firing axis. */
	if (stereo.paired && stereo.pair_unit == index && stereo.pair_hand == 1 - main &&
		frame.hand[0].aim.valid && frame.hand[1].aim.valid && network_coop_active() && host_rules_vr_pair())
	{
		pose->sidearm = stereo.pair_weapon;
		if (!vr_render_reload_blocks_fire())
			pose->trigger = (byte)(PIN(stereo.pair_pressure, 0.f, 1.f) * 255.f);
		if (stereo.pair_reload) pose->flags |= VR_RELOAD;
		else if ((pose->flags & VR_STOWED) && game_connection() == _game_connection_network_client &&
			vr_render_defer_auto_reload(pose->sidearm))
			pose->flags |= VR_MANUAL;
	}
	real_vector3d body = {cosine(stereo.body_yaw), sine(stereo.body_yaw), 0.f}, left, up = *global_up3d;
	cross_product3d(&up, &body, &left);
	/* Publish the stabilized gun axis when braced. Read the filter without
	 * advancing it: the existing input tick owns all support state. */
	boolean braced = stereo.support_held && stereo.support_unit == index &&
		stereo.support_weapon == pose->weapon && pose->weapon != NONE && !stereo.paired &&
		stereo.support_hand == main && stereo.support_reference == frame.reference_serial &&
		frame.hand[main].aim.valid && !(pose->flags & VR_STOWED);
	real_vector3d gun_forward, gun_up;
	real_point3d gun;
	if (braced)
	{
		real_vector3d right;
		if (!controller_gun_axes(&frame, unit, main, &body, &left, &gun_forward, &gun_up, &right))
			return FALSE;
		controller_grip_world_position(index, &frame, main, &gun);
	}
	for (int j = 0; j < 3; ++j)
	{
		int hand = j - 1;
		real_point3d p;
		real_vector3d f, u, side, d;
		float axis[3], y[3];
		if (!j)
		{
			static float const front[3] = {0,0,-1}, top[3] = {0,1,0};
			float mid[3];
			director_camera_deterministic(index, &p, &f);
			for (int k=0; k<3; ++k)
				mid[k] = (frame.eye[0].position[k] + frame.eye[1].position[k])*.5f - stereo.origin[k];
			world_axes(mid, &body, &left, &up, &d);
			point_from_line3d(&p, &d, 1.f / METRES_PER_WORLD_UNIT, &p);
			p.z += tracked_frame_lift(index, &frame);
			quaternion_rotate(frame.eye[0].orientation, front, axis);
			quaternion_rotate(frame.eye[0].orientation, top, y);
			world_axes(axis, &body, &left, &up, &f);
			world_axes(y, &body, &left, &up, &u);
		}
		else if (braced && hand == main)
		{
			p = gun;
			f = gun_forward;
			u = gun_up;
		}
		else
		{
			controller_grip_world_position(index, &frame, hand, &p);
			if (braced && stereo.support_sidearm)
				sidearm_support_point(gun, &gun_forward, &gun_up, main, &p);
			controller_hand_axes(&frame.hand[hand], hand, hand == main ? pose->weapon != NONE && !(pose->flags & VR_STOWED) : pose->sidearm != NONE,
				&body, &left, &f, &u);
		}
		if (hand == main && game_connection() == _game_connection_network_client &&
			pose->weapon != NONE && frame.hand[hand].aim.valid &&
			tracked_muzzle_current(pose->weapon, index) &&
			primary_grip_sample(unit, pose->weapon, &p, &f, &u))
			pose->reserved = VR_MUZZLE_SAMPLE;
		vector_from_points3d(&unit->object.position, &p, &d);
		if (!valid_real_vector3d(&d) || magnitude_squared3d(&d) > 2.25f ||
			!valid_real_vector3d(&f) || !valid_real_vector3d(&u) || normalize3d(&f) <= .001f) return FALSE;
		cross_product3d(&u, &f, &side);
		if (normalize3d(&side) <= .001f) return FALSE;
		cross_product3d(&f, &side, &u);
		real offsets[] = {d.i,d.j,d.k}, forward[] = {f.i,f.j,f.k}, vertical[] = {u.i,u.j,u.k};
		for (int k=0; k<3; ++k)
		{
			pose->offset[j][k] = (short)(offsets[k]*1024.f);
			pose->forward[j][k] = (signed char)(forward[k]*127.f);
			pose->up[j][k] = (signed char)(vertical[k]*127.f);
		}
	}
	return TRUE;
}

static real_matrix4x3 avatar_joint(struct vr_player_pose const *pose, int j, real_point3d feet)
{
	real_matrix4x3 joint;
	joint.scale = 1.f;
	joint.position = (real_point3d){feet.x + pose->offset[j][0]/1024.f,
		feet.y + pose->offset[j][1]/1024.f, feet.z + pose->offset[j][2]/1024.f};
	joint.forward = (real_vector3d){pose->forward[j][0],pose->forward[j][1],pose->forward[j][2]};
	joint.up = (real_vector3d){pose->up[j][0],pose->up[j][1],pose->up[j][2]};
	normalize3d(&joint.forward);
	cross_product3d(&joint.up, &joint.forward, &joint.left);
	normalize3d(&joint.left);
	cross_product3d(&joint.forward, &joint.left, &joint.up);
	return joint;
}

void vr_render_avatar(struct vr_player_pose const *pose, long model_index,
	real_matrix4x3 *nodes, long count, real_point3d feet, boolean weapon)
{
	if (model_index == NONE) return;
	struct model const *model = model_definition_get(model_index);
	if (!model || model->nodes.count != count) return;
	real_matrix4x3 rest[MAXIMUM_NODES_PER_MODEL];
	if (!weapon) model_get_node_matrices(model, rest, NULL, NULL, NULL);
	real_matrix4x3 view = avatar_joint(pose, 0, feet);
	int main = pose->flags & VR_LEFT ? 1 : 2;
	for (int j = 0; j < 3; ++j)
	{
		if (weapon && j != main) continue;
		short node = weapon ? 0 : hand_node_find(model,
			j == 0 ? "bip01 head" : j == 1 ? "bip01 l hand" : "bip01 r hand");
		if (!VALID_INDEX(node, count)) continue;
		real_matrix4x3 grip = avatar_joint(pose, j, feet), target, inverse, move;
		real_point3d old = nodes[node].position;
		if (weapon) target = grip;
		else matrix4x3_multiply(&grip, &rest[node], &target);
		target.position = grip.position;
		target.scale = nodes[node].scale;
		if (!weapon && !j)
		{
			/* The node is at the neck. Limit the lean to keep the helmet
			 * connected, leaving physical crouching to native animation. */
			real_vector3d delta;
			point_from_line3d(&target.position, &view.forward, -.09f / METRES_PER_WORLD_UNIT, &target.position);
			target.position.z -= .1f / METRES_PER_WORLD_UNIT;
			vector_from_points3d(&old, &target.position, &delta);
			if (normalize3d(&delta) > .08f) point_from_line3d(&old, &delta, .08f, &target.position);
		}
		else if (!weapon)
		{
			short elbow = TAG_BLOCK_GET_ELEMENT(&model->nodes, node, struct model_node)->parent_node_index;
			if (!VALID_INDEX(elbow, count)) continue;
			short shoulder = TAG_BLOCK_GET_ELEMENT(&model->nodes, elbow, struct model_node)->parent_node_index;
			if (!VALID_INDEX(shoulder, count) || shoulder == 0) continue;
			real_point3d start = nodes[shoulder].position;
			avatar_reach(nodes, shoulder, elbow, &nodes[node], &target, start,
				distance3d(&start, &nodes[elbow].position), distance3d(&nodes[elbow].position, &old),
				j == 1 ? 1.f : -1.f, &view.forward, &view.left);
		}
		matrix4x3_inverse(&nodes[node], &inverse);
		matrix4x3_multiply(&target, &inverse, &move);
		for (short k=0; k<count; ++k)
			if (weapon || hand_node_descends(model, k, node))
				matrix4x3_multiply(&move, &nodes[k], &nodes[k]);
	}
}

boolean vr_render_other_hand(struct vr_player_pose const *p, long weapon, real_point3d feet,
	real body_scale, real_matrix4x3 *out)
{
	if (!p || p->sidearm != weapon || weapon == NONE || weapon == p->weapon) return FALSE;
	*out = avatar_joint(p, p->flags & VR_LEFT ? 2 : 1, feet);
	/* Joint offsets already include the tracked reach. Match only the
	 * model scale to the body, just like the primary weapon. */
	out->scale = body_scale;
	return TRUE;
}

/* Local input and the co-op host share one inventory predicate. */
static boolean pair_owned(long index, short slot, long weapon)
{
	struct unit_datum *unit = object_try_and_get_and_verify_type(index, _object_mask_biped);
	struct weapon_datum *item;
	if (!unit || unit->unit.player_index == NONE || (unit->unit.player_index != local_player_get_player_index(0) &&
		 !(game_connection() == _game_connection_network_server && network_coop_active() && host_rules_vr_pair())) ||
		unit->object.parent_object_index != NONE || TEST_FLAG(unit->object.damage_flags, _object_dead_bit) ||
		!VALID_INDEX(slot, MAXIMUM_WEAPONS_PER_UNIT) || slot == unit->unit.current_weapon_index ||
		weapon == NONE || unit_inventory_get_weapon(index, slot) != weapon)
		return FALSE;
	item = weapon_try_and_get(weapon);
	return item && item->object.parent_object_index == NONE &&
		!TEST_FLAG(item->object.flags, _object_connected_to_map_bit) &&
		TEST_FLAG(item->item.flags, _item_attached_to_unit_bit) &&
		item->object.owner_player_index == unit->unit.player_index;
}

/* Share the actual draw predicate with the controller binding decision.
 * Keep the native grip binding when no usable sidearm is carried. */
static long pair_candidate(long index, short slot)
{
	long weapon = VALID_INDEX(slot, MAXIMUM_WEAPONS_PER_UNIT) ? unit_inventory_get_weapon(index, slot) : NONE;
	if (!pair_owned(index, slot, weapon)) return NONE;
	struct weapon_definition *definition = weapon_definition_get(weapon_try_and_get(weapon)->definition_index);
	if (weapon_stowed_mount(definition) != _stowed_weapon_hip || definition->object.model.index == NONE ||
		definition->weapon.triggers.count <= 0)
		return NONE;
	struct weapon_trigger_definition *trigger = TAG_BLOCK_GET_ELEMENT(&definition->weapon.triggers, 0, struct weapon_trigger_definition);
	return trigger->charging_time <= 0.f && trigger->overloading_time <= 0.f && trigger->projectile.index != NONE ? weapon : NONE;
}

static boolean pair_enabled(void)
{
	return game_connection() == _game_connection_local || (network_coop_active() && host_rules_vr_pair());
}

void vr_render_pair_feedback(long unit, long weapon, int hand, long loaded)
{
	if (game_connection() != _game_connection_network_client || !pair_enabled() ||
		!stereo.paired || stereo.pair_unit != unit || stereo.pair_weapon != weapon ||
		hand != stereo.pair_hand || hand != 1 - vr_openxr_weapon_hand() ||
		!pair_owned(unit, stereo.pair_slot, weapon)) return;
	/* Only advance the guest's displayed magazine to the confirmed
	 * count. Refills and reserve changes still require host inventory. */
	if (loaded >= 0)
	{
		struct weapon_datum *item = weapon_try_and_get(weapon);
		if (item && weapon_definition_get(item->definition_index)->weapon.magazines.count > 0 &&
			loaded < item->weapon.magazines[0].rounds_loaded)
			item->weapon.magazines[0].rounds_loaded = (short)loaded;
	}
	weapon_vr_pair_flash(unit, weapon);
	vr_render_shot(local_player_get_player_index(0), weapon);
}

static long remote_pair_owner(long weapon, real_vector3d *aim, real *pressure)
{
	if (game_connection() != _game_connection_network_server || !network_coop_active() ||
		!host_rules_vr_pair() || weapon == NONE) return NONE;
	struct weapon_datum *item = weapon_try_and_get(weapon);
	if (!item || item->object.owner_player_index == NONE ||
		item->object.owner_player_index == local_player_get_player_index(0)) return NONE;
	struct player_datum *player = player_try_and_get(item->object.owner_player_index);
	if (!player || player->unit_index == NONE) return NONE;
	long index = player->unit_index;
	struct vr_player_pose const *p = network_vr_pose(index);
	if (!p || p->sidearm != weapon || p->weapon == NONE || p->weapon == weapon ||
		unit_inventory_get_must_be_readied_weapon(index) != NONE) return NONE;
	struct unit_datum *unit = unit_get(index);
	short active = unit->unit.current_weapon_index;
	if (!VALID_INDEX(active, MAXIMUM_WEAPONS_PER_UNIT) || unit_inventory_get_weapon(index, active) != p->weapon ||
		pair_candidate(index, unit_inventory_next_weapon(index, active, 1)) != weapon) return NONE;
	if (aim)
	{
		int j = p->flags & VR_LEFT ? 2 : 1;
		*aim = (real_vector3d){p->forward[j][0],p->forward[j][1],p->forward[j][2]};
		if (normalize3d(aim) <= 0.f) return NONE;
	}
	if (pressure) *pressure = network_vr_pair_take_trigger(index);
	return index;
}

long vr_render_pair_owner(long weapon, real_vector3d *aim, real *pressure)
{
	if (game_connection() == _game_connection_network_client) return NONE;
	if (!stereo.paired || weapon != stereo.pair_weapon)
		return remote_pair_owner(weapon, aim, pressure);
	if (!config_boolean("vr.dual_wield") || !pair_enabled() ||
		stereo.pair_hand != 1 - vr_openxr_weapon_hand() ||
		(unsigned long)game_time_get() - (unsigned long)stereo.pair_tick > 1 ||
		!pair_owned(stereo.pair_unit, stereo.pair_slot, weapon))
		return NONE;
	if (aim) *aim = stereo.pair_aim;
	if (pressure) *pressure = vr_render_reload_blocks_fire() ? 0.f : stereo.pair_pressure;
	return stereo.pair_unit;
}

/* Inventory sidearms have no object parent. The client can present
 * an acknowledged shot but cannot use this path to fire its weapon. */
long vr_render_pair_visual_owner(long weapon)
{
	if (game_connection() != _game_connection_network_client)
		return vr_render_pair_owner(weapon, NULL, NULL);
	if (stereo.paired && weapon == stereo.pair_weapon && pair_enabled() &&
		pair_owned(stereo.pair_unit, stereo.pair_slot, weapon)) return stereo.pair_unit;
	return NONE;
}

/* Cache the socket once per stereo pair. A simulation tick can run
 * between frames, so follow the carrier without replaying an old pose. */
void vr_render_muzzle(long weapon, real_point3d const *point)
{
	if (stereo.eye != 0) return;
	stereo.muzzle_valid = FALSE;
	if (!point || !valid_real_point3d(point) || !stereo.aim_synced ||
		!stereo.weapon_tracking_required || !stereo.weapon_camera_valid ||
		stereo.aim_unit == NONE || vr_render_stowed(stereo.aim_unit)) return;
	vector_from_points3d(&unit_get(stereo.aim_unit)->object.position, point, &stereo.muzzle_offset);
	stereo.muzzle_aim = stereo.weapon_camera.forward;
	stereo.muzzle_up = stereo.weapon_camera.up;
	stereo.muzzle_unit = stereo.aim_unit;
	stereo.muzzle_weapon = weapon;
	stereo.muzzle_reference = stereo.reference_serial;
	stereo.muzzle_hand = stereo.aim_hand;
	stereo.muzzle_tick = game_time_get();
	stereo.muzzle_valid = valid_real_vector3d(&stereo.muzzle_aim) && normalize3d(&stereo.muzzle_aim) > 0.f;
}

static boolean tracked_origin_clear(long unit, real_point3d const *eye, real_point3d const *point, real reach)
{
	real_vector3d offset;
	struct collision_result hit;
	if (!valid_real_point3d(point) || distance3d(eye, point) > reach / METRES_PER_WORLD_UNIT ||
		global_current_collision_user_depth >= MAXIMUM_COLLISION_USER_STACK_DEPTH) return FALSE;
	vector_from_points3d(eye, point, &offset);
	if (magnitude_squared3d(&offset) <= .000001f) return FALSE;
	global_current_collision_users[global_current_collision_user_depth++] = _collision_user_aim_assist;
	boolean blocked = collision_test_vector(_collision_test_for_projectiles_flags, eye, &offset,
		object_get_ultimate_parent(unit), &hit);
	--global_current_collision_user_depth;
	return !blocked;
}

boolean vr_render_primary_ray(long weapon, long unit, real_point3d *origin, real_vector3d *aim)
{
	if (unit == NONE || weapon == NONE) return FALSE;
	boolean coop_host = game_connection() == _game_connection_network_server && network_coop_active();
	if (!coop_host && !tracked_muzzle_current(weapon, unit)) return FALSE;
	struct unit_datum const *owner = unit_get(unit);
	short slot = owner->unit.current_weapon_index;
	if (owner->object.parent_object_index != NONE || TEST_FLAG(owner->object.damage_flags, _object_dead_bit) ||
		!VALID_INDEX(slot, MAXIMUM_WEAPONS_PER_UNIT) || owner->unit.weapon_object_indices[slot] != weapon) return FALSE;

	real_point3d muzzle, eye;
	real_vector3d axis;
	if (coop_host && owner->unit.player_index != local_player_get_player_index(0))
	{
		struct vr_player_pose const *pose = network_vr_primary_pose(unit, weapon);
		if (!pose) return FALSE;
		real_matrix4x3 grip = avatar_joint(pose, pose->flags & VR_LEFT ? 1 : 2, owner->object.position);
		/* This sample positions a shot already authorized by native input.
		 * Reject divergent axes (including pre-turn samples). Allow for
		 * the eye/hand convergence cone used by vr_render_player_aim. */
		if (!(dot_product3d(&grip.forward, &owner->unit.aiming_vector) >= .9f)) return FALSE;
		grip.scale = network_coop_avatar_scale(owner->unit.player_index);
		unit_get_camera_position(unit, &eye);
		if (!tracked_origin_clear(unit, &eye, &grip.position, 1.25f) ||
			!mounted_weapon_tip(weapon, &grip, &muzzle) ||
			!tracked_origin_clear(unit, &grip.position, &muzzle, 1.5f)) return FALSE;
		axis = grip.forward;
	}
	else
	{
		if (coop_host && !tracked_muzzle_current(weapon, unit)) return FALSE;
		point_from_line3d(&owner->object.position, &stereo.muzzle_offset, 1.f, &muzzle);
		unit_get_camera_position(unit, &eye);
		axis = stereo.muzzle_aim;
	}
	if (!tracked_origin_clear(unit, &eye, &muzzle, 2.f)) return FALSE;
	*origin = muzzle;
	*aim = axis;
	return TRUE;
}

/* A paired weapon stays in inventory, so its object nodes are not
 * where Halo draws the gun. Use the live eye pose while rendering and
 * the most recent input grip when emitting particles between frames. */
static boolean weapon_effect_grip(long weapon, long index, real_matrix4x3 *grip)
{
	if (stereo.paired && stereo.pair_weapon == weapon && stereo.pair_unit == index)
	{
		if (!pair_enabled() || !pair_owned(index, stereo.pair_slot, weapon)) return FALSE;
		if (vr_render_hands_tracked() && stereo.support_pose_valid)
		{
			*grip = stereo.support_pose;
			return TRUE;
		}
		if ((unsigned long)game_time_get() - (unsigned long)stereo.pair_tick > 1 ||
			!valid_real_vector3d_axes2(&stereo.pair_aim, &stereo.pair_up)) return FALSE;
		real_point3d p;
		point_from_line3d(&unit_get(index)->object.position, &stereo.pair_grip_offset, 1.f, &p);
		matrix4x3_from_point_and_vectors(grip, &p, &stereo.pair_aim, &stereo.pair_up);
		return TRUE;
	}
	if (!network_coop_active()) return FALSE;
	struct unit_datum *body = object_try_and_get_and_verify_type(index, _object_mask_biped);
	if (!body || body->unit.player_index == NONE || body->unit.player_index == local_player_get_player_index(0)) return FALSE;
	struct vr_player_pose const *p = network_vr_pose(index);
	if (!p) return FALSE;
	real scale = network_coop_avatar_scale(body->unit.player_index);
	if (p->weapon != weapon)
		return vr_render_other_hand(p, weapon, body->object.position, scale, grip);
	if (p->flags & VR_STOWED) return FALSE;
	*grip = avatar_joint(p, p->flags & VR_LEFT ? 1 : 2, body->object.position);
	grip->scale = scale;
	return TRUE;
}

boolean vr_render_weapon_effect_node(long weapon, short node, real_matrix4x3 *out)
{
	if (node < 0 || weapon == NONE || (!stereo.paired && !network_coop_active())) return FALSE;
	struct weapon_datum *item = weapon_try_and_get(weapon);
	if (!item) return FALSE;
	long owner = item->object.parent_object_index;
	real_matrix4x3 grip;
	if (owner == NONE)
	{
		if (item->object.owner_player_index == NONE || !TEST_FLAG(item->item.flags, _item_attached_to_unit_bit) ||
			TEST_FLAG(item->object.flags, _object_connected_to_map_bit)) return FALSE;
		struct player_datum *player = player_try_and_get(item->object.owner_player_index);
		if (!player || player->unit_index == NONE || !weapon_effect_grip(weapon, player->unit_index, &grip))
			return FALSE;
	}
	else
	{
		/* Other players' primary weapons are animated. Apply the same
		 * change of root as vr_render_avatar without touching game nodes. */
		if (!network_coop_active() || node >= item->object.node_matrices.size / (long)sizeof(*out) ||
			!weapon_effect_grip(weapon, owner, &grip)) return FALSE;
		real_matrix4x3 const *root = object_get_node_matrix(weapon, 0);
		grip.scale *= root->scale;
		if (!node) { *out = grip; return TRUE; }
		real_matrix4x3 inverse, change;
		matrix4x3_inverse(root, &inverse);
		matrix4x3_multiply(&grip, &inverse, &change);
		matrix4x3_multiply(&change, object_get_node_matrix(weapon, node), out);
		return TRUE;
	}
	/* The mount places the root exactly at the grip, including models
	 * with a translated bind root. Only child markers need the skeleton. */
	if (!node) { *out = grip; return TRUE; }
	long model_index = weapon_definition_get(item->definition_index)->object.model.index;
	if (model_index == NONE) return FALSE;
	struct model const *model = model_definition_get(model_index);
	real_matrix4x3 nodes[MAXIMUM_NODES_PER_MODEL];
	if (!model || node >= model->nodes.count || model->nodes.count > NUMBEROF(nodes)) return FALSE;
	vr_render_mount_weapon(model, &grip, nodes);
	*out = nodes[node];
	return TRUE;
}

boolean vr_render_flash_position(long weapon, long unit, real_point3d *out)
{
	if (tracked_muzzle_current(weapon, unit))
	{
		point_from_line3d(&unit_get(unit)->object.position, &stereo.muzzle_offset, 1.f, out);
		return TRUE;
	}
	real_matrix4x3 grip;
	return weapon_effect_grip(weapon, unit, &grip) && mounted_weapon_tip(weapon, &grip, out);
}

/* Use the same biped-relative grip that positions the visible pistol.
 * The native eye is the fallback and the host always checks cover. */
boolean vr_render_pair_ray(long weapon, long unit, real_point3d *origin, real_vector3d *aim)
{
	if (unit == NONE || vr_render_pair_owner(weapon, aim, NULL) != unit) return FALSE;
	unit_get_camera_position(unit, origin);
	if (global_current_collision_user_depth >= MAXIMUM_COLLISION_USER_STACK_DEPTH) return TRUE;
	real_point3d feet = unit_get(unit)->object.position, tip;
	real_matrix4x3 joint;
	if (stereo.paired && stereo.pair_weapon == weapon && stereo.pair_unit == unit)
	{
		real_point3d grip;
		point_from_line3d(&feet, &stereo.pair_grip_offset, 1.f, &grip);
		matrix4x3_from_point_and_vectors(&joint, &grip, aim, &stereo.pair_up);
	}
	else if (!vr_render_other_hand(network_vr_pose(unit), weapon, feet,
		network_coop_avatar_scale(unit_get(unit)->unit.player_index), &joint)) return TRUE;
	/* The host derives the barrel from its own tag. Check the reach to
	 * the hand and the remaining barrel separately so a wall between
	 * grip and tip cannot be skipped, even on a rolled pistol. */
	if (!tracked_origin_clear(unit, origin, &joint.position, 1.25f)) return TRUE;
	*origin = joint.position;
	if (mounted_weapon_tip(weapon, &joint, &tip) && tracked_origin_clear(unit, origin, &tip, .60f))
		*origin = tip;
	return TRUE;
}

/* Only the paired weapon's simulation update consumes this edge. Rendering
 * and ownership queries may run multiple times per game tick. */
boolean vr_render_pair_take_reload(long weapon)
{
	if (game_connection() == _game_connection_network_server && (!stereo.paired || weapon != stereo.pair_weapon))
	{
		long unit = remote_pair_owner(weapon, NULL, NULL);
		return unit != NONE && network_vr_pair_reload(unit);
	}
	if (!stereo.pair_reload || weapon != stereo.pair_weapon ||
		stereo.pair_tick != game_time_get() || vr_render_pair_owner(weapon, NULL, NULL) == NONE)
		return FALSE;
	stereo.pair_reload = FALSE;
	return TRUE;
}

long vr_render_pair_pose(long unit_index, real_matrix4x3 *pose)
{
	if (!vr_render_hands_tracked() || !stereo.support_pose_valid ||
		!stereo.paired || stereo.pair_unit != unit_index || !pair_enabled() ||
		!pair_owned(unit_index, stereo.pair_slot, stereo.pair_weapon))
		return NONE;
	*pose = stereo.support_pose;
	return stereo.pair_weapon;
}

boolean vr_render_pair_input(short local, long index, short selected, boolean permitted, boolean swap, unsigned long *flags)
{
	struct vr_openxr_frame frame;
	struct unit_datum *unit;
	struct vr_openxr_hand *support;
	real_vector3d forward, left, up = *global_up3d;
	boolean consumed = FALSE, switch_down;
	int offhand = 1 - vr_openxr_weapon_hand();
	if (local != 0) return FALSE;
	stereo.pair_reload = FALSE;
	if (!permitted || !stereo.aim_synced || stereo.aim_unit != index ||
		!pair_enabled() || (stereo.paired && stereo.pair_hand != offhand) ||
		!vr_openxr_tracking_read(&frame) || !frame.focused || !frame.should_render ||
		!frame.hand[offhand].grip.valid || !frame.hand[0].aim.valid || !frame.hand[1].aim.valid ||
		frame.reference_serial != stereo.reference_serial ||
		(!strcmp(config_string("audio.voice_chat"), "push_to_talk") &&
		 !strcmp(config_string("vr.push_to_talk"), offhand ? "right_grip" : "left_grip")))
		goto reset;
	unit = object_try_and_get_and_verify_type(index, _object_mask_biped);
	if (!unit || !VALID_INDEX(selected, MAXIMUM_WEAPONS_PER_UNIT) || selected != unit->unit.current_weapon_index)
		goto reset;
	support = &frame.hand[offhand];
	if (!(support->trigger >= 0.f && support->trigger <= 1.f &&
		support->squeeze >= 0.f && support->squeeze <= 1.f)) goto reset;
	if (support->trigger < .1f) stereo.pair_release = FALSE;
	if (!config_boolean("vr.dual_wield")) goto reset;
	boolean reserve = !config_boolean("vr.two_handed") && !config_boolean("vr.manual_reload");
	short slot = NONE;
	long candidate = NONE;
	if (!stereo.paired && (reserve || swap))
	{
		slot = unit_inventory_next_weapon(index, selected, 1);
		candidate = pair_candidate(index, slot);
	}
	vr_openxr_reserve_sidearm_grip(reserve && (stereo.paired || candidate != NONE));
	if (stereo.pair_release)
		*flags &= ~(FLAG(_unit_control_throw_grenade_bit) | FLAG(_unit_control_weapon_secondary_trigger_bit));
	switch_down = (vr_openxr_face_actions(&frame) & _vr_face_switch) != 0;
	if (!switch_down)
		stereo.pair_armed = TRUE;
	boolean chord = swap && stereo.pair_armed && switch_down &&
		support->squeeze > .6f && !stereo.reload_held && !stereo.reload_ejected && !stereo.support_held;
	/* Switch still selects the sidearm. Once drawn, each grip can
	 * independently holster its own weapon without cycling inventory. */
	if (stereo.paired)
	{
		if (support->squeeze <= .3f) stereo.pair_grip_neutral = TRUE;
		boolean stow = config_boolean("vr.weapon_grab") &&
			(config_boolean("vr.grip_toggle") ? stereo.pair_grip_neutral && support->squeeze > .6f :
			 support->squeeze <= .3f);
		if (chord || stow)
		{
			stereo.pair_armed = !switch_down;
			stereo.paired = FALSE;
			stereo.pair_release = support->trigger >= .1f;
			if (stereo.pair_release) *flags &= ~(FLAG(_unit_control_throw_grenade_bit) | FLAG(_unit_control_weapon_secondary_trigger_bit));
			return chord;
		}
	}
	if (chord)
	{
		stereo.pair_armed = FALSE;
		if (support->trigger < .1f && candidate != NONE)
		{
			stereo.pair_grip_neutral = FALSE;
			stereo.paired = consumed = TRUE;
			stereo.pair_unit = index;
			stereo.pair_slot = slot;
			stereo.pair_hand = (short)offhand;
			stereo.pair_weapon = candidate;
			vr_openxr_haptic(offhand, .35f, .04f);
		}
	}
	if (!stereo.paired) return FALSE;
	if ((!consumed && swap) || stereo.pair_unit != index || !pair_owned(index, stereo.pair_slot, stereo.pair_weapon))
		goto reset;
	forward = (real_vector3d){cosine(stereo.body_yaw), sine(stereo.body_yaw), 0.f};
	cross_product3d(&up, &forward, &left);
	controller_hand_axes(support, offhand, TRUE, &forward, &left, &stereo.pair_aim, &stereo.pair_up);
	if (!valid_real_vector3d_axes2(&stereo.pair_aim, &stereo.pair_up)) goto reset;
	real_point3d grip;
	controller_grip_world_position(index, &frame, offhand, &grip);
	vector_from_points3d(&unit->object.position, &grip, &stereo.pair_grip_offset);
	/* Match unit_ready_desired_weapon's put-away path. A starting backup
	 * can be inactive until its first switch. Only wake the owned item. */
	if (consumed && game_connection() != _game_connection_network_client)
		object_activate(stereo.pair_weapon);
	stereo.pair_tick = game_time_get();
	stereo.pair_pressure = TEST_FLAG(*flags, _unit_control_weapon_secondary_trigger_bit) ? support->trigger : 0.f;
	*flags &= ~(FLAG(_unit_control_throw_grenade_bit) | FLAG(_unit_control_weapon_secondary_trigger_bit));
	return consumed;
reset:
	vr_openxr_reserve_sidearm_grip(FALSE);
	/* A held sidearm trigger must return to neutral before it becomes grenade again. */
	if (stereo.paired) stereo.pair_release = TRUE;
	if (stereo.pair_release)
		*flags &= ~(FLAG(_unit_control_throw_grenade_bit) | FLAG(_unit_control_weapon_secondary_trigger_bit));
	stereo.pair_armed = stereo.paired = FALSE;
	return FALSE;
}

static void holster_adjustment(int hand, float delta[3])
{
	int axis;
	static const char *const adjustment[2][3] = {
		{ "vr.left_holster_forward", "vr.left_holster_out", "vr.left_holster_up" },
		{ "vr.right_holster_forward", "vr.right_holster_out", "vr.right_holster_up" }
	};
	for (axis = 0; axis < 3; ++axis)
	{
		float cm = (float)config_real(adjustment[hand][axis]);
		delta[axis] = cm >= -20.f && cm <= 20.f ? .01f * cm : 0.f;
	}
}

static real const *holster_socket(enum stowed_weapon_mount mount)
{
	static real const socket[3][3] = {
		{ 0.f, 0.f, 0.f },
		{ -0.12f, 0.14f, -0.08f }, /* forward, dominant side, up in metres */
		{ 0.02f, 0.24f, -0.68f },
	};
	return socket[mount];
}

/* Keep the actual item in its slot until an explicit drop. The grip
 * controls presentation and input, not inventory ownership or ammo. */
boolean vr_render_stowed(long unit)
{
	return stereo.grip_active && stereo.grip_unit == unit && !stereo.grip_held;
}

boolean vr_render_drop(long index, long weapon)
{
	struct unit_datum *unit = object_try_and_get_and_verify_type(index, _object_mask_biped);
	struct weapon_datum *item = weapon != NONE ? weapon_try_and_get(weapon) : NULL;
	if (game_connection() == _game_connection_network_client || !unit || !item ||
		unit->unit.player_index == NONE || unit->object.parent_object_index != NONE ||
		TEST_FLAG(unit->object.damage_flags, _object_dead_bit) ||
		unit->unit.current_weapon_index != unit->unit.desired_weapon_index ||
		unit_inventory_get_weapon(index, unit->unit.current_weapon_index) != weapon || item->object.parent_object_index != index ||
		unit_inventory_get_must_be_readied_weapon(index) != NONE ||
		TEST_FLAG(item->object.flags, _object_invisible_bit) ||
		TEST_FLAG(weapon_definition_get(item->definition_index)->weapon.flags, _weapon_doesnt_count_toward_maximum_bit) ||
		!infection_allow_weapon_drop(index, weapon)) return FALSE;
	return weapon_put_away(weapon, TRUE) && unit_drop_weapon(index, weapon);
}

boolean vr_render_equipment(short local, long unit, boolean permitted, boolean swap)
{
	struct vr_openxr_frame frame;
	if (local != 0) return FALSE;
	int hand = vr_openxr_weapon_hand();
	if (!permitted || !stereo.aim_synced || stereo.aim_unit != unit || !config_boolean("vr.weapon_grab") ||
		(!strcmp(config_string("audio.voice_chat"), "push_to_talk") &&
		 !strcmp(config_string("vr.push_to_talk"), hand ? "right_grip" : "left_grip")) ||
		!vr_openxr_tracking_read(&frame) || !frame.focused || !frame.should_render ||
		frame.reference_serial != stereo.reference_serial ||
		unit_inventory_get_must_be_readied_weapon(unit) != NONE)
	{
		stereo.grip_active = FALSE;
		return FALSE;
	}
	boolean toggle = config_boolean("vr.grip_toggle");
	boolean cycle = (vr_openxr_face_actions(&frame) & _vr_face_switch) != 0;
	real squeeze = frame.hand[hand].squeeze;
	if (!stereo.grip_active || stereo.grip_unit != unit || stereo.grip_hand != hand ||
		stereo.grip_reference != frame.reference_serial || stereo.grip_toggle != toggle)
	{
		stereo.grip_active = TRUE;
		stereo.grip_unit = unit;
		stereo.grip_hand = hand;
		stereo.grip_reference = frame.reference_serial;
		stereo.grip_toggle = toggle;
		stereo.grip_down = stereo.grip_held = FALSE;
		stereo.grip_neutral = FALSE;
		stereo.grip_switch = cycle;
	}
	/* OpenXR can lose the grip pose while aim stays valid. Keep grip
	 * ownership so a tracking gap cannot equip or fire a stowed weapon.
	 * Require a fresh neutral sample before the next draw or drop. */
	if (!frame.hand[hand].grip.valid || !(squeeze >= 0.f && squeeze <= 1.f))
	{
		stereo.grip_down = stereo.grip_held = stereo.grip_neutral = FALSE;
		stereo.grip_switch = cycle;
		return FALSE;
	}
	/* The empty primary hand is handling the second gun's magazine.
	 * Require release before the grip can draw the primary again. */
	if (stereo.paired && !stereo.grip_held && stereo.reload_weapon == stereo.pair_weapon &&
		(stereo.reload_button_wait || stereo.reload_ejected || stereo.reload_pending))
	{
		stereo.grip_neutral = FALSE;
		stereo.grip_switch = cycle;
		return FALSE;
	}
	boolean press = cycle && !stereo.grip_switch && swap && stereo.grip_held;
	stereo.grip_switch = cycle;
	if (squeeze <= .30f)
	{
		stereo.grip_down = FALSE;
		stereo.grip_neutral = TRUE;
		if (!toggle) stereo.grip_held = FALSE;
	}
	else if (squeeze > .6f && stereo.grip_neutral && !stereo.grip_down)
	{
		stereo.grip_down = TRUE;
		stereo.grip_held = !toggle || !stereo.grip_held;
		/* Holstering owns this squeeze, including the later draw and pickup
		 * threshold. Require neutral before another world interaction. */
		if (!stereo.grip_held)
		{
			stereo.holster_armed = FALSE;
			stereo.grab_armed = FALSE;
			stereo.grab_object = NONE;
		}
	}
	/* Off-hand + Switch belongs to pairing. A drop requires a separate
	 * Switch edge with the weapon already held and trigger released. */
	if (press && stereo.grip_held && frame.hand[1-hand].squeeze <= .3f &&
		!stereo.paired && !stereo.support_held && !stereo.reload_held && !stereo.reload_ejected &&
		!stereo.reload_pending && !stereo.reload_button_wait && !stereo.rack_wait &&
		frame.hand[hand].trigger >= 0.f && frame.hand[hand].trigger <= .05f && frame.hand[hand].aim.valid)
	{
		/* Keep ordinary Switch while holding the weapon. Only an intentional
		 * muzzle-down gesture can turn the same button into a drop. */
		float direction[3];
		weapon_axis(hand, frame.hand[hand].aim.orientation, FALSE, direction);
		if (!(direction[1] < -.7f)) return FALSE;
		long weapon = unit_inventory_get_weapon(unit, unit_get(unit)->unit.current_weapon_index);
		if (weapon == NONE) return FALSE;
		if (game_connection() == _game_connection_network_client)
		{
			if (!host_rules_vr_pose()) return FALSE;
			network_vr_drop(unit, weapon);
		}
		else if (!vr_render_drop(unit, weapon)) return TRUE;
		stereo.grip_held = stereo.grip_neutral = FALSE;
		stereo.holster_armed = FALSE;
		stereo.grab_armed = FALSE;
		stereo.grab_object = NONE;
		return TRUE;
	}
	return FALSE;
}

short vr_render_holster_slot(long unit_index, short current)
{
	if (vr_render_hands_tracked() && vr_render_stowed(unit_index)) return current;
	if (!vr_render_hands_tracked() || stereo.cinematic || stereo.inset || stereo.paired ||
		!stereo.aim_synced || stereo.aim_unit != unit_index || !config_boolean("vr.holsters") ||
		!VALID_INDEX(current, MAXIMUM_WEAPONS_PER_UNIT))
		return NONE;
	int hand = vr_openxr_weapon_hand();
	if (hand != stereo.aim_hand || config_real(hand ? "vr.right_holster_radius" : "vr.left_holster_radius") == -1.f ||
		(!strcmp(config_string("audio.voice_chat"), "push_to_talk") &&
		 !strcmp(config_string("vr.push_to_talk"), hand ? "right_grip" : "left_grip")) ||
		unit_inventory_get_must_be_readied_weapon(unit_index) != NONE)
		return NONE;
	short next = unit_inventory_next_weapon(unit_index, current, 1);
	return next == current ? NONE : next;
}

boolean vr_render_holster_position(boolean hip, boolean authored, real_point3d *target)
{
	int hand = stereo.aim_hand;
	float delta[3];
	holster_adjustment(hand, delta);
	if (!authored && hip)
	{
		real const *socket = holster_socket(_stowed_weapon_hip);
		*target = stereo.hand_view_origin;
		real scale = vr_render_avatar_scale(stereo.aim_unit);
		for (int axis = 0; axis < 3; ++axis) delta[axis] += scale * socket[axis];
	}
	float c = cosine(stereo.body_yaw), s = sine(stereo.body_yaw);
	float left = hand ? -delta[1] : delta[1];
	target->x += (c * delta[0] - s * left) / METRES_PER_WORLD_UNIT;
	target->y += (s * delta[0] + c * left) / METRES_PER_WORLD_UNIT;
	target->z += delta[2] / METRES_PER_WORLD_UNIT;
	return valid_real_point3d(target);
}

/* GoatH1 vr.c::holsters_update at 28f7932d41f377c666356ee811639ffb9936d114
 * (AGPL-3.0-or-later). Reuse its body-relative reach, grip edge, motion
 * limit and draw cue. Forerunner selects through its normal weapon cycle. */
boolean vr_render_player_holster(short local, long unit_index, boolean permitted, short selected_slot)
{
	struct vr_openxr_frame frame;
	struct unit_datum const *unit;
	struct weapon_datum const *weapon;
	struct object_marker markers[2];
	real_point3d hand_position;
	real_vector3d position, change;
	float relative[3];
	unsigned long now, elapsed;
	short next, axis;
	int hand;
	boolean pressing, steady;
	enum stowed_weapon_mount mount;

	if (local != 0) return FALSE;
	if (!permitted || stereo.paired || stereo.reload_held || stereo.reload_ejected ||
		stereo.reload_pending || stereo.reload_button_wait || stereo.rack_wait ||
		!config_boolean("vr.holsters") || vr_openxr_controller_mode() == _vr_stick_aim ||
		!stereo.aim_synced || stereo.aim_unit != unit_index || !stereo.origin_valid ||
		!vr_openxr_tracking_read(&frame) || !frame.focused || !frame.should_render ||
		frame.reference_serial != stereo.reference_serial || !frame.eye[0].valid || !frame.eye[1].valid)
		goto unavailable;
	hand = vr_openxr_weapon_hand();
	if (stereo.aim_hand != hand || !frame.hand[hand].grip.valid || !frame.hand[hand].aim.valid ||
		!(frame.hand[hand].squeeze >= 0.f && frame.hand[hand].squeeze <= 1.f) ||
		(!strcmp(config_string("audio.voice_chat"), "push_to_talk") &&
		 !strcmp(config_string("vr.push_to_talk"), hand ? "right_grip" : "left_grip")))
		goto unavailable;
	unit = object_try_and_get_and_verify_type(unit_index, _object_mask_biped);
	if (!unit || unit->object.parent_object_index != NONE || TEST_FLAG(unit->object.damage_flags, _object_dead_bit) ||
		unit->unit.player_index != local_player_get_player_index(local) ||
		director_get_perspective(local) != _director_perspective_first_person)
		goto unavailable;
	for (axis = 0; axis < 3; axis++)
		relative[axis] = frame.hand[hand].grip.position[axis] -
			(frame.eye[0].position[axis] + frame.eye[1].position[axis]) * 0.5f;
	position.i = relative[0] * stereo.yaw_sin - relative[2] * stereo.yaw_cos;
	position.j = (relative[0] * stereo.yaw_cos + relative[2] * stereo.yaw_sin) * (hand ? 1.f : -1.f);
	position.k = relative[1];
	if (!valid_real_vector3d(&position)) goto unavailable;

	now = system_milliseconds();
	elapsed = now - stereo.holster_time;
	if (!stereo.holster_sample || stereo.holster_unit != unit_index ||
		stereo.holster_reference != frame.reference_serial || stereo.holster_hand != hand || elapsed > 100)
	{
		stereo.holster_armed = FALSE;
		elapsed = 0;
	}
	change.i = position.i - stereo.holster_position.i;
	change.j = position.j - stereo.holster_position.j;
	change.k = position.k - stereo.holster_position.k;
	steady = elapsed && magnitude_squared3d(&change) <= (0.002f * elapsed) * (0.002f * elapsed);
	stereo.holster_sample = TRUE;
	stereo.holster_unit = unit_index;
	stereo.holster_reference = frame.reference_serial;
	stereo.holster_hand = hand;
	stereo.holster_time = now;
	stereo.holster_position = position;
	pressing = stereo.holster_armed && frame.hand[hand].squeeze > 0.85f;
	if (frame.hand[hand].squeeze <= 0.3f) stereo.holster_armed = TRUE;
	else if (pressing) stereo.holster_armed = FALSE;
	if (!pressing || !steady || stereo.support_held ||
		!(frame.hand[hand].trigger >= 0.f && frame.hand[hand].trigger <= 0.05f) ||
		!VALID_INDEX(selected_slot, MAXIMUM_WEAPONS_PER_UNIT) || selected_slot != unit->unit.current_weapon_index ||
		unit_inventory_get_must_be_readied_weapon(unit_index) != NONE)
		return FALSE;
	next = unit_inventory_next_weapon(unit_index, selected_slot, 1);
	if (next == NONE || next == selected_slot) return FALSE;
	weapon = weapon_try_and_get(unit_inventory_get_weapon(unit_index, next));
	if (!weapon || weapon->object.parent_object_index != NONE ||
		TEST_FLAG(weapon->object.flags, _object_connected_to_map_bit) ||
		!TEST_FLAG(weapon->item.flags, _item_attached_to_unit_bit) ||
		weapon->object.owner_player_index != unit->unit.player_index)
		return FALSE;
	mount = weapon_stowed_mount(weapon_definition_get(weapon->definition_index));
	if (mount == _stowed_weapon_none) return FALSE;
	float radius = (float)config_real(hand ? "vr.right_holster_radius" : "vr.left_holster_radius");
	if (radius == -1.f) return FALSE;
	if (!(radius >= .10f && radius <= .35f)) radius = .20f;
	real scale = vr_render_avatar_scale(unit_index);
	/* Match the body socket used by the stowed model. The controller hand
	 * selects the grip we track, while the marker stays on its authored side. */
	if (object_get_marker_by_name(unit_index, mount == _stowed_weapon_hip ? "weapon_hip" : "weapon_back",
		markers, NUMBEROF(markers)) == 1 && valid_real_point3d(&markers[0].matrix.position))
	{
		controller_grip_world_position(unit_index, &frame, hand, &hand_position);
		real_point3d target = markers[0].matrix.position;
		/* Simulation markers are native size. Match the renderer's foot pivot
		 * before applying the player's physical centimetre adjustments. */
		if (scale != 1.f)
		{
			real_point3d const *feet = &unit->object.position;
			real_vector3d offset;
			vector_from_points3d(feet, &target, &offset);
			point_from_line3d(feet, &offset, scale, &target);
		}
		if (!vr_render_holster_position(mount == _stowed_weapon_hip, TRUE, &target) ||
			!valid_real_point3d(&hand_position) ||
			!(distance3d(&hand_position, &target) <= radius / METRES_PER_WORLD_UNIT)) return FALSE;
	}
	else
	{
		float delta[3];
		holster_adjustment(hand, delta);
		real const *socket = holster_socket(mount);
		change.i = position.i - scale * socket[0] - delta[0];
		change.j = position.j - scale * socket[1] - delta[1];
		change.k = position.k - scale * socket[2] - delta[2];
		if (magnitude_squared3d(&change) > radius * radius) return FALSE;
	}

	/* One squeeze owns this draw or the offered-world-weapon pickup. */
	stereo.grab_armed = FALSE;
	stereo.grab_object = NONE;
	vr_openxr_haptic(hand, 0.5f, 0.05f);
	return TRUE;
unavailable:
	stereo.holster_armed = stereo.holster_sample = FALSE;
	return FALSE;
}

/* GoatH1 28f7932d vr.c::reload_update and vr_reload.c (AGPL-3.0-or-later).
 * Reuse the mirrored pouch reach, grip hysteresis, insertion radius and
 * bounded native reload request. Every peer uses GoatH1's native-action
 * route, keeping the simulated magazine and reload animation authoritative. */
void vr_render_player_reload(short local, long unit_index, boolean tracked, short selected_slot,
	unsigned long *flags)
{
	static real const pouch[2][4] = {
		{ 0.06f, 0.22f, -0.66f, 0.18f },
		{ -0.12f, 0.14f, -0.08f, 0.20f },
	};
	static float const held_offset[3] = { 0.f, 0.f, -0.08f };
	struct vr_openxr_frame frame;
	struct unit_datum const *unit;
	struct weapon_datum const *weapon;
	struct weapon_definition const *definition;
	struct weapon_magazine_definition const *magazine;
	real_vector3d relative, forward, up, right, insertion, palm;
	float hand_point[3], pointing[3], vertical[3];
	long weapon_index, now;
	int hand = vr_openxr_weapon_hand(), offhand = 1 - hand, axis;
	real squeeze, stick;
	boolean tube, magazine_visible, button_press = FALSE;
	char const *name;

	if (local != 0) return;
	boolean sidearm = stereo.paired && stereo.pair_unit == unit_index && vr_render_stowed(unit_index);
	if (!tracked || !flags || (vr_render_stowed(unit_index) && !sidearm) ||
		!vr_openxr_tracking_read(&frame) || !frame.focused || !frame.should_render ||
		frame.reference_serial != stereo.reference_serial || !frame.hand[hand].aim.valid)
	{
		stereo.reload_button_armed = FALSE;
		stereo.reload_hands_armed = 0;
		goto unavailable;
	}
	unsigned int assigned = 0, pressed = 0;
	boolean reload_down = (vr_openxr_face_bindings(&frame, stereo.paired ? &assigned : NULL,
		stereo.paired ? &pressed : NULL) & _vr_face_reload) != 0;
	unsigned int edges = pressed & stereo.reload_hands_armed;
	stereo.reload_hands_armed = stereo.paired ? assigned & ~pressed : 0;
	button_press = stereo.reload_button_armed && reload_down;
	stereo.reload_button_armed = !reload_down;
	/* Two explicit reload bindings address the weapon in each hand.
	 * A single binding retains simultaneous reload, including left-handed play. */
	if (stereo.paired && stereo.pair_unit == unit_index)
	{
		if (sidearm)
		{
			/* A lone sidearm owns the well and slide. Keep both physical
			 * bindings tied to their original hands when remapping roles. */
			hand = stereo.pair_hand;
			offhand = 1 - hand;
			if (assigned == 3u)
			{
				button_press = (edges & (1u << hand)) != 0;
				reload_down = (pressed & (1u << hand)) != 0;
			}
		}
		else if (assigned == 3u)
		{
			button_press = (edges & (1u << hand)) != 0;
			if (edges & (1u << offhand)) stereo.pair_reload = TRUE;
		}
		else if (button_press) stereo.pair_reload = TRUE;
	}
	if ((stereo.paired && !sidearm) || !config_boolean("vr.manual_reload") ||
		(sidearm && (!frame.hand[hand].aim.valid || !frame.hand[hand].grip.valid ||
			!pair_owned(unit_index, stereo.pair_slot, stereo.pair_weapon))) ||
		(!strcmp(config_string("audio.voice_chat"), "push_to_talk") &&
		 !strcmp(config_string("vr.push_to_talk"), offhand ? "right_grip" : "left_grip")) ||
		!frame.eye[0].valid || !frame.eye[1].valid || !frame.hand[offhand].aim.valid)
		goto unavailable;
	squeeze = frame.hand[offhand].squeeze;
	if (!(squeeze >= 0.f && squeeze <= 1.f)) goto unavailable;
	unit = object_try_and_get_and_verify_type(unit_index, _object_mask_biped);
	if (!unit || unit->object.parent_object_index != NONE || unit->unit.current_weapon_index != selected_slot ||
		TEST_FLAG(*flags, _unit_control_weapon_reload_bit)) goto unavailable;
	weapon_index = sidearm ? stereo.pair_weapon : unit_inventory_get_weapon(unit_index, selected_slot);
	weapon = weapon_try_and_get(weapon_index);
	if (!weapon || (!sidearm && weapon->object.parent_object_index != unit_index)) goto unavailable;
	definition = weapon_definition_get(weapon->definition_index);
	if (definition->weapon.magazines.count != 1) goto unavailable;
	magazine = TAG_BLOCK_GET_ELEMENT(&definition->weapon.magazines, 0, struct weapon_magazine_definition);
	if (magazine->rounds_reloaded <= 0 ||
		(magazine->rounds_reloaded == 1 && magazine->rounds_loaded_maximum > 1) ||
		weapon->weapon.magazines[0].rounds_total <= 0 ||
		weapon->weapon.magazines[0].rounds_loaded >= magazine->rounds_loaded_maximum ||
		weapon->weapon.magazines[0].state == _magazine_reloading ||
		weapon->weapon.magazines[0].state == _magazine_chambering)
		goto unavailable;

	now = game_time_get();
	boolean toggle = config_boolean("vr.grip_toggle");
	boolean same_weapon = stereo.reload_unit == unit_index && stereo.reload_weapon == weapon_index &&
		stereo.reload_reference == frame.reference_serial && stereo.reload_hand == hand;
	unsigned long age = (unsigned long)now - (unsigned long)stereo.reload_tick;
	/* A short grip occlusion must not turn the next slide release into a
	 * draw. Freeze a latched grasp without refreshing the last good tick.
	 * Require neutral again before accepting a release. */
	if (!frame.hand[offhand].grip.valid)
	{
		if (!toggle || !same_weapon || age > VR_MAGAZINE_TRACKING_TICKS ||
			!(stereo.rack_gripped || stereo.reload_held || stereo.reload_spent_held))
			goto unavailable;
		stereo.reload_grip_lost = TRUE;
		stereo.reload_release_armed = FALSE;
		return;
	}
	if (!same_weapon || age > VR_MAGAZINE_TRACKING_TICKS + (stereo.reload_grip_lost ? 1u : 0u) ||
		(stereo.reload_grip_lost && !toggle))
	{
		controller_reload_reset();
		stereo.reload_unit = unit_index;
		stereo.reload_weapon = weapon_index;
		stereo.reload_reference = frame.reference_serial;
		stereo.reload_hand = hand;
	}
	stereo.reload_grip_lost = FALSE;
	stereo.reload_tick = now;
	if (stereo.reload_pending && !stereo.rack_wait)
	{
		if ((unsigned long)now - (unsigned long)stereo.reload_press_tick <= 15)
		{
			if (!sidearm) *flags |= FLAG(_unit_control_weapon_reload_bit);
		}
		else
			stereo.reload_pending = FALSE;
		return;
	}
	if (!stereo.reload_well_valid || stereo.reload_well_weapon != weapon_index || stereo.reload_well_hand != hand ||
		(unsigned long)now - (unsigned long)stereo.reload_well_tick > 4) goto unavailable;
	magazine_visible = stereo.reload_magazine_weapon == weapon_index && stereo.reload_magazine_node != NONE;
	if (magazine_visible)
	{
		/* A tap belongs to Halo. Only a sustained press takes ownership
		 * of a physical magazine. Reset on weapon or tracking changes. */
		if (button_press)
		{
			stereo.reload_button_tick = now;
			stereo.reload_button_wait = TRUE;
			button_press = FALSE;
		}
		if (stereo.reload_button_wait)
		{
			if ((unsigned long)now - (unsigned long)stereo.reload_button_tick >= TICKS_PER_SECOND / 4)
			{
				stereo.reload_button_wait = FALSE;
				button_press = TRUE;
			}
			else if (!reload_down)
			{
				button_press = TRUE;
				goto unavailable;
			}
		}
		/* Retain OpenH1's stick-down gesture alongside right secondary. */
		int turn_hand = vr_openxr_turn_hand();

		/* Like snap turning, the release and press must come from the
		 * same physical stick with continuous valid samples. */
		stick = frame.hand[turn_hand].stick[1];
		if (!(stick >= -1.f && stick <= 1.f))
			stereo.reload_eject_hand = NONE;
		else if (stick > -.3f)
			stereo.reload_eject_hand = (short)turn_hand;
		else if (stereo.reload_eject_hand != turn_hand)
			stereo.reload_eject_hand = NONE;
		else if (stick < -.7f)
		{
			stereo.reload_eject_hand = NONE;
			button_press = TRUE;
		}
		if (button_press && !stereo.reload_ejected && !stereo.rack_wait)
		{
			stereo.reload_button_wait = FALSE;
			stereo.reload_ejected = TRUE;
			if (!toggle) stereo.reload_armed = TRUE;
			vr_openxr_haptic(hand, .3f, .025f);
		}
	}
	else
	{
		stereo.reload_eject_hand = NONE;
		if (button_press && !stereo.rack_wait) goto unavailable;
	}
	button_press = FALSE;
	/* Only latch a successful grasp. A squeeze in empty space must not
	 * pick up a magazine later as the hand passes the pouch. */
	boolean latched = toggle &&
		(stereo.rack_gripped || stereo.reload_held || stereo.reload_spent_held);
	boolean release = squeeze <= .3f;
	if (latched)
	{
		if (release) stereo.reload_release_armed = TRUE;
		release = stereo.reload_release_armed && squeeze > .6f;
		if (stereo.reload_spent_held && !release) return;
	}
	else stereo.reload_release_armed = FALSE;
	if (release)
	{
		if (stereo.rack_wait && stereo.rack_gripped && stereo.rack_complete)
		{
			stereo.rack_wait = FALSE;
			stereo.reload_press_tick = now;
			if (sidearm) stereo.pair_reload = TRUE;
			else *flags |= FLAG(_unit_control_weapon_reload_bit);
			vr_openxr_haptic(hand, .55f, .045f);
		}
		stereo.rack_gripped = stereo.rack_complete = FALSE;
		if (stereo.reload_spent_held)
			stereo.discard_magazine = stereo.reload_spent_removed = TRUE;
		stereo.reload_spent_held = FALSE;
		stereo.reload_armed = !latched;
		stereo.reload_release_armed = FALSE;
		stereo.reload_held = FALSE;
		return;
	}
	boolean grasp = stereo.reload_armed && squeeze > .6f;
	if (!grasp && !stereo.reload_held && !stereo.rack_gripped)
		return;
	/* Toggle tests reach once, at the squeeze edge. Hold keeps its
	 * continuous reach check when the hand moves onto the object. */
	if (toggle && grasp) stereo.reload_armed = FALSE;
	if (sidearm) weapon_axis(hand, frame.hand[hand].aim.orientation, FALSE, pointing);
	else controller_weapon_forward(&frame, pointing);
	weapon_axis(hand, frame.hand[hand].aim.orientation, TRUE, vertical);
	forward = (real_vector3d){ pointing[0], pointing[1], pointing[2] };
	up = (real_vector3d){ vertical[0], vertical[1], vertical[2] };
	if (normalize3d(&forward) <= 0.f) goto unavailable;
	cross_product3d(&forward, &up, &right);
	if (normalize3d(&right) <= 0.f) goto unavailable;
	cross_product3d(&right, &forward, &up);
	float const *origin = sidearm ? frame.hand[hand].grip.position : frame.hand[hand].aim.position;
	for (axis = 0; axis < 3; axis++)
		hand_point[axis] = frame.hand[offhand].grip.position[axis] - origin[axis];
	relative = (real_vector3d){ hand_point[0], hand_point[1], hand_point[2] };
	palm.i = dot_product3d(&relative, &right) - stereo.reload_well.i;
	palm.j = dot_product3d(&relative, &up) - stereo.reload_well.j;
	palm.k = dot_product3d(&relative, &forward) - stereo.reload_well.k;
	quaternion_rotate(frame.hand[offhand].aim.orientation, held_offset, hand_point);
	for (axis = 0; axis < 3; axis++)
		hand_point[axis] += frame.hand[offhand].grip.position[axis] - origin[axis];
	relative = (real_vector3d){ hand_point[0], hand_point[1], hand_point[2] };
	insertion.i = dot_product3d(&relative, &right) - stereo.reload_well.i;
	insertion.j = dot_product3d(&relative, &up) - stereo.reload_well.j;
	insertion.k = dot_product3d(&relative, &forward) - stereo.reload_well.k;
	if (stereo.rack_wait)
	{
		/* Metres in the moving gun frame. Moving both hands together
		 * cannot rack the weapon. Mirror the left bolt for a lefty. */
		name = tag_get_name(weapon->definition_index);
		boolean sniper = name && strstr(name, "sniper");
		real side = sniper ? (hand ? -.07f : .07f) : 0.f;
		if (!valid_real_vector3d(&insertion) || !valid_real_vector3d(&palm)) goto unavailable;
		if (!stereo.rack_gripped)
		{
			/* Preserve the stock grab zone for baked receivers and slides
			 * whose node pivot is not at the gripping surface. */
			real_vector3d reach;
			subtract_vectors3d(&insertion, &stereo.rack_anchor, &reach);
			boolean on_action = stereo.rack_anchor_valid && magnitude_squared3d(&reach) <= .07f * .07f;
			subtract_vectors3d(&palm, &stereo.rack_anchor, &reach);
			if (stereo.rack_anchor_valid && magnitude_squared3d(&reach) <= .07f * .07f)
				on_action = TRUE;
			if (!on_action && (fabsf(insertion.i - side) > (sniper ? .065f : .09f) ||
				insertion.j < .01f || insertion.j > .24f ||
				insertion.k < -.16f || insertion.k > .20f)) return;
			stereo.rack_start = palm;
			stereo.rack_complete = FALSE;
			stereo.rack_travel = 0.f;
			stereo.rack_gripped = TRUE;
			stereo.reload_armed = FALSE;
			vr_openxr_haptic(offhand, .25f, .025f);
			return;
		}
		if (fabsf(palm.i - stereo.rack_start.i) > .10f ||
			fabsf(palm.j - stereo.rack_start.j) > .10f)
		{
			stereo.rack_gripped = FALSE;
			return;
		}
		/* Keep the action under the fingers until grip release. Latch the
		 * full stroke once so small hand tremors cannot undo it. */
		stereo.rack_travel = PIN(stereo.rack_start.k - palm.k, 0.f, sniper ? .12f : .075f);
		if (!stereo.rack_complete && stereo.rack_travel >= .065f)
		{
			stereo.rack_complete = TRUE;
			vr_openxr_haptic(offhand, .35f, .025f);
		}
		return;
	}
	if (grasp)
	{
		real_vector3d spent = insertion;

		if (stereo.support_held) return;
		if (stereo.reload_ejected && !stereo.reload_spent_removed)
		{
			/* Capsule along the dropped magazine from the feed lips to
			 * the exposed plate. Either fingers or palm can catch it. */
			real_vector3d offset = stereo.magazine_offset;
			subtract_vectors3d(&spent, &offset, &spent);
			subtract_vectors3d(&palm, &offset, &palm);
			spent.j -= PIN(spent.j, -.19f, .015f);
			palm.j -= PIN(palm.j, -.19f, .015f);
			if (!(magnitude_squared3d(&spent) < .07f * .07f || magnitude_squared3d(&palm) < .07f * .07f))
				return;
			stereo.reload_armed = FALSE;
			stereo.reload_spent_held = TRUE;
			vr_openxr_haptic(offhand, .35f, .03f);
			return;
		}
		for (axis = 0; axis < 3; axis++)
			hand_point[axis] = frame.hand[offhand].grip.position[axis] -
				(frame.eye[0].position[axis] + frame.eye[1].position[axis]) * 0.5f;
		name = tag_get_name(weapon->definition_index);
		tube = name && (strstr(name, "rocket") || strstr(name, "fuel rod") || strstr(name, "plasma_cannon"));
		real scale = vr_render_avatar_scale(unit_index);
		relative.i = hand_point[0] * stereo.yaw_sin - hand_point[2] * stereo.yaw_cos - scale * pouch[tube][0];
		relative.j = (hand_point[0] * stereo.yaw_cos + hand_point[2] * stereo.yaw_sin) *
			(offhand ? 1.f : -1.f) - scale * pouch[tube][1];
		relative.k = hand_point[1] - scale * pouch[tube][2];
		if (!(magnitude_squared3d(&relative) <= pouch[tube][3] * pouch[tube][3])) return;
		stereo.reload_armed = FALSE;
		stereo.reload_held = TRUE;
		if (magazine_visible)
			stereo.reload_ejected = stereo.reload_spent_removed = TRUE;
		vr_openxr_haptic(offhand, 0.35f, 0.03f);
		return;
	}
	if (!(magnitude_squared3d(&insertion) < 0.07f * 0.07f)) return;
	stereo.reload_held = FALSE;
	stereo.reload_ejected = FALSE;
	stereo.reload_pending = TRUE;
	stereo.reload_armed = FALSE;
	name = tag_get_name(weapon->definition_index);
	stereo.rack_wait = config_boolean("vr.rack_slide") && name &&
		!strstr(name, "rocket") && !strstr(name, "fuel rod") && !strstr(name, "plasma_cannon");
	stereo.reload_press_tick = now;
	if (!stereo.rack_wait)
	{
		if (sidearm) stereo.pair_reload = TRUE;
		else *flags |= FLAG(_unit_control_weapon_reload_bit);
	}
	vr_openxr_haptic(offhand, 0.5f, 0.035f);
	vr_openxr_haptic(hand, 0.3f, 0.025f);
	return;
unavailable:
	if (button_press)
	{
		if (sidearm) stereo.pair_reload = TRUE;
		else *flags |= FLAG(_unit_control_weapon_reload_bit);
	}
	controller_reload_reset();
}

/* Resolve the interaction Halo already offers. Missing seat markers leave
 * the regular Action button available; pointing at another object cannot
 * create an offer or broaden native admission. */
static boolean controller_world_grip_point(struct player_datum const *player, real_point3d *point)
{
	long index = player->action_object_index;
	if (player->action_result == _player_action_result_enter_vehicle)
	{
		struct object_datum const *object = object_try_and_get_and_verify_type(index, _object_mask_vehicle);
		struct unit_definition const *definition;
		struct unit_seat const *seat;
		struct object_marker markers[2];
		if (!object) return FALSE;
		definition = unit_definition_get(object->definition_index);
		if (!definition || !VALID_INDEX(player->action_seat_index, definition->unit.seats.count)) return FALSE;
		seat = TAG_BLOCK_GET_ELEMENT(&definition->unit.seats, player->action_seat_index, struct unit_seat);
		if (!seat->marker_name[0] || object_get_marker_by_name(index, seat->marker_name, markers, NUMBEROF(markers)) != 1)
			return FALSE;
		*point = markers[0].matrix.position;
	}
	else if (player->action_result == _player_action_result_touch_device)
	{
		struct object_datum const *object = object_try_and_get_and_verify_type(index, _object_mask_machine | _object_mask_control);
		if (!object) return FALSE;
		*point = object->object.bounding_sphere_center;
	}
	else return FALSE;
	return valid_real_point3d(point);
}

/* Sweep the open palm once per tick against native item volumes. */
static void controller_touch_sweep(long unit_index, real_point3d const *start,
	real_point3d const *hand, struct vr_openxr_frame const *frame)
{
	struct location location;
	struct collision_result hit;
	real_point3d eye, middle;
	real_vector3d motion, ray;
	long nearby[16];
	short count, i;
	vector_from_points3d(start, hand, &motion);
	real travel = normalize3d(&motion);
	if (!(travel > .003f && travel < .12f) || global_current_collision_user_depth >= MAXIMUM_COLLISION_USER_STACK_DEPTH)
		return;
	/* Query the whole tick, including items passed between endpoints. */
	point_from_line3d(start, &motion, .5f * travel, &middle);
	scenario_location_from_point(&location, &middle);
	if (location.cluster_index == NONE || location.leaf_index == NONE) return;
	count = objects_in_sphere(0, _object_mask_item, &location, &middle,
		.5f * travel + .08f / METRES_PER_WORLD_UNIT, nearby, NUMBEROF(nearby));
	if (!count) return;
	director_camera_deterministic(unit_index, &eye, &ray);
	/* Measure reach from the calibrated visor, including a shorter rig. */
	if (frame) eye.z += tracked_frame_lift(unit_index, frame);
	else
	{
		/* Use the same co-op stature as the remote body. Never take a
		 * collision origin from a guest's reported headset position. */
		struct biped_datum const *body = biped_try_and_get(unit_index);
		if (!body || !valid_real_point3d(&eye)) return;
		real scale = network_coop_avatar_scale(body->unit.player_index);
		if (scale != 1.f)
		{
			real height = eye.z - body->object.position.z;
			if (!(scale >= .50f && scale <= 1.25f && height > 0.f)) return;
			real_vector3d lift = {0.f, 0.f, height * (scale - 1.f)};
			/* Keep the adjusted visor on the host's side of cover. */
			global_current_collision_users[global_current_collision_user_depth++] = _collision_user_aim_assist;
			boolean obstructed = collision_test_vector(_collision_test_for_line_of_sight_flags, &eye, &lift, unit_index, &hit);
			--global_current_collision_user_depth;
			if (obstructed) return;
			eye.z += lift.k;
		}
	}
	if (frame && stereo.floor_space && frame->floor_space && frame->eye[0].valid && frame->eye[1].valid)
		eye.z += (.5f * (frame->eye[0].position[1] + frame->eye[1].position[1]) - stereo.origin[1]) /
			METRES_PER_WORLD_UNIT;
	if (!valid_real_point3d(&eye)) return;
	vector_from_points3d(&eye, hand, &ray);
	if (magnitude_squared3d(&ray) > .45f * .45f) return;
	global_current_collision_users[global_current_collision_user_depth++] = _collision_user_aim_assist;
	boolean blocked = collision_test_vector(_collision_test_for_line_of_sight_flags, &eye, &ray, unit_index, &hit);
	--global_current_collision_user_depth;
	if (blocked) return;
	for (i = 0; i < count; i++)
	{
		struct item_datum *item = item_try_and_get(nearby[i]);
		real_vector3d normal, impulse;
		if (!item || item->object.parent_object_index != NONE ||
			TEST_FLAG(item->item.flags, _item_attached_to_unit_bit) ||
			TEST_FLAG(item->item.flags, _item_does_not_accelerate_bit) ||
			!TEST_FLAG(item->object.flags, _object_connected_to_map_bit)) continue;
		/* First intersection of the moving palm with the item's sphere.
		 * A retreating hand cannot push the item from the far side. */
		vector_from_points3d(start, &item->object.bounding_sphere_center, &normal);
		real along = dot_product3d(&normal, &motion);
		if (!(along > 0.f)) continue;
		real reach = MIN(item->object.bounding_sphere_radius, .12f) + .08f / METRES_PER_WORLD_UNIT;
		real discriminant = reach * reach - magnitude_squared3d(&normal) + along * along;
		if (!(discriminant > 0.f)) continue;
		real entry = along - square_root(discriminant);
		if (entry > travel) continue;
		if (entry > 0.f)
		{
			real_point3d contact;
			point_from_line3d(start, &motion, entry, &contact);
			vector_from_points3d(&contact, &item->object.bounding_sphere_center, &normal);
		}
		if (!(normalize3d(&normal) > _real_epsilon)) continue;
		real closing = travel * dot_product3d(&motion, &normal) - dot_product3d(&item->object.translational_velocity, &normal);
		real response = object_definition_get(item->definition_index)->object.acceleration_scale;
		if (!(closing > 0.f && response > 0.f)) continue;
		scale_vector3d(&normal, MIN(closing * response, .04f), &impulse);
		/* A thin wall can separate overlapping bounding spheres. */
		vector_from_points3d(hand, &item->object.bounding_sphere_center, &ray);
		if (magnitude_squared3d(&ray) > _real_epsilon)
		{
			global_current_collision_users[global_current_collision_user_depth++] = _collision_user_aim_assist;
			blocked = collision_test_vector(_collision_test_for_line_of_sight_flags, hand, &ray, unit_index, &hit);
			--global_current_collision_user_depth;
			if (blocked) continue;
		}
		item_accelerate(nearby[i], &impulse, FALSE);
	}
}

/* A guest supplies consecutive palm samples only. Use the host's feet,
 * visor, native item search and collision geometry. Never accept a target
 * object, velocity or force from the guest. */
void vr_render_remote_touch(struct vr_player_pose const *previous, struct vr_player_pose const *current)
{
	if (game_connection() != _game_connection_network_server || !network_coop_active() ||
		!host_rules_vr_touch() || !previous || previous->unit != current->unit ||
		previous->weapon != current->weapon || previous->sidearm != current->sidearm ||
		((previous->flags ^ current->flags) & (VR_LEFT | VR_STOWED))) return;
	struct biped_datum const *body = biped_try_and_get(current->unit);
	if (!body || body->object.parent_object_index != NONE || TEST_FLAG(body->object.damage_flags, _object_dead_bit))
		return;
	short slot = body->unit.current_weapon_index;
	long weapon = VALID_INDEX(slot, MAXIMUM_WEAPONS_PER_UNIT) ? unit_inventory_get_weapon(current->unit, slot) : NONE;
	if (weapon != current->weapon || unit_inventory_get_must_be_readied_weapon(current->unit) != NONE) return;
	if (current->sidearm != NONE && (weapon == NONE || !host_rules_vr_pair() ||
		pair_candidate(current->unit, unit_inventory_next_weapon(current->unit, slot, 1)) != current->sidearm)) return;
	int main = (current->flags & VR_LEFT) ? 0 : 1;
	for (int side = 0; side < 2; ++side)
	{
		int mask = side ? VR_OPEN_RIGHT : VR_OPEN_LEFT;
		if (!(current->flags & previous->flags & mask)) continue;
		if (side == main ? weapon != NONE && !(current->flags & VR_STOWED) : current->sidearm != NONE) continue;
		real_point3d a = avatar_joint(previous, side+1, body->object.position).position;
		real_point3d b = avatar_joint(current, side+1, body->object.position).position;
		controller_touch_sweep(current->unit, &a, &b, NULL);
	}
}

/* Keep the hands independent. Losing a grip, switching weapons or pausing
 * cannot turn the gap between unrelated samples into a shove. */
void vr_render_player_touch(short local, long unit_index, boolean permitted)
{
	static long previous_unit = NONE, previous_tick, previous_weapon, previous_sidearm;
	static int previous_dominant;
	static boolean previous_stowed;
	static unsigned int reference;
	static real_point3d previous[2];
	static boolean open[2];
	struct vr_openxr_frame frame;
	struct biped_datum const *body;
	if (local != 0) return;
	if (!permitted || !stereo.aim_synced || stereo.aim_unit != unit_index ||
		stereo.support_held || stereo.reload_held || stereo.reload_ejected ||
		stereo.reload_spent_held || stereo.rack_wait || stereo.reload_pending ||
		!config_boolean("vr.world_grip") || (game_connection() != _game_connection_local &&
		 !(game_connection() == _game_connection_network_server && network_coop_active())) ||
		!(body = biped_try_and_get(unit_index)) || body->object.parent_object_index != NONE ||
		TEST_FLAG(body->object.damage_flags, _object_dead_bit) ||
		!vr_openxr_tracking_read(&frame) || frame.reference_serial != stereo.reference_serial ||
		!frame.focused || !frame.should_render)
	{
		previous_unit = NONE;
		return;
	}
	long now = game_time_get();
	boolean same = previous_unit == unit_index && reference == frame.reference_serial;
	if (same && previous_tick == now) return;
	int dominant = vr_openxr_weapon_hand();
	short slot = body->unit.current_weapon_index;
	long weapon = VALID_INDEX(slot, MAXIMUM_WEAPONS_PER_UNIT) ? unit_inventory_get_weapon(unit_index, slot) : NONE;
	boolean stowed = vr_render_stowed(unit_index);
	boolean armed = !stowed && weapon != NONE;
	/* Match the host's remote contact gate. Start a new sweep after
	 * an inventory or hand-role change, including a same-slot swap. */
	long sidearm = stereo.paired ? stereo.pair_weapon : NONE;
	same = same && previous_weapon == weapon && previous_sidearm == sidearm &&
		previous_dominant == dominant && previous_stowed == stowed;
	previous_sidearm = sidearm;
	previous_weapon = weapon;
	previous_dominant = dominant;
	previous_stowed = stowed;
	for (int side = 0; side < 2; ++side)
	{
		boolean continuous = same && previous_tick == now - 1 && open[side];
		open[side] = FALSE;
		if ((side == dominant ? armed : stereo.paired) || !frame.hand[side].grip.valid ||
			!(frame.hand[side].squeeze >= 0.f && frame.hand[side].squeeze <= .3f)) continue;
		real_point3d hand;
		controller_grip_world_position(unit_index, &frame, side, &hand);
		if (!valid_real_point3d(&hand)) continue;
		if (continuous) controller_touch_sweep(unit_index, &previous[side], &hand, &frame);
		open[side] = TRUE;
		previous[side] = hand;
	}
	previous_tick = now;
	previous_unit = unit_index;
	reference = frame.reference_serial;
}

/* OpenH1's offered-weapon swap policy, through the existing native input.
 * Only the current offered world weapon qualifies, including on a client.
 * Reaching for another object never broadens host pickup admission. */
void vr_render_player_grab(short local, long unit_index, boolean permitted, unsigned long *flags)
{
	struct vr_openxr_frame frame;
	struct player_datum *player;
	struct object_datum *weapon;
	real_point3d hand_position, nearest;
	real_vector3d delta, line;
	real along, half_length;
	long now;
	int hand;
	char const *talk;
	boolean reserved;
	boolean weapon_grab = config_boolean("vr.weapon_grab");
	boolean world_grip = config_boolean("vr.world_grip");

	if (local != 0) return;
	if (!flags || !permitted || stereo.reload_held || stereo.reload_ejected || stereo.rack_wait ||
		stereo.reload_button_wait || stereo.reload_pending || (!weapon_grab && !world_grip))
	{
		stereo.grab_armed = FALSE; stereo.grab_unit = stereo.grab_object = NONE; return;
	}
	hand = vr_openxr_weapon_hand();
	talk = config_string("vr.push_to_talk");
	reserved = !strcmp(config_string("audio.voice_chat"), "push_to_talk") &&
		!strcmp(talk, hand ? "right_grip" : "left_grip");
	now = game_time_get();
	if (reserved ||
		!stereo.aim_synced || stereo.aim_unit != unit_index ||
		!vr_openxr_tracking_read(&frame) || !frame.focused || !frame.should_render ||
		frame.reference_serial != stereo.reference_serial || !frame.hand[hand].grip.valid ||
		!(frame.hand[hand].squeeze >= 0.f && frame.hand[hand].squeeze <= 1.f) ||
		!(frame.hand[hand].trigger >= 0.f && frame.hand[hand].trigger <= 0.05f))
	{
		stereo.grab_armed = FALSE; stereo.grab_unit = stereo.grab_object = NONE; return;
	}
	if (stereo.grab_unit != unit_index || stereo.grab_reference != frame.reference_serial || stereo.grab_hand != hand)
	{
		stereo.grab_armed = FALSE; stereo.grab_object = NONE;
		stereo.grab_unit = unit_index; stereo.grab_reference = frame.reference_serial; stereo.grab_hand = hand;
	}
	if (frame.hand[hand].squeeze <= 0.3f)
	{
		stereo.grab_armed = TRUE;
		stereo.grab_target = NONE;
	}
	player = player_try_and_get(local_player_get_player_index(local));
	if (!player || player->unit_index != unit_index) goto unavailable;
	/* The native offer can change between the grip and pickup thresholds.
	 * Never transfer an in-progress squeeze to another object. */
	if (stereo.grab_armed && stereo.grab_target != NONE &&
		stereo.grab_target != player->action_object_index)
		stereo.grab_armed = FALSE;
	if (player->action_result == _player_action_result_enter_vehicle || player->action_result == _player_action_result_touch_device)
	{
		stereo.grab_object = NONE;
		if (!world_grip || !stereo.grab_armed || frame.hand[hand].squeeze <= 0.6f) return;
		stereo.grab_armed = FALSE;
		if (TEST_FLAG(*flags, _unit_control_action_bit) || !controller_world_grip_point(player, &nearest)) return;
		controller_grip_world_position(unit_index, &frame, hand, &hand_position);
		if (valid_real_point3d(&hand_position) && distance3d(&nearest, &hand_position) <= 0.28f / METRES_PER_WORLD_UNIT)
		{
			/* Equipment sampled this same edge earlier in player_control.
			 * The seat or control owns it until the hand opens again. */
			if (stereo.grip_active && stereo.grip_unit == unit_index) stereo.grip_held = FALSE;
			stereo.holster_armed = FALSE;
			*flags |= FLAG(_unit_control_action_bit) | FLAG(UNIT_CONTROL_PORT_ACTION_ONLY_BIT);
		}
		return;
	}
	if (!weapon_grab || (player->action_result != _player_action_result_pickup_weapon &&
		 player->action_result != _player_action_result_swap_for_weapon &&
		 player->action_result != _player_action_result_add_weapon_to_inventory)) goto unavailable;
	weapon = object_try_and_get_and_verify_type(player->action_object_index, _object_mask_weapon);
	if (!weapon || weapon->object.parent_object_index != NONE) goto unavailable;
	controller_grip_world_position(unit_index, &frame, hand, &hand_position);
	line = weapon->object.forward;
	if (!valid_real_point3d(&hand_position) || !valid_real_point3d(&weapon->object.bounding_sphere_center) ||
		!valid_real_vector3d(&line) || !(weapon->object.bounding_sphere_radius >= 0.f) || normalize3d(&line) <= 0.f) goto unavailable;
	/* OpenH1's short capsule through the actual weapon, in native world units. */
	half_length = weapon->object.bounding_sphere_radius * 0.8f;
	vector_from_points3d(&weapon->object.bounding_sphere_center, &hand_position, &delta);
	along = PIN(delta.i * line.i + delta.j * line.j + delta.k * line.k, -half_length, half_length);
	nearest.x = weapon->object.bounding_sphere_center.x + along * line.i;
	nearest.y = weapon->object.bounding_sphere_center.y + along * line.j;
	nearest.z = weapon->object.bounding_sphere_center.z + along * line.k;
	if (!(distance3d(&nearest, &hand_position) <= 0.24f / METRES_PER_WORLD_UNIT)) goto unavailable;
	if (stereo.grab_armed && frame.hand[hand].squeeze > .6f)
	{
		stereo.grab_target = player->action_object_index;
		stereo.holster_armed = FALSE;
	}
	if (stereo.grab_armed && frame.hand[hand].squeeze > .85f)
	{
		stereo.grab_armed = FALSE; stereo.grab_object = player->action_object_index; stereo.grab_until = now + 3;
		if (stereo.grip_active) stereo.grip_held = TRUE;
	}
	if (stereo.grab_object == player->action_object_index && now >= stereo.grab_until - 3 && now < stereo.grab_until)
		*flags |= FLAG(_unit_control_action_bit) | FLAG(_unit_control_swap_weapons_bit);
	return;
unavailable:
	stereo.grab_object = NONE;
	if (frame.hand[hand].squeeze > 0.6f) stereo.grab_armed = FALSE;
}

/* Adapted from OpenH1's halo_vr_aim and vr_aim_converge at the pin above.
   Native shots still originate at Halo's deterministic eye. Converge that
   facing on the controller's hit point, without moving the simulated body. */
/* Head-local motion checks adapted from GoatH1 vr.c::melee_update,
 * 6a9a51f56ea0f787ca42e804a376bac36a9e1e4c (AGPL-3.0-or-later).
 * Detect input here and let native player actions handle the whole attack. */
void vr_render_player_melee(short local, long unit_index, long weapon_index, boolean tracked, unsigned long *flags)
{
	struct vr_openxr_frame frame;
	struct vr_openxr_hand const *weapon_hand;
	float head_delta[3], relative[3], inverse[4];
	float seconds, world_squared = 0.f, relative_squared = 0.f;
	unsigned long const conflicting_actions = FLAG(_unit_control_action_bit) | FLAG(_unit_control_swap_weapons_bit) |
		FLAG(_unit_control_weapon_reload_bit) | FLAG(_unit_control_throw_grenade_bit) |
		FLAG(_unit_control_weapon_primary_trigger_bit) | FLAG(_unit_control_weapon_secondary_trigger_bit) |
		FLAG(_unit_control_crouch_modifier_bit) | FLAG(_unit_control_use_equipment_bit);
	int hand, axis;
	long now;

	if (local != 0) return;
	if (!tracked || weapon_index == NONE || !flags || (*flags & conflicting_actions) ||
		!config_boolean("vr.melee_gesture") || stereo.support_held || stereo.reload_held ||
		vr_render_reload_blocks_fire() || !vr_openxr_tracking_read(&frame) ||
		!frame.focused || !frame.should_render || !frame.eye[0].valid || !frame.eye[1].valid ||
		frame.sample_time <= 0)
		goto unavailable;

	hand = vr_openxr_weapon_hand();
	/* Change the sampled hand only from a released main grip. The existing
	 * hand-change reset prevents measuring a swing between two controllers. */
	if (frame.hand[hand].squeeze >= 0.f && frame.hand[hand].squeeze < .3f &&
		!stereo.paired && !stereo.reload_ejected && !strcmp(config_string("vr.melee_hand"), "either"))
		hand = 1 - hand;
	weapon_hand = &frame.hand[hand];
	if (!weapon_hand->grip.valid || !(weapon_hand->squeeze >= 0.6f && weapon_hand->squeeze <= 1.f) ||
		!(weapon_hand->trigger >= 0.f && weapon_hand->trigger <= 0.05f) ||
		(!strcmp(config_string("audio.voice_chat"), "push_to_talk") &&
		 !strcmp(config_string("vr.push_to_talk"), hand ? "right_grip" : "left_grip")))
		goto unavailable;

	/* Tune the physical controller, even after a weapon handover. */
	float speed = (float)config_real(hand ? "vr.right_melee_speed" : "vr.left_melee_speed");
	if (speed == -1.f) goto unavailable;
	if (!(speed >= 1.f && speed <= 5.f)) speed = 2.3f;
	float relative_speed = speed * (2.1f / 2.3f);
	if (stereo.melee_unit != unit_index || stereo.melee_weapon != weapon_index ||
		stereo.melee_hand != hand || stereo.melee_reference != frame.reference_serial)
		controller_melee_reset();
	now = game_time_get();
	if (stereo.melee_sample_time == frame.sample_time) goto emit;
	for (axis = 0; axis < 3; ++axis)
	{
		head_delta[axis] = weapon_hand->grip.position[axis] -
			0.5f * (frame.eye[0].position[axis] + frame.eye[1].position[axis]);
		inverse[axis] = -frame.eye[0].orientation[axis];
	}
	inverse[3] = frame.eye[0].orientation[3];
	quaternion_rotate(inverse, head_delta, relative);

	seconds = stereo.melee_sample_time ?
		(float)((double)(frame.sample_time - stereo.melee_sample_time) / 1e9) : 0.f;
	for (axis = 0; axis < 3; ++axis)
	{
		float world_step = weapon_hand->grip.position[axis] - stereo.melee_world[axis];
		float relative_step = relative[axis] - stereo.melee_relative[axis];
		world_squared += world_step * world_step;
		relative_squared += relative_step * relative_step;
		stereo.melee_world[axis] = weapon_hand->grip.position[axis];
		stereo.melee_relative[axis] = relative[axis];
	}
	if (seconds <= 0.f || seconds > 0.08f ||
		!(world_squared <= 0.25f * 0.25f && relative_squared <= 0.25f * 0.25f))
		controller_melee_reset();
	else if (world_squared <= seconds * seconds * 0.65f * 0.65f &&
		relative_squared <= seconds * seconds * 0.65f * 0.65f)
	{
		stereo.melee_latched = FALSE;
		stereo.melee_fast_samples = 0;
	}
	else if (!stereo.melee_latched && world_squared >= seconds * seconds * speed * speed &&
		relative_squared >= seconds * seconds * relative_speed * relative_speed)
	{
		if (++stereo.melee_fast_samples == 2)
		{
			stereo.melee_latched = TRUE;
			stereo.melee_press_tick = now;
		}
	}
	else
		stereo.melee_fast_samples = 0;

	stereo.melee_unit = unit_index;
	stereo.melee_weapon = weapon_index;
	stereo.melee_hand = hand;
	stereo.melee_reference = frame.reference_serial;
	stereo.melee_sample_time = frame.sample_time;
emit:
	if (stereo.melee_press_tick == now)
		*flags |= FLAG(_unit_control_use_equipment_bit);
	return;

unavailable:
	controller_melee_reset();
}

boolean vr_render_player_aim(short local_player_index, long unit_index, boolean permitted,
	real previous_yaw, real turn_delta, real_euler_angles2d *facing, real_vector2d *throttle)
{
	struct vr_openxr_frame frame;
	struct unit_datum *unit;
	struct collision_result collision;
	real_point3d eye, origin, point;
	real_vector3d forward, left, up = *global_up3d, offset, direction, ray, from_line, aim, eye_forward;
	float rotated[3], translation[3];
	real distance = 100.0f, along, across, nearest, move_yaw, turn, turn_cos, turn_sin, move_forward;
	short axis;
	boolean hit, allowed;
	int hand = vr_openxr_weapon_hand();

	if (local_player_index != 0)
		return FALSE;
	unit = (struct unit_datum *)object_try_and_get_and_verify_type(unit_index, _object_mask_biped);
	if (stereo.aim_synced && stereo.aim_hand != hand)
	{
		if (stereo.aim_unit == unit_index) facing->yaw = previous_yaw = stereo.body_yaw;
		stereo.aim_synced = FALSE;
		stereo.snap_armed = FALSE;
	}
	int mode = permitted ? vr_openxr_controller_mode() : _vr_stick_aim;
	allowed = mode != _vr_stick_aim && unit &&
		unit->object.parent_object_index == NONE && !TEST_FLAG(unit->object.damage_flags, _object_dead_bit) &&
		unit->unit.player_index == local_player_get_player_index(local_player_index) &&
		director_get_perspective(local_player_index) == _director_perspective_first_person &&
		stereo.origin_valid && vr_openxr_tracking_read(&frame) && frame.focused && frame.should_render &&
		frame.hand[hand].aim.valid && frame.reference_serial == stereo.reference_serial;
	if (allowed)
	{
		if (!stereo.aim_synced || stereo.aim_unit != unit_index)
			stereo.snap_armed = FALSE;
		turn_delta = controller_turn_delta(&frame, turn_delta);
	}
	else
		stereo.snap_armed = FALSE;
	if (permitted && stereo.aim_synced && stereo.aim_unit == unit_index)
		stereo.body_yaw = wrapped_yaw(stereo.body_yaw + turn_delta);
	if (!allowed)
		goto release;
	if (!stereo.aim_synced || stereo.aim_unit != unit_index)
		stereo.body_yaw = wrapped_yaw(previous_yaw + turn_delta);
	if (!stereo.aim_synced || stereo.aim_unit != unit_index) stereo.zoom_time = 0;
	stereo.aim_unit = unit_index;
	stereo.aim_hand = hand;
	stereo.aim_synced = TRUE;
	controller_support_update(&frame, unit_index, unit);
	forward.i = cosine(stereo.body_yaw);
	forward.j = sine(stereo.body_yaw);
	forward.k = 0.0f;
	cross_product3d(&up, &forward, &left);
	director_camera_deterministic(unit_index, &eye, &eye_forward);
	/* While the native throw owns the unit, send only its direction
	 * through the normal facing command. Never send a tracked origin. */
	if (unit->unit.grenade_throw_state == _unit_grenade_throw_wind_up ||
		unit->unit.grenade_throw_state == _unit_grenade_throw_in_hand)
	{
		int connection = game_connection();
		real_point3d grip = eye;
		if ((connection == _game_connection_network_client || connection == _game_connection_network_server) &&
			controller_grenade_pose(unit_index, &frame, &grip, &aim))
			goto apply_facing;
	}
	controller_weapon_forward(&frame, rotated);
	controller_zoom_direction(&frame, unit, rotated, TRUE);
	world_axes(rotated, &forward, &left, &up, &direction);
	/* Direction-only facing skips convergence. Local firing can still
	 * use the tracked muzzle, with the same unmodified network controls. */
	if (!valid_real_vector3d(&direction) || normalize3d(&direction) <= 0.0f)
		goto release;
	if (mode == _vr_direction_aim)
	{
		aim = direction;
		goto apply_facing;
	}
	for (axis = 0; axis < 3; axis++)
		translation[axis] = frame.hand[hand].aim.position[axis] - stereo.origin[axis];
	world_axes(translation, &forward, &left, &up, &offset);
	origin.x = eye.x + offset.i / METRES_PER_WORLD_UNIT;
	origin.y = eye.y + offset.j / METRES_PER_WORLD_UNIT;
	origin.z = eye.z + tracked_frame_lift(unit_index, &frame) + offset.k / METRES_PER_WORLD_UNIT +
		controller_floor_delta(unit_index, &frame, frame.hand[hand].aim.position[1]);
	if (!valid_real_point3d(&origin) ||
		global_current_collision_user_depth >= MAXIMUM_COLLISION_USER_STACK_DEPTH)
		goto release;
	scale_vector3d(&direction, distance, &ray);
	global_current_collision_users[global_current_collision_user_depth++] = _collision_user_aim_assist;
	hit = collision_test_vector(_collision_test_for_line_of_sight_flags | FLAG(_collision_test_objects_bipeds_bit),
		&origin, &ray, object_get_ultimate_parent(unit_index), &collision);
	--global_current_collision_user_depth;
	if (hit)
		distance = distance3d(&origin, &collision.point);
	vector_from_points3d(&origin, &eye, &from_line);
	along = dot_product3d(&from_line, &direction);
	across = (real)sqrt(MAX(magnitude_squared3d(&from_line) - along * along, 0.0f));
	nearest = MAX(1.5f / METRES_PER_WORLD_UNIT, 3.0f * across + along);
	distance = MAX(distance, nearest);
	point.x = origin.x + direction.i * distance;
	point.y = origin.y + direction.j * distance;
	point.z = origin.z + direction.k * distance;
	vector_from_points3d(&eye, &point, &aim);
	if (normalize3d(&aim) <= 0.0f)
		goto release;
apply_facing:
	facing->yaw = arctangent(aim.j, aim.i);
	facing->pitch = arctangent(aim.k, (real)sqrt(aim.i * aim.i + aim.j * aim.j));
	facing->yaw = wrapped_yaw(facing->yaw);
	/* GoatH1 vr.c::halo_vr_aim gets headset yaw from its forward vector in
	 * game axes. Use that same yaw for walking without coupling it to hand
	 * aim. Halo applies the forward/left throttle about the native facing. */
	move_yaw = stereo.body_yaw;
	if (frame.eye[0].valid && frame.eye[1].valid)
	{
		char const *mode = config_string("vr.movement");
		real heading_offset = 0.f;
		int source = !strcmp(mode, "left") ? 0 : !strcmp(mode, "right") ? 1 : NONE;
		static float const pointing[3] = {0.f, 0.f, -1.f};
		headset_horizontal(&frame, rotated);
		if (source != NONE && frame.hand[source].aim.valid)
		{
			float tracked[3];
			quaternion_rotate(frame.hand[source].aim.orientation, pointing, tracked);
			if (tracked[0]*tracked[0] + tracked[2]*tracked[2] > .04f)
			{
				real degrees = (real)config_real("vr.hand_move_angle");
				if (degrees >= -180.f && degrees <= 180.f)
					heading_offset = degrees * ((real)_pi / 180.f);
				memcpy(rotated, tracked, sizeof(tracked));
			}
		}
		world_axes(rotated, &forward, &left, &up, &offset);
		if (valid_real_vector3d(&offset) && offset.i * offset.i + offset.j * offset.j > 0.04f)
			move_yaw = arctangent(offset.j, offset.i) + heading_offset;
	}
	turn = move_yaw - facing->yaw;
	turn_cos = cosine(turn);
	turn_sin = sine(turn);
	move_forward = throttle->i;
	throttle->i = turn_cos * move_forward - turn_sin * throttle->j;
	throttle->j = turn_sin * move_forward + turn_cos * throttle->j;
	return TRUE;
release:
	stereo.snap_armed = FALSE;
	controller_support_reset();
	/* Return native view heading to the body on loss/menu/seat transitions. */
	if (stereo.aim_synced && stereo.aim_unit == unit_index)
	{
		facing->yaw = stereo.body_yaw;
	}
	stereo.aim_synced = FALSE;
	return FALSE;
}

boolean vr_render_frustum_bounds(struct render_camera const *camera, real_rectangle2d *bounds)
{
	struct render_camera const *eye;

	if (!stereo.active || stereo.eye == NONE || camera->mirrored)
		return FALSE;
	eye = &stereo.windows[stereo.eye * 2].render_camera;
	/* Match copies of the actual eye camera, without changing native struct
	   layouts or applying headset projection to shadow/interface cameras. */
	if (memcmp(&camera->position, &eye->position, sizeof(camera->position)) ||
		memcmp(&camera->forward, &eye->forward, sizeof(camera->forward)) ||
		memcmp(&camera->up, &eye->up, sizeof(camera->up)) ||
		memcmp(&camera->viewport_bounds, &eye->viewport_bounds, sizeof(camera->viewport_bounds)) ||
		memcmp(&camera->window_bounds, &eye->window_bounds, sizeof(camera->window_bounds)) ||
		camera->vertical_field_of_view != eye->vertical_field_of_view)
		return FALSE;
	*bounds = stereo.bounds[stereo.eye];
	return TRUE;
}
#endif
