/* Native controller mapping and PTT ownership, with located XR actions supplied
 * by a fixture. This exercises no loader, headset, microphone or renderer. */
#include "harness.h"
#include <math.h>
#include <stdint.h>
#include "types.inc"
typedef int BOOL;
typedef short SHORT;
typedef unsigned char BYTE;
typedef unsigned long DWORD;
static struct vr_openxr_frame input;
static BOOL connected = TRUE;
static char const *talk = "off", *voice = "push_to_talk";
static int aim_reads;
static char const *aim_mode="controller",*dominant="right",*swap_sticks="auto",*turn_mode="snap";
static BOOL openxr_layout_known,openxr_layout_wait;
static int openxr_layout_weapon,openxr_layout_turn,openxr_layout_grab,openxr_layout_support;
static unsigned int openxr_layout_reference;
static float standing_trim,floor_trim;
static BOOL rack_enabled,grab_enabled,world_enabled,support_enabled,holsters_enabled,crouch_enabled,reload_enabled;
static BOOL melee_enabled,exchange,toggle,gestures,openxr_swap_armed,blocked;
static char const *movement="head",*melee_hand="dominant";
static int openxr_exchanged,openxr_driver_tick,openxr_sidearm_grip;
static int SDL_GetAtomicInt(int *v){return *v;}
static void SDL_SetAtomicInt(int *v,int x){*v=x;}
static int menu_pointer,window_enabled,lens_enabled,scale_reads;
enum { _grip_steering_none, _grip_steering_wheel, _grip_steering_bars };
static int grip_steering, grip_throttle, dual_wield=1;
enum { _unit_seat_driver_bit = 1, _vehicle_type_human_jeep = 1, _vehicle_type_alien_scout = 4 };
static struct { short vehicle_type; } steering_definition;
#define vehicle_specific_definition_get(index) (&steering_definition)
#define vehicle_datum object_datum
static int config_boolean(char const *name)
{
 if(!strcmp(name,"vr.scope_window"))return window_enabled;
 if(!strcmp(name,"vr.tracked_scope"))return lens_enabled;
 if(!strcmp(name,"vr.menu_pointer"))return menu_pointer;
 if(!strcmp(name,"vr.melee_gesture"))return melee_enabled;
 if(!strcmp(name,"vr.hand_swap"))return exchange;
 if(!strcmp(name,"vr.grip_toggle"))return toggle;
 if(!strcmp(name,"vr.grenade_hand")||!strcmp(name,"vr.head_light"))return gestures;
 if(!strcmp(name,"vr.grip_throttle"))return grip_throttle;
 if(!strcmp(name,"vr.dual_wield"))return dual_wield;
 if(!strcmp(name,"vr.grip_steering"))return grip_steering;
 if(!strcmp(name,"vr.two_handed"))return support_enabled;
 if(!strcmp(name,"vr.world_grip"))return world_enabled;
 if(!strcmp(name,"vr.holsters"))return holsters_enabled;
 if(!strcmp(name,"vr.physical_crouch"))return crouch_enabled;
 if(!strcmp(name,"vr.physical_jump"))return TRUE;
 if(!strcmp(name,"vr.manual_reload"))return reload_enabled;
 if(!strcmp(name,"vr.rack_slide"))return rack_enabled;
 CHECK(!strcmp(name,"vr.weapon_grab"),"unknown boolean %s",name);return grab_enabled;
}
static BOOL openxr_talk_armed, openxr_talk_held;
static BOOL openxr_hud_pressed;
static int openxr_talk_binding, mouse_lock;
static unsigned int openxr_talk_reference;
static unsigned long pad_used_ms;
static unsigned long SDL_GetTicks(void) { return 100; }
static void pthread_mutex_lock(int *lock) {}
static void pthread_mutex_unlock(int *lock) {}
static int vr_openxr_input_read(struct vr_openxr_frame *frame) { *frame = input; return connected; }
static char const *height_mode="standing";
static char const *click_maps[]={"auto","auto"};
static char const *face_maps[]={"use","switch","jump","reload"};
static char const *config_string(char const *name)
{
 if(!strcmp(name,"vr.left_click"))return click_maps[0];
 if(!strcmp(name,"vr.right_click"))return click_maps[1];
 if(!strcmp(name,"vr.left_primary"))return face_maps[0];
 if(!strcmp(name,"vr.left_secondary"))return face_maps[1];
 if(!strcmp(name,"vr.right_primary"))return face_maps[2];
 if(!strcmp(name,"vr.right_secondary"))return face_maps[3];
 if(!strcmp(name,"vr.melee_hand"))return melee_hand;
 if(!strcmp(name,"vr.movement"))return movement;
 if(!strcmp(name,"vr.height"))return height_mode;
 if(!strcmp(name,"vr.push_to_talk"))return talk;
 if(!strcmp(name,"audio.voice_chat"))return voice;
 if(!strcmp(name,"vr.aim")){aim_reads++;return aim_mode;}
 if(!strcmp(name,"vr.dominant_hand"))return dominant;
 if(!strcmp(name,"vr.swap_sticks"))return swap_sticks;
 if(!strcmp(name,"vr.turn"))return turn_mode;
 if(!strcmp(name,"vr.shoulders"))return "0.19,-0.20,-0.07";
 if(!strcmp(name,"vr.weapon_offset"))return "0.15,-0.22,0.30";
 CHECK(FALSE,"unknown setting %s",name);return "";
}
static double config_real(char const *name);
#include "under_test.inc"

/* Bounded native world/math adapters; actual role selection, convergence,
 * weapon-camera calibration, node reflection and cull scope are compiled. */
#define HALO_OPENXR 1
#define ABS(x) ((x)<0?-(x):(x))
#define MAX(a,b) ((a)>(b)?(a):(b))
#define MIN(a,b) ((a)<(b)?(a):(b))
#define VALID_INDEX(i,n) ((i)>=0&&(i)<(n))
#define NUMBEROF(a) (sizeof(a)/sizeof((a)[0]))
#define TICKS_PER_SECOND 30
#define _real_epsilon 0.000001f
#define MAXIMUM_WEAPONS_PER_UNIT 4
#define PIN(v,a,b) ((v)<(a)?(a):((v)>(b)?(b):(v)))
#define _pi 3.14159265358979323846f
#define _2pi (2.0*_pi)
#define METRES_PER_WORLD_UNIT 3.048f
#define _object_mask_biped 1
#define _object_mask_weapon 2
#define _object_mask_vehicle 4
#define _object_mask_machine 8
#define _object_mask_control 16
#define UNIT_CONTROL_PORT_ACTION_ONLY_BIT 15
#define _object_dead_bit 0
#define _object_connected_to_map_bit 1
#define _item_attached_to_unit_bit 0
#define _director_perspective_first_person 0
#define MAXIMUM_COLLISION_USER_STACK_DEPTH 8
#define _collision_user_aim_assist 0
#define _collision_test_for_line_of_sight_flags 0
#define _collision_test_objects_bipeds_bit 0
typedef struct {real scale;union {struct {real_vector3d forward,left,up;real_point3d position;};real n[4][3];};} real_matrix4x3;
typedef struct {real yaw,pitch;} real_euler_angles2d;
typedef struct {real i,j;} real_vector2d;
typedef struct {real x,y;} real_point2d;
struct render_frustum {real shift;};
struct render_camera {real_point3d position;real_vector3d forward,up;struct {short x0,y0,x1,y1;} window_bounds;};
struct unit_datum {struct {long parent_object_index,damage_flags; real_point3d position;long flags,owner_team_index;} object;struct {long player_index;real_vector3d aiming_vector;short current_weapon_index;char grenade_throw_state;long weapon_object_indices[4];short parent_seat_index;struct {short state;} animation;real active_camouflage;} unit;};
struct player_datum {long unit_index;short action_result;long action_object_index;short action_seat_index;int quit_out_of_game,local_player_index;};
struct object_datum {long definition_index;struct {long parent_object_index;real_point3d bounding_sphere_center;real bounding_sphere_radius;real_vector3d forward,up;real_point3d position;struct {int size;} node_matrices;} object;};
struct weapon_magazine {short state,rounds_total,rounds_loaded,state_timer;};
struct weapon_datum {long definition_index;struct {long parent_object_index,flags,owner_player_index;struct {int size;} node_matrices;} object;
 struct {long flags;} item;struct {struct weapon_magazine magazines[1];long control_flags;struct {short firing_effect_index;} triggers[2];} weapon;};
struct weapon_magazine_definition {short rounds_reloaded,rounds_loaded_maximum,flags;};
enum { _trigger_firing_effect=0 };
struct trigger_firing_effect {struct {long index;} effects[3];};
struct weapon_trigger_definition {real charging_time, overloading_time;struct {long index;} projectile;
 struct {short count;struct trigger_firing_effect contents;} firing_effects;};
static int replayed,lit;
static boolean effect_can_replay_weapon_flash(long id){return id==17;}
static void muzzle_lighting_shot(long w,short t){if(w==90&&!t)lit++;}
static void effect_new_from_object(long id,long unit,long weapon,short l,real a,real b,void *c,void *d){
 if(id==17&&unit==42&&weapon==90)replayed++;
}
void weapon_vr_pair_flash(long unit,long weapon_index);
struct weapon_definition {struct {struct {short count;struct weapon_magazine_definition contents;} magazines;
 struct {short count; struct weapon_trigger_definition contents;} triggers;} weapon;struct {struct {long index;} model;} object;};
#define TAG_BLOCK_GET_ELEMENT(block,index,type) (&(block)->contents)
static struct weapon_definition reload_definition;
static struct weapon_datum reload_weapon;
static struct weapon_datum stowed_weapon;
static enum stowed_weapon_mount stowed_mount;
static short next_weapon;
static int haptic_calls, last_haptic_hand = -1;
static struct object_datum offered,held_weapon,offered_vehicle,offered_device;
struct unit_seat {char marker_name[32];long flags;};
struct unit_definition {struct {struct {short count;struct unit_seat contents;} seats;} unit;};
static struct unit_definition vehicle_definition={{{1,{"driver"}}}};
static struct unit_definition *unit_definition_get(long handle){return &vehicle_definition;}
static char const *held_name="weapons\\assault rifle\\assault rifle";
static char const *tag_get_name(long handle){return handle==1?held_name:NULL;}
struct collision_result {real_point3d point;struct {real_vector3d n;} plane;int type;long object_index;};
enum {_object_mask_unit=64,_object_invisible_bit=1,_collision_result_object=1};
static struct unit_datum target_unit;
static int game_team_is_enemy(short a,short b){return a!=b;}
static int game_team_is_ally(short a,short b){return a==b;}
static real hit_metres;
static real_vector3d bounce_plane;
#define _collision_test_for_projectiles_flags 0x1000E9
static struct unit_datum unit={{NONE,0},{1}};
static struct player_datum player={42};
struct biped_datum { long definition_index; struct {long parent_object_index,damage_flags;real_point3d position;} object;
 struct {real crouch;} biped; struct {short current_weapon_index;long player_index;} unit; };
struct biped_definition {struct {real standing_camera_height,crouching_camera_height;} biped;};
static struct biped_datum crouch_biped={0,{NONE,0},{0}};
static struct biped_definition crouch_definition={{0.62f,0.36f}};
static struct biped_datum *biped_try_and_get(long handle){return handle==42?&crouch_biped:NULL;}
static struct biped_definition *biped_definition_get(long handle){return &crouch_definition;}
static real_vector3d world_up={0,0,1};
static real_vector3d const *global_up3d=&world_up;
typedef struct {short x,y;} point2d;
#define SHORT_MIN (-32768)
#define SHORT_MAX 32767
static real hand_move_angle;
static struct {struct {real x0,y0,x1,y1;} bounds[2];BOOL reticle_visible,reticle_scoped;struct {real x,y;} reticle_offset;real reticle_range, reticle_scale;unsigned long reticle_tint;
 BOOL reticle_checked,reticle_valid;long reticle_unit,reticle_weapon;real_point3d reticle_target;
 real jump_height;
	int64_t jump_time;
	int jump_armed, height_locked;
	int64_t render_time;real height_candidate,height_blend;int64_t height_since,height_time;
 BOOL active,inset,readouts,origin_valid,floor_space,aim_synced,snap_armed,height_armed,weapon_camera_valid,weapon_mirrored,weapon_tracking_required,cinematic;
 short eye;long aim_unit;int aim_hand,turn_hand;unsigned int reference_serial;
 real body_yaw,origin[3],yaw_cos,yaw_sin,origin_yaw;struct render_camera weapon_camera;
 BOOL support_pose_valid,free_pose_valid;real_matrix4x3 support_pose,reload_free_pose;real support_curl[5],free_curl[5];
 real_point3d hand_view_origin;real_vector3d hand_body_forward,hand_body_left;
 BOOL grip_active,grip_down,grip_held,grip_switch,grip_toggle,grip_neutral,reload_release_armed,reload_grip_lost;long grip_unit;int grip_hand;unsigned int grip_reference;BOOL grab_armed;long grab_unit,grab_object,grab_until,grab_target;unsigned int grab_reference;int grab_hand;
 BOOL holster_armed,holster_sample;long holster_unit;unsigned int holster_reference;unsigned long holster_time;
 int holster_hand;real_vector3d holster_position;
 BOOL paired,pair_armed,pair_release, pair_reload,pair_grip_neutral;
 long pair_unit,pair_weapon,pair_tick;short pair_slot,pair_hand;real pair_pressure;real_vector3d pair_aim,pair_up,pair_grip_offset;
 BOOL support_armed,support_held;long support_unit,support_weapon,support_tick;unsigned int support_reference;
 int support_hand;boolean muzzle_valid;
	long muzzle_unit, muzzle_weapon, muzzle_tick;
	unsigned int muzzle_reference;
	int muzzle_hand;
	real_vector3d muzzle_offset, muzzle_aim, muzzle_up;
	boolean support_sidearm;
	real support_weight;real_vector3d support_line;
 BOOL support_grip_valid;long support_grip_weapon,support_grip_unit,support_grip_tick;
 unsigned int support_grip_reference;int support_grip_hand;real_point3d support_grip;
 BOOL crouch_armed,crouch_held,crouch_from_head;long crouch_unit;unsigned int crouch_reference;
 BOOL reload_armed,reload_held,reload_pending,reload_well_valid;
	BOOL rack_wait, rack_gripped, rack_complete, rack_anchor_valid;
 real_vector3d rack_anchor, magazine_offset;
 struct {struct render_camera render_camera;} windows[4];
	real_vector3d rack_start;
	real rack_travel;
 short reload_eject_hand;long reload_button_tick;
	unsigned int reload_hands_armed;BOOL reload_button_wait,reload_button_armed,reload_ejected,reload_spent_held,reload_spent_removed,discard_magazine;
 long reload_magazine_weapon,reload_magazine_model;short reload_magazine_node,rack_node;
 long reload_unit,reload_weapon,reload_tick,reload_press_tick,reload_well_weapon,reload_well_tick;
 int reload_hand,reload_well_hand;unsigned int reload_reference;real_vector3d reload_well;
 int64_t zoom_time;
	long zoom_weapon;
	unsigned int zoom_reference;
	real_vector3d zoom_direction;
	boolean zoom_braced;
 short filter_zoom_level;
 float filter_ms;
	int64_t melee_sample_time;long melee_unit,melee_weapon,melee_press_tick;
 unsigned int melee_reference;int melee_hand,melee_fast_samples;BOOL melee_latched;
 float melee_world[3],melee_relative[3];
 boolean hud_drawing,hud_curved;
 float readout_size;
 float hud_centre[2],hud_inverse_width,hud_bend,hud_disparity;
 real_point3d scope_hand;
} stereo;
static long now;
static long game_time_get(void){return now;}
static unsigned long system_milliseconds(void){return now;}
static short unit_inventory_get_must_be_readied_weapon(long handle){return NONE;}
static short unit_inventory_next_weapon(long handle,short slot,short delta){return next_weapon;}
static long unit_inventory_get_weapon(long handle,short slot){return slot==1?90:slot==0&&reload_enabled?88:NONE;}
static struct weapon_datum *weapon_try_and_get(long handle){return handle==90?&stowed_weapon:handle==88?&reload_weapon:NULL;}
static struct weapon_definition *weapon_definition_get(long handle){return &reload_definition;}
static enum stowed_weapon_mount weapon_stowed_mount(struct weapon_definition *definition){return stowed_mount;}
static void vr_openxr_haptic(int hand,float magnitude,float seconds){haptic_calls++;last_haptic_hand=hand;}
static int global_current_collision_user_depth,global_current_collision_users[8];
static BOOL openxr_mirrored_draws;
static unsigned long revision;
static double gun_angles[2][3],turn_speed=1.,direction_ms=-1.,direction_size;
static int angle_reads;
static unsigned long config_changes(void){return revision;}
static int zoom_level=NONE;
static int player_control_get_zoom_level(int slot){return zoom_level;}
static double zoom_ms;
static int ray_calls,projection_calls,settings_reads;
static double sight_depth;
static double light_radius[2]={-1,-1};
static double brace_reach,panel_depth,scope_size=1.;
static double crouch_drop=.35;
static double hip_ms,second_ms=-1,swap_distance=.20,offset_test;
static double melee_speed[2]={2.3,2.3},draw_radius[2]={.20,.20},draw_up,draw_out;
static double config_real(char const *name){
 if(!strcmp(name,"vr.smooth_turn_speed"))return turn_speed;
 if(!strcmp(name,"vr.direction_smoothing"))return direction_ms;
 if(!strcmp(name,"vr.direction_scope_size"))return direction_size;
 if(strstr(name,"_gun_")){
  angle_reads++;
  return gun_angles[strstr(name,"right")!=NULL][strstr(name,"pitch")?0:strstr(name,"yaw")?1:2];
 }
 if(!strcmp(name,"vr.left_melee_speed"))return melee_speed[0];
 if(!strcmp(name,"vr.right_melee_speed"))return melee_speed[1];
 if(!strcmp(name,"vr.left_holster_radius"))return draw_radius[0];
 if(!strcmp(name,"vr.right_holster_radius"))return draw_radius[1];
 if(!strcmp(name,"vr.right_holster_up"))return draw_up;
 if(!strcmp(name,"vr.right_holster_out"))return draw_out;
 if(strstr(name,"_holster_"))return 0;
 if(!strcmp(name,"vr.reticle_distance")){settings_reads++;return sight_depth;}
 if(!strcmp(name,"vr.reticle_scale")){settings_reads++;return 1.5;}
 if(!strcmp(name,"vr.left_light_radius"))return light_radius[0];
 if(!strcmp(name,"vr.right_light_radius"))return light_radius[1];
 if(!strcmp(name,"vr.brace_reach"))return brace_reach;
 if(!strcmp(name,"vr.swap_distance"))return swap_distance;
 if(!strcmp(name,"vr.hip_smoothing"))return hip_ms;
 if(!strcmp(name,"vr.second_zoom_smoothing"))return second_ms;
 if(!strcmp(name,"vr.pistol_forward"))return offset_test;
 if(!strcmp(name,"vr.pistol_up"))return -offset_test;
 if(!strcmp(name,"vr.pistol_right"))return 2*offset_test;
 if(!strcmp(name,"vr.floor_trim"))return floor_trim;
 if(!strcmp(name,"vr.standing_trim"))return standing_trim;
 if(!strcmp(name,"vr.crouch_drop"))return crouch_drop;
 if(!strcmp(name,"vr.hand_move_angle"))return hand_move_angle;
 if(!strcmp(name,"vr.zoom_smoothing"))return zoom_ms;
 if(!strcmp(name,"vr.scope_size")){scale_reads++;return scope_size;}
 if(!strcmp(name,"vr.hud_distance"))return panel_depth;
 if(!strcmp(name,"vr.vehicle_yaw"))return .75;
 if(!strcmp(name,"vr.vehicle_pitch"))return 1.5;
 return 30.0;}
static long local_player_get_player_index(short local){return 1;}
static struct player_datum *player_try_and_get(long handle){return &player;}
static void *object_try_and_get_and_verify_type(long handle,long mask){if(mask==_object_mask_unit&&handle==45)return &target_unit;if(mask==_object_mask_weapon)return handle==77?&offered:(handle==88||handle==89?&held_weapon:NULL);if(mask==_object_mask_vehicle)return handle==100?&offered_vehicle:NULL;if(mask==(_object_mask_machine|_object_mask_control))return handle==101?&offered_device:NULL;return handle==42?&unit:NULL;}
static int director_get_perspective(short local){return 0;}
static int cinematic_in_progress(void){return FALSE;}
static real cosine(real x){return cosf(x);}
static real sine(real x){return sinf(x);}
static real arctangent(real y,real x){return atan2f(y,x);}
static real dot_product3d(real_vector3d const *a,real_vector3d const *b){return a->i*b->i+a->j*b->j+a->k*b->k;}
static void cross_product3d(real_vector3d const *a,real_vector3d const *b,real_vector3d *c){*c=(real_vector3d){a->j*b->k-a->k*b->j,a->k*b->i-a->i*b->k,a->i*b->j-a->j*b->i};}
static void vector_from_points3d(real_point3d const *a,real_point3d const *b,real_vector3d *v){*v=(real_vector3d){b->x-a->x,b->y-a->y,b->z-a->z};}
static real magnitude_squared3d(real_vector3d const *v){return dot_product3d(v,v);}
static real normalize3d(real_vector3d *v){real length=sqrtf(magnitude_squared3d(v));if(length>0){v->i/=length;v->j/=length;v->k/=length;}return length;}
static void scale_vector3d(real_vector3d const *v,real scale,real_vector3d *out){*out=(real_vector3d){v->i*scale,v->j*scale,v->k*scale};}
static real distance3d(real_point3d const *a,real_point3d const *b){real_vector3d v;vector_from_points3d(a,b,&v);return sqrtf(magnitude_squared3d(&v));}
static int valid_real_point3d(real_point3d const *p){return isfinite(p->x)&&isfinite(p->y)&&isfinite(p->z);}
static int valid_real_vector3d(real_vector3d const *v){return isfinite(v->i)&&isfinite(v->j)&&isfinite(v->k);}
static int valid_real_vector3d_axes2(real_vector3d const *a,real_vector3d const *b){
 return valid_real_vector3d(a)&&valid_real_vector3d(b)&&fabsf(dot_product3d(a,a)-1.f)<.001f&&
   fabsf(dot_product3d(b,b)-1.f)<.001f&&fabsf(dot_product3d(a,b))<.001f;
}
static void point_from_line3d(real_point3d const *p,real_vector3d const *v,real s,real_point3d *result){
 *result=(real_point3d){p->x+v->i*s,p->y+v->j*s,p->z+v->k*s};
}
static void matrix4x3_from_point_and_vectors(real_matrix4x3 *m,real_point3d const *p,
 real_vector3d const *f,real_vector3d const *up){
 m->scale=1.f;m->position=*p;m->forward=*f;m->up=*up;cross_product3d(up,f,&m->left);
}
static unsigned int finger_mask;
static float finger_curls[5];
static unsigned int vr_openxr_finger_curls(int hand,float out[5]){
 memcpy(out,finger_curls,sizeof(finger_curls));return finger_mask;
}
static int vr_openxr_tracking_read(struct vr_openxr_frame *frame){*frame=input;return connected;}
static long object_get_ultimate_parent(long object){return object;}
static void unit_get_camera_position(long i,real_point3d *p){*p=(real_point3d){0,0,0};}
static real test_eye_z, test_avatar_scale=1.f;
static real network_coop_avatar_scale(long player){return player==2?test_avatar_scale:1.f;}
static void director_camera_deterministic(long object,real_point3d *eye,real_vector3d *forward){*eye=(real_point3d){0,0,test_eye_z};*forward=(real_vector3d){1,0,0};}
static int vector_queries;
static int block_segment;
static int collision_test_vector(long flags,real_point3d const *p,real_vector3d const *v,long ignore,struct collision_result *hit){vector_queries++;
 if(hit_metres>0&&v->i>90.f){
  hit->point=*p;hit->point.x+=hit_metres/METRES_PER_WORLD_UNIT;
  hit->type=_collision_result_object;hit->object_index=45;return TRUE;
 }
 int stop=blocked||(block_segment&&vector_queries==block_segment);if(stop){hit->plane.n=bounce_plane;hit->point=*p;}return stop;}
struct object_marker { real_matrix4x3 matrix; };
static short authored_marker_count;
static real_point3d authored_marker_position;
static short holster_marker_count;
static real_point3d holster_marker_position;
static char const *holster_marker_name;
static short seat_marker_count;
static real_point3d seat_marker_position;
static short object_get_marker_by_name(long object, char const *name,
    struct object_marker *markers, short capacity)
{
 if(object==100 && !strcmp(name,"driver")) {
  if(seat_marker_count && capacity) markers[0].matrix.position=seat_marker_position;
  return seat_marker_count<capacity?seat_marker_count:capacity;
 }
 if(object!=42 || !holster_marker_name || strcmp(name,holster_marker_name)) return 0;
 if(holster_marker_count && capacity) markers[0].matrix.position=holster_marker_position;
 return holster_marker_count < capacity ? holster_marker_count : capacity;
}
static short first_person_weapon_get_marker_by_name(long weapon, char const *name,
    struct object_marker *markers, short capacity)
{
 if(weapon!=88 || (strcmp(name,"vr_reload") && strcmp(name,"vr_support"))) return 0;
 if(authored_marker_count && capacity) markers[0].matrix.position=authored_marker_position;
 return authored_marker_count < capacity ? authored_marker_count : capacity;
}
#include "cull.inc"
static real tracked_frame_lift(long unit_index, struct vr_openxr_frame const *frame);
static real tracked_eye_lift(long unit_index)
{
	struct vr_openxr_frame frame;
	return tracked_frame_lift(unit_index, stereo.floor_space && vr_openxr_tracking_read(&frame) ? &frame : NULL);
}

static void controller_grip_world_position(long unit_index, struct vr_openxr_frame const *frame, int side, real_point3d *position);
enum { _unit_state_entering_seat=21, _unit_state_exiting_seat };
static int vr_openxr_running(void){return connected;}
static struct unit_datum *unit_get(long i){return i==42?&unit:NULL;}
static struct object_datum *object_get(long i){static struct object_datum empty;return i==100?&offered_vehicle:i==88||i==90?&empty:NULL;}
static void matrix4x3_inverse_transform_point(real_matrix4x3 *m,real_point3d *p,real_point3d *out){
 real_vector3d d={p->x-m->position.x,p->y-m->position.y,p->z-m->position.z};
 *out=(real_point3d){dot_product3d(&m->forward,&d),dot_product3d(&m->left,&d),dot_product3d(&m->up,&d)};
}
static void subtract_vectors3d(real_vector3d const *a,real_vector3d const *b,real_vector3d *out){
 *out=(real_vector3d){a->i-b->i,a->j-b->j,a->k-b->k};
}
static void matrix4x3_rotation_from_axis_and_angle(real_matrix4x3 *m,real_vector3d const *axis,real s,real c){
 *m=(real_matrix4x3){1,{{{c,s,0},{-s,c,0},*axis,{0,0,0}}}};
}
static real_point3d *matrix4x3_transform_point(real_matrix4x3 const *,real_point3d const *,real_point3d *);
enum {_game_connection_local=0,_game_connection_network_client,_game_connection_network_server};
enum {_unit_grenade_throw_idle,_unit_grenade_throw_wind_up,_unit_grenade_throw_in_hand,_unit_grenade_throw_ending};
static int connection;
static int game_connection(void){return connection;}
/* Pose payload and flag values come from vr_render.h. */
static int vr_drops,host_pair;
static long activated_weapon=NONE;
static void object_activate(long item){activated_weapon=item;}
boolean vr_render_stowed(long unit);
boolean vr_render_reload_blocks_fire(void);
#define MAXIMUM_TRACKED_PLAYERS 1
enum { HOST_SENDER=0, _distributed_message_inventories=0 };
static struct player_datum *distributed_player(int slot){return slot==0?&player:NULL;}
static long distributed_living_unit(struct player_datum *p){return p?p->unit_index:NONE;}
static long distributed_host_time,distributed_received_times[1][1];
static int distributed_player_to_byte(long player){return player==NONE?255:0;}
static struct { struct vr_player_pose pose; long received,feedback_tick,reload_unit,reload_weapon,reload_until,reload_tick; } distributed_vr[1];
#define sample_pose distributed_vr[0].pose
static struct vr_player_pose *network_vr_pose(long unit){return &sample_pose;}
static int host_rules_vr_pose(void){return 0;}
static int muzzle_rules,guest_owner=1,guest_pending,guest_region=7,region_ready=1;
static int host_rules_vr_muzzle(void){return muzzle_rules;}
static long distributed_player_machine(int slot){return slot==0?1:NONE;}
static int distributed_machine_has_player(long machine,int slot){return machine==1&&slot==0&&guest_owner;}
static int delta_peer_game_accepts_vr_pose(int machine){return machine==1&&muzzle_rules;}
static int delta_peer_game_machine_pending(int machine){return guest_pending;}
static int distributed_machine_clock_fast(long machine){return 0;}
static int network_regional_independent_bsp_ready(void){return 1;}
static int distributed_machine_replication_bsp_acknowledged(long machine){return region_ready;}
static int distributed_machine_replication_bsp_matches(long machine,short bsp){return guest_region==bsp;}
static short global_structure_bsp_index_get(void){return 7;}
static int manual_host;
static int host_rules_vr_manual(void){return manual_host;}
static int host_rules_vr_touch(void){return world_enabled;}
static int host_rules_vr_pair(void){return host_pair;}
static int vr_render_drop(long unit,long item){vr_drops++;return TRUE;}
static void network_vr_drop(long unit,long item){vr_drops++;}
static int coop_active;
static int network_coop_active(void){return coop_active;}
static boolean weapon_get_projectile_ray(long weapon,short trigger,real_point3d *p,real_vector3d *f){
 ray_calls++;*p=(real_point3d){.2f,-.08f,.3f};*f=(real_vector3d){1,0,0};
 return weapon==88&&trigger==0;
}
static boolean render_camera_world_to_screen(struct render_camera const *c,struct render_frustum const *f,
 real_point3d const *target,real_point2d *point){
 projection_calls++;point->x=320+f->shift;point->y=240;return TRUE;
}
static struct {boolean infinite_ammo;} cheat;
static boolean mcc_campaign_unlimited_ammo(void){return FALSE;}
static struct weapon_datum *weapon_get(long handle){return weapon_try_and_get(handle);}
static struct weapon_magazine *weapon_magazine_get(struct weapon_datum *weapon,short index){
 return index==0?&weapon->weapon.magazines[0]:NULL;
}
static int auto_refills;
static void weapon_magazine_start_reload(long weapon,short index,boolean forced){auto_refills++;}
#define _object_mask_item 32
#define _item_does_not_accelerate_bit 2
#ifndef square_root
#define square_root sqrtf
#endif
struct location {short cluster_index,leaf_index;};
struct item_datum {long definition_index;struct {long parent_object_index,flags;real_point3d bounding_sphere_center;
 real bounding_sphere_radius; real_vector3d translational_velocity;} object;struct {long flags;} item;};
