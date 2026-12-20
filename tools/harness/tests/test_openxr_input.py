"""The shared Touch/Index bridge into native Halo actions; no hardware claims."""
import re
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import CHECK_FAILED, build, enum_with, function, macro, mutated, read, run, structure


def test_vr_settings_reachable_with_registered_defaults():
    import xml.etree.ElementTree as ET
    xml = ET.fromstring(read('port/assets/menus/chupathingy/forerunner.xml'))
    widgets = {w.get('name'): w for w in xml.iter('widget')}
    pending = ['forerunner/vr']
    seen = set()
    controls = {}
    while pending:
        key = pending.pop()
        if key in seen or key not in widgets:
            continue
        seen.add(key)
        item = widgets[key]
        for node in item:
            pending.extend([node.get('widget'), node.get('open')])
        setting = item.get('setting', '')
        if setting.startswith('vr.'):
            controls[setting] = item
    defaults = re.findall(r'\{\s*"(vr\.\w+)", _config_\w+, "((?:\\.|[^"\\])*)"', read('port/linux/src/port_config.c'))
    assert len(defaults) >= 88
    camera = controls["vr.standing_trim"]
    offsets = [float(x) for x in camera.get("values").split("|") if x != "@keep"]
    assert (min(offsets), max(offsets)) == (-0.20, 0.60) and offsets == sorted(set(offsets))
    assert widgets["forerunner/vr/settings"].find("child[@widget='forerunner/vr/standing_trim']") is not None
    assert controls["vr.height"].get("values") == "standing|real_size|seated"
    for key, raw in defaults:
        widget = controls[key]
        assert any(n.get('run') == 'port setting load' for n in widget), key
        assert raw.replace('\\"', '') in widget.get('values', '').split('|'), key


