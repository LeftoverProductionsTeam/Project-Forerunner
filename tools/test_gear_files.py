"""The native gear file backend on disposable files and owned child processes."""
import hashlib
import os
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parent.parent


@pytest.fixture(scope='module')
def driver(tmp_path_factory):
    directory = tmp_path_factory.mktemp('gear-native')
    executable = directory / ('gear-files.exe' if os.name == 'nt' else 'gear-files')
    compiler = os.environ.get('CC') or shutil.which('clang') or shutil.which('cc')
    if not compiler:
        pytest.skip('native C compiler unavailable')
    backend = 'port/windows/src/win32_files.c' if os.name == 'nt' else 'port/linux/src/posix_files.c'
    subprocess.run([compiler, '-std=gnu99', '-D_CRT_SECURE_NO_WARNINGS',
                    '-I', str(ROOT / 'port/linux/src'), str(ROOT / 'port/linux/tests/gear_file_test.c'),
                    str(ROOT / backend), '-o', str(executable)], check=True, capture_output=True, text=True)
    return executable


@pytest.fixture(scope='module')
def transactions(tmp_path_factory):
    sys.path.insert(0, str(ROOT / 'tools'))
    from harness.tests.test_gear import generated
    directory = tmp_path_factory.mktemp('gear-transactions-native')
    executable = directory / ('transactions.exe' if os.name == 'nt' else 'transactions')
    compiler = os.environ.get('CC') or shutil.which('clang') or shutil.which('cc')
    if not compiler:
        pytest.skip('native C compiler unavailable')
    for name, text in generated():
        (directory / name).write_text(text)
    backend = 'port/windows/src/win32_files.c' if os.name == 'nt' else 'port/linux/src/posix_files.c'
    subprocess.run([compiler, '-m32', '-std=gnu99', '-O2', '-D_CRT_SECURE_NO_WARNINGS', '-DGEAR_NATIVE_FILES',
                    '-I', str(ROOT / 'tools/harness/include'), '-I', str(ROOT / 'source/cseries'),
                    '-I', str(ROOT / 'port/linux/src'), '-I', str(directory),
                    str(ROOT / 'tools/harness/tests/gear.c'), str(ROOT / backend), '-o', str(executable)],
                   check=True, capture_output=True, text=True)
    return executable


@pytest.mark.parametrize('producer,recovery,phase', [('native-prepared', 'native-refund', 3),
                                                   ('native-full-prepare', 'native-full-refund', 3),
                                                   ('native-issued', 'native-loss', 1),
                                                   ('native-starter-prepared', 'native-starter-recovery', 3),
                                                   ('native-starter-issued', 'native-starter-recovery', 1)])