static struct item_datum loose;
struct touch_definition {struct {real acceleration_scale;} object;};
static struct touch_definition loose_definition;
static int pushes;
static real_vector3d pushed;
static void scenario_location_from_point(struct location *location,real_point3d *point){*location=(struct location){0,0};}
static short objects_in_sphere(long classes,long types,struct location *location,real_point3d *point,real radius,long *out,short cap){
 if(!cap||types!=_object_mask_item||distance3d(point,&loose.object.bounding_sphere_center)>radius+loose.object.bounding_sphere_radius)return 0;
 out[0]=55;return 1;
}
static struct item_datum *item_try_and_get(long id){return id==55?&loose:NULL;}
static struct touch_definition *object_definition_get(long id){return &loose_definition;}
static void item_accelerate(long id,real_vector3d *v,boolean explode){pushes+=id==55&&!explode?1:100;pushed=*v;}
enum { _hud_anchor_top_left, _hud_anchor_top_right, _hud_anchor_center };
typedef struct { short x0,y0,x1,y1; } rectangle2d;
static struct { struct { rectangle2d window_bounds,viewport_bounds; } camera; } render;
typedef struct {real alpha;} real_argb_color;
static struct font_header {short ascending_height,descending_height;} hud_font={14,6};
static struct weapon_interface_state sidearm_state;
static int hidden,sidearm_draws;
static char sidearm_text[48];
static boolean hud_combat_readouts_hidden(void){return hidden;}
static long hud_get_font_index(void){return 123;}
static struct font_header *font_definition_get(long i){return &hud_font;}
static void weapon_build_weapon_interface_state(long weapon,struct weapon_interface_state *s){
 CHECK(weapon==90,"offhand read primary");*s=sidearm_state;
}
static void hud_get_text_color(real_argb_color *c){c->alpha=.3f;}
static void draw_string_set_draw_mode(long font,int a,int align,int b,real_argb_color *c){
 CHECK(font==123 && align==2 && c->alpha==1.f,"sidearm font, alignment or opacity");
}
static void rasterizer_draw_string(rectangle2d *r,void *a,void *b,short h,char const *s){
 CHECK(r->x0==10 && r->x1==650 && r->y0==370 && r->y1==390,"viewport-relative placement");
 CHECK(strlen(s)<sizeof(sidearm_text),"offhand text overflow");
 strcpy(sidearm_text,s);sidearm_draws++;
}
#define fast_ftol(x) ((int)roundf(x))
struct model_node {char name[32];short parent_node_index;};
struct model {struct {int count;struct model_node contents[3];} nodes;};
static struct model draw_model={{2,{{"frame gun",NONE},{"frame magazine",0},{"frame slide",0}}}},*model=&draw_model;
#define model_definition_get(index) (&draw_model)
#define MAXIMUM_NODES_PER_MODEL 64
static void negate_vector3d(real_vector3d *v,real_vector3d *out){scale_vector3d(v,-1.f,out);}
static real_matrix4x3 model_node_matrices[3];
static int sidearm_mirrored;
static void matrix4x3_multiply(real_matrix4x3 const *,real_matrix4x3 const *,real_matrix4x3 *);
static void matrix4x3_inverse(real_matrix4x3 const *,real_matrix4x3 *);
static int barrel_count;
static short model_get_marker_by_name(long index,char const *name,byte const *permutations,short const *remap,
 short count,real_matrix4x3 const *nodes,boolean mirror,struct object_marker *out,short capacity){
 if(!barrel_count||count!=2||strcmp(name,"primary trigger")||capacity!=2)return 0;
 out->matrix=nodes[0];
 matrix4x3_transform_point(nodes,&(real_point3d){.056f,0,.024f},&out->matrix.position);
 return barrel_count;
}
static void test_sidearm_bind(real_matrix4x3 *nodes,real_point3d const *p,real_vector3d const *f,real_vector3d const *up){
 real_matrix4x3 origin={1,{{{1,0,0},{0,1,0},{0,0,1},{0,0,0}}}};
 real_matrix4x3 root={1,{{{0,1,0},{-1,0,0},{0,0,1},{.25f,0,0}}}};
 real_matrix4x3 child={1,{{{1,0,0},{0,1,0},{0,0,1},{.125f,0,0}}}};
 if(draw_model.nodes.count==3){
  nodes[0]=nodes[1]=nodes[2]=origin;
  nodes[0].position.z=nodes[1].position.z=.012f;
  nodes[2].position.x=-.0137f;nodes[2].position.z=.0405f;
  return;
 }
 if(p)matrix4x3_from_point_and_vectors(&origin,p,f,up);
 matrix4x3_multiply(&origin,&root,&nodes[0]);matrix4x3_multiply(&nodes[0],&child,&nodes[1]);
}
#define model_get_node_matrices(m,n,p,f,u) test_sidearm_bind(n,p,f,u)
#define render_model(...) (sidearm_mirrored=openxr_mirrored_draws)
struct rendered_particle_datum {long particle_index;};
enum { _particle_datum_attached_to_local_player_bit=0 };
static struct particle_datum {long object_index,flags;short node_index,local_player_index;
 real_point3d position;real_vector3d direction;} test_particle={90,0,0,0,{.056f,0,.024f},{1,0,0}};
static struct rendered_particle_datum test_sprite;
static struct particle_datum *particle_get(long index){return &test_particle;}
static real_matrix4x3 inventory_nodes[2];
static real_matrix4x3 *object_get_node_matrix(long index,short node){return &inventory_nodes[node];}
#define first_person_weapon_get_node_matrix(local,node) (&inventory_nodes[node])
#define object_try_and_get object_get
#define particle_delete(index) ((void)0)
#define particle_render_position(index,p) ((void)0)
struct muzzle_pulse {long weapon,owner;short trigger,profile;};
static struct muzzle_profile {const char *marker;real forward_offset;} muzzle_profiles[1];
#define unit_try_and_get unit_get
#define first_person_weapon_adjust_light(...) FALSE
#include "pose.inc"
#undef first_person_weapon_adjust_light
#undef unit_try_and_get
#undef render_model
#undef model_get_node_matrices

static void reset(void)
{
 memset(&input, 0, sizeof(input));
 input.focused = input.should_render = TRUE;
 input.hand[0].grip.valid = input.hand[1].grip.valid = TRUE;
 input.reference_serial = 1;
 connected = TRUE;
 grab_enabled=world_enabled=support_enabled=holsters_enabled=crouch_enabled=reload_enabled=FALSE;now=100;
 crouch_biped.object.parent_object_index=NONE;
 crouch_biped.biped.crouch=0.f;
 talk = "off";
 voice = "push_to_talk";
 openxr_talk_armed = openxr_talk_held = FALSE;
 openxr_talk_binding = 0;
 openxr_talk_reference = 0;
 aim_mode="controller";dominant="right";swap_sticks="auto";turn_mode="snap";
 openxr_layout_known=openxr_layout_wait=FALSE;
 openxr_layout_reference=0;
 memset(&stereo,0,sizeof(stereo));stereo.eye=NONE;stereo.aim_unit=NONE;
}

static void talk_button(int binding, BOOL down)
{
 input.hand[0].squeeze = input.hand[1].squeeze = 0.f;
 input.hand[0].buttons = input.hand[1].buttons = 0;
 if (binding < 2) input.hand[binding].squeeze = down ? 1.f : 0.f;
 else input.hand[binding - 2].buttons = down ? _vr_button_stick : 0;
}

static int check_arm_tracking(int hand)
{
 const struct render_camera view={{1.f,2.f,3.f},{1.f,0.f,0.f},{0.f,0.f,1.f}};
 dominant=hand?"right":"left";
 stereo.aim_synced=TRUE;stereo.aim_unit=42;stereo.aim_hand=hand;
 stereo.yaw_cos=1.f;stereo.grip_active=TRUE;stereo.grip_unit=42;
 input.hand[hand].aim.valid=input.hand[hand].grip.valid=TRUE;
 input.hand[hand].aim.orientation[3]=input.hand[hand].grip.orientation[3]=1;
 input.hand[hand].aim.position[0]=.3f;input.hand[hand].grip.position[0]=-.15f;
 input.hand[hand].trigger=.4f;input.hand[hand].squeeze=.2f;
 prepare_weapon_camera(&view,&input);
 CHECK(stereo.free_pose_valid&&fabsf(stereo.reload_free_pose.position.y-2.f-.15f/METRES_PER_WORLD_UNIT)<.0001f,
  "empty dominant palm followed hidden weapon instead of grip");
 CHECK(stereo.free_curl[0]==.4f&&stereo.free_curl[2]==.2f,"stowed palm curls");
 stereo.grip_held=TRUE;prepare_weapon_camera(&view,&input);
 CHECK(!stereo.free_pose_valid,"drawn weapon still overrides trigger hand");
 stereo.grip_held=FALSE;input.hand[hand].grip.valid=FALSE;prepare_weapon_camera(&view,&input);
 CHECK(!stereo.free_pose_valid,"lost grip still has a palm");
 real_vector3d world_left={0,1,0};real sign=hand?1.f:-1.f;
 real_matrix4x3 start={1,{{{1,0,0},{0,sign,0},{0,0,1},{0,0,0}}}};
 real_matrix4x3 old=start, target=start, nodes[]={start,start};
 old.position=target.position=(real_point3d){.2f,0,0};
 target.left=(real_vector3d){0,0,sign};target.up=(real_vector3d){0,-1,0};
 arm_reframe(&nodes[1],&old.position,&start.position,&target.position,&old,&target,TRUE);
 CHECK(nodes[1].up.j<-.999f&&nodes[1].left.k*sign>.999f&&nodes[1].forward.i>.999f,"wrist twist did not follow palm");
 for(int i=0;i<3;i++){
  nodes[0]=nodes[1]=start;nodes[1].position=(real_point3d){.1f,sign*.025f,0};
  target.position=(real_point3d){i==0?0.f:i==1?.15f:.31f,0,0};
  avatar_reach(nodes,0,1,&old,&target,start.position,.1f,.1f,sign,&start.forward,&world_left);
  CHECK(nodes[1].position.z<0.f&&nodes[1].position.y*sign>0.f,"elbow crossed torso or reverted to weapon");
  CHECK(distance3d(&start.position,&nodes[0].position)<.017f,"shoulder entered visor");
  for(int j=0;j<2;j++){
   real_vector3d axis;cross_product3d(&nodes[j].forward,&nodes[j].left,&axis);
   CHECK(dot_product3d(&axis,&nodes[j].up)*sign>.999f,"invalid or unmirrored bone frame");
  }
 }
 return 0;
}

static int check_support_pose(int hand)
{
 const struct render_camera view={{1.f,2.f,3.f},{1.f,0.f,0.f},{0.f,0.f,1.f}};
 struct vr_openxr_hand *support=&input.hand[1-hand];
 real_point3d before;
 dominant=hand?"right":"left";
 stereo.aim_synced=TRUE;stereo.aim_unit=42;stereo.aim_hand=hand;
 stereo.yaw_cos=1.f;
 input.hand[hand].aim.valid=TRUE;
 input.hand[hand].aim.orientation[3]=1.f;
 support->grip.valid=TRUE;support->grip.orientation[1]=1.f;
 support->aim.valid=TRUE;support->aim.orientation[3]=1.f;
 support->grip.position[0]=.25f;support->grip.position[1]=.10f;support->grip.position[2]=-.24f;
 support->trigger=.35f;support->squeeze=.55f;
 finger_mask=1u<<1;finger_curls[1]=.85f;
 prepare_weapon_camera(&view,&input);
 CHECK(stereo.weapon_camera_valid && stereo.support_pose_valid,"both tracked poses exist");
 CHECK(fabsf(stereo.support_pose.position.x-(1.f+.24f/METRES_PER_WORLD_UNIT))<.0001f&&
       fabsf(stereo.support_pose.position.y-(2.f-.25f/METRES_PER_WORLD_UNIT))<.0001f,
       "support grip uses the head tracking origin and native axes");
 CHECK(stereo.support_pose.forward.i>.99f,"free hand orientation comes from aim, not the grip-space axes");
 CHECK(fabsf(stereo.support_curl[0]-.35f)<.0001f&&fabsf(stereo.support_curl[1]-.85f)<.0001f&&
       fabsf(stereo.support_curl[2]-.55f)<.0001f,"valid tracked curl and per-finger controller fallback");
 /* Aim and grip can disagree by a handle pitch or a half turn.
    A remote teammate should see the same free palm as the wearer. */
 struct vr_player_pose pose={0};
 stereo.origin_valid=TRUE;stereo.reference_serial=input.reference_serial;
 input.eye[0].valid=input.eye[1].valid=TRUE;
 input.eye[0].orientation[3]=input.eye[1].orientation[3]=1;
 CHECK(vr_render_sample(42,&pose),"missing tracked pose");
 int joint=2-hand;
 CHECK(pose.forward[joint][0]>125,"remote palm followed the controller handle");
 support->grip.orientation[1]=0;
 support->grip.orientation[2]=.258819f;support->grip.orientation[3]=.965926f;
 prepare_weapon_camera(&view,&input);
 CHECK(vr_render_sample(42,&pose)&&
       fabsf(pose.up[joint][1]/127.f-stereo.support_pose.up.j)<.01f&&
       fabsf(pose.up[joint][2]/127.f-stereo.support_pose.up.k)<.01f,
       "remote wrist roll differs from tracked palm");
 support->grip.orientation[2]=support->grip.orientation[3]=0;
 support->grip.orientation[1]=1.f;
 /* Co-op uses the stabilized gun axis and cups the appropriate palm. */
 reload_enabled=TRUE;unit.unit.current_weapon_index=0;unit.unit.weapon_object_indices[0]=88;
 stereo.support_unit=42;stereo.support_weapon=88;stereo.support_reference=input.reference_serial;
 stereo.support_held=stereo.support_sidearm=TRUE;stereo.support_hand=hand;stereo.support_weight=1.f;
 stereo.support_line=(real_vector3d){0,0,-1};
 CHECK(vr_render_sample(42,&pose),"no braced sidearm sample");
 real_point3d feet={0};
 real_point3d cup=avatar_joint(&pose,joint,feet).position,gun=avatar_joint(&pose,hand+1,feet).position;
 CHECK(fabsf(distance3d(&gun,&cup)*METRES_PER_WORLD_UNIT-.083f)<.006f&&
   (hand?cup.y>gun.y:cup.y<gun.y),"co-op pistol support palm floated or crossed");
 stereo.support_sidearm=FALSE;stereo.support_line=(real_vector3d){.6f,0,-.8f};
 prepare_weapon_camera(&view,&input);
 CHECK(vr_render_sample(42,&pose)&&fabsf(pose.forward[hand+1][1]/127.f-stereo.weapon_camera.forward.j)<.01f&&
    fabsf(stereo.weapon_camera.forward.j)>.50f,"peer sees unbraced rifle");
 controller_support_reset();reload_enabled=FALSE;
 /* A physical half turn swaps world sides, never anatomical sides. */
 input.eye[0].orientation[1]=input.eye[1].orientation[1]=1.f;
 input.eye[0].orientation[3]=input.eye[1].orientation[3]=0.f;
 prepare_weapon_camera(&view,&input);
 CHECK(stereo.hand_body_forward.i<-.99f && stereo.hand_body_left.j<-.99f,
       "shoulder frame stayed behind on a physical turn");
 CHECK(stereo.weapon_mirrored==(hand==0),"physical turn changed weapon handedness");
 input.eye[0].orientation[1]=input.eye[1].orientation[1]=0.f;
 input.eye[0].orientation[3]=input.eye[1].orientation[3]=1.f;
 prepare_weapon_camera(&view,&input);
 CHECK(stereo.hand_body_left.j>.99f,"shoulders did not follow return turn");
 before=stereo.support_pose.position;
 input.hand[hand].aim.orientation[1]=.70710678f;
 input.hand[hand].aim.orientation[3]=.70710678f;
 prepare_weapon_camera(&view,&input);
 CHECK(stereo.support_pose_valid && distance3d(&before,&stereo.support_pose.position)<.0001f,
       "aiming the weapon does not drag a free support grip with it");
 support->aim.valid=FALSE;support->grip.position[0]+=.1f;
 prepare_weapon_camera(&view,&input);
 CHECK(stereo.support_pose_valid && stereo.support_pose.forward.i<-.99f &&
       fabsf(stereo.support_pose.position.y-before.y+.1f/METRES_PER_WORLD_UNIT)<.0001f,
       "free hand stopped following a valid grip when only its aim was unavailable");
 CHECK(vr_render_sample(42,&pose)&&pose.forward[joint][0]<-125,"remote grip fallback lost");
 coop_active=host_pair=stereo.paired=TRUE;
 stereo.pair_unit=42;stereo.pair_weapon=90;stereo.pair_hand=1-hand;
 stereo.pair_pressure=1.f;stereo.pair_reload=TRUE;
 support->aim.valid=TRUE;
 CHECK(vr_render_sample(42,&pose)&&pose.sidearm==90&&pose.trigger==255&&
       (pose.flags&VR_RELOAD),"tracked sidearm input missing");
 connection=_game_connection_network_client;
 world_enabled=stereo.grip_active=TRUE;stereo.grip_unit=42;stereo.grip_held=FALSE;
 support->squeeze=input.hand[hand].squeeze=0;
 CHECK(vr_render_sample(42,&pose)&&pose.sidearm==90&&pose.trigger==255&&
       (pose.flags&VR_STOWED)&&(pose.flags&VR_RELOAD)&&
       (pose.flags&(VR_OPEN_LEFT|VR_OPEN_RIGHT))==(hand?VR_OPEN_RIGHT:VR_OPEN_LEFT),
       "stowed primary did not free just its own palm");
 stereo.grip_active=world_enabled=FALSE;connection=_game_connection_local;
 support->aim.valid=FALSE;
 CHECK(vr_render_sample(42,&pose)&&pose.sidearm==NONE&&!pose.trigger&&
       !(pose.flags&VR_RELOAD)&&pose.forward[joint][0]<-125,"grip fallback fired sidearm");
 stereo.paired=FALSE;
 support->grip.valid=FALSE;
 prepare_weapon_camera(&view,&input);
 CHECK(!stereo.support_pose_valid && stereo.weapon_camera_valid,"lose the free pose without losing weapon aim");
 return 0;
}

static int check_tracked_reload(char const *test)
{
 const unsigned long reload_flag=1ul<<_unit_control_weapon_reload_bit;
 unsigned long flags=0;
 int hand=strcmp(test,"left")!=0 && strcmp(test,"eject-left")!=0, offhand=1-hand;
 BOOL tube=!strcmp(test,"tube"), eject=!strncmp(test,"eject",5);
 real side=hand?-1.f:1.f;
 real_point3d well={0.42f/METRES_PER_WORLD_UNIT,
                    -(0.06f+(hand?0.15f:-0.15f))/METRES_PER_WORLD_UNIT,
                    -0.32f/METRES_PER_WORLD_UNIT};
 XINPUT_GAMEPAD pad;

 reload_enabled=TRUE;
 dominant=hand?"right":"left";
 unit.unit.current_weapon_index=0;
 reload_weapon.definition_index=1;
 reload_weapon.object.parent_object_index=42;
 reload_definition.weapon.magazines.count=1;
 reload_definition.weapon.magazines.contents=eject?
  (struct weapon_magazine_definition){12,12}:(struct weapon_magazine_definition){36,36};
 reload_weapon.weapon.magazines[0].rounds_total=90;
 reload_weapon.weapon.magazines[0].rounds_loaded=eject?7:12;
 held_name=eject?"weapons\\pistol":tube?"weapons\\rocket launcher":"weapons\\assault rifle";
 stereo.active=stereo.origin_valid=stereo.aim_synced=stereo.weapon_camera_valid=TRUE;
 stereo.eye=0;stereo.aim_unit=42;stereo.aim_hand=hand;stereo.reference_serial=1;stereo.yaw_cos=1;
 stereo.weapon_mirrored=!hand;
 stereo.weapon_camera.forward.i=1;
 stereo.weapon_camera.up.k=1;
 input.eye[0].valid=input.eye[1].valid=TRUE;
 input.hand[0].aim.valid=input.hand[1].aim.valid=TRUE;
 input.hand[0].aim.orientation[3]=input.hand[1].aim.orientation[3]=1;
 input.hand[offhand].grip.position[0]=side*(tube?0.14f:0.22f);
 input.hand[offhand].grip.position[1]=tube?-0.08f:-0.66f;
 input.hand[offhand].grip.position[2]=tube?0.12f:-0.06f;
 if(!strcmp(test,"short")){
  height_mode="real_size";stereo.height_locked=input.floor_space=stereo.floor_space=TRUE;
  input.eye[0].position[1]=input.eye[1].position[1]=stereo.origin[1]=1.04f;
  float scale=1.04f/(.62f*METRES_PER_WORLD_UNIT);
  for(int i=0;i<3;i++)input.hand[offhand].grip.position[i]*=scale;
  input.hand[offhand].grip.position[1]+=1.04f;
 }
 {
  real_point3d authored;
  BOOL materialized=!strcmp(test,"authored")||!strcmp(test,"authored-miss");
  authored_marker_count=!strcmp(test,"authored-duplicate")?2:materialized||!strcmp(test,"authored-invalid");
  authored_marker_position=well;
  authored_marker_position.z+=0.10f/METRES_PER_WORLD_UNIT;
  if(!strcmp(test,"authored-invalid")) authored_marker_position.z=NAN;
  CHECK(first_person_weapon_authored_point(88, "vr_reload",&authored)==materialized,
      "one finite native point overrides the stock pose");
  if(materialized) well=authored;
 }
 vr_render_reload_well(0,88,&well);
 CHECK(stereo.reload_well_valid && fabsf(stereo.reload_well.i-0.06f)<0.0001f &&
     fabsf(stereo.reload_well.j+((!strcmp(test,"authored")||!strcmp(test,"authored-miss"))?0.f:0.10f))<0.0001f && fabsf(stereo.reload_well.k-0.12f)<0.0001f,
     "pose capture should use the actual mirrored weapon and its camera offset");
 if(eject){stereo.reload_magazine_weapon=88;stereo.reload_magazine_node=5;}
 vr_render_player_reload(0,42,TRUE,0,&flags);
 if(!strcmp(test,"eject")){
  CHECK(vr_render_manual_reload_ready(88)&&!vr_render_manual_reload_ready(89),"local magazine ownership");
  connection=_game_connection_network_server;
  CHECK(!vr_render_manual_reload_ready(88),"network reload must stay authoritative");
  CHECK(!vr_render_defer_auto_reload(88),"competitive automatic refill");
  coop_active=TRUE;
  CHECK(vr_render_defer_auto_reload(88),"host manual reload");
  connection=_game_connection_network_client;
  CHECK(!vr_render_defer_auto_reload(88),"legacy host needs automatic refill");
  manual_host=TRUE;
  CHECK(vr_render_sample(42,&sample_pose)&&(sample_pose.flags&VR_MANUAL),"guest magazine missing");
  CHECK(!vr_render_manual_reload_ready(88),"guest instant refill");
  connection=_game_connection_network_server;
  stereo.aim_synced=FALSE;
  distributed_vr[0].received=now;
  CHECK(vr_render_defer_auto_reload(88),"host ignored guest well");
  sample_pose.weapon=90;
  CHECK(!vr_render_defer_auto_reload(88),"guest weapon mismatch");
  sample_pose.weapon=88;sample_pose.flags|=VR_STOWED;
  CHECK(!vr_render_defer_auto_reload(88),"stowed guest weapon");
  sample_pose.flags=VR_MANUAL;sample_pose.sidearm=90;
  CHECK(!vr_render_defer_auto_reload(88),"paired guest weapon");
  sample_pose.sidearm=NONE;distributed_vr[0].received=now-2;
  CHECK(vr_render_defer_auto_reload(88),"two missing poses started a guest reload");
  distributed_vr[0].received=now-3;
  CHECK(vr_render_defer_auto_reload(88),"guest lost manual reload before local tracking expired");
  sample_pose.flags=0;
  CHECK(!vr_render_defer_auto_reload(88),"guest disabled manual reload");
  sample_pose.flags=VR_MANUAL;distributed_vr[0].received=now-4;
  CHECK(!vr_render_defer_auto_reload(88),"stale guest tracking");
  stereo.aim_synced=TRUE;manual_host=coop_active=FALSE;
  connection=_game_connection_local;
  now+=5;
  CHECK(!vr_render_manual_reload_ready(88),"tracking loss must restore automatic reload");
  now-=5;
 }
 if(eject && strcmp(test,"eject") && strcmp(test,"eject-button") && strcmp(test,"eject-tap")){
  int first=vr_openxr_turn_hand();
  if(!strcmp(test,"eject-hidden")){
   stereo.reload_magazine_node=NONE;
   vr_render_player_reload(0,42,TRUE,0,&flags);
   stereo.reload_magazine_node=5;
  }else if(!strcmp(test,"eject-invalid")){
   input.hand[first].stick[1]=NAN;
   vr_render_player_reload(0,42,TRUE,0,&flags);
  }else{
   swap_sticks=first?"yes":"no";
   CHECK(vr_openxr_turn_hand()!=first,"test must change the turn controller");
  }
  input.hand[vr_openxr_turn_hand()].stick[1]=-.95f;
  vr_render_player_reload(0,42,TRUE,0,&flags);
  CHECK(!stereo.reload_ejected&&!flags&&!haptic_calls,"held stick inherited an unrelated eject edge");
  input.hand[vr_openxr_turn_hand()].stick[1]=0.f;
  vr_render_player_reload(0,42,TRUE,0,&flags);
  input.hand[vr_openxr_turn_hand()].stick[1]=-.95f;
  vr_render_player_reload(0,42,TRUE,0,&flags);
  CHECK(stereo.reload_ejected&&!flags&&haptic_calls==1,"fresh input did not rearm on current controller");
  return 0;
 }
 if(eject){
  if(!strcmp(test,"eject-button")||!strcmp(test,"eject-tap")){
   input.hand[1].buttons=_vr_button_secondary;
   vr_render_player_reload(0,42,TRUE,0,&flags);
   CHECK(!flags&&!stereo.reload_ejected,"press must wait for tap or hold");
   if(!strcmp(test,"eject-tap")){
    input.hand[1].buttons=0;
    vr_render_player_reload(0,42,TRUE,0,&flags);
    CHECK(flags==reload_flag&&!stereo.reload_ejected&&!stereo.reload_pending,"tap requests native reload");
    return 0;
   }
   for(int tick=0;tick<TICKS_PER_SECOND/4;tick++){
    now++;
    vr_render_reload_well(0,88,&well);
    vr_render_player_reload(0,42,TRUE,0,&flags);
   }
   openxr_gamepad_read(&pad,FALSE);
   CHECK(!pad.bAnalogButtons[XINPUT_GAMEPAD_B]&&!pad.bAnalogButtons[XINPUT_GAMEPAD_X],"eject also sent melee or action");
  }else input.hand[vr_openxr_turn_hand()].stick[1]=-.95f;
  vr_render_player_reload(0,42,TRUE,0,&flags);
  CHECK(stereo.reload_ejected&&vr_render_reload_blocks_fire()&&haptic_calls==1&&!flags,
        "stick down ejects a visible magazine once without reloading");
  vr_render_player_reload(0,42,TRUE,0,&flags);
  CHECK(haptic_calls==1,"held eject repeats");
  input.hand[vr_openxr_turn_hand()].stick[1]=0;
  input.hand[offhand].grip.position[0]=.06f;
  input.hand[offhand].grip.position[1]=!strcmp(test,"eject")?-.285f:-.14f;
  input.hand[offhand].grip.position[2]=-.04f;
  input.hand[offhand].squeeze=.95f;
  vr_render_player_reload(0,42,TRUE,0,&flags);
  CHECK(stereo.reload_spent_held&&!stereo.reload_held&&!flags&&haptic_calls==2,
        "offhand grasps the spent magazine without reloading");
  input.hand[offhand].squeeze=0.f;
  vr_render_player_reload(0,42,TRUE,0,&flags);
  CHECK(stereo.reload_spent_removed&&!stereo.reload_spent_held,"released spent magazine was retained");
  input.hand[offhand].grip.position[0]=side*.22f;
  input.hand[offhand].grip.position[1]=-.66f;
  input.hand[offhand].grip.position[2]=-.06f;
 }
 if(!strcmp(test,"rack-toggle-miss")){
  toggle=TRUE;
  input.hand[offhand].squeeze=.95f;
  input.hand[offhand].grip.position[1]=.45f;
  vr_render_player_reload(0,42,TRUE,0,&flags);
  input.hand[offhand].grip.position[1]=-.66f;
  vr_render_player_reload(0,42,TRUE,0,&flags);
  CHECK(!flags&&!stereo.reload_held&&!haptic_calls,"empty squeeze picked up while passing the pouch");
  input.hand[offhand].squeeze=0;
  vr_render_player_reload(0,42,TRUE,0,&flags);
 }
 openxr_gamepad_read(&pad,FALSE);
 input.hand[offhand].squeeze=0.95f;
 input.hand[offhand].buttons=_vr_button_primary;
 openxr_gamepad_read(&pad,FALSE);
 CHECK(!pad.bAnalogButtons[XINPUT_GAMEPAD_WHITE] &&
     pad.bAnalogButtons[offhand?XINPUT_GAMEPAD_A:XINPUT_GAMEPAD_X],
     "reload reserves the offhand squeeze but leaves its face button");
 vr_render_player_reload(0,42,TRUE,0,&flags);
 CHECK(stereo.reload_held && !flags && haptic_calls==(eject?3:1),"pouch pickup must cue once without reloading");

 if(!strcmp(test,"rack-toggle")||!strcmp(test,"rack-toggle-miss")){
  toggle=TRUE;
  input.hand[offhand].squeeze=0;
  vr_render_player_reload(0,42,TRUE,0,&flags);
  CHECK(stereo.reload_held,"toggle dropped live magazine");
 }
 input.hand[offhand].grip.position[0]=0.06f;
 input.hand[offhand].grip.position[1]=!strcmp(test,"authored")?0.f:-0.10f;
 input.hand[offhand].grip.position[2]=-0.04f;
 if(!strcmp(test,"short")){
  input.hand[hand].aim.position[1]=.85f;
  input.hand[offhand].grip.position[1]+=.85f;
 }
 if(!strcmp(test,"untracked")) input.hand[offhand].aim.valid=FALSE;
 else if(!strcmp(test,"reference")) input.reference_serial=stereo.reference_serial=2;
 else if(!strcmp(test,"rebind")) dominant="left";
 else if(!strcmp(test,"seat")) unit.object.parent_object_index=50;
 else if(!strcmp(test,"voice")) talk="left_grip";
 else if(!strcmp(test,"native")) flags=reload_flag;
 else if(!strcmp(test,"released")) input.hand[offhand].squeeze=0.f;
 else if(!strcmp(test,"ammo")) reload_weapon.weapon.magazines[0].rounds_total=0;
 else if(!strcmp(test,"shell")) reload_definition.weapon.magazines.contents.rounds_reloaded=1;
 else if(!strcmp(test,"stale")) stereo.reload_well_tick-=5;
 else if(!strcmp(test,"off")) reload_enabled=FALSE;
 else if(!strcmp(test,"outside")) input.hand[offhand].grip.position[0]+=0.10f;
 rack_enabled=!strncmp(test,"rack",4);
 if(rack_enabled)held_name=!strcmp(test,"rack-sniper")?"weapons\\sniper rifle":"weapons\\pistol";
 now++;
 vr_render_player_reload(0,42,TRUE,!strcmp(test,"switched")?1:0,&flags);
 if(rack_enabled){
  CHECK(!flags&&stereo.rack_wait&&vr_render_reload_blocks_fire()&&!vr_render_physical_reload(88),"rack skipped");
  input.hand[offhand].squeeze=0;
  vr_render_player_reload(0,42,TRUE,0,&flags);
  input.hand[offhand].grip.position[1]+=.10f;
  input.hand[offhand].squeeze=1;
  if(!strcmp(test,"rack-sniper"))input.hand[offhand].grip.position[0]-=.07f;
  if(!strcmp(test,"rack-rigged")){
   real_point3d action=well;
   action.z+=.10f/METRES_PER_WORLD_UNIT;
   action.x+=.28f/METRES_PER_WORLD_UNIT;
   reload_action_anchor(88,&action);
   CHECK(!stereo.rack_anchor_valid,"stale well accepted");
   vr_render_reload_well(0,88,&well);
   reload_action_anchor(88,&action);
   CHECK(stereo.rack_anchor_valid&&fabsf(stereo.rack_anchor.k-.28f)<.0001f,"rigged action not tracked");
   input.hand[offhand].grip.position[2]-=.28f;
  }
  if(!strcmp(test,"rack-toggle-miss")){
   input.hand[offhand].grip.position[0]+=.5f;
   vr_render_player_reload(0,42,TRUE,0,&flags);
   input.hand[offhand].grip.position[0]-=.5f;
   vr_render_player_reload(0,42,TRUE,0,&flags);
   CHECK(!flags&&!stereo.rack_gripped,"empty squeeze latched the slide");
   input.hand[offhand].squeeze=0;
   vr_render_player_reload(0,42,TRUE,0,&flags);
   input.hand[offhand].squeeze=1;
  }
  vr_render_player_reload(0,42,TRUE,0,&flags);
  CHECK(!flags&&stereo.rack_gripped,"missed slide");
  input.hand[offhand].grip.position[2]+=.04f;
  vr_render_player_reload(0,42,TRUE,0,&flags);
  CHECK(!flags&&stereo.rack_wait&&fabsf(stereo.rack_travel-.04f)<.001f,"short pull lost slide motion or chambered");
  input.hand[offhand].grip.position[2]+=.04f;
  vr_render_player_reload(0,42,TRUE,0,&flags);
  CHECK(!flags && stereo.rack_gripped && stereo.rack_wait && stereo.rack_complete,"charging handle released itself");
  vr_render_player_reload(0,42,TRUE,0,&flags);
  CHECK(!flags && stereo.rack_travel>=.065f,"held bolt sprang forward");
  input.hand[offhand].squeeze=0.f;
  vr_render_player_reload(0,42,TRUE,0,&flags);
  if(toggle){
   CHECK(stereo.rack_gripped&&!flags,"toggle released handle early");
   input.hand[offhand].squeeze=1.f;
   vr_render_player_reload(0,42,TRUE,0,&flags);
  }
  CHECK(flags==reload_flag&&vr_render_physical_reload(88)&&!vr_render_physical_reload(89),"full pull lost reload");
  stereo.active=FALSE;stereo.eye=NONE; /* vr_render_finish precedes weapon simulation */
  CHECK(!vr_render_take_physical_reload(89),"wrong gun consumed insertion");
  reload_weapon.item.flags=FLAG(1);
  for(int attempt=0;attempt<2;attempt++){
   if(vr_render_take_physical_reload(88)){
    weapon_magazine_finish_reload(88,0);
    weapon_magazine_idle(88,0);
   }
  }
  CHECK(reload_weapon.weapon.magazines[0].rounds_loaded==36&&
        reload_weapon.weapon.magazines[0].rounds_total==66&&
        reload_weapon.weapon.magazines[0].state==_magazine_idle&&
        !auto_refills&&!vr_render_reload_blocks_fire(),"charge must load 24 rounds once and restore firing");
  return 0;
 }
 if(!strcmp(test,"right")||!strcmp(test,"left")||!strcmp(test,"short")||tube||eject||!strcmp(test,"expiry")||
    !strcmp(test,"authored")||!strcmp(test,"authored-duplicate")||!strcmp(test,"authored-invalid"))
 {
  int tick;
  CHECK(flags==reload_flag && haptic_calls==(eject?5:3) && !stereo.reload_held,"one insertion requests the native reload");
  if(!strcmp(test,"expiry"))
  {
   for(tick=1;tick<=16;tick++)
   {
    now++;flags=0;
    vr_render_player_reload(0,42,TRUE,0,&flags);
    CHECK(flags==(tick<=15?reload_flag:0),"reload request bounded to the upstream retry interval");
   }
  }
  else
  {
   reload_weapon.weapon.magazines[0].state=_magazine_reloading;
   now++;flags=0;
   vr_render_player_reload(0,42,TRUE,0,&flags);
   CHECK(!flags && !stereo.reload_pending && haptic_calls==(eject?5:3),"native reload consumes the request");
  }
 }
 else
 {
  CHECK(flags==(!strcmp(test,"native")?reload_flag:0) && !stereo.reload_pending && haptic_calls==1,
      "invalid or interrupted tracking must not request a reload");
 }
 return 0;
}

