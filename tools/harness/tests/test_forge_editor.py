"""Cross-project test using the editor's actual exporter and a local stock map."""
import os
from pathlib import Path
import shutil
import subprocess
import sys

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import ROOT, build, function, read


@pytest.mark.parametrize('campaign', [False, True, 'codec'], ids=['palette', 'campaign-live', 'campaign-codec'])
def test_spark_hmv_round_trip(tmp_path, campaign):
    spark = Path(os.environ.get('SPARK_ROOT', ROOT.parent / 'Project Guilty Spark'))
    stock = ROOT / 'Latest/maps' / ('b30.map' if campaign else 'beavercreek.map')
    if campaign is True:
        snapshot = next((ROOT / 'build/latest-f3867a7c-smoke').glob('camp-spark-*-out.hmv'), None)
        if not snapshot:
            pytest.skip('Requires retained B30 Live Link revision 13')
        shutil.copyfile(snapshot, tmp_path / 'snapshot.hmv')
    if not stock.is_file() or not (spark / 'src/forgeHmv.ts').is_file() or not shutil.which('node'):
        pytest.skip('Requires Spark source, Node with TypeScript support, and stock Battle Creek')
    source = read('source/game/cheats.c')
    exe = build('forge_editor', (
        ('forge_files.h', read('port/linux/game/forge_files.h')),
        ('campaign.inc', function(source, 'forge_live_campaign_position')),
        ('forge_files.c', read('port/linux/game/forge_files.c')),
        ('placement.inc', 'enum forge_layout_failure' + read('source/game/cheats.h').split('enum forge_layout_failure', 1)[1].split('};', 1)[0] + '};\n' +
                          function(source, 'forge_hmv_placement_error')),
        ('pose.inc', '\n'.join(function(source, f) for f in ('forge_layout_axes', 'forge_layout_angles', 'forge_live_changed', 'forge_hmv_object_record'))),
        ('credit.inc', source[source.index('static struct\n{\n\tchar title[FORGE_FILE_TITLE_SIZE]'):source.index('} forge_hmv_metadata;')+len('} forge_hmv_metadata;')] +
                       source[source.index('static char const forge_header[]'):source.index('struct forge_sidecar_placement\n')] +
                       source[source.index('static boolean forge_sidecar_parse('):source.index('static boolean forge_layout_pose(')]),
        ('version.inc', source[source.index('struct forge_slot_version'):source.index('#endif', source.index('struct forge_slot_version'))]),
        ('search.inc', '\n'.join(function(source, f) for f in ('forge_search_character', 'forge_search_matches',
                                                  'cheats_forge_catalog_search', 'cheats_forge_grid', 'forge_catalog_snap'))),
    ))
    # Copy the editor modules into the test directory so Node resolves the extensionless import.
    for name in ('sourceZip', 'forgeHmv'):
        module = (spark / 'src' / (name + '.ts')).read_text(encoding='utf8')
        (tmp_path / (name + '.mts')).write_text(module.replace("'./sourceZip'", "'./sourceZip.mts'"), encoding='utf8')
    script = r"""
import { readFileSync, writeFileSync, openSync, readSync, closeSync } from 'node:fs'
import { emptyHmv, readHmv } from './forgeHmv.mts'
import assert from 'node:assert/strict'
const fd = openSync(process.argv[1], 'r'), h = Buffer.alloc(104)
readSync(fd, h, 0, h.length, 0)
closeSync(fd)
const map = {header:{version:h.readUInt32LE(4),scenarioType:h.readUInt16LE(96),
  name:h.toString('ascii',32,64).split('\0')[0],crc32:h.readUInt32LE(100)}}
const campaign = map.header.scenarioType === 0
const load = bytes => readHmv(Array.from(bytes),map,campaign)
if (campaign && process.argv[2] === 'write') {
  const observed = readFileSync('snapshot.hmv')
  const request = load(observed), copy = request.objectRecords[0]
  const position = [...copy.position]
  position[0] -= .125
  request.write(copy.index,position,copy.rotation)
  const moved = Buffer.from(request.finish())
  const offset = 69 + observed[68] + 4
  assert.deepEqual(moved.subarray(0,60),observed.subarray(0,60))
  assert.deepEqual(moved.subarray(64,offset),observed.subarray(64,offset))
  assert.deepEqual(moved.subarray(offset+12),observed.subarray(offset+12))
  writeFileSync('editor.hmv',moved)
} else if (process.argv[2] === 'write') {
  const first = load(emptyHmv(map)).append('eqip','powerups\\over shield',[8,16,0],[1.25,Math.PI/2-.02,1.4])
  const both = load(first).duplicate(0,[9,16,0],[Math.PI/4,-Math.PI/2+.015,-2.1])
  const props = {team:-1,respawnSeconds:30,placeAtStart:true}
  const timed = load(both).writeProperties(0,{...props,physics:'fixed'})
  writeFileSync('timed.hmv',timed)
  writeFileSync('spawn.hmv',load(both).appendSpawn([7,16,0],0))
  props.respawnSeconds = 0
  const fixed = load(timed).writeProperties(0,{...props,physics:'fixed'})
  writeFileSync('editor.hmv',load(load(fixed).writeDetails({title:'Arena',author:'Ren\u00e9',description:'Outdoor'})).writeProperties(1,{...props,physics:'phased'}))
} else {
  assert.deepEqual(load(readFileSync('returned.hmv')).objectRecords,load(readFileSync('editor.hmv')).objectRecords)
}
"""
    def editor(action):
        subprocess.run(['node', '--experimental-strip-types', '--input-type=module', '-e', script, str(stock), action],
                       cwd=tmp_path, check=True, timeout=15)
    if campaign == 'codec':
        # A generated record exercises the actual editor without claiming a live capture.
        with stock.open('rb') as stream:
            header = stream.read(104)
        assert len(header) == 104 and header[32:36].lower() == b'b30\0'
        crc = str(int.from_bytes(header[100:104], 'little'))
        subprocess.run([exe, 'snapshot.hmv', 'seed', crc], cwd=tmp_path, check=True, timeout=10)
    editor('write')
    subprocess.run([exe, 'editor.hmv'] + ([crc] if campaign == 'codec' else ['campaign'] if campaign else []), cwd=tmp_path, check=True, timeout=10)
    editor('read')
