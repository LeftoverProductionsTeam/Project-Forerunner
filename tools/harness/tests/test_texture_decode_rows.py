# Adapted from chestahh, OpenCE d16b99f1c7 (AGPL-3.0).
"""Palettized and 32-bit textures decoded in rows or tiles give the texels convert_texel gives."""
import re
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import CHECK_FAILED, build, enum_with, function, mutated, read, run, structure

# decode_level's row and tile paths, which the reference has off
FAST_PATHS = [('if (row_texels >= width)', 'if (0)'),
              ('if (depth == 1 && !(width & 3)', 'if (0 && !(width & 3)'),
              ('if (information.kind == _texel_p8 && palette)', 'if (0)'),
              ('else if (information.kind == _texel_a8r8g8b8 || information.kind == _texel_x8r8g8b8)', 'else if (0)')]


def generated(fault=None):
    source = read('port/linux/src/xbox_textures.c')
    decoder = function(source, 'decode_level')
    texel_macros = re.search(r'^#define TEXEL16.*?\n#define TEXEL32[^\n]*\n', source, re.S | re.M).group(0)
    helpers = '\n\n'.join([enum_with(source, '_texel_p8') + ';', structure(source, 'format_information'),
                           structure(source, 'swizzle_masks')] +
                          [function(source, name) for name in (
                              'format_information', 'kind_compressed', 'floor_log2', 'level_dimension',
                              'swizzle_masks', 'spread', 'expand5', 'expand6', 'expand4', 'argb', 'clamp_byte',
                              'yuv_to_argb')] +
                          [texel_macros, function(source, 'convert_texel')]) + '\n\n'
    reference = decoder.replace('decode_level(', 'decode_level_reference(', 1)
    for before, after in FAST_PATHS:
        reference = mutated(reference, before, after)
    if fault:
        decoder = mutated(decoder, *fault)
    structures = structure(read('port/linux/src/xgpu.h'), 'xgpu_texture_description')
    return (('structures.inc', structures + '\n'),
            ('under_test.inc', helpers + decoder + '\n\n' + reference + '\n'))


def test_decode_storage():
    source = read('port/linux/src/xbox_textures.c')
    types, (_, code) = generated()
    code += '#define TEST_STORAGE\n#ifndef _WIN32\n#define _WIN32 1\n#endif\n'
    code += source[source.index('#if defined(_WIN32) && !defined(HALO_GLES)\n/* The renderer uploads'):source.index('/* MCC bounded immutable upload.')]
    status, output = run(build('texture_decode_rows', (types, ('under_test.inc', code))), 'storage')
    assert status == 0, output


def test_identical():
    status, output = run(build('texture_decode_rows', generated()), 'identical')
    assert status == 0, output


@pytest.mark.parametrize('fault', [
    ('out[x] = palette[row[x]];', 'out[x] = palette[row[0]];'),
    ('LINEAR_ROW(_texel_a4r4g4b4, 2)', 'LINEAR_ROW(_texel_a4r4g4b4, 1)'),
    ('LINEAR_ROW(_texel_v16u16, 4)', 'LINEAR_ROW(_texel_v16u16, 2)'),
    ('if (row_texels >= width)', 'if (1)'),
    # the last texel of each tile row duplicates the third
    ('row[3] = TEXEL32(pair + 20)', 'row[3] = TEXEL32(pair + 16)'),
    # take luminance as the alpha of an A8L8 texel
    ('row[j] = argb(texel[1],', 'row[j] = argb(texel[0],'),
    # a palette entry looked up by the texel's place in the row, not in the swizzle
    ('row[x] = palette[source[x_offsets[x] | y_offset]];', 'row[x] = palette[source[x | y_offset]];'),
    # X8R8G8B8's alpha taken from the texel
    ("unsigned long or_mask = information.kind == _texel_x8r8g8b8 ? 0xff000000UL : 0;", "unsigned long or_mask = 0;"),
])
def test_negative_control(fault):
    status, output = run(build('texture_decode_rows', generated(fault)), 'identical')
    assert status == CHECK_FAILED, output