def generated(fault=None):
    header = read('port/linux/src/vr_openxr.h')
    pad = read('port/include/xdk/xdk_pdb.h')
    buttons = read('port/include/xdk/xdk_xbox.h')
    source = read('port/linux/src/xinput_sdl.c')
    types = '\n'.join([
        enum_with(header, '_vr_button_primary ='), enum_with(header, '_vr_face_jump ='), enum_with(header, '_vr_stick_aim ='),
        *(structure(header, name) for name in ['vr_openxr_pose', 'vr_openxr_hand', 'vr_openxr_frame']),
        structure(pad, '_XINPUT_GAMEPAD'), 'typedef struct _XINPUT_GAMEPAD XINPUT_GAMEPAD;',
        *(macro(buttons, name) for name in re.findall(r'^#define (XINPUT_GAMEPAD_\w+) ', buttons, re.M)),
    ])
    code = '\n'.join(function(source, name) for name in
        ['merge_button', 'vr_openxr_controller_mode', 'openxr_weapon_hand', 'openxr_turn_hand', 'vr_openxr_weapon_hand', 'vr_openxr_pointer_hand', 'vr_openxr_reserve_driver_grips', 'vr_openxr_reserve_sidearm_grip', 'vr_openxr_turn_hand', 'vr_openxr_face_bindings', 'vr_openxr_face_actions', 'openxr_handover', 'openxr_stick', 'openxr_trigger', 'openxr_gamepad_read'])
    code += '\n' + function(read('port/windows/src/win32_openxr.c'), 'wand_pad_input')
    code += '\n' + function(read('port/windows/src/win32_openxr.c'), 'openxr_rotation_only')
    if fault:
        code = mutated(code, *fault)
    types += '\n' + enum_with(pad, 'D3DCULL_NONE =')
    types += '\n' + enum_with(read('source/game/players.h'), '_player_action_result_reload')
    types += '\n' + enum_with(read('source/units/units.h'), '_unit_control_crouch_modifier_bit =')
    types += '\n' + enum_with(read('source/items/weapons.h'), '_stowed_weapon_none,')
    types += '\n' + enum_with(read('source/items/weapons.h'), '_magazine_idle =')
    render = read('port/linux/game/vr_render.c')
    vr_header = read('port/linux/game/vr_render.h')
    types += '\n' + structure(vr_header, 'vr_player_pose')
    types += '\n' + enum_with(vr_header, 'VR_MAGAZINE_TRACKING_TICKS = 3')
    types += '\n' + enum_with(vr_header, 'VR_LEFT = 1')
    geometry = function(read('source/units/vehicles.c'), 'vehicle_grip_steering_type') + '\n'
    net = read('port/linux/game/network_distributed.c')
    geometry += '\n'.join(function(net, name) for name in
        ['distributed_vr_input', 'network_vr_primary_pose', 'network_vr_manual_reload', 'network_vr_pair_take_trigger', 'network_vr_pair_reload', 'network_vr_pair_reload_visible']) + '\n'
    geometry += '\n'.join(function(render, name) for name in
        ['reticle_projection_range', 'reticle_target', 'reticle_distance_scale', 'vr_render_reticle_place', 'vr_render_reticle_color', 'vr_render_reticle_pivot', 'hud_convergence', 'eye_tangents', 'hud_bend_setup', 'vr_render_hud_vertex', 'vr_render_hud_curved', 'scope_layout', 'scope_rect', 'scope_lens_position', 'tracked_scope_rect', 'hud_view_fit', 'waypoint_size', 'waypoint_fit', 'wrapped_yaw', 'quaternion_rotate', 'headset_horizontal', 'world_axes', 'tracked_offset', 'weapon_offset', 'weapon_axis', 'controller_support_reset',
         'controller_support_update', 'controller_weapon_forward', 'controller_zoom_direction',
         'controller_hand_axes', 'pair_enabled', 'pair_owned', 'pair_candidate', 'remote_pair_owner', 'vr_render_pair_input', 'vr_render_pair_owner', 'vr_render_pair_take_reload', 'vr_render_shot', 'vr_render_pair_feedback', 'vr_render_hit', 'vr_render_vehicle_head', 'seat_camera', 'vr_render_eye_pass', 'vr_render_reticle_aspect', 'vr_render_reticle_begin', 'vr_render_scope_pass', 'vr_render_readouts', 'vr_render_weapon_visible', 'vr_render_weapon_nodes', 'vr_render_weapon_draw_begin', 'vr_render_weapon_draw_end',
         'controller_turn_delta', 'physical_crouch_reset', 'room_avatar_enabled', 'vr_render_player_crouch',
         'physical_crouch_lift', 'vr_render_avatar_scale', 'hand_shoulder', 'sample_standing_height', 'tracked_frame_lift', 'controller_floor_delta', 'controller_gun_axes', 'sidearm_support_point', 'controller_fingers', 'prepare_weapon_camera', 'controller_reload_reset', 'recenter', 'reload_local_point', 'vr_render_reload_well', 'reload_action_anchor', 'vr_render_leg_frame',
         'vr_render_player_reload', 'tracked_magazine_ready', 'vr_render_manual_reload_ready', 'vr_render_defer_auto_reload', 'vr_render_physical_reload', 'vr_render_take_physical_reload', 'vr_render_reload_blocks_fire', 'controller_grenade_pose', 'vr_render_player_aim', 'controller_grip_world_position', 'vr_render_throw', 'vr_render_light', 'vr_render_vehicle_look', 'vr_render_vehicle_steer', 'vr_render_support_grip',
         'vr_render_hands_tracked', 'holster_adjustment', 'holster_socket', 'vr_render_stowed', 'vr_render_equipment', 'vr_render_holster_slot',
         'vr_render_holster_position', 'vr_render_player_holster', 'controller_world_grip_point', 'controller_touch_sweep', 'vr_render_player_touch', 'vr_render_player_grab',
         'controller_melee_reset', 'vr_render_player_melee'])
    geometry += "\n" + "\n".join(function(render, name) for name in (
        'hand_align_bone', 'arm_across', 'arm_reframe', 'avatar_reach', 'vr_render_mount_weapon', 'mounted_weapon_tip', 'tracked_muzzle_current', 'primary_grip_sample',
        'vr_render_sample', 'avatar_joint', 'vr_render_other_hand', 'vr_render_muzzle', 'tracked_origin_clear',
        'vr_render_primary_ray', 'vr_render_pair_ray', 'vr_render_remote_touch'))
    geometry += "\n" + function(net, "distributed_vr_receive")
    geometry += "\n" + function(read("source/render/render_objects.c"), "avatar_scale_pose")
    geometry += "\n" + function(render, "vr_render_readout_size")
    hud = read("source/interface/hud.c")
    geometry += "\n" + function(render, "vr_render_pair_pose")
    geometry += "\n" + function(render, "vr_render_pair_visual_owner")
    geometry += "\n" + function(read("source/items/weapons.c"), "weapon_vr_pair_flash")
    for name in ("weapon_effect_grip", "vr_render_weapon_effect_node", "vr_render_flash_position"):
        geometry += "\n" + function(render, name)
    geometry += "\n" + function(read("port/linux/game/muzzle_lighting.c"), "muzzle_marker")
    geometry += "\n" + function(hud, "hud_draw_vr_sidearm")
    types += "\n" + structure(hud, "weapon_interface_magazine_state") + "\n" + structure(hud, "weapon_interface_state") + "\n"
    geometry += "\n" + function(read("source/interface/hud_draw.c"), "vr_corner_readout") + "\n"
    magazine = render.index("static struct\n{", render.index("Spent magazines are cosmetic"))
    geometry += "\n" + render[magazine:render.index("} spent_mag;", magazine)+len("} spent_mag;")]
    geometry += "\n" + function(render, 'spent_mag_step') + "\n" + function(render, 'spent_mag_track')
    geometry += '\n' + function(read('source/interface/first_person_weapons.c'), 'first_person_weapon_authored_point')
    for name in ('weapon_magazine_finish_reload', 'weapon_magazine_idle'):
        geometry += '\n' + function(read('source/items/weapons.c'), name)
    matrices = read("source/math/matrix_math.c")
    geometry += "\n" + function(matrices, "matrix4x3_inverse") + "\n" + function(matrices, "matrix4x3_multiply")
    for name in ("matrix4x3_transform_point", "matrix4x3_transform_normal"):
        geometry += "\n" + function(matrices, name)
    geometry += "\n" + function(read("source/render/render_particles.c"), "render_particle_place")
    fp = read("source/interface/first_person_weapons.c")
    start = fp.index("if (model->nodes.count > 0", fp.index("long second = vr_render_pair_pose"))
    end = fp.index("}", fp.index("vr_render_weapon_draw_begin();", start)) + 1
    geometry += '\n#undef TAG_BLOCK_GET_ELEMENT\n#define TAG_BLOCK_GET_ELEMENT(block,index,type) (&(block)->contents[index])\n'
    geometry += '\n'.join(function(render, name) for name in ('hand_node_find', 'hand_node_descends',
                          'vr_render_reload_magazine', 'vr_render_loose_magazine_active', 'vr_render_loose_magazine'))
    geometry += '\n#undef TAG_BLOCK_GET_ELEMENT\n#define TAG_BLOCK_GET_ELEMENT(block,index,type) (&(block)->contents)\n'
    geometry += "\nstatic void draw_test_sidearm(real_matrix4x3 grip) {\nlong unit_index=42, second=90, model_index=9;\n" + fp[start:end] + "\n}\n"
    cull = '\n'.join(function(read('port/linux/src/d3d8_gl.c'), name) for name in
                     ['xgpu_openxr_mirrored_draws', 'draw_cull_mode'])
    return (('types.inc', types), ('under_test.inc', code), ('pose.inc', geometry), ('cull.inc', cull))


