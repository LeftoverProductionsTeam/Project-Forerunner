/* Production diagnostic code over a bounded world: no simulated network pass. */
#include "harness.h"
#include <stdarg.h>
#include <math.h>
#define MAXIMUM_NETWORK_ACTORS 4
#define TICKS_PER_SECOND 30
#define _game_connection_local 0
#define _game_connection_network_server 1
#define _game_connection_network_client 2
#define _object_mask_unit 1
#define _object_mask_biped 1
#define _object_dead_bit 0
#define _object_on_ground_bit 1
#define _object_at_rest_bit 2
#define _unit_control_jump_bit 0
#define _vehicle_type_human_plane 1
#define _destination_halt 0
#define vehicle_datum unit_datum
#define MAX(a,b) ((a)>(b)?(a):(b))
#define MIN(a,b) ((a)<(b)?(a):(b))
#define PIN(a,b,c) ((a)<(b)?(b):((a)>(c)?(c):(a)))
#define csmemcpy memcpy
struct unit_datum
{
	long definition_index;
	struct {real_point3d position;real body_vitality,shield_vitality;unsigned long damage_flags,flags;long parent_object_index;real_vector3d forward,translational_velocity;short owner_team_index,type;} object;
	struct {long player_index,actor_index,driver_object_index,swarm_next_unit_index;short parent_seat_index,current_weapon_index;long weapon_object_indices[4];
		unsigned long flags,control_flags;real_vector3d throttle;real seat_power[2];} unit;
	struct {real speed,slide,turn;} vehicle;
};
struct obey_individual_simple_control {long last_route_tick;byte current_command_index,loop_counter,metadata_flags;short pause_timer;};
struct obey_individual_complex_control {
 long destination_surface_index;
 boolean destination_valid,destination_keep_moving,destination_facing,destination_radius_valid,destination_ce_ground;
 real destination_radius;
 real_point3d destination_point,destination_facing_point;
};
struct obey_state_data {
 short command_list_index;
 boolean finished;
 struct {byte current_command_index;} simple_control;
 struct obey_individual_complex_control complex_control;
};
struct tag_block {int count;void *data;};
struct ai_command_definition {short atom_type,atom_modifier,point1_index,point2_index;real parameter1;};
struct ai_command_point_definition {real_point3d position;long surface_index;};
struct ai_command_list_definition {struct tag_block commands,points;short runtime_structure_bsp_reference_index;};
struct scenario {struct tag_block ai_command_lists;};
static struct ai_command_definition pilot_order;
static struct ai_command_list_definition pilot_list={{1,&pilot_order}};
static struct scenario pilot_scenario={{1,&pilot_list}};
static struct scenario *global_scenario_get(void) {return &pilot_scenario;}
#define VALID_INDEX(index,count) ((unsigned)(index)<(unsigned)(count))
#define TAG_BLOCK_GET_ELEMENT(block,index,type) ((type *)(block)->data + (index))
static int actor_data=1;
static struct actor_datum {
 struct {long unit_index,swarm_cache_index,swarm_unit_index,encounter_index;short active,dormant,squad_index,team_index;boolean frozen,swarm,timeslice;} meta;
 struct {short action,default_state; boolean flying;
  struct {struct obey_state_data obey;} action_data;
 } state;
 struct {boolean moving,movement_thwarted,movement_complete;real_point3d moving_towards_point;
  struct {boolean at_destination,refreshed_this_tick;real destination_distance;struct {boolean valid;short step_index,step_count;} path;
   struct actor_destination {short destination_type;boolean keep_moving;} destination_orders;
  } path;} control;
 struct {struct {struct actor_destination destination;} move;} orders;
 struct {short vehicle_driver_type;long vehicle_index,pathfinding_surface_index;real_vector3d facing_vector;
  struct {real_point3d body_position,head_position;real_vector3d body_facing,velocity;} position;} input;
 struct {real_vector3d throttle,facing_vector;} output;
 struct {short current_position_index;} firing_positions;
} native_actor;
static struct actor_datum *actor_try_and_get(long index) { return index==0x56780000 ? &native_actor : NULL; }
static struct unit_datum world[8];
static long world_ids[8];
static struct {long unit_index;} host_actors[MAXIMUM_NETWORK_ACTORS],client_actors[MAXIMUM_NETWORK_ACTORS];
static short host_actor_count,client_actor_count,logged_actor_count;
static boolean host_checkpoint_pending;
static long logged_actor_units[MAXIMUM_NETWORK_ACTORS];
static struct {real actors_interval;long actors_logged_time;} network_test;
static int connection=1,cinematic,bsp=2;
static long now=30;
static char output[8192];
static size_t used;
static int summaries;
/* The existing shared diagnostic also observes terminals/player actions.
   This actor-only world has none; keep those iteration boundaries explicit. */
