"""Native bgfx eye-target/resolve lifecycle; GPU/runtime calls are fixtures."""
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import CHECK_FAILED, build, constant, enum_with, function, mutated, read, run, structure


def generated(fault=None):
    source = read('port/linux/src/d3d8_bgfx.inl')
    device = read('port/linux/src/d3d8_gl.c')
    header = read('port/linux/src/vr_openxr.h')
    types = '\n'.join(structure(source, name) for name in ['bg_target', 'bg_framebuffer', 'bg_openxr_image'])
    types += '\n' + '\n'.join(structure(header, name) for name in
                              ['vr_openxr_pose', 'vr_openxr_hand', 'vr_openxr_frame', 'vr_openxr_image'])
    types += '\n' + enum_with(header, '_vr_layer_none') + '\n' + enum_with(device, '_anti_aliasing_off,')
    for name in ['BG_MAXIMUM_VIEWS', 'BG_TARGET_BUCKETS']:
        types += '\n#define %s %d\n' % (name, constant(source, name))
    start = source.index('static struct\n{\n\tstruct bg_openxr_image *images')
    state = source[start:source.index('} bg_openxr;', start) + len('} bg_openxr;')]
    code = function(read('port/linux/src/xinput_sdl.c'), 'vr_openxr_menu_active') + '\n'
    code += '\n'.join(function(source, name) for name in [
        'bg_view_set', 'bg_screen_samples', 'bg_samples_flags', 'bg_target_bucket', 'bg_target_get', 'bg_target_find',
        'bg_framebuffer_get', 'bg_target_framebuffers_release', 'bg_openxr_msaa_release', 'bg_openxr_msaa_target', 'bg_composite_copy',
        'xgpu_openxr_frame_begin', 'xgpu_openxr_eye_begin', 'xgpu_openxr_scope_capture', 'xgpu_openxr_scope_draw', 'xgpu_openxr_eye_end', 'bg_openxr_frame_submitted', 'bg_blit'])
    code += '\n' + function(read('port/linux/src/d3d8_shader_prep.inl'), 'prep_screen_samples')
    if fault:
        code = mutated(code, *fault)
    windows = read('port/windows/src/win32_openxr.c')
    begin = windows.index('static SRWLOCK haptics_lock')
    end = windows.index('} haptics;', begin) + len('} haptics;')
    haptics = function(windows, 'openxr_menu_motion') + '\n' + function(windows, 'openxr_menu_hit') + '\n' + function(windows, 'openxr_menu_press') + '\n' + function(windows, 'openxr_curve_menu') + '\n' + function(windows, 'openxr_panel_width') + '\n' + windows[begin:end] + '\n' + '\n'.join(function(windows, name) for name in (
        'haptics_set_session', 'openxr_session_unavailable', 'submit_haptic', 'vr_openxr_motor', 'vr_openxr_haptic'))
    return (('types.inc', types), ('state.inc', state), ('under_test.inc', code), ('haptics.inc', haptics))


@pytest.mark.parametrize('case', ['pipeline', 'formats', 'reuse-resize', 'off-menu', 'mirror', 'overlay', 'allocation-failure',
                                 'framebuffer-failure', 'resolve-failure', 'invalid-image', 'logical-view', 'cinematic', 'menu-fit', 'haptics', 'scope', 'scope-direct'])
def test_eye_lifecycle(case):
    status, output = run(build('openxr_render', generated()), case)
    assert status == 0, output


@pytest.mark.parametrize('fault,case', [
    (('bg_openxr.menu_requested = vr_openxr_menu_active(native_menu) || cinematic;',
      'bg_openxr.menu_requested = vr_openxr_menu_active(native_menu);'), 'cinematic'),
    (('bg_openxr.menu_requested = vr_openxr_menu_active(native_menu) || cinematic;',
      'bg_openxr.menu_requested = native_menu || cinematic;'), 'overlay'),
    (('samples = bg_openxr.draw_target ? bg_openxr.draw_target->samples : 0;', 'samples = 0;'), 'pipeline'),
    (('if (bg_openxr.current && data == bg_openxr.current->target.data)\n\t\treturn bg_openxr.draw_target;',
      'if (bg_openxr.current && data == bg_openxr.current->target.data)\n\t\treturn &bg_openxr.current->target;'), 'pipeline'),
    (('if (bg_openxr.draw_target != &bg_openxr.current->target)', 'if (FALSE)'), 'pipeline'),
    (('target->samples != samples || target->pixel_width != image->target.pixel_width ||',
      'TRUE || target->samples != samples || target->pixel_width != image->target.pixel_width ||'), 'reuse-resize'),
])
def test_negative_control(fault, case):
    status, output = run(build('openxr_render', generated(fault)), case)
    assert status == CHECK_FAILED, output