static int check_walking_direction(char const *test)
{
 real_euler_angles2d facing={0,0};
 real_vector2d throttle={1.f,0.f}, expected={1.f,0.f}, motion;
 real half_turn=0.f;
 int axis=1, eye;
 stereo.origin_valid=TRUE;stereo.reference_serial=1;stereo.yaw_cos=1;
 input.hand[1].aim.valid=TRUE;
 input.hand[1].aim.orientation[1]=-.70710678f;
 input.hand[1].aim.orientation[3]=.70710678f;
 if(!strcmp(test,"left")) {half_turn=.70710678f;expected=(real_vector2d){0.f,1.f};}
 if(!strcmp(test,"right")) {half_turn=-.70710678f;expected=(real_vector2d){0.f,-1.f};}
 if(!strcmp(test,"strafe"))
 {
  half_turn=.70710678f;throttle=(real_vector2d){0.f,1.f};
  expected=(real_vector2d){-1.f,0.f};
 }
 if(!strcmp(test,"vertical")) {half_turn=-.70710678f;axis=0;}
 for(eye=0;eye<2;eye++)
 {
  input.eye[eye].valid=TRUE;
  input.eye[eye].orientation[axis]=half_turn;
  input.eye[eye].orientation[3]=sqrtf(1.f-half_turn*half_turn);
  if(!strcmp(test,"down-left") || !strcmp(test,"up-right") || !strcmp(test,"past-down")) {
   /* Head yaw +/-90 followed by pitch to vertical or just beyond it. */
   float side=!strcmp(test,"up-right")?-1.f:1.f;
   float pitch=!strcmp(test,"past-down")?100.f:90.f;
   float s=.70710678f*sinf(pitch*_pi/360.f), c=.70710678f*cosf(pitch*_pi/360.f);
   input.eye[eye].orientation[0]=-s*side;input.eye[eye].orientation[1]=c*side;
   input.eye[eye].orientation[2]=s;input.eye[eye].orientation[3]=c;
   throttle=(real_vector2d){.6f,.8f};expected=(real_vector2d){-.8f*side,.6f*side};
  }
 }
 real_vector2d stick=throttle;
 CHECK(vr_render_player_aim(0,42,TRUE,0.f,0.f,&facing,&throttle),"tracked aim must remain active");
 CHECK(sinf(facing.yaw)<-.99f,"movement must leave the weapon aimed independently to the right");
 motion.i=cosf(facing.yaw)*throttle.i-sinf(facing.yaw)*throttle.j;
 motion.j=sinf(facing.yaw)*throttle.i+cosf(facing.yaw)*throttle.j;
 CHECK(fabsf(motion.i-expected.i)<.001f && fabsf(motion.j-expected.j)<.001f,
     "native forward/strafe must project into the headset's horizontal view");
 recenter(&input);
 CHECK(vr_render_player_aim(0,42,TRUE,facing.yaw,0.f,&facing,&stick),"lost aim on recenter");
 motion.i=cosf(facing.yaw)*stick.i-sinf(facing.yaw)*stick.j;
 motion.j=sinf(facing.yaw)*stick.i+cosf(facing.yaw)*stick.j;
 CHECK(fabsf(motion.i-expected.i)<.001f && fabsf(motion.j-expected.j)<.001f &&
       sinf(facing.yaw)<-.99f,"recenter rotated world movement or aim");
 return 0;
}

static int check_tracked_melee(char const *test)
{
 BOOL should_attack = !strcmp(test,"right") || !strcmp(test,"left");
 BOOL tracked = strcmp(test,"seat") != 0;
 unsigned long flags = 0, native_flags = 0, melee_flag = FLAG(_unit_control_use_equipment_bit);
 long weapon = 88;
 int hand, sample;
 dominant = !strcmp(test,"left") ? "left" : "right";
 hand = vr_openxr_weapon_hand();
 if(!strcmp(test,"free")||!strcmp(test,"free-default")||!strcmp(test,"free-paired")){
  hand=1-hand;should_attack=!strcmp(test,"free");stereo.paired=!strcmp(test,"free-paired");
  if(strcmp(test,"free-default"))melee_hand="either";
 }
 if(!strcmp(test,"disabled-hand"))melee_speed[hand]=-1;
 if(!strcmp(test,"slow"))melee_speed[hand]=4;
 if(!strcmp(test,"other-off")){melee_speed[1-hand]=-1;should_attack=TRUE;}
 if(!strcmp(test,"light")){melee_speed[hand]=1.5;should_attack=TRUE;}
 melee_enabled = strcmp(test,"desktop") != 0;
 input.eye[0].valid = input.eye[1].valid = TRUE;
 input.eye[0].orientation[3] = input.eye[1].orientation[3] = 1.f;
 input.hand[hand].grip.valid = TRUE;
 input.hand[hand].squeeze = strcmp(test,"ungripped") ? 1.f : 0.f;
 if(!strcmp(test,"ptt")) talk = "right_grip";
 if(!strcmp(test,"support")) stereo.support_held = TRUE;
 if(!strcmp(test,"reload")) stereo.reload_ejected = TRUE;
 if(!strcmp(test,"crouch")) native_flags = FLAG(_unit_control_crouch_modifier_bit);

 controller_melee_reset();
 input.sample_time = 1000000000;
 now = 1;
 vr_render_player_melee(0, 42, weapon, tracked, &flags);
 CHECK(!flags,"motion emitted before a fresh sample");
 for(sample=0; sample<2; ++sample) {
  float movement = !strcmp(test,"jump") ? 0.36f : !strcmp(test,"light") ? .06f : 0.09f;
  input.hand[hand].grip.position[0] += movement;
  if(!strcmp(test,"head-motion")) {
   input.eye[0].position[0] += movement;
   input.eye[1].position[0] += movement;
  }
  if(strcmp(test,"stale")) input.sample_time += 30000000;
  if(sample==1 && !strcmp(test,"tracking")) input.hand[hand].grip.valid=FALSE;
  if(sample==1 && !strcmp(test,"swap")) weapon=90;
  if(sample==1 && !strcmp(test,"recenter")) ++input.reference_serial;
  now++;
  flags = native_flags;
  vr_render_player_melee(0,42,weapon,tracked,&flags);
  CHECK(flags == (native_flags | ((sample==1 && should_attack) ? melee_flag : 0)),
        "native melee pulse did not match fresh tracked movement and input ownership");
 }

 if(should_attack) {
  flags = 0;
  vr_render_player_melee(0,42,weapon,tracked,&flags);
  CHECK(flags == melee_flag,"a new input read in the same game tick lost the pulse");
  now++;
  flags = 0;
  vr_render_player_melee(0,42,weapon,tracked,&flags);
  CHECK(!flags,"same tracked sample repeated the pulse in a new tick");
  input.sample_time += 30000000;
  input.hand[hand].grip.position[0] += .09f;
  vr_render_player_melee(0,42,weapon,tracked,&flags);
  CHECK(!flags,"continued movement repeated the pulse");
  ++now;
  input.sample_time += 30000000;
  vr_render_player_melee(0,42,weapon,tracked,&flags);
  for(sample=0; sample<2; ++sample) {
   ++now;
   input.sample_time += 30000000;
   input.hand[hand].grip.position[0] -= .09f;
   vr_render_player_melee(0,42,weapon,tracked,&flags);
  }
  CHECK(flags == melee_flag,"settled hand did not rearm for the next gesture");
 }
 return 0;
}

