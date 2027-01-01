#include "harness.h"
#include <math.h>
#include <stddef.h>
#include <stdint.h>

#define HALO_PORT_MAXIMUM_NETWORK_PLAYERS 128
#define MAXIMUM_OBJECTS_PER_MAP 8192
#define MAXIMUM_MASS_POINTS_PER_PHYSICS 32
#define NUMBEROF(a) (sizeof(a)/sizeof(*(a)))
#define VALID_INDEX(index, count) (index>=0 && index<count)
#define MIN(a,b) ((a)<(b)?(a):(b))
#define MAX(a,b) ((a)>(b)?(a):(b))
#define PIN(x,a,b) MIN(MAX(x,a),b)
#define csmemcpy memcpy
#define csmemset memset
#define csmemcmp memcmp
#define SET_FLAG(value,bit,on) ((on)?((value)|=FLAG(bit)):((value)&=~FLAG(bit)))
#define _game_connection_network_server 2
enum { _object_dead_bit, _object_connected_to_map_bit, _object_outside_of_map_bit, _object_at_rest_bit, _object_on_ground_bit, _object_forge_phased_bit };
#include "unit_flags.inc"
enum { _object_type_scenery, _object_type_weapon, _object_type_equipment, _object_type_vehicle, _object_type_biped,
       _object_type_device, _object_type_sound_scenery, _object_type_projectile };
#define _object_mask_scenery FLAG(_object_type_scenery)
#define _object_mask_weapon FLAG(_object_type_weapon)
#define _object_mask_equipment FLAG(_object_type_equipment)
#define _object_mask_vehicle FLAG(_object_type_vehicle)
#define _new_object_never_automatically_delete_bit 0
enum { _collision_test_structure_bit, _collision_test_objects_bit, _collision_test_front_facing_surfaces_bit,
       _collision_test_back_facing_surfaces_bit };
#define _collision_test_objects_sight_blocking_flags 0
#define _object_mask_all 0xffffffffUL
#define _object_mask_projectile FLAG(_object_type_projectile)
struct scenario_object_datum {short name_index;unsigned short on_bsp_flags;real_point3d position;short palette_entry_index;};
struct scenario_object_palette_entry {struct {long index;} reference;};
typedef unsigned short word;
struct player_datum {long unit_index;};
struct location {long leaf_index; short cluster_index;};
struct test_object {
 long definition_index;
 struct {long parent_object_index,first_child_object_index,next_object_index,owner_object_index,owner_player_index,vehicle_home_index; unsigned long flags,damage_flags; real_point3d position,bounding_sphere_center;
 real_vector3d forward,up,translational_velocity,angular_velocity; float bounding_sphere_radius; short variant_number;
 float base_change_colors[12];short name_index,type,owner_team_index;real scale;byte region_permutations[16];
 struct location location;} object;
 struct {unsigned long flags; long driver_object_index,gunner_object_index,player_index;word campaign_extra_marker;short parent_seat_index;} unit;
 struct {byte airborne_ticks;} vehicle;
 struct {unsigned long flags;long last_owned_time;} item;
};
#define vehicle_datum test_object
#define unit_datum test_object
#define object_datum test_object
#define item_datum test_object
enum { _item_attached_to_unit_bit, _item_belongs_to_player_bit };
enum { _object_header_being_deleted_bit };
struct object_header_datum { unsigned long flags; };
struct object_placement_data {long definition_index; short variant_number; real_point3d position;
 real_vector3d forward,up; float change_colors[12];unsigned long flags;short owner_team_index;};
struct unit_definition {byte pad[0x2f4];short type;struct {struct {long index;} physics;float bounding_radius;} object;};
struct mass_point_definition {real_point3d position;float radius;};
struct tag_block {long count;void *address;};
struct physics_definition {struct tag_block mass_points;};
struct collision_model_instance {int unused;};
enum { _collision_result_structure, _collision_result_object };
#define _collision_test_for_line_of_sight_flags 0
#define _collision_test_environment_flags 0
#define _collision_test_objects_weapons_bit 8
#define _collision_test_objects_equipment_bit 9
#define _collision_test_objects_projectiles_bit 10
#define _collision_test_forge_phased_objects_bit 11
#define _collision_test_objects_all_types_flags 0xffffUL
struct collision_result {
 short type;
 long object_index;
 real_point3d point;
 struct { real_vector3d n; } plane;
};
static struct collision_result forge_hit;
static boolean forge_probe, forge_hit_found, forge_floor_contact;
struct network_game {int players[128];};
static struct network_game game;
static struct player_datum player;
static struct test_object objects[1024];
static long identifiers[1024];
static struct unit_definition definitions[8];
static struct mass_point_definition mass_point;
static struct physics_definition physics;
static struct scenario_object_datum sources[4];
static struct {long actual_count,maximum_count;} headers={.maximum_count=1024},*object_header_data=&headers;
static short global_structure_bsp_index;
static int enabled,connection,coop,percent,multiplier,blocked,sphere_blocked,floor_present,allocation_failed,nearby;
static long now,new_count,last_copy,placement_overlap,placement_phase_overlap=NONE;
static boolean collision_model_instance_new(struct collision_model_instance *p,long index) {(void)p;(void)index;return TRUE;}
static boolean collision_model_test_sphere(struct collision_model_instance const *p,real_point3d const *c,float r) {(void)p;(void)c;(void)r;return blocked;}

static char const *mode="per_player";
static char const *config_string(char const *name) {(void)name;return enabled?mode:"none";}
static long config_integer(char const *name) {return !strcmp(name,"network.coop_enemies")?percent:multiplier;}
static int game_connection(void) {return connection;}
static boolean network_coop_active(void) {return coop;}
static long game_time_get(void) {return now;}
static struct network_game *network_game_get_game(void) {return &game;}
static int network_player_is_valid(int const *p) {return *p;}
static struct test_object *get(long index) {int n=index&65535;return index!=NONE&&n<1024&&identifiers[n]==index?&objects[n]:NULL;}
#define vehicle_try_and_get get
#define vehicle_datum_try_and_get get
#define unit_try_and_get get
#define object_get get
static struct player_datum *player_try_and_get(long index) {return index==0?&player:NULL;}
static struct unit_definition *vehicle_definition_get(long index) {return &definitions[index];}
static struct physics_definition *physics_definition_get(long index) {(void)index;return &physics;}
#define TAG_BLOCK_GET_ELEMENT(b,i,t) (&((t *)(b)->address)[i])
static void object_placement_data_new(struct object_placement_data *p,long def,long owner) {
 (void)owner;memset(p,0,sizeof(*p));p->definition_index=def;
}
static boolean collision_test_vector(unsigned long f,real_point3d const *p,real_vector3d const *v,long ignored,struct collision_result *hit) {
 (void)f;(void)p;(void)v;(void)ignored;
 if (forge_probe) {
  *hit=forge_hit;
  return forge_hit_found;
 }
 hit->plane.n.k=1;return floor_present;
}
boolean collision_test_sphere(real_point3d const *p,float r,long ignored) {
 (void)ignored;
 return sphere_blocked || (forge_floor_contact && p->z - r < forge_hit.point.z);
}
static boolean clone_destination_outside;
static void scenario_location_from_point(struct location *l,real_point3d const *p)
{ (void)p;l->leaf_index=0;l->cluster_index=clone_destination_outside ? NONE : 0; }
static boolean game_in_progress(void) { return TRUE; }
#define valid_real isfinite
static boolean valid_real_point3d(real_point3d const *p) { return isfinite(p->x)&&isfinite(p->y)&&isfinite(p->z); }
static short objects_in_sphere(int f,unsigned long m,struct location const *l,real_point3d const *p,float r,long *indices,int max) {
 short count=0;
 (void)f;(void)m;(void)l;(void)p;(void)r;
 if(placement_overlap!=NONE&&count<max)indices[count++]=placement_overlap;
 if(placement_phase_overlap!=NONE&&count<max)indices[count++]=placement_phase_overlap;
 if((blocked||nearby)&&count<max)indices[count++]=identifiers[9];
 return count;
}
static void cross_product3d(real_vector3d const *a,real_vector3d const *b,real_vector3d *c) {
 c->i=a->j*b->k-a->k*b->j;c->j=a->k*b->i-a->i*b->k;c->k=a->i*b->j-a->j*b->i;
}
static long make(int slot,int definition) {
 struct test_object *v=&objects[slot];memset(v,0,sizeof(*v));
 identifiers[slot]=0x10000+slot;v->definition_index=definition;v->object.parent_object_index=NONE;
 v->object.first_child_object_index=NONE;v->object.next_object_index=NONE;v->object.owner_object_index=NONE;
 v->object.owner_player_index=NONE;v->object.name_index=NONE;
 v->object.flags=FLAG(_object_connected_to_map_bit);v->object.forward.i=1;v->object.up.k=1;
 v->unit.driver_object_index=v->unit.gunner_object_index=NONE;v->unit.player_index=NONE;
 v->object.bounding_sphere_radius=.7f;return identifiers[slot];
}
static long object_new(struct object_placement_data const *p) {
 long index;
 if(allocation_failed)return NONE;
 index=make(20+new_count++,p->definition_index);last_copy=index;
 objects[index&65535].object.position=p->position;
 objects[index&65535].object.position.z+=definitions[p->definition_index].object.bounding_radius*.5f;
 return index;
}

static boolean terminal_command_running=TRUE,clone_refused,clone_xbox,clone_quota=TRUE,clone_objective;
static struct object_placement_data clone_placement;
#define object_try_and_get get
static struct object_header_datum clone_header;
static struct object_header_datum *object_header_try_and_get(long index) {
 return get(index) ? &clone_header : NULL;
}
static struct item_datum *item_try_and_get(long index) {
 struct test_object *object=get(index);
 return object && (object->object.type==_object_type_weapon || object->object.type==_object_type_equipment)
  ? object : NULL;
}
static void object_delete(long index) { identifiers[index&65535]=0; }
static boolean network_game_distributed_client(void){return connection==1;}
static boolean network_game_host_cheats_refused(void){return clone_refused;}
static boolean forge_host;
static boolean network_game_forge_hosting(void){return forge_host;}
static void *global_network_game_server_get(void){return connection==2?&game:NULL;}
static boolean cheats_console_objects_xbox(void){return clone_xbox;}
static boolean cheats_console_object_allowed(void){return clone_quota;}
static boolean cheats_console_object_made(long index){return index!=NONE;}
static boolean weapon_is_flag(long index){return clone_objective;}
static void console_warning(char const *text, ...) { (void)text; }
static char const *tag_get_name(long index) { (void)index; return "fixture object"; }
static void objects_scripting_set_scale(long index,real scale,short ticks){get(index)->object.scale=scale;}
static long forge_viewer;
static long player_control_get_unit_index(short slot) { (void)slot; return forge_viewer; }
static void unit_get_camera_position(long index, real_point3d *p) { *p=get(index)->object.position; }
static void unit_get_aiming_vector(long index, real_vector3d *v) { *v=get(index)->object.forward; }
static void scale_vector3d(real_vector3d const *v, real scale, real_vector3d *out) {
 out->i=v->i*scale; out->j=v->j*scale; out->k=v->k*scale;
}
static void vector_from_points3d(real_point3d const *a, real_point3d const *b, real_vector3d *out) {
 out->i=b->x-a->x; out->j=b->y-a->y; out->k=b->z-a->z;
}
static void point_from_line3d(real_point3d const *p, real_vector3d const *v, real t, real_point3d *out) {
 out->x=p->x+v->i*t; out->y=p->y+v->j*t; out->z=p->z+v->k*t;
}
typedef struct { real_point3d position; real_vector3d forward, left, up; } real_matrix4x3;
struct physics_instance {
 struct physics_definition const *physics;
 real_matrix4x3 world_matrix;
};
static boolean physics_instance_new(struct physics_instance *instance, long index) {
 instance->physics=&physics;
 instance->world_matrix=(real_matrix4x3){0};
 instance->world_matrix.position=get(index)->object.position;
 return TRUE;
}
static short physics_mass_point_count(struct physics_definition const *definition) {
 return (short)definition->mass_points.count;
}
struct collision_feature_list { int unused; };
struct collision_plane { long object_index; };
static boolean collision_get_features_in_sphere(unsigned long flags, real_point3d const *center,
 real enclosing, real height, real radius, long ignore, struct collision_feature_list *features) {
 (void)flags; (void)center; (void)enclosing; (void)height; (void)radius; (void)features;
 return nearby || (placement_overlap!=NONE&&placement_overlap!=ignore);
}
static boolean collision_features_test_point(struct collision_feature_list const *features,
 real_point3d const *center, struct collision_plane *collision) {
 (void)features; (void)center;
 collision->object_index=identifiers[9];
 return TRUE;
}
#define matrix4x3_transform_point(matrix, point, out) ( \
 (out)->x=(matrix)->position.x+(point)->x, \
 (out)->y=(matrix)->position.y+(point)->y, \
 (out)->z=(matrix)->position.z+(point)->z )
static long forge_activated=NONE;
static real_vector3d zero_vector;
static real_vector3d const *global_zero_vector3d=&zero_vector;
static void object_set_position(long index,real_point3d const *p,real_vector3d const *f,real_vector3d const *u);
static void object_activate(long index) { forge_activated=index; }

/* Keep the existing allocation adapter, recording what native creation receives. */
static int fail_copy_at=-1;
static long clone_object_new(struct object_placement_data const *p){
 if(new_count==fail_copy_at)return NONE;
 clone_placement=*p;return object_new(p);
}
#define object_new clone_object_new
static struct { struct { real scale; } item; } pickup_definition;
#define item_definition_get(index) (&pickup_definition)
static boolean scenery_contact=TRUE;
static boolean collision_object_blocks_pill(long index,real_point3d const *center,real height,real radius)
{ (void)index;(void)center;(void)height;(void)radius;return scenery_contact; }
enum { CONSOLE_OBJECTS_DEFAULT = 32, CONSOLE_OBJECTS_WITH_XBOX = 8 };
static long cheats_console_objects_made;
#define error(...) ((void)0)
static boolean cheats_console_objects_counted(void){return FALSE;}
static short forge_fixed_count;
static void forge_apply_placement_physics(long index,unsigned char mode){CHECK(!forge_fixed_count&&get(index)&&!mode,"invalid restored copy");}
#include "clone.inc"
#undef error
#undef object_new

