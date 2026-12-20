"""A body lying limp on a client, which the host moves: its pose goes with it, and it lies limp again where it comes
to rest."""
import re
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import CHECK_FAILED, build, enum_with, function, mutated, read, run

CASES = ['item-late', 'item', 'pushed', 'landed', 'moved', 'blended', 'living', 'regional-pose', 'attached-pose']
CONTROLS = [
    ('point_from_line3d(point, normal, 0.05f, result)', '*result = *point', 'item-late'),
    ('*travel = ticks * magnitude3d(&speed)', '*travel = 0.f', 'item-late'),
    ('if (!sync_item && !TEST_FLAG', 'if (0 && !TEST_FLAG', 'item-late'),
    ('age <= MAXIMUM_OBJECT_PERIOD_TICKS', 'age == 1', 'item-late'),
    ('*velocity = speed;', ';', 'item-late'),
    ('if (sync_item)', 'if (0)', 'item'),
    ('if (sync_item ||', 'if (0 ||', 'item'),
    ('network_objects_refresh_children(object_index);', ';', 'attached-pose'),
    ('if (!at_rest)\n\t\tdistributed_body_unfix_pose(object_index);', 'if (!at_rest)\n\t\t;', 'pushed'),
    ('SET_FLAG(biped->biped.flags, _biped_airborne_bit, FALSE);', ';', 'landed'),
    ('position->z;\n\tdistributed_body_unfix_pose(object_index);', 'position->z;', 'moved'),
    ('blended.z;\n\t\tdistributed_body_unfix_pose(object_index);', 'blended.z;', 'blended'),
    ('return biped && TEST_FLAG(biped->object.damage_flags, _object_dead_bit) ? biped : NULL;', 'return biped;', 'living'),
]


def real_define(source, name):
    return '#define %s %sf\n' % (name, re.search(r'#define\s+' + name + r'\s+([\d.]+)f', source).group(1))


