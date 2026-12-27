"""Exercise native CE threat counting, aim fallback and line-of-fire outputs."""
from harness import function, read
from test_hud_button_style import run_c


def test_campaign_combat(tmp_path):
    combat = read("source/ai/actor_combat.c")
    scratch = combat[combat.index("static struct\n{", combat.index("/* port: the actors actor_combat_check")):
                     combat.index("/* ---------- public code */")]
    run_c(tmp_path, r"""
#include <assert.h>
#include <math.h>
#include <string.h>
#include <limits.h>
typedef float real;
typedef int boolean;
typedef struct { real x,y,z; } real_point3d;
typedef struct { real i,j,k; } real_vector3d;
typedef struct { real i,j; } real_vector2d;
enum { NONE=-1, FALSE=0, TRUE=1, MAXIMUM_ACTORS=1024,
       _prop_state_becoming_unacknowledged, _prop_state_acknowledged };
#define DATUM_INDEX_TO_ABSOLUTE_INDEX(i) ((i)&65535)
#define _real_epsilon 0.00001f
#define square_root sqrtf
static real magnitude2d(real_vector2d *v) {return sqrtf(v->i*v->i+v->j*v->j);}
static void vector_from_points3d(const real_point3d *a,const real_point3d *b,real_vector3d *v) {
    v->i=b->x-a->x; v->j=b->y-a->y; v->k=b->z-a->z;
}
static real actor_combat_distance_squared3d_inline(const real_point3d *a,const real_point3d *b) {
    real x=a->x-b->x, y=a->y-b->y, z=a->z-b->z;
    return x*x+y*y+z*z;
}
static struct actor_datum {
    struct { long encounter_index,variant_definition_index; short swarm_unit_count; boolean swarm; } meta;
    struct { long target_prop_index; } target;
    struct { struct { real_point3d body_position; } position; } input;
} actors[MAXIMUM_ACTORS];
struct prop_iterator { int cursor; };
struct encounter_actor_iterator { long index,encounter; int cursor; };
static struct prop_datum {
    int state,dead,enemy,player,swarm;
    long vehicle_index,actor_index;
    real_point3d body_position;
} props[MAXIMUM_ACTORS];
static int visible,total;
#define actor_get(i) (&actors[DATUM_INDEX_TO_ABSOLUTE_INDEX(i)])
#define prop_get(i) (&props[i])
#define actor_variant_definition_get(i) ((void)(i))
#define prop_iterator_new(it,i) ((it)->cursor=0)
static struct prop_datum *prop_iterator_next(struct prop_iterator *it) {
    return it->cursor<visible?&props[it->cursor++]:NULL;
}
static void encounter_actor_iterator_new(struct encounter_actor_iterator *it,long group) {
    it->encounter=group; it->cursor=1;
}
static struct actor_datum *encounter_actor_iterator_next(struct encounter_actor_iterator *it) {
    while(it->cursor<=total) {
        int n=it->cursor++;
        it->index=0x10000+n;
        if(actors[n].meta.encounter_index==it->encounter) return &actors[n];
    }
    return NULL;
}
struct weapon_datum {long definition_index;};
struct weapon_definition { struct { struct {int count;} triggers; } weapon; };
struct weapon_trigger_definition { struct {long index;} projectile; };
struct projectile_definition {int dummy;};
static struct weapon_datum gun;
static struct weapon_definition definition;
static struct weapon_trigger_definition trigger;
#define weapon_get(i) (&gun)
#define weapon_definition_get(i) (&definition)
#define TAG_BLOCK_GET_ELEMENT(b,i,t) (&trigger)
#define projectile_definition_try_get(i) NULL
#define projectile_aim(...) assert(0)
#define match_assert_valid_real_normal3d(...) assert(0)
""" + scratch + function(combat, "actor_combat_check_collateral_damage") + "\n" +
          function(read("source/ai/actor_perception.c"), "actor_perception_aiming_vector_test_blockage") + "\n" +
          function(read("source/items/weapons.c"), "weapon_aim") + r"""
int main(void) {
    real_point3d origin={0,0,0}, ally={-1,0,0};
    real_vector3d vertical={0,0,1}, forward={1,0,0}, out={9,8,7};
    short threats;
    int i,linear=FALSE;
    actors[0].meta.encounter_index=NONE;
    actors[0].target.target_prop_index=0;
    total=MAXIMUM_ACTORS-1;
    for(i=1;i<=total;i++) {
        actors[i].meta.encounter_index=1;
        props[i-1].actor_index=0x10000+i;
        props[i-1].vehicle_index=NONE;
        props[i-1].enemy=TRUE;
        props[i-1].state=_prop_state_acknowledged;
    }
    for(visible=31;visible<=total;visible+=2) {
        assert(actor_combat_check_collateral_damage(0,2,1,&origin,&threats));
        assert(threats==total);
    }
    total=visible=64;
    actors[64].meta.swarm=props[63].swarm=TRUE;
    actors[64].meta.swarm_unit_count=5;
    assert(actor_combat_check_collateral_damage(0,2,1,&origin,&threats) && threats==68);
    /* Seed a stale entry that would collide with stamp one on wrap. */
    collateral_damage_counted[64].stamp=1;
    collateral_damage_counted[64].actor_index=0x10000+64;
    collateral_damage_stamp=ULONG_MAX;
    visible=1;
    assert(actor_combat_check_collateral_damage(0,2,1,&origin,&threats) && threats==68);
    assert(collateral_damage_stamp==1);
    props[0].enemy=FALSE;
    assert(!actor_combat_check_collateral_damage(0,2,1,&origin,NULL));
    assert(!actor_perception_aiming_vector_test_blockage(&origin,&vertical,&ally,&out));
    assert(out.i==0 && out.j==0 && out.k==0);
    out.i=out.j=out.k=7;
    assert(!actor_perception_aiming_vector_test_blockage(&origin,&forward,&ally,&out));
    assert(out.i==0 && out.j==0 && out.k==0);
    ally.x=1; ally.y=0.25f;
    assert(actor_perception_aiming_vector_test_blockage(&origin,&forward,&ally,&out)==2);
    assert(out.j==-0.25f);
    assert(!weapon_aim(0,0,&origin,&ally,FALSE,&out,NULL,NULL,&linear) && linear);
    definition.weapon.triggers.count=1;
    linear=FALSE;
    assert(!weapon_aim(0,0,&origin,&ally,FALSE,&out,NULL,NULL,&linear) && linear);
    assert(!weapon_aim(0,0,&origin,&ally,FALSE,&out,NULL,NULL,NULL));
    return 0;
}
""")
