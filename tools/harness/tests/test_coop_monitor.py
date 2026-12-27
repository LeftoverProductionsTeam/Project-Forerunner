"""The real encounter placement keeps scripted Monitors out of Extra Enemies."""
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import CHECK_FAILED, build, enum_with, function, mutated, read, run, structure


def generated(fault=None):
    source = read('source/ai/encounters.c')
    code = enum_with(read('source/ai/actor_types.h'), '_actor_monitor') + '\n'
    code += '\n'.join(function(source, f) for f in (
        'encounter_place_actor', 'encounter_extra_waits', 'encounter_extra_squad_alive',
        'encounter_retry_extra', 'encounter_create'))
    code += '\n' + enum_with(read('source/units/units.h'), 'CAMPAIGN_EXTRA_MARKER =')
    code += '\n' + function(read('source/ai/ai_script.c'), 'ai_scripting_command_list_status')
    placement = read('port/linux/game/coop_enemies.c')
    code += '\n' + '\n'.join(line for line in placement.splitlines()
        if line.startswith(('#define SPREAD_MARGIN ', '#define SPREAD_STANDER_HEIGHT ', '#define FIRING_POSITION_')))
    code += '\n' + structure(placement, 'coop_stander') + '\n' + structure(placement, 'coop_size')
    code += """
enum { MAXIMUM_STANDERS = 4 };
static struct {short stander_count;struct coop_stander standers[MAXIMUM_STANDERS];} coop_spread;
static boolean coop_enemies_spot_free(real_point3d const *from,real_point3d const *spot,
 real height,struct coop_size const *size,real_point3d *out){
 (void)from;(void)height;(void)size;
 if(spot->x==2)return FALSE;
 *out=*spot;return TRUE;
}
"""
    code += '\n'.join(function(placement, name) for name in (
        'coop_enemies_stander_add', 'coop_enemies_stander_near', 'coop_enemies_firing_position'))
    if fault == 'spacing':
        code = mutated(code, 'stander->radius + radius + SPREAD_MARGIN', 'radius + SPREAD_MARGIN')
    if fault == 'wait':
        code = mutated(code, 'return location.cluster_index == NONE;', 'return FALSE;')
    if fault == 'script':
        code = mutated(code, 'unit->unit.campaign_extra_marker != CAMPAIGN_EXTRA_MARKER', 'TRUE')
    if fault == 'squad':
        code = mutated(code, 'actor_type == _actor_monitor ? 0 :', 'FALSE ? 0 :')
    if fault == 'variant':
        code = mutated(code, 'actor_definition_get(placed_variant->actor_reference.index)->type == _actor_monitor', 'FALSE')
    code += '\n#define FACING_VARIATION ' + placement.split('#define FACING_VARIATION ', 1)[1].splitlines()[0]
    code += '\n' + function(placement, 'coop_enemies_facing_offset')
    code += '\n' + function(read('source/units/units.c'), 'unit_campaign_extra_idle')
    if fault == 'idle':
        code = mutated(code, 'DATUM_INDEX_TO_ABSOLUTE_INDEX(unit_index) * 2654435761U', 'unit_index * 2654435761U')
    return (('under_test.inc', code),)


@pytest.mark.parametrize('case', ['monitor', 'idle', 'spacing', 'combat', 'mixed', 'override', 'upgrade', 'original', 'inactive', 'script', 'wait'])
def test_case(case):
    status, output = run(build('coop_monitor', generated()), case)
    assert status == 0, output


@pytest.mark.parametrize('fault,case', [('idle', 'idle'), ('spacing', 'spacing'), ('squad', 'monitor'), ('variant', 'override'), ('variant', 'upgrade'), ('script', 'script'), ('wait', 'wait')])
def test_negative_control(fault, case):
    status, output = run(build('coop_monitor', generated(fault)), case)
    assert status == CHECK_FAILED, output
