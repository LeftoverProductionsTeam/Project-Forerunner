/* Optional OpenXR views through the existing native renderer. UNVERIFIED. */
#ifndef HALO_VR_RENDER_H
#define HALO_VR_RENDER_H

#ifdef HALO_OPENXR
#include "math/real_math.h"
#include "../src/vr_openxr.h"
struct model;
struct render_camera;
struct render_frustum;
struct render_window;
struct observer_result;

/* Returns the existing views unchanged when VR cannot render this frame. */
short vr_render_prepare(struct render_window *windows, short count, struct render_window **prepared);
boolean vr_render_window_begin(struct render_window *window, short *native_window_index);
void vr_render_window_end(struct render_window *window);
void vr_render_finish(void);
boolean vr_render_eye_pass(void);
real vr_render_avatar_scale(long unit_index);
boolean vr_render_vehicle_head(long unit_index, real_point3d *head);
/* Only changes position/orientation while native first-person nodes build. */
boolean vr_render_weapon_camera(struct render_camera *camera);
boolean vr_render_weapon_visible(void);
struct render_window *vr_render_scope_window(struct render_window *windows);
/* TRUE selects sight artwork. FALSE selects visor data, including ammunition. */
boolean vr_render_readouts(boolean sight);
boolean vr_render_scope_pass(void);
boolean vr_render_hud_curved(void);
void vr_render_hud_vertex(float *x, float *y);
void vr_render_waypoint_begin(real x, real y, real w, real h);
real vr_render_readout_size(void);
void vr_render_hud_begin(void);
void vr_render_hud_end(void);
/* OpenH1's dominant-hand reflection, after native render interpolation.
   Draw winding is scoped to the native first-person draw only. */
void vr_render_weapon_nodes(short local_player_index, real_matrix4x3 *nodes, short count);
boolean vr_render_hands_tracked(void);
void vr_render_hands_pose(long hands_model, real_matrix4x3 const *idle, real_matrix4x3 *nodes);
void vr_render_reload_well(short local, long weapon, real_point3d const *point);
void vr_render_support_grip(short local, long weapon, real_point3d const *point);
void vr_render_weapon_draw_begin(void);
void vr_render_weapon_draw_end(void);
real vr_render_body_ceiling(void);
boolean vr_render_leg_frame(long unit_index, real_point3d const *waist, real_vector3d const *body,
	real_point3d const *left_hip, real_point3d const *right_hip, real_point3d const *neck, real_matrix4x3 *transform);
real vr_render_reticle_aspect(void);
/* Scoped to native crosshairs_draw. One world target per frame, projected
   per eye; FALSE from place hides only an aiming bitmap outside its view. */
void vr_render_reticle_begin(short local_player_index, long weapon_index,
	struct render_camera const *camera, struct render_frustum const *frustum);
boolean vr_render_reticle_place(real_point2d *point, real *reticle_scale);
void vr_render_reticle_pivot(real *x, real *y);
unsigned long vr_render_reticle_color(unsigned long color);
void vr_render_reticle_end(void);
boolean vr_render_frustum_bounds(struct render_camera const *camera, real_rectangle2d *bounds);
/* Center of the actual eye cameras, for the existing sound listener only.
   Does not change the observer, simulation or XR frame ownership. */
boolean vr_render_listener(short local_player_index, struct observer_result const *base,
	struct observer_result *listener);
/* Optional on-foot controller aim through native facing; no new wire fields.
   permitted is the native camera/menu/input ownership decision. */
boolean vr_render_player_aim(short local_player_index, long unit_index, boolean permitted,
	real previous_yaw, real turn_delta, real_euler_angles2d *facing, real_vector2d *throttle);