static struct scenario {struct tag_block ai_encounters,structure_bsp_references,vehicles,vehicle_palette;short type;} rider_scenario;
#define global_scenario_get() (&rider_scenario)
static struct tag_block *scenario_get_object_type_scenario_datums(struct scenario *scenario, short type, long *size);
static void *tag_block_get_element_with_size(struct tag_block *block, long row, long size);
static boolean valid_real_vector3d_axes2(real_vector3d const *f,real_vector3d const *u) {
 return fabsf(f->i*f->i+f->j*f->j+f->k*f->k-1.f)<.001f &&
        fabsf(u->i*u->i+u->j*u->j+u->k*u->k-1.f)<.001f &&
        fabsf(f->i*u->i+f->j*u->j+f->k*u->k)<.001f;
}
#include "under_test.inc"

enum { MAXIMUM_ACTORS=512 };
#include "rider_types.inc"
struct squad_definition {short default_state,initial_state;};
struct encounter_definition {struct tag_block squads;};
static struct squad_definition rider_squads[2];
static struct encounter_definition rider_encounters[4];
static long rider_attempts,rider_successes,rider_statuses,rider_variants[4];
static short rider_offsets[4];
#define object_try_and_get_and_verify_type(index,mask) get(index)
#define _object_mask_unit 1
static boolean coop_enemies_host(void) {return connection==2&&coop;}
static struct { int enabled,script_owner_checked,scripted_extras; } firefight;
enum {_game_connection_local=0,_scenario_type_solo=1,_game_difficulty_level_impossible=3,
      _game_team_player=0};
static int difficulty,other_game,other_engine,extraction,scripted;
static struct {int actual_count;} fixture_actors,*actor_data=&fixture_actors;
struct encounter_datum {short team_index;};
static struct encounter_datum team={1};
static struct encounter_datum *encounter_get(long e){(void)e;return &team;}
static boolean game_team_is_enemy(short a,short b){return a!=b;}
static int game_difficulty_level_get(void){return difficulty;}
static boolean stubbs_mode_active(void){return other_game;}
static boolean game_engine_running(void){return other_engine;}
static boolean extraction_owns_map(void){return extraction;}
static struct scenario *global_scenario_try_and_get(void){return &rider_scenario;}
static int script_checks;
static int coop_enemies_authored_round(void){script_checks++;return scripted;}
static int rider_players=2;
static int coop_enemies_player_count(void){return rider_players;}
static void platform_log(char const *format,...);
static void crc_new(unsigned long *v){*v=0;}
static void crc_checksum_buffer(unsigned long *v,void const *data,long n){
 const byte *p=data;while(n--)*v=*v*33+*p++;
}
static int firefight_groups_bound;
static void firefight_publish_groups(void) {}
static void firefight_update(void) {}
static void coop_enemies_rider_place(struct coop_riding_vehicle const *vehicle,short number,real_point3d *p,real *facing) {
 *p=get(vehicle->vehicle_index)->object.position;p->x+=number;*facing=0;
}
static boolean last_extra;
static long actor_place_squad_member(long variant,long encounter,long squad,struct actor_starting_location *location,boolean major,short initial,boolean extra) {
 last_extra=extra;
 rider_attempts++;
 CHECK(encounter==0x10003&&squad==1&&!major&&!initial,"queued rider lost native encounter binding");
 CHECK(location->initial_state==3&&location->default_state==4&&location->cluster_index==NONE&&
  location->command_list_index==NONE&&location->actor_variant_index==NONE&&location->noncombat_sequence_id==NONE,"queued rider lost native placement defaults");
 if(allocation_failed)return NONE;
 CHECK(rider_successes<4,"queued rider duplicated after release");
 rider_offsets[rider_successes]=(short)location->position.x;rider_variants[rider_successes]=variant;
 return rider_successes++;
}
static void encounter_update_status(long encounter) {(void)encounter;rider_statuses++;}
#define ACTOR_VARIANT_DEFINITION_TAG 51
struct tag_iterator {long tag;};
static void tag_iterator_new(struct tag_iterator *it,long group){CHECK(group==51,"wrong tag group");it->tag=5;}
static long tag_iterator_next(struct tag_iterator *it){return it->tag<=6?it->tag++:NONE;}
static boolean encounter_try_and_get(long index){return index==0x10003;}
static int waiting_scans,waiting_attempts,waiting_ready,waiting_dead;
static boolean encounter_extra_squad_alive(long e,short s){
 CHECK(e==0x10003&&s==1,"wrong squad");waiting_scans++;return !waiting_dead;
}
static boolean encounter_retry_extra(long e,short s,short n){
 CHECK(e==0x10003&&s==1&&n==1+waiting_attempts%2,"queue order");waiting_attempts++;return waiting_ready;
}
static struct {long encounter_index;} coop_spread;
static struct unit_datum *unit_get(long index);
#include "rider_release.inc"

