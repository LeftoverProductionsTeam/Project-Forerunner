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
