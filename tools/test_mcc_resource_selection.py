"""Local resource choice retains full hashes, package precedence and stamp checks."""
from pathlib import Path
import struct
import subprocess
import sys
import pytest
from harness import function
from mcc_test_support import compile_tool

ROOT = Path(__file__).resolve().parents[1]
GAME = ROOT / 'port/linux/game'


@pytest.fixture(scope='module')
def resource_tool(tmp_path_factory):
    work = tmp_path_factory.mktemp('resource-choice')
    game = GAME
    for name in ('mcc_resources.h', 'mcc_package.h', 'mcc_validation.h', 'mcc_resource_check.inl', 'mcc_validation.inl'):
        (work / name).write_text((game / name).read_text())
    (work / 'cseries.h').write_text('typedef int boolean;\ntypedef unsigned char byte;\n')
    (work / 'errors.h').write_text('#define _error_silent 0\n#define error(...) ((void)0)\n')
    (work / 'xtl.h').write_text('''
#ifndef _WIN32
#define __stdcall
#endif
#define TRUE 1
#define FALSE 0
#define WAIT_OBJECT_0 0
#define INFINITE (~0u)
#define CreateEventA(a,b,c,d) NULL
#define CreateThread(a,b,c,d,e,f) ((void)(c),NULL)
#define SetEvent(h) ((void)(h))
#define WaitForSingleObject(h,t) ((void)(h),(void)(t),WAIT_OBJECT_0)
#define CloseHandle(h) ((void)(h))
''')
    resources = (game / 'mcc_resources.c').read_text().replace('../../third_party/zlib/zlib_prefixed.h',
        (ROOT / 'port/third_party/zlib/zlib_prefixed.h').as_posix())
    planner = (GAME / 'mcc_share_package.c').read_text()
    code = (ROOT / 'tools/tests/mcc_resource_selection.c').read_text()
    code = code.replace('/* RESOURCES */', resources).replace('/* PLANNER */',
        '\n'.join(function(planner, n) for n in ('base_resource_copy', 'base_resources')))
    (work / 'driver.c').write_text(code)
    (work / 'crc.c').write_text('#define Z_PREFIX\n#include "' + (ROOT / 'port/third_party/zlib/crc32.c').as_posix() + '"\n')
    # Deterministic access denial on every host, including an elevated Windows run.
    package = work / 'package.c'
    package.write_text('#include <stdio.h>\n#include <string.h>\n#include <errno.h>\n'
        # (this fork's mcc_package.c names the MCC folder with mcc_maps.c's)
        'char const *mcc_maps_folder(void) { return "mcc_maps"; }\n'
        'extern int denied;\nstatic FILE *test_open(char const *path,char const *mode) {\n'
        'if(denied && strstr(path,"mcc_maps/p/sounds.map")) {errno=EACCES;return NULL;}\n'
        'return fopen(path,mode); }\n#define fopen test_open\n#include "' +
        (game / 'mcc_package.c').as_posix() + '"\n')
    return compile_tool(work, [work / 'driver.c', package, GAME / 'mcc_sha256.c',
                              work / 'crc.c'])


@pytest.mark.parametrize('case', ['match', 'mismatch', 'override', 'unused', 'changed', 'cache', 'stage', 'both',
    'owned_mismatch', 'unused_mismatch', 'all_mismatch', 'denied', 'geometry',
    'position', 'partial_position', 'shared_position'])
def test_local_resources(resource_tool, tmp_path, case):
    def resource(value, kind=2):
        names = b'sound\\test__0__0\0' if kind == 2 else b'sound\\test_0\0'
        return struct.pack('<4I', kind, 20, 20+len(names), 1) + value + names + struct.pack('<3I', 0, 4, 16)
    for folder in ('p', '_shared/singleplayer', '_shared/multiplayer'):
        (tmp_path / 'mcc_maps' / folder).mkdir(parents=True, exist_ok=True)
    (tmp_path / 'mcc_maps/p/a.map').write_bytes(bytes(2048))
    (tmp_path / 'mcc_maps/sounds.map').write_bytes(resource(b'old!'))
    (tmp_path / 'mcc_maps/_shared/singleplayer/sounds.map').write_bytes(b'bad')
    (tmp_path / 'mcc_maps/_shared/multiplayer/sounds.map').write_bytes(resource(b'new!'))
    (tmp_path / 'mcc_staging/p').mkdir(parents=True)
    (tmp_path / 'mcc_staging/p/a.map').write_bytes(bytes(2048))
    (tmp_path / 'mcc_maps/bitmaps.map').write_bytes(resource(b'old!', 1))
    (tmp_path / 'mcc_maps/_shared/singleplayer/bitmaps.map').write_bytes(resource(b'new!', 1))
    if case in ('owned_mismatch', 'denied'):
        (tmp_path / 'mcc_maps/p/sounds.map').write_bytes(resource(b'new!'))
    if case == 'owned_mismatch':
        (tmp_path / 'mcc_maps/p/bitmaps.map').write_bytes(resource(b'new!', 1))
    if case == 'all_mismatch':
        (tmp_path / 'mcc_maps/_shared/singleplayer/sounds.map').write_bytes(resource(b'mid!'))
        (tmp_path / 'mcc_maps/_shared/multiplayer/bitmaps.map').write_bytes(resource(b'end!', 1))
    if case in ('position', 'partial_position', 'shared_position'):
        data = b'new!\x00' if case == 'partial_position' else b'new!'
        names = b'prior_tag_name\x00'
        end = 16 + len(data)
        bank = struct.pack('<4I', 2, end, end + len(names), 1)
        bank += data + names + struct.pack('<3I', 0, len(data), 16)
        target = 'mcc_maps/sounds.map' if case == 'shared_position' else 'mcc_maps/p/sounds.map'
        (tmp_path / target).write_bytes(bank)
        (tmp_path / 'mcc_maps/_shared/multiplayer/sounds.map').unlink()
    result = subprocess.run([str(resource_tool), case], cwd=tmp_path, capture_output=True, text=True)
    assert result.returncode == 0, result.stderr