static long reset(void) {
 int i;long index;
 memset(objects,0,sizeof(objects));memset(identifiers,0,sizeof(identifiers));memset(&game,0,sizeof(game));
 memset(definitions,0,sizeof(definitions));
 for(i=0;i<8;i++){definitions[i].type=i;definitions[i].object.physics.index=0;definitions[i].object.bounding_radius=1;}
 enabled=coop=floor_present=1;connection=2;percent=50;multiplier=2;mode="per_player";blocked=sphere_blocked=allocation_failed=nearby=0;
 placement_overlap=NONE;headers.actual_count=1;global_structure_bsp_index=0;now=new_count=0;for(i=0;i<5;i++)game.players[i]=1;
 physics.mass_points.count=1;physics.mass_points.address=&mass_point;mass_point.radius=.2f;
 index=make(0,1);make(9,1);coop_vehicles_new_game();coop_vehicles_register(index,&sources[0]);return index;
}
static void settle(void) {int i;for(i=0;i<VEHICLE_SETTLE_TICKS;i++)coop_vehicles_update();}
static void drive(long index,float metres) {
 struct test_object *v=get(index);long driver=make(1,0);
 player.unit_index=driver;objects[1].unit.player_index=0;objects[1].object.parent_object_index=index;
 v->unit.driver_object_index=driver;coop_vehicles_update();v->object.position.x+=metres/3.048f;v->object.bounding_sphere_center.x+=metres/3.048f;coop_vehicles_update();
}
static void counts(void) {
 int p,x,m;reset();
 for(p=1;p<=128;p++)for(x=25;x<=200;x+=25)
  CHECK(vehicles_extra_count(p,x,0)==((p-1)*x*2)/300,"players %d percentage %d",p,x);
 CHECK(vehicles_extra_count(3,50,0)==0&&vehicles_extra_count(4,50,0)==1&&vehicles_extra_count(5,50,0)==1,"round down per vehicle");
 for(m=2;m<=32;m*=2)for(p=1;p<=128;p++)
  CHECK(vehicles_extra_count(p,50,m)==((m-1)*2)/3,"static vehicle count depends on players");
 mode="multiplier";multiplier=4;coop_vehicles_new_game();
 CHECK(vehicles_multiplier==4&&vehicles_enabled,"static config");
 mode="invalid";coop_vehicles_new_game();CHECK(!vehicles_enabled,"unknown mode enabled");
}
static void authority(void) {
 long index=reset();connection=1;coop_vehicles_new_game();coop_vehicles_register(index,&sources[0]);CHECK(!coop_vehicle_homes.count,"client registered");
 connection=2;enabled=0;coop_vehicles_new_game();coop_vehicles_register(index,&sources[0]);CHECK(!coop_vehicle_homes.count,"disabled registered");
 enabled=1;coop=0;coop_vehicles_new_game();coop_vehicles_register(index,&sources[0]);CHECK(!coop_vehicle_homes.count,"non-coop registered");
 coop=1;coop_vehicles_new_game();coop_vehicles_register(make(2,3),&sources[0]);coop_vehicles_register(make(3,6),&sources[1]);CHECK(!coop_vehicle_homes.count,"dropship/turret registered");
}
static void driving(void) {
 long index;int i;
 float radii[]={.2f,.7f,2.f,8.f};
 for(i=0;i<4;i++){
  float threshold=2*radii[i]*1.15f;
  index=reset();get(index)->object.bounding_sphere_radius=radii[i];settle();
  /* An offset model origin must not affect sphere separation. */
  get(index)->object.position.x=100;get(index)->object.bounding_sphere_center.x=100;coop_vehicles_update();CHECK(!new_count,"unoccupied movement copied");
  get(index)->object.position.x=0;get(index)->object.bounding_sphere_center.x=0;
  drive(index,(threshold-.01f)*3.048f);CHECK(!new_count,"before buffered clearance radius %f",radii[i]);
  get(index)->object.bounding_sphere_center.x=threshold+.01f;
  coop_vehicles_update();CHECK(new_count==1,"after buffered clearance radius %f",radii[i]);
 }
 reset();settle();identifiers[0]+=0x10000;coop_vehicles_update();CHECK(!new_count,"reused slot accepted");
}
static void delivery(void) {
 long index=reset();get(index)->object.parent_object_index=9;get(index)->object.position.z=100;settle();CHECK(!coop_vehicle_homes.homes[0].anchored,"cargo anchored");
 get(index)->object.parent_object_index=NONE;get(index)->object.position.z=.5f;floor_present=0;settle();CHECK(!coop_vehicle_homes.homes[0].anchored,"airborne anchored");
 floor_present=1;get(index)->vehicle.airborne_ticks=10;settle();CHECK(!coop_vehicle_homes.homes[0].anchored,"no ground contact");
 get(index)->vehicle.airborne_ticks=0;settle();CHECK(coop_vehicle_homes.homes[0].anchored&&coop_vehicle_homes.homes[0].placement.position.z==.5f,"unloaded anchor");
 drive(index,11);CHECK(new_count==1&&get(last_copy)->object.position.z==.5f,"copy not on ground pad");
}
static void chain(void) {
 long index=reset();game.players[5]=game.players[6]=game.players[7]=game.players[8]=1;settle();drive(index,11);CHECK(new_count==1,"first copy");
 drive(last_copy,11);CHECK(new_count==2,"second copy");drive(last_copy,11);CHECK(new_count==2,"budget amplified");
 index=reset();mode="multiplier";multiplier=4;coop_vehicles_new_game();coop_vehicles_register(index,&sources[0]);
 memset(&game,0,sizeof(game));game.players[0]=1;settle();
 drive(index,11);drive(last_copy,11);CHECK(new_count==2,"two-thirds static copies missing");
 drive(last_copy,11);CHECK(new_count==2,"static budget amplified");
}
static void blocked_test(void) {
 long index=reset();settle();blocked=1;drive(index,11);CHECK(!new_count,"occupied pad");
 blocked=0;sphere_blocked=1;coop_vehicles_update();CHECK(!new_count,"wall");
 sphere_blocked=0;global_structure_bsp_index=1;coop_vehicles_update();CHECK(!new_count,"wrong BSP");
 global_structure_bsp_index=0;headers.actual_count=MAXIMUM_OBJECTS_PER_MAP-512;coop_vehicles_update();CHECK(!new_count,"capacity");
 headers.actual_count=1;allocation_failed=1;coop_vehicles_update();CHECK(!new_count&&!coop_vehicle_homes.homes[0].copies,"failed allocation consumed budget");
 allocation_failed=0;nearby=1;coop_vehicles_update();CHECK(new_count==1,"unblocked pad never retried");
}
static void checkpoint(void) {
 long index=reset();settle();now=102;coop_vehicles_checkpoint_saved();drive(index,11);CHECK(coop_vehicle_homes.homes[0].copies==1,"copy");
 coop_vehicles_after_load();CHECK(!coop_vehicle_homes.homes[0].copies&&coop_vehicle_homes.homes[0].current==index,"budget not restored");
 coop_vehicle_homes.homes[0].copies=1;coop_vehicles_checkpoint_saved();coop_vehicle_homes.homes[0].copies=9;coop_vehicles_after_load();CHECK(coop_vehicle_homes.homes[0].copies==1,"consumed budget not restored");
 now=103;coop_vehicles_after_load();CHECK(!coop_vehicle_homes.count,"unrelated core retained handles");
}
static void host_continue(void) {
 struct scenario_object_datum reloaded[4]={{0}};
 struct scenario_object_palette_entry palette[1]={{{1}}};
 struct coop_saved_home row;
 byte storage[sizeof(struct coop_saved_homes)+2*sizeof(row)+2];
 byte *image=storage+1; /* the packet need not have native pointer alignment */
 long vehicle=reset(),size=(long)sizeof(storage)-2,copy;
 rider_scenario.vehicles=(struct tag_block){4,sources};
 rider_scenario.vehicle_palette=(struct tag_block){1,palette};
 rider_scenario.structure_bsp_references.count=2;
 now=102;
 get(vehicle)->object.variant_number=3;
 get(vehicle)->object.base_change_colors[0]=.25f;
 settle();drive(vehicle,11);copy=last_copy;
 coop_vehicles_register(make(2,1),&sources[3]); /* second vehicle still settling */
 CHECK(coop_vehicles_saved_homes(image,size,&rider_scenario)==NONE,"exported without a checkpoint");
 coop_vehicles_checkpoint_saved();
 memset(storage,0x5a,sizeof(storage));
 CHECK(coop_vehicles_saved_homes(image,size-1,&rider_scenario)==NONE&&image[0]==0x5a,"short export wrote data");
 CHECK(coop_vehicles_saved_homes(image,size,&rider_scenario)==size,"host vehicle export failed");
 CHECK(coop_vehicles_saved_homes_valid(image,size,&rider_scenario,now),"valid vehicle data rejected");
 CHECK(!coop_vehicles_saved_homes_valid(image,size,&rider_scenario,now+1),"accepted homes from another tick");
 CHECK(!coop_vehicles_saved_homes_valid(image,size-1,&rider_scenario,now),"accepted truncated data");
 CHECK(coop_vehicles_saved_homes_valid(NULL,0,&rider_scenario,now),"refused absent table");
 CHECK(saved_valid&&saved_tick==now&&saved_vehicles.count==2,"validation mutated checkpoint");
 CHECK(storage[0]==0x5a&&storage[size+1]==0x5a,"vehicle export exceeded bounds");
 rider_scenario.vehicles.address=reloaded;
 coop_vehicles_new_game();
 coop_vehicles_saved_homes_load(image,size,&rider_scenario);
 CHECK(!coop_vehicle_homes.count,"homes published before the image's tick was restored");
 coop_vehicles_after_load();
 CHECK(coop_vehicle_homes.count==2&&coop_vehicle_homes.homes[0].source==&reloaded[0]&&
       coop_vehicle_homes.homes[1].source==&reloaded[3],"host homes did not rebind to loaded scenario");
 CHECK(coop_vehicle_homes.homes[0].current==copy&&coop_vehicle_homes.homes[0].anchored&&
       !coop_vehicle_homes.homes[1].anchored&&coop_vehicle_homes.homes[0].placement.variant_number==3&&
       coop_vehicle_homes.homes[0].placement.change_colors[0]==.25f,"lost placement, handle or delivery state");
 drive(copy,11);
 CHECK(new_count==1&&coop_vehicle_homes.homes[0].copies==1,"rehosting replenished spent copies");
 now++;
 coop_vehicles_after_load();CHECK(!coop_vehicle_homes.count,"loaded homes from a different tick");
 now--;
 coop_vehicles_saved_homes_load(NULL,0,&rider_scenario);
 coop_vehicles_after_load();CHECK(!coop_vehicle_homes.count,"missing table reused old homes");
 coop_vehicles_saved_homes_load(image,size-1,&rider_scenario);CHECK(!saved_valid,"accepted short table");
 coop_vehicles_saved_homes_load(image,size+1,&rider_scenario);CHECK(!saved_valid,"accepted trailing data");
 connection=1;
 coop_vehicles_saved_homes_load(image,size,&rider_scenario);CHECK(!saved_valid,"guest accepted host homes");
 connection=2;
 palette[0].reference.index=4;
 coop_vehicles_saved_homes_load(image,size,&rider_scenario);CHECK(!saved_valid,"accepted another palette");
 palette[0].reference.index=1;
 memcpy(&row,image+sizeof(struct coop_saved_homes)+sizeof(row),sizeof(row));
 row.row=4;
 memcpy(image+sizeof(struct coop_saved_homes)+sizeof(row),&row,sizeof(row));
 coop_vehicles_saved_homes_load(image,size,&rider_scenario);
 coop_vehicles_after_load();CHECK(!saved_valid&&!coop_vehicle_homes.count,"accepted a partial or foreign set of homes");
 row.row=0;
 memcpy(image+sizeof(struct coop_saved_homes)+sizeof(row),&row,sizeof(row));
 CHECK(!coop_vehicles_saved_homes_valid(image,size,&rider_scenario,102),"accepted duplicate vehicle row in preflight");
 coop_vehicles_saved_homes_load(image,size,&rider_scenario);CHECK(!saved_valid,"accepted duplicate vehicle row");
 row.row=3;row.current=copy;
 memcpy(image+sizeof(struct coop_saved_homes)+sizeof(row),&row,sizeof(row));
 CHECK(!coop_vehicles_saved_homes_valid(image,size,&rider_scenario,102),"one car received two replacement budgets");
 coop_vehicles_saved_homes_load(image,size,&rider_scenario);CHECK(!saved_valid,"loaded two homes for one vehicle");
 row.current=copy+0x10000;
 memcpy(image+sizeof(struct coop_saved_homes)+sizeof(row),&row,sizeof(row));
 CHECK(coop_vehicles_saved_homes_valid(image,size,&rider_scenario,102),"a reused slot with a new salt is distinct");
}
static void recreated(void) {
 long index=reset();settle();drive(index,11);coop_vehicles_register(make(2,1),&sources[0]);CHECK(coop_vehicle_homes.count==1&&coop_vehicle_homes.homes[0].copies==1,"script recreation reset budget");
 identifiers[last_copy&65535]=0;coop_vehicles_register(make(3,1),&sources[0]);CHECK(coop_vehicle_homes.count==1&&coop_vehicle_homes.homes[0].copies==1,"destroyed copy reset budget");
}
static void rider_release(char const *name) {
 long ship=reset(),other;short i;
 memset(&coop_enemies,0,sizeof(coop_enemies));rider_attempts=rider_successes=rider_statuses=0;
 rider_scenario.ai_encounters.address=rider_encounters;rider_scenario.ai_encounters.count=4;
 rider_encounters[3].squads.address=rider_squads;rider_encounters[3].squads.count=2;
 rider_squads[1].default_state=4;rider_squads[1].initial_state=3;
 coop_enemies.vehicle_count=1;coop_enemies.vehicles[0].vehicle_index=ship;
 coop_enemies.vehicles[0].seated_count=1;coop_enemies.vehicles[0].seated_unit_indices[0]=make(2,0);
 coop_enemies.rider_count=2;
 for(i=0;i<2;i++) {coop_enemies.riders[i].vehicle_index=ship;coop_enemies.riders[i].encounter_index=0x10003;
  coop_enemies.riders[i].squad_index=1;coop_enemies.riders[i].variant_definition_index=5+i;}
 if(!strcmp(name,"riders-reboard")) {
  long buf[RIDER_PROFILE_WORDS],len;
  struct coop_riding_vehicle *v=&coop_enemies.vehicles[0];
  long rider=v->seated_unit_indices[0];
  connection=2;coop_enemies_set_battles(2);
  get(rider)->object.parent_object_index=ship;
  get(rider)->unit.parent_seat_index=3;
  coop_enemies_rider_seated(ship,rider);
  CHECK(v->seated_count==1&&v->seat_indices[0]==3,"reboard duplicated passenger or kept old seat");
  other=make(3,0);get(other)->object.parent_object_index=ship;
  get(other)->unit.parent_seat_index=4;
  coop_enemies_rider_seated(ship,other);
  CHECK(v->seated_count==2,"lost second passenger");
  coop_enemies_checkpoint_saved();
  len=coop_enemies_profile_write(buf,sizeof(buf),now);
  CHECK(len>0&&coop_enemies_profile_read(buf,len,now,TRUE)==len,"reboard save failed");
  coop_enemies_restore_riders(NONE);
  CHECK(v->seated_count==2&&v->seated_unit_indices[0]==rider&&v->seat_indices[0]==3&&
        v->seated_unit_indices[1]==other&&v->seat_indices[1]==4,"wrong resumed seating");
  /* Older saves appended the boarding event without removing the old seat. */
  v->seated_count=3;v->seated_unit_indices[2]=rider;v->seat_indices[2]=5;
  coop_enemies_checkpoint_saved();
  len=coop_enemies_profile_write(buf,sizeof(buf),now);
  CHECK(len>0&&coop_enemies_profile_read(buf,len,now,FALSE)==len,"legacy profile preview");
  CHECK(v->seated_count==3,"preview altered live seats");
  buf[9]=-2;
  CHECK(coop_enemies_profile_read(buf,len,now,FALSE)==NONE,"invalid superseded seat accepted");
  buf[9]=3;
  CHECK(coop_enemies_profile_read(buf,len,now,TRUE)==len,"legacy profile restore");
  coop_enemies_restore_riders(NONE);
  CHECK(v->seated_count==2&&v->seated_unit_indices[0]==other&&v->seat_indices[0]==4&&
        v->seated_unit_indices[1]==rider&&v->seat_indices[1]==5,"stale seat survived legacy restore");
  CHECK(coop_enemies.rider_count==2&&coop_enemies.riders[1].variant_definition_index==6,
        "roster repair shifted queued passengers");
  return;
 }
 if(!strcmp(name,"riders-waiting")) {
  const int limit=MAXIMUM_ACTORS-COOP_ENEMIES_LEVEL_ACTORS;
  long buf[RIDER_PROFILE_WORDS],len;
  memset(&coop_enemies,0,sizeof(coop_enemies));coop_enemies_set_battles(3);
  fixture_actors.actual_count=limit-2;
  CHECK(coop_enemies_extra_count(0,4)==2,"missing slots before queuing extras");
  coop_enemies_wait_for_bsp(0x10003,1,1);coop_enemies_wait_for_bsp(0x10003,1,2);
  CHECK(!coop_enemies_extra_count(0,4),"waiting actors overbooked reserve");
  /* Queued extras own those two slots. Only live level actors filling them
   * before the next retry should prevent the queue consuming them. */
  fixture_actors.actual_count=limit;
  now=15;coop_enemies_update();CHECK(!waiting_attempts&&coop_enemies.waiting_count==2,"reserve breached");
  fixture_actors.actual_count=limit-2;now++;coop_enemies_update();CHECK(!waiting_attempts,"retried every tick");
  now=30;coop_enemies_update();CHECK(waiting_attempts==2&&waiting_scans==2,"repeated squad scans");
  coop_enemies_checkpoint_saved();len=coop_enemies_profile_write(buf,sizeof(buf),now);
  CHECK(len==7*sizeof(long),"waiting-only checkpoint lost");
  buf[4]=0;CHECK(coop_enemies_profile_read(buf,len,now,FALSE)==NONE,"zero spawn ordinal accepted");buf[4]=0x10001;
  coop_enemies.waiting_count=0;
  CHECK(coop_enemies_profile_read(buf,len,now,TRUE)==len,"waiting profile rejected");
  coop_enemies_restore_riders(NONE);CHECK(coop_enemies.waiting_count==2,"waiting queue not restored");
  waiting_ready=1;now=45;connection=1;coop_enemies_update();CHECK(waiting_attempts==2,"guest placed extras");
  connection=2;coop_enemies_update();now=60;coop_enemies_update();
  CHECK(waiting_attempts==4&&!coop_enemies.waiting_count&&rider_statuses==1,"lost or duplicated releases");
  coop_enemies_restore_riders(30);waiting_dead=1;coop_enemies_update();
  CHECK(!coop_enemies.waiting_count&&waiting_attempts==4,"revived cleared squad");return;
 }
 if(!strcmp(name,"riders-scaling")) {
  connection=0;rider_scenario.type=_scenario_type_solo;
  coop_enemies_set_battles(1);CHECK(coop_enemies_scale()==1,"default service");
  scripted=1;coop_enemies_set_battles(3);CHECK(coop_enemies_scale()==1,"scripted service");
  script_checks=0;
  CHECK(!coop_enemies_on()&&!script_checks,"authored round lost control after service");
  scripted=0;coop_enemies_set_battles(3);CHECK(coop_enemies_scale()==3,"local service");
  script_checks=0;
  for(int i=0;i<64;i++)CHECK(coop_enemies_on(),"active campaign lost scaling");
  CHECK(!script_checks,"repeated script search after campaign service initialized");
  difficulty=3;CHECK(coop_enemies_scale()==2,"Legendary service");
  connection=1;CHECK(coop_enemies_scale()==1,"client service");
  connection=2;CHECK(coop_enemies_scale()==3,"host service");
  coop_enemies.mode=_coop_enemies_per_player;coop_enemies.percent=25;
  rider_players=1;CHECK(coop_enemies_scale()==1,"single host");
  rider_players=2;CHECK(coop_enemies_scale()==2,"fractional service");
  rider_players=6;CHECK(coop_enemies_scale()==3,"six player service");
  rider_players=128;CHECK(coop_enemies_scale()==8,"growth cap");
  rider_players=2;connection=0;difficulty=0;
  coop_enemies_set_battles(4);CHECK(!coop_enemies_extra_count(0,5),"unknown setting multiplied squad");
  coop_enemies_set_battles(2);CHECK(coop_enemies_extra_count(0,5)==5,"2x did not double");
  difficulty=3;CHECK(coop_enemies_extra_count(0,5)==3,"Legendary did not round up");
  coop_enemies_set_battles(3);CHECK(coop_enemies_extra_count(0,5)==5,"Legendary 3x");
  connection=2;CHECK(coop_enemies_extra_count(0,5)==10,"online host got local difficulty rule");
  connection=1;CHECK(!coop_enemies_extra_count(0,5),"client placed extra actors");
  connection=0;difficulty=0;team.team_index=0;CHECK(!coop_enemies_extra_count(0,5),"allies scaled");
  team.team_index=1;scripted=1;CHECK(!coop_enemies_extra_count(0,5),"authored FF scaled");
  scripted=0;extraction=1;CHECK(!coop_enemies_extra_count(0,5),"Extraction scaled");
  extraction=0;other_game=1;CHECK(!coop_enemies_extra_count(0,5),"Stubbs scaled");
  other_game=0;other_engine=1;CHECK(!coop_enemies_extra_count(0,5),"competitive mode scaled");
  other_engine=0;fixture_actors.actual_count=255;CHECK(coop_enemies_extra_count(0,5)==1,"actor reserve breached");
  return;
 }
 if(!strcmp(name,"riders-local")) {
  long header[7]={0},buf[RIDER_PROFILE_WORDS];
  connection=0;rider_scenario.type=_scenario_type_solo;now=30;
  coop_enemies_set_battles(3);coop_enemies_update();now++;
  CHECK(!coop_enemies_local_checkpoint(header,NULL,0,FALSE),"lost passengers on short save");
  coop_enemies.riders[0].squad_index=2;
  CHECK(!coop_enemies_local_checkpoint(header,buf,sizeof(buf),FALSE),"invalid passenger saved");
  coop_enemies.riders[0].squad_index=1;
  CHECK(coop_enemies_local_checkpoint(header,buf,sizeof(buf),FALSE),"local save failed");
  memset(&coop_enemies,0,sizeof(coop_enemies));
  coop_spread.encounter_index=42;
  CHECK(coop_enemies_local_checkpoint(header,buf,sizeof(buf),TRUE)&&coop_spread.encounter_index==NONE&&coop_enemies.multiplier==3&&
        coop_enemies.rider_count==1,"local restore lost settings or passengers");
  now+=RIDER_RELEASE_TICKS-1;coop_enemies_update();
  CHECK(rider_successes==2&&rider_variants[1]==6,"local resumed passenger missing");
  buf[0]++;CHECK(!coop_enemies_local_checkpoint(header,buf,sizeof(buf),TRUE)&&
                  !coop_enemies.rider_count&&coop_enemies.mode==_coop_enemies_none,"corrupt queue accepted");
  header[0]=0;coop_enemies_set_battles(3);
  CHECK(coop_enemies_local_checkpoint(header,NULL,0,TRUE)&&coop_enemies.mode==_coop_enemies_none,"legacy save inherited setting");
  coop_enemies_set_battles(2);
  CHECK(coop_enemies_local_checkpoint(header,NULL,0,FALSE)&&coop_enemies_local_checkpoint(header,NULL,0,TRUE)&&
        coop_enemies.multiplier==2,"empty queue required extra storage");return;
 }
 if(!strcmp(name,"riders-capacity")) {
  long buf[RIDER_PROFILE_WORDS+1],len;short j;
  coop_enemies.vehicle_count=MAXIMUM_RIDING_VEHICLES;
  coop_enemies.rider_count=MAXIMUM_KEPT_RIDERS;
  for(i=0;i<MAXIMUM_RIDING_VEHICLES;i++) {
   struct coop_riding_vehicle *v=&coop_enemies.vehicles[i];
   v->vehicle_index=0x10000+i;v->seated_count=MAXIMUM_SEATED_RIDERS;
   for(j=0;j<MAXIMUM_SEATED_RIDERS;j++) {
    v->seated_unit_indices[j]=0x10100+i*MAXIMUM_SEATED_RIDERS+j;v->seat_indices[j]=j;
   }
  }
  for(i=0;i<MAXIMUM_KEPT_RIDERS;i++) {
   coop_enemies.riders[i]=coop_enemies.riders[0];
   coop_enemies.riders[i].vehicle_index=coop_enemies.vehicles[i%MAXIMUM_RIDING_VEHICLES].vehicle_index;
  }
  for(i=0;i<MAXIMUM_WAITING_EXTRAS;i++)coop_enemies_wait_for_bsp(0x10003,1,(short)(i+1));
  coop_enemies_checkpoint_saved();buf[RIDER_PROFILE_WORDS]=123;
  len=coop_enemies_profile_write(buf,sizeof(buf),now);
  CHECK(len==RIDER_PROFILE_WORDS*sizeof(long)&&buf[RIDER_PROFILE_WORDS]==123,"full queue overran homes");
  CHECK(coop_enemies_profile_read(buf,sizeof(buf),now,FALSE)==len,"full queue consumed trailing home data");
  buf[1]++;CHECK(coop_enemies_profile_read(buf,len,now,FALSE)==NONE,"oversize vehicle table");
  buf[1]--;buf[2]++;CHECK(coop_enemies_profile_read(buf,len,now,FALSE)==NONE,"oversize rider table");return;
 }
 if(!strcmp(name,"riders-profile")) {
  long buf[RIDER_PROFILE_WORDS],len,bad;
  coop_enemies.riders[1].extra=TRUE;
  now=40;coop_enemies_update();now++;
  CHECK(!last_extra,"authored rider treated as an extra");
  coop_enemies_checkpoint_saved();
  len=coop_enemies_profile_write(buf,sizeof(buf),now);
  CHECK(len==14*sizeof(long)&&buf[6]==RIDER_RELEASE_TICKS-1,"wrong profile rows or delay");
  CHECK(coop_enemies_profile_write(buf,len-1,now)==NONE,"short export accepted");
  memset(&coop_enemies,0,sizeof(coop_enemies));saved_rider_tick=NONE;
  for(bad=0;bad<len;bad++)CHECK(coop_enemies_profile_read(buf,bad,now,FALSE)==NONE,"truncated passengers");
  CHECK(coop_enemies_profile_read(buf,len,now,FALSE)==len&&saved_rider_tick==NONE,"preflight mutated session");
  buf[0]++;CHECK(coop_enemies_profile_read(buf,len+sizeof(long),now,FALSE)==NONE,"consumed vehicle homes");buf[0]--;
  buf[11]=9;CHECK(coop_enemies_profile_read(buf,len,now,FALSE)==NONE,"wrong tag group");buf[11]=6;
  buf[13]=2;CHECK(coop_enemies_profile_read(buf,len,now,FALSE)==NONE,"bad squad");buf[13]=0x8001;
  buf[12]=0x20003;CHECK(coop_enemies_profile_read(buf,len,now,TRUE)==NONE,"stale encounter");buf[12]=0x10003;
  connection=1;CHECK(coop_enemies_profile_read(buf,len,now,TRUE)==NONE,"guest imported host queue");connection=2;
  CHECK(coop_enemies_profile_read(buf,len,now,TRUE)==len,"profile import failed");
  coop_enemies_restore_riders(NONE);coop_enemies_update();
  CHECK(rider_successes==1&&coop_enemies.rider_count==1,"immediate release on Continue");
  now+=RIDER_RELEASE_TICKS-1;coop_enemies_update();
  CHECK(rider_successes==2&&rider_variants[1]==6&&rider_offsets[1]==1&&last_extra,"wrong resumed passenger or extra status");
  coop_enemies_restore_riders(NONE);CHECK(!coop_enemies.rider_count,"profile consumed twice");return;
 }
 if(!strcmp(name,"riders-checkpoint")) {
  now=80;coop_enemies_update();
  CHECK(rider_successes==1&&rider_variants[0]==5,"first rider did not exit");
  now++;coop_enemies_checkpoint_saved();
  for(i=1;i<=2;i++) {
   now=100*i;memset(&coop_enemies,0,sizeof(coop_enemies));
   coop_enemies.percent=150;coop_enemies_restore_riders(81);
   CHECK(coop_enemies.percent==150,"revert replaced host rules");
   now+=RIDER_RELEASE_TICKS-2;coop_enemies_update();
   CHECK(rider_successes==i&&coop_enemies.rider_count==1,"revert lost rider or released too early");
   now++;coop_enemies_update();
   CHECK(rider_successes==i+1&&rider_offsets[i]==1&&rider_variants[i]==6&&!coop_enemies.rider_count,
         "repeated revert changed release phase, position or passenger");
  }
  return;
 }
 if(!strcmp(name,"riders-discard")) {
  now=40;coop_enemies_checkpoint_saved();
  coop_enemies_restore_riders(39);CHECK(!coop_enemies.rider_count,"unrelated save inherited queue");
  connection=1;coop_enemies_restore_riders(40);CHECK(!coop_enemies.rider_count,"client restored host queue");
  connection=2;coop_enemies_restore_riders(40);CHECK(coop_enemies.rider_count==2,"lost seated queue");
  firefight.enabled=1;coop_enemies_restore_riders(40);CHECK(!coop_enemies.rider_count,"wave inherited campaign queue");
  firefight.enabled=0;coop_enemies_checkpoint_saved();coop_enemies_restore_riders(40);
  CHECK(!coop_enemies.vehicle_count&&!coop_enemies.rider_count,"empty replacement revived old queue");
  return;
 }
 if(!strcmp(name,"riders-seated")) {
  objects[2].object.parent_object_index=ship;coop_enemies_update();CHECK(!rider_attempts,"released before any passenger disembarked");
  objects[2].object.parent_object_index=NONE;objects[2].object.damage_flags=FLAG(_object_dead_bit);
  coop_enemies_update();CHECK(!rider_attempts,"dead seated rider started a release");
  objects[2].object.damage_flags=0;coop_enemies_update();CHECK(rider_successes==1,"living disembarkation did not release reinforcement");return;
 }
 if(!strcmp(name,"riders-authority")) {
  connection=1;coop_enemies_update();connection=2;coop=0;coop_enemies_update();
  CHECK(!rider_attempts&&coop_enemies.rider_count==2,"non-host changed queued reinforcements");return;
 }
 if(!strcmp(name,"riders-recycled")) {
  identifiers[0]+=0x10000;coop_enemies_update();
  CHECK(!rider_attempts&&!coop_enemies.rider_count&&!coop_enemies.vehicle_count,"recycled craft inherited its old riders");return;
 }
 if(!strcmp(name,"riders-destroyed")) {
  other=make(3,1);coop_enemies.vehicles[1]=coop_enemies.vehicles[0];coop_enemies.vehicles[1].vehicle_index=other;
  coop_enemies.vehicle_count=2;coop_enemies.riders[1].vehicle_index=other;
  objects[0].object.damage_flags=FLAG(_object_dead_bit);allocation_failed=1;coop_enemies_update();
  CHECK(coop_enemies.rider_count==1&&coop_enemies.riders[0].vehicle_index==other&&coop_enemies.vehicle_count==1,"destroyed craft consumed another craft's queued rider");
  allocation_failed=0;now=RIDER_RELEASE_TICKS;coop_enemies_update();CHECK(rider_successes==1&&!coop_enemies.rider_count,"surviving craft lost its reinforcement");return;
 }
 allocation_failed=1;
 for(now=0;now<3*RIDER_RELEASE_TICKS;now++)coop_enemies_update();
 CHECK(rider_attempts==3&&!rider_successes&&coop_enemies.rider_count==2&&!coop_enemies.vehicles[0].released_count,"native allocation failure lost a queued passenger or release position");
 allocation_failed=0;coop_enemies_update();
 CHECK(rider_successes==1&&coop_enemies.rider_count==1&&coop_enemies.vehicles[0].released_count==1,"available native capacity did not release one passenger");
 coop_enemies_update();CHECK(rider_successes==1,"retry bypassed the bounded release interval");
 now+=RIDER_RELEASE_TICKS;coop_enemies_update();
 CHECK(rider_successes==2&&!coop_enemies.rider_count&&rider_variants[0]==5&&rider_variants[1]==6&&rider_offsets[0]==0&&rider_offsets[1]==1,"retry duplicated, changed or skipped an authored reinforcement");
 now+=RIDER_RELEASE_TICKS;coop_enemies_update();CHECK(rider_successes==2&&!coop_enemies.vehicle_count,"completed release did not retire its craft");
}
/* The existing native unsteered path, with object IO/rotation as boundaries. */
#define MAXIMUM_TRACKED_OBJECTS 1024
#define _network_vehicle_write_state 0
#define _network_vehicle_write_carry 1
static boolean path_cinematic;
static long path_vehicle;
struct object_iterator {long index;boolean done;};
static void object_iterator_new(struct object_iterator *it,unsigned long mask,long flags) {it->done=FALSE;}
static struct test_object *object_iterator_next(struct object_iterator *it)
{if(it->done)return NULL;it->done=TRUE;it->index=path_vehicle;return get(path_vehicle);}
static boolean cinematic_in_progress(void) {return path_cinematic;}
static boolean distributed_vehicle_unsteered(long index) {return get(index)->unit.driver_object_index==NONE;}
static void object_set_position(long index,real_point3d const *p,real_vector3d const *f,real_vector3d const *u)
{
 struct test_object *object=get(index);
 if(p)object->object.position=*p;
 if(f)object->object.forward=*f;
 if(u)object->object.up=*u;
}
static void network_objects_vehicle_written(long i,real_point3d const *p,real_vector3d const *f,real_vector3d const *u,short kind) {}
static boolean distributed_transform_valid(real_point3d const *p,real_vector3d const *f,real_vector3d const *u,
 real_vector3d const *v,real_vector3d const *a,real_vector3d *vf,real_vector3d *vu)
{*vf=*f;*vu=*u;return isfinite(p->x)&&isfinite(p->y)&&isfinite(p->z);}
static void unsteered_blend_facing(real_vector3d const *f0,real_vector3d const *u0,real_vector3d const *f1,
 real_vector3d const *u1,real t,real_vector3d *f,real_vector3d *u) {*f=*f1;*u=*u1;}