@pytest.mark.parametrize('case', ['slow', 'light', 'other-off', 'disabled-hand', 'right', 'left', 'desktop', 'head-motion', 'tracking', 'stale', 'seat', 'free', 'free-default', 'free-paired',
                                 'swap', 'ptt', 'support', 'reload', 'crouch', 'ungripped', 'recenter', 'jump'])
def test_tracked_melee(case):
    status, output = run(build('openxr_input', generated()), 'melee-' + case)
    assert status == 0, output


@pytest.mark.parametrize('case', ['stowed','host','paired-free','paired-occupied','pair-change',
                                 'guest-paired-free','guest-paired-occupied','guest-paired-invalid','guest-paired-change','guest-push','guest-short','guest-short-wall','guest-short-far','guest-stock-floor','guest-disabled','guest-client','guest-competitive',
                                 'guest-wall','guest-away','guest-closed','guest-held','guest-switch','guest-reach',
                                 'guest-held-item','weapon-change','stow-change','hand-change','sweep','heavy','dominant','armed','released','short','rack','gap','blocked','held','miss','reload','client','away','moving'])
def test_touch(case):
    status, output = run(build('openxr_input', generated()), 'touch-' + case)
    assert status == 0, output


@pytest.mark.parametrize('case', ['seat-hold', 'device-toggle', 'seat', 'seat-missing', 'seat-ambiguous', 'seat-bad-id', 'seat-miss',
                                 'device', 'device-left', 'device-absent', 'device-far',
                                 'device-not-offered', 'device-ptt', 'device-disabled'])
def test_world_grip_native_action(case):
    status, output = run(build('openxr_input', generated()), 'world-' + case)
    assert status == 0, output