@pytest.mark.parametrize('case', [
    'valid', 'legacy', 'companion', 'duplicate_tag', 'duplicate_group', 'range_count', 'permutation_count', 'range_name',
    'permutation_name', 'rate', 'encoding', 'format', 'codec', 'next', 'size', 'internal',
    'table_truncated', 'table_overflow', 'sample_overrun', 'sample_before_group',
])
def test_grouped_sound_permutations(resource_tool, tmp_path, case):
    """A shared bank can move named slices, even when a stale offset still fits."""
    package = tmp_path / 'mcc_maps/p'
    bank = tmp_path / 'mcc_maps/_shared/multiplayer'
    package.mkdir(parents=True)
    bank.mkdir(parents=True)
    pitch, first = 0xA4, 0xA4 + 2 * 0x48
    tag = bytearray(first + 3 * 0x7C)
    struct.pack_into('<H', tag, 6, 1)
    struct.pack_into('<HH', tag, 0x6C, 0, 1)
    struct.pack_into('<II', tag, 0x98, 2, 0x2D58038)  # stale runtime pointer
    struct.pack_into('<32s', tag, pitch, b'default')
    struct.pack_into('<II', tag, pitch + 0x3C, 2, 0x2D58100)  # also a builder pointer
    struct.pack_into('<32s', tag, pitch + 0x48, b'high')
    struct.pack_into('<II', tag, pitch + 0x48 + 0x3C, 1, 0x2D581F8)
    for i in range(3):
        perm = first + i * 0x7C
        struct.pack_into('<32s', tag, perm, (b'first', b'second', b'third')[i])
        struct.pack_into('<Hh', tag, perm + 0x28, 1, -1)
        struct.pack_into('<III', tag, perm + 0x40, 4, 1, 16 + 4 * i)
    source = bytearray(tag)
    # For invalid banks keep all original offsets in bounds. Blindly retrying
    # offset-based reads would then play the wrong sound instead of failing.
    if case in ('legacy', 'companion'):
        # A local bank still follows its own offsets, even if its named
        # definition is unusable for remapping MCC's shared layout.
        bank = package.parent if case == 'legacy' else package
        tag[6] ^= 1
    else:
        struct.pack_into('<I', source, first + 0x48, 20)
        struct.pack_into('<I', source, first + 0x7C + 0x48, 0xD00000 if case == 'valid' else 16)
    (package / 'a.map').write_bytes(source.ljust(2048, b'\0'))
    faults = {'range_count': 0x98, 'permutation_count': pitch + 0x3C,
              'range_name': pitch, 'permutation_name': first, 'rate': 6,
              'encoding': 0x6C, 'format': 0x6E, 'codec': first + 0x28, 'next': first + 0x2A,
              'size': first + 0x40, 'internal': first + 0x44}
    if case in faults:
        tag[faults[case]] ^= 1
    if case == 'table_truncated':
        tag.pop()
    if case == 'table_overflow':
        struct.pack_into('<I', tag, pitch + 0x3C, 0xFFFFFFFC)
    if case in ('sample_overrun', 'sample_before_group'):
        struct.pack_into('<I', tag, first + 0x48, 25 if case == 'sample_overrun' else 15)
    group = b'sound\\test__permutations\0'
    names = group + b'sound\\test\0'
    entries = [(0, 12, 16), (len(group), len(tag), 28)]
    if case.startswith('duplicate_'):
        entries.append(entries[1 if case == 'duplicate_tag' else 0])
    end = 28 + len(tag)
    (bank / 'sounds.map').write_bytes(
        struct.pack('<4I', 2, end, end + len(names), len(entries)) +
        b'one!two!tri!' + tag + names + b''.join(struct.pack('<3I', *entry) for entry in entries))
    subprocess.run([str(resource_tool), 'group-' + case], cwd=tmp_path, check=True)