#define _object_mask_control 2
struct object_iterator {long index, next;};
struct data_iterator {long datum_index;};
struct player_datum {short local_player_index,action_result;long action_object_index;};
struct object_datum {struct {short name_index;real_point3d bounding_sphere_center;real bounding_sphere_radius;} object;};
static int player_data;
static long local_world_unit=NONE;
static void object_iterator_new(struct object_iterator *i,int mask,int flags)
{
	(void)flags;
	i->index=NONE;
	i->next=mask==_object_mask_biped ? local_world_unit : NONE;
}
static int object_iterator_next(struct object_iterator *i)
{
	if (i->next==NONE)
		return FALSE;
	i->index=i->next;
	i->next=NONE;
	return TRUE;
}
static struct object_datum *object_get(long index) {(void)index;CHECK(FALSE,"no terminals in actor world");return NULL;}
static int device_can_change_position(long index) {(void)index;return FALSE;}
static void data_iterator_new(struct data_iterator *i,int data) {(void)i;(void)data;}
static void *data_iterator_next(struct data_iterator *i) {(void)i;return NULL;}
static int game_connection(void){return connection;}
static long game_time_get(void){return now;}
static int cinematic_in_progress(void){return cinematic;}
static short global_structure_bsp_index_get(void){return (short)bsp;}
static void *object_try_and_get_and_verify_type(long id,int mask)
{
	int i;(void)mask;
	for(i=0;i<8;i++)if(world_ids[i]==id&&id!=NONE)return &world[i];
	return NULL;
}
static struct unit_datum *unit_get(long id)
{
	struct unit_datum *u=object_try_and_get_and_verify_type(id,1);
	CHECK(u!=NULL,"stale or reused network handle read");return u;
}
static void platform_log(const char *format,...)
{
	va_list args;int written;
	if(strstr(format,"network test: actors "))summaries++;
	va_start(args,format);written=vsnprintf(output+used,sizeof(output)-used,format,args);va_end(args);
	CHECK(written>0&&(size_t)written+used+2<sizeof(output),"diagnostic output overflow");
	used+=(size_t)written;output[used++]='\n';output[used]=0;
}
/* Native transport sampling over the same bounded actor/world adapters. */
struct vehicle_definition {real ai_steering_max_throttle,ai_avoidance_distance,ai_pathfinding_radius;unsigned long flags;short vehicle_type;real ai_destination_radius;};
static struct vehicle_definition plane_tag={.65f,4.f,1.8f,0,_vehicle_type_human_plane,1.8f};
static boolean human_plane=TRUE;
static boolean grounded_field_transfer;
static boolean extraction_transport_idle_at_pad(long id) {(void)id;return grounded_field_transfer;}
static struct actor_datum *actor_get(long index) { struct actor_datum *a=actor_try_and_get(index);CHECK(a,"unknown actor");return a; }
static struct unit_datum *vehicle_get(long id) {return unit_get(id);}
static struct unit_datum *unit_try_and_get(long id) {return object_try_and_get_and_verify_type(id,_object_mask_unit);}
static boolean vehicle_is_landed(long id) {return TEST_FLAG(vehicle_get(id)->object.flags,_object_on_ground_bit);}
static boolean vehicle_is_human_plane(long id) {(void)id;return human_plane;}
static int flight_halts, patrol_requests;
static boolean reject_first_route;
static boolean patrol;
static struct {boolean print_command_lists;} ai_debug;
#define SET_FLAG(value,bit,on) ((value)=(on)?((value)|FLAG(bit)):((value)&~FLAG(bit)))
#define magnitude_squared3d(v) dot_product3d(v,v)
static void actor_move_keep_moving_past_destination(long index) {actor_get(index)->control.path.destination_orders.keep_moving=TRUE;}
static boolean actor_move_to_point(long index,real_point3d const *point,long surface,long ignored)
{
	struct actor_datum const *actor=actor_get(index);
	if (patrol) {
		CHECK(surface==++patrol_requests && ignored==NONE,"unexpected patrol request");
		native_actor.control.path.path.valid=patrol_requests==1 && !reject_first_route;
		native_actor.control.path.at_destination=!native_actor.control.path.path.valid;
		return native_actor.control.path.path.valid;
	}
	CHECK(point==&actor->input.position.body_position && surface==actor->input.pathfinding_surface_index &&
		ignored==NONE,"flight halt changed its target");
	flight_halts++;
	return TRUE;
}
static boolean actor_path_refresh(long index,boolean force,void *path)
{
	CHECK(actor_get(index)->control.path.destination_orders.destination_type==_destination_halt && force && !path,
		"grounded halt must refresh the native stop");
	return TRUE;
}
static struct vehicle_definition *vehicle_specific_definition_get(long index) {(void)index;return &plane_tag;}
static void object_get_origin(long id,real_point3d *p) {*p=unit_get(id)->object.position;}
static void object_get_orientation(long id,real_vector3d *f,real_vector3d *u) {(void)u;*f=unit_get(id)->object.forward;}
static void object_get_velocities(long id,real_vector3d *v,real_vector3d *a) {(void)a;*v=unit_get(id)->object.translational_velocity;}
static real distance_squared3d(real_point3d const *a,real_point3d const *b)
{
	real x=a->x-b->x,y=a->y-b->y,z=a->z-b->z;
	return x*x+y*y+z*z;
}
static void vector_from_points3d(real_point3d const *a,real_point3d const *b,real_vector3d *vector)
{
	*vector=(real_vector3d){b->x-a->x,b->y-a->y,b->z-a->z};
}
static real dot_product3d(real_vector3d const *a, real_vector3d const *b)
{
	return a->i*b->i + a->j*b->j + a->k*b->k;
}