@pytest.mark.parametrize('case', ['mapping', 'focus', 'pause', 'ptt', 'reference', 'privacy', 'axes',
                                 'left-handed', 'stick-choice', 'layout-change', 'physical-ptt',
                                 'left-pose', 'reflection', 'snap-hand'])
def test_native_actions(case):
    status, output = run(build('openxr_input', generated()), case)
    assert status == 0, output


@pytest.mark.parametrize('boundary', ['focus', 'connection', 'render', 'menu', 'reference'])
@pytest.mark.parametrize('hand', ['', 'left-'])
def test_gameplay_resume(boundary, hand):
    status, output = run(build('openxr_input', generated()), 'resume-' + hand + boundary)
    assert status == 0, output


@pytest.mark.parametrize('case', ['grip-toggle', 'grip-hold', 'toggle-near', 'changed-weapon', 'changed-device', 'pickup', 'left', 'reach', 'ownership', 'tracking', 'held', 'ptt', 'mapping',
                                 'reference', 'nonfinite', 'trigger', 'disabled'])
def test_physical_weapon_grip(case):
    status, output = run(build('openxr_input', generated()), 'grab-' + case)
    assert status == 0, output


@pytest.mark.parametrize('case', ['loop', 'left', 'reach', 'near', 'far', 'side', 'held', 'duplicate', 'mapping',
                                 'tracking', 'reference', 'ownership', 'one-handed', 'ptt', 'nonfinite',
                                 'weapon', 'seat', 'release', 'disabled', 'gap', 'overlap', 'overlap-left',
                                 'authored', 'authored-left', 'authored-miss', 'authored-stale',
                                 'authored-duplicate', 'authored-invalid', 'authored-absent'])
def test_two_handed_weapon(case):
    status, output = run(build('openxr_input', generated()), 'support-' + case)
    assert status == 0, output


@pytest.mark.parametrize('case', ['toggle-stow', 'toggle-hip', 'short-hip', 'authored-short', 'other-range-off', 'authored-shift', 'range-off', 'range-long', 'raise', 'shoulder', 'left-hip', 'outside', 'swing', 'held', 'focus',
                                 'reference', 'ptt', 'brace', 'seat', 'ownership', 'no-slot',
                                 'disabled', 'button', 'authored-back', 'authored-left-hip',
                                 'light-grip', 'handle', 'authored-miss', 'authored-moved', 'authored-duplicate', 'authored-invalid'])
def test_holster_draw(case):
    status, output = run(build('openxr_input', generated()), 'holster-' + case)
    assert status == 0, output


@pytest.mark.parametrize('case', ['touch-move', 'top', 'bottom', 'center', 'held', 'side', 'invalid',
                                 'inactive'])
def test_vive_wand_pad(case):
    status, output = run(build('openxr_input', generated()), 'wand-' + case)
    assert status == 0, output


@pytest.mark.parametrize("case", ["nod", "jump", "thresholds", "button", "focus", "reference", "seat", "disabled", "invalid"])
def test_physical_crouch(case):
    status, output = run(build("openxr_input", generated()), "crouch-" + case)
    assert status == 0, output


@pytest.mark.parametrize('case', ['short', 'right', 'left', 'tube', 'untracked', 'reference', 'rebind',
                                 'switched', 'seat', 'voice', 'native', 'released', 'ammo',
                                 'shell', 'rack', 'rack-toggle', 'rack-toggle-miss', 'rack-sniper', 'rack-rigged', 'stale', 'off', 'expiry', 'outside', 'eject', 'eject-button', 'eject-tap', 'eject-swap', 'eject-left',
                                 'eject-invalid', 'eject-hidden', 'authored', 'authored-miss',
                                 'authored-duplicate', 'authored-invalid'])
def test_tracked_reload(case):
    status, output = run(build('openxr_input', generated()), 'reload-' + case)
    assert status == 0, output


@pytest.mark.parametrize('case', ['level', 'left', 'right', 'strafe', 'vertical', 'down-left', 'up-right', 'past-down'])
def test_tracked_walking_direction(case):
    status, output = run(build('openxr_input', generated()), 'walk-' + case)
    assert status == 0, output


@pytest.mark.parametrize('hand', ['left', 'right'])
def test_independent_support_pose(hand):
    status, output = run(build('openxr_input', generated()), 'pose-support-' + hand)
    assert status == 0, output


def test_weapon_waits_for_tracked_pose_after_cinematic():
    status, output = run(build('openxr_input', generated()), 'weapon-visibility')
    assert status == 0, output