@pytest.mark.parametrize('used_set', ['singleplayer', 'multiplayer'])
def test_inherited_sound_identity(resource_tool, tmp_path, used_set):
    """The package wins for the first sound. Only the second needs a shared bank."""
    def bank(index, sample):
        name = b'sound\\test__0__%d\0' % index
        payload = bytes(4 * index) + sample
        end = 16 + len(payload)
        return (struct.pack('<4I', 2, end, end + len(name), 1) + payload + name +
                struct.pack('<3I', 0, len(sample), 16 + index * 4))

    def run(case):
        return subprocess.check_output([str(resource_tool), 'inherit-' + case], cwd=tmp_path).split()

    package = tmp_path / 'mcc_maps/p'
    package.mkdir(parents=True)
    (package / 'a.map').write_bytes(bytes(2048))
    (package / 'sounds.map').write_bytes(bank(0, b'one!'))
    used, unused = [tmp_path / 'mcc_maps/_shared' / s / 'sounds.map'
                    for s in (used_set, 'multiplayer' if used_set == 'singleplayer' else 'singleplayer')]
    for path in (used, unused):
        path.parent.mkdir(parents=True)
    unused.write_bytes(bank(0, b'skip'))
    run('reject')  # No bank has the second member.
    used.write_bytes(b'invalid')
    run('reject')
    used.write_bytes(bank(1, b'two!'))
    crc, digest = run('valid')
    unused.write_bytes(bank(0, b'edit'))
    assert run('valid') == [crc, digest]
    used.write_bytes(bank(1, b'new!'))
    changed_crc, changed_digest = run('changed')
    assert changed_crc != crc and changed_digest != digest
    alternate = tmp_path / 'maps_mcc/_shared' / used_set / 'sounds.map'
    alternate.parent.mkdir(parents=True)
    alternate.write_bytes(bank(1, b'two!'))
    assert run('valid') == [crc, digest]  # same bytes, alternate local directory
    (package / 'sounds.map').write_bytes(bank(1, b'xx'))
    run('reject')  # named but truncated local member must not inherit over it


def test_indexed_resource_names(resource_tool, tmp_path):
    names = b'z\0duplicate\0a\0'
    entries = [(2, 4, 28), (0, 4, 16), (12, 4, 20), (2, 4, 24)]
    (tmp_path / 'bank.map').write_bytes(
        struct.pack('<4I', 1, 32, 32 + len(names), len(entries)) +
        b'zzzzaaaa11112222' + names + b''.join(struct.pack('<3I', *e) for e in entries))
    subprocess.run([str(resource_tool), 'indexed'], cwd=tmp_path, check=True)


@pytest.mark.skipif(sys.platform != 'win32', reason='Windows catalog provider')
def test_native_content_identity(tmp_path):
    import hashlib
    provider = (GAME.parent / 'src/posix_mcc_share.c').read_text()
    provider = provider[provider.index('void *posix_mcc_hash_begin'):].split('#endif')[0]
    code = (GAME / 'mcc_resources.c').read_text()
    code = code[code.index('struct mcc_content_hash {'):code.index('int mcc_resources_fingerprint(')]
    # The test compiler targets Win32. Exercise the exact Win64 provider path.
    code = code.replace('#if defined(_WIN64) && defined(HALO_GAME_BROWSER)', '#if 1')
    source = tmp_path / 'native.c'
    source.write_text('''
#include <windows.h>
#include <bcrypt.h>
#include <stdio.h>
#include <assert.h>
#include "mcc_sha256.h"
#pragma comment(lib,"bcrypt.lib")
''' + provider + code + '''
int main(void) {
    struct mcc_content_hash h;
    unsigned char bytes[]="abc", sum[32];
    int i;
    assert(mcc_content_begin(&h) && h.native);
    mcc_content_cancel(&h);
    assert(!h.native);
    assert(mcc_content_begin(&h) && h.native);
    assert(mcc_fingerprint_file_header(&h,0,3));
    assert(mcc_content_add(&h,bytes,1) && mcc_content_add(&h,bytes+1,2));
    assert(mcc_content_finish(&h,sum));
    mcc_content_cancel(&h);
    for(i=0;i<32;i++) printf("%02x",sum[i]);
    mcc_hash_begin_raw(&h);
    assert(h.native && mcc_content_add(&h,bytes,3));
    assert(mcc_content_finish(&h,sum));
    for(i=0;i<32;i++) printf("%02x",sum[i]);
    return 0;
}
''')
    exe = compile_tool(tmp_path, [source, GAME / 'mcc_sha256.c'], ['HALO_MCC=1'])
    framed = b'GulchCE MCC content v1' + struct.pack('<BQ', 0, 3) + b'abc'
    assert subprocess.check_output([exe]).decode() == hashlib.sha256(framed).hexdigest() + hashlib.sha256(b'abc').hexdigest()
