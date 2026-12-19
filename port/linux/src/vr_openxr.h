/* Optional Windows64 OpenXR bridge. Source only, unverified.
   Pose coordinates follow OpenXR: metres, right/up/back, quaternion xyzw.
   Adapted from OpenH1/goath1 port/linux/src/vr_host.h and host/host_vr.c,
   baed77571d53abe32b27434b4ba869f11db00fe9 (AGPL-3.0-or-later).
   Game-facing poses contain no SDK structures. The image interface below is
   used only by the existing platform renderer. */
#ifndef HALO_VR_OPENXR_H
#define HALO_VR_OPENXR_H

#include <stdint.h>

struct vr_openxr_pose
{
	float position[3];
	float orientation[4];
	int valid;
};

enum vr_openxr_button
{
	_vr_button_primary = 1,
	_vr_button_secondary = 2,
	_vr_button_stick = 4,
	_vr_button_menu = 8
};

struct vr_openxr_hand
{
	unsigned int buttons;
	float stick[2];
	float trigger, squeeze;
	struct vr_openxr_pose aim, grip;
};

struct vr_openxr_frame
{
	int should_render, focused;
	/* STAGE positions are in metres above the calibrated room floor. */
	int floor_space;
	/* Camera anchoring resets when a new session or reference is ready. */
	unsigned int reference_serial;
	int64_t sample_time;
	float display_period;
	struct vr_openxr_pose eye[2];
	/* Left, right, up, down angles in radians, from xrLocateViews. */
	float fov[2][4];
	struct vr_openxr_hand hand[2];
};

int vr_openxr_requested(void);
/* Prefer the desktop renderer unless the requested headset passed preflight. */
int vr_openxr_renderer_requested(void);
/* The render thread owns the complete wait/begin/acquire/release/end sequence.
   End every begun frame, even if tracking is invalid or no image is rendered. */
int vr_openxr_frame_begin(struct vr_openxr_frame *frame);
enum vr_openxr_layer
{
	_vr_layer_none,
	_vr_layer_stereo,
	_vr_layer_menu,
	_vr_layer_cinematic
};
/* Menu and cinematic frames reuse eye zero as a head-locked quad; aspect is the native
   desktop canvas width/height, independent of the swapchain's pixel shape. */
void vr_openxr_frame_end(enum vr_openxr_layer layer, float menu_aspect);
void vr_openxr_haptic(int hand, float amplitude, float seconds);
void vr_openxr_motor(int hand, float amplitude, float seconds);
int vr_openxr_running(void);
/* Latest located poses only: no action sync, wait or second pose query. */
int vr_openxr_tracking_read(struct vr_openxr_frame *frame);
/* Same-thread input read from the latest located frame, with fresh actions.
   Returns zero without a running XR session; stale/unfocused input is neutral. */
int vr_openxr_input_read(struct vr_openxr_frame *frame);
/* Physical controllers for logical weapon/turn roles. Named face buttons and
   PTT stay physical. OpenH1 vr.c hands_assign_input/hand_controller, pin above. */
int vr_openxr_menu_active(int native_menu);
enum vr_controller_mode
{
	_vr_stick_aim = 0,
	_vr_hand_aim,
	_vr_direction_aim
};
int vr_openxr_controller_mode(void);
int vr_openxr_weapon_hand(void);
int vr_openxr_pointer_hand(const struct vr_openxr_frame *frame);
void vr_openxr_reserve_driver_grips(int driving);
void vr_openxr_reserve_sidearm_grip(int available);
int vr_openxr_menu_pointer(float *u, float *v, int *click, int *moved);
int vr_openxr_turn_hand(void);
enum vr_face_action
{
	_vr_face_jump = 1,
	_vr_face_switch = 2,
	_vr_face_use = 4,
	_vr_face_reload = 8,
	_vr_face_melee = 16,
	_vr_face_zoom = 32,
	_vr_face_crouch = 64,
	_vr_face_flashlight = 128,
	_vr_face_grenade_type = 256,
	_vr_face_toggle_hud = 512,
	_vr_face_set_height = 1024
};
unsigned int vr_openxr_face_bindings(struct vr_openxr_frame const *frame, unsigned int *assigned, unsigned int *pressed);
unsigned int vr_openxr_face_actions(struct vr_openxr_frame const *frame);
/* Index, middle, ring, little and thumb curls. One validity bit per finger. */
unsigned int vr_openxr_finger_curls(int hand, float curls[5]);

/* Platform renderer only: the VkImage bits accepted by bgfx's existing
   external-texture argument. Runtime ownership remains acquire -> release. */
struct vr_openxr_image
{
	uint64_t handle;
	uint32_t width, height;
	int bgra;
};
int vr_openxr_eye_acquire(int eye, struct vr_openxr_image *image);
void vr_openxr_eye_release(int eye);

/* Existing renderer entry points for the game-side stereo camera adapter.
   Present submits and closes the frame, including skipped/failed eye pairs. */
int xgpu_openxr_frame_begin(struct vr_openxr_frame *frame, int cinematic);
int xgpu_openxr_eye_begin(int eye);
void xgpu_openxr_scope_capture(void);
void xgpu_openxr_scope_draw(const float rect[4]);
void xgpu_openxr_eye_end(void);
/* Borrow the current eye HUD transform for native readout draws. NULL ends the scope. */
void xgpu_openxr_hud_transform(const float *transform);
/* First-person model draw scope; never changes native render-state values. */
void xgpu_openxr_mirrored_draws(int mirrored);

#endif