int main(int argc, char **argv)
{
 char const *case_name = argv[1];
 XINPUT_GAMEPAD pad, neutral;
 int binding;
 static char const *bindings[] = { "left_grip", "right_grip", "left_stick", "right_stick" };
 reset();
 memset(&neutral, 0, sizeof(neutral));
 if(!strncmp(case_name,"melee-",6)) return check_tracked_melee(case_name+6);
 if(!strncmp(case_name,"reload-",7)) return check_tracked_reload(case_name+7);
 if(!strncmp(case_name,"walk-",5)) return check_walking_direction(case_name+5);
 if(!strcmp(case_name,"arms-right"))return check_arm_tracking(1);
 if(!strcmp(case_name,"arms-left"))return check_arm_tracking(0);
 if(!strcmp(case_name,"pose-support-right")) return check_support_pose(1);
 if(!strcmp(case_name,"pose-support-left")) return check_support_pose(0);
 if(!strncmp(case_name,"coop-muzzle-",12)){
  int hand=!strcmp(case_name+12,"right");
  dominant=hand?"right":"left";now=50;
  real_point3d tip={.22f,hand?-.08f:.08f,.12f},start={0};
  real_vector3d aim={0};
  connection=_game_connection_network_client;coop_active=reload_enabled=TRUE;
  unit.object.parent_object_index=NONE;unit.unit.current_weapon_index=0;unit.unit.player_index=2;
  unit.unit.weapon_object_indices[0]=88;unit.unit.aiming_vector=(real_vector3d){1,0,0};
  stereo.reference_serial=input.reference_serial;
  stereo.aim_unit=42;stereo.eye=0;stereo.aim_synced=stereo.origin_valid=TRUE;stereo.aim_hand=hand;
  stereo.yaw_cos=1.f;
  stereo.weapon_camera_valid=stereo.weapon_tracking_required=TRUE;
  stereo.weapon_camera.forward=unit.unit.aiming_vector;stereo.weapon_camera.up=(real_vector3d){0,0,1};
  input.eye[0].valid=input.eye[1].valid=TRUE;
  input.eye[0].orientation[3]=input.eye[1].orientation[3]=1;
  for(int j=0;j<2;j++){
   input.hand[j].aim.valid=input.hand[j].grip.valid=TRUE;
   input.hand[j].aim.orientation[3]=input.hand[j].grip.orientation[3]=1;
  }
  barrel_count=1;test_avatar_scale=.8f;
  vr_render_muzzle(88,&tip);
  CHECK(vr_render_sample(42,&sample_pose)&&!sample_pose.reserved,"legacy host got muzzle");
  CHECK(!vr_render_primary_ray(88,42,&start,&aim),"legacy prediction changed");
  muzzle_rules=TRUE;
  CHECK(vr_render_sample(42,&sample_pose)&&sample_pose.reserved==VR_MUZZLE_SAMPLE,"guest did not publish grip");
  CHECK(vr_render_primary_ray(88,42,&start,&aim)&&distance3d(&start,&tip)<.0001f,"guest sight missed tip");
  connection=_game_connection_network_server;stereo.muzzle_valid=FALSE;
  struct vr_player_pose wire=sample_pose;
  memset(distributed_vr,0,sizeof(distributed_vr));
  wire.sample=now;
  distributed_vr_receive(2,11,&wire);
  CHECK(sample_pose.unit!=42,"unowned pose accepted");
  struct vr_player_pose bad=wire;
  bad.offset[hand+1][1]=1800;
  distributed_vr_receive(1,11,&bad);
  CHECK(sample_pose.unit!=42,"out of bounds pose accepted");
  bad=wire;bad.reserved=2;
  distributed_vr_receive(1,11,&bad);
  CHECK(sample_pose.unit!=42,"unknown pose extension accepted");
  wire.sample=now-VR_AIM_TRACKING_TICKS-1;
  distributed_vr_receive(1,11,&wire);
  CHECK(sample_pose.unit==42&&!sample_pose.reserved&&!vr_render_primary_ray(88,42,&start,&aim),"late pose affected shot");
  wire.sample=now;
  distributed_vr_receive(1,11,&wire);
  CHECK(!sample_pose.reserved,"replayed sample affected shot");
  distributed_vr_receive(1,12,&wire);
  CHECK(sample_pose.reserved==VR_MUZZLE_SAMPLE&&sample_pose.sample==12,"valid pose rejected");
  unit.object.position.x=.015f;tip.x+=.015f;
  CHECK(vr_render_primary_ray(88,42,&start,&aim)&&distance3d(&start,&tip)<.002f&&aim.i>.99f,"host reconstructed wrong barrel");
  reload_weapon.object.parent_object_index=42;
  reload_weapon.object.node_matrices.size=sizeof(inventory_nodes);
  test_sidearm_bind(inventory_nodes,NULL,NULL,NULL);
  test_particle.object_index=88;
  real_point3d sprite;real_vector3d axis;
  CHECK(render_particle_place(&test_sprite,&sprite,&axis)&&distance3d(&sprite,&start)<.0001f&&axis.i>.999f,
   "guest primary flash missed authoritative barrel");
  real_matrix4x3 child;
  CHECK(vr_render_weapon_effect_node(88,1,&child)&&fabsf(child.position.x-(start.x+(.125f-.056f)*test_avatar_scale))<.0001f,
   "remote primary discarded animation or avatar scale");
  blocked=TRUE;
  CHECK(!vr_render_primary_ray(88,42,&start,&aim)&&global_current_collision_user_depth==0,"host fired through cover");
  blocked=FALSE;guest_region=3;
  CHECK(!vr_render_primary_ray(88,42,&start,&aim),"cross-region grip");guest_region=7;region_ready=0;
  CHECK(!vr_render_primary_ray(88,42,&start,&aim),"unacknowledged region");region_ready=1;guest_owner=0;
  CHECK(!vr_render_primary_ray(88,42,&start,&aim),"lost owner");guest_owner=1;guest_pending=1;
  CHECK(!vr_render_primary_ray(88,42,&start,&aim),"pending machine");guest_pending=0;
  unit.unit.aiming_vector.i=-1;
  CHECK(!vr_render_primary_ray(88,42,&start,&aim),"divergent aim");unit.unit.aiming_vector.i=1;
  sample_pose.flags|=VR_STOWED;
  CHECK(!vr_render_primary_ray(88,42,&start,&aim),"stowed gun");sample_pose.flags&=~VR_STOWED;
  sample_pose.weapon=89;
  CHECK(!vr_render_primary_ray(88,42,&start,&aim),"swapped gun");sample_pose.weapon=88;
  sample_pose.reserved=0;
  CHECK(!vr_render_primary_ray(88,42,&start,&aim),"visual pose authorized shot");sample_pose.reserved=VR_MUZZLE_SAMPLE;
  coop_active=FALSE;
  CHECK(!vr_render_primary_ray(88,42,&start,&aim),"competitive reach");coop_active=TRUE;
  now+=2;CHECK(!vr_render_primary_ray(88,42,&start,&aim),"stale input");
  return 0;
 }
 if(!strcmp(case_name,"tracked-muzzle")) {
  real_point3d tip={.24f,.04f,.1f},start={0};
  real_vector3d aim={0};
  unit.object.parent_object_index=NONE;unit.unit.current_weapon_index=0;
  unit.unit.weapon_object_indices[0]=88;
  stereo.aim_unit=42;stereo.eye=0;stereo.aim_synced=TRUE;
  stereo.weapon_camera_valid=stereo.weapon_tracking_required=TRUE;
  stereo.weapon_camera.forward=(real_vector3d){0,1,0};
  vr_render_muzzle(88,&tip);
  CHECK(vr_render_primary_ray(88,42,&start,&aim)&&distance3d(&start,&tip)<.0001f&&aim.j==1.f,"shot missed barrel");
  struct muzzle_pulse light={88,42,0,0};
  reload_enabled=TRUE;reload_weapon.object.parent_object_index=42;
  real_point3d flash;
  CHECK(muzzle_marker(&light,&flash)&&distance3d(&flash,&start)<.0001f,"first-person light missed barrel");
  stereo.eye=1;vr_render_muzzle(88,NULL);
  unit.object.position.x=.03f;now++;
  CHECK(vr_render_primary_ray(88,42,&start,&aim)&&fabsf(start.x-.27f)<.0001f,"moving carrier or second eye drift");
  blocked=TRUE;
  CHECK(!vr_render_primary_ray(88,42,&start,&aim)&&!global_current_collision_user_depth,"shot through cover or unbalanced collision stack");
  blocked=FALSE;
  CHECK(!vr_render_primary_ray(89,42,&start,&aim)&&!vr_render_primary_ray(88,43,&start,&aim),"muzzle crossed owners");
  unit.unit.weapon_object_indices[0]=89;
  CHECK(!vr_render_primary_ray(88,42,&start,&aim),"swapped weapon kept muzzle");
  unit.unit.weapon_object_indices[0]=88;
  connection=_game_connection_network_client;
  CHECK(!vr_render_primary_ray(88,42,&start,&aim),"client bypassed host");
  connection=_game_connection_local;
  stereo.reference_serial++;
  CHECK(!vr_render_primary_ray(88,42,&start,&aim),"old tracking reference");
  stereo.reference_serial--;now+=2;
  CHECK(!vr_render_primary_ray(88,42,&start,&aim),"stale muzzle after missing frames");
  stereo.eye=0;tip.x=5;vr_render_muzzle(88,&tip);
  CHECK(!vr_render_primary_ray(88,42,&start,&aim),"impossible reach");
  return 0;
 }
 if(!strcmp(case_name,"weapon-visibility")) {
  stereo.cinematic=TRUE;
  CHECK(!vr_render_weapon_visible(),"cinematic draws a native viewmodel");
  stereo.cinematic=FALSE;stereo.active=TRUE;stereo.eye=0;stereo.weapon_tracking_required=TRUE;
  CHECK(!vr_render_weapon_visible(),"eye pass fell back to a head-locked weapon");
  stereo.weapon_camera_valid=TRUE;
  CHECK(vr_render_weapon_visible(),"valid controller pose did not restore the weapon");
  stereo.weapon_camera_valid=FALSE;stereo.weapon_tracking_required=FALSE;
  CHECK(vr_render_weapon_visible(),"gamepad weapon was hidden");
  stereo.active=FALSE;stereo.weapon_tracking_required=TRUE;
  CHECK(vr_render_weapon_visible(),"desktop weapon was hidden");
  return 0;
 }
 if(!strcmp(case_name,"stick-bindings")){
  input.hand[0].buttons=_vr_button_stick;
  CHECK(vr_openxr_face_actions(&input)==_vr_face_crouch,"auto movement click");
  swap_sticks="yes";
  CHECK(vr_openxr_face_actions(&input)==_vr_face_zoom,"auto swapped click");
  swap_sticks="auto";click_maps[0]="jump";click_maps[1]="reload";
  pad=neutral;openxr_gamepad_read(&pad,FALSE);
  CHECK(pad.bAnalogButtons[XINPUT_GAMEPAD_A]&&!pad.wButtons,"left click leaked crouch");
  input.hand[1].buttons=_vr_button_stick;
  CHECK(!vr_openxr_face_actions(&input),"pause chord leaked click");
  input.hand[0].buttons=0;
  CHECK(vr_openxr_face_actions(&input)==_vr_face_reload,"right reload lost");
  voice="push_to_talk";talk="right_stick";
  CHECK(!vr_openxr_face_actions(&input),"voice click reloaded");
  talk="off";click_maps[1]="off";
  CHECK(!vr_openxr_face_actions(&input),"off click leaked");
  return 0;
 }
 if(!strcmp(case_name,"real-size")){
  stereo.floor_space=input.floor_space=TRUE;
  stereo.reference_serial=input.reference_serial;
  input.focused=input.should_render=input.eye[0].valid=input.eye[1].valid=TRUE;
  height_mode="real_size";
  real_point3d feet={30.f,-25.f,5.f};
  for(int pass=0; pass<2; ++pass){
   float height=pass ? 1.68f : 1.04f;
   input.eye[0].position[1]=input.eye[1].position[1]=height;
   recenter(&input);
   stereo.origin[1]=pass?2.3f:1.60f;
   for(int frame=0;frame<65;++frame){
    input.sample_time+=10000000;
    sample_standing_height(42,&input);
    real eye_z=(.62f+tracked_eye_lift(42))*METRES_PER_WORLD_UNIT+height-stereo.origin[1];
    CHECK(fabsf(eye_z-height)<.0001f,"camera jumped during calibration");
    if(frame<50)CHECK(vr_render_avatar_scale(42)==1.f,"published unsettled size");
   }
   CHECK(stereo.height_locked,"no stable measurement");
   real scale=vr_render_avatar_scale(42);
   real_matrix4x3 nodes[3]={0};
   for(int i=0;i<3;i++){nodes[i].position=feet;nodes[i].scale=1.f;}
   nodes[1].position.z+=.62f;
   nodes[2].position.x+=.30f;
   avatar_scale_pose(nodes,3,feet,scale);
   stereo.hand_view_origin=nodes[1].position;
   stereo.hand_body_forward=(real_vector3d){1,0,0};
   stereo.hand_body_left=(real_vector3d){0,1,0};
   real_point3d l=hand_shoulder(1,scale),r=hand_shoulder(-1,scale);
   CHECK(fabsf((l.y-r.y)*METRES_PER_WORLD_UNIT-.38f*scale)<.00001f,"shoulder width");
   CHECK(fabsf((l.z-feet.z)*METRES_PER_WORLD_UNIT-height+.20f*scale)<.00001f,"shoulder height");
   CHECK(distance3d(&nodes[0].position,&feet)==0,"feet moved");
   CHECK(fabsf((nodes[1].position.z-feet.z)*METRES_PER_WORLD_UNIT-height)<.00001f,"visor mismatch");
   CHECK(fabsf(nodes[1].position.z-feet.z-.62f-tracked_eye_lift(42))<.00001f,"head disagrees with pose");
   CHECK(fabsf(nodes[2].position.x-feet.x-.30f*scale)<.00001f&&nodes[2].scale==scale,"posed socket lost");
  }
  render.camera.window_bounds.x1=800;
  point2d left={40,20},right={760,20},centre={400,240};
  stereo.readout_size=1.25f;
  CHECK(vr_corner_readout(_hud_anchor_top_left,&left)==1.f&&left.x==40,"changed desktop HUD");
  stereo.hud_drawing=TRUE;
  CHECK(vr_corner_readout(_hud_anchor_top_left,&left)==1.25f&&left.x==50&&left.y==25,"ammo origin");
  CHECK(vr_corner_readout(_hud_anchor_top_right,&right)==1.25f&&right.x==750&&right.y==25,"health origin");
  CHECK(vr_corner_readout(_hud_anchor_center,&centre)==1.f&&centre.x==400,"sight moved");
  return 0;
 }
 if(!strcmp(case_name,"desk-height")||!strcmp(case_name,"menu-height")){
  stereo.floor_space=input.floor_space=TRUE;
  stereo.reference_serial=input.reference_serial;
  input.focused=input.should_render=input.eye[0].valid=input.eye[1].valid=TRUE;
  stereo.origin[1]=!strcmp(case_name,"menu-height")?2.3f:.75f;
  if(!strcmp(case_name,"menu-height")){
   input.eye[0].position[1]=input.eye[1].position[1]=1.6f;
   for(int k=0;k<60;k++){input.sample_time+=10000000;sample_standing_height(42,&input);}
   CHECK(stereo.height_locked&&fabsf(stereo.origin[1]-1.6f)<.001f,"high menu pose put camera below visor");
   input.eye[0].position[1]=input.eye[1].position[1]=1.25f;
   for(int k=0;k<70;k++){input.sample_time+=10000000;sample_standing_height(42,&input);}
   CHECK(fabsf(stereo.origin[1]-1.6f)<.001f,"crouch overwritten as standing");
   return 0;
  }
  for(int k=0;k<100;k++){
   input.sample_time=10000000LL*(k+1);
   input.eye[0].position[1]=input.eye[1].position[1]=k<50?1.15f+k*.008f:1.6f;
   sample_standing_height(42,&input);
   CHECK(stereo.origin[1]==.75f,"calibrated during rise");
  }
  input.eye[1].valid=FALSE;
  sample_standing_height(42,&input);
  input.eye[1].valid=TRUE;
  for(int k=0;k<50;k++){
   input.sample_time+=10000000;
   sample_standing_height(42,&input);
   CHECK(stereo.origin[1]==.75f,"invalid tracking counted as standing time");
  }
  for(int k=0;k<=51;k++){
   input.sample_time+=10000000;
   sample_standing_height(42,&input);
   real z=.62f+tracked_eye_lift(42)+(1.6f-stereo.origin[1])/METRES_PER_WORLD_UNIT;
   if(!k)CHECK(fabsf(z-1.6f/METRES_PER_WORLD_UNIT)<.005f,"visor snapped on calibration");
  }
  CHECK(fabsf(stereo.origin[1]-1.6f)<.026f && fabsf(tracked_eye_lift(42))<.0001f,"desk recenter failed");
  input.eye[0].position[1]=input.eye[1].position[1]=0;
  sample_standing_height(42,&input);
  CHECK(fabsf(.62f+tracked_eye_lift(42)-stereo.origin[1]/METRES_PER_WORLD_UNIT)<.0001f,"floor moved");
  return 0;
 }
 if(!strcmp(case_name,"set-height")){
  face_maps[1]="set_height";
  stereo.floor_space=input.floor_space=TRUE;
  stereo.reference_serial=input.reference_serial;
  input.focused=input.should_render=input.eye[0].valid=input.eye[1].valid=TRUE;
  stereo.origin[1]=.75f;
  input.eye[0].position[1]=1.58f;input.eye[1].position[1]=1.62f;
  sample_standing_height(42,&input);
  input.hand[0].buttons=_vr_button_secondary;
  openxr_gamepad_read(&pad,FALSE);
  CHECK(!memcmp(&pad,&neutral,sizeof(pad)),"height binding leaked a native button");
  sample_standing_height(42,&input);
  CHECK(fabsf(stereo.origin[1]-1.6f)<.0001f && fabsf(tracked_eye_lift(42))<.0001f,"visor calibration");
  input.eye[0].position[1]=input.eye[1].position[1]=1.71f;
  sample_standing_height(42,&input);
  CHECK(fabsf(stereo.origin[1]-1.6f)<.0001f,"held calibration followed head");
  input.hand[0].buttons=0;sample_standing_height(42,&input);
  input.hand[0].buttons=_vr_button_secondary;
  input.eye[0].position[1]=input.eye[1].position[1]=0;
  sample_standing_height(42,&input);
  CHECK(fabsf(stereo.origin[1]-1.6f)<.0001f && fabsf(.62f+tracked_eye_lift(42)-1.6f/METRES_PER_WORLD_UNIT)<.0001f,"floor moved");
  return 0;
 }
 if(!strcmp(case_name,"toggle-hud")){
  face_maps[1]="toggle_hud";
  openxr_gamepad_read(&pad,FALSE);
  input.hand[0].buttons=_vr_button_secondary;
  openxr_gamepad_read(&pad,FALSE);
  CHECK(openxr_hud_pressed&&!memcmp(&pad,&neutral,sizeof(pad)),"HUD binding leaked gameplay input");
  openxr_gamepad_read(&pad,FALSE);
  CHECK(!openxr_hud_pressed,"held HUD button repeated");
  input.hand[0].buttons=0;
  openxr_gamepad_read(&pad,FALSE);
  input.hand[0].buttons=_vr_button_secondary;
  openxr_gamepad_read(&pad,TRUE);
  CHECK(!openxr_hud_pressed,"menu changed HUD");
  openxr_gamepad_read(&pad,FALSE);
  CHECK(!openxr_hud_pressed,"held HUD leaked after menu");
  input.hand[0].buttons=0;
  openxr_gamepad_read(&pad,FALSE);
  click_maps[1]="toggle_hud";
  input.hand[1].buttons=_vr_button_stick;
  openxr_gamepad_read(&pad,FALSE);
  CHECK(openxr_hud_pressed&&!pad.wButtons,"stick HUD action lost");
  return 0;
 }
 if(!strcmp(case_name,"extra-bindings")){
  face_maps[0]="zoom";face_maps[1]="crouch";face_maps[2]="flashlight";face_maps[3]="grenade_type";
  for(int i=0;i<4;i++){
   input.hand[0].buttons=input.hand[1].buttons=0;input.hand[i/2].buttons=1<<(i%2);
   pad=neutral;openxr_gamepad_read(&pad,FALSE);
   CHECK(pad.wButtons==(i==0?XINPUT_GAMEPAD_RIGHT_THUMB:i==1?XINPUT_GAMEPAD_LEFT_THUMB:0),"wrong stick action");
   CHECK(!!pad.bAnalogButtons[XINPUT_GAMEPAD_WHITE]==(i==2)&&!!pad.bAnalogButtons[XINPUT_GAMEPAD_BLACK]==(i==3),"wrong grip action");
   CHECK(!pad.bAnalogButtons[XINPUT_GAMEPAD_LEFT_TRIGGER]&&!pad.bAnalogButtons[XINPUT_GAMEPAD_RIGHT_TRIGGER],"face binding fired");
  }
  return 0;
 }
 if(!strcmp(case_name,"rebind")){
  face_maps[0]="reload";face_maps[1]="off";face_maps[2]="melee";face_maps[3]="jump";
  pad=neutral;
  input.hand[0].buttons=3;
  CHECK(vr_openxr_face_actions(&input)==_vr_face_reload,"reload mapping");
  input.hand[0].buttons=0;input.hand[1].buttons=3;
  openxr_gamepad_read(&pad,FALSE);
  CHECK(pad.bAnalogButtons[XINPUT_GAMEPAD_A]&&pad.bAnalogButtons[XINPUT_GAMEPAD_B]&&!pad.bAnalogButtons[XINPUT_GAMEPAD_X],"mapped input");
  input.hand[1].buttons=1;pad=neutral;openxr_gamepad_read(&pad,TRUE);
  CHECK(pad.bAnalogButtons[XINPUT_GAMEPAD_A]&&!pad.bAnalogButtons[XINPUT_GAMEPAD_B],"menu remapped");
  return 0;
 }
 if(!strcmp(case_name,"handover")){
  exchange=TRUE;input.hand[0].aim.valid=input.hand[1].aim.valid=TRUE;
  openxr_gamepad_read(&pad,FALSE);openxr_gamepad_read(&pad,FALSE);
  input.hand[0].grip.position[0]=.12f;input.hand[0].buttons=_vr_button_stick;input.hand[0].squeeze=1;
  input.hand[1].buttons=_vr_button_stick;openxr_gamepad_read(&pad,FALSE);
  CHECK(vr_openxr_weapon_hand()==1&&(pad.wButtons&XINPUT_GAMEPAD_START),"pause stole handover");
  input.hand[0].buttons=input.hand[1].buttons=0;openxr_gamepad_read(&pad,FALSE);
  talk="left_stick";input.hand[0].buttons=_vr_button_stick;openxr_gamepad_read(&pad,FALSE);
  CHECK(vr_openxr_weapon_hand()==1,"voice binding triggered handover");
  talk="off";input.hand[0].buttons=0;openxr_gamepad_read(&pad,FALSE);
  input.hand[0].grip.position[0]=.45f;input.hand[0].buttons=_vr_button_stick;input.hand[0].squeeze=1;
  openxr_gamepad_read(&pad,FALSE);CHECK(vr_openxr_weapon_hand()==1,"swapped too far away");
  input.hand[0].buttons=0;input.hand[0].grip.position[0]=.14f;swap_distance=.10;
  openxr_gamepad_read(&pad,FALSE);input.hand[0].buttons=_vr_button_stick;openxr_gamepad_read(&pad,FALSE);
  CHECK(vr_openxr_weapon_hand()==1,"short hand swap range ignored");
  swap_distance=.20;input.hand[0].buttons=0;
  openxr_gamepad_read(&pad,FALSE);input.hand[0].buttons=_vr_button_stick;openxr_gamepad_read(&pad,FALSE);
  CHECK(vr_openxr_weapon_hand()==0&&openxr_layout_wait&&!pad.wButtons,"handover click leaked");
  input.hand[0].buttons=0;input.hand[0].squeeze=0;openxr_gamepad_read(&pad,FALSE);
  input.hand[0].trigger=1;openxr_gamepad_read(&pad,FALSE);
  CHECK(pad.bAnalogButtons[XINPUT_GAMEPAD_RIGHT_TRIGGER]==255,"new weapon hand failed");return 0;
 }
 if(!strcmp(case_name,"rotation-only")){
  int previous=0;unsigned int serial=7;
  input.floor_space=input.eye[0].valid=input.eye[1].valid=1;
  input.hand[0].grip.valid=input.hand[1].aim.valid=1;
  input.fov[0][1]=.8f;
  for(int i=0;i<3;i++){
   input.eye[0].position[i]=i+.98f;input.eye[1].position[i]=i+1.02f;
   input.hand[0].grip.position[i]=i+.75f;input.hand[1].aim.position[i]=i+1.25f;
  }
  struct vr_openxr_frame original=input;
  openxr_rotation_only(&input,&previous,&serial,1);
  CHECK(serial==8&&input.reference_serial==8&&!input.floor_space&&input.fov[0][1]==.8f,"3DOF transition");
  for(int i=0;i<3;i++){
   CHECK(fabsf(input.eye[0].position[i]+.02f)<1e-5f&&fabsf(input.eye[1].position[i]-.02f)<1e-5f,"rolled eye separation");
   CHECK(fabsf(input.hand[0].grip.position[i]+.25f)<1e-5f&&fabsf(input.hand[1].aim.position[i]-.25f)<1e-5f,"hand offsets");
  }
  input=original;input.eye[1].valid=0;openxr_rotation_only(&input,&previous,&serial,1);
  CHECK(serial==8&&!input.eye[1].valid&&input.eye[0].position[0]==.98f,"lost eye");
  input=original;openxr_rotation_only(&input,&previous,&serial,0);
  CHECK(serial==9&&input.floor_space&&input.eye[0].position[0]==.98f,"room tracking restored");
  for(int i=0;i<2;i++){
   aim_mode=i?"gamepad_3dof":"controller";aim_reads=0;
   openxr_gamepad_read(&pad,FALSE);openxr_gamepad_read(&pad,FALSE);
   CHECK(aim_reads==2,"repeated aim lookup");
  }
  return 0;
 }
 if(!strcmp(case_name,"grip-steering")){
  real_euler_angles2d d={0,.25f};
  unit.object.parent_object_index=100;unit.unit.parent_seat_index=0;
  input.hand[1].grip.position[0]=.4f;
  offered_vehicle.object.parent_object_index=NONE;
  steering_definition.vehicle_type=_vehicle_type_human_jeep;
  CHECK(!vehicle_grip_steering_type(100,0),"passenger claimed wheel");
  vehicle_definition.unit.seats.contents.flags=FLAG(_unit_seat_driver_bit);
  CHECK(vehicle_grip_steering_type(100,0)==_grip_steering_wheel,"driver missing wheel");
  steering_definition.vehicle_type=3;
  CHECK(!vehicle_grip_steering_type(100,0),"aircraft claimed wheel");
  steering_definition.vehicle_type=_vehicle_type_human_jeep;
  real_vector2d throttle={0};
  grip_throttle=grip_steering=1;
  vr_render_vehicle_steer(42,.02f,&d,&throttle);
  input.hand[0].squeeze=input.hand[1].squeeze=.8f;
  vr_render_vehicle_steer(42,.02f,&d,&throttle);
  CHECK(!d.yaw&&openxr_driver_tick,"neutral turn");
  input.hand[0].grip.position[2]=input.hand[1].grip.position[2]=-.02f;
  vr_render_vehicle_steer(42,.02f,&d,&throttle);
  CHECK(!throttle.i,"neutral creep");
  input.hand[0].grip.position[2]=input.hand[1].grip.position[2]=-.09f;
  vr_render_vehicle_steer(42,.02f,&d,&throttle);
  CHECK(fabsf(throttle.i-.5f)<.001f,"forward throttle");
  input.hand[0].grip.position[2]=input.hand[1].grip.position[2]=.2f;
  vr_render_vehicle_steer(42,.02f,&d,&throttle);
  CHECK(fabsf(throttle.i-.5f)<.001f,"stick override");
  throttle.i=0;
  vr_render_vehicle_steer(42,.02f,&d,&throttle);
  CHECK(throttle.i==-1.f,"reverse saturation");
  throttle.i=0;
  input.hand[0].grip.position[2]=input.hand[1].grip.position[2]=0;
  {
   XINPUT_GAMEPAD driving_pad={0};
   input.hand[0].squeeze=input.hand[1].squeeze=0;
   openxr_gamepad_read(&driving_pad,FALSE);
   input.hand[0].squeeze=input.hand[1].squeeze=.9f;
   openxr_gamepad_read(&driving_pad,FALSE);
   CHECK(!driving_pad.bAnalogButtons[XINPUT_GAMEPAD_WHITE]&&!driving_pad.bAnalogButtons[XINPUT_GAMEPAD_BLACK],
    "wheel activated grip buttons");
  }
  input.hand[1].grip.position[1]=.2f;
  vr_render_vehicle_steer(42,.02f,&d,&throttle);
  CHECK(d.yaw>0 && d.yaw<=.032f && d.pitch==.25f,"wheel tilt");
  d.yaw=-.1f;vr_render_vehicle_steer(42,.02f,&d,&throttle);
  CHECK(d.yaw==-.1f,"stick override");
  d.yaw=0;input.reference_serial++;
  vr_render_vehicle_steer(42,.02f,&d,&throttle);
  input.hand[1].grip.position[1]=0;vr_render_vehicle_steer(42,.02f,&d,&throttle);
  CHECK(!d.yaw,"recenter rearmed held grips");
  steering_definition.vehicle_type=_vehicle_type_alien_scout;
  input.hand[0].squeeze=0;vr_render_vehicle_steer(42,.02f,&d,&throttle);
  input.hand[0].squeeze=.8f;vr_render_vehicle_steer(42,.02f,&d,&throttle);
  input.hand[1].grip.position[2]=.2f;vr_render_vehicle_steer(42,.02f,&d,&throttle);
  CHECK(d.yaw<0,"handlebar turn");
  d.yaw=0;throttle.i=0;
  input.hand[0].grip.valid=FALSE;
  vr_render_vehicle_steer(42,.02f,&d,&throttle);
  input.hand[0].grip.valid=TRUE;
  vr_render_vehicle_steer(42,.02f,&d,&throttle);
  CHECK(!d.yaw&&!throttle.i,"tracking recovery drove without release");
  input.hand[0].squeeze=0;
  input.hand[0].grip.position[0]=input.hand[1].grip.position[0]=0;
  input.hand[0].grip.position[2]=-.2f;
  vr_render_vehicle_steer(42,.02f,&d,&throttle);
  input.hand[0].squeeze=.8f;
  vr_render_vehicle_steer(42,.02f,&d,&throttle);
  input.hand[0].grip.position[0]=input.hand[1].grip.position[0]=.09f;
  vr_render_vehicle_steer(42,.02f,&d,&throttle);
  CHECK(!d.yaw&&fabsf(throttle.i-.5f)<.001f,"room rotation changed throttle");
  throttle.i=0;grip_throttle=0;
  vr_render_vehicle_steer(42,.02f,&d,&throttle);
  grip_throttle=1;
  vr_render_vehicle_steer(42,.02f,&d,&throttle);
  input.hand[0].grip.position[0]=input.hand[1].grip.position[0]=.22f;
  vr_render_vehicle_steer(42,.02f,&d,&throttle);
  CHECK(!d.yaw&&!throttle.i,"changing settings drove without release");
  d.yaw=0;unit.unit.parent_seat_index=1;vr_render_vehicle_steer(42,.02f,&d,&throttle);
  CHECK(!d.yaw&&!openxr_driver_tick,"passenger steered");
  unit.unit.parent_seat_index=0;talk="left_grip";
  input.hand[0].squeeze=0;vr_render_vehicle_steer(42,.02f,&d,&throttle);
  input.hand[0].squeeze=.8f;vr_render_vehicle_steer(42,.02f,&d,&throttle);
  input.hand[1].grip.position[2]=0;vr_render_vehicle_steer(42,.02f,&d,&throttle);
  CHECK(!d.yaw,"PTT grip steered");return 0;
 }
 if(!strcmp(case_name,"vehicle-look")){
  real_euler_angles2d delta={1,-1};vr_render_vehicle_look(&delta);
  CHECK(delta.yaw==.75f&&delta.pitch==-1.5f,"vehicle axes not independent");return 0;
 }
 if(!strcmp(case_name,"light")){
  unsigned long flags=0;gestures=TRUE;stereo.reference_serial=1;input.eye[0].valid=input.eye[1].valid=TRUE;
  vr_render_light(0,TRUE,&flags);CHECK(!flags,"head light started active");
  input.hand[0].grip.position[0]=.5f;vr_render_light(0,TRUE,&flags);
  input.hand[0].grip.position[0]=.19f;vr_render_light(0,TRUE,&flags);
  CHECK(flags==FLAG(_unit_control_integrated_light_bit),"missing light action");
  flags=0;vr_render_light(0,TRUE,&flags);CHECK(!flags&&haptic_calls==1,"light repeated");
  vr_render_light(0,FALSE,&flags);vr_render_light(0,TRUE,&flags);CHECK(!flags,"light on resume");
  light_radius[0]=0;light_radius[1]=.15;
  input.hand[0].grip.position[0]=input.hand[1].grip.position[0]=.5f;vr_render_light(0,TRUE,&flags);
  input.hand[0].grip.position[0]=.10f;input.hand[1].grip.position[0]=.19f;vr_render_light(0,TRUE,&flags);
  CHECK(!flags,"disabled left or distant right triggered");
  input.hand[1].grip.position[0]=.12f;vr_render_light(0,TRUE,&flags);
  CHECK(flags&&haptic_calls==2&&last_haptic_hand==1,"right reach or feedback incorrect");
  flags=0;light_radius[0]=.25;
  input.hand[0].grip.position[0]=input.hand[1].grip.position[0]=.5f;vr_render_light(0,TRUE,&flags);
  input.hand[0].grip.position[0]=input.hand[1].grip.position[0]=.12f;vr_render_light(0,TRUE,&flags);
  CHECK(flags&&haptic_calls==3,"simultaneous gesture did not coalesce");
  flags=0;vr_render_light(0,TRUE,&flags);CHECK(!flags,"second hand retriggered");
  input.hand[0].grip.position[0]=.5f;vr_render_light(0,TRUE,&flags);
  input.hand[0].grip.valid=FALSE;vr_render_light(0,TRUE,&flags);
  input.hand[0].grip.valid=TRUE;input.hand[0].grip.position[0]=.12f;vr_render_light(0,TRUE,&flags);
  CHECK(!flags,"tracking recovery toggled the light");return 0;
 }
 if(!strcmp(case_name,"throw")){
  real_point3d point={0};real_vector3d aim={0};gestures=TRUE;
  stereo.aim_unit=42;stereo.aim_synced=TRUE;stereo.reference_serial=1;stereo.yaw_cos=1;
  input.hand[0].aim.valid=TRUE;input.hand[0].aim.orientation[3]=1;
  input.hand[0].grip.position[0]=-.3f;connection=1;
  CHECK(!vr_render_throw(42,&point,&aim),"network override");connection=0;blocked=TRUE;
  CHECK(!vr_render_throw(42,&point,&aim)&&!point.y&&!aim.i,"obstructed release");blocked=FALSE;
  CHECK(vr_render_throw(42,&point,&aim)&&point.y>0&&aim.i==1&&last_haptic_hand==0,"wrong release hand");
  input.hand[0].grip.position[0]=3;CHECK(!vr_render_throw(42,&point,&aim),"unbounded pose");return 0;
 }
 if(!strcmp(case_name,"pose-sync")){
  struct vr_player_pose pose={0};
  stereo.origin_valid=stereo.aim_synced=TRUE;stereo.aim_unit=42;stereo.reference_serial=1;stereo.yaw_cos=1;
  input.eye[0].valid=input.eye[1].valid=TRUE;
  input.eye[0].orientation[3]=input.eye[1].orientation[3]=1;
  input.hand[0].grip.orientation[3]=input.hand[1].grip.orientation[3]=1;
  input.hand[0].grip.position[0]=-.24f;input.hand[1].grip.position[0]=.24f;
  input.hand[1].grip.position[1]=-.42f;
  CHECK(vr_render_sample(42,&pose)&&pose.unit==42&&pose.sidearm==NONE,"pose missing");
  real_matrix4x3 left=avatar_joint(&pose,1,(real_point3d){10,10,10});
  real_matrix4x3 right=avatar_joint(&pose,2,(real_point3d){10,10,10});
  CHECK(left.position.y>10&&right.position.y<10&&right.position.z<10,"hands reversed or failed to follow feet");
  CHECK(fabsf(right.position.z-10+.42f/METRES_PER_WORLD_UNIT)<.001f,"wrong hand height");
  CHECK(fabsf(left.forward.i-1)<.001f&&fabsf(right.up.k-1)<.001f,"orientation mismatch");
  sample_pose=pose;sample_pose.sidearm=90;
  real_matrix4x3 drawn;
  real_point3d feet={10,10,10};
  CHECK(vr_render_other_hand(&sample_pose,90,feet,.70f,&drawn)&&fabsf(drawn.scale-.70f)<.001f&&
   fabsf(drawn.position.y-left.position.y)<.001f,"secondary weapon did not match smaller avatar");
  sample_pose.flags|=VR_LEFT;
  CHECK(vr_render_other_hand(&sample_pose,90,feet,1.2f,&drawn)&&fabsf(drawn.scale-1.2f)<.001f&&
   fabsf(drawn.position.y-right.position.y)<.001f,"left-handed secondary weapon scaled its tracked position");
  CHECK(!vr_render_other_hand(&sample_pose,88,feet,1.f,&drawn),"primary used secondary mount");
  input.hand[0].grip.position[1]=-.48f;
  input.eye[0].orientation[1]=input.eye[0].orientation[3]=.70710678f;
  CHECK(vr_render_sample(42,&pose)&&pose.forward[0][1]>120,"head did not turn");
  CHECK(avatar_joint(&pose,1,(real_point3d){10,10,10}).position.z<right.position.z&&
   avatar_joint(&pose,2,(real_point3d){10,10,10}).position.z==right.position.z,"independent movement lost");
  input.hand[0].grip.valid=FALSE; CHECK(!vr_render_sample(42,&pose),"lost tracking sent");
  input.hand[0].grip.valid=TRUE; input.reference_serial++;
  CHECK(!vr_render_sample(42,&pose),"old stage origin sent");
  return 0;
 }
 if(!strcmp(case_name,"pair-remote")){
  connection=_game_connection_network_server;coop_active=host_pair=reload_enabled=TRUE;
  unit.unit.player_index=2;player.unit_index=42;
  next_weapon=1;stowed_mount=_stowed_weapon_hip;
  stowed_weapon.object.parent_object_index=NONE;stowed_weapon.object.owner_player_index=2;
  stowed_weapon.item.flags=FLAG(_item_attached_to_unit_bit);
  reload_definition.weapon.triggers.count=1;
  distributed_vr[0].received=now;
  sample_pose.weapon=88;sample_pose.sidearm=90;sample_pose.trigger=191;sample_pose.forward[1][1]=127;
  real_vector3d aim;real pressure;
  real_point3d muzzle;
  sample_pose.offset[1][0]=128;sample_pose.up[1][2]=127;
  CHECK(vr_render_pair_ray(90,42,&muzzle,&aim)&&muzzle.x==.125f&&aim.j==1.f,"guest grip ray");
  barrel_count=1;
  CHECK(vr_render_pair_ray(90,42,&muzzle,&aim)&&fabsf(muzzle.y-.056f)<.0001f&&fabsf(muzzle.z-.024f)<.0001f,
    "host lost guest barrel or bind correction");
  sample_pose.up[1][2]=0;sample_pose.up[1][0]=127;
  CHECK(vr_render_pair_ray(90,42,&muzzle,&aim)&&fabsf(muzzle.x-.149f)<.0001f&&fabsf(muzzle.z)<.0001f,
    "rolled remote barrel stayed upright");
  real_point3d flash;real_matrix4x3 node;
  struct muzzle_pulse light={90,42,0,0};
  CHECK(muzzle_marker(&light,&flash)&&distance3d(&muzzle,&flash)<.0001f,"remote light ignored roll");
  CHECK(vr_render_weapon_effect_node(90,0,&node)&&node.up.i>.999f&&node.forward.j>.999f,"remote flash rotation");
  test_avatar_scale=.75f;
  CHECK(vr_render_pair_ray(90,42,&muzzle,&aim)&&muzzle_marker(&light,&flash)&&
   distance3d(&muzzle,&flash)<.0001f&&vr_render_weapon_effect_node(90,0,&node)&&
   node.scale==.75f&&node.position.x==.125f&&fabsf(muzzle.x-.143f)<.0001f,"guest size moved the grip or separated flash from shot");
  real_point3d sprite;real_vector3d axis;
  CHECK(render_particle_place(&test_sprite,&sprite,&axis)&&distance3d(&muzzle,&sprite)<.0001f&&axis.j>.999f,
   "remote offhand flash at inventory position");
  test_avatar_scale=1.f;
  sample_pose.sidearm=NONE;
  CHECK(!vr_render_weapon_effect_node(90,0,&node)&&!muzzle_marker(&light,&flash),"retired pose lit old weapon");
  sample_pose.sidearm=90;
  block_segment=vector_queries+2;
  CHECK(vr_render_pair_ray(90,42,&muzzle,&aim)&&muzzle.x==.125f&&muzzle.y==0&&!global_current_collision_user_depth,
    "barrel crossed wall beyond clear grip");
  block_segment=0;
  barrel_count=2;
  CHECK(vr_render_pair_ray(90,42,&muzzle,&aim)&&muzzle.x==.125f,"ambiguous muzzle picked arbitrarily");
  barrel_count=1;
  blocked=TRUE;
  CHECK(vr_render_pair_ray(90,42,&muzzle,&aim)&&muzzle.x==0&&!global_current_collision_user_depth,"guest fired through cover");
  blocked=FALSE;sample_pose.offset[1][0]=900;
  CHECK(vr_render_pair_ray(90,42,&muzzle,&aim)&&muzzle.x==0,"guest reach");
  sample_pose.flags=VR_LEFT;sample_pose.offset[2][1]=-128;sample_pose.forward[2][0]=127;sample_pose.up[2][2]=127;
  CHECK(vr_render_pair_ray(90,42,&muzzle,&aim)&&muzzle.y==-.125f&&aim.i==1.f,"left dominant guest ray");
  sample_pose.unit=42;sample_pose.flags=VR_MANUAL|VR_STOWED;
  CHECK(vr_render_defer_auto_reload(90)&&!vr_render_defer_auto_reload(88),"lone sidearm must own the manual well");
  sample_pose.flags=VR_MANUAL;
  CHECK(!vr_render_defer_auto_reload(90),"two occupied hands deferred automatic reload");
  sample_pose.flags=VR_MANUAL|VR_STOWED|VR_RELOAD;
  CHECK(!vr_render_defer_auto_reload(90),"sidearm reload command suppressed");
  sample_pose.flags=VR_MANUAL|VR_STOWED;
  distributed_vr[0].received=now-VR_MAGAZINE_TRACKING_TICKS-1;
  CHECK(!vr_render_defer_auto_reload(90),"stale sidearm well");
  distributed_vr[0].received=now;
  host_pair=FALSE;
  CHECK(!vr_render_defer_auto_reload(90),"sidearm well ignored host rule");
  host_pair=TRUE;
  sample_pose.flags=0;
  CHECK(vr_render_pair_owner(90,&aim,&pressure)==42&&aim.j==1.f&&pressure>.74f,"co-op sidearm denied");
  ++now;
  CHECK(vr_render_pair_owner(90,&aim,&pressure)==42&&pressure==0.f&&aim.j==1.f,"visual sample repeated trigger during tracking gap");
  sample_pose.trigger=155;sample_pose.flags=VR_RELOAD;
  CHECK(vr_render_pair_owner(90,NULL,NULL)==42&&vr_render_pair_owner(90,&aim,NULL)==42,"ownership or aim lost");
  CHECK(vr_render_pair_owner(90,NULL,&pressure)==42&&pressure>.6f,"ownership query consumed fresh trigger");
  CHECK(vr_render_pair_take_reload(90)&&!vr_render_pair_take_reload(90),"reload did not fire once");
  sample_pose.trigger=191;sample_pose.flags=VR_RELOAD;
  ++now;
  CHECK(vr_render_pair_owner(90,NULL,&pressure)==42&&pressure==0.f&&!vr_render_pair_take_reload(90),"stale trigger or reload survived");
  distributed_vr[0].received=now;sample_pose.trigger=120;sample_pose.flags=0;
  CHECK(vr_render_pair_owner(90,NULL,&pressure)==42&&pressure>.46f,"tracking recovery lost fresh trigger");
  host_pair=FALSE;CHECK(vr_render_pair_owner(90,NULL,NULL)==NONE,"disabled host accepted sidearm");
  host_pair=TRUE;coop_active=FALSE;CHECK(vr_render_pair_owner(90,NULL,NULL)==NONE,"competitive pairing enabled");
  coop_active=TRUE;connection=_game_connection_network_client;
  CHECK(vr_render_pair_owner(90,NULL,NULL)==NONE,"client spawned sidearm fire");
  connection=_game_connection_network_server;sample_pose.weapon=99;
  CHECK(vr_render_pair_owner(90,NULL,NULL)==NONE,"stale primary accepted");
  sample_pose.weapon=88;stowed_weapon.object.owner_player_index=3;
  CHECK(vr_render_pair_owner(90,NULL,NULL)==NONE,"foreign sidearm accepted");
  return 0;
 }
 if(!strncmp(case_name,"pair-hud",8)){
  BOOL left=!strcmp(case_name,"pair-hud-left");
  if(left)dominant="left";
  stereo.active=stereo.readouts=stereo.weapon_tracking_required=stereo.weapon_camera_valid=TRUE;
  stereo.paired=stereo.support_pose_valid=TRUE;
  stereo.pair_unit=42;stereo.pair_slot=1;stereo.pair_weapon=90;stereo.pair_hand=left;
  next_weapon=1;stowed_weapon.object.parent_object_index=NONE;stowed_weapon.object.owner_player_index=1;
  stowed_weapon.item.flags=FLAG(_item_attached_to_unit_bit);
  render.camera.window_bounds=(rectangle2d){10,20,650,500};
  sidearm_state.magazine_count=1;
  sidearm_state.magazines[0].rounds_loaded=9;
  sidearm_state.magazines[0].rounds_remaining=64;
  for(int eye=0;eye<2;eye++){
   stereo.eye=eye;hud_draw_vr_sidearm(42);
   CHECK(sidearm_draws==eye+1 && !strcmp(sidearm_text,left?"RIGHT  9 / 64":"LEFT  9 / 64"),"eye or handedness");
  }
  distributed_vr[0].reload_unit=42;distributed_vr[0].reload_weapon=90;
  distributed_vr[0].reload_until=103;distributed_host_time=100;
  connection=_game_connection_network_client;coop_active=host_pair=TRUE;
  hud_draw_vr_sidearm(42);
  CHECK(strstr(sidearm_text,"RELOADING"),"confirmed guest reload");
  CHECK(!network_vr_pair_reload_visible(43,90)&&!network_vr_pair_reload_visible(42,91),"wrong reload owner");
  distributed_vr[0].reload_tick=100;distributed_host_time=103;
  CHECK(network_vr_pair_reload_visible(42,90),"waiting for inventory");
  distributed_received_times[0][0]=103;hud_draw_vr_sidearm(42);
  CHECK(strstr(sidearm_text,"RELOADING"),"same-tick pre-refill inventory flashed stale ammo");
  distributed_host_time=106;distributed_received_times[0][0]=106;
  sidearm_state.magazines[0].rounds_loaded=12;sidearm_state.magazines[0].rounds_remaining=61;
  hud_draw_vr_sidearm(42);
  CHECK(strstr(sidearm_text,"12 / 61"),"first post-reload inventory hidden");
  distributed_received_times[0][0]=99;distributed_host_time=108;
  CHECK(!network_vr_pair_reload_visible(42,90),"lost snapshot expiry");
  connection=_game_connection_local;
  sidearm_state.magazines[0].reloading=TRUE;hud_draw_vr_sidearm(42);
  CHECK(strstr(sidearm_text,"RELOADING"),"reload state");
  sidearm_state.magazines[0].reloading=FALSE;sidearm_state.magazines[0].rounds_loaded=0;
  hud_draw_vr_sidearm(42);CHECK(strstr(sidearm_text,"RELOAD"),"reload hint");
  sidearm_state.magazines[0].rounds_remaining=0;hud_draw_vr_sidearm(42);
  CHECK(strstr(sidearm_text,"EMPTY"),"empty hint");
  sidearm_state.magazine_count=0;sidearm_state.age=.25f;hud_draw_vr_sidearm(42);
  CHECK(strstr(sidearm_text,"75%"),"battery");
  sidearm_state.overheated=TRUE;hud_draw_vr_sidearm(42);
  CHECK(strstr(sidearm_text,"OVERHEATED"),"overheat");
  int visible_draws=sidearm_draws;
  hidden=TRUE;hud_draw_vr_sidearm(42);hidden=FALSE;
  stereo.readouts=FALSE;hud_draw_vr_sidearm(42);stereo.readouts=TRUE;
  stereo.inset=TRUE;stereo.eye=NONE;hud_draw_vr_sidearm(42);stereo.inset=FALSE;stereo.eye=0;
  stereo.active=FALSE;hud_draw_vr_sidearm(42);stereo.active=TRUE;
  stereo.support_pose_valid=FALSE;hud_draw_vr_sidearm(42);stereo.support_pose_valid=TRUE;
  stowed_weapon.object.owner_player_index=2;hud_draw_vr_sidearm(42);stowed_weapon.object.owner_player_index=1;
  stereo.paired=FALSE;hud_draw_vr_sidearm(42);
  CHECK(sidearm_draws==visible_draws,"offhand overlay leaked outside the paired eye pass");return 0;
 }
 if(!strcmp(case_name,"pair") || !strcmp(case_name,"pair-left") ||
    !strcmp(case_name,"pair-grip-hold") || !strcmp(case_name,"pair-grip-toggle") || !strncmp(case_name,"pair-insert",11)) {
  grab_enabled=!strncmp(case_name,"pair-grip-",10);
  toggle=!strcmp(case_name,"pair-grip-toggle");
  int offhand=!strcmp(case_name,"pair-left")||toggle||!strcmp(case_name,"pair-insert-left");
  unsigned long flags=0;real pressure;real_vector3d aim;
  if(offhand)dominant="left";
  stereo.aim_unit=42;stereo.aim_synced=TRUE;stereo.reference_serial=1;stereo.yaw_cos=1;
  input.hand[0].aim.valid=input.hand[1].aim.valid=TRUE;
  input.hand[offhand].aim.orientation[3]=1;
  next_weapon=1;stowed_mount=_stowed_weapon_hip;
  stowed_weapon.object.parent_object_index=NONE;stowed_weapon.object.owner_player_index=1;
  stowed_weapon.item.flags=FLAG(_item_attached_to_unit_bit);
  reload_definition.weapon.triggers.count=1;
  CHECK(!vr_render_pair_input(0,42,0,TRUE,FALSE,&flags),"unexpected pairing at rest");
  CHECK(openxr_sidearm_grip,"available sidearm did not reserve support grip");
  openxr_gamepad_read(&pad,FALSE);
  input.hand[offhand].squeeze=1;input.hand[0].buttons=_vr_button_secondary;
  openxr_gamepad_read(&pad,FALSE);
  CHECK(!pad.bAnalogButtons[XINPUT_GAMEPAD_WHITE]&&pad.bAnalogButtons[XINPUT_GAMEPAD_Y],"grip leaked or Switch blocked");
  CHECK(vr_render_pair_input(0,42,0,TRUE,TRUE,&flags)&&activated_weapon==90,"owned local sidearm did not activate");
  if(!strncmp(case_name,"pair-insert",11)){
   int free_hand=1-offhand;
   boolean resume=!strcmp(case_name,"pair-insert-resume");
   toggle=resume||!strcmp(case_name,"pair-insert-toggle")||!strcmp(case_name,"pair-insert-loss");
   grab_enabled=reload_enabled=rack_enabled=TRUE;
   stereo.grip_active=TRUE;stereo.grip_unit=42;stereo.grip_hand=free_hand;
   stereo.grip_reference=1;stereo.grip_toggle=toggle;stereo.grip_held=FALSE;
   stereo.active=stereo.origin_valid=stereo.weapon_camera_valid=stereo.weapon_tracking_required=stereo.support_pose_valid=TRUE;
   stereo.eye=0;stereo.aim_hand=free_hand;input.eye[0].valid=input.eye[1].valid=TRUE;
   input.hand[0].aim.orientation[3]=input.hand[1].aim.orientation[3]=1.f;
   input.hand[0].grip.valid=input.hand[1].grip.valid=TRUE;
   input.hand[0].buttons=input.hand[1].buttons=0;
   input.hand[offhand].aim.position[0]=.25f;
   stowed_weapon.definition_index=1;held_name="weapons\\pistol";
   reload_definition.weapon.magazines.count=1;
   reload_definition.weapon.magazines.contents=(struct weapon_magazine_definition){12,12};
   stowed_weapon.weapon.magazines[0].rounds_total=64;stowed_weapon.weapon.magazines[0].rounds_loaded=7;
   draw_model.nodes.count=3;
   stereo.support_pose=(real_matrix4x3){1,{{{1,0,0},{0,1,0},{0,0,1},{1,2,3}}}};
   stereo.reload_free_pose=stereo.support_pose;stereo.free_pose_valid=TRUE;
#define SIDE_STEP(x,y,z,g) do { \
    input.hand[free_hand].grip.position[0]=(x);input.hand[free_hand].grip.position[1]=(y); \
    input.hand[free_hand].grip.position[2]=(z);input.hand[free_hand].squeeze=(g); \
    stereo.pair_tick=++now;draw_test_sidearm(stereo.support_pose); \
    vr_render_player_reload(0,42,TRUE,0,&flags);CHECK(!flags,"primary reload leaked"); \
   } while(0)
   SIDE_STEP(.3f,0,0,0);
   CHECK(stereo.reload_well_weapon==90&&stereo.reload_magazine_node==1,"missing sidearm well");
   input.hand[1].buttons=_vr_button_secondary;
   SIDE_STEP(.3f,0,0,0);
   CHECK(!stereo.pair_reload,"sidearm fired reload on press");
   if(!strcmp(case_name,"pair-insert-tap")){
    input.hand[1].buttons=0;
    SIDE_STEP(.3f,0,0,0);
    CHECK(vr_render_pair_take_reload(90)&&!vr_render_take_physical_reload(90),"tap did not request ordinary reload");
    return 0;
   }
   for(int i=0;i<8;i++)SIDE_STEP(.3f,0,0,0);
   CHECK(stereo.reload_ejected&&!stereo.pair_reload,"sidearm ejection");
   connection=_game_connection_network_client;
   coop_active=host_pair=manual_host=TRUE;
   input.eye[0].orientation[3]=input.eye[1].orientation[3]=1.f;
   input.hand[0].grip.orientation[3]=input.hand[1].grip.orientation[3]=1.f;
   stereo.pair_pressure=1.f;
   CHECK(vr_render_sample(42,&sample_pose)&&sample_pose.sidearm==90&&sample_pose.weapon==88&&
    (sample_pose.flags&(VR_STOWED|VR_MANUAL|VR_RELOAD))==(VR_STOWED|VR_MANUAL)&&!sample_pose.trigger,
    "guest manual sidearm state or trigger suppression");
   manual_host=FALSE;
   CHECK(vr_render_sample(42,&sample_pose)&&!(sample_pose.flags&VR_MANUAL),"legacy host received manual well");
   connection=_game_connection_local;coop_active=host_pair=FALSE;
   stereo.pair_pressure=0.f;
   input.hand[1].buttons=0;
   SIDE_STEP(.3f,0,0,0);
   SIDE_STEP(0,-.1f,0,1);
   CHECK(stereo.reload_spent_held,"spent magazine missed");
   vr_render_equipment(0,42,TRUE,FALSE);
   CHECK(vr_render_stowed(42),"reload grip drew rifle");
   SIDE_STEP(0,-.1f,0,0);
   if(toggle){
    CHECK(stereo.reload_spent_held,"toggle dropped magazine");
    SIDE_STEP(0,-.1f,0,1);
    SIDE_STEP(0,-.1f,0,0);
   }
   SIDE_STEP(free_hand?.22f:-.22f,-.66f,-.06f,1);
   CHECK(stereo.reload_held,"fresh magazine missed");
   SIDE_STEP(0,0,.08f,!toggle);
   CHECK(stereo.rack_wait&&!stereo.pair_reload,"insertion skipped slide");
   SIDE_STEP(0,0,0,0);
   CHECK(stereo.rack_anchor_valid,"missing pistol slide");
   SIDE_STEP(0,.087f,.0418f,1);
   SIDE_STEP(0,.087f,.14f,!toggle);
   CHECK(stereo.rack_gripped&&!stereo.pair_reload,"slide released early");
   if(resume||!strcmp(case_name,"pair-insert-loss")){
    input.hand[free_hand].grip.valid=FALSE;
    for(int i=0;i<VR_MAGAZINE_TRACKING_TICKS;i++){
     vr_render_equipment(0,42,TRUE,FALSE);
     SIDE_STEP(0,.087f,.14f,1);
     CHECK(vr_render_stowed(42)&&stereo.rack_gripped&&!stereo.pair_reload,"lost grasp during grace");
    }
    if(resume){
     input.hand[free_hand].grip.valid=TRUE;
     vr_render_equipment(0,42,TRUE,FALSE);
     SIDE_STEP(0,.087f,.14f,1);
     CHECK(vr_render_stowed(42)&&stereo.rack_gripped&&!stereo.pair_reload,"held grip released on recovery");
     SIDE_STEP(0,.087f,.14f,0);
    }else ++now;
   }
   if(!strcmp(case_name,"pair-insert-loss")||!strcmp(case_name,"pair-insert-nan")||!strcmp(case_name,"pair-insert-stow")){
    boolean stow=!strcmp(case_name,"pair-insert-stow");
    if(stow)input.hand[offhand].squeeze=0;
    else if(toggle)input.hand[free_hand].grip.valid=FALSE;
    else input.hand[free_hand].squeeze=NAN;
    vr_render_equipment(0,42,TRUE,FALSE);
    CHECK(vr_render_stowed(42),"invalid free grip redrew the holstered primary");
    vr_render_pair_input(0,42,0,TRUE,FALSE,&flags);
    vr_render_player_reload(0,42,TRUE,0,&flags);
    CHECK(stereo.paired==!stow&&!flags&&!stereo.pair_reload&&!stereo.rack_wait&&!stereo.reload_pending&&
     !vr_render_defer_auto_reload(90),"interrupted slide requested ammo or left the host waiting");
    input.hand[free_hand].grip.valid=TRUE;
    input.hand[free_hand].squeeze=1;
    vr_render_equipment(0,42,TRUE,FALSE);
    CHECK(vr_render_stowed(42),"stale grip drew primary on reacquisition");
    input.hand[free_hand].squeeze=0;
    vr_render_equipment(0,42,TRUE,FALSE);
    input.hand[free_hand].squeeze=1;
    vr_render_equipment(0,42,TRUE,FALSE);
    CHECK(!vr_render_stowed(42),"fresh squeeze failed after interrupted reload");
    return 0;
   }
   SIDE_STEP(0,.087f,.14f,toggle);
   CHECK(vr_render_pair_take_reload(90)&&!vr_render_pair_take_reload(90)&&vr_render_take_physical_reload(90)&&
    !vr_render_take_physical_reload(90),"sidearm reload was not consumed once");
#undef SIDE_STEP
   return 0;
  }
  if(grab_enabled){
   input.hand[0].buttons=0;
   input.hand[offhand].trigger=.95f;
   for(int i=0;i<3;i++){
    input.hand[offhand].squeeze=i==2?.45f:1.f;
    vr_render_pair_input(0,42,0,TRUE,FALSE,&flags);
    CHECK(stereo.paired,"sidearm lost before neutral");
   }
   input.hand[offhand].squeeze=.1f;
   flags=FLAG(_unit_control_throw_grenade_bit)|FLAG(_unit_control_weapon_secondary_trigger_bit);
   vr_render_pair_input(0,42,0,TRUE,FALSE,&flags);
   CHECK(stereo.paired==toggle&&!flags,"sidearm grip release or trigger suppression");
   if(toggle) {
    input.hand[offhand].squeeze=.9f;
    vr_render_pair_input(0,42,0,TRUE,FALSE,&flags);
   }
   CHECK(!stereo.paired&&vr_render_pair_owner(90,NULL,NULL)==NONE,"sidearm still active");
   flags=FLAG(_unit_control_throw_grenade_bit)|FLAG(_unit_control_weapon_primary_trigger_bit);
   vr_render_pair_input(0,42,0,TRUE,FALSE,&flags);
   CHECK(flags==FLAG(_unit_control_weapon_primary_trigger_bit),"sidearm stow leaked grenade or blocked primary");
   input.hand[offhand].trigger=0;
   vr_render_pair_input(0,42,0,TRUE,FALSE,&flags);
   CHECK(!stereo.pair_release,"trigger not restored at neutral");
   input.hand[offhand].squeeze=1;
   input.hand[0].buttons=_vr_button_secondary;
   CHECK(vr_render_pair_input(0,42,0,TRUE,TRUE,&flags)&&stereo.paired,"immediate redraw failed");
   input.hand[0].buttons=0;
   vr_render_pair_input(0,42,0,TRUE,FALSE,&flags);
   CHECK(stereo.paired,"redraw inherited a stale squeeze");
   input.hand[0].buttons=_vr_button_secondary;
   CHECK(vr_render_pair_input(0,42,0,TRUE,TRUE,&flags)&&!stereo.paired,"explicit holster chord failed");
   return 0;
  }
  input.hand[offhand].grip.position[2]=-.38f;
  real_point3d muzzle;
  input.hand[offhand].trigger=.95f;input.hand[0].buttons=0;
  flags=FLAG(_unit_control_throw_grenade_bit)|FLAG(_unit_control_weapon_secondary_trigger_bit)|FLAG(_unit_control_weapon_primary_trigger_bit);
  vr_render_pair_input(0,42,0,TRUE,FALSE,&flags);
  CHECK(vr_render_pair_ray(90,42,&muzzle,&aim)&&fabsf(muzzle.x-.38f/METRES_PER_WORLD_UNIT)<.0001f,"local grip ray");
  barrel_count=1;
  CHECK(vr_render_pair_ray(90,42,&muzzle,&aim)&&fabsf(muzzle.x-.38f/METRES_PER_WORLD_UNIT-.056f)<.0001f,
    "local sidearm did not fire from muzzle");
  struct muzzle_pulse light={90,42,0,0};
  real_point3d flash;
  real_matrix4x3 root,child,expected[3];
  CHECK(muzzle_marker(&light,&flash)&&distance3d(&muzzle,&flash)<.0001f,"local light ignored offhand");
  CHECK(vr_render_weapon_effect_node(90,0,&root)&&vr_render_weapon_effect_node(90,1,&child),"no offhand particle node");
  vr_render_mount_weapon(&draw_model,&root,expected);
  CHECK(distance3d(&child.position,&expected[1].position)<.0001f&&!vr_render_weapon_effect_node(90,2,&child)&&
   !vr_render_weapon_effect_node(88,0,&child),"bad child or wrong gun");
  stereo.active=stereo.weapon_tracking_required=stereo.weapon_camera_valid=stereo.support_pose_valid=TRUE;
  stereo.eye=0;stereo.support_pose=root;stereo.support_pose.position.y+=.04f;
  CHECK(vr_render_weapon_effect_node(90,0,&child)&&fabsf(child.position.y-root.position.y-.04f)<.0001f,
   "particle missed late controller movement");
  stereo.eye=1;
  CHECK(muzzle_marker(&light,&flash)&&fabsf(flash.y-muzzle.y-.04f)<.0001f,"right eye flash detached");
  real_point3d sprite;real_vector3d axis;
  CHECK(render_particle_place(&test_sprite,&sprite,&axis)&&distance3d(&sprite,&flash)<.0001f&&axis.i>.999f,
   "offhand sprite and muzzle light disagree");
  stereo.active=stereo.weapon_tracking_required=stereo.weapon_camera_valid=stereo.support_pose_valid=FALSE;
  stowed_weapon.object.flags|=FLAG(_object_connected_to_map_bit);
  CHECK(!vr_render_weapon_effect_node(90,0,&child)&&!muzzle_marker(&light,&flash),"loose weapon attached to hand");
  stowed_weapon.object.flags&=~FLAG(_object_connected_to_map_bit);
  CHECK(vr_render_pair_owner(90,&aim,&pressure)==42&&pressure==.95f&&aim.i==1.f &&
   flags==FLAG(_unit_control_weapon_primary_trigger_bit),"second trigger interfered with primary or threw grenade");
  vr_render_shot(1,90);CHECK(last_haptic_hand==offhand,"sidearm pulsed wrong hand");
  flags=0;
  vr_render_player_reload(0,42,TRUE,0,&flags);
  input.hand[1].buttons=_vr_button_secondary;
  vr_render_player_reload(0,42,TRUE,0,&flags);
  CHECK(flags==FLAG(_unit_control_weapon_reload_bit)&&!vr_render_pair_take_reload(88)&&
    vr_render_pair_take_reload(90)&&!vr_render_pair_take_reload(90),"dual reload lost or duplicated");
  flags=0;
  vr_render_player_reload(0,42,TRUE,0,&flags);
  CHECK(!flags&&!vr_render_pair_take_reload(90),"held reload repeated on sidearm");
  input.hand[1].buttons=0;
  face_maps[0]="reload";
  vr_render_player_reload(0,42,TRUE,0,&flags);
  input.hand[offhand].buttons=offhand?_vr_button_secondary:_vr_button_primary;
  vr_render_player_reload(0,42,TRUE,0,&flags);
  CHECK(!flags&&vr_render_pair_take_reload(90),"offhand reload leaked to primary");
  input.hand[1-offhand].buttons=offhand?_vr_button_primary:_vr_button_secondary;
  vr_render_player_reload(0,42,TRUE,0,&flags);
  CHECK(flags==FLAG(_unit_control_weapon_reload_bit)&&!vr_render_pair_take_reload(90),"overlapping reload lost");
  stereo.grip_active=TRUE;stereo.grip_unit=42;stereo.grip_held=FALSE;
  input.hand[0].buttons=input.hand[1].buttons=0;flags=0;
  vr_render_player_reload(0,42,TRUE,0,&flags);
  input.hand[1-offhand].buttons=offhand?_vr_button_primary:_vr_button_secondary;
  vr_render_player_reload(0,42,TRUE,0,&flags);
  CHECK(!flags&&!vr_render_pair_take_reload(90),"bound button reloaded stowed gun");
  input.hand[0].buttons=input.hand[1].buttons=0;face_maps[0]="jump";
  vr_render_player_reload(0,42,TRUE,0,&flags);
  input.hand[1].buttons=_vr_button_secondary;
  vr_render_player_reload(0,42,TRUE,0,&flags);
  CHECK(!flags&&vr_render_pair_take_reload(90),"shared reload failed to target drawn gun only");
  stereo.grip_active=FALSE;
  {
   int before=haptic_calls;
   connection=_game_connection_network_client;coop_active=host_pair=TRUE;
   struct weapon_magazine *mag=&stowed_weapon.weapon.magazines[0];
   reload_definition.weapon.magazines.count=1;
   mag->rounds_loaded=10;mag->rounds_total=64;
   reload_definition.weapon.triggers.contents.firing_effects.count=1;
   reload_definition.weapon.triggers.contents.firing_effects.contents.effects[0].index=17;
   vr_render_pair_feedback(42,90,offhand,NONE);
   CHECK(mag->rounds_loaded==10,"legacy feedback spent ammo");
   vr_render_pair_feedback(42,90,offhand,9);
   CHECK(mag->rounds_loaded==9&&replayed==2&&lit==2,"guest did not see confirmed shot");
   reload_definition.weapon.triggers.contents.firing_effects.contents.effects[0].index=18;
   vr_render_pair_feedback(42,90,offhand,12);
   CHECK(mag->rounds_loaded==9,"ack refilled magazine");
   reload_definition.weapon.magazines.count=0;
   vr_render_pair_feedback(42,90,offhand,0);
   CHECK(mag->rounds_loaded==9,"battery used conventional count");
   reload_definition.weapon.magazines.count=1;
   CHECK(haptic_calls==before+4&&last_haptic_hand==offhand,"guest sidearm feedback missing");
   vr_render_pair_feedback(42,88,offhand,0);vr_render_pair_feedback(42,90,1-offhand,0);
   vr_render_pair_feedback(43,90,offhand,0);
   stowed_weapon.object.owner_player_index=2;vr_render_pair_feedback(42,90,offhand,0);
   stowed_weapon.object.owner_player_index=1;coop_active=FALSE;vr_render_pair_feedback(42,90,offhand,0);
   host_pair=FALSE;connection=_game_connection_local;vr_render_pair_feedback(42,90,offhand,0);
   CHECK(replayed==2&&lit==4,"unsafe, unrelated or repeated feedback effects");
   CHECK(haptic_calls==before+4 && mag->rounds_loaded==9 && mag->rounds_total==64,
    "stale or unrelated feedback");
  }
  flags=0;input.hand[0].buttons=input.hand[1].buttons=0;face_maps[0]="use";
  input.hand[offhand].trigger=.95f;
  gun_angles[offhand][0]=30.;revision++;
  vr_render_pair_input(0,42,0,TRUE,FALSE,&flags);
  CHECK(vr_render_pair_owner(90,&aim,&pressure)==42&&fabsf(aim.k-.5f)<.0001f,"paired shot ignored physical hand pitch");
  dominant=offhand?"right":"left";
  CHECK(vr_render_pair_owner(90,NULL,NULL)==NONE,"paired shot followed a hand swap");
  dominant=offhand?"left":"right";
  stowed_weapon.object.owner_player_index=2;
  CHECK(vr_render_pair_owner(90,NULL,NULL)==NONE,"ownership loss allowed offhand");
  stowed_weapon.object.owner_player_index=1;connection=1;
  CHECK(vr_render_pair_owner(90,NULL,NULL)==NONE,"offhand leaked into network session");
  connection=0;dual_wield=0;
  CHECK(vr_render_pair_owner(90,NULL,NULL)==NONE,"disabled sidearm fired");
  flags=FLAG(_unit_control_throw_grenade_bit)|FLAG(_unit_control_weapon_primary_trigger_bit);
  vr_render_pair_input(0,42,0,TRUE,FALSE,&flags);
  CHECK(flags==FLAG(_unit_control_weapon_primary_trigger_bit),"disable threw grenade");
  flags=FLAG(_unit_control_throw_grenade_bit);
  vr_render_pair_input(0,42,0,TRUE,FALSE,&flags);
  CHECK(!flags&&!openxr_sidearm_grip,"held trigger leaked grenade or disabled sidearm retained grip");
  input.hand[offhand].trigger=0;
  flags=FLAG(_unit_control_throw_grenade_bit);
  vr_render_pair_input(0,42,0,TRUE,FALSE,&flags);
  CHECK(flags,"neutral did not return grenade control");
  dual_wield=1;input.focused=FALSE;
  vr_render_pair_input(0,42,0,TRUE,FALSE,&flags);
  CHECK(vr_render_pair_owner(90,NULL,NULL)==NONE,"focus loss retained second trigger");return 0;
 }
 if(!strcmp(case_name,"feedback")) {
  vr_render_shot(2,88);vr_render_hit(1,20);vr_render_hit(0,0);
  CHECK(!haptic_calls,"nonlocal action or zero damage vibrated");
  vr_render_shot(1,88);
  CHECK(haptic_calls==1&&last_haptic_hand==1,"missing weapon-hand pulse");
  stereo.support_held=TRUE;stereo.support_weapon=88;
  vr_render_shot(1,88);
  CHECK(haptic_calls==3&&last_haptic_hand==0,"missing brace pulse");
  vr_render_hit(0,15);
  CHECK(haptic_calls==5,"missing damage pulses");return 0;
 }
 if(!strcmp(case_name,"visor")) {
  real_point3d head;
  struct vr_openxr_frame frame=input;
  unit.object.parent_object_index=100;
  holster_marker_name="head";
  CHECK(!vr_render_vehicle_head(42,&head),"missing head must fall back");
  holster_marker_count=1;holster_marker_position=(real_point3d){1,2,3};
  CHECK(vr_render_vehicle_head(42,&head)&&head.z==3,"missing seated visor");
  offered_vehicle.object.forward.i=1;offered_vehicle.object.up.k=1;
  frame.eye[0].position[0]=-.032f;frame.eye[1].position[0]=.032f;
  frame.eye[0].position[1]=frame.eye[1].position[1]=1.1f;
  stereo.origin[1]=1.8f;
  seat_camera(42,&head,&frame);
  CHECK(fabsf(frame.eye[0].position[1]-1.8f)<.0001f && frame.eye[1].position[0]==.032f,"standing lift or IPD lost");
  offered_vehicle.object.forward=(real_vector3d){0,1,0};offered_vehicle.object.position.z=5;
  head.z=42;frame.eye[0].position[1]=1.2f;
  seat_camera(42,&head,&frame);
  CHECK(head.x==-2&&head.y==1&&head.z==8&&fabsf(frame.eye[0].position[1]-1.9f)<.0001f,"vehicle anchor or lean lost");
  unit.unit.parent_seat_index=1;head.z=9;
  seat_camera(42,&head,&frame);
  CHECK(head.z==9,"passenger inherited driver height");
  unit.object.parent_object_index=NONE;
  CHECK(!vr_render_vehicle_head(42,&head),"seat leaked on foot");
  return 0;
 }
 if(!strcmp(case_name,"scope-hud")){
  stereo.eye=NONE;stereo.inset=TRUE;
  CHECK(!vr_render_scope_pass()&&vr_render_readouts(FALSE),"desktop HUD suppressed");
  stereo.active=TRUE;
  CHECK(vr_render_scope_pass()&&!vr_render_readouts(TRUE),"disabled visor leaked into scope");
  stereo.readouts=TRUE;
  CHECK(vr_render_readouts(TRUE)&&!vr_render_readouts(FALSE),"scope included unit HUD");
  for(stereo.eye=0;stereo.eye<2;stereo.eye++){
   CHECK(!vr_render_scope_pass()&&vr_render_readouts(FALSE)&&!vr_render_readouts(TRUE),"eye HUD ownership");
  }
  stereo.eye=NONE;stereo.inset=FALSE;
  CHECK(!vr_render_scope_pass()&&vr_render_readouts(TRUE),"zoom fallback suppressed HUD");return 0;
 }
 if(!strcmp(case_name,"leg-fit")) {
  real_point3d waist={1.4f,2.6f,.4f},a={1.97f,3.04f,.35f},b={2.03f,2.96f,.35f},centre={2,3,.35f},p,q;
  real_vector3d body={1,0,0};
  real_point3d neck={2.04f,3.03f,.52f};
  real_matrix4x3 pose;
  stereo.active=TRUE;
  for(int eye=0;eye<2;eye++){
   struct render_camera *camera=&stereo.windows[2*eye].render_camera;
   camera->forward=(real_vector3d){0,0,-1};
   camera->up=(real_vector3d){0,1,0};
   camera->position=(real_point3d){eye?5.01f:4.99f,7,.6f};
  }
  for(stereo.eye=0;stereo.eye<2;stereo.eye++){
   CHECK(vr_render_leg_frame(42,&waist,&body,&a,&b,&neck,&pose),"no tracking");
   matrix4x3_transform_point(&pose,&centre,&p);
   CHECK(fabsf(p.x-5)<.0001f&&fabsf(p.y-6.91f+.1f/METRES_PER_WORLD_UNIT)<.0001f&&p.z==centre.z,"hip centre or height changed");
   matrix4x3_transform_point(&pose,&a,&p);matrix4x3_transform_point(&pose,&b,&q);
   CHECK(p.x<q.x&&fabsf(p.y-q.y)<.0001f,"legs twisted");
   CHECK(vr_render_leg_frame(42,&waist,&body,NULL,NULL,NULL,&pose),"custom rig fallback");
   height_mode="real_size";stereo.height_locked=stereo.floor_space=TRUE;stereo.origin[1]=1.04f;
   CHECK(vr_render_leg_frame(42,&waist,&body,&a,&b,NULL,&pose),"scaled leg frame");
   matrix4x3_transform_point(&pose,&centre,&p);
   CHECK(fabsf(p.y-7+(.04f+.1f/METRES_PER_WORLD_UNIT)*1.04f/(.62f*METRES_PER_WORLD_UNIT))<.0001f&&p.z==centre.z,"short hip placement");
   height_mode="standing";
  }
  return 0;
 }
 if(!strcmp(case_name,"discard")){
  real_matrix4x3 mag={0};mag.up.k=1.f;mag.scale=1.f;mag.position.z=.5f;
  stereo.eye=0;stereo.render_time=1000000000;
  stereo.reload_ejected=TRUE;stereo.reload_weapon=88;
  stereo.weapon_camera.up.k=1;
  spent_mag_track(88,77,&mag);
  CHECK(!spent_mag.loose,"stationary magazine dropped");
  mag.position.z-=.01f;stereo.render_time+=10000000;
  spent_mag_track(88,77,&mag);
  CHECK(spent_mag.loose&&stereo.reload_spent_removed&&spent_mag.velocity.k<0,"flick lost");
  real z=spent_mag.pose.position.z;
  stereo.eye=1;spent_mag_track(88,77,&mag);
  CHECK(spent_mag.pose.position.z==z,"other eye moved magazine");
  stereo.eye=0;blocked=TRUE;bounce_plane.k=1.f;
  spent_mag.velocity.i=1.f;
  spent_mag_step(.01f);
  CHECK(spent_mag.velocity.k>0&&spent_mag.velocity.i>0&&spent_mag.velocity.i<1,"no floor bounce or slide");
  bounce_plane.i=-1.f;bounce_plane.k=0.f;
  spent_mag_step(.01f);
  CHECK(spent_mag.velocity.i<0&&global_current_collision_user_depth==0,"wall bounce or collision stack");
  blocked=FALSE;stereo.reload_spent_removed=FALSE;stereo.reload_spent_held=TRUE;
  stereo.render_time+=10000000;spent_mag_track(88,77,&mag);
  mag.position.x+=.02f;stereo.render_time+=10000000;spent_mag_track(88,77,&mag);
  stereo.reload_spent_held=FALSE;stereo.reload_spent_removed=stereo.discard_magazine=TRUE;
  stereo.render_time+=10000000;spent_mag_track(88,77,&mag);
  CHECK(spent_mag.loose&&spent_mag.velocity.i>1.f,"release lost hand velocity");
  stereo.render_time+=10000000;spent_mag_track(99,77,&mag);
  CHECK(!spent_mag.loose,"magazine crossed weapons");
  return 0;
 }
 if(!strcmp(case_name,"hud-fit")) {
  {
   struct render_camera view={0};struct render_frustum lens={-12};
   view.window_bounds.x1=640;view.window_bounds.y1=480;
   stereo.active=TRUE;stereo.eye=0;unit.unit.player_index=1;unit.object.parent_object_index=NONE;
   CHECK(reticle_projection_range(10.f,0.f)==10.f&&
    reticle_projection_range(.1f,4.f)==.1f&&
    fabsf(reticle_projection_range(10.f,4.f)*METRES_PER_WORLD_UNIT-4.f)<.0001f,
    "fixed depth must cap projection only and respect nearer cover");
   CHECK(reticle_distance_scale(.25f)>reticle_distance_scale(1.f)&&
    reticle_distance_scale(1.f)>reticle_distance_scale(2.f)&&
    reticle_distance_scale(2.f)>reticle_distance_scale(20.f)&&
    reticle_distance_scale(20.f)>reticle_distance_scale(100.f)&&
    reticle_distance_scale(100.f)>.30f,"reticle distance curve flat or unreadable");
   global_current_collision_user_depth=1;reload_weapon.object.parent_object_index=42;
   unit.object.owner_team_index=1;target_unit.object.owner_team_index=2;
   hit_metres=20.f;sight_depth=4.f;
   vr_render_reticle_begin(0,88,&view,&lens);
   CHECK(stereo.reticle_scale<1.0f&&stereo.reticle_scale>.5f,"distant reticle did not shrink");
   CHECK(stereo.reticle_visible&&stereo.reticle_offset.x==-12,"left eye projection");
   real far_scale=stereo.reticle_scale;
   CHECK(fabsf(stereo.reticle_range-20.f)<.001f&&fabsf(stereo.reticle_target.x-.2f-4.f/METRES_PER_WORLD_UNIT)<.001f&&
    stereo.reticle_target.y==-.08f,"fixed presentation depth replaced impact range or muzzle");
   CHECK(vr_render_reticle_color(0x81123567)==0x81ff4646,"enemy tint lost alpha");
   target_unit.object.owner_team_index=1;hit_metres=1.f;
   stereo.bounds[0].x1=2;stereo.bounds[0].y1=1;
   CHECK(vr_render_reticle_aspect()==.5f,"left eye bitmap aspect");
   stereo.eye=1;lens.shift=12;
   CHECK(vr_render_reticle_aspect()==1.f,"degenerate frustum");
   vr_render_reticle_begin(0,88,&view,&lens);
   CHECK(stereo.reticle_visible&&stereo.reticle_offset.x==12,"right eye projection");
   CHECK(ray_calls==1&&projection_calls==2&&settings_reads==2,"duplicate stereo work");
   CHECK(stereo.reticle_scale==far_scale&&stereo.reticle_tint==0xff4646,"eyes disagree");
   stereo.reticle_checked=FALSE;stereo.eye=0;
   vr_render_reticle_begin(0,88,&view,&lens);
   CHECK(stereo.reticle_scale>far_scale&&fabsf(stereo.reticle_target.x-.2f-1.f/METRES_PER_WORLD_UNIT)<.001f,"near hit size or parallax wrong");
   CHECK(vr_render_reticle_color(0x81123567)==0x8162ff85,"friendly tint lost alpha");
   stereo.reticle_checked=FALSE;target_unit.unit.active_camouflage=1.f;
   vr_render_reticle_begin(0,88,&view,&lens);
   CHECK(vr_render_reticle_color(0x81123567)==0x81123567,"invisible unit revealed");
   stereo.reticle_checked=FALSE;hit_metres=0.f;
   vr_render_reticle_begin(0,88,&view,&lens);
   CHECK(stereo.reticle_scale<far_scale&&stereo.reticle_visible&&global_current_collision_user_depth==1,"sky ray size or collision stack");
   global_current_collision_user_depth=0;
   stereo.reticle_checked=FALSE;sight_depth=-1;
   vr_render_reticle_begin(0,88,&view,&lens);
   CHECK(!stereo.reticle_visible&&ray_calls==4&&projection_calls==5,"hidden reticle did work");
   stereo.active=FALSE;
  }
  {
   real_point2d point={320,240};real x=320,y=240,scale=1;
   stereo.reticle_scoped=TRUE;
   CHECK(!vr_render_reticle_place(&point,&scale),"hidden reticle drawn");
   stereo.reticle_visible=TRUE;stereo.reticle_offset.x=-80.25f;stereo.reticle_offset.y=32.5f;stereo.reticle_scale=1.5f;
   CHECK(vr_render_reticle_place(&point,&scale)&&scale==1.5f,"reticle size lost");
   vr_render_reticle_pivot(&x,&y);
   CHECK(x==239.75f&&y==272.5f&&point.x==x&&point.y==y,"aim and scale pivot diverged");
   stereo.reticle_scoped=FALSE;
   vr_render_reticle_pivot(&x,&y);
   CHECK(x==239.75f&&y==272.5f,"offset leaked to flat HUD");
  }
  real_vector3d gaze={1,0,0},side={0,1,0},up={0,0,1};
  float symmetric[4]={-tanf(.8f),tanf(.8f),tanf(.8f),-tanf(.8f)},box[4],projection[2][4];
  CHECK(scope_rect(&gaze,&gaze,&up,symmetric,1.6f,0.f,.60f,box)&&fabsf(box[0]+box[2]*.5f-.5f)<.0001f&&
   fabsf(box[2]/box[3]-1.6f)<.0001f,"scope projection or aspect");
  float original=box[2];scope_size=1.5;
  boolean lens_requested=TRUE;
  CHECK(!scope_layout(0,&lens_requested)&&!lens_requested,"disabled inset");
  window_enabled=lens_enabled=1;
  CHECK(!scope_layout(NONE,&lens_requested)&&!scale_reads,"unzoomed layout work");
  aim_mode="controller_3dof";
  float pair_scale=scope_layout(0,&lens_requested);
  CHECK(!lens_requested&&pair_scale==1.5f,"direction scope followed cosmetic hand");
  for(int i=0;i<2;i++)
   CHECK(scope_rect(&gaze,&gaze,&up,symmetric,1.6f,i?-.02f:.02f,.60f*pair_scale,box),"missing eye");
  CHECK(scale_reads==1,"duplicate stereo scale read");
  direction_size=.75;
  CHECK(scope_layout(0,&lens_requested)==.75f&&!lens_requested,"HAND 3DOF scope size ignored");
  direction_size=NAN;
  CHECK(scope_layout(0,&lens_requested)==1.5f&&!lens_requested,"bad 3DOF size did not inherit");
  direction_size=.75;
  aim_mode="controller";scope_size=NAN;
  CHECK(scope_layout(1,&lens_requested)==1.f&&lens_requested,"tracked lens fallback");
  scope_size=1.5;
  CHECK(scope_rect(&gaze,&gaze,&up,symmetric,1.6f,0.f,.60f*pair_scale,box)&&fabsf(box[2]-1.5f*original)<.0001f,"scope size ignored");
  CHECK(!scope_rect(&side,&gaze,&up,symmetric,1.6f,0.f,.60f,box),"offscreen scope clamped into view");
  {
   real_point3d hand={.4f/METRES_PER_WORLD_UNIT,0,0},lens,mirror;
   struct render_camera view={0};view.forward=gaze;view.up=up;
   float l[4],r[4];scope_size=1.f;
   scope_lens_position("sniper rifle",&hand,&gaze,&up,FALSE,&lens);
   CHECK(fabsf(lens.x*METRES_PER_WORLD_UNIT-.50f)<.001f,"sniper lens offset");
   view.position.y=.032f/METRES_PER_WORLD_UNIT;
   CHECK(tracked_scope_rect(&lens,&view,symmetric,1.6f,1.f,l),"left lens");
   view.position.y=-view.position.y;
   CHECK(tracked_scope_rect(&lens,&view,symmetric,1.6f,1.f,r),"right lens");
   CHECK(l[0]>r[0]&&fabsf((l[0]-r[0])*2*symmetric[1]-.128f)<.0001f&&l[1]==r[1],"lens disparity");
   lens.x*=2.f;
   CHECK(tracked_scope_rect(&lens,&view,symmetric,1.6f,1.f,r)&&fabsf(2*r[2]-l[2])<.0001f,"lens size at distance");
   lens.x=0;
   CHECK(!tracked_scope_rect(&lens,&view,symmetric,1.6f,1.f,r),"lens behind near limit");
   scope_lens_position("rocket launcher",&hand,&gaze,&up,FALSE,&lens);
   scope_lens_position("rocket launcher",&hand,&gaze,&up,TRUE,&mirror);
   CHECK(lens.y!=0&&lens.y==-mirror.y,"left-hand launcher");
   scope_lens_position("pistol",&hand,&gaze,&up,FALSE,&lens);
   CHECK(fabsf(lens.z*METRES_PER_WORLD_UNIT-.065f)<.0001f,"pistol height");
   offset_test=3;
   scope_lens_position("pistol",&hand,&gaze,&up,FALSE,&lens);
   scope_lens_position("pistol",&hand,&gaze,&up,TRUE,&mirror);
   CHECK(fabsf(lens.x*METRES_PER_WORLD_UNIT-.47f)<.0001f&&fabsf(lens.z*METRES_PER_WORLD_UNIT-.035f)<.0001f&&
    fabsf(lens.y*METRES_PER_WORLD_UNIT+.06f)<.0001f&&lens.y==-mirror.y,"sight offset or mirroring");
   scope_lens_position("sniper rifle",&hand,&gaze,&up,TRUE,&lens);
   CHECK(fabsf(lens.x*METRES_PER_WORLD_UNIT-.50f)<.0001f&&!lens.y,"offset leaked to sniper");
   offset_test=NAN;scope_lens_position("pistol",&hand,&gaze,&up,FALSE,&lens);
   CHECK(fabsf(lens.z*METRES_PER_WORLD_UNIT-.065f)<.0001f,"invalid adjustment accepted");
  }
  float transform[2][4], ray[2][2];
  stereo.hud_curved=TRUE;
  CHECK(!vr_render_hud_curved(),"world reticle curved outside HUD");
  stereo.hud_drawing=TRUE;
  CHECK(vr_render_hud_curved(),"curved readouts disabled");
  for(int width=640;width<=2560;width*=2){
   float units=2.f/width;
   hud_bend_setup(width,480,units,.032f,1.f);
   float full=stereo.hud_bend;
   for(int i=0;i<=4;i++){
    float x=width*.25f,y=0;
    stereo.eye=0;
    hud_bend_setup(width,480,units,.032f,i*.25f);
    CHECK(fabsf(stereo.hud_bend-full*i*.25f)<.00001f,"wrong arc strength");
    vr_render_hud_vertex(&x,&y);
    CHECK(x>=width*.25f&&x<width*.5f&&y>=0.f&&y<240.f,"invalid quarter point");
    if(!i)CHECK(x==width*.25f&&y==0,"zero arc changed flat UI");
   }
   hud_bend_setup(width,480,units,.032f,NAN);
   CHECK(stereo.hud_bend==full,"invalid curve lost default");
   float previous=-100.f;
   for(int i=0;i<=32;i++){
    float x=width*i/32.f,y=0.f,l=x,r=x,ly=y,ry=y;
    stereo.eye=0;vr_render_hud_vertex(&l,&ly);
    stereo.eye=1;vr_render_hud_vertex(&r,&ry);
    CHECK(l>previous&&l>=r&&ly==ry&&ly>=-48.f&&ly<=48.f,"folded HUD or vertical disparity");
    CHECK(fabsf(l+r-width)<.001f||i!=16,"centre changed");
    if(i==0||i==32)CHECK(fabsf(l+r-2.f*x)<.001f&&l>r,"edge or depth changed");
    if(i==8)CHECK(l>x&&r>x,"flat HUD instead of arc");
    previous=l;
   }
  }
  stereo.hud_curved=FALSE;
  CHECK(!vr_render_hud_curved(),"disabled curvature active");
  struct vr_openxr_frame frame={0};
  float fov[2][4]={{-.9f,.65f,.8f,-.72f},{-.65f,.9f,.76f,-.84f}};
  memcpy(frame.fov,fov,sizeof(fov));
  eye_tangents(&frame,projection);
  CHECK(hud_view_fit(projection,hud_convergence(&frame),FALSE,854,480,0.f,transform),"valid asymmetric eye FOV rejected");
  for(int eye=0;eye<2;eye++){
   float x=(100.f-transform[eye][2])/transform[eye][0];
   float y=(100.f-transform[eye][3])/transform[eye][1];
   float left=tanf(fov[eye][0]),right=tanf(fov[eye][1]);
   float down=tanf(fov[eye][3]),up=tanf(fov[eye][2]);
   ray[eye][0]=(left+right)*.5f+x*(right-left)*.5f;
   ray[eye][1]=(up+down)*.5f+y*(up-down)*.5f;
   CHECK(fabsf(ray[eye][0]-ray[eye][1]*-1)<.0001f,"readout has unequal angular aspect");
   CHECK(x>-.85f&&x<.85f&&y>-.85f&&y<.85f,"readout falls outside the eye's central view");
  }
  CHECK(fabsf(ray[0][0]-ray[1][0])<.0001f&&fabsf(ray[0][1]-ray[1][1])<.0001f,"readout does not fuse across asymmetric eyes");
  {
   float auto_scale=transform[0][0];
   {
    float tight[2][4]={{-1,1,.8f,-.9f},{-1,1,.6f,-.85f}},fit[2][4];
    CHECK(hud_view_fit(tight,0,TRUE,640,640,120.f,fit),"narrow vertical HUD fit failed");
    float units=1.f/fit[0][0],x=640.f,y=0;
    hud_bend_setup(640,640,units,0,1.f);
    vr_render_hud_vertex(&x,&y);
    CHECK((320.f-y)*units<=.8f*.6f+.00001f&&y<0,"curved readout outside narrower eye");
   }
   float old_l=transform[0][2],old_r=transform[1][2];
   frame.eye[0].valid=frame.eye[1].valid=TRUE;
   frame.eye[0].position[0]=-.032f;frame.eye[1].position[0]=.032f;
   panel_depth=2;
   float shift=hud_convergence(&frame), lbox[4],rbox[4];
   CHECK(shift>0 && scope_rect(&gaze,&gaze,&up,symmetric,1.6f,shift,.60f,lbox) &&
    scope_rect(&gaze,&gaze,&up,symmetric,1.6f,-shift,.60f,rbox) &&
    fabsf((lbox[0]-rbox[0])*tanf(.8f)-shift)<.00001f && lbox[1]==rbox[1],
    "scope convergence or vertical alignment mismatch");
   CHECK(hud_view_fit(projection,hud_convergence(&frame),FALSE,854,480,0,transform)&&transform[0][2]<old_l&&transform[1][2]>old_r&&
     fabsf(transform[0][2]-old_l+transform[1][2]-old_r)<.001f,"HUD convergence invalid");
   panel_depth=1;
   CHECK(hud_view_fit(projection,hud_convergence(&frame),TRUE,854,480,120.f,transform)&&
    (tanf(.65f)-tanf(-.9f))*854.f/(4.f*transform[0][0])+1.414214f*hud_convergence(&frame)<=.8f*tanf(.65f)+.0001f,
    "curved HUD overflow at closest viewing distance");
   CHECK(hud_view_fit(projection,hud_convergence(&frame),FALSE,854,480,120.f,transform)&&
    (tanf(.65f)-tanf(-.9f))*854.f/(4.f*transform[0][0])+hud_convergence(&frame)<=.8f*tanf(.65f)+.0001f,
    "close HUD disparity pushed ammo or health beyond binocular margin");
   panel_depth=0;
   float left=tanf(fov[0][0]),right=tanf(fov[0][1]);
   float half_width;
   CHECK((right-left)*854.f/(4.f*auto_scale)<=tanf(38.f*(float)_pi/180.f)+.0001f,"HUD outside central view");
   CHECK((right-left)*854.f/(4.f*auto_scale)>tanf(30.f*(float)_pi/180.f),"auto HUD still too small");
   float pixels[2][2], pitch=0.f;
   waypoint_size(projection,854,480,.45f,pixels);
   for(int e=0;e<2;e++){
    float m[4], x=e?150.f:172.f, y=43.f;
    CHECK(waypoint_fit(x,y,854,480,pixels[e],m),"no marker fit");
    CHECK(fabsf((x-427-m[2])/m[0]-(x-427)/427)<.0001f&&
          fabsf((y-240-m[3])/m[1]-(y-240)/-240)<.0001f,"marker drifts off target");
    float px=(projection[e][1]-projection[e][0])/(2*m[0]),py=(projection[e][3]-projection[e][2])/(2*m[1]);
    CHECK(fabsf(px-py)<.000001f&&427/m[0]<=.451f&&-240/m[1]<=.451f,"marker stretched or oversized");
    CHECK(!e||fabsf(px-pitch)<.000001f,"eyes disagree on waypoint size");
    pitch=px;
   }
   CHECK(hud_view_fit(projection,hud_convergence(&frame),FALSE,854,480,35.f,transform),"explicit HUD size refused");
   half_width=(right-left)*854.f/(4.f*transform[0][0]);
   CHECK(fabsf(half_width-tanf(35.f*(float)_pi/360.f))<.0001f,"HUD did not use the requested angle");
   CHECK(hud_view_fit(projection,hud_convergence(&frame),FALSE,854,480,120.f,transform),"maximum HUD size refused");
   half_width=(right-left)*854.f/(4.f*transform[0][0]);
   CHECK(fabsf(half_width-.8f*right)<.0001f,"wide HUD crossed the shared eye margin");
   CHECK(hud_view_fit(projection,hud_convergence(&frame),FALSE,854,480,NAN,transform) && transform[0][0]==auto_scale,
     "invalid HUD size did not restore automatic fit");
  }
  frame.fov[0][0]=NAN;
  eye_tangents(&frame,projection);
  CHECK(!hud_view_fit(projection,hud_convergence(&frame),FALSE,854,480,0.f,transform),"invalid FOV accepted");
  return 0;
 }
 if(!strncmp(case_name,"support-",8)) {
  real_euler_angles2d facing={0,0};real_vector2d throttle={0,0};
  struct render_camera base={{0,0,0},{1,0,0},{0,0,1}};
  char const *scenario=case_name+8;
  int i,hand=strcmp(scenario,"left")&&strcmp(scenario,"authored-left")&&strcmp(scenario,"overlap-left")&&strcmp(scenario,"fit-left"),offhand=1-hand;real before;
  if(!hand)dominant="left";
  support_enabled=TRUE;stereo.origin_valid=TRUE;stereo.reference_serial=1;stereo.yaw_cos=1;
  input.hand[0].aim.valid=input.hand[1].aim.valid=TRUE;
  input.hand[0].aim.orientation[3]=input.hand[1].aim.orientation[3]=1;
  input.hand[offhand].grip.position[0]=.1f;input.hand[offhand].grip.position[2]=-.4f;
  unit.unit.current_weapon_index=0;unit.unit.weapon_object_indices[0]=88;
  held_weapon.definition_index=1;held_weapon.object.parent_object_index=42;
  if(!strcmp(scenario,"fit")||!strcmp(scenario,"fit-left")){
   float ray[3]={0,0,-1},up[3],side[3];
   int stick=vr_openxr_turn_hand();
   aim_mode="controller_3dof";turn_mode="smooth";turn_speed=.5;
   CHECK(controller_turn_delta(&input,.2f)==.2f,"centered stick scaled native turn");
   input.hand[stick].stick[0]=.9f;
   CHECK(controller_turn_delta(&input,.2f)==.1f,"smooth turn multiplier ignored");
   turn_speed=NAN;
   CHECK(controller_turn_delta(&input,.2f)==.2f,"invalid smooth rate used");
   input.hand[stick].stick[0]=0;
   gun_angles[hand][0]=30;gun_angles[hand][1]=15;gun_angles[hand][2]=20;
   gun_angles[offhand][0]=-30;
   CHECK(vr_render_player_aim(0,42,TRUE,0,0,&facing,&throttle),"no calibrated aim");
   CHECK(fabsf(facing.pitch-_pi/6.f)<.0001f&&fabsf(sinf(facing.yaw)+sinf(_pi/12.f))<.0001f,
         "native pitch/yaw disagreed with aim %f %f",facing.pitch,facing.yaw);
   for(i=0;i<2;i++){
    prepare_weapon_camera(&base,&input);
    CHECK(stereo.weapon_camera_valid&&fabsf(stereo.weapon_camera.forward.k-.5f)<.0001f&&
      fabsf(stereo.weapon_camera.up.k-.8660254f*cosf(_pi/9.f))<.0001f,"gun pitch or roll");
    CHECK(stereo.support_pose_valid&&stereo.support_pose.forward.i>.999f,"fit twisted empty hand");
   }
   CHECK(angle_reads==3,"settings re-read during stereo render");
   weapon_axis(offhand,input.hand[offhand].aim.orientation,FALSE,side);
   CHECK(fabsf(side[1]+.5f)<.0001f,"calibration leaked between hands");
   stereo.paired=TRUE;stereo.pair_hand=offhand;
   prepare_weapon_camera(&base,&input);
   CHECK(fabsf(stereo.support_pose.forward.k+.5f)<.0001f,"sidearm sight disagreed with shot");
   stereo.paired=FALSE;
   gun_angles[hand][0]=NAN;gun_angles[hand][1]=46;gun_angles[hand][2]=-46;revision++;
   weapon_axis(hand,input.hand[hand].aim.orientation,FALSE,ray);
   weapon_axis(hand,input.hand[hand].aim.orientation,TRUE,up);
   CHECK(ray[2]==-1.f&&up[1]==1.f,"invalid angles or stale calibration");
   hip_ms=40;input.sample_time=1000000000;
   controller_zoom_direction(&input,&unit,ray,TRUE);
   CHECK(stereo.filter_ms==40,"3DOF did not inherit normal smoothing");
   direction_ms=20;controller_zoom_direction(&input,&unit,ray,TRUE);
   CHECK(stereo.filter_ms==20,"3DOF smoothing ignored");
   direction_ms=0;controller_zoom_direction(&input,&unit,ray,TRUE);
   CHECK(!stereo.zoom_time,"3DOF explicit off ignored");
   return 0;
  }
  if(!strcmp(scenario,"direction")){
   aim_mode="controller_3dof";vector_queries=0;
   for(connection=0;connection<=2;connection++){
    input.hand[hand].aim.position[0]=connection?.35f:-.35f;now++;
    CHECK(vr_render_player_aim(0,42,TRUE,0,0,&facing,&throttle)&&fabsf(facing.yaw)<.001f,"translation steered direction aim");
   }
   input.hand[hand].aim.orientation[1]=input.hand[hand].aim.orientation[3]=.70710678f;
   CHECK(vr_render_player_aim(0,42,TRUE,0,0,&facing,&throttle)&&fabsf(sinf(facing.yaw))>.99f,"rotation ignored");
   CHECK(!vector_queries,"redundant hand convergence");
   aim_mode="controller";
   CHECK(vr_render_player_aim(0,42,TRUE,0,0,&facing,&throttle)&&vector_queries==1,"normal convergence lost");
   aim_mode="controller_3dof";input.hand[hand].aim.valid=FALSE;
   CHECK(!vr_render_player_aim(0,42,TRUE,0,0,&facing,&throttle),"lost tracking accepted");
   return 0;
  }
  if(!strcmp(scenario,"net-grenade")){
   gestures=TRUE;input.hand[0].aim.orientation[1]=input.hand[0].aim.orientation[3]=.70710678f;
   for(connection=0;connection<=2;connection++){
    for(int state=0;state<4;state++){
     unit.unit.grenade_throw_state=state;now++;
     CHECK(vr_render_player_aim(0,42,TRUE,facing.yaw,0,&facing,&throttle),"lost aim");
     CHECK((sinf(facing.yaw)>.98f)==(connection!=0&&(state==1||state==2)),"unexpected hand for connection %d state %d",connection,state);
    }
   }
   connection=1;unit.unit.grenade_throw_state=2;
   for(int gap=0;gap<4;gap++){
    blocked=gap==0;stereo.paired=gap==1;input.hand[0].grip.valid=gap!=2;gestures=gap!=3;now++;
    CHECK(vr_render_player_aim(0,42,TRUE,facing.yaw,0,&facing,&throttle)&&fabsf(facing.yaw)<.01f,"fallback %d failed",gap);
   }
   CHECK(!haptic_calls,"aim alone generated a release pulse");return 0;
  }
  if(!strcmp(scenario,"zoom")){
   float v[3]={0,0,-1};
   input.sample_time=1000000000;zoom_level=0;zoom_ms=40;
   controller_zoom_direction(&input,&unit,v,TRUE);
   input.sample_time+=20000000;v[0]=.1f;
   controller_zoom_direction(&input,&unit,v,FALSE);
   CHECK(v[0]>.038f&&v[0]<.041f&&stereo.zoom_time==1000000000,"render altered history or missed filter");
   v[0]=.1f;v[2]=-1;controller_zoom_direction(&input,&unit,v,TRUE);
   CHECK(v[0]>.038f&&v[0]<.041f,"simulation filter disagreed");
   input.sample_time+=20000000;v[0]=.16f;
   stereo.support_held=TRUE;controller_zoom_direction(&input,&unit,v,TRUE);
   CHECK(v[0]==.16f,"brace changed with stale aim");
   input.sample_time+=20000000;v[0]=-.7f;controller_zoom_direction(&input,&unit,v,TRUE);
   CHECK(v[0]==-.7f,"fast turn delayed");
   zoom_level=NONE;controller_zoom_direction(&input,&unit,v,TRUE);
   CHECK(!stereo.zoom_time,"zoom release kept history");
   zoom_level=0;zoom_ms=0;controller_zoom_direction(&input,&unit,v,TRUE);
   CHECK(!stereo.zoom_time,"disabled filter retained history");
   hip_ms=40;zoom_level=NONE;v[0]=0;v[2]=-1;
   controller_zoom_direction(&input,&unit,v,TRUE);
   input.sample_time+=20000000;v[0]=.1f;controller_zoom_direction(&input,&unit,v,TRUE);
   CHECK(v[0]>.038f&&v[0]<.041f,"unzoomed aim ignored");
   input.sample_time+=20000000;zoom_level=1;zoom_ms=40;v[0]=.1f;
   controller_zoom_direction(&input,&unit,v,TRUE);
   CHECK(v[0]==.1f&&stereo.filter_ms==40,"zoom transition inherited stale aim");
   second_ms=70;controller_zoom_direction(&input,&unit,v,TRUE);
   CHECK(stereo.filter_ms==70,"second zoom override ignored");
   second_ms=0;controller_zoom_direction(&input,&unit,v,TRUE);
   CHECK(!stereo.zoom_time,"second zoom off ignored");return 0;
  }
  if(!strcmp(scenario,"relative")){
   movement="left";input.eye[0].valid=input.eye[1].valid=TRUE;input.hand[0].aim.orientation[1]=input.hand[0].aim.orientation[3]=.70710678f;
   throttle.i=1;throttle.j=0;
   CHECK(vr_render_player_aim(0,42,TRUE,0,0,&facing,&throttle)&&throttle.j>.98f,"offhand heading ignored");
   hand_move_angle=-90;throttle.i=1;throttle.j=0;
   CHECK(vr_render_player_aim(0,42,TRUE,0,0,&facing,&throttle)&&throttle.i>.98f&&fabsf(throttle.j)<.02f,"walking calibration wrong");return 0;
  }
  if(!strcmp(scenario,"toggle")){
   toggle=TRUE;for(i=0;i<4;i++){
    input.hand[0].squeeze=i%2;now++;vr_render_player_aim(0,42,TRUE,0,0,&facing,&throttle);
    CHECK(stereo.support_held==(i==1||i==2),"toggle state wrong at %d",i);
   }
   input.hand[0].squeeze=0;now++;vr_render_player_aim(0,42,TRUE,0,0,&facing,&throttle);
   float x=input.hand[0].grip.position[0];
   input.hand[0].grip.position[0]=x+.4f;
   input.hand[0].squeeze=1;now++;vr_render_player_aim(0,42,TRUE,0,0,&facing,&throttle);
   CHECK(!stereo.support_held,"out of reach grip latched");
   input.hand[0].grip.position[0]=x;
   now++;vr_render_player_aim(0,42,TRUE,0,0,&facing,&throttle);
   CHECK(!stereo.support_held,"empty squeeze later braced weapon");
   input.hand[0].squeeze=0;now++;vr_render_player_aim(0,42,TRUE,0,0,&facing,&throttle);
   input.hand[0].squeeze=1;now++;vr_render_player_aim(0,42,TRUE,0,0,&facing,&throttle);
   CHECK(stereo.support_held,"fresh squeeze failed to brace");return 0;
  }
  if(!strcmp(case_name+8,"mapping")) {
   openxr_gamepad_read(&pad,FALSE);input.hand[offhand].squeeze=1;openxr_gamepad_read(&pad,FALSE);
   CHECK(!pad.bAnalogButtons[XINPUT_GAMEPAD_WHITE],"support grip also emitted its native action");
   talk=offhand?"right_grip":"left_grip";input.hand[offhand].squeeze=0;openxr_gamepad_read(&pad,FALSE);
   input.hand[offhand].squeeze=1;openxr_gamepad_read(&pad,FALSE);
   CHECK(openxr_talk_held&&!pad.bAnalogButtons[XINPUT_GAMEPAD_WHITE],"support grip stole PTT");
   talk="off";support_enabled=FALSE;openxr_gamepad_read(&pad,FALSE);
   CHECK(!memcmp(&pad,&neutral,sizeof(pad)),"changing support layout retained held gameplay input");
   input.hand[offhand].squeeze=0;openxr_gamepad_read(&pad,FALSE);
   input.hand[offhand].squeeze=1;openxr_gamepad_read(&pad,FALSE);
   CHECK(pad.bAnalogButtons[XINPUT_GAMEPAD_WHITE],"disabled support lost native grip mapping");return 0;
  }
  if(!strcmp(case_name+8,"held"))input.hand[offhand].squeeze=1;
  CHECK(vr_render_player_aim(0,42,TRUE,0,0,&facing,&throttle),"support setup lost native aim");
  if(!strcmp(case_name+8,"held")) {
   CHECK(!stereo.support_weight&&!stereo.support_held,"held grip attached on activation");
   input.hand[offhand].squeeze=0;now++;vr_render_player_aim(0,42,TRUE,facing.yaw,0,&facing,&throttle);
  }
  if(!strcmp(scenario,"reach")){
   brace_reach=.4;input.hand[offhand].squeeze=1;now++;
   vr_render_player_aim(0,42,TRUE,0,0,&facing,&throttle);
   CHECK(!stereo.support_held&&!haptic_calls,"axial distance ignored lateral grip separation");
   input.hand[offhand].grip.position[2]=-.35f;now++;
   vr_render_player_aim(0,42,TRUE,0,0,&facing,&throttle);
   CHECK(stereo.support_held&&haptic_calls==1,"short reach did not engage");
   input.hand[offhand].squeeze=0;now++;
   vr_render_player_aim(0,42,TRUE,0,0,&facing,&throttle);
   CHECK(!stereo.support_held,"could not release short brace");
   input.hand[offhand].grip.position[2]=-.77f;brace_reach=.8;input.hand[offhand].squeeze=1;now++;
   vr_render_player_aim(0,42,TRUE,0,0,&facing,&throttle);
   CHECK(stereo.support_held&&haptic_calls==2,"extended reach did not engage");return 0;
  }
  if(!strncmp(scenario,"authored",8)) {
   real_point3d point;
   real lateral=hand?.4f:-.4f;
   BOOL expected=strcmp(scenario,"authored-miss")&&strcmp(scenario,"authored-stale");
   BOOL found;
   if(!strcmp(scenario,"authored")||!strcmp(scenario,"authored-left"))
    brace_reach=.2; /* valid authored grips still own their reach */
   stereo.active=stereo.weapon_camera_valid=TRUE;stereo.eye=0;
   authored_marker_count=!strcmp(scenario,"authored-duplicate")?2:strcmp(scenario,"authored-absent")!=0;
   authored_marker_position=(real_point3d){.4f/METRES_PER_WORLD_UNIT,-lateral/METRES_PER_WORLD_UNIT,0};
   if(!strcmp(scenario,"authored-invalid"))authored_marker_position.z=NAN;
   found=first_person_weapon_authored_point(88,"vr_support",&point);
   vr_render_support_grip(0,88,found?&point:NULL);
   if(!strcmp(scenario,"authored")||!strcmp(scenario,"authored-left"))input.hand[offhand].grip.position[0]=lateral;
   if(!strcmp(scenario,"authored-stale"))
    for(i=0;i<5;i++){now++;vr_render_player_aim(0,42,TRUE,facing.yaw,0,&facing,&throttle);}
   input.hand[offhand].squeeze=1;
   now++;vr_render_player_aim(0,42,TRUE,facing.yaw,0,&facing,&throttle);
   CHECK(haptic_calls==expected&&(!expected||last_haptic_hand==offhand),"marker feedback differed from actual grip");
   CHECK(stereo.support_held==expected,"authored support reach or stock fallback differed");
   return 0;
  }
  if(!strcmp(case_name+8,"near"))input.hand[offhand].grip.position[2]=-.01f;
  if(!strcmp(case_name+8,"far"))input.hand[offhand].grip.position[2]=-1.f;
  if(!strcmp(case_name+8,"side"))input.hand[offhand].grip.position[0]=.4f;
  input.hand[offhand].squeeze=1;
  now++;vr_render_player_aim(0,42,TRUE,facing.yaw,0,&facing,&throttle);
  if(!strcmp(case_name+8,"duplicate")) {
   before=stereo.support_weight;
   CHECK(before>0&&before<1,"blend did not start progressively");
   for(i=0;i<8;i++) {
    vr_render_player_aim(0,42,TRUE,facing.yaw,0,&facing,&throttle);prepare_weapon_camera(&base,&input);
   }
   CHECK(haptic_calls==1&&last_haptic_hand==offhand,"duplicate sample repeated grip feedback");
   CHECK(stereo.support_weight==before,"same-tick/eye calls advanced support blend");return 0;
  }
  for(i=0;i<8;i++){now++;vr_render_player_aim(0,42,TRUE,facing.yaw,0,&facing,&throttle);}
  if(!strcmp(case_name+8,"near")||!strcmp(case_name+8,"far")||!strcmp(case_name+8,"side")) {
   CHECK(!stereo.support_weight&&!stereo.support_held,"out-of-reach squeeze braced a weapon");
   input.hand[offhand].grip.position[0]=.1f;input.hand[offhand].grip.position[2]=-.4f;
   now++;vr_render_player_aim(0,42,TRUE,facing.yaw,0,&facing,&throttle);
   CHECK(haptic_calls==1&&stereo.support_held&&stereo.support_weight>0,"squeeze before reaching did not brace");
   input.hand[offhand].squeeze=0;now++;vr_render_player_aim(0,42,TRUE,facing.yaw,0,&facing,&throttle);
   prepare_weapon_camera(&base,&input);
   CHECK(fabsf(stereo.support_line.i)<.0001f,"released brace kept stale direction");
   CHECK(!stereo.support_held&&!stereo.support_weight&&stereo.support_pose_valid,"release did not immediately free the tracked palm");
   return 0;
  }
  prepare_weapon_camera(&base,&input);
  CHECK(haptic_calls==1&&last_haptic_hand==offhand,"brace feedback must reach only the support hand once");
  CHECK(stereo.support_held&&stereo.support_weight==1&&sinf(facing.yaw)<-.15f&&
   stereo.weapon_camera_valid&&stereo.weapon_camera.forward.j<-.15f,"native aim and weapon posing did not share two-hand direction");
  if(!strcmp(case_name+8,"loop")||!strcmp(case_name+8,"left")||!strcmp(case_name+8,"held"))return 0;
  if(!strncmp(scenario,"overlap",7)) {
   input.hand[offhand].grip.position[0]=0;input.hand[offhand].grip.position[2]=-.02f;
  }
  if(!strcmp(case_name+8,"tracking"))input.hand[offhand].grip.valid=FALSE;
  if(!strcmp(case_name+8,"reference"))input.reference_serial=stereo.reference_serial=2;
  if(!strcmp(case_name+8,"ownership"))held_weapon.object.parent_object_index=43;
  if(!strcmp(case_name+8,"one-handed"))held_name="weapons\\pistol\\pistol";
  if(!strcmp(case_name+8,"ptt"))talk=offhand?"right_grip":"left_grip";
  if(!strcmp(case_name+8,"nonfinite"))input.hand[offhand].grip.position[0]=NAN;
  if(!strcmp(case_name+8,"weapon"))unit.unit.weapon_object_indices[0]=89;
  if(!strcmp(case_name+8,"seat"))unit.object.parent_object_index=99;
  if(!strcmp(case_name+8,"release"))input.hand[offhand].squeeze=0;
  if(!strcmp(case_name+8,"disabled"))support_enabled=FALSE;
  if(!strcmp(case_name+8,"gap"))now+=30;
  for(i=0;i<8;i++){now++;vr_render_player_aim(0,42,TRUE,facing.yaw,0,&facing,&throttle);}
  CHECK(!stereo.support_held&&!stereo.support_weight,"unavailable state retained two-handed aim");
  if(!strcmp(case_name+8,"one-handed")) {
   static char const *names[]={"weapons\\pistol\\pistol","weapons\\needler\\needler","weapons\\flag\\flag","weapons\\ball\\ball"};
   input.hand[offhand].grip.position[0]=.16f;input.hand[offhand].grip.position[2]=.13f;
   for(i=0;i<4;i++){held_name=names[i];input.hand[offhand].squeeze=0;now++;vr_render_player_aim(0,42,TRUE,facing.yaw,0,&facing,&throttle);
    input.hand[offhand].squeeze=1;now++;vr_render_player_aim(0,42,TRUE,facing.yaw,0,&facing,&throttle);CHECK((stereo.support_weight>0)==(i<2),"sidearm brace or objective exclusion");
    if (i==0) {
     for(int k=0;k<6;k++){now++;vr_render_player_aim(0,42,TRUE,facing.yaw,0,&facing,&throttle);}
     prepare_weapon_camera(&base,&input);
     real gap=distance3d(&stereo.scope_hand,&stereo.support_pose.position)*METRES_PER_WORLD_UNIT;
     CHECK(stereo.support_pose_valid&&gap>.07f&&gap<.09f,"pistol palm did not cup the gun hand");
    }}
  }
  input.hand[offhand].grip.valid=TRUE;input.hand[offhand].grip.position[0]=.1f;
  input.hand[offhand].grip.position[2]=-.4f;
  held_weapon.object.parent_object_index=42;held_name="weapons\\assault rifle\\assault rifle";
  unit.object.parent_object_index=NONE;talk="off";support_enabled=TRUE;input.hand[offhand].squeeze=1;
  now++;vr_render_player_aim(0,42,TRUE,facing.yaw,0,&facing,&throttle);
  if(strcmp(case_name+8,"release"))CHECK(!stereo.support_held&&!stereo.support_weight,"held grip reattached after loss or rebinding");
  input.hand[offhand].squeeze=0;now++;vr_render_player_aim(0,42,TRUE,facing.yaw,0,&facing,&throttle);
  input.hand[offhand].squeeze=1;
  for(i=0;i<8;i++){now++;vr_render_player_aim(0,42,TRUE,facing.yaw,0,&facing,&throttle);}
  CHECK(stereo.support_held&&stereo.support_weight==1,"fresh squeeze did not restore support grip");return 0;
 }
 if(!strncmp(case_name,"touch-",6)){
  char const *test=case_name+6;
  world_enabled=stereo.origin_valid=stereo.aim_synced=TRUE;
  stereo.aim_unit=42;stereo.reference_serial=input.reference_serial;stereo.yaw_cos=1;
  loose.object.parent_object_index=NONE;loose.object.flags=FLAG(_object_connected_to_map_bit);
  loose.object.bounding_sphere_center.x=.05f;loose.object.bounding_sphere_radius=.01f;
  loose_definition.object.acceleration_scale=.25f;
  if(!strncmp(test,"guest-",6)){
   struct vr_player_pose a={0},b;
   connection=_game_connection_network_server;coop_active=1;
   a.unit=42;a.sidearm=a.weapon=NONE;a.flags=VR_OPEN_LEFT;
   a.forward[1][0]=a.up[1][2]=127;
   b=a;b.offset[1][0]=102;
   if(!strncmp(test,"guest-short",11)||!strcmp(test,"guest-stock-floor")){
    test_eye_z=.62f;
    crouch_biped.unit.player_index=2;
    if(strcmp(test,"guest-stock-floor"))test_avatar_scale=.55f;
    a.offset[0][2]=b.offset[0][2]=349;
    a.offset[1][2]=b.offset[1][2]=101;
    if(!strcmp(test,"guest-short-far"))a.offset[1][1]=b.offset[1][1]=520;
    loose.object.bounding_sphere_center.z=101.f/1024.f;
    loose.object.bounding_sphere_center.y=b.offset[1][1]/1024.f;
    blocked=!strcmp(test,"guest-short-wall");
   }
   if(!strcmp(test,"guest-disabled"))world_enabled=FALSE;
   if(!strcmp(test,"guest-client"))connection=_game_connection_network_client;
   if(!strcmp(test,"guest-competitive"))coop_active=0;
   if(!strcmp(test,"guest-wall"))blocked=TRUE;
   if(!strcmp(test,"guest-away"))b.offset[1][0]=-102;
   if(!strcmp(test,"guest-closed"))b.flags=0;
   if(!strcmp(test,"guest-held")){a.flags=b.flags=VR_OPEN_LEFT|VR_LEFT;a.weapon=b.weapon=88;reload_enabled=TRUE;}
   if(!strcmp(test,"guest-switch"))b.flags|=VR_STOWED;
   if(!strcmp(test,"guest-reach"))a.offset[1][1]=b.offset[1][1]=600;
   if(!strcmp(test,"guest-held-item"))loose.object.parent_object_index=42;
   if(!strncmp(test,"guest-paired-",13)){
    host_pair=reload_enabled=TRUE;
    next_weapon=1;stowed_mount=_stowed_weapon_hip;
    stowed_weapon.object.parent_object_index=NONE;stowed_weapon.object.owner_player_index=1;
    stowed_weapon.item.flags=FLAG(_item_attached_to_unit_bit);
    reload_definition.weapon.triggers.count=1;
    a.weapon=b.weapon=88;a.sidearm=b.sidearm=90;
    a.flags=b.flags=VR_STOWED|VR_OPEN_LEFT|(!strcmp(test,"guest-paired-occupied")?0:VR_LEFT);
    if(!strcmp(test,"guest-paired-invalid"))stowed_weapon.object.owner_player_index=2;
    if(!strcmp(test,"guest-paired-change"))a.sidearm=NONE;
   }
   vr_render_remote_touch(&a,&b);
   if(!strcmp(test,"guest-push")||!strcmp(test,"guest-short")||!strcmp(test,"guest-paired-free"))CHECK(pushes==1&&fabsf(pushed.i-102.f/4096.f)<.00001f,"missing host impulse");
   else CHECK(!pushes,"unapproved client impulse");
   return 0;
  }
  int side=!strcmp(test,"dominant")||!strcmp(test,"armed")||!strcmp(test,"released")||!strcmp(test,"stowed");
  if(!strcmp(test,"stowed")){stereo.grip_active=reload_enabled=TRUE;stereo.grip_unit=42;}
  if(!strncmp(test,"paired-",7)||!strcmp(test,"pair-change")){
   side=!strcmp(test,"paired-free");
   stereo.paired=strcmp(test,"pair-change")!=0;
   stereo.pair_hand=0;stereo.pair_unit=42;stereo.pair_weapon=90;
   stereo.grip_active=reload_enabled=TRUE;stereo.grip_unit=42;
   if(!strcmp(test,"pair-change"))side=1;
  }
  if(!strcmp(test,"host")){connection=_game_connection_network_server;coop_active=1;}
  input.hand[side].grip.valid=TRUE;input.hand[side].squeeze=0;input.hand[side].grip.position[2]=0;
  if(!strcmp(test,"armed"))reload_enabled=TRUE;
  if(!strcmp(test,"released"))input.hand[side].squeeze=1;
  if(!strcmp(test,"rack"))stereo.rack_wait=TRUE;
  if(!strcmp(test,"short")){
   height_mode="real_size";
   stereo.floor_space=input.floor_space=stereo.height_locked=TRUE;
   input.eye[0].valid=input.eye[1].valid=TRUE;
   input.eye[0].position[1]=input.eye[1].position[1]=stereo.origin[1]=1.04f;
   input.hand[side].grip.position[1]=.30f;
   loose.object.bounding_sphere_center.z=.30f/METRES_PER_WORLD_UNIT-.62f;
  }
  if(!strcmp(test,"client"))connection=_game_connection_network_client;
  if(!strcmp(test,"held"))loose.object.parent_object_index=42;
  if(!strcmp(test,"away"))loose.object.bounding_sphere_center.x=-.02f;
  if(!strcmp(test,"heavy"))loose_definition.object.acceleration_scale=.125f;
  if(!strcmp(test,"moving"))loose.object.translational_velocity.i=.13f;
  if(!strcmp(test,"blocked"))blocked=1;
  if(!strcmp(test,"reload"))stereo.reload_held=TRUE;
  if(!strcmp(test,"miss"))loose.object.bounding_sphere_center.y=.045f;
  if(!strcmp(test,"weapon-change")||!strcmp(test,"stow-change"))reload_enabled=TRUE;
  vr_render_player_touch(0,42,TRUE);CHECK(!pushes,"pushed on first sample");
  if(!strcmp(test,"weapon-change"))crouch_biped.unit.current_weapon_index=1;
  if(!strcmp(test,"stow-change")){stereo.grip_active=TRUE;stereo.grip_unit=42;}
  if(!strcmp(test,"pair-change"))stereo.paired=TRUE;
  if(!strcmp(test,"hand-change"))dominant="left";
  now+=!strcmp(test,"gap")?2:1;input.hand[side].grip.position[2]=-.3048f;input.hand[side].squeeze=0;
  vr_render_player_touch(0,42,TRUE);vr_render_player_touch(0,42,TRUE);
  if(!strcmp(test,"paired-free")||!strcmp(test,"stowed")||!strcmp(test,"host")||!strcmp(test,"sweep")||!strcmp(test,"heavy")||!strcmp(test,"dominant")||!strcmp(test,"short")){
   CHECK(pushes==1&&fabsf(pushed.i-.1f*loose_definition.object.acceleration_scale)<.00001f,"sweep or mass");
  }else CHECK(!pushes,"unexpected push");
  if(strstr(test,"-change")){
   now++;input.hand[side].grip.position[2]=0;
   vr_render_player_touch(0,42,TRUE);
   CHECK(pushes==1&&pushed.i<0,"fresh contact did not resume");
  }
  CHECK(global_current_collision_user_depth==0,"collision stack leaked");return 0;
 }
 if(!strncmp(case_name,"world-",6)) {
  char const *scenario=case_name+6;
  int hand=strcmp(scenario,"device-left")!=0;
  BOOL boarding=!strncmp(scenario,"seat",4);
  BOOL equip=!strcmp(scenario,"seat-hold")||!strcmp(scenario,"device-toggle");
  BOOL expected=equip||!strcmp(scenario,"seat")||!strcmp(scenario,"device")||!strcmp(scenario,"device-left");
  unsigned long flags=0;
  if(!hand)dominant="left";
  world_enabled=TRUE;stereo.origin_valid=stereo.aim_synced=TRUE;
  stereo.aim_unit=42;stereo.reference_serial=input.reference_serial;stereo.yaw_cos=1;
  player.action_result=boarding?_player_action_result_enter_vehicle:_player_action_result_touch_device;
  player.action_object_index=boarding?100:101;
  seat_marker_count=1;seat_marker_position=(real_point3d){.1f,0,0};
  offered_device.object.bounding_sphere_center=(real_point3d){.1f,0,0};
  input.hand[hand].grip.position[2]=-.3048f;
  if(!strcmp(scenario,"seat-missing"))seat_marker_count=0;
  if(!strcmp(scenario,"seat-ambiguous"))seat_marker_count=2;
  if(!strcmp(scenario,"seat-bad-id"))player.action_seat_index=1;
  if(!strcmp(scenario,"seat-miss"))seat_marker_position.y=.18f;
  if(!strcmp(scenario,"device-absent"))player.action_object_index=100;
  if(!strcmp(scenario,"device-far"))input.hand[hand].grip.position[0]=1.f;
  if(!strcmp(scenario,"device-not-offered"))player.action_result=_player_action_result_reload;
  if(equip){
   grab_enabled=TRUE;toggle=!boarding;
   vr_render_equipment(0,42,TRUE,FALSE);
   CHECK(vr_render_stowed(42),"weapon already drawn");
  }
  vr_render_player_grab(0,42,TRUE,&flags);CHECK(!flags,"world grip emitted before squeeze");
  input.hand[hand].squeeze=1.f;
  if(equip){
   input.hand[hand].squeeze=.72f;
   stereo.holster_armed=TRUE;
   vr_render_equipment(0,42,TRUE,FALSE);
  }
  if(!strcmp(scenario,"device-ptt"))talk="right_grip";
  if(!strcmp(scenario,"device-disabled"))world_enabled=FALSE;
  vr_render_player_grab(0,42,TRUE,&flags);
  CHECK(flags==(expected?(FLAG(_unit_control_action_bit)|FLAG(UNIT_CONTROL_PORT_ACTION_ONLY_BIT)):0),"world grip did not use native Action only");
  if(equip){
   CHECK(vr_render_stowed(42),"using a device or seat drew the weapon");
   CHECK(!stereo.holster_armed,"continuing to squeeze could draw a spare");
   input.hand[hand].squeeze=1.f;
   vr_render_equipment(0,42,TRUE,FALSE);
  }
  flags=0;now++;vr_render_player_grab(0,42,TRUE,&flags);CHECK(!flags,"held world grip repeated the action");
  if(equip){
   CHECK(vr_render_stowed(42),"held world grip redrew the weapon");
   player.action_result=_player_action_result_reload;
   input.hand[hand].squeeze=0;vr_render_equipment(0,42,TRUE,FALSE);
   input.hand[hand].squeeze=1;vr_render_equipment(0,42,TRUE,FALSE);
   CHECK(!vr_render_stowed(42),"fresh squeeze no longer draws");
  }
  return 0;
 }
 if(!strncmp(case_name,"grab-grip-",10)) {
  grab_enabled=reload_enabled=TRUE;toggle=!strcmp(case_name,"grab-grip-toggle");
  stereo.aim_unit=42;stereo.aim_synced=TRUE;stereo.reference_serial=1;
  input.hand[1].squeeze=0;input.hand[0].squeeze=0;
  vr_render_equipment(0,42,TRUE,FALSE);
  CHECK(vr_render_stowed(42)&&!vr_render_stowed(41),"idle should holster only our gun");
  input.hand[1].squeeze=.9f;
  vr_render_equipment(0,42,TRUE,FALSE);
  vr_render_equipment(0,42,TRUE,FALSE);
  CHECK(!vr_render_stowed(42),"grip should draw weapon once");
  input.hand[1].squeeze=.1f;
  vr_render_equipment(0,42,TRUE,FALSE);
  CHECK(vr_render_stowed(42)==!toggle,"release ignored mode");
  if(toggle){
   input.hand[1].squeeze=.95f;
   vr_render_equipment(0,42,TRUE,FALSE);
   CHECK(vr_render_stowed(42),"second squeeze did not holster");
   input.hand[1].squeeze=0;
   vr_render_equipment(0,42,TRUE,FALSE);
  }
  input.hand[1].squeeze=.95f;
  vr_render_equipment(0,42,TRUE,FALSE);
  if(toggle){
   input.hand[1].squeeze=0;
   vr_render_equipment(0,42,TRUE,FALSE);
   CHECK(!stereo.grip_down&&!vr_render_stowed(42),"toggle requires a continued squeeze");
  }
  input.hand[0].buttons=_vr_button_secondary;
  input.hand[1].aim.valid=TRUE;
  input.hand[1].aim.orientation[3]=1.f;
  CHECK(!vr_render_equipment(0,42,TRUE,TRUE)&&vr_drops==0,"level gun dropped on ordinary switch");
  input.hand[0].buttons=0;
  vr_render_equipment(0,42,TRUE,FALSE);
  input.hand[0].buttons=_vr_button_secondary;
  input.hand[1].aim.orientation[0]=-.70710678f;
  input.hand[1].aim.orientation[3]=.70710678f;
  CHECK(vr_render_equipment(0,42,TRUE,TRUE)&&vr_drops==1&&vr_render_stowed(42),"drop missed");
  vr_render_equipment(0,42,TRUE,TRUE);
  CHECK(vr_drops==1&&vr_render_stowed(42),"drop repeated or redrew weapon");
  vr_render_equipment(0,42,FALSE,FALSE);
  CHECK(!vr_render_stowed(42),"left a hidden gun on desktop");
  return 0;
 }
 if(!strncmp(case_name,"grab-",5)) {
  unsigned long flags=0;
  int hand=!strcmp(case_name+5,"left")?0:1;
  if(!hand)dominant="left";
  grab_enabled=TRUE;stereo.origin_valid=stereo.aim_synced=TRUE;
  stereo.aim_unit=42;stereo.reference_serial=1;stereo.yaw_cos=1;
  player.unit_index=42;player.action_result=_player_action_result_pickup_weapon;player.action_object_index=77;
  offered.object.parent_object_index=NONE;offered.object.bounding_sphere_center=(real_point3d){.1f,0,0};
  offered.object.bounding_sphere_radius=.05f;offered.object.forward=(real_vector3d){1,0,0};
  input.hand[hand].grip.position[2]=-.3048f;
  if(!strncmp(case_name+5,"changed-",8)){
   world_enabled=TRUE;
   vr_render_player_grab(0,42,TRUE,&flags);
   input.hand[hand].squeeze=.72f;
   vr_render_player_grab(0,42,TRUE,&flags);
   CHECK(!flags,"partial squeeze took a weapon");
   if(!strcmp(case_name+5,"changed-device")){
    player.action_result=_player_action_result_touch_device;
    player.action_object_index=101;
    offered_device.object.bounding_sphere_center=offered.object.bounding_sphere_center;
   }else{
    held_weapon=offered;
    player.action_object_index=88;
   }
   input.hand[hand].squeeze=1;
   vr_render_player_grab(0,42,TRUE,&flags);
   CHECK(!flags,"replacement target inherited partial squeeze");
   input.hand[hand].squeeze=0;vr_render_player_grab(0,42,TRUE,&flags);
   input.hand[hand].squeeze=1;vr_render_player_grab(0,42,TRUE,&flags);
   CHECK(flags&FLAG(_unit_control_action_bit),"replacement unavailable after neutral");
   return 0;
  }
  if(!strcmp(case_name+5,"toggle-near")) {
   toggle=reload_enabled=TRUE;
   /* Normal per-tick order. Draw before a nearby weapon is offered. */
   for(int step=0;step<7;step++){
    player.action_result=step<2?NONE:_player_action_result_pickup_weapon;
    input.hand[hand].squeeze=step==3?.7f:(step==1||step==4||step==6?1.f:0.f);
    now++;
    vr_render_equipment(0,42,TRUE,FALSE);
    vr_render_player_grab(0,42,TRUE,&flags);
    if(step<6)CHECK(!flags,"holstering submitted a pickup at step %d",step);
    if(step>=3&&step<6)CHECK(vr_render_stowed(42),"holstering re-equipped at step %d",step);
   }
   CHECK(!vr_render_stowed(42)&&flags==(FLAG(_unit_control_action_bit)|FLAG(_unit_control_swap_weapons_bit)),
         "next deliberate grip failed to pick up the offered weapon");
   return 0;
  }
  if(!strcmp(case_name+5,"mapping")) {
   openxr_gamepad_read(&pad,FALSE);input.hand[hand].squeeze=1;input.hand[0].buttons=_vr_button_primary;
   openxr_gamepad_read(&pad,FALSE);
   CHECK(!pad.bAnalogButtons[XINPUT_GAMEPAD_BLACK]&&pad.bAnalogButtons[XINPUT_GAMEPAD_X],"physical grab toggled its native grip action or removed manual Action");
   grab_enabled=FALSE;openxr_gamepad_read(&pad,FALSE);
   CHECK(!memcmp(&pad,&neutral,sizeof(pad)),"live grab change did not require neutral input");
   input.hand[0].buttons=0;input.hand[hand].squeeze=0;openxr_gamepad_read(&pad,FALSE);
   input.hand[hand].squeeze=1;openxr_gamepad_read(&pad,FALSE);
   CHECK(pad.bAnalogButtons[XINPUT_GAMEPAD_BLACK],"disabled grab lost the existing grip binding");return 0;
  }
  if(!strcmp(case_name+5,"held")) {
   input.hand[hand].squeeze=1;vr_render_player_grab(0,42,TRUE,&flags);
   CHECK(!flags,"already-held grip picked up on activation");input.hand[hand].squeeze=0;
  }
  vr_render_player_grab(0,42,TRUE,&flags);
  if(!strcmp(case_name+5,"reach"))input.hand[hand].grip.position[0]=1.f;
  if(!strcmp(case_name+5,"ownership"))offered.object.parent_object_index=42;
  if(!strcmp(case_name+5,"tracking"))input.focused=FALSE;
  if(!strcmp(case_name+5,"ptt"))talk=hand?"right_grip":"left_grip";
  if(!strcmp(case_name+5,"reference"))input.reference_serial++;
  if(!strcmp(case_name+5,"nonfinite"))input.hand[hand].grip.position[0]=NAN;
  if(!strcmp(case_name+5,"trigger"))input.hand[hand].trigger=1.f;
  if(!strcmp(case_name+5,"disabled"))grab_enabled=FALSE;
  input.hand[hand].squeeze=1;vr_render_player_grab(0,42,TRUE,&flags);
  if(!strcmp(case_name+5,"reach")||!strcmp(case_name+5,"ownership")||!strcmp(case_name+5,"tracking")||!strcmp(case_name+5,"ptt")||
     !strcmp(case_name+5,"reference")||!strcmp(case_name+5,"nonfinite")||!strcmp(case_name+5,"trigger")||!strcmp(case_name+5,"disabled")) {
   CHECK(!flags,"unavailable reach/ownership/tracking or PTT caused pickup");
   if(!strcmp(case_name+5,"ptt")) {
    input.hand[hand].squeeze=0;openxr_gamepad_read(&pad,FALSE);
    input.hand[hand].squeeze=1;openxr_gamepad_read(&pad,FALSE);
    CHECK(openxr_talk_held&&!pad.bAnalogButtons[XINPUT_GAMEPAD_BLACK],"physical grab stole grip PTT");
   }
   input.hand[hand].grip.position[0]=0;offered.object.parent_object_index=NONE;input.focused=TRUE;talk="off";
   input.reference_serial=1;input.hand[hand].trigger=0;grab_enabled=TRUE;
   vr_render_player_grab(0,42,TRUE,&flags);CHECK(!flags,"held grip picked up after a disallowed state");
   input.hand[hand].squeeze=0;vr_render_player_grab(0,42,TRUE,&flags);
   input.hand[hand].squeeze=1;vr_render_player_grab(0,42,TRUE,&flags);
  }
  CHECK(flags==(FLAG(_unit_control_action_bit)|FLAG(_unit_control_swap_weapons_bit)),"native pickup/swap input was not emitted");
  flags=0;now+=4;vr_render_player_grab(0,42,TRUE,&flags);CHECK(!flags,"held grip repeated its pickup");
  player.action_object_index+=0x10000;vr_render_player_grab(0,42,TRUE,&flags);
  CHECK(!flags,"a reused native object slot inherited a grip request");
  return 0;
 }
 CASE("mapping") {
  input.hand[0].buttons=_vr_button_primary;
  openxr_gamepad_read(&pad,FALSE);
  CHECK(pad.bAnalogButtons[XINPUT_GAMEPAD_X]&&!pad.bAnalogButtons[XINPUT_GAMEPAD_A],"left primary must use");
  input.hand[0].buttons=0;input.hand[1].buttons=_vr_button_primary;
  openxr_gamepad_read(&pad,FALSE);
  CHECK(pad.bAnalogButtons[XINPUT_GAMEPAD_A]&&!pad.bAnalogButtons[XINPUT_GAMEPAD_X],"right primary must jump");
  unsigned long flags=0;stereo.reference_serial=input.reference_serial;input.hand[1].aim.valid=TRUE;
  input.hand[0].buttons=0;input.hand[1].buttons=_vr_button_secondary;
  vr_render_player_reload(0,42,TRUE,0,&flags);
  CHECK(!flags,"held button leaked into gameplay");
  input.hand[1].buttons=0;vr_render_player_reload(0,42,TRUE,0,&flags);
  input.hand[1].buttons=_vr_button_secondary;
  vr_render_player_reload(0,42,TRUE,0,&flags);
  CHECK(flags==FLAG(_unit_control_weapon_reload_bit),"right secondary must reload");
  flags=0;vr_render_player_reload(0,42,TRUE,0,&flags);
  CHECK(!flags,"held button repeated reload");
  input.hand[0].buttons = input.hand[1].buttons = _vr_button_primary | _vr_button_secondary;
  input.hand[0].squeeze = input.hand[1].squeeze = 1.f;
  input.hand[0].trigger = .5f;
  input.hand[1].trigger = 1.f;
  input.hand[0].stick[0] = -1.f; input.hand[0].stick[1] = 1.f;
  CHECK(openxr_gamepad_read(&pad, FALSE), "XR pad not connected");
  CHECK(pad.bAnalogButtons[XINPUT_GAMEPAD_A] == 255 && pad.bAnalogButtons[XINPUT_GAMEPAD_B] == 0 &&
   pad.bAnalogButtons[XINPUT_GAMEPAD_X] == 255 && pad.bAnalogButtons[XINPUT_GAMEPAD_Y] == 255, "native face buttons not mapped");
  CHECK(pad.bAnalogButtons[XINPUT_GAMEPAD_WHITE] == 255 && pad.bAnalogButtons[XINPUT_GAMEPAD_BLACK] == 255, "native grip actions missing");
  CHECK(pad.bAnalogButtons[XINPUT_GAMEPAD_LEFT_TRIGGER] == 127 && pad.bAnalogButtons[XINPUT_GAMEPAD_RIGHT_TRIGGER] == 255,
   "native trigger actions missing");
  CHECK(pad.sThumbLX == -32767 && pad.sThumbLY == 32767, "native walking axes wrong");
  CHECK(pad_used_ms == 100, "XR actions did not update the native input hint");
 } else if(!strncmp(case_name,"resume-",7)) {
  char const *boundary=case_name+7;
  int hand=1;
  if(!strncmp(boundary,"left-",5)) { dominant="left";hand=0;boundary+=5; }
  talk="left_grip";
  openxr_gamepad_read(&pad,FALSE);
  input.hand[hand].trigger=1.f;input.hand[0].stick[1]=1.f;
  input.hand[0].squeeze=1.f;input.hand[1].buttons=_vr_button_primary;
  openxr_gamepad_read(&pad,FALSE);
  CHECK(pad.bAnalogButtons[XINPUT_GAMEPAD_RIGHT_TRIGGER]&&openxr_talk_held,"initial gameplay/PTT not active");
  if(!strcmp(boundary,"focus")) { input.focused=FALSE;openxr_gamepad_read(&pad,FALSE);input.focused=TRUE; }
  else if(!strcmp(boundary,"connection")) { connected=FALSE;openxr_gamepad_read(&pad,FALSE);connected=TRUE; }
  else if(!strcmp(boundary,"render")) { input.should_render=FALSE;openxr_gamepad_read(&pad,FALSE);input.should_render=TRUE; }
  else if(!strcmp(boundary,"menu")) {
   openxr_gamepad_read(&pad,TRUE);
   CHECK(pad.bAnalogButtons[XINPUT_GAMEPAD_A],"menu input was blocked");
  }
  else if(!strcmp(boundary,"reference")) input.reference_serial++;
  else return 2;
  for(binding=0;binding<3;binding++) {
   openxr_gamepad_read(&pad,FALSE);
   CHECK(!memcmp(&pad,&neutral,sizeof(pad))&&!openxr_talk_held,"held gameplay/PTT resumed after %s",boundary);
  }
  input.hand[0].buttons=input.hand[1].buttons=_vr_button_stick;
  openxr_gamepad_read(&pad,FALSE);
  CHECK(pad.wButtons==XINPUT_GAMEPAD_START&&!pad.bAnalogButtons[XINPUT_GAMEPAD_RIGHT_TRIGGER],"resume gate lost pause or fired");
  memset(input.hand,0,sizeof(input.hand));
  input.hand[0].grip.valid=input.hand[1].grip.valid=TRUE;
  input.hand[hand].trigger=nanf("");openxr_gamepad_read(&pad,FALSE);
  CHECK(openxr_layout_wait,"invalid sample rearmed gameplay");
  input.hand[hand].trigger=0.f;openxr_gamepad_read(&pad,FALSE);
  input.hand[hand].trigger=1.f;input.hand[0].squeeze=1.f;input.hand[0].stick[1]=1.f;
  openxr_gamepad_read(&pad,FALSE);
  CHECK(pad.bAnalogButtons[XINPUT_GAMEPAD_RIGHT_TRIGGER]==255&&openxr_talk_held&&
   (pad.sThumbLY||pad.sThumbRY),"released controls did not resume gameplay/PTT");
 } else CASE("focus") {
  input.hand[1].trigger = 1.f; input.hand[0].stick[1] = 1.f; input.hand[1].buttons = _vr_button_primary;
  input.focused = FALSE; openxr_talk_armed = openxr_talk_held = TRUE;
  CHECK(openxr_gamepad_read(&pad, FALSE) && !memcmp(&pad, &neutral, sizeof(pad)), "unfocused actions reached Halo");
  CHECK(!openxr_talk_held && !openxr_talk_armed, "focus loss retained microphone action");
  input.focused = TRUE; connected = FALSE;
  CHECK(!openxr_gamepad_read(&pad, FALSE) && !memcmp(&pad, &neutral, sizeof(pad)), "disconnected actions reached Halo");
 } else CASE("pause") {
  input.hand[0].buttons = input.hand[1].buttons = _vr_button_stick;
  input.hand[1].trigger = input.hand[0].squeeze = 1.f;
  openxr_gamepad_read(&pad, FALSE);
  neutral.wButtons = XINPUT_GAMEPAD_START;
  CHECK(!memcmp(&pad, &neutral, sizeof(pad)), "pause combination fired, threw or zoomed");
 } else CASE("ptt") {
  for (binding = 0; binding < 4; binding++) {
   reset(); talk = bindings[binding];
   talk_button(binding, TRUE); openxr_gamepad_read(&pad, FALSE);
   CHECK(!openxr_talk_held && !memcmp(&pad, &neutral, sizeof(pad)), "held binding was armed or used for gameplay");
   talk_button(binding, FALSE); openxr_gamepad_read(&pad, FALSE);
   talk_button(binding, TRUE); openxr_gamepad_read(&pad, FALSE);
   CHECK(openxr_talk_held && !memcmp(&pad, &neutral, sizeof(pad)), "PTT not isolated from grenade/zoom actions");
   input.hand[binding % 2].grip.valid = FALSE; openxr_gamepad_read(&pad, FALSE);
   CHECK(!openxr_talk_held && !memcmp(&pad, &neutral, sizeof(pad)), "tracking gap leaked assigned gameplay action");
   input.hand[binding % 2].grip.valid = TRUE; openxr_gamepad_read(&pad, FALSE);
   CHECK(!openxr_talk_held, "tracking recovery transmitted held microphone");
   talk_button(binding, FALSE); openxr_gamepad_read(&pad, FALSE);
   talk_button(binding, TRUE); openxr_gamepad_read(&pad, FALSE);
   CHECK(openxr_talk_held, "release did not rearm PTT");
   openxr_gamepad_read(&pad, TRUE); CHECK(!openxr_talk_held, "menu transmitted microphone");
   openxr_gamepad_read(&pad, FALSE); CHECK(!openxr_talk_held, "menu return transmitted held microphone");
  }
 } else CASE("reference") {
  talk = "left_grip";
  openxr_gamepad_read(&pad, FALSE); input.hand[0].squeeze = 1.f; openxr_gamepad_read(&pad, FALSE);
  CHECK(openxr_talk_held, "PTT did not start");
  input.reference_serial++; openxr_gamepad_read(&pad, FALSE);
  CHECK(!openxr_talk_held, "reference change retained PTT");
 } else CASE("privacy") {
  talk = "left_grip"; voice = "off";
  openxr_gamepad_read(&pad, FALSE); input.hand[0].squeeze = 1.f; openxr_gamepad_read(&pad, FALSE);
  CHECK(!openxr_talk_held && pad.bAnalogButtons[XINPUT_GAMEPAD_WHITE] == 255, "voice-off changed privacy or grip action");
  voice = "open_mic"; openxr_gamepad_read(&pad, FALSE);
  CHECK(!openxr_talk_held && pad.bAnalogButtons[XINPUT_GAMEPAD_WHITE] == 255, "open-mic mode reserved PTT binding");
 } else CASE("axes") {
  input.hand[0].stick[0] = nanf(""); input.hand[0].stick[1] = 2.f;
  input.hand[1].trigger = nanf("");
  openxr_gamepad_read(&pad, FALSE);
  CHECK(!pad.sThumbLX && pad.sThumbLY == 32767 && !pad.bAnalogButtons[XINPUT_GAMEPAD_RIGHT_TRIGGER], "axis conversion out of range");
 } else CASE("left-handed") {
  dominant="left";input.hand[0].trigger=1.f;input.hand[1].trigger=.25f;
  input.hand[0].squeeze=1.f;input.hand[1].buttons=_vr_button_primary;
  input.hand[0].buttons=_vr_button_stick;input.hand[1].stick[1]=1.f;
  openxr_gamepad_read(&pad,FALSE);
  CHECK(pad.bAnalogButtons[XINPUT_GAMEPAD_RIGHT_TRIGGER]==255&&pad.bAnalogButtons[XINPUT_GAMEPAD_LEFT_TRIGGER]==63,
   "left weapon/secondary triggers not assigned");
  CHECK(pad.bAnalogButtons[XINPUT_GAMEPAD_BLACK]==255&&!pad.bAnalogButtons[XINPUT_GAMEPAD_WHITE]&&
   pad.bAnalogButtons[XINPUT_GAMEPAD_A]==255,"grip role or physical face label changed");
  CHECK(pad.sThumbLY==32767&&(pad.wButtons&XINPUT_GAMEPAD_RIGHT_THUMB),"left-handed sticks/clicks not assigned");
 } else CASE("stick-choice") {
  dominant="left";swap_sticks="no";input.hand[0].stick[1]=1.f;input.hand[1].stick[0]=.5f;
  openxr_gamepad_read(&pad,FALSE);
  CHECK(pad.sThumbLY==32767&&pad.sThumbRX==16383&&vr_openxr_weapon_hand()==0,"independent stick choice ignored");
  openxr_gamepad_read(&pad,TRUE);
  CHECK(pad.sThumbLY==32767&&pad.sThumbRX==16383,"menu sticks were swapped");
  input.hand[0].trigger=input.hand[1].trigger=1.f;menu_pointer=1;
  openxr_gamepad_read(&pad,TRUE);
  CHECK(!pad.bAnalogButtons[XINPUT_GAMEPAD_LEFT_TRIGGER]&&pad.bAnalogButtons[XINPUT_GAMEPAD_RIGHT_TRIGGER]==255,"pointer trigger leaked");
  input.hand[0].aim.valid=FALSE;input.hand[1].aim.valid=TRUE;
  openxr_gamepad_read(&pad,TRUE);
  CHECK(vr_openxr_pointer_hand(&input)==1&&pad.bAnalogButtons[XINPUT_GAMEPAD_LEFT_TRIGGER]==255&&
   !pad.bAnalogButtons[XINPUT_GAMEPAD_RIGHT_TRIGGER],"fallback ray and trigger differ");
  input.hand[0].aim.valid=TRUE;
  CHECK(vr_openxr_pointer_hand(&input)==0,"tracked dominant ray lost priority");
  menu_pointer=0;openxr_gamepad_read(&pad,TRUE);
  CHECK(pad.bAnalogButtons[XINPUT_GAMEPAD_LEFT_TRIGGER]==255,"ordinary trigger suppressed");
  reset();dominant="left";swap_sticks="yes";aim_mode="gamepad";
  input.hand[0].trigger=1.f;input.hand[1].stick[0]=1.f;openxr_gamepad_read(&pad,FALSE);
  CHECK(vr_openxr_weapon_hand()==1&&vr_openxr_turn_hand()==1&&
   pad.bAnalogButtons[XINPUT_GAMEPAD_LEFT_TRIGGER]==255&&pad.sThumbRX==32767,"gamepad aim changed native halves");
 } else CASE("layout-change") {
  input.hand[0].trigger=1.f;openxr_gamepad_read(&pad,FALSE);
  dominant="left";openxr_gamepad_read(&pad,FALSE);
  CHECK(!memcmp(&pad,&neutral,sizeof(pad)),"held grenade became fire during rebinding");
  input.hand[0].buttons=input.hand[1].buttons=_vr_button_stick;openxr_gamepad_read(&pad,FALSE);
  CHECK(pad.wButtons==XINPUT_GAMEPAD_START&&!pad.bAnalogButtons[XINPUT_GAMEPAD_RIGHT_TRIGGER],"rebind wait blocked pause or fired");
  input.hand[0].buttons=input.hand[1].buttons=0;input.hand[0].trigger=0.f;
  input.hand[0].squeeze=nanf("");openxr_gamepad_read(&pad,FALSE);CHECK(openxr_layout_wait,"invalid sample armed a new layout");
  input.hand[0].squeeze=0.f;openxr_gamepad_read(&pad,FALSE);
  input.hand[0].trigger=1.f;openxr_gamepad_read(&pad,FALSE);
  CHECK(pad.bAnalogButtons[XINPUT_GAMEPAD_RIGHT_TRIGGER]==255&&!pad.bAnalogButtons[XINPUT_GAMEPAD_LEFT_TRIGGER],"neutral layout did not rearm left fire");
 } else CASE("physical-ptt") {
  dominant="left";talk="left_grip";openxr_gamepad_read(&pad,FALSE);
  input.hand[0].squeeze=input.hand[1].squeeze=1.f;openxr_gamepad_read(&pad,FALSE);
  CHECK(openxr_talk_held&&!pad.bAnalogButtons[XINPUT_GAMEPAD_BLACK]&&pad.bAnalogButtons[XINPUT_GAMEPAD_WHITE]==255,
   "physical left PTT moved hands or leaked its new weapon-grip action");
 } else CASE("left-pose") {
  real_euler_angles2d facing={0,0};real_vector2d throttle={0,0};
  struct render_camera base={{0,0,0},{1,0,0},{0,0,1}};
  dominant="left";stereo.active=stereo.origin_valid=TRUE;stereo.eye=0;stereo.reference_serial=1;
  stereo.yaw_cos=1.f;stereo.origin[1]=1.5f;
  input.hand[0].aim.valid=input.hand[1].aim.valid=TRUE;
  input.hand[0].aim.orientation[3]=1.f;input.hand[1].aim.orientation[1]=input.hand[1].aim.orientation[3]=.70710677f;
  input.hand[0].aim.position[0]=-.2f;input.hand[1].aim.position[0]=.2f;
  input.hand[0].aim.position[1]=input.hand[1].aim.position[1]=1.5f;
  CHECK(vr_render_player_aim(0,42,TRUE,0,0,&facing,&throttle)&&fabsf(facing.yaw)<.05f,"left native facing came from right controller");
  prepare_weapon_camera(&base,&input);
  CHECK(stereo.weapon_camera_valid&&stereo.weapon_mirrored&&stereo.weapon_camera.forward.i>.99f,"left native model camera used wrong controller");
  dominant="right";
  CHECK(vr_render_player_aim(0,42,TRUE,facing.yaw,0,&facing,&throttle)&&facing.yaw>.5f,"dominant-hand change lost native aim or body heading");
  prepare_weapon_camera(&base,&input);
  CHECK(stereo.weapon_camera_valid&&!stereo.weapon_mirrored&&stereo.weapon_camera.forward.j>.99f,"right native model camera did not resume");
 } else CASE("reflection") {
  real_matrix4x3 original={2,{{{1,0,0},{0,1,0},{0,0,1},{4,4,5}}}},nodes[2];
  stereo.active=stereo.weapon_camera_valid=stereo.weapon_mirrored=TRUE;stereo.eye=0;
  stereo.weapon_camera=(struct render_camera){{1,2,3},{1,0,0},{0,0,1}};
  nodes[0]=nodes[1]=original;vr_render_weapon_nodes(0,&nodes[0],1);
  stereo.eye=1;vr_render_weapon_nodes(0,&nodes[1],1);
  CHECK(!memcmp(&nodes[0],&nodes[1],sizeof(nodes[0]))&&nodes[0].position.x==4&&nodes[0].position.y==0&&
   nodes[0].position.z==5&&nodes[0].left.j==-1&&nodes[0].scale==2,"eye poses differ or reflection changed depth/scale");
  vr_render_weapon_draw_begin();
  CHECK(draw_cull_mode(D3DCULL_CW)==D3DCULL_CCW&&draw_cull_mode(D3DCULL_CCW)==D3DCULL_CW&&
   draw_cull_mode(D3DCULL_NONE)==D3DCULL_NONE,"mirrored winding or two-sided draw incorrect");
  draw_test_sidearm(original);
  CHECK(!sidearm_mirrored&&openxr_mirrored_draws,"sidearm inherited primary winding or leaked into hands");
  CHECK(!memcmp(&model_node_matrices[0],&original,sizeof(original))&&
   model_node_matrices[1].position.x==4.25f,"sidearm bind pose shifted the grip or lost child scale");
  vr_render_weapon_draw_end();CHECK(draw_cull_mode(D3DCULL_CW)==D3DCULL_CW,"winding leaked to world/HUD");
  stereo.eye=NONE;nodes[0]=original;vr_render_weapon_nodes(0,&nodes[0],1);vr_render_weapon_draw_begin();
  CHECK(!memcmp(&nodes[0],&original,sizeof(original))&&!openxr_mirrored_draws,"flat rendering changed");
 } else if (!strncmp(case_name,"wand-",5)) {
  char const *scenario = case_name + 5;
  struct vr_openxr_hand *hand = &input.hand[0];
  unsigned int button = 0, expected = 0;
  int armed = FALSE;

  hand->stick[0] = .8f;
  wand_pad_input(hand,FALSE,TRUE,&armed,&button);
  CHECK(armed && hand->stick[0]==0,"wand moved without contact");
  hand->stick[0] = .3f;
  hand->stick[1] = .8f;
  wand_pad_input(hand,TRUE,TRUE,&armed,&button);
  CHECK(hand->stick[0]==.3f && hand->stick[1]==.8f && !hand->buttons,
   "touch should steer without a face button");
  openxr_gamepad_read(&pad,FALSE);
  CHECK(pad.sThumbLX>0 && pad.sThumbLY>0,"touch missed the native movement axes");

  hand->buttons = _vr_button_stick | _vr_button_menu;
  if (!strcmp(scenario,"touch-move")) return 0;
  if (!strcmp(scenario,"top")) expected = _vr_button_primary;
  if (!strcmp(scenario,"bottom")) {
   hand->stick[1] = -.8f;
   expected = _vr_button_secondary;
  }
  if (!strcmp(scenario,"center")) {
   hand->stick[1] = 0.f;
   expected = _vr_button_stick;
  }
  if (!strcmp(scenario,"held")) armed = FALSE;
  if (!strcmp(scenario,"inactive")) {
   hand->buttons = 0;
   wand_pad_input(hand,FALSE,FALSE,&armed,&button);
   CHECK(!armed && !button,"an inactive pad action rearmed the click");
   hand->buttons = _vr_button_stick | _vr_button_menu;
  }
  if (!strcmp(scenario,"side")) hand->stick[0] = .95f;
  if (!strcmp(scenario,"invalid")) hand->stick[1] = NAN;
  wand_pad_input(hand,TRUE,TRUE,&armed,&button);
  CHECK(hand->buttons==(expected|_vr_button_menu) && !hand->stick[0] && !hand->stick[1],
   "wand click mapped to the wrong button, lost menu, or also moved");
  hand->buttons = _vr_button_stick;
  hand->stick[1] = -.9f;
  wand_pad_input(hand,TRUE,TRUE,&armed,&button);
  CHECK(hand->buttons==expected,"sliding while clicked emitted another button");
  hand->buttons = 0;
  wand_pad_input(hand,FALSE,TRUE,&armed,&button);
  CHECK(armed && !button && !hand->buttons,"pad release did not clear the action");
 } else if (!strncmp(case_name,"crouch-",7)) {
  unsigned long flags=0;
  const unsigned long crouch_flag=1ul<<_unit_control_crouch_modifier_bit;
  const char *test=case_name+7;
  crouch_enabled=TRUE;
  stereo.reference_serial=1;
  stereo.origin[1]=1.6f;
  CHECK(tracked_eye_lift(42)==0.f,"local reference has no floor");
  stereo.floor_space=TRUE;
  CHECK(fabsf(.62f+tracked_eye_lift(42)-1.6f/METRES_PER_WORLD_UNIT)<.0001f,"stage standing eye height");
  input.eye[0].valid=input.eye[1].valid=TRUE;
  standing_trim=.04f;
  input.eye[0].position[1]=input.eye[1].position[1]=1.6f;
  CHECK(fabsf(tracked_eye_lift(42)-.04f/METRES_PER_WORLD_UNIT)<.0001f,"standing trim ignored");
  input.floor_space=TRUE;
  for(int cm=-10;cm<=10;cm++){
   floor_trim=cm*.01f;
   float eye=tracked_eye_lift(42);
   CHECK(fabsf(eye*METRES_PER_WORLD_UNIT-standing_trim)<.0001f,"floor moved visor");
   CHECK(fabsf((.62f+eye+controller_floor_delta(42,&input,floor_trim))*METRES_PER_WORLD_UNIT-1.6f+floor_trim)<.0001f,"controller missed adjusted floor");
  }
  floor_trim=0;
  for(int cm=-20;cm<=60;cm+=5){
   standing_trim=cm*.01f;
   float eye=tracked_eye_lift(42);
   CHECK(fabsf(eye*METRES_PER_WORLD_UNIT-standing_trim)<.0001f,"head height adjustment ignored");
   CHECK(fabsf((.62f+eye+controller_floor_delta(42,&input,0.f))*METRES_PER_WORLD_UNIT-1.6f)<.0001f,"hand floor shifted");
   input.eye[0].position[1]=input.eye[1].position[1]=0;
   CHECK(fabsf((.62f+tracked_eye_lift(42))*METRES_PER_WORLD_UNIT-1.6f)<.0001f,"head floor shifted");
   input.eye[0].position[1]=input.eye[1].position[1]=1.6f;
  }
  height_mode="real_size";
  standing_trim=0;
  stereo.height_locked=TRUE;
  stereo.origin[1]=1.04f;
  input.eye[0].position[1]=input.eye[1].position[1]=1.04f;
  CHECK(fabsf(vr_render_avatar_scale(42)*.62f*METRES_PER_WORLD_UNIT-1.04f)<.0001f,"room scale lost shorter player");
  CHECK(fabsf((.62f+tracked_eye_lift(42))*METRES_PER_WORLD_UNIT-1.04f)<.0001f,"short player visor missed STAGE");
  input.eye[0].position[1]=input.eye[1].position[1]=.70f;
  standing_trim=.1f;
  CHECK(fabsf(vr_render_avatar_scale(42)*.62f*METRES_PER_WORLD_UNIT-1.04f)<.0001f,"crouch/trim changed stature");
  connection=_game_connection_network_client;
  CHECK(vr_render_avatar_scale(42)==1.f,"competitive player scaled");
  coop_active=1;
  CHECK(vr_render_avatar_scale(42)<.60f,"co-op player not scaled");
  coop_active=0;
  connection=_game_connection_local;
  height_mode="standing";
  stereo.height_locked=FALSE;
  stereo.origin[1]=input.eye[0].position[1]=input.eye[1].position[1]=1.6f;
  standing_trim=NAN;
  CHECK(fabsf(tracked_eye_lift(42))<.0001f,"invalid trim leaked into camera");
  standing_trim=0;
  CHECK(fabsf(tracked_eye_lift(42))<.0001f,"standing eyes must reach the native visor");
  input.floor_space=TRUE;
  CHECK(fabsf(.62f+tracked_eye_lift(42)-1.6f/METRES_PER_WORLD_UNIT+
              controller_floor_delta(42,&input,0.f))<.0001f,"controller did not touch STAGE floor");
  CHECK(controller_floor_delta(42,&input,1.f)==0.f,"near hand moved away from headset");
  standing_trim=.04f;
  input.eye[0].position[1]=input.eye[1].position[1]=0;
  CHECK(fabsf(.62f+tracked_eye_lift(42)-1.6f/METRES_PER_WORLD_UNIT)<.0001f,"trim moved tracked floor");
  standing_trim=0;
  input.eye[0].position[1]=input.eye[1].position[1]=1.6f;
  stereo.origin[1]=.85f;
  CHECK(fabsf(.62f+tracked_eye_lift(42)-.85f/METRES_PER_WORLD_UNIT)<.0001f,"recenter must not raise floor");
  CHECK(fabsf(.62f+tracked_eye_lift(42)+(0.f-.85f)/METRES_PER_WORLD_UNIT)<.0001f,"tracked floor at feet");
  height_mode="seated";
  CHECK(tracked_eye_lift(42)==0.f,"seated recenter");
  standing_trim=.30f;
  CHECK(fabsf(tracked_eye_lift(42)*METRES_PER_WORLD_UNIT-.30f)<.0001f,"seated height adjustment ignored");
  height_mode="standing";
  crouch_biped.object.parent_object_index=8;
  CHECK(tracked_eye_lift(42)==0.f,"seat height is native");
  standing_trim=0;
  crouch_biped.object.parent_object_index=NONE;
  stereo.origin[1]=1.6f;
  input.eye[0].valid=input.eye[1].valid=TRUE;
  input.eye[0].position[1]=input.eye[1].position[1]=1.6f;
  vr_render_player_crouch(0,42,TRUE,&flags);
  CHECK(flags==0,"standing armed the gesture without crouching");
  if(!strcmp(test,"nod")||!strcmp(test,"jump")){
   input.floor_space=TRUE;
   input.sample_time=1000000000;
   vr_render_player_crouch(0,42,TRUE,&flags);
   input.sample_time+=33333333;
   if(!strcmp(test,"nod")){
    crouch_drop=.15;
    for(int i=0;i<2;i++){
     input.eye[i].orientation[0]=-.70710678f;input.eye[i].orientation[3]=.70710678f;
     input.eye[i].position[1]=1.41f;
    }
    vr_render_player_crouch(0,42,TRUE,&flags);
    CHECK(!flags,"a nod triggered a crouch");
    input.eye[0].position[1]=input.eye[1].position[1]=1.2f;
    vr_render_player_crouch(0,42,TRUE,&flags);
    CHECK(flags==crouch_flag,"crouch while looking down ignored");
   }else{
    input.eye[0].position[1]=input.eye[1].position[1]=1.7f;
    vr_render_player_crouch(0,42,TRUE,&flags);
    CHECK(flags==FLAG(_unit_control_jump_bit),"no jump edge");
    flags=0;
    input.sample_time+=33333333;
    vr_render_player_crouch(0,42,TRUE,&flags);
    CHECK(!flags,"airborne jump repeated");
   }
   return 0;
  }
  input.eye[0].position[1]=input.eye[1].position[1]=1.43f;
  crouch_drop=NAN;vr_render_player_crouch(0,42,TRUE,&flags);
  CHECK(!flags,"invalid threshold did not retain default");
  crouch_drop=.15;vr_render_player_crouch(0,42,TRUE,&flags);
  CHECK(flags==crouch_flag,"15 cm crouch ignored");
  flags=0;input.eye[0].position[1]=input.eye[1].position[1]=1.47f;
  vr_render_player_crouch(0,42,TRUE,&flags);
  CHECK(flags==crouch_flag,"crouch released before hysteresis");
  flags=0;input.eye[0].position[1]=input.eye[1].position[1]=1.5f;
  vr_render_player_crouch(0,42,TRUE,&flags);
  CHECK(!flags,"crouch stayed held");
  crouch_drop=.35;
  input.eye[0].position[1]=input.eye[1].position[1]=1.2f;
  vr_render_player_crouch(0,42,TRUE,&flags);
  CHECK(flags==crouch_flag,"physical crouch should use the native flag");
  crouch_biped.biped.crouch=0.5f;
  CHECK(fabsf(physical_crouch_lift(42)-0.13f)<0.001f,"compensate for the native drop");
  CHECK(fabsf(.49f+tracked_eye_lift(42)-.4f/METRES_PER_WORLD_UNIT-.62f*.75f)<.0001f,
        "stage crouch lowered view twice");
  stereo.floor_space=FALSE;
  flags=0;
  if(!strcmp(test,"thresholds")) {
   input.eye[0].position[1]=input.eye[1].position[1]=1.28f;
   vr_render_player_crouch(0,42,TRUE,&flags);
   CHECK(flags==crouch_flag,"hysteresis should hold just above the activation line");
   flags=0;
   input.eye[0].position[1]=input.eye[1].position[1]=1.4f;
   vr_render_player_crouch(0,42,TRUE,&flags);
   CHECK(flags==0,"standing releases the native flag");
   CHECK(physical_crouch_lift(42)>0.f,"compensation continues during the standing animation");
   crouch_biped.biped.crouch=0.f;
   vr_render_player_crouch(0,42,TRUE,&flags);
   CHECK(physical_crouch_lift(42)==0.f,"standing ends compensation");
  } else if(!strcmp(test,"button")) {
   input.eye[0].position[1]=input.eye[1].position[1]=1.6f;
   flags=crouch_flag;
   vr_render_player_crouch(0,42,TRUE,&flags);
   CHECK(flags==crouch_flag && physical_crouch_lift(42)==0.f,"native button owns the camera drop");
  } else {
   if(!strcmp(test,"focus"))input.focused=FALSE;
   if(!strcmp(test,"reference"))input.reference_serial++;
   if(!strcmp(test,"seat"))crouch_biped.object.parent_object_index=88;
   if(!strcmp(test,"disabled"))crouch_enabled=FALSE;
   if(!strcmp(test,"invalid"))input.eye[0].position[1]=NAN;
   vr_render_player_crouch(0,42,TRUE,&flags);
   CHECK(flags==0 && physical_crouch_lift(42)==0.f,"transition clears gesture and camera offset");
   input.focused=TRUE;
   input.reference_serial=stereo.reference_serial;
   input.eye[0].position[1]=input.eye[1].position[1]=1.2f;
   crouch_biped.object.parent_object_index=NONE;
   crouch_enabled=TRUE;
   vr_render_player_crouch(0,42,TRUE,&flags);
   CHECK(flags==0,"still lowered after transition needs a new standing sample");
  }
 } else if (!strncmp(case_name,"holster-",8)) {
  char const *scenario = case_name + 8;
  BOOL authored = !strncmp(scenario,"authored-",9);
  BOOL small = !strcmp(scenario,"short-hip") || !strcmp(scenario,"authored-short");
  int hand = !small && strcmp(scenario,"left-hip") && strcmp(scenario,"toggle-hip") && strcmp(scenario,"authored-left-hip");
  BOOL draw = small || !strcmp(scenario,"shoulder") || !strcmp(scenario,"left-hip") ||
   (authored && strcmp(scenario,"authored-miss"));
  float *grip = input.hand[hand].grip.position;

  holsters_enabled = TRUE;
  dominant = hand ? "right" : "left";
  stereo.origin_valid = stereo.aim_synced = TRUE;
  stereo.aim_unit = 42;
  stereo.aim_hand = hand;
  stereo.yaw_cos = 1.f;
  stereo.reference_serial = input.reference_serial;
  unit.unit.current_weapon_index = 0;
  input.eye[0].valid = input.eye[1].valid = TRUE;
  input.hand[hand].aim.valid = TRUE;
  next_weapon = 1;
  stowed_weapon.object.parent_object_index = NONE;
  stowed_weapon.object.owner_player_index = 1;
  stowed_weapon.item.flags = FLAG(_item_attached_to_unit_bit);
  stowed_mount = hand ? _stowed_weapon_back : _stowed_weapon_hip;
  grip[0] = hand ? .14f : -.24f;
  grip[1] = hand ? -.08f : -.68f;
  grip[2] = hand ? .12f : -.02f;
  if(small){
   height_mode="real_size";coop_active=TRUE;connection=_game_connection_network_client;
   stereo.floor_space=input.floor_space=stereo.height_locked=TRUE;
   input.eye[0].position[1]=input.eye[1].position[1]=stereo.origin[1]=1.04f;
   float scale=1.04f/(.62f*METRES_PER_WORLD_UNIT);
   for(int i=0;i<3;i++)grip[i]*=scale;
   draw_radius[hand]=.10;
  }
  CHECK(vr_render_holster_slot(42,0)==NONE,"desktop holster");
  stereo.active=stereo.weapon_tracking_required=stereo.weapon_camera_valid=TRUE;
  for(stereo.eye=0;stereo.eye<2;stereo.eye++){
   real_point3d p={0};
   CHECK(vr_render_holster_slot(42,0)==1 && vr_render_holster_slot(43,0)==NONE,"wrong visible slot");
   if(hand){
    p.x=-.1f;p.y=.05f;p.z=.44f;
    CHECK(vr_render_holster_position(FALSE,FALSE,&p) && p.x==-.1f && p.y==.05f && p.z==.44f,"rifle left spine");
   }else{
    CHECK(vr_render_holster_position(!hand,FALSE,&p) && fabsf(p.y+grip[0]/3.048f)<.0001f &&
    fabsf(p.x+grip[2]/3.048f)<.0001f && fabsf(p.z-grip[1]/3.048f)<.0001f,"eye grip mismatch");
   }
   p.x=.45f;
   CHECK(vr_render_holster_position(!hand,TRUE,&p) && p.x==.45f,"authored holster moved");
   stereo.paired=TRUE;
   CHECK(vr_render_holster_slot(42,0)==NONE,"duplicate paired gun");
   stereo.paired=FALSE;
  }
  stereo.eye=NONE;stereo.active=FALSE;
  if (authored) {
   holster_marker_name = hand ? "weapon_back" : "weapon_hip";
   holster_marker_count = !strcmp(scenario,"authored-duplicate") ? 2 : 1;
   holster_marker_position = (real_point3d){.30f/3.048f,.50f/3.048f,-.40f/3.048f};
   if (!strcmp(scenario,"authored-invalid")) holster_marker_position.x = NAN;
   if (!strcmp(scenario,"authored-back") || !strcmp(scenario,"authored-shift") || !strcmp(scenario,"authored-left-hip") ||
       !strcmp(scenario,"authored-moved")) {
    stereo.body_yaw = _pi/2.f;
    stereo.origin[0] = 1.f;
    stereo.origin[1] = .9f;
    stereo.origin[2] = -1.f;
    grip[0] = 1.3f;
    grip[1] = .5f;
    grip[2] = -1.5f;
   }
   if (!strcmp(scenario,"authored-moved")) holster_marker_position.z += .2f;
  }
  if(small){
   if(authored){
    unit.object.position.z=-.62f;
    holster_marker_position=(real_point3d){.02f/3.048f,.24f/3.048f,-.68f/3.048f};
   }
   grip[1]+=1.04f;
  }
  if (!strcmp(scenario,"outside") || !strcmp(scenario,"button")) grip[2] = -.5f;
  if (!strncmp(scenario,"toggle-",7)) {
   grab_enabled=toggle=draw=TRUE;
   input.hand[hand].squeeze=0;
   vr_render_equipment(0,42,TRUE,FALSE);
   input.hand[hand].squeeze=1;
   vr_render_equipment(0,42,TRUE,FALSE);
   CHECK(stereo.grip_held,"initial grip did not draw");
   input.hand[hand].squeeze=0;
   vr_render_equipment(0,42,TRUE,FALSE);
   CHECK(!vr_render_player_holster(0,42,TRUE,0),"release drew weapon");
   now+=33;
   input.hand[hand].squeeze=.72f;
   vr_render_equipment(0,42,TRUE,FALSE);
   CHECK(!stereo.grip_held && !vr_render_player_holster(0,42,TRUE,0),"stow failed");
   now+=33;
   input.hand[hand].squeeze=1;
   vr_render_equipment(0,42,TRUE,FALSE);
   CHECK(!vr_render_player_holster(0,42,TRUE,0),"same squeeze also drew spare weapon");
   now+=33;
   input.hand[hand].squeeze=0;
   vr_render_equipment(0,42,TRUE,FALSE);
  }
  if (!strcmp(scenario,"range-off")) draw_radius[hand]=-1;
  if (!strcmp(scenario,"other-range-off")) {draw_radius[1-hand]=-1;draw=TRUE;}
  if (!strcmp(scenario,"range-long")) {grip[1]+=.26f;draw_radius[hand]=.30;draw=TRUE;}
  if (!strcmp(scenario,"raise")) {grip[1]+=.26f;draw_up=16;draw=TRUE;}
  if (!strcmp(scenario,"authored-shift")) {grip[0]+=.26f;draw_out=16;}
  if (!strcmp(scenario,"held")) input.hand[hand].squeeze = 1.f;
  CHECK(!vr_render_player_holster(0,42,TRUE,0),"draw without a fresh squeeze");
  now += 33;
  input.hand[hand].squeeze = 1.f;
  if (toggle && grab_enabled) {
   vr_render_equipment(0,42,TRUE,FALSE);
   CHECK(stereo.grip_held,"fresh grip after stow failed");
  }
  if (!strcmp(scenario,"swing")) grip[0] += .09f;
  if (!strcmp(scenario,"authored-moved")) holster_marker_position.z -= .2f;
  if (!strcmp(scenario,"focus")) input.focused = FALSE;
  if (!strcmp(scenario,"reference")) input.reference_serial = ++stereo.reference_serial;
  if (!strcmp(scenario,"ptt")) talk = "right_grip";
  if (!strcmp(scenario,"brace")) stereo.support_held = TRUE;
  if (!strcmp(scenario,"light-grip")) input.hand[hand].squeeze=.72f;
  if (!strcmp(scenario,"handle")) stereo.rack_wait=TRUE;
  if (!strcmp(scenario,"seat")) unit.object.parent_object_index = 17;
  if (!strcmp(scenario,"ownership")) stowed_weapon.object.owner_player_index = 2;
  if (!strcmp(scenario,"no-slot")) next_weapon = 0;
  if (!strcmp(scenario,"disabled")) holsters_enabled = FALSE;
  stereo.grab_armed = TRUE;
  stereo.grab_object = 77;
  CHECK(vr_render_player_holster(0,42,TRUE,0)==draw,"holster draw admission mismatch");
  CHECK(haptic_calls==draw,"holster cue without a draw");
  if (draw) CHECK(!stereo.grab_armed && stereo.grab_object==NONE,"draw also requested world pickup");
  now += 33;
  CHECK(!vr_render_player_holster(0,42,TRUE,0),"held squeeze repeated a draw");
  if (!strcmp(scenario,"button")) {
   reset();
   holsters_enabled = TRUE;
   openxr_gamepad_read(&pad,FALSE);
   input.hand[1].squeeze = 1.f;
   input.hand[0].buttons = _vr_button_secondary;
   openxr_gamepad_read(&pad,FALSE);
   CHECK(pad.bAnalogButtons[XINPUT_GAMEPAD_Y] && !pad.bAnalogButtons[XINPUT_GAMEPAD_BLACK],
    "holstering consumed the native switch or leaked the reserved grip");
  }
 } else CASE("snap-hand") {
  dominant="left";input.hand[1].stick[0]=.9f;
  CHECK(controller_turn_delta(&input,0)==0,"move stick caused snap turning");
  input.hand[0].stick[0]=.9f;
  CHECK(fabsf(controller_turn_delta(&input,0)+_pi/6.f)<.0001f,"left turn stick did not snap");
  CHECK(controller_turn_delta(&input,0)==0,"held stick repeated snap");
  swap_sticks="no";CHECK(controller_turn_delta(&input,0)==0,"physical turn-stick change reused armed latch");
  input.hand[1].stick[0]=0;controller_turn_delta(&input,0);input.hand[1].stick[0]=-.9f;
  CHECK(fabsf(controller_turn_delta(&input,0)-_pi/6.f)<.0001f,"explicit right turn stick did not rearm");
 } else return 2;
 return 0;
}