#include "path.inc"

#define TICKS_PER_SECOND 30
enum {_scenario_type_multiplayer=1, MAXIMUM_STRUCTURE_BSPS_PER_SCENARIO=16};
struct structure_bsp {short index;};
static struct structure_bsp respawn_bsp[2]={{0},{1}};
static struct {short vehicle_respawn_time;} respawn_options={1};
static boolean respawn_mcc;
static short game_engine_vehicle_home_count=NONE;
static boolean game_engine_vehicle_homes_scanned;
static boolean mcc_cache_tags_loaded(void) {return respawn_mcc;}
static short global_structure_bsp_index_get(void) {return global_structure_bsp_index;}
static struct structure_bsp *global_structure_bsp_get(void)
{return &respawn_bsp[global_structure_bsp_index];}
static unsigned long occupied_vehicle_bsps;
static short forced_pad_bsp=NONE;
static boolean scenario_structure_bsp_contains_placement(struct structure_bsp const *bsp,real_point3d const *point)
{
 CHECK(bsp->index==global_structure_bsp_index || TEST_FLAG(occupied_vehicle_bsps,bsp->index),"used the wrong BSP to bind the home");
 return point->x<=20 && (forced_pad_bsp==NONE || bsp->index==forced_pad_bsp);
}
#define game_variant_options_get() (&respawn_options)
static void object_get_orientation(long object,real_vector3d *forward,real_vector3d *up)
{*forward=get(object)->object.forward;*up=get(object)->object.up;}
static long object_index_from_name_index(short name)
{
 for (int slot=0;slot<1024;slot++)
  if (identifiers[slot]&&objects[slot].object.name_index==name) return identifiers[slot];
 return NONE;
}
static void object_claim_scenario_name(long object,short name)
{
 if (get(object)&&name!=NONE&&object_index_from_name_index(name)==NONE)
  get(object)->object.name_index=name;
}
static real distance_squared3d(real_point3d const *p,real_point3d const *q)
{
 real dx=p->x-q->x,dy=p->y-q->y,dz=p->z-q->z;
 return dx*dx+dy*dy+dz*dz;
}
static long regional_vehicle=NONE;
static short regional_vehicle_bsp=NONE;
static short replacement_bsp=NONE;

