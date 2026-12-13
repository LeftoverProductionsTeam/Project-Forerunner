"""Collision's real object loop over a fake crowded world gathers the same features with the object bounds cache,
and its vector test finds nothing in the objects the cache says a vector misses.

    python tools/harness/tests/test_object_bounds_cache.py     # the cases, then how fast the cache is
"""

import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import CHECK_FAILED, build, constant, enum_with, function, inline, mutated, read, run  # noqa: E402

CASES = ["identical", "moving", "detects-stale", "invalidated", "far-unread", "vector-misses", "forge-phased"]

# a fault in the cache, and the case that must catch it
NEGATIVE_CONTROLS = {
    "ignores-invalidation": (("bounds->epoch == object_bounds_epoch &&\n\t\t!point_in_sphere", "!point_in_sphere"),
                             "invalidated"),
    "drops-the-query-radius": (("bounds->radius + radius", "bounds->radius"), "identical"),
    "narrows-the-sphere-for-vectors": (("&bounds->center, bounds->radius)", "&bounds->center, 0.5f * bounds->radius)"),
                                       "vector-misses"),
}


# the game's enums the fake world and the code under test use: (header, a member of the enum)
ENUMS = [("source/objects/object_types.h", "_object_type_biped"), ("source/objects/objects.h", "_object_invisible_bit"),
         ("source/objects/objects.h", "_object_dead_bit"), ("source/units/bipeds.h", "_biped_airborne_bit"),
         ("source/physics/collision_features.h", "_collision_feature_sphere"),
         ("source/physics/collisions.h", "_collision_test_structure_bit"),
         ("source/physics/collisions.h", "_collision_result_object")]


def under_test(fault=None):
    enums = "\n".join(enum_with(read(header), member) for header, member in ENUMS)
    enums += f"\n#define MAXIMUM_OBJECTS_PER_MAP {constant(read('source/objects/objects.h'), 'MAXIMUM_OBJECTS_PER_MAP')}\n"
    enums += next(line for line in read("source/objects/objects.h").splitlines()
                  if line.startswith("#define OBJECT_NON_SOLID_FLAGS ")).strip() + "\n"
    real_math = read("source/math/real_math.h")
    text = "".join(inline(real_math, helper) + "\n"
                   for helper in ("vector_from_points3d", "magnitude_squared3d", "distance_squared3d", "point_in_sphere"))
    text += function(read("source/math/real_math.c"), "fast_vector_intersects_sphere") + "\n"
    cache = read("port/linux/game/object_bounds_cache.c")
    cache = cache[cache.rindex("#include"):].split("\n", 1)[1]
    text += (mutated(cache, *fault) if fault else cache) + "\n"
    collisions = read("source/physics/collisions.c")
    text += function(collisions, "object_get_features_in_sphere") + "\n"
    text += function(collisions, "collision_collect_bsp_features") + "\n"
    text += function(collisions, "collision_get_features_in_sphere") + "\n"
    text += function(collisions, "object_test_vector") + "\n"
    return (("enums.inc", enums), ("under_test.inc", text))


def test_still_node_cache_respects_pose_and_map_lifetime(tmp_path):
    from test_hud_button_style import run_c

    source = read("source/objects/objects.c")
    start = source.index("enum\n{\n\tNODE_MATRIX_MEMO_NODES")
    memo = source[start:source.index("#endif", start)]
    run_c(tmp_path, r"""
#include <assert.h>
#include <string.h>
#define MAXIMUM_OBJECTS_PER_MAP 2
#define DATUM_INDEX_TO_ABSOLUTE_INDEX(x) ((x)&65535)
#define TEST_FLAG(x,b) ((x)&(1u<<(b)))
enum { FALSE,TRUE,NONE=-1,_object_mask_cannot_interpolate=1,_object_mirrored_bit=2 };
typedef int boolean;
typedef float real;
typedef struct {real x,y,z;} real_point3d, real_vector3d;
typedef struct {real values[13];} real_matrix4x3;
struct object_datum {long definition_index; struct {
    int type,flags,parent_object_index;
    struct {int animation_graph_index,interpolation_frame_count;} animation;
    real_point3d position; real_vector3d forward,up; real scale;
} object;};
struct object_definition {struct {struct {int index;} model,animation_graph;} object;};
static struct {struct {int count;} nodes;} model;
#define model_definition_get(x) (&model)
""" + memo + r"""
int main(void){
    struct object_datum o={0};
    struct object_definition d={0};
    struct node_matrix_memo *m;
    unsigned long key[NODE_MATRIX_MEMO_KEY_WORDS];
    o.object.parent_object_index=o.object.animation.animation_graph_index=d.object.animation_graph.index=NONE;
    model.nodes.count=1;
    m=node_matrix_memo_slot(0,&o,&d,key);
    assert(m && !node_matrix_memo_matches(m,key,1));
    m->node_count=1; memcpy(m->key,key,sizeof(key));
    assert(node_matrix_memo_matches(m,key,1) && !node_matrix_memo_matches(m,key,2));
#define CHANGED(field) field=1; assert(node_matrix_memo_slot(0,&o,&d,key)==m && !node_matrix_memo_matches(m,key,1)); field=0
    CHANGED(o.object.position.z); CHANGED(o.object.forward.x);
    CHANGED(o.object.up.y); CHANGED(o.object.scale); CHANGED(o.definition_index);
    o.object.flags=4;
    assert(node_matrix_memo_slot(0,&o,&d,key)==m && !node_matrix_memo_matches(m,key,1));
    o.object.flags=0;
    assert(!node_matrix_memo_slot(2,&o,&d,key));
#define SKIP(field,value) {int saved=field;field=value;assert(!node_matrix_memo_slot(0,&o,&d,key));field=saved;}
    SKIP(o.object.type,1); SKIP(o.object.parent_object_index,1);
    SKIP(o.object.animation.animation_graph_index,1); SKIP(d.object.animation_graph.index,1);
    SKIP(o.object.animation.interpolation_frame_count,1); SKIP(d.object.model.index,NONE);
    SKIP(model.nodes.count,5); SKIP(model.nodes.count,0);
    node_matrix_memos_forget();
    assert(!m->node_count);
    return 0;
}
""")


@pytest.mark.parametrize("case", CASES)
def test_case(case):
    status, output = run(build("object_bounds_cache", under_test()), case)
    assert status == 0, output


@pytest.mark.parametrize("control", NEGATIVE_CONTROLS)
def test_negative_control(control):
    fault, case = NEGATIVE_CONTROLS[control]
    status, output = run(build("object_bounds_cache", under_test(fault)), case)
    assert status == CHECK_FAILED, f"the cache with a fault ({control}) passed '{case}': the test cannot see it"


if __name__ == "__main__":
    status = pytest.main(["-q", __file__])
    print(run(build("object_bounds_cache", under_test()), "benchmark")[1])
    sys.exit(status)