void vr_render_vehicle_look(real_euler_angles2d *delta);
void vr_render_vehicle_steer(long rider, real seconds, real_euler_angles2d *delta, real_vector2d *throttle);
void vr_render_light(short local, boolean tracked, unsigned long *flags);
boolean vr_render_throw(long unit_index, real_point3d *position, real_vector3d *aim);
void vr_render_shot(long player, long weapon);
void vr_render_hit(short local, real amount);
boolean vr_render_pair_input(short local, long unit_index, short selected, boolean permitted, boolean swap, unsigned long *flags);
void vr_render_mount_weapon(struct model const *model, real_matrix4x3 const *grip, real_matrix4x3 *nodes);
void vr_render_muzzle(long weapon, real_point3d const *point);
boolean vr_render_primary_ray(long weapon, long unit, real_point3d *origin, real_vector3d *aim);
boolean vr_render_pair_ray(long weapon, long unit, real_point3d *origin, real_vector3d *aim);
/* Only weapon_update requests (and consumes) remote trigger pressure. */
long vr_render_pair_owner(long weapon, real_vector3d *aim, real *pressure);
boolean vr_render_pair_take_reload(long weapon);
long vr_render_pair_visual_owner(long weapon);
/* Render-only transforms. Never authorize firing or consume a trigger. */
boolean vr_render_weapon_effect_node(long weapon, short node, real_matrix4x3 *out);
boolean vr_render_flash_position(long weapon, long unit, real_point3d *out);
long vr_render_pair_pose(long unit_index, real_matrix4x3 *pose);
void vr_render_reset_aim(void);
void vr_render_player_crouch(short local, long unit_index, boolean tracked, unsigned long *flags);
boolean vr_render_loose_magazine_active(long weapon, long model_index);
boolean vr_render_loose_magazine(long weapon, long model_index, real_matrix4x3 *nodes);
void vr_render_reload_magazine(long weapon, long model_index, real_matrix4x3 *nodes);
boolean vr_render_defer_auto_reload(long weapon);
boolean vr_render_manual_reload_ready(long weapon);
boolean vr_render_physical_reload(long weapon);
boolean vr_render_take_physical_reload(long weapon);
boolean vr_render_reload_blocks_fire(void);
void vr_render_player_reload(short local, long unit_index, boolean tracked, short selected_slot,
	unsigned long *flags);
boolean vr_render_player_holster(short local, long unit_index, boolean permitted, short selected_slot);
/* Relative world-space samples only. No room origin or raw tracking data. */
struct vr_player_pose
{
	long unit, weapon, sidearm, sample;
	short offset[3][3]; /* head, left, right in 1/1024 world units */
	signed char forward[3][3], up[3][3];
	byte slot, flags, trigger, reserved;
};
enum { VR_MAGAZINE_TRACKING_TICKS = 3, VR_MUZZLE_SAMPLE = 1, VR_AIM_TRACKING_TICKS = 3 };
enum { VR_LEFT = 1, VR_STOWED = 2, VR_DROP = 4, VR_RELOAD = 8, VR_OPEN_LEFT = 16, VR_OPEN_RIGHT = 32, VR_MANUAL = 64, VR_SHOT = 128 };
void vr_render_remote_touch(struct vr_player_pose const *previous, struct vr_player_pose const *current);
boolean vr_render_sample(long unit, struct vr_player_pose *pose);
real network_vr_pair_take_trigger(long unit);
boolean network_vr_manual_reload(long unit, long weapon);
boolean network_vr_pair_reload(long unit);
void network_vr_pair_shot(long unit, long weapon, short loaded);
void network_vr_pair_reloading(long unit, long weapon, short ticks);
boolean network_vr_pair_reload_visible(long unit, long weapon);
void vr_render_pair_feedback(long unit, long weapon, int hand, long loaded);
boolean vr_render_other_hand(struct vr_player_pose const *p, long weapon, real_point3d feet,
	real body_scale, real_matrix4x3 *out);
struct vr_player_pose const *network_vr_pose(long unit);
struct vr_player_pose const *network_vr_primary_pose(long unit, long weapon);
void vr_render_avatar(struct vr_player_pose const *pose, long model_index,
	real_matrix4x3 *nodes, long count, real_point3d feet, boolean weapon);
boolean vr_render_equipment(short local, long unit, boolean permitted, boolean swap);
boolean vr_render_stowed(long unit);
boolean vr_render_drop(long unit, long weapon);
void network_vr_drop(long unit, long weapon);
short vr_render_holster_slot(long unit_index, short current);
boolean vr_render_holster_position(boolean hip, boolean authored, real_point3d *target);
/* Optional dominant-grip pickup of the native offered weapon; native actions
   and host admission remain unchanged. No ammunition or inventory grant. */
void vr_render_player_touch(short local, long unit_index, boolean permitted);
void vr_render_player_grab(short local, long unit_index, boolean permitted, unsigned long *flags);
void vr_render_player_melee(short local, long unit_index, long weapon_index, boolean tracked, unsigned long *flags);
#endif
#endif