static short object_get_regional_bsp(long index)
{
 return index==regional_vehicle ? regional_vehicle_bsp : NONE;
}
static boolean network_regional_independent_bsp_ready(void) {return occupied_vehicle_bsps!=0;}
static unsigned long players_occupied_regional_bsps(void) {return occupied_vehicle_bsps;}
static struct structure_bsp const *scenario_structure_bsp_try_and_get(short bsp)
{return VALID_INDEX(bsp,2)? &respawn_bsp[bsp]:NULL;}
static long object_new_in_bsp(struct object_placement_data const *placement,short bsp,struct structure_bsp const *structure)
{
 CHECK(structure->index==bsp,"vehicle requested the wrong regional structure");
 replacement_bsp=bsp;
 return object_new(placement);
}
short game_engine_object_recorded_bsp(long index,short type);
enum {GARBAGE_LIMIT_FREE_OBJECTS_TRIGGER=20};
static void platform_log(char const *format, ...) {(void)format;}
static struct tag_block *scenario_get_object_type_scenario_datums(struct scenario *scenario, short type, long *size)
{
 CHECK(type==_object_type_vehicle,"pool asked for non-vehicle placements");
 *size=sizeof(struct scenario_object_datum);
 return &scenario->vehicles;
}
static void *tag_block_get_element_with_size(struct tag_block *block, long row, long size)
{
 CHECK(VALID_INDEX(row,block->count),"pool chose an invalid vehicle row");
 return (char *)block->address+row*size;
}
static long object_new_from_scenario_in_bsp(struct scenario_object_datum *placement, struct tag_block *palette,
 short bsp, struct structure_bsp const *structure)
{
 struct object_placement_data data;
 (void)palette;
 object_placement_data_new(&data,0,NONE);
 data.position=placement->position;
 return object_new_in_bsp(&data,bsp,structure);
}
static short regional_encounter_living;
static short regional_encounter_attempts;
static short ai_scripting_living_count(long row)
{
 CHECK(row==0,"pool asked for a different encounter row");
 return regional_encounter_living;
}
static void ai_scripting_place(long row)
{
 CHECK(row==0,"pool placed a different encounter row");
 if (++regional_encounter_attempts > 1)
  regional_encounter_living=1;
}
#include "home_respawn.inc"

#define _object_mask_item (_object_mask_weapon | _object_mask_equipment)
#define _object_mask_device FLAG(_object_type_device)
#define _object_mask_sound_scenery FLAG(_object_type_sound_scenery)
#define _object_mask_biped FLAG(_object_type_biped)
#define item_get get
static boolean players_vehicle_has_living_rider(long vehicle) {return !game_engine_vehicle_empty(get(vehicle));}
static boolean item_region_allows_connection=TRUE;
static boolean object_connect_to_regional_bsp(long index, short bsp, struct structure_bsp const *structure)
{
 CHECK(index==regional_vehicle&&structure==&respawn_bsp[bsp],"drop connected through the wrong collision scene");
 if (!item_region_allows_connection)
  return FALSE;
 regional_vehicle_bsp=bsp;
 return TRUE;
}
static void object_park_regional_root(long index)
{
 CHECK(index==regional_vehicle&&get(index),"parked an unrelated root");
 get(index)->object.flags &= ~FLAG(_object_connected_to_map_bit);
 get(index)->object.location.cluster_index=NONE;
 regional_vehicle_bsp=NONE;
}
#include "regional_items.inc"

static void regional_drop_recovers(void)
{
 long weapon=regional_vehicle=make(1,0);
 struct item_datum *item=get(weapon);
 item->object.type=_object_type_weapon;
 item->object.location.cluster_index=0;
 item->item.last_owned_time=180;
 regional_vehicle_bsp=1;
 now=200;
 game_engine_record_regional_object(weapon,item,0);
 CHECK(game_engine_item_suspended(weapon),"global disconnect failed to suspend a ground drop");
 now=300;
 game_engine_record_regional_object(weapon,item,0);
 regional_vehicle_bsp=NONE;
 now=1200;
 CHECK(!game_engine_connect_regional_item(weapon,0,&respawn_bsp[0]),"neighboring BSP claimed the loose weapon");

 item_region_allows_connection=FALSE;
 CHECK(!game_engine_connect_regional_item(weapon,1,&respawn_bsp[1])&&game_engine_item_suspended(weapon)&&
       item->item.last_owned_time==180,"failed reconnect consumed the drop or its timer");
 item_region_allows_connection=TRUE;
 CHECK(game_engine_connect_regional_item(weapon,1,&respawn_bsp[1])&&get(weapon)==item&&
       !game_engine_item_suspended(weapon)&&item->item.last_owned_time==1180,
       "source region failed to restore the same weapon and active lifetime");
 CHECK(!game_engine_connect_regional_item(weapon,1,&respawn_bsp[1]),"restored the same drop twice");
}

static boolean game_engine_vehicle_parked(long index)
{
 short bsp=game_engine_vehicle_home_bsp(index);
 return bsp!=NONE && bsp!=global_structure_bsp_index;
}

static void untagged_vehicle_first_activation(void)
{
 struct scenario_object_datum placement={.position={10,0,0}};
 long vehicle=regional_vehicle=path_vehicle=make(1,0);
 get(vehicle)->object.type=_object_type_vehicle;
 get(vehicle)->object.position=placement.position;
 rider_scenario.type=_scenario_type_multiplayer;
 rider_scenario.structure_bsp_references.count=2;
 respawn_mcc=TRUE;
 forced_pad_bsp=1;
 connection=1;
 game_engine_register_regional_vehicle_home(vehicle,0,&placement);
 CHECK(game_engine_vehicle_home_count==NONE,"a client registered the unresolved pad");
 connection=2;
 game_engine_register_regional_vehicle_home(vehicle,0,&placement);
 CHECK(game_engine_vehicle_home_count==1 && game_engine_vehicle_home_bsp(vehicle)==NONE,
       "the authored pad was lost or assigned a BSP before native containment");
 CHECK(!game_engine_connect_regional_vehicle(vehicle,0,&respawn_bsp[0]),
       "the initial BSP incorrectly claimed a foreign pad");
 occupied_vehicle_bsps=FLAG(1);
 CHECK(game_engine_connect_regional_vehicle(vehicle,1,&respawn_bsp[1]),
       "the first activation could not bind the unmasked stock vehicle");
 CHECK(game_engine_vehicle_home_bsp(vehicle)==1 && regional_vehicle_bsp==1,
       "native containment did not retain the resolved home");
 game_engine_update_vehicle_respawn();
 CHECK(game_engine_vehicle_home_count==1,"the later scan duplicated the home");
}

static void compiled_regional_home(void)
{
 struct scenario_object_datum placement={.on_bsp_flags=2,.position={10,0,0}};
 long vehicle=path_vehicle=make(1,0);
 get(vehicle)->object.type=_object_type_vehicle;
 get(vehicle)->object.position.x=9.75f;
 rider_scenario.type=_scenario_type_multiplayer;
 rider_scenario.structure_bsp_references.count=2;
 connection=2;
 game_engine_register_regional_vehicle_home(vehicle,0,&placement);
 CHECK(game_engine_vehicle_home_count==NONE,"classic maps used regional ownership");
 respawn_mcc=TRUE;
 placement.on_bsp_flags=3;
 game_engine_register_regional_vehicle_home(vehicle,0,&placement);
 placement.on_bsp_flags=4;
 game_engine_register_regional_vehicle_home(vehicle,0,&placement);
 CHECK(game_engine_vehicle_home_count==NONE,"accepted ambiguous or out-of-range BSP flags");
 placement.on_bsp_flags=2;
 connection=1;
 game_engine_register_regional_vehicle_home(vehicle,0,&placement);
 CHECK(game_engine_vehicle_home_count==NONE,"client assigned an authoritative vehicle home");
 connection=2;
 game_engine_register_regional_vehicle_home(vehicle,0,&placement);
 CHECK(game_engine_vehicle_home_count==1 && game_engine_vehicle_parked(vehicle),
       "a compiled foreign home became active in overlapping foreground geometry");
 game_engine_update_vehicle_respawn();
 CHECK(game_engine_vehicle_home_count==1 && game_engine_vehicle_homes[0].structure_bsp_index==1 &&
       game_engine_vehicle_homes[0].position.x==10 && game_engine_vehicle_homes[0].idle_since==NONE,
       "the initial scan duplicated or remapped the authored home");
 global_structure_bsp_index=1;
 CHECK(!game_engine_vehicle_parked(vehicle) && game_engine_vehicle_home_bsp(vehicle)==1,
       "vehicle failed to wake or lost its home during arrival clearance");
}

static void extraction_vehicle_once(void)
{
 struct scenario_object_datum placement={.name_index=NONE,.on_bsp_flags=2,.position={10,0,0}};
 long stock=path_vehicle=make(1,0);
 long unpooled=make(2,0);
 long issued;
 rider_scenario.type=_scenario_type_multiplayer;
 rider_scenario.structure_bsp_references.count=2;
 rider_scenario.vehicles=(struct tag_block){1,&placement};
 respawn_mcc=TRUE;
 extraction_match_pools.valid=TRUE;
 extraction_match_pools.region_count=1;
 memset(extraction_match_pools.vehicle_bsp,-1,sizeof(extraction_match_pools.vehicle_bsp));
 memset(extraction_match_pools.vehicle_home,-1,sizeof(extraction_match_pools.vehicle_home));
 memset(extraction_match_pools.encounter_bsp,-1,sizeof(extraction_match_pools.encounter_bsp));
 extraction_match_pools.vehicle_bsp[0]=1;
 extraction_match_pools.vehicle_pooled[0]=TRUE;
 extraction_match_pools.encounter_bsp[0]=1;
 game_engine_register_regional_vehicle_home(stock,0,&placement);
 game_engine_register_regional_vehicle_home(unpooled,1,&placement);

 connection=1;
 occupied_vehicle_bsps=FLAG(1);
 game_engine_update_vehicle_respawn();
 CHECK(get(stock)&&!new_count,"guest changed the authoritative pool");

 connection=2;
 occupied_vehicle_bsps=0;
 game_engine_update_vehicle_respawn();
 CHECK(!get(stock)&&get(unpooled)&&!new_count,"pool removed unrelated stock or spawned before activation");
 CHECK(!regional_encounter_attempts,"encounter spawned before its region activated");

 occupied_vehicle_bsps=FLAG(1);
 game_engine_vehicle_home_count=MAXIMUM_VEHICLE_HOMES;
 game_engine_update_vehicle_respawn();
 CHECK(!new_count&&!extraction_match_pools.vehicle_issued[0],"spent a pick without an ownership slot");

 game_engine_vehicle_home_count=0;
 headers.actual_count=headers.maximum_count-GARBAGE_LIMIT_FREE_OBJECTS_TRIGGER;
 game_engine_update_vehicle_respawn();
 CHECK(!new_count&&!extraction_match_pools.vehicle_issued[0],"spent a pick needed for the combat object reserve");
 headers.actual_count=0;
 allocation_failed=TRUE;
 game_engine_update_vehicle_respawn();
 CHECK(!new_count&&!extraction_match_pools.vehicle_issued[0],"spent a pick after allocation failed");

 allocation_failed=FALSE;
 now+=TICKS_PER_SECOND;
 game_engine_update_vehicle_respawn();
 issued=game_engine_vehicle_homes[0].object_index;
 CHECK(regional_encounter_attempts==2&&extraction_match_pools.encounter_issued[0],
       "guest-only region did not retry native placement and issue its selected encounter");
 regional_encounter_living=0;
 CHECK(new_count==1&&get(issued)&&replacement_bsp==1&&game_engine_vehicle_homes[0].extraction_once,
       "pool did not bind its one vehicle to the guest's region");
 regional_vehicle=issued;
 regional_vehicle_bsp=1;
 get(issued)->object.type=_object_type_vehicle;
 get(issued)->object.location.cluster_index=0;
 get(issued)->object.flags |= FLAG(_object_connected_to_map_bit);
 get(issued)->object.damage_flags=FLAG(_object_dead_bit);
 CHECK(game_engine_extraction_keeps_vehicle_wreck(issued,get(issued)->object.vehicle_home_index),
       "issued wreck was eligible for death garbage collection");
 CHECK(!game_engine_extraction_keeps_vehicle_wreck(issued+0x10000,get(issued)->object.vehicle_home_index),
       "recycled object identity inherited wreck protection");
 CHECK(!game_engine_extraction_keeps_vehicle_wreck(issued,0x10000L),
       "invalid home aliased the first vehicle home");
 game_engine_vehicle_homes[0].extraction_once=FALSE;
 CHECK(!game_engine_extraction_keeps_vehicle_wreck(issued,get(issued)->object.vehicle_home_index),
       "classic vehicle inherited wreck protection");
 game_engine_vehicle_homes[0].extraction_once=TRUE;
 game_engine_park_regional_root(issued,get(issued),1);
 CHECK(regional_vehicle_bsp==NONE&&game_engine_object_recorded_bsp(issued,_object_type_vehicle)==1,
       "unloading lost the wreck's BSP identity");
 CHECK(!game_engine_connect_regional_vehicle(issued,0,&respawn_bsp[0]),
       "the foreground claimed a wreck from a different BSP");
 occupied_vehicle_bsps=0;
 now+=2*TICKS_PER_SECOND;
 game_engine_update_vehicle_respawn();
 CHECK(get(issued)&&new_count==1,"an inactive region replaced a wreck");

 occupied_vehicle_bsps=FLAG(1);
 game_engine_update_vehicle_respawn();
 CHECK(game_engine_connect_regional_vehicle(issued,1,&respawn_bsp[1])&&regional_vehicle_bsp==1,
       "returning to the recorded BSP failed to reconnect the wreck");
 CHECK(get(issued)&&TEST_FLAG(get(issued)->object.damage_flags,_object_dead_bit)&&new_count==1,
       "returning to the region replaced or revived its pooled wreck");
 CHECK(regional_encounter_attempts==2,"returning to the region replaced its defeated encounter");

 object_delete(issued);
 now+=2*TICKS_PER_SECOND;
 game_engine_update_vehicle_respawn();
 now+=2*TICKS_PER_SECOND;
 game_engine_update_vehicle_respawn();
 CHECK(!get(issued)&&new_count==1,"reentry respawned a destroyed Extraction vehicle");
}