def test_actual_record_process_death(transactions, tmp_path, producer, recovery, phase):
    holder = subprocess.Popen([str(transactions), producer, str(tmp_path)], stdin=subprocess.PIPE,
                              stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    try:
        assert holder.stdout.readline().strip() == b'ready'
        target, = (tmp_path / 'gear').glob('*.gear')
        prepared = target.read_bytes()
        assert int.from_bytes(prepared[4:6], 'little') == 1
        assert int.from_bytes(prepared[6:8], 'little') == phase
        assert call(transactions, recovery, tmp_path).returncode != 0
        assert target.read_bytes() == prepared
        holder.kill()
        holder.communicate(timeout=10)
        if os.name == 'nt' and producer == 'native-full-prepare':
            # Recovery must survive a failed replacement after the writer dies.
            with target.open('rb'):
                denied = call(transactions, recovery, tmp_path)
            assert denied.returncode != 0 and b'owner record did not open' in denied.stderr + denied.stdout
            assert target.read_bytes() == prepared
            assert not list(target.parent.glob(target.name + '.new*'))
        assert call(transactions, recovery, tmp_path).returncode == 0
        recovered = target.read_bytes()
        if producer == 'native-full-prepare':
            # Version 1 stores the bank first and the reserved pair last.
            pair = 2 * 546
            assert recovered[80:-32] == prepared[-32-pair:-32] + prepared[80:-32-pair]
        assert call(transactions, recovery, tmp_path).returncode == 0
        assert target.read_bytes() == recovered
    finally:
        if holder.poll() is None:
            holder.kill()
        holder.communicate(timeout=10)


def call(driver, operation, path, *arguments):
    return subprocess.run([str(driver), operation, str(path), *map(str, arguments)],
                          capture_output=True, timeout=10)


def write(driver, target, data):
    source = target.parent / 'input.bin'
    source.write_bytes(data)
    return call(driver, 'write', target, source)


def test_wallet_opens_legacy_bank_without_rewriting_it(transactions, tmp_path):
    assert call(transactions, 'native-hub-deposit', tmp_path).returncode == 0
    target, = (tmp_path / 'gear').glob('*.gear')
    current = target.read_bytes()
    original = current[:4] + b'\x01\x00' + current[6:80] + current[84:630] + current[631:1177]
    legacy = original + hashlib.sha256(original).digest()
    target.write_bytes(legacy)
    result = call(transactions, 'native-legacy-read', tmp_path)
    assert result.returncode == 0, result.stderr.decode(errors='replace')
    assert target.read_bytes() == legacy


def test_weapon_sale_survives_process_restart(transactions, tmp_path):
    for operation in ('native-sale', 'native-sale-read', 'native-sale-read'):
        result = call(transactions, operation, tmp_path)
        assert result.returncode == 0, result.stderr.decode(errors='replace')


@pytest.mark.parametrize("damage", ["truncated", "checksum"])
def test_damaged_escrow_preserved_until_restored(transactions, tmp_path, damage):
    assert call(transactions, "native-progress-escrow", tmp_path).returncode == 0
    target, = (tmp_path / "gear").glob("*.gear")
    intact = target.read_bytes()
    damaged = intact[:-1] if damage == "truncated" else intact[:-1] + bytes([intact[-1] ^ 1])
    target.write_bytes(damaged)
    rejected = call(transactions, "native-progress-read", tmp_path)
    assert rejected.returncode != 0
    assert b"owner record did not open" in rejected.stderr + rejected.stdout
    assert target.read_bytes() == damaged
    target.write_bytes(intact)
    assert call(transactions, "native-progress-read", tmp_path).returncode == 0
    settled = target.read_bytes()
    assert settled != intact
    assert call(transactions, "native-progress-read", tmp_path).returncode == 0
    assert target.read_bytes() == settled


def test_redeploy_recovery_preserves_settlement(transactions, tmp_path):
    # A new host process opens the same synthetic account at every boundary.
    def restart(step):
        result = call(transactions, 'native-redeploy-' + step, tmp_path)
        assert result.returncode == 0, result.stderr + result.stdout
        target, = (tmp_path / 'gear').glob('*.gear')
        return target.read_bytes()

    restart('escape')
    reserved = restart('prepare')
    assert int.from_bytes(reserved[4:6], 'little') == 6
    assert restart('read') == restart('read')
    issued = restart('issue')
    assert int.from_bytes(issued[4:6], 'little') == 5
    assert restart('lost') == restart('lost')


@pytest.mark.skipif(os.name != 'nt', reason='Windows reader denies file replacement')
def test_paid_settlement_write_denied_across_restarts(transactions, tmp_path):
    def restart(step):
        result = call(transactions, 'native-paid-' + step, tmp_path)
        assert result.returncode == 0, result.stderr + result.stdout
        return result.stdout.strip()

    restart('first')
    target, = (tmp_path / 'gear').glob('*.gear')
    for step in ('second', 'read'):
        escrow = target.read_bytes()
        with target.open('rb'):
            denied = call(transactions, 'native-paid-' + step, tmp_path)
        assert denied.returncode != 0 and b'owner record did not open' in denied.stderr + denied.stdout
        assert target.read_bytes() == escrow
        assert not list(target.parent.glob(target.name + '.new*'))
        receipt = restart(step)
        if step == 'second':
            weapon = receipt
            assert len(weapon) == 32 and int(weapon, 16)
        else:
            assert receipt == weapon
    settled = target.read_bytes()
    assert restart('read') == weapon and target.read_bytes() == settled


def test_paid_redeployment_restart(transactions, tmp_path):
    def restart(step):
        result = call(transactions, 'native-paid-' + step, tmp_path)
        assert result.returncode == 0, result.stderr + result.stdout
        return result.stdout.strip()

    restart('first')
    weapon = restart('second')
    assert len(weapon) == 32 and int(weapon, 16)
    assert restart('read') == weapon
    target, = (tmp_path / 'gear').glob('*.gear')
    settled = target.read_bytes()
    assert restart('read') == weapon and target.read_bytes() == settled


def test_extraction_progression_survives_process_restart(transactions, tmp_path):
    for operation in ('escrow', 'read', 'read', 'loss', 'lost', 'lost'):
        result = call(transactions, 'native-progress-' + operation, tmp_path)
        assert result.returncode == 0, result.stderr.decode(errors='replace')


def test_bank_transfer_survives_process_restart(transactions, tmp_path):
    for operation in ('deposit', 'read', 'withdraw', 'read-withdrawn', 'read-withdrawn'):
        result = call(transactions, 'native-hub-' + operation, tmp_path)
        assert result.returncode == 0, result.stderr.decode(errors='replace')


def test_binary_roundtrip_and_replacement(driver, tmp_path):
    target = tmp_path / 'owner.gear'
    assert call(driver, 'read', target).returncode == 3
    assert write(driver, target, b'first\0record').returncode == 0
    assert call(driver, 'read', target).stdout == b'first\0record'
    assert write(driver, target, b'next').returncode == 0
    assert call(driver, 'read', target).stdout == b'next'
    assert call(driver, 'read-small', target).returncode == 4


def test_exclusion_and_process_death(driver, tmp_path):
    target = tmp_path / 'owner.gear'
    assert write(driver, target, b'committed').returncode == 0
    holder = subprocess.Popen([str(driver), 'hold', str(target)], stdin=subprocess.PIPE,
                              stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    try:
        assert holder.stdout.readline() == (b'locked\r\n' if os.name == 'nt' else b'locked\n')
        assert call(driver, 'try', target).returncode == 2
        assert write(driver, target, b'wrong-owner').returncode == 2
        assert target.read_bytes() == b'committed'
        holder.kill()
        holder.communicate(timeout=10)
        assert write(driver, target, b'after-crash').returncode == 0
        assert call(driver, 'read', target).stdout == b'after-crash'
    finally:
        if holder.poll() is None:
            holder.kill()
        holder.communicate(timeout=10)


def test_partial_staging_never_replaces_committed_record(driver, tmp_path):
    target = tmp_path / 'owner.gear'
    assert write(driver, target, b'committed').returncode == 0
    target.with_suffix('.gear.new').write_bytes(b'partial')
    assert call(driver, 'read', target).stdout == b'committed'
    assert write(driver, target, b'complete').returncode == 0
    assert call(driver, 'read', target).stdout == b'complete'


def test_hard_link_staging_cannot_truncate_another_file(driver, tmp_path):
    target = tmp_path / 'owner.gear'
    other = tmp_path / 'protected.bin'
    other.write_bytes(b'preserve')
    os.link(other, target.with_suffix('.gear.new'))
    assert write(driver, target, b'overwrite').returncode == 4
    assert other.read_bytes() == b'preserve'
