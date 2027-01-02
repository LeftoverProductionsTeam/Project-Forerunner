"""The first-person weapon drawn between ticks: its own animations blended however far they move in a tick (a
rocket launcher's melee), another weapon's or skeleton's pose never blended to, and a node's half turn snapped."""
import re
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import CHECK_FAILED, build, function, mutated, read, run, structure

CASES = ['melee', 'animation cut', 'cut between frames', 'weapon', 'graph', 'within a tick',
         'gap', 'not a number', 'half turn', 'large turn', 'authored hands']
CONTROLS = [
    ('if (first_person_cuts_pending[local_player_index])', 'if (FALSE)', 'animation cut'),
    ('<= REAL_MAX))', '<= 0.25f * 0.25f))', 'melee'),
    ('first_person->weapon_index != weapon_index ||', 'FALSE ||', 'weapon'),
    ('first_person->graph_index != graph_index)', 'FALSE)', 'graph'),
    ('first_person->has_previous = FALSE;', 'first_person->has_previous = TRUE;', 'within a tick'),
    ('first_person->has_previous = first_person->tick == interpolation_tick - 1 &&',
     'first_person->has_previous = ', 'gap'),
    ('fabs(dot) >= FIRST_PERSON_HALF_TURN_COSINE', 'fabs(dot) >= 0.0f', 'half turn'),
]


def generated(fault=None):
    source = read('port/linux/game/render_interpolation.c')
    maths = read('source/math/real_math.h')
    config = '\n'.join([
        '#define MAXIMUM_LOCAL_PLAYERS 4',
        re.search(r'^#define MAXIMUM_INTERPOLATED_NODES .*', source, re.M).group(),
        re.search(r'^#define FIRST_PERSON_HALF_TURN_COSINE .*', source, re.M).group(),
        re.search(r'^#define REAL_MAX .*', maths, re.M).group(),
        structure(maths, 'real_quaternion'), 'typedef struct real_quaternion real_quaternion;',
        structure(maths, 'real_orientation'), 'typedef struct real_orientation real_orientation;',
    ]) + '\n'
    code = '\n'.join(
        [structure(source, 'interpolated_first_person'),
         'static struct interpolated_first_person interpolated_first_person[MAXIMUM_LOCAL_PLAYERS];',
         'static boolean first_person_cuts_pending[MAXIMUM_LOCAL_PLAYERS];',
         'static long first_person_cut_ticks[MAXIMUM_LOCAL_PLAYERS];'] +
        [function(source, name) for name in
         ['lerp', 'point_lerp', 'vector_length', 'vector_nlerp', 'translation_blend', 'distance_squared',
          'render_interpolation_first_person_cut', 'render_interpolation_first_person_pose']])
    if fault:
        code = mutated(code, *fault)
    hands = read('source/interface/first_person_weapons.c')
    hands_code = '\n'.join(function(hands, name) for name in (
        'model_build_remapping_table_for_animation_graph', 'first_person_weapon_select_hands'))
    return (('config.inc', config), ('under_test.inc', code), ('hands.inc', hands_code))


@pytest.mark.parametrize('case', CASES)
def test_case(case):
    status, output = run(build('first_person_interpolation', generated()), case)
    assert status == 0, output


@pytest.mark.parametrize('before,after,case', CONTROLS)
def test_negative_control(before, after, case):
    status, output = run(build('first_person_interpolation', generated((before, after))), case)
    assert status == CHECK_FAILED, output