static void regional_respawn(void)
{
 long vehicle=path_vehicle=make(1,0);
 long rider=make(2,0);
 long replacement;

 get(vehicle)->object.type=_object_type_vehicle;
 get(vehicle)->object.position.x=10;
 get(vehicle)->object.name_index=7;
 get(rider)->object.type=_object_type_biped;
 rider_scenario.type=_scenario_type_multiplayer;
 rider_scenario.structure_bsp_references.count=2;
 respawn_mcc=TRUE;
 connection=1;
 game_engine_update_vehicle_respawn();
 CHECK(game_engine_vehicle_home_count==NONE,"client initialized authoritative vehicle homes");
 connection=2;
 respawn_options.vehicle_respawn_time=0;
 game_engine_update_vehicle_respawn();
 CHECK(game_engine_vehicle_home_count==1&&game_engine_vehicle_homes[0].structure_bsp_index==0&&
       get(vehicle)->object.vehicle_home_index==0&&!game_engine_vehicle_parked(vehicle),
       "did not bind the active home with respawn disabled");

 regional_vehicle=path_vehicle=make(3,0);
 get(regional_vehicle)->object.type=_object_type_vehicle;
 get(regional_vehicle)->object.position.x=10;
 regional_vehicle_bsp=1;
 CHECK(game_engine_vehicle_home_on_pad(0,vehicle)==NONE,
       "adopted a vehicle parked in another BSP at the same coordinates");
 regional_vehicle_bsp=0;
 CHECK(game_engine_vehicle_home_on_pad(0,vehicle)==regional_vehicle,
       "refused a replacement on the pad in the same BSP");
 path_vehicle=vehicle;
 global_structure_bsp_index=1;
 CHECK(game_engine_vehicle_parked(vehicle),"an empty vehicle appeared in the neighboring region");
 get(vehicle)->object.first_child_object_index=rider;
 CHECK(!game_engine_vehicle_parked(vehicle),"parked a vehicle with a passenger");
 get(vehicle)->object.first_child_object_index=NONE;
 get(vehicle)->object.parent_object_index=rider;
 CHECK(!game_engine_vehicle_parked(vehicle),"parked a vehicle attached to a carrier");
 get(vehicle)->object.parent_object_index=NONE;
 get(vehicle)->object.position.x=30;
 CHECK(!game_engine_vehicle_parked(vehicle),"parked a vehicle moved away from its home");

 global_structure_bsp_index=0;
 respawn_options.vehicle_respawn_time=1;
 now=TICKS_PER_SECOND;
 game_engine_update_vehicle_respawn();
 CHECK(game_engine_vehicle_homes[0].idle_since==now,"did not arm the native respawn timer");

 global_structure_bsp_index=1;
 now+=TICKS_PER_SECOND;
 game_engine_update_vehicle_respawn();
 CHECK(get(vehicle)&&!new_count&&game_engine_vehicle_homes[0].idle_since==TICKS_PER_SECOND,
       "respawned into an inactive or overlapping home");

 global_structure_bsp_index=0;
 get(vehicle)->object.first_child_object_index=rider;
 now+=TICKS_PER_SECOND;
 game_engine_update_vehicle_respawn();
 CHECK(get(vehicle)&&!new_count&&game_engine_vehicle_homes[0].idle_since==NONE,
       "replaced a vehicle with a passenger");
 get(vehicle)->object.first_child_object_index=NONE;
 now+=TICKS_PER_SECOND;
 game_engine_update_vehicle_respawn();

 regional_vehicle=vehicle;
 regional_vehicle_bsp=1;
 now+=TICKS_PER_SECOND;
 game_engine_update_vehicle_respawn();
 CHECK(get(vehicle)&&!new_count&&game_engine_vehicle_homes[0].idle_since==NONE&&
       object_index_from_name_index(7)==vehicle,"respawn deleted a working vehicle parked across the seam");
 regional_vehicle_bsp=0;
 now+=TICKS_PER_SECOND;
 game_engine_update_vehicle_respawn();
 CHECK(game_engine_vehicle_homes[0].idle_since==now,"did not resume the timer after the vehicle returned");

 allocation_failed=TRUE;
 now+=TICKS_PER_SECOND;
 game_engine_update_vehicle_respawn();
 CHECK(get(vehicle)&&!new_count&&object_index_from_name_index(7)==vehicle,
       "allocation failure discarded the old vehicle or its script name");

 allocation_failed=FALSE;
 now+=TICKS_PER_SECOND;
 game_engine_update_vehicle_respawn();
 replacement=game_engine_vehicle_homes[0].object_index;
 CHECK(!get(vehicle)&&new_count==1&&get(replacement)&&get(replacement)->object.position.x==10&&
       get(replacement)->object.vehicle_home_index==0&&
       object_index_from_name_index(7)==replacement,"did not respawn at the home with its original name");
 global_structure_bsp_index=1;
 CHECK(game_engine_vehicle_parked(replacement),"replacement lost its native region");

 /* Keep the listen host in BSP 1 while a guest reactivates the pad in BSP 0. */
 get(replacement)->object.damage_flags=FLAG(_object_dead_bit);
 now+=TICKS_PER_SECOND;
 game_engine_update_vehicle_respawn();
 CHECK(get(replacement)&&new_count==1&&game_engine_vehicle_homes[0].idle_since==NONE,
       "timed a wreck in an inactive region");
 occupied_vehicle_bsps=FLAG(0);
 now+=TICKS_PER_SECOND;
 game_engine_update_vehicle_respawn();
 CHECK(get(replacement)&&game_engine_vehicle_homes[0].idle_since==now,
       "did not start the respawn timer in the guest's region");
 now+=TICKS_PER_SECOND;
 game_engine_update_vehicle_respawn();
 CHECK(!get(replacement)&&new_count==2&&replacement_bsp==0,
       "did not replace the wreck inside the guest's own structure");
 CHECK(get(game_engine_vehicle_homes[0].object_index)->object.position.x==10&&
       game_engine_vehicle_homes[0].object_index==object_index_from_name_index(7),
       "guest-region replacement lost its authored pad or name");
}

#define MAXIMUM_REGIONS_PER_OBJECT 16
struct distributed_message_header {int unused;};
#define _distributed_message_coop_object_looks 1
static struct {boolean refresh;} host_resend;
static int appearance_sends;
static void send_to_clients(void const *message,int kind,short count,unsigned short size);
static struct unit_datum *unit_get(long index) { return get(index); }
#include "looks.inc"
static struct distributed_coop_object_look sent_look;
static void send_to_clients(void const *message,int kind,short count,unsigned short size) {
 CHECK(kind==_distributed_message_coop_object_looks&&count==1&&size==sizeof(sent_look),"wrong native look envelope");
 sent_look=((struct distributed_coop_object_looks_message const *)message)->looks[0];appearance_sends++;
}

static void initial_appearance(void) {
 path_vehicle=reset();get(path_vehicle)->object.type=_object_type_vehicle;
 get(path_vehicle)->object.scale=.3f;get(path_vehicle)->object.region_permutations[0]=2;
 CHECK(offsetof(struct distributed_coop_object_look,boarding)==2&&
       offsetof(struct distributed_coop_object_look,extra_idle)==3&&
       offsetof(struct distributed_coop_object_look,object_index)==4,"boarding state changed wire offsets");
 host_send_object_looks();
 CHECK(appearance_sends==1&&sent_look.object_index==path_vehicle&&sent_look.scale==.3f&&
       sent_look.region_permutations[0]==2,"scripted first appearance was not sent");
 host_send_object_looks();CHECK(appearance_sends==1,"unchanged look sent every tick");
 host_resend.refresh=TRUE;host_send_object_looks();CHECK(appearance_sends==2,"late object/peer cannot recover initial appearance");
 host_resend.refresh=FALSE;get(path_vehicle)->object.scale=1;host_send_object_looks();
 CHECK(appearance_sends==3&&sent_look.scale==1,"return to ordinary scale lost");
 identifiers[path_vehicle&65535]+=65536;path_vehicle+=65536;
 get(path_vehicle)->object.scale=.5f;host_send_object_looks();
 CHECK(appearance_sends==4&&sent_look.object_index==path_vehicle&&sent_look.scale==.5f,"reused slot lost fresh appearance");
 CHECK(sent_look.boarding==_coop_object_boarding_open&&sent_look.extra_idle==0,"initial vehicle boarding omitted");
 get(path_vehicle)->unit.flags|=FLAG(_unit_not_enterable_by_player_bit);
 host_send_object_looks();
 CHECK(appearance_sends==5&&sent_look.boarding==_coop_object_boarding_locked,"vehicle lock did not send");
 host_resend.refresh=TRUE;host_send_object_looks();host_resend.refresh=FALSE;
 CHECK(appearance_sends==6&&sent_look.boarding==_coop_object_boarding_locked,"vehicle lock did not refresh");
 get(path_vehicle)->unit.flags&=~FLAG(_unit_not_enterable_by_player_bit);
 host_send_object_looks();
 CHECK(appearance_sends==7&&sent_look.boarding==_coop_object_boarding_open,"vehicle unlock did not send");
 get(path_vehicle)->object.type=_object_type_biped;
 get(path_vehicle)->unit.player_index=NONE;
 get(path_vehicle)->unit.campaign_extra_marker=CAMPAIGN_EXTRA_MARKER;
 host_send_object_looks();
 CHECK(appearance_sends==8&&sent_look.extra_idle==_coop_object_extra_idle,"missing scaled actor look");
 host_send_object_looks();
 CHECK(appearance_sends==8,"unchanged idle sent again");
 host_resend.refresh=TRUE;host_send_object_looks();host_resend.refresh=FALSE;
 CHECK(appearance_sends==9&&sent_look.extra_idle==_coop_object_extra_idle,"late join lost idle flag");
 client_apply_extra_idle(get(path_vehicle),0);
 CHECK(get(path_vehicle)->unit.campaign_extra_marker==CAMPAIGN_EXTRA_MARKER,"client changed host identity");
 get(path_vehicle)->unit.campaign_extra_marker=0;
 client_apply_extra_idle(get(path_vehicle),sent_look.extra_idle);
 CHECK(get(path_vehicle)->unit.campaign_extra_marker==CAMPAIGN_EXTRA_REPLICA,"missing cosmetic marker");
 client_apply_extra_idle(get(path_vehicle),255);
 CHECK(!get(path_vehicle)->unit.campaign_extra_marker,"unknown byte enabled idle");
 get(path_vehicle)->unit.player_index=1;
 client_apply_extra_idle(get(path_vehicle),sent_look.extra_idle);
 CHECK(!get(path_vehicle)->unit.campaign_extra_marker,"player received AI marker");
 host_send_object_looks();
 CHECK(appearance_sends==10&&!sent_look.extra_idle,"lost marker-only change");
}