def generated(fault=None):
    network = read('port/linux/game/network_objects.c')
    bipeds = read('source/units/bipeds.c')
    config = '\n'.join([
        enum_with(read('source/objects/object_types.h'), '_object_type_biped'),
        enum_with(read('source/objects/objects.h'), '_object_at_rest_bit'),
        enum_with(read('source/objects/objects.h'), '_object_dead_bit'),
        enum_with(read('source/units/bipeds.h'), '_biped_airborne_bit'),
        enum_with(read('source/units/biped_definitions.h'), '_biped_uses_limp_body_physics_bit'),
    ]) + '\n'
    config += real_define(network, 'REMOTE_OBJECT_TOLERANCE')
    config += real_define(read('port/linux/game/network_distributed.h'), 'REMOTE_BLEND_DISTANCE')
    code = '\n'.join([
        function(bipeds, 'biped_start_limp_body_physics'),
        function(bipeds, 'biped_stop_limp_body_physics'),
        function(network, 'distributed_body_get'),
        function(network, 'distributed_body_unfix_pose'),
        function(network, 'distributed_body_set_at_rest'),
        function(network, 'network_objects_refresh_children'),
        function(network, 'distributed_write_object_pose'),
        function(network, 'distributed_object_move'),
        function(network, 'network_objects_reconcile'),
    ])
    for name in ('REMOTE_OBJECT_ANGLE_TOLERANCE', 'HOST_REST_MOVE_DISTANCE', 'HOST_REST_TURN_COSINE'):
        config += real_define(network, name)
    states = function(network, 'network_objects_handle_states')
    config += re.search(r'MAXIMUM_OBJECT_PERIOD_TICKS = (\d+)', network).expand(r'#define MAXIMUM_OBJECT_PERIOD_TICKS \1') + '\n'
    policy = states[states.index('/* (come to rest:'):states.index('/* (a vehicle this machine')]
    correction = states[states.index('dx = target.x - object->object.position.x;'):states.index('/* (one it drives, put where')]
    code += '''
#define game_time_get() 100
#define item_get object_get
#define vehicle_riding_enabled() FALSE
#define distributed_vehicle_unsteered(i) FALSE
#define unit_get object_get
#define distributed_count_correction() ((void)0)
#define _network_vehicle_write_state 0
enum { _distributed_object_at_rest_bit, _distributed_object_dead_bit };
enum { _item_attached_to_unit_bit };
#define item_datum biped_datum
#define item_definition_get(i) (&gear)
#define object_get_regional_bsp(i) 3
#define global_structure_bsp_index_get() 0
#define collision_bsp_for_region(b) ((b) == 3)
#define ITEM_UPDATE_COLLISION_TEST_FLAGS 0x1FF3E9
#define global_gravity 0.00356f
enum { _item_definition_antigravity_bit = 2 };
struct item_definition { struct { long flags; } item; };
static struct item_definition gear;
struct collision_result { real_point3d point; struct { real_vector3d n; } plane; };
static void point_from_line3d(real_point3d const *p, real_vector3d const *v, real d, real_point3d *out)
{
    out->x=p->x+v->i*d; out->y=p->y+v->j*d; out->z=p->z+v->k*d;
}
static real magnitude3d(real_vector3d const *v)
{
    return (real)sqrt(v->i*v->i + v->j*v->j + v->k*v->k);
}
static real distance_squared3d(real_point3d const *a, real_point3d const *b)
{
    real x=a->x-b->x, y=a->y-b->y, z=a->z-b->z;
    return x*x+y*y+z*z;
}
static int block_sweep;
static int sweeps;
static void vector_from_points3d(real_point3d const *a, real_point3d const *b, real_vector3d *v)
{
    v->i = b->x-a->x; v->j = b->y-a->y; v->k = b->z-a->z;
}
static boolean collision_test_bsp_vector(short bsp, unsigned long flags, real_point3d const *p,
    real_vector3d const *v, long ignore, struct collision_result *c)
{
    CHECK(bsp == 3 && ignore == BODY && flags == ITEM_UPDATE_COLLISION_TEST_FLAGS, "item collision context");
    c->point = *p;
    c->plane.n.i = -1; c->plane.n.j = c->plane.n.k = 0;
    sweeps++;
    return sweeps == block_sweep;
}
''' + function(read('source/items/items.c'), 'item_separate_from_surface') + '\n' + function(read('source/items/items.c'), 'item_flight_hit') + '\n' + function(read('source/items/items.c'), 'item_predict_clear_flight') + '''
static void receive_item(long host_time, real x, real speed, boolean rest)
{
    struct { long object_index, flags; real_point3d position; } sample = {BODY, rest, {x,0,0}}, *state=&sample;
    struct object_datum *object = object_get(BODY);
    real tolerance = REMOTE_OBJECT_TOLERANCE, angle_tolerance = REMOTE_OBJECT_ANGLE_TOLERANCE;
    real dx, dy, dz, blend_distance = REMOTE_BLEND_DISTANCE;
    real_vector3d forward = {1,0,0}, up = {0,0,1}, velocity = {speed,0,0}, angular_velocity = {0,0,speed};
    boolean own_vehicle = FALSE;
    do {
    ''' + policy + correction + '''
    } while (0);
}
'''
    if fault:
        code = mutated(code, *fault)
    return (('config.inc', config), ('under_test.inc', code))


@pytest.mark.parametrize('case', CASES)
def test_case(case):
    status, output = run(build('limp_body_moves', generated()), case)
    assert status == 0, output


@pytest.mark.parametrize('before,after,case', CONTROLS)
def test_negative_control(before, after, case):
    status, output = run(build('limp_body_moves', generated((before, after))), case)
    assert status == CHECK_FAILED, output


def test_host_word_on_rest():
    # Each object state takes the host's at rest for a body too, after its own flag, before its correction.
    states = function(read('port/linux/game/network_objects.c'), 'network_objects_handle_states')
    flag = states.index('SET_FLAG(object->object.flags, _object_at_rest_bit, at_rest);')
    body = states.index('distributed_body_set_at_rest(state->object_index, at_rest);')
    assert flag < body < states.index('network_objects_reconcile(state->object_index', body)