static real normalize3d(real_vector3d *vector)
{
	real length = sqrtf(vector->i * vector->i + vector->j * vector->j + vector->k * vector->k);
	if (length > 0.f)
	{
		vector->i /= length;
		vector->j /= length;
		vector->k /= length;
	}
	return length;
}
struct swarm_datum {short unit_count;long unit_indices[2];};
static struct swarm_datum team_swarm;
static struct swarm_datum *swarm_get(long index) {CHECK(index==0,"unexpected swarm");return &team_swarm;}
static long reconciled_unit=NONE;
static void network_player_reconcile_coop_team(long unit_index) {reconciled_unit=unit_index;}
#define REMOTE_BLEND_DISTANCE 1.0f
#define DISTRIBUTED_VELOCITY_SCALE 1024.0f
struct distributed_vector { short i, j, k; };
static void network_test_log_device_offers(long now, long player_index, struct player_datum const *player) {}
#define MAXIMUM_TRACKED_OBJECTS 8
static long objects_client_has[8];
static struct {long object_index,tick;} client_body_motion[8];
#define HALO_CUSTOM_EDITION 1
#define _collision_test_front_facing_surfaces_bit 1
#define _collision_test_ignore_breakable_surfaces_bit 2
struct collision_bsp {int id;};
struct collision_bsp_test_vector_result {long surface_index;};
struct structure_bsp {struct tag_block collision_bsp,pathfinding_surfaces;};
static byte surfaces[]={0,0x40,0xc0};
static struct collision_bsp floor_bsp={1};
static struct structure_bsp room={{1,&floor_bsp},{3,surfaces}};
static long floor_hit=1;
static boolean ce_cache=TRUE;
boolean cache_file_tags_are_ce(void){return ce_cache;}
static short actor_get_navigation_bsp(struct actor_datum const *actor){(void)actor;return 2;}
static struct structure_bsp const *scenario_structure_bsp_try_and_get(short bsp){return bsp==2?&room:NULL;}
static boolean collision_bsp_test_vector(long flags,struct collision_bsp *bsp,int root,void *ignore,
 real_point3d const *origin,real_vector3d const *vector,real limit,struct collision_bsp_test_vector_result *hit){
 CHECK(flags==(FLAG(_collision_test_front_facing_surfaces_bit)|FLAG(_collision_test_ignore_breakable_surfaces_bit)) && bsp==&floor_bsp && !root && !ignore && limit==1,"wrong patrol BSP query");
 CHECK(origin->x==64 && origin->y==-125 && origin->z>.87f && origin->z+vector->k<.87f,"probe missed point");
 hit->surface_index=floor_hit;
 return floor_hit!=NONE;
}
#include "under_test.inc"
static long add(int slot)
{
	long id=0x12340000L+slot;
	world_ids[slot]=id;world[slot].definition_index=0x43210000L+slot;
	world[slot].object.position=(real_point3d){1.25f+slot,2.5f,3.75f};
	world[slot].object.body_vitality=.625f;world[slot].object.shield_vitality=.25f;
	world[slot].object.parent_object_index=NONE;world[slot].unit.parent_seat_index=NONE;
	world[slot].unit.player_index=world[slot].unit.actor_index=NONE;return id;
}
static void clear_output(void){used=0;output[0]=0;summaries=0;}
static void expect(const char *text){CHECK(strstr(output,text)!=NULL,"missing '%s' in %s",text,output);}
int main(int argc,char **argv)
{
	const char *case_name;int i;
	CHECK(argc==2,"case required");case_name=argv[1];
	for(i=0;i<8;i++)world_ids[i]=NONE;
	CASE("motion-period")
	{
		struct distributed_vector velocity = {0, 0, -256};
		client_body_motion[1].object_index=objects_client_has[1]=0x10001;
		client_body_motion[1].tick=now;
		CHECK(network_objects_body_motion_applied(0x10001),"already integrated");
		CHECK(!network_objects_body_motion_applied(0x20001),"slot reused");
		objects_client_has[1]=NONE;
		CHECK(!network_objects_body_motion_applied(0x10001),"retired body");
		objects_client_has[1]=0x10001;now++;
		CHECK(!network_objects_body_motion_applied(0x10001),"missing next snapshot must resume motion");
		/* Restored forest e36300f0, host tick 495 received at local 494. */
		objects_client_has[1]=add(1);
		world[1].object.type=1;world[1].object.damage_flags=1;now=494;
		trace_body_tick(world_ids[1],495,1,-157.3420f,-1.4453f);
		CHECK(world[1].object.position.y==-157.3420f,"blast body advanced to tick 496");
		/* Forest e36000ed. Model a batch received two ticks ahead. */
		now=973;
		trace_body_tick(world_ids[1],975,1,-129.791321f,-1.59f);
		CHECK(world[1].object.position.y==-129.791321f,"batch integrated twice");
		now++;
		CHECK(!network_objects_body_motion_applied(world_ids[1]),"future stamp froze missing update");
		trace_body_tick(world_ids[1],973,1,-129.791321f,-1.59f);
		CHECK(world[1].object.position.y < -131.f,"late snapshot froze motion");
		now=495;trace_body_tick(world_ids[1],495,1,-157.3420f,-1.4453f);
		CHECK(world[1].object.position.y < -158.78f,"current sample froze the next tick");
		/* Living forest e3750102 at ~0.636 units per tick. */
		world[1].object.damage_flags=0;
		now=449;
		trace_body_tick(world_ids[1],450,0,-66.636528f,.636f);
		CHECK(world[1].object.position.y==-66.636528f,"living actor advanced twice");
		now++;
		CHECK(!network_objects_body_motion_applied(world_ids[1]),"missing living update froze motion");
		trace_body_tick(world_ids[1],450,0,-66.636528f,.636f);
		CHECK(world[1].object.position.y > -66.1f,"current living update froze motion");
		trace_body_tick(world_ids[1],451,0,-66.636528f,.1f);
		CHECK(world[1].object.position.y > -66.6f,"ordinary movement frozen");
		world[1].object.damage_flags=1;now=495;
		world[1].unit.player_index=0;trace_body_tick(world_ids[1],496,1,-157.3420f,-1.4453f);
		CHECK(world[1].object.position.y < -158.78f,"player motion suppressed");
		CHECK(actor_motion_period(4, &velocity) == 4, "at threshold");
		velocity.k--;
		CHECK(actor_motion_period(4, &velocity) == 1, "fall");
		CHECK(actor_motion_period(3, &velocity) == 3, "slower relative motion");
		velocity.i = 300;
		CHECK(actor_motion_period(3, &velocity) == 1, "combined motion");
		velocity.i = velocity.j = velocity.k = -32768;
		CHECK(actor_motion_period(4, &velocity) == 1, "packed overflow");
		CHECK(actor_motion_period(1, &velocity) == 1, "near changed");
	}
	else CASE("plane-waypoint-turn")
	{
		CHECK(actor_move_plane_approach_scale(0.9f, -0.2f, TRUE) == 0.15f,
			"continuing waypoint kept cruise thrust while turning back");
		CHECK(actor_move_plane_approach_scale(0.9f, 0.5f, TRUE) == 0.25f,
			"turn thrust did not follow heading");
		CHECK(actor_move_plane_approach_scale(0.2f, 1.f, TRUE) == 0.5f,
			"aligned climb lost the cruise floor");
		CHECK(actor_move_plane_approach_scale(0.1f, 1.f, FALSE) == 0.15f &&
			actor_move_plane_approach_scale(2.f, 1.f, TRUE) == 1.f,
			"landing or full cruise changed");
	}
	else CASE("plane-parked-look")
	{
		real_vector3d facing = {-.947f, -.306f, -.102f};
		native_actor.state.action = _actor_action_alert;
		native_actor.input.vehicle_index = add(1);
		native_actor.input.vehicle_driver_type = _actor_vehicle_driver_directional_flying;
		native_actor.input.position.body_facing = (real_vector3d){.971f, -.19f, .143f};
		CHECK(!actor_move_plane_parked_facing(&native_actor, &facing) && facing.i < 0.f,
			"airborne pilot lost native steering");
		world[1].object.flags = FLAG(_object_on_ground_bit);
		CHECK(actor_move_plane_parked_facing(&native_actor, &facing) && facing.i > .98f && facing.k == 0.f,
			"look override steered the grounded hull");
		facing.i = -.947f;
		native_actor.control.path.path.valid = TRUE;
		CHECK(!actor_move_plane_parked_facing(&native_actor, &facing) && facing.i < 0.f,
			"active native route lost its heading");
		native_actor.control.path.path.valid = FALSE;
		native_actor.state.action = _actor_action_obey;
		CHECK(!actor_move_plane_parked_facing(&native_actor, &facing) && facing.i < 0.f,
			"authored stop lost its facing order");
		native_actor.state.action = _actor_action_alert;
		human_plane = FALSE;
		CHECK(!actor_move_plane_parked_facing(&native_actor, &facing) && facing.i < 0.f,
			"ordinary vehicle lost native steering");
	}
	else CASE("scripted-actor-team")
	{
		long driver=add(0),passenger=add(1);
		native_actor.meta.unit_index=driver;
		native_actor.meta.team_index=world[0].object.owner_team_index=3;
		world[1].object.owner_team_index=1;
		actor_set_team(0x56780000, world[1].object.owner_team_index);
		CHECK(native_actor.meta.team_index==world[1].object.owner_team_index &&
			world[0].object.owner_team_index==native_actor.meta.team_index && reconciled_unit==driver,
			"scripted crew metadata disagrees with the boarding team");
		native_actor.meta.swarm=TRUE;
		native_actor.meta.swarm_cache_index=0;
		team_swarm.unit_count=2;
		team_swarm.unit_indices[0]=driver;
		team_swarm.unit_indices[1]=passenger;
		actor_set_team(0x56780000,2);
		CHECK(native_actor.meta.team_index==2 && world[0].object.owner_team_index==2 &&
			world[1].object.owner_team_index==2,"scripted swarm changed unit teams without changing its AI team");
	}
	else CASE("plane-parked-rest")
	{
		long ship_index = add(1), pilot_index = add(2);
		struct unit_datum *ship = vehicle_get(ship_index), *pilot = unit_get(pilot_index);
		ship->object.flags = FLAG(_object_at_rest_bit) | FLAG(_object_on_ground_bit);
		ship->unit.driver_object_index = pilot_index;
		ship->unit.seat_power[0] = 1.f;
		ship->vehicle.turn = .012f;
		plane_tag.flags = FLAG(1) | FLAG(2);
		pilot->object.parent_object_index = ship_index;
		pilot->unit.actor_index = 0x56780000;
		native_actor.input.vehicle_index = ship_index;
		native_actor.input.vehicle_driver_type = _actor_vehicle_driver_directional_flying;
		native_actor.state.action = _actor_action_alert;
		CHECK(!vehicle_controls_wake_physics(ship_index, ship, &plane_tag),
			"a powered idle pilot woke an already settled plane");
		native_actor.meta.frozen = TRUE;
		native_actor.state.action = _actor_action_none;
		CHECK(!vehicle_controls_wake_physics(ship_index, ship, &plane_tag),
			"suspending a seated pilot woke an already settled plane");
		native_actor.input.vehicle_index = NONE;
		native_actor.input.vehicle_driver_type = _actor_vehicle_driver_none;
		ship->object.flags = 0;
		CHECK(vehicle_plane_pilot_power(ship_index, ship) == 0.f, "initially suspended pilot applied lift or steering");
		ship->object.flags = FLAG(_object_at_rest_bit) | FLAG(_object_on_ground_bit);
		CHECK(!vehicle_controls_wake_physics(ship_index, ship, &plane_tag),
			"seating an already suspended pilot woke an already settled plane");
		ship->unit.flags |= FLAG(_unit_possessed_by_recording_bit);
		ship->unit.seat_power[0] = .5f;
		CHECK(vehicle_plane_pilot_power(ship_index, ship) == .5f,
			"a suspended pilot cut native seat power during recorded playback");
		CHECK(vehicle_controls_wake_physics(ship_index, ship, &plane_tag),
			"a suspended pilot kept the recorded plane asleep");
		ship->unit.flags &= ~FLAG(_unit_possessed_by_recording_bit);
		CHECK(vehicle_plane_pilot_power(ship_index, ship) == 0.f &&
			!vehicle_controls_wake_physics(ship_index, ship, &plane_tag),
			"recorded playback did not return parked authority to the suspended pilot");
		ship->unit.seat_power[0] = 1.f;
		native_actor.input.vehicle_index = ship_index;
		native_actor.input.vehicle_driver_type = _actor_vehicle_driver_directional_flying;
		native_actor.meta.frozen = FALSE;
		native_actor.state.action = _actor_action_alert;
		CHECK(vehicle_plane_pilot_power(ship_index, ship) == 1.f, "resumed pilot lost native power");
		grounded_field_transfer = TRUE;
		ship->object.flags &= ~FLAG(_object_at_rest_bit);
		CHECK(vehicle_plane_pilot_power(ship_index, ship) == 0.f &&
			!TEST_FLAG(ship->object.flags, _object_at_rest_bit), "an idle field pilot applied lift or invented rest");
		ship->object.flags |= FLAG(_object_at_rest_bit);
		native_actor.control.path.path.valid = TRUE;
		CHECK(vehicle_plane_pilot_power(ship_index, ship) == 1.f &&
			vehicle_controls_wake_physics(ship_index, ship, &plane_tag), "new route failed to power and wake the plane");
		native_actor.control.path.path.valid = FALSE;
		native_actor.state.action = _actor_action_obey;
		pilot_order.atom_type = _ai_atom_pause;
		CHECK(vehicle_plane_pilot_power(ship_index, ship) == 0.f &&
			!vehicle_controls_wake_physics(ship_index, ship, &plane_tag), "a native pad pause kept the pilot powered");
		pilot_order.atom_type = _ai_atom_wait;
		pilot_order.atom_modifier = _ai_atom_wait_modifier_told_to_advance;
		CHECK(vehicle_plane_pilot_power(ship_index, ship) == 0.f &&
			!vehicle_controls_wake_physics(ship_index, ship, &plane_tag), "a commanded native pad hold did not stay parked");
		pilot_order.atom_type = _ai_atom_go_to_and_face;
		CHECK(vehicle_plane_pilot_power(ship_index, ship) == 1.f &&
			vehicle_controls_wake_physics(ship_index, ship, &plane_tag), "a new scripted approach was held asleep");
		pilot_order.atom_type = _ai_atom_pause;
		grounded_field_transfer = FALSE;
		CHECK(vehicle_plane_pilot_power(ship_index, ship) == 1.f &&
			vehicle_controls_wake_physics(ship_index, ship, &plane_tag), "a pause outside the managed pad changed plane physics");
		native_actor.state.action = _actor_action_alert;
		ship->unit.throttle.i = .5f;
		CHECK(vehicle_controls_wake_physics(ship_index, ship, &plane_tag), "native throttle failed to wake the plane");
		ship->unit.throttle.i = 0.f;
		ship->object.flags &= ~FLAG(_object_at_rest_bit);
		CHECK(vehicle_controls_wake_physics(ship_index, ship, &plane_tag), "collision wake was suppressed");
		ship->object.flags |= FLAG(_object_at_rest_bit);
		ship->unit.control_flags = FLAG(_unit_control_jump_bit);
		CHECK(vehicle_controls_wake_physics(ship_index, ship, &plane_tag), "lift control failed to wake the plane");
		ship->unit.control_flags = 0;
		pilot->unit.player_index = 1;
		CHECK(vehicle_controls_wake_physics(ship_index, ship, &plane_tag), "player pilot acquired AI parking");
	}
	else if (!strcmp(case_name,"ground-command-default-radius") || !strcmp(case_name,"ground-command-authored-floor"))
	{
		struct ai_command_definition command={.atom_type=_ai_atom_go_to,.point1_index=0};
		long authored=!strcmp(case_name,"ground-command-authored-floor")?1:NONE;
		struct ai_command_point_definition point={{64,-125,.870f},authored};
		if(authored!=NONE)floor_hit=NONE;
		struct obey_individual_simple_control simple={.current_command_index=(byte)NONE};
		struct obey_individual_complex_control *order=&native_actor.state.action_data.obey.complex_control;
		pilot_list=(struct ai_command_list_definition){{1,&command},{1,&point}};
		pilot_list.runtime_structure_bsp_reference_index=2;
		native_actor.state.action=_actor_action_obey;
		native_actor.input.vehicle_index=NONE;
		native_actor.meta.unit_index=add(0);
		native_actor.input.position.body_position=(real_point3d){64,-129,.988f};
		patrol=reject_first_route=TRUE;
		for(int tick=0;tick<=2;tick++,now++){
			boolean finished=TRUE;
			if(tick==2)native_actor.input.position.body_position=point.position;
			action_obey_individual_update(0x56780000,native_actor.meta.unit_index,0,&simple,order,NULL);
			action_obey_individual_perform(0x56780000,native_actor.meta.unit_index,0,&simple,order,&finished);
			CHECK(finished==(tick==2),"wrong recovery at tick %d",tick);
			CHECK(!order->destination_radius_valid && point.surface_index==authored,"authored defaults changed");
			CHECK(order->destination_ce_ground==(tick<2),"recovery flag leaked or lost");
		}
	}
	else if (!strcmp(case_name,"ground-command-surface") || !strcmp(case_name,"ground-command-sequence") || !strcmp(case_name,"ground-command-passby"))
	{
		struct ai_command_definition commands[]={
			{.atom_type=_ai_atom_set_radius,.parameter1=.30f},
			{.atom_type=_ai_atom_go_to,.point1_index=0},
			{.atom_type=_ai_atom_pause,.parameter1=.25f},
			{.atom_type=_ai_atom_go_to,.point1_index=1}};
		struct ai_command_point_definition points[]={{{64,-125,.870f},1},{{64,-124,.870f},2}};
		pilot_list=(struct ai_command_list_definition){{4,commands},{2,points}};
		struct obey_individual_simple_control simple={.current_command_index=(byte)NONE};
		struct obey_individual_complex_control *order=&native_actor.state.action_data.obey.complex_control;
		native_actor.state.action=_actor_action_obey;
		native_actor.input.vehicle_index=NONE;
		native_actor.meta.unit_index=add(0);
		native_actor.input.position.body_position=(real_point3d){64,-126,.988f};
		int finish_tick=12;
		if (!strcmp(case_name,"ground-command-surface")) {
			points[0].surface_index=NONE;
			CHECK(action_obey_ce_ground_surface(&native_actor,&pilot_list,&points[0].position,NONE)==NONE,"wrong region");
			pilot_list.runtime_structure_bsp_reference_index=2;
			for(floor_hit=NONE;floor_hit<=3;floor_hit++){
				CHECK(action_obey_ce_ground_surface(&native_actor,&pilot_list,&points[0].position,floor_hit)==
				      (floor_hit==1?1:NONE),"bad authored floor acceptance");
				if(floor_hit!=1)CHECK(action_obey_ce_ground_surface(&native_actor,&pilot_list,&points[0].position,NONE)==NONE,"unsafe floor");
			}
			floor_hit=1;ce_cache=FALSE;
			CHECK(action_obey_ce_ground_surface(&native_actor,&pilot_list,&points[0].position,NONE)==NONE,"non CE");
			ce_cache=TRUE;
		}
		if (!strcmp(case_name,"ground-command-passby")) {
			/* Momentum away from the next point while its route is rejected. */
			commands[3].atom_modifier=_ai_atom_go_to_modifier_keep_moving;
			points[1].position.y=-124.4f;
			unit_get(native_actor.meta.unit_index)->object.translational_velocity.j=-.1f;
			/* A consumed route can retain a valid buffer until the next
			 * steering update. Its old momentum cannot clear this point. */
			finish_tick=12;
		}
		patrol=TRUE;
		for(int tick=0;tick<=finish_tick;tick++,now++){
			boolean finished=TRUE;
			if(tick==1 || (tick==12 && !order->destination_keep_moving)){
				native_actor.input.position.body_position=points[tick==1?0:1].position;
				native_actor.control.path.at_destination=TRUE;
			}
			/* A valid path can still be turning toward the new leg.
			 * Only accept the wider pass-by once steering resumes. */
			if(tick==11)native_actor.control.movement_complete=FALSE;
			native_actor.control.movement_thwarted=(tick==11);
			if(tick==10){
				native_actor.control.movement_complete=TRUE;
				native_actor.control.path.path.valid=TRUE;
				native_actor.control.path.at_destination=FALSE;
			}
			action_obey_individual_update(0x56780000,native_actor.meta.unit_index,0,&simple,order,NULL);
			action_obey_individual_perform(0x56780000,native_actor.meta.unit_index,0,&simple,order,&finished);
			CHECK(finished==(tick==finish_tick),"incorrect completion at tick %d",tick);
			CHECK(simple.current_command_index==(tick==0?1:tick<8?2:3),"wrong command at tick %d",tick);
			CHECK(patrol_requests==(tick<8?1:2),"patrol lost or repeated its destination");
		}
	}
	else CASE("ground-command-recovery")
	{
		struct obey_individual_complex_control *order=&native_actor.state.action_data.obey.complex_control;
		struct obey_individual_simple_control control={now};
		native_actor.input.vehicle_index=NONE;
		order->destination_surface_index=0;
		CHECK(!action_obey_ground_route(&native_actor,order),"classic order opted into retry");
		order->destination_radius_valid=TRUE;
		CHECK(action_obey_ground_route(&native_actor,order),"valid ground patrol lost retry");
		now+=TICKS_PER_SECOND-1;
		CHECK(!action_obey_path_expired(&native_actor,&control),"transient failure skipped point");
		native_actor.control.path.path.valid=TRUE;
		now+=5;
		CHECK(!action_obey_path_expired(&native_actor,&control),"recovered path expired");
		native_actor.control.path.path.valid=FALSE;
		now+=TICKS_PER_SECOND;
		CHECK(action_obey_path_expired(&native_actor,&control),"unreachable patrol never released");
		native_actor.control.path.path.valid=TRUE;
		control.last_route_tick=now;
		native_actor.control.path.at_destination=TRUE;
		now+=TICKS_PER_SECOND-1;
		CHECK(!action_obey_path_expired(&native_actor,&control),"stale endpoint skipped retry window");
		now++;
		CHECK(action_obey_path_expired(&native_actor,&control),"stale endpoint renewed retry forever");
		native_actor.control.path.at_destination=FALSE;
		native_actor.control.movement_complete=TRUE;
		CHECK(action_obey_path_expired(&native_actor,&control),"consumed route renewed retry forever");
		native_actor.control.movement_complete=FALSE;
		order->destination_surface_index=NONE;
		CHECK(!action_obey_ground_route(&native_actor,order),"invalid surface retried");
		order->destination_surface_index=1;
		native_actor.input.vehicle_index=add(1);
		CHECK(!action_obey_ground_route(&native_actor,order),"vehicle acquired infantry retry");
	}
	else CASE("ground-command-arrival")
	{
		long actor=0x56780000;
		struct obey_individual_complex_control *order=&native_actor.state.action_data.obey.complex_control;
		native_actor.input.vehicle_index=NONE;
		native_actor.state.action=_actor_action_obey;
		order->destination_valid=order->destination_radius_valid=TRUE;
		order->destination_radius=.30f;
		native_actor.input.position.body_position=(real_point3d){64,-126,.988f};
		order->destination_point=(real_point3d){64,-125,.870f};
		native_actor.control.path.at_destination=TRUE;
		CHECK(!actor_path_at_destination(actor),"cleared path skipped a distant patrol point");
		native_actor.input.position.body_position.y=-125;
		CHECK(actor_path_at_destination(actor),"first patrol point did not complete");
		native_actor.control.path.path.valid=TRUE;
		native_actor.control.path.at_destination=FALSE;
		CHECK(!actor_path_at_destination(actor),"active approach ended before steering completed");
		native_actor.control.movement_complete=TRUE;
		CHECK(actor_path_at_destination(actor),"steering reached point but path flag delayed stop");
		order->destination_point.y=-124;
		CHECK(!actor_path_at_destination(actor),"intermediate step completed a distant order");
		order->destination_radius_valid=FALSE;
		order->destination_ce_ground=TRUE;
		order->destination_point.y=-125;
		CHECK(actor_path_at_destination(actor),"default CE stop ignored steering completion");
		order->destination_ce_ground=FALSE;
		CHECK(!actor_path_at_destination(actor),"steering changed legacy arrival");
		order->destination_radius_valid=TRUE;
		native_actor.control.movement_complete=FALSE;
		native_actor.control.path.at_destination=TRUE;
		order->destination_point.y=-124;
		CHECK(!actor_path_at_destination(actor),"previous arrival completed the next point");
		order->destination_keep_moving=TRUE;
		CHECK(!actor_path_at_destination(actor),"keep moving inherited stale arrival");
		native_actor.input.position.body_position.y=-124;
		CHECK(actor_path_at_destination(actor),"second patrol point did not complete");
		order->destination_radius_valid=FALSE;
		order->destination_point.y=-120;
		CHECK(actor_path_at_destination(actor),"legacy path completion changed");
	}
	else CASE("plane-landing-arrival")
	{
		long actor=0x56780000;
		native_actor.input.vehicle_index=add(1);
		native_actor.input.vehicle_driver_type=_actor_vehicle_driver_directional_flying;
		native_actor.state.action=_actor_action_obey;
		native_actor.state.action_data.obey.complex_control.destination_valid=TRUE;
		native_actor.state.action_data.obey.complex_control.destination_point=(real_point3d){79,-124,1.85f};
		native_actor.input.position.body_position=(real_point3d){77.023f,-115.954f,1.856f};
		native_actor.control.path.path.valid=FALSE;
		native_actor.control.path.at_destination=TRUE;
		CHECK(!actor_path_at_destination(actor),"cleared path completed the landing order outside its native radius");
		native_actor.input.position.body_position=(real_point3d){78.747f,-125.707f,1.992f};
		CHECK(actor_path_at_destination(actor),"authored physical arrival did not complete");
		native_actor.control.path.path.valid=TRUE;
		native_actor.control.path.at_destination=FALSE;
		CHECK(!actor_path_at_destination(actor),"physical range completed an active native path");
		native_actor.control.path.path.valid=FALSE;
		native_actor.input.position.body_position=(real_point3d){77.023f,-115.954f,1.856f};
		native_actor.state.action_data.obey.complex_control.destination_keep_moving=TRUE;
		CHECK(actor_path_at_destination(actor),"a keep-moving waypoint changed semantics");
		native_actor.state.action_data.obey.complex_control.destination_keep_moving=FALSE;
		human_plane=FALSE;
		CHECK(actor_path_at_destination(actor),"legacy aircraft arrival changed");
	}
	else CASE("plane-grounded-command-halt")
	{
		long actor=0x56780000;
		long ship=add(1);
		native_actor.input.vehicle_index=ship;
		native_actor.input.vehicle_driver_type=_actor_vehicle_driver_directional_flying;
		native_actor.state.action=_actor_action_obey;
		native_actor.control.moving=TRUE;
		native_actor.control.path.destination_orders.destination_type=1;
		world[1].object.flags=FLAG(_object_on_ground_bit);
		CHECK(actor_move_halt(actor) && !flight_halts &&
			native_actor.control.path.destination_orders.destination_type==_destination_halt,
			"scripted touchdown issued an airborne hold at the old contact point");
		native_actor.control.path.destination_orders.keep_moving=TRUE;
		CHECK(actor_move_halt(actor) && flight_halts==1,"continuing waypoints lost their flight halt");
		native_actor.control.path.destination_orders.keep_moving=FALSE;
		world[1].object.flags=0;
		CHECK(actor_move_halt(actor) && flight_halts==2,"airborne pilot lost its position hold");
		world[1].object.flags=FLAG(_object_on_ground_bit);
		human_plane=FALSE;
		CHECK(actor_move_halt(actor) && flight_halts==3,"legacy flight halt changed");
	}
	else CASE("plane-landing-heading")
	{
		long actor=0x56780000;
		struct obey_individual_complex_control *order=&native_actor.state.action_data.obey.complex_control;
		real_vector3d heading;

		native_actor.input.vehicle_index=add(1);
		native_actor.input.vehicle_driver_type=_actor_vehicle_driver_directional_flying;
		native_actor.input.facing_vector=(real_vector3d){0,1,0};
		native_actor.state.action=_actor_action_obey;
		native_actor.input.position.body_position=(real_point3d){80,-122,1.85f};
		order->destination_valid=order->destination_facing=TRUE;
		order->destination_point=native_actor.input.position.body_position;
		order->destination_facing_point=(real_point3d){83,-126,9};
		heading=actor_move_plane_stop_heading(actor);
		CHECK(fabsf(heading.i-.6f)<.001f && fabsf(heading.j+.8f)<.001f && heading.k==0,
		      "touchdown discarded the authored horizontal heading");
		native_actor.input.position.body_position.x=70;
		heading=actor_move_plane_stop_heading(actor);
		CHECK(heading.j==1,"a stop outside the native radius turned toward the facing point");
		native_actor.input.position.body_position=order->destination_point;
		order->destination_keep_moving=TRUE;
		heading=actor_move_plane_stop_heading(actor);
		CHECK(heading.j==1,"a cruise waypoint took the touchdown heading");
	}
	else CASE("plane-grounded-command-facing")
	{
		struct obey_individual_complex_control *order=&native_actor.state.action_data.obey.complex_control;
		long ship=add(1);
		native_actor.input.vehicle_index=ship;
		native_actor.input.vehicle_driver_type=_actor_vehicle_driver_directional_flying;
		native_actor.state.flying=TRUE;
		native_actor.input.position.body_position=(real_point3d){80,-122,1.85f};
		order->destination_facing_point=(real_point3d){83,-126,9};
		native_actor.input.position.body_facing=(real_vector3d){.576f,-.768f,.28f};
		native_actor.input.facing_vector=(real_vector3d){.6f,-.8f,0};
		CHECK(!action_obey_destination_facing(&native_actor,order),"in-flight arrival lost pitch validation");
		vehicle_get(ship)->object.flags=FLAG(_object_on_ground_bit);
		CHECK(action_obey_destination_facing(&native_actor,order),"a tilted hull facing the correct yaw could not complete a native stop");
		native_actor.input.position.body_facing=(real_vector3d){-.576f,.768f,.28f};
		CHECK(!action_obey_destination_facing(&native_actor,order),"pilot aim passed while the grounded hull faced backwards");
		order->destination_facing_point=(real_point3d){80,-122,9};
		CHECK(action_obey_destination_facing(&native_actor,order),"vertical-only facing point blocked horizontal arrival");
		order->destination_facing_point=(real_point3d){83,-126,9};
		native_actor.input.position.body_facing=(real_vector3d){.576f,-.768f,.28f};
		order->destination_keep_moving=TRUE;
		CHECK(!action_obey_destination_facing(&native_actor,order),"a continuing waypoint lost pitch validation");
		order->destination_keep_moving=FALSE;
		human_plane=FALSE;
		CHECK(!action_obey_destination_facing(&native_actor,order),"legacy flying actor lost pitch validation");
	}
	else CASE("ground-command-facing")
	{
		struct obey_individual_complex_control order={0};
		native_actor.input.vehicle_index=NONE;
		native_actor.input.position.body_position=(real_point3d){0,0,0};
		order.destination_facing_point=(real_point3d){3,0,4};
		native_actor.input.facing_vector=(real_vector3d){.6f,0,.8f};
		CHECK(action_obey_destination_facing(&native_actor,&order),"uphill patrol blocked at correct yaw");
		order.destination_facing_point.z=-4;
		native_actor.input.facing_vector.k=-.8f;
		CHECK(action_obey_destination_facing(&native_actor,&order),"downhill patrol blocked at correct yaw");
		native_actor.input.facing_vector=(real_vector3d){0,.6f,-.8f};
		CHECK(!action_obey_destination_facing(&native_actor,&order),"wrong yaw accepted");
		native_actor.input.facing_vector=(real_vector3d){0,0,1};
		CHECK(!action_obey_destination_facing(&native_actor,&order),"undefined heading accepted");
	}
	else CASE("plane-waypoint-position")
	{
		long ship=add(1);
		native_actor.input.vehicle_index=ship;
		native_actor.input.vehicle_driver_type=_actor_vehicle_driver_directional_flying;
		native_actor.input.position.body_position=(real_point3d){99,98,97};
		native_actor.input.position.head_position=(real_point3d){9,8,7};
		world[1].object.forward=(real_vector3d){-1,0,0};
		world[1].object.translational_velocity=(real_vector3d){.1f,.2f,.3f};
		actor_move_sample_plane_position(0x56780000);
		CHECK(native_actor.input.position.body_position.x==world[1].object.position.x &&
		      native_actor.input.position.body_position.z==world[1].object.position.z,"transport navigated from pilot seat");
		CHECK(native_actor.input.position.body_facing.i==-1 &&
		      native_actor.input.position.velocity.j==.2f,"transport kept seat motion/facing");
		CHECK(native_actor.input.position.head_position.x==9 &&
		      native_actor.input.position.head_position.z==7,"pilot sight was replaced by aircraft position");
		world[1].object.position=(real_point3d){50,-110,3};
		world[1].object.forward=(real_vector3d){0,1,0};
		actor_move_sample_plane_position(0x56780000);
		CHECK(native_actor.input.position.body_position.y==-110 &&
		      native_actor.input.position.body_facing.j==1,"turn changed waypoint reference to the offset seat");
		native_actor.input.position.body_position.x=99;human_plane=FALSE;
		actor_move_sample_plane_position(0x56780000);
		CHECK(native_actor.input.position.body_position.x==99,"legacy fighter sampling changed");
		human_plane=TRUE;plane_tag.ai_avoidance_distance=0;
		actor_move_sample_plane_position(0x56780000);
		CHECK(native_actor.input.position.body_position.x==99,"unconfigured plane sampling changed");
		plane_tag.ai_avoidance_distance=4;native_actor.input.vehicle_driver_type=_actor_vehicle_driver_none;
		actor_move_sample_plane_position(0x56780000);
		CHECK(native_actor.input.position.body_position.x==99,"passenger/on-foot sampling changed");
	}
	else CASE("host-control")
	{
		host_actors[0].unit_index=add(0);host_actor_count=1;world[0].unit.actor_index=0x56780000;
		native_actor.meta.unit_index=world_ids[0];native_actor.meta.active=1;native_actor.meta.squad_index=2;
		native_actor.state.action=3;native_actor.state.default_state=9;native_actor.control.path.path.valid=1;
		native_actor.control.path.path.step_count=2;native_actor.control.path.destination_distance=6;
		native_actor.orders.move.destination.destination_type=1;native_actor.control.moving_towards_point.x=12;
		native_actor.input.vehicle_driver_type=4;native_actor.output.throttle.i=.5f;native_actor.output.facing_vector.k=-.25f;
		network_actors_log_units();expect("ai control 30 12340000 active 1 dormant 0 action 3 default 9 squad 2 moving 0 destination 1 arrived 0 path 1/0/2 distance 6.000 target 12.000");
		expect("driver 4 throttle 0.500 0.000 0.000 facing 0.000 0.000 -0.250");
		CHECK(!strstr(output,"ai order"),"non-command actor leaked patrol state");
		clear_output();native_actor.state.action=_actor_action_obey;native_actor.input.vehicle_index=NONE;
		struct obey_state_data *state=&native_actor.state.action_data.obey;
		state->command_list_index=1;state->simple_control.current_command_index=2;
		state->complex_control.destination_valid=TRUE;
		state->complex_control.destination_surface_index=4;
		state->complex_control.destination_point=(real_point3d){-3,7,.1f};
		network_actors_log_units();
		expect("ai order 30 12340000 list 1 command 2 finished 0 destination 1 surface 4 point -3.000 7.000 0.100 radius 0.500 explicit 0");
		clear_output();state->complex_control.destination_radius_valid=TRUE;
		state->complex_control.destination_radius=.1f;
		native_actor.meta.timeslice=native_actor.control.movement_thwarted=TRUE;
		network_actors_log_units();expect("radius 0.200 explicit 1 timeslice 1 refreshed 0 thwarted 1 complete 0");
		clear_output();native_actor.meta.timeslice=native_actor.control.movement_thwarted=FALSE;
		native_actor.control.path.refreshed_this_tick=native_actor.control.movement_complete=TRUE;
		network_actors_log_units();expect("timeslice 0 refreshed 1 thwarted 0 complete 1");
		clear_output();native_actor.meta.unit_index+=0x10000;network_actors_log_units();
		CHECK(!strstr(output,"ai control"),"reused unit ownership emitted stale AI state");
		clear_output();native_actor.meta.unit_index=world_ids[0];world[0].unit.actor_index+=0x10000;network_actors_log_units();
		CHECK(!strstr(output,"ai control"),"reused actor salt emitted stale AI state");
		clear_output();world[0].unit.actor_index=0x56780000;connection=2;network_actors_log_units();
		CHECK(!strstr(output,"ai control")&&!strstr(output,"ai order"),"client interpreted a host actor index locally");
	}
	else CASE("host-world")
	{
		host_actors[0].unit_index=add(0);host_actor_count=1;cinematic=1;
		world[0].object.parent_object_index=0x98760001L;world[0].unit.parent_seat_index=2;
		network_actors_log_units();
		expect("actor 30 host 12340000 43210000 1.250000 2.500000 3.750000 0.625000 0.250000 0 98760001 2 1");
		expect("actors 30 host 1 cinematic 1 bsp 2");
		clear_output();world[0].object.position.x=9.5f;network_actors_log_units();expect("9.500000 2.500000");
	}
	else CASE("client-world")
	{
		connection=2;client_actors[0].unit_index=add(1);client_actor_count=1;
		network_actors_log_units();expect("actor 30 client 12340001 43210001");expect("actors 30 client 1");
	}
	else CASE("remember-death")
	{
		host_actors[0].unit_index=add(0);host_actor_count=1;network_actors_log_units();
		host_actor_count=0;world[0].object.damage_flags=FLAG(_object_dead_bit);world[0].object.body_vitality=0;
		clear_output();now=60;network_actors_log_units();
		expect("actor 60 host 12340000 43210000 1.250000 2.500000 3.750000 0.000000 0.250000 1 ffffffff -1 0");
	}
	else CASE("deleted-reused")
	{
		host_actors[0].unit_index=add(0);host_actor_count=1;network_actors_log_units();host_actor_count=0;
		world_ids[0]=0x56780000L;clear_output();network_actors_log_units();
		CHECK(strstr(output,"network test: actor ")==NULL,"deleted/reused handle reported");expect("actors 30 host 0");
	}
	else CASE("players-duplicates")
	{
		host_actors[0].unit_index=add(0);host_actors[1].unit_index=add(1);world[1].unit.player_index=2;
		host_actors[2].unit_index=host_actors[0].unit_index;host_actor_count=3;
		network_actors_log_units();expect("actors 30 host 1");CHECK(logged_actor_count==1,"player/duplicate retained");
	}
	else CASE("capacity-priority")
	{
		for(i=0;i<4;i++)host_actors[i].unit_index=add(i);host_actor_count=4;network_actors_log_units();
		for(i=0;i<4;i++)host_actors[i].unit_index=add(i+4);clear_output();network_actors_log_units();
		expect("actors 30 host 4");expect("actor 30 host 12340007");
		CHECK(strstr(output,"actor 30 host 12340000")==NULL,"corpse crowded out current control entry");
	}
	else CASE("local-reset")
	{
		host_actors[0].unit_index=add(0);host_actor_count=1;network_actors_log_units();
		host_checkpoint_pending=TRUE;
		network_actors_new_game();CHECK(!host_checkpoint_pending&&!logged_actor_count&&!host_actor_count&&!client_actor_count,"map reset kept units");
		clear_output();connection=_game_connection_local;local_world_unit=world_ids[0];network_actors_log_units();
		expect("actor 30 local 12340000 43210000 1.250000 2.500000 3.750000 0.625000 0.250000 0 ffffffff -1 0");
		expect("actors 30 local 1");
	}
	else CASE("disabled")
	{
		network_test.actors_logged_time=NONE;network_test.actors_interval=0;network_test_log_actors();
		CHECK(!used,"default setting emitted evidence");network_test.actors_interval=-1;network_test_log_actors();CHECK(!used,"negative enabled");
	}
	else CASE("cadence-rewind")
	{
		network_test.actors_logged_time=NONE;network_test.actors_interval=.5f;network_test_log_actors();CHECK(summaries==1,"no first snapshot");
		now=44;network_test_log_actors();CHECK(summaries==1,"interval ignored");now=45;network_test_log_actors();CHECK(summaries==2,"interval missed");
		now=5;network_test_log_actors();CHECK(summaries==3,"checkpoint rewind suppressed snapshot");
	}
	else CASE("interval-bounds")
	{
		network_test.actors_logged_time=NONE;network_test.actors_interval=.00001f;network_test_log_actors();network_test_log_actors();CHECK(summaries==1,"multiple snapshots in one tick");
		now++;network_test_log_actors();CHECK(summaries==2,"subtick interval missed next tick");
		network_test.actors_interval=1e30f;now+=108000;network_test_log_actors();CHECK(summaries==3,"huge interval overflowed or exceeded bound");
	}
	else CASE("cadence-delayed")
	{
		network_test.actors_logged_time=NONE;network_test.actors_interval=1;network_test_log_actors();
		now=64;network_test_log_actors();CHECK(summaries==2,"delayed snapshot missing");expect("actors 64 host");
		now=90;network_test_log_actors();CHECK(summaries==3,"delayed frame shifted future sample boundaries");expect("actors 90 host");
		now=95;network_test_log_actors();CHECK(summaries==3,"multiple samples in one interval");
		now=120;network_test_log_actors();CHECK(summaries==4,"cadence did not recover");
	}
	else CHECK(FALSE,"unknown case");
	return 0;
}