static void unsteered_path(char const *name) {
 real_point3d sample;real_vector3d f={1,0,0},u={0,0,1};
 real previous=0;long host_tick=0;
 path_vehicle=reset();path_cinematic=strcmp(name,"path-gameplay")!=0;
 coop=strcmp(name,"path-noncoop")!=0;
 for(now=100;now<140;now++) {
  if(now%4==0) {
   host_tick=now-2;sample=(real_point3d){host_tick*.7f,0,0};
   distributed_client_note_unsteered_path(path_vehicle,&sample,&f,&u,host_tick,FALSE);
  }
  distributed_client_carry_unsteered_vehicles();
  if(now>=108) {
   real x=get(path_vehicle)->object.position.x;
   if(path_cinematic&&coop)CHECK(fabsf(x-now*.7f)<.001f,"cinematic ship trails host timeline at %ld: %f",now,x);
   else CHECK(x<now*.7f-1.f&&x>=previous,"gameplay glide changed or moved backwards");
   previous=x;
  }
 }
 if(!strcmp(name,"path-stale")) {
  now=host_tick+40;distributed_client_carry_unsteered_vehicles();
  CHECK(fabsf(get(path_vehicle)->object.position.x-sample.x)<.001f,"stale path extrapolates forever");
  CHECK(get(path_vehicle)->object.translational_velocity.i==0,"stale path keeps moving");
 }
 if(!strcmp(name,"path-stop")) {
  sample.x=100;distributed_client_note_unsteered_path(path_vehicle,&sample,&f,&u,now-1,TRUE);
  distributed_client_carry_unsteered_vehicles();
  CHECK(fabsf(get(path_vehicle)->object.position.x-100)<.001f,"stopped ship extrapolated");
 }
 if(!strcmp(name,"path-teleport")) {
  sample.x=1000;distributed_client_note_unsteered_path(path_vehicle,&sample,&f,&u,now-1,FALSE);
  distributed_client_carry_unsteered_vehicles();
  CHECK(get(path_vehicle)->object.position.x==1000,"teleport converted into path speed");
 }
}
int main(int argc,char **argv) {
 if(argc!=2)return 2;
 if(!strcmp(argv[1],"compiled-regional-home")) {compiled_regional_home();return 0;}
 if(!strcmp(argv[1],"untagged-first-activation")) {untagged_vehicle_first_activation();return 0;}
 if(!strcmp(argv[1],"regional-drop-recovers")) {regional_drop_recovers();return 0;}
 if(!strcmp(argv[1],"extraction-vehicle-once")) {extraction_vehicle_once();return 0;}
 if(!strcmp(argv[1],"regional-respawn")) {regional_respawn();return 0;}
 if(!strncmp(argv[1],"clone-",6)) {
  long source=reset(),copy;char const *name=argv[1]+6;boolean refused=FALSE;
  struct test_object *v=get(source);
  v->object.type=_object_type_vehicle;v->object.scale=.5f;v->object.owner_team_index=2;
  v->object.variant_number=3;v->object.base_change_colors[0]=.25f;v->object.name_index=7;
  if(!strcmp(name,"local")){connection=0;coop=0;}
  if(!strcmp(name,"default")){coop=0;v->object.scale=0;}
  if(!strcmp(name,"stock-item")||!strcmp(name,"custom-item")){
   coop=0;v->object.type=_object_type_weapon;pickup_definition.item.scale=1.5f;
   refused=!strcmp(name,"custom-item");
   if(!refused)v->object.scale=1.5f;
   CHECK(forge_layout_scale(v)==(refused?.5f:1.f),"wrong layout scale");
  }
  if(!strcmp(name,"budget")){
   char text[64];int i;
   cheats_forge_reset();forge_host=TRUE;multiplier=-1;
   CHECK(!cheats_forge_budget(text,sizeof(text))&&!strcmp(text,"0/128   |   32 left"),"default budget");
   clone_xbox=TRUE;cheats_console_objects_made=8;
   CHECK(cheats_forge_budget(NULL,0)&&cheat_forge_clone(source)==NONE&&!new_count,"peer cap bypassed");
   clone_xbox=FALSE;multiplier=0;
   for(i=100;i<228;i++)forge_copies[i]=make(i,1);
   CHECK(cheats_forge_budget(text,sizeof(text))&&!strcmp(text,"128/128"),"save cap missing");
   CHECK(cheat_forge_clone(source)==NONE&&!new_count,"unsavable copy created");
   object_delete(forge_copies[101]);
   CHECK(!cheats_forge_budget(text,sizeof(text))&&!strcmp(text,"127/128"),"deleted slot still counted");
   CHECK(cheat_forge_clone(source)!=NONE&&cheats_forge_budget(NULL,0),"free slot cannot be reused");
   get(forge_copies[102])->object.damage_flags|=FLAG(_object_dead_bit);
   CHECK(!cheats_forge_budget(NULL,0),"dead copy still counted");
   multiplier=8;
   CHECK(cheats_forge_budget(NULL,0),"deletion refunded a match creation");
   return 0;
  }
  if(!strcmp(name,"scenery-contact")){
   struct location loc={0};
   placement_overlap=make(10,1);get(placement_overlap)->object.type=_object_type_scenery;
   CHECK(forge_space_occupied(&loc,&v->object.position,.2f,NONE),"solid scenery ignored");
   scenery_contact=FALSE;
   CHECK(!forge_space_occupied(&loc,&v->object.position,.2f,NONE),"empty space blocked by scenery bounds");
   return 0;
  }
  if(!strcmp(name,"identity")){coop=0;v->object.scale=1;}
  if(!strcmp(name,"ordinary")){coop=0;refused=TRUE;}
  if(!strcmp(name,"xbox")){clone_xbox=TRUE;refused=TRUE;}
  if(!strcmp(name,"client")){connection=1;refused=TRUE;}
  if(!strcmp(name,"permission")){clone_refused=TRUE;refused=TRUE;}
  if(!strcmp(name,"quota")){clone_quota=FALSE;refused=TRUE;}
  if(!strcmp(name,"scenery")){v->object.type=_object_type_scenery;refused=TRUE;}
  if(!strcmp(name,"attached")){v->object.parent_object_index=123;refused=TRUE;}
  if(!strcmp(name,"objective")){v->object.type=_object_type_weapon;clone_objective=TRUE;refused=TRUE;}
  if(!strcmp(name,"allocation")){allocation_failed=TRUE;refused=TRUE;}
  if(!strcmp(name,"bounds")) {
   real invalid[]={-1,100,INFINITY,NAN};int i;
   for(i=0;i<4;i++){v->object.scale=invalid[i];CHECK(cheat_forge_clone(source)==NONE&&!new_count,"unsupported scale created a replica");}
   return 0;
  }
  if(!strncmp(name,"position",8)) {
   real_point3d destination={12.5f,-3.25f,4.0f};
   real_point3d original=v->object.position;
   if(!strcmp(name,"position-outside")){clone_destination_outside=TRUE;refused=TRUE;}
   if(!strcmp(name,"position-nan")){destination.z=NAN;refused=TRUE;}
   if(!strcmp(name,"position-client")){connection=1;refused=TRUE;}
   copy=cheat_forge_clone_at(source,&destination);
   if(!refused) {
    CHECK(clone_placement.position.x==destination.x&&clone_placement.position.y==destination.y&&
      clone_placement.position.z==destination.z,"native creation missed requested coordinates");
    CHECK(v->object.position.x==original.x&&v->object.position.y==original.y&&
      v->object.position.z==original.z,"positioned clone moved its source");
   }
  } else {
   copy=cheat_forge_clone(source);
  }
  if(refused){CHECK(copy==NONE&&!new_count,"refused clone created an object");return 0;}
  CHECK(copy!=NONE&&copy!=source&&new_count==1&&get(copy)->object.scale==v->object.scale,"native scaled clone missing");
  CHECK(clone_placement.owner_team_index==2&&clone_placement.variant_number==3&&
   clone_placement.change_colors[0]==.25f&&clone_placement.forward.i==1&&clone_placement.up.k==1,
   "native clone lost authored placement");
  CHECK(clone_placement.flags&FLAG(_new_object_never_automatically_delete_bit),"clone became automatic cleanup loot");
  return 0;
 }
 if (!strncmp(argv[1], "place-", 6)) {
  char const *name=argv[1]+6;
  long source=reset(),copy;
  struct test_object *object=get(source);
  forge_viewer=make(8,1);
  object->object.type=_object_type_vehicle;
  object->object.position.z=1.0f;
  object->object.bounding_sphere_center.z=1.25f;
  object->object.bounding_sphere_radius=7.0f;
  physics.mass_points.count=1;
  physics.mass_points.address=&mass_point;
  mass_point.position.z=-.35f;
  mass_point.radius=.25f;
  forge_probe=forge_hit_found=TRUE;
  forge_hit.type=_collision_result_object;
  forge_hit.object_index=source;
  CHECK(cheat_forge_place()==NONE,"placed without selection");
  CHECK(cheat_forge_pick(),"visible native object could not be picked");
  forge_hit.type=_collision_result_structure;
  forge_hit.point.x=12.0f;
  forge_hit.point.y=-2.0f;
  forge_hit.plane.n.k=1.0f;
  if (!strcmp(name,"empty")) forge_hit_found=FALSE;
  if (!strcmp(name,"wall")) forge_hit.plane.n.k=0.0f;
  if (!strcmp(name,"object")) forge_hit.type=_collision_result_object;
  if (!strcmp(name,"occupied")) nearby=TRUE;
  if (!strcmp(name,"obstructed")) sphere_blocked=TRUE;
  if (!strcmp(name,"outside")) clone_destination_outside=TRUE;
  if (!strcmp(name,"stale")) identifiers[source&65535]+=0x10000;
  if (!strcmp(name,"restore")) cheats_forge_reset();
  if (!strcmp(name,"client")) connection=1;
  copy=cheat_forge_place();
  if (!strcmp(name,"clear")) {
   CHECK(copy!=NONE&&new_count==1,"visible clear floor did not accept copy");
   CHECK(clone_placement.position.x==12.0f&&clone_placement.position.y==-2.0f&&
    fabsf(clone_placement.position.z-.66f)<.0001f,"vehicle used model radius instead of its floor contact");
   CHECK(object->object.position.z==1.0f&&cheat_forge_undo()&&get(source)&&!get(copy),
    "pick/place/undo changed the original or left the copy");
  } else {
   CHECK(copy==NONE&&!new_count,"invalid aim placement created an object");
  }
  return 0;
 }
 if(!strncmp(argv[1],"move-",5)) {
  char const *name=argv[1]+5;
  long source=reset(),copy,selected;
  struct test_object *object;
  boolean scenery=!strncmp(name,"scenery-",8);
  boolean undo=!strcmp(name,"undo");
  if(scenery)connection=0;
  forge_viewer=make(8,1);
  get(source)->object.type=scenery?_object_type_scenery:_object_type_vehicle;
  copy=cheat_forge_clone(source);
  CHECK(copy!=NONE,"missing native copy");
  object=get(copy);
  object->object.type=get(source)->object.type;
  object->object.forward.i=1.f;
  object->object.up.k=1.f;
  object->object.translational_velocity.i=1.f;
  object->object.angular_velocity.k=1.f;
  object->object.flags|=FLAG(_object_at_rest_bit);
  physics.mass_points.count=1;
  physics.mass_points.address=&mass_point;
  mass_point.position.z=-.35f;
  mass_point.radius=.25f;
  selected=!strcmp(name,"original")?source:copy;
  forge_probe=forge_hit_found=TRUE;
  forge_hit.type=_collision_result_object;
  forge_hit.object_index=selected;
  CHECK(cheat_forge_pick(),"could not aim at the native Forge target");
  forge_hit.type=_collision_result_structure;
  forge_hit.point.x=12.f;
  forge_hit.point.y=-2.f;
  forge_hit.plane.n.k=1.f;
  if(strstr(name,"overlap-edit")) {
   nearby=TRUE;
   object->object.flags|=FLAG(_object_forge_phased_bit);
   CHECK(cheat_forge_place()==NONE,"solid duplicate inherited the source overlap permission");
   sphere_blocked=TRUE;
   CHECK(!cheat_forge_move_selected()&&!cheat_forge_rotate_selected(),"phasing skipped terrain clearance");
   sphere_blocked=FALSE;
   CHECK(cheat_forge_move_selected(),"phased move blocked by another object");
   CHECK(cheat_forge_rotate_selected(),"phased turn blocked by another object");
   CHECK(cheat_forge_undo_move()&&object->object.forward.i==1.f,"cannot undo phased rotation");
   CHECK(cheat_forge_undo_move()&&object->object.position.x!=12.f,"cannot undo phased move");
   CHECK(cheat_forge_redo_move()&&object->object.position.x==12.f,"cannot redo phased move");
   CHECK(cheat_forge_redo_move()&&object->object.forward.j==1.f,"cannot redo phased rotation");
   CHECK(new_count==1&&get(copy)==object,"phased history replaced the object");
   CHECK(!forge_phase_exit_clear(copy,object),"solid exit allowed through a blocker");
   nearby=FALSE;
   CHECK(forge_phase_exit_clear(copy,object),"solid exit still blocked after moving clear");
   return 0;
  }
  if(strstr(name,"self")||!strcmp(name,"scenery-blocked"))placement_overlap=copy;
  if(strstr(name,"phased")) {
   placement_overlap=make(10,1);
   placement_phase_overlap=make(11,1);
   get(placement_overlap)->object.flags|=FLAG(_object_forge_phased_bit);
   get(placement_phase_overlap)->object.flags|=FLAG(_object_forge_phased_bit);
  }
  if(strstr(name,"blocked"))nearby=TRUE;
  if(!strcmp(name,"occupied"))object->object.first_child_object_index=123;
  if(!strcmp(name,"client"))connection=1;
  if(!strcmp(name,"clear")||strstr(name,"self")||!strcmp(name,"scenery-phased")||undo) {
   real_point3d old_position=object->object.position;
   unsigned int selected=cheats_forge_edit_revision(copy), other=cheats_forge_edit_revision(source);
   float height=scenery?1.26f:.66f;
   CHECK(cheat_forge_move_selected()&&forge_activated==copy&&get(copy)==object,"copy was not moved in place");
   CHECK(selected!=cheats_forge_edit_revision(copy)&&other==cheats_forge_edit_revision(source),
    "move did not invalidate just the edited selection");
   selected=cheats_forge_edit_revision(copy);
   CHECK(object->object.position.x==12.f&&object->object.position.y==-2.f&&
    fabsf(object->object.position.z-height)<.0001f&&get(source)->object.position.x!=12.f,"placement did not use the native floor contact");
   CHECK(object->object.forward.i==1.f&&object->object.up.k==1.f&&
    !object->object.translational_velocity.i&&!object->object.angular_velocity.k&&
    !TEST_FLAG(object->object.flags,_object_at_rest_bit),"move discarded the pose or kept stale physics");
   if(undo) {
    object->object.forward.i=0.f;
    object->object.forward.j=1.f;
    nearby=TRUE;
    CHECK(!cheat_forge_undo_move()&&object->object.position.x==12.f,"undo overlapped an occupant");
    nearby=FALSE;
    global_structure_bsp_index=1;
    CHECK(!cheat_forge_undo_move(),"undo crossed BSPs");
    global_structure_bsp_index=0;
    connection=1;
    CHECK(!cheat_forge_undo_move(),"client undid an authoritative move");
    connection=0;
    CHECK(selected==cheats_forge_edit_revision(copy),"refused undo invalidated another editor's selection");
    blocked=TRUE; /* Only the broad bounds overlap. The native hull is clear. */
    CHECK(cheat_forge_undo_move()&&get(copy)==object&&
     object->object.position.x==old_position.x&&object->object.position.y==old_position.y&&
     object->object.position.z==old_position.z&&object->object.forward.i==1.f&&object->object.forward.j==0.f,
     "undo did not restore the same copy's previous pose");
    CHECK(selected!=cheats_forge_edit_revision(copy),"undo left a stale selection valid");
    selected=cheats_forge_edit_revision(copy);
    CHECK(!cheat_forge_undo_move(),"undo reused a consumed snapshot");
    nearby=TRUE;
    CHECK(!cheat_forge_redo_move()&&object->object.position.x==old_position.x,"redo overlapped an occupant");
    nearby=FALSE;
    connection=1;
    CHECK(!cheat_forge_redo_move(),"client redid an authoritative move");
    connection=0;
    CHECK(cheat_forge_redo_move()&&get(copy)==object&&object->object.position.x==12.f&&
     object->object.forward.i==1.f&&object->object.forward.j==0.f,"redo restored a drifted pose instead of the edit");
    CHECK(selected!=cheats_forge_edit_revision(copy),"redo left a stale selection valid");
    CHECK(!cheat_forge_redo_move(),"redo reapplied an already current edit");
    CHECK(cheat_forge_undo_move(),"redone move could not be undone again");
    forge_hit.point.x=14.f;
    CHECK(cheat_forge_move_selected()&&!cheat_forge_redo_move(),"new move retained an obsolete redo");
   }
  } else {
   CHECK(!cheat_forge_move_selected()&&forge_activated==NONE&&object->object.position.x!=12.f&&
    get(source)->object.position.x!=12.f,"unsafe Forge target was moved");
  }
  CHECK(new_count==1&&get(source)&&get(copy),"move recreated or removed an existing object");
  return 0;
 }
 if(!strncmp(argv[1],"rotate-",7)) {
  boolean scenery=!strcmp(argv[1]+7,"scenery");
  boolean grounded=!strcmp(argv[1]+7,"grounded");
  long source=reset(),copy;
  struct test_object *object;
  real_point3d position;
  connection=0;
  forge_viewer=make(8,1);
  get(source)->object.type=scenery?_object_type_scenery:_object_type_vehicle;
  copy=cheat_forge_clone(source);
  CHECK(copy!=NONE,"missing native copy");
  object=get(copy);
  object->object.type=get(source)->object.type;
  object->object.forward=(real_vector3d){1.f,0.f,0.f};
  object->object.up=(real_vector3d){0.f,0.f,1.f};
  position=object->object.position;
  physics.mass_points.count=1;
  physics.mass_points.address=&mass_point;
  mass_point.radius=.25f;
  forge_selection=copy;
  placement_overlap=copy;
  nearby=TRUE;
  CHECK(!cheat_forge_rotate_selected()&&forge_activated==NONE&&object->object.forward.i==1.f,
   "rotation overlapped an occupant");
  nearby=FALSE;
  connection=1;
  CHECK(!cheat_forge_rotate_selected(),"client rotated a host copy");
  connection=0;
  if(grounded) {
   object->object.flags|=FLAG(_object_on_ground_bit);
   object->object.bounding_sphere_radius=1.f;
   forge_probe=forge_hit_found=forge_floor_contact=TRUE;
   forge_hit.type=_collision_result_structure;
   forge_hit.point=position;
   forge_hit.point.z-=.05f;
   forge_hit.plane.n.k=1.f;
  }
  CHECK(cheat_forge_rotate_selected()&&get(copy)==object&&forge_activated==copy,
   "rotation replaced or failed to activate the selected copy");
  CHECK(object->object.forward.i==0.f&&object->object.forward.j==1.f&&object->object.up.k==1.f&&
   object->object.position.x==position.x&&object->object.position.y==position.y&&
   fabsf(object->object.position.z-position.z-(grounded?.26f:0.f))<.0001f,
   "rotation failed to preserve the pivot or apply hull clearance");
  CHECK(!grounded||object->object.position.z-mass_point.radius>forge_hit.point.z,
   "rotated hull intersects the support plane");
  CHECK(cheat_forge_undo_move()&&object->object.forward.i==1.f&&object->object.forward.j==0.f,
   "undo did not restore the previous orientation");
  CHECK(cheat_forge_redo_move()&&object->object.forward.i==0.f&&object->object.forward.j==1.f&&
   fabsf(object->object.position.z-position.z-(grounded?.26f:0.f))<.0001f,
   "redo did not restore the same turned hull and clearance");
  if(!grounded) {
   CHECK(!cheat_forge_turn_selected(17),"invalid angle applied");
   CHECK(cheat_forge_turn_selected(-5)&&fabsf(object->object.forward.i-.08715574f)<.0001f,"fine clockwise turn failed");
   CHECK(cheat_forge_undo_move()&&object->object.forward.i==0.f,"fine turn undo");
   CHECK(cheat_forge_undo_move()&&object->object.forward.i==1.f&&!cheat_forge_undo_move(),"older rotation unavailable");
   CHECK(cheat_forge_redo_move()&&object->object.forward.j==1.f,"first redo skipped an edit");
   CHECK(cheat_forge_redo_move()&&cheat_forge_turn_selected(5)&&fabsf(object->object.forward.i)<.0001f,"reverse step");
  }
  if(!grounded) {
   int n;
   for(n=0;n<36;n++) CHECK(cheat_forge_turn_selected(5),"history rollover turn");
   for(n=0;n<32;n++) CHECK(cheat_forge_undo_move(),"history rollover undo");
   CHECK(!cheat_forge_undo_move(),"evicted edit still available");
   for(n=0;n<32;n++) CHECK(cheat_forge_redo_move(),"history rollover redo");
   CHECK(!cheat_forge_redo_move()&&fabsf(object->object.forward.j+1.f)<.001f,"redo lost orientation");
   CHECK(cheats_forge_history_count(FALSE)==32&&!cheats_forge_history_count(TRUE),"full history count");
   CHECK(cheat_forge_undo_move()&&cheat_forge_undo_move()&&cheats_forge_history_count(TRUE)==2,"redo count");
   CHECK(cheat_forge_turn_selected(5)&&!cheat_forge_redo_move()&&cheats_forge_history_count(FALSE)==31,"fork discarded prior edits");
   cheats_forge_reset();
   CHECK(!cheat_forge_undo_move()&&!cheat_forge_redo_move(),"reset retained edit history");
  }
  CHECK(new_count==1&&get(source)&&get(copy),"rotation changed object count");
  return 0;
 }
 if(!strncmp(argv[1],"layout-",7)) {
  struct forge_sidecar_placement rows[2]={0};
  long source=reset(),copy;
  short missing=0;
  cheats_forge_reset();
  get(source)->object.type=_object_type_vehicle;
  rows[0].object.definition_index=rows[1].object.definition_index=1;
  rows[0].scale=rows[1].scale=1.f;
  rows[1].object.position.x=12.f;
  cheats_forge_catalog_select(1);
  if(!strcmp(argv[1],"layout-rollback")){
   fail_copy_at=1;
   CHECK(!forge_sidecar_restore(rows,2,&missing)&&new_count==1&&!get(last_copy),"partial load survived failure");
   CHECK(forge_pending_definition==1&&!cheat_forge_undo()&&get(source),"failed load disturbed user state");
   return 0;
  }
  CHECK(forge_sidecar_restore(rows,2,&missing)&&new_count==2&&get(last_copy)->object.position.x==12.f,"layout not restored");
  long saved=last_copy;
  get(saved)->object.type=_object_type_vehicle;
  if(!strcmp(argv[1],"layout-preview")){
   CHECK(forge_pending_definition==NONE,"old palette selection armed after layout load");
   return 0;
  }
  CHECK(!cheat_forge_undo()&&get(saved),"undo last copy deleted a loaded placement");
  copy=cheat_forge_clone(saved);
  CHECK(copy!=NONE&&cheat_forge_undo()&&!get(copy)&&get(saved)&&get(source),"copy undo after load lost the saved placement");
  return 0;
 }
 if(!strncmp(argv[1],"remove-",7)) {
  char const *name=argv[1]+7;
  long source=reset(),first,last,selected;
  get(source)->object.type=_object_type_vehicle;
  first=cheat_forge_clone(source);
  last=cheat_forge_clone(source);
  CHECK(first!=NONE&&last!=NONE&&first!=last,"missing two native copies");
  selected=!strcmp(name,"original")?source:first;
  forge_viewer=make(8,1);
  forge_probe=forge_hit_found=TRUE;
  forge_hit.type=_collision_result_object;
  forge_hit.object_index=selected;
  CHECK(cheat_forge_pick(),"could not select the target through native aim");
  if(!strcmp(name,"occupied")) get(first)->object.first_child_object_index=123;
  if(!strcmp(name,"stale")) identifiers[first&65535]+=0x10000;
  if(!strcmp(name,"client")) connection=1;
  if(!strcmp(name,"permission")) clone_refused=TRUE;
  if(!strcmp(name,"previous")) {
   get(first)->object.forward=get(last)->object.forward=(real_vector3d){1.f,0.f,0.f};
   get(first)->object.up=get(last)->object.up=(real_vector3d){0.f,0.f,1.f};
   CHECK(cheat_forge_rotate_selected(),"first turn");
   forge_selection=last;
   CHECK(cheat_forge_rotate_selected(),"second turn");
   forge_selection=first;
   CHECK(cheat_forge_rotate_selected()&&cheat_forge_undo_move(),"pending redo before removal");
   CHECK(cheat_forge_remove_selected()&&!get(first)&&!cheat_forge_remove_selected(),
    "selected removal did not delete exactly the earlier copy");
   CHECK(!cheat_forge_redo_move()&&cheats_forge_history_count(FALSE)==1&&cheat_forge_undo_move()&&
    get(last)->object.forward.i==1.f,"deletion lost another copy's history or retained stale redo");
   CHECK(!forge_cleared_by_edit,"partial removal allowed an empty save");
   CHECK(get(last)&&cheat_forge_undo()&&!get(last),"selected removal erased the separate latest-copy undo");
   CHECK(forge_cleared_by_edit,"explicit final removal did not allow an empty save");
   long replacement = cheat_forge_clone(source);
   CHECK(replacement!=NONE&&!forge_cleared_by_edit,"placement retained empty-save permission");
   object_delete(replacement);
   CHECK(!forge_cleared_by_edit,"expiration allowed an empty save");
  } else {
   CHECK(!cheat_forge_remove_selected()&&identifiers[selected&65535]&&get(last),"unsafe selected removal deleted an object");
  }
  CHECK(get(source),"selected removal touched the original");
  return 0;
 }
 if(!strcmp(argv[1],"forge-purge")) {
  long source=reset(),copy;
  get(source)->object.type=_object_type_equipment;
  copy=cheat_forge_clone(source);
  CHECK(copy!=NONE,"missing Forge equipment");
  get(copy)->object.type=_object_type_equipment;
  CHECK(!cheats_forge_keep_item(copy),"ordinary LAN copy escaped cleanup");
  forge_host=TRUE;
  CHECK(!cheats_forge_keep_item(source)&&cheats_forge_keep_item(copy),"wrong placement exempted");
  get(copy)->item.flags=FLAG(_item_belongs_to_player_bit);
  CHECK(!cheats_forge_keep_item(copy),"owned equipment still editable");
  get(copy)->item.flags=0;
  CHECK(cheat_forge_undo()&&!cheats_forge_keep_item(copy),"purge protection blocked removal");
  copy=cheat_forge_clone(source);
  CHECK(copy!=NONE&&cheats_forge_keep_item(copy),"second copy unprotected");
  cheats_forge_reset();
  CHECK(!cheats_forge_keep_item(copy),"protection survived layout reset");
  return 0;
 }
 if(!strncmp(argv[1],"undo-",5)) {
  char const *name=argv[1]+5;
  long source=reset(),first,copy;
  struct test_object *placed;
  get(source)->object.type=_object_type_vehicle;
  first=cheat_forge_clone(source);
  copy=cheat_forge_clone(source);
  CHECK(first!=NONE&&copy!=NONE&&first!=copy,"missing two native copies");
  placed=get(copy);
  placed->object.type=_object_type_vehicle;
  if(!strcmp(name,"occupied")) placed->object.first_child_object_index=123;
  if(!strcmp(name,"mounted") || !strcmp(name,"rider") || strstr(name,"-weapon")) {
   long attachment=make(31,1);
   struct test_object *child=get(attachment);

   placed->object.first_child_object_index=attachment;
   child->object.parent_object_index=copy;
   child->object.owner_object_index=!strcmp(name,"foreign-weapon")?first:copy;
   child->object.type=!strcmp(name,"rider")?_object_type_biped:_object_type_weapon;
   child->item.flags=FLAG(_item_attached_to_unit_bit);
   if(!strcmp(name,"owned-weapon")) child->item.flags|=FLAG(_item_belongs_to_player_bit);
   if(!strcmp(name,"objective-weapon")) clone_objective=TRUE;
  }
  if(!strcmp(name,"held")) {
   placed->object.type=_object_type_weapon;
   placed->item.flags=FLAG(_item_belongs_to_player_bit);
  }
  if(!strcmp(name,"claimed")) placed->object.name_index=7;
  if(!strcmp(name,"stale")) identifiers[copy&65535]+=0x10000;
  if(!strcmp(name,"pending-delete")) clone_header.flags=FLAG(_object_header_being_deleted_bit);
  if(!strcmp(name,"restore")) cheats_forge_reset();
  if(!strcmp(name,"client")) connection=1;
  if(!strcmp(name,"permission")) clone_refused=TRUE;
  if(!strcmp(name,"latest")||!strcmp(name,"mounted")) {
   CHECK(cheat_forge_undo()&&!get(copy),"undo did not delete last copy");
   CHECK(!cheat_forge_undo(),"undo reused deleted copy");
  } else {
   CHECK(!cheat_forge_undo()&&identifiers[copy&65535],"unsafe undo deleted a live object");
  }
  CHECK(get(first)&&get(source),"undo deleted the previous copy or original");
  return 0;
 }
 if(!strncmp(argv[1],"riders-",7)) {rider_release(argv[1]);return 0;}
 if(!strncmp(argv[1],"path-",5)) {unsteered_path(argv[1]);return 0;}
 if(!strcmp(argv[1],"initial-appearance")) {initial_appearance();return 0;}
 if(!strcmp(argv[1],"counts"))counts();else if(!strcmp(argv[1],"authority"))authority();
 else if(!strcmp(argv[1],"driving"))driving();else if(!strcmp(argv[1],"delivery"))delivery();
 else if(!strcmp(argv[1],"chain"))chain();else if(!strcmp(argv[1],"blocked"))blocked_test();
 else if(!strcmp(argv[1],"checkpoint"))checkpoint();else if(!strcmp(argv[1],"host-continue"))host_continue();
 else if(!strcmp(argv[1],"recreated"))recreated();else return 2;
 return 0;
}