@pytest.mark.parametrize('case', ['real-size', 'discard', 'menu-height', 'desk-height','set-height','toggle-hud','extra-bindings','stick-bindings','rebind','handover','light','throw','vehicle-look','grip-steering','rotation-only','support-toggle','support-relative','support-zoom','support-net-grenade','support-direction','support-fit','support-fit-left','scope-hud'])
def test_interactions(case):
    status, output = run(build('openxr_input', generated()), case)
    assert status == 0, output


@pytest.mark.parametrize('case', ['arms-left','arms-right','pair','pair-left','pair-grip-hold','pair-grip-toggle','pair-insert','pair-insert-left','pair-insert-toggle','pair-insert-tap','pair-insert-loss','pair-insert-resume','pair-insert-nan','pair-insert-stow','pair-remote','pose-sync','pair-hud','pair-hud-left'])
def test_vr_pair_and_pose(case):
    status, output = run(build('openxr_input', generated()), case)
    assert status == 0, output


def test_local_feedback():
    status, output = run(build('openxr_input', generated()), 'feedback')
    assert status == 0, output


def test_vehicle_visor():
    status, output = run(build('openxr_input', generated()), 'visor')
    assert status == 0, output


def test_tracked_leg_alignment():
    status, output = run(build('openxr_input', generated()), 'leg-fit')
    assert status == 0, output


@pytest.mark.parametrize('hand', ['left', 'right'])
def test_coop_primary_muzzle(hand):
    status, output = run(build('openxr_input', generated()), 'coop-muzzle-' + hand)
    assert status == 0, output


def test_tracked_muzzle():
    status, output = run(build('openxr_input', generated()), 'tracked-muzzle')
    assert status == 0, output


def test_binocular_readout_fit():
    status, output = run(build('openxr_input', generated()), 'hud-fit')
    assert status == 0, output


def test_focus_negative_control():
    guard = 'if (!frame.focused || (!menus && !frame.should_render))'
    status, output = run(build('openxr_input', generated((guard, 'if (FALSE)'))), 'focus')
    assert status == CHECK_FAILED, output


@pytest.mark.parametrize('component,before,after,case', [
    ('under_test.inc', 'strcmp(config_string("vr.dominant_hand"), "left") != 0', 'TRUE', 'left-handed'),
    ('pose.inc', 'real weight = stereo.support_weight;\n\tweapon_axis(hand, frame->hand[hand].aim.orientation, FALSE, rotated);',
     'real weight = stereo.support_weight;\n\tweapon_axis(1, frame->hand[1].aim.orientation, FALSE, rotated);', 'left-pose'),
    ('pose.inc', 'xgpu_openxr_mirrored_draws(FALSE);', '(void)0;', 'reflection'),
    ('pose.inc', 'vr_render_weapon_draw_end();', '(void)0;', 'reflection'),
    ('pose.inc', 'matrix4x3_multiply(grip, &inverse, &mount);', 'mount = *grip;', 'reflection'),
    ('pose.inc', 'node_matrix = &grip_node;', 'node_matrix = object_get_node_matrix(90, 0);', 'pair-remote'),
    ('pose.inc', '*origin = tip;', '*origin = joint.position;', 'pair-remote'),
])
def test_handedness_negative_control(component, before, after, case):
    files = tuple((name, mutated(text, before, after)) if name == component else (name, text)
                  for name, text in generated())
    status, output = run(build('openxr_input', files), case)
    assert status == CHECK_FAILED, output


def test_grab_reach_negative_control():
    before = 'if (!(distance3d(&nearest, &hand_position) <= 0.24f / METRES_PER_WORLD_UNIT)) goto unavailable;'
    files = tuple((name, mutated(code, before, 'if (FALSE) goto unavailable;')) if name == 'pose.inc' else (name, code)
                  for name, code in generated())
    status, output = run(build('openxr_input', files), 'grab-reach')
    assert status == CHECK_FAILED, output


@pytest.mark.parametrize('before,after,case', [
    ('if (along > 0.08f && across < 0.18f)',
     'if (along > -1.f && across < 1000.f)', 'support-side'),
    ('controller_weapon_forward(frame, rotated);',
     'quaternion_rotate(frame->hand[vr_openxr_weapon_hand()].aim.orientation, (float[3]){0,0,-1}, rotated);',
     'support-loop'),
])
def test_two_handed_negative_control(before, after, case):
    files = tuple((name, mutated(code, before, after)) if name == 'pose.inc' else (name, code)
                  for name, code in generated())
    status, output = run(build('openxr_input', files), case)
    assert status == CHECK_FAILED, output
