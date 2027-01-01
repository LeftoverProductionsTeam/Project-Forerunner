"""Install the local Windows playtest payload after its focused smoke test.

Use a staged halo.exe and its tested SHA-256. Optional --file PATH=SHA256
arguments name verified map payloads or SDL3.dll in the same staging folder.
Latest's settings and persistent saves stay in place.
"""

import argparse
import hashlib
import json
import os
import re
import shutil
import struct
import subprocess
from contextlib import ExitStack, nullcontext
from pathlib import Path, PurePosixPath
from tempfile import TemporaryDirectory
from types import SimpleNamespace

from forerunner_build import GIB, ROOT, file_checksum, linked_path, scratch_admission


GAME_EXE = "forerunner.exe"
MAP_FOLDERS = {"maps", "maps_ce", "mcc_maps"}
OPENREMIX_FILES = ("remix.dll", "OpenRemix-LICENSE.txt", "OpenRemix-ThirdPartyLicenses.txt")
OPENXR_FILES = ("openxr_loader.dll", "OpenXR-LICENSE.txt")
ARK_FILES = {"Ark/chupathingy.exe": "sha256", "Ark/SDL3.dll": "sdl_sha256",
             "Ark/LICENSE.txt": "license_sha256", "Ark/THIRD-PARTY-NOTICES.txt": "notices_sha256"}
STABLE_FILES = ("Ark/halo2-stable.exe", "Ark/THIRD-PARTY-NOTICES-0.9.3a.txt")
ODST_FILES = ("Ark/forerunner-odst.exe", "Ark/odst/THIRD-PARTY-NOTICES.txt")
MAP_INDEX = "map_torrents.txt"
OPTIONAL_FILES = (*OPENREMIX_FILES, *OPENXR_FILES, MAP_INDEX)
RECEIPT = ".forerunner-playtest.json"
MEGAWORLD_REGIONS = 19
REGIONAL_POOLS_FEATURE = "extraction.regional_pools.v1"
REGIONAL_POOLS_QUANTITIES_FEATURE = "extraction.regional_pools.v2"
# These bounds match the native pool reader in ui_map_list.c and extraction.h.
EXTRACTION_POOL_BSPS_MAXIMUM = 16
EXTRACTION_POOL_STARTS_MAXIMUM = 1536
EXTRACTION_POOL_DRAW_MAXIMUM = 8
EXTRACTION_POOL_ITEM_ROWS_MAXIMUM = 1024
EXTRACTION_POOL_ENCOUNTERS_MAXIMUM = 128


def payload_name(name):
    path = PurePosixPath(name)
    if path.as_posix() != name or any(part in {"..", "."} or ":" in part for part in path.parts) or "\\" in name:
        raise ValueError(f"Invalid payload name: {name}")
    if name in {GAME_EXE, "halo.exe", "SDL3.dll", *OPTIONAL_FILES}:
        return path
    if len(path.parts) == 2 and path.parts[0] in MAP_FOLDERS and (
        path.suffix.lower() in {".map", ".txt"} or name.lower().endswith(".spark-mode.json")
    ):
        return path
    raise ValueError(f"Unexpected playtest payload: {name}")


def payload(directory):
    paths = [directory / name for name in ("halo.exe", "SDL3.dll")]
    paths.extend(directory / name for name in (GAME_EXE, *OPTIONAL_FILES) if os.path.lexists(directory / name))
    for folder in sorted(MAP_FOLDERS):
        path = directory / folder
        if path.is_dir() and not linked_path(path):
            paths.extend(file for file in path.iterdir() if file.is_file())
    if os.path.lexists(directory / "Ark"):
        paths.extend(directory / name for name in ODST_FILES)
    result = {}
    for path in paths:
        name = path.relative_to(directory).as_posix()
        if name not in ODST_FILES:
            payload_name(name)
        if linked_path(path) or not path.is_file():
            raise ValueError(f"Missing or linked payload: {path}")
        result[name] = path
    return result


def seal_rollback(rollback):
    files = {name: file_checksum(path) for name, path in payload(rollback).items()}
    (rollback / RECEIPT).write_text(json.dumps(files, indent=2) + "\n", encoding="utf-8")


def check_rollback(rollback):
    if not rollback.is_dir() or linked_path(rollback):
        raise ValueError("The rollback must be the managed rollback directory")
    files = payload(rollback)
    receipt = rollback / RECEIPT
    config = rollback / "config.toml"
    if linked_path(receipt) or linked_path(config) or not config.is_file():
        raise ValueError("The rollback has a linked settings or receipt file")
    expected = set(files.values()) | {config, receipt}
    folders = {rollback / name for name in (*MAP_FOLDERS, "Ark", "Ark/odst")}
    for path in rollback.rglob("*"):
        if path in folders and path.is_dir() and not linked_path(path):
            continue
        if path not in expected:
            raise ValueError(f"Unexpected file in the rollback: {path}")
    if json.loads(receipt.read_text(encoding="utf-8")) != {
        name: file_checksum(path) for name, path in files.items()
    }:
        raise ValueError("The rollback contains modified payloads")


def require_idle_playtest(current):
    """Refuse installation while a managed game executable is in use."""
    if os.name != "nt":
        return
    environment = dict(os.environ, FORERUNNER_LATEST_EXE=str(current / GAME_EXE),
                       FORERUNNER_CURRENT_EXE=str(current / "halo.exe"),
                       FORERUNNER_ARK_EXE=str(current / "Ark/chupathingy.exe"),
                       FORERUNNER_STABLE_EXE=str(current / STABLE_FILES[0]),
                       FORERUNNER_ODST_EXE=str(current / ODST_FILES[0]))
    command = (
        "$ErrorActionPreference='Stop'; "
        "$paths=@($env:FORERUNNER_LATEST_EXE,$env:FORERUNNER_CURRENT_EXE,$env:FORERUNNER_ARK_EXE,$env:FORERUNNER_ODST_EXE,$env:FORERUNNER_STABLE_EXE); "
        "$active=Get-Process -Name halo,forerunner,forerunner-odst,chupathingy,halo2-stable -ErrorAction SilentlyContinue | "
        "Where-Object {$_.Path -in $paths}; if ($active) { exit 2 }; exit 0"
    )
    result = subprocess.run(["powershell.exe", "-NoProfile", "-NonInteractive", "-Command", command],
                            env=environment, timeout=20, creationflags=subprocess.CREATE_NO_WINDOW,
                            capture_output=True, text=True)
    if result.returncode == 2:
        raise RuntimeError("Latest is running. Save and exit the game before updating.")
    if result.returncode:
        raise RuntimeError("Cannot check whether Latest is running. Update cancelled.")


def check_pooled_megaworld_receipt(receipt, name):
    features = receipt.get("requiredNativeFeatures", [])
    pools = receipt.get("extractionPools")
    extended = isinstance(features, list) and REGIONAL_POOLS_QUANTITIES_FEATURE in features
    has_pools_feature = extended or (isinstance(features, list) and REGIONAL_POOLS_FEATURE in features)
    if pools is None and not has_pools_feature:
        return False
    family = receipt.get("mode")
    if "runtimeMode" in receipt:
        if (not isinstance(features, list) or features.count("mode.identity.v1") != 1
                or not isinstance(family, str) or not re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9._-]{0,62}", family)
                or family in ("campaign", "multiplayer", "extraction", "firefight", "zombieSurvival")):
            raise ValueError(f"Invalid custom Extraction identity: {name}")
        family = receipt["runtimeMode"]
    if (family != "extraction" or receipt.get("scenarioType") != 1
            or not has_pools_feature or not isinstance(pools, list)
            or len(pools) != MEGAWORLD_REGIONS):
        raise ValueError(f"Keep partial Extraction pools in private staging: {name}")

    region_ids = set()
    assigned_rows = {field: set() for field in ("playerStarts", "weapons", "vehicles", "encounters")}
    # Weapons and equipment use the same scenario equipment table.
    assigned_rows["equipment"] = assigned_rows["weapons"]
    minimum_rows = {"playerStarts": 2, "weapons": 3, "vehicles": 1}
    row_limits = {
        "playerStarts": EXTRACTION_POOL_STARTS_MAXIMUM,
        "weapons": EXTRACTION_POOL_ITEM_ROWS_MAXIMUM,
        "equipment": EXTRACTION_POOL_ITEM_ROWS_MAXIMUM,
        "vehicles": EXTRACTION_POOL_ITEM_ROWS_MAXIMUM,
        "encounters": EXTRACTION_POOL_ENCOUNTERS_MAXIMUM,
    }
    if extended:
        minimum_rows.update({"equipment": 0, "encounters": 0})
    for region in pools:
        if not isinstance(region, dict):
            raise ValueError(f"Invalid Extraction pool region: {name}")
        region_id = region.get("regionId")
        if not isinstance(region_id, str) or not region_id.strip() or region_id in region_ids:
            raise ValueError(f"Extraction needs nineteen distinct region identities: {name}")
        region_ids.add(region_id)
        quantities = {}
        if extended:
            bsp_index = region.get("bspIndex")
            if type(bsp_index) is not int or not 0 <= bsp_index < EXTRACTION_POOL_BSPS_MAXIMUM:
                raise ValueError(f"Invalid BSP for Extraction region {region_id}: {name}")
            quantities = region.get("quantities")
            if (not isinstance(quantities, dict)
                    or quantities.keys() != {"weapons", "equipment", "vehicles", "encounters"}
                    or any(type(value) is not int or not 0 <= value <= EXTRACTION_POOL_DRAW_MAXIMUM
                           for value in quantities.values())):
                raise ValueError(f"Invalid draw quantities for Extraction region {region_id}: {name}")
        for field, minimum in minimum_rows.items():
            rows = region.get(field)
            if (not isinstance(rows, list) or len(rows) < max(minimum, quantities.get(field, 0))
                    or any(type(row) is not int or row < 0 for row in rows)
                    or (extended and any(row >= row_limits[field] for row in rows))
                    or (field == "playerStarts" and len(rows) != minimum)
                    or len(set(rows)) != len(rows) or assigned_rows[field].intersection(rows)):
                raise ValueError(f"Missing, invalid, or shared {field} for Extraction region {region_id}: {name}")
            assigned_rows[field].update(rows)
    return True


def playtest_directory(root):
    build = root / "build"
    latest = root / "Latest"
    # Older checkouts use a junction to the original managed directory.
    current = latest.resolve()
    if current not in (latest, build / "windows-playtest-current") or not current.is_dir():
        raise ValueError("Latest must be the managed Windows playtest")
    if linked_path(build) or linked_path(current):
        raise ValueError("Build and the managed playtest must be physical directories")
    return current


def promote(root, stage, pins, *, production_megaworld=False, odst_previous=None, staged_notices=None, ark_guard=None):
    build = root / "build"
    current = playtest_directory(root)
    stage = stage.absolute()
    if stage.parent.resolve() != build or linked_path(stage):
        raise ValueError("Use a fresh disposable stage directly under build")
    if GAME_EXE in pins or linked_path(current / GAME_EXE):
        raise ValueError("The installed forerunner.exe must come from the verified build")
    if stage.resolve() == current or "halo.exe" not in pins:
        raise ValueError("Pin the staged executable")
    for provider, files in (("OpenRemix", OPENREMIX_FILES), ("OpenXR", OPENXR_FILES)):
        provider_pins = set(pins).intersection(files)
        if provider_pins and provider_pins != set(files):
            raise ValueError(f"Include the complete {provider} provider and its license notices")
    complete_pools = False
    # Never admit Ark files from generic --file pins. Only the guarded
    # runtime update has checked both catalogs and the entire offline pair.
    if odst_previous and not set(ODST_FILES).issubset(pins):
        raise ValueError("Both offline ODST files are required")
    for name, digest in pins.items():
        path = stage / (name if odst_previous and name in ODST_FILES else payload_name(name))
        if not re.fullmatch(r"[0-9a-fA-F]{64}", digest) or linked_path(path) or not path.is_file():
            raise ValueError(f"Invalid staged pin: {name}")
        if file_checksum(path) != digest.lower():
            raise ValueError(f"Staged checksum mismatch: {name}")
        if linked_path(current / name):
            raise ValueError(f"Linked playtest destination: {name}")
        if path.suffix.lower() == ".map":
            sidecar = PurePosixPath(name).with_suffix(".spark-mode.json").as_posix()
            if (current / sidecar).is_file() and sidecar not in pins:
                raise ValueError(f"Include the paired Spark mode receipt: {sidecar}")
        if name.endswith(".spark-mode.json"):
            map_name = name.removesuffix(".spark-mode.json") + ".map"
            map_path = current / map_name
            native_digest = pins.get(map_name) or file_checksum(map_path)
            receipt = json.loads(path.read_text(encoding="utf-8"))
            if not isinstance(receipt, dict) or receipt.get("fileName") != PurePosixPath(map_name).name or (
                str(receipt.get("cacheSha256")).lower() != native_digest.lower()
            ):
                raise ValueError(f"Spark receipt does not match the map: {name}")
            complete_pools |= check_pooled_megaworld_receipt(receipt, name)

    if production_megaworld and not complete_pools:
        raise ValueError("Production MegaWorld requires a staged, complete Extraction pool receipt")

    # Replacement files use independent allocations; the rollback uses links.
    reserve = sum((stage / name).stat().st_size for name in pins) + 64 * 1024 ** 2
    reserve += (stage / "halo.exe").stat().st_size
    if reserve > 4 * GIB:
        raise ValueError("Playtest replacement exceeds its 4 GiB scratch allowance")
    with scratch_admission(root, reserve):
        install_payload(root, build, current, stage, pins, odst_previous=odst_previous,
                        staged_notices=staged_notices, ark_guard=ark_guard)


def recovery_identity(path):
    info = path.stat()
    if not info.st_ino or linked_path(path) or not path.is_file():
        raise ValueError(f"Invalid update recovery file: {path}")
    return [info.st_dev, info.st_ino, file_checksum(path)]


def _journal_notices(current, replacement, staged):
    import third_party_notices as notices

    validate_runtime_notices(staged)
    entries = {}
    for dest, (source, previous, digest) in staged.items():
        if dest.parent != current or dest.name not in ("LICENSE.txt", notices.NAME):
            raise ValueError(f"Unexpected notice destination: {dest}")
        old = recovery_identity(dest) if previous is not None else None
        if source is not None:
            # Keep a verified link independent of disposable build staging.
            os.link(source, replacement / dest.name)
            new = recovery_identity(replacement / dest.name)
        else:
            new = old
        if (old and old[2] != previous) or not new or new[2] != digest:
            raise ValueError(f"Notice changed during staging: {dest}")
        entries[dest.name] = [old, new]
    return entries


def _recover_notices(current, replacement, entries, complete, refused):
    # Never follow paths from a recovery record. Validate the whole set
    # before finishing publication after both executables were replaced.
    pending = []
    for name, pair in entries.items():
        if not isinstance(pair, list) or len(pair) != 2 or not pair[1]:
            raise ValueError(refused)
        old, new = pair
        dest, source = current / name, replacement / name
        actual = recovery_identity(dest) if os.path.lexists(dest) else None
        if os.path.lexists(source) and recovery_identity(source) != new:
            raise ValueError(refused)
        if actual == (new if complete else old):
            continue
        if not complete or actual != old or not source.is_file():
            raise ValueError(refused)
        pending.append((source, dest, old, new))
    for source, dest, old, new in pending:
        if recovery_identity(source) != new:
            raise ValueError(refused)
        if old is None:
            os.link(source, dest)
        elif recovery_identity(dest) == old:
            os.replace(source, dest)
        else:
            raise ValueError(refused)
        if recovery_identity(dest) != new:
            raise ValueError(refused)


def recover_executables(root):
    """Recover a verified executable pair and its associated notices under both leases."""
    import third_party_notices as notices
    current = playtest_directory(root)
    work = root / "build/playtest-promotion"
    rollback, replacement = work / "rollback", work / "replacement"
    marker = work / "executables.json"
    names = ("halo.exe", GAME_EXE)
    refused = f"Inspect the interrupted installation in {work}. Files are missing or changed."
    if (linked_path(work) or not work.is_dir() or set(work.iterdir()) != {rollback, replacement, marker}
            or linked_path(marker) or not marker.is_file() or linked_path(replacement)
            or not replacement.is_dir() or linked_path(rollback) or not rollback.is_dir()):
        raise ValueError(refused)
    originals = {*names, "SDL3.dll", "config.toml", RECEIPT}
    if {p.name for p in rollback.iterdir()} != originals:
        raise ValueError(refused)
    require_idle_playtest(current)
    check_rollback(rollback)
    record = json.loads(marker.read_text(encoding="ascii"))
    if not isinstance(record, dict) or record.get("original") != {
            name: recovery_identity(rollback / name) for name in originals}:
        raise ValueError(refused)
    entries = record.get("notices", {})
    if (not isinstance(entries, dict) or set(entries) - {"LICENSE.txt", notices.NAME}
            or {p.name for p in replacement.iterdir()} - set(names) - set(entries)):
        raise ValueError(refused)
    complete = _restore_executable_pair(current, rollback, replacement, record, refused)
    _recover_notices(current, replacement, entries, complete, refused)
    # Notice publication can span several replacements. Recheck the installed
    # set before releasing recovery files, including same-byte owner swaps.
    expected = record["candidate" if complete else "original"]
    for name in (*names, "SDL3.dll", *entries):
        target = current / name
        actual = recovery_identity(target) if os.path.lexists(target) else None
        if name in entries:
            wanted = entries[name][1 if complete else 0]
        elif name == "SDL3.dll":
            wanted = record["original"][name]
        else:
            wanted = expected[name]
        if actual != wanted:
            raise ValueError(refused)
    # The pair is now consistent. Only remove known staging files.
    for name in (*names, *entries):
        (replacement / name).unlink(missing_ok=True)
    for name in originals:
        (rollback / name).unlink()
    replacement.rmdir()
    rollback.rmdir()
    marker.unlink()
    work.rmdir()


def _restore_executable_pair(current, rollback, replacement, record, refused):
    # Inspect both names after the idle check, including the unmodified peer.
    names = ("halo.exe", GAME_EXE)
    installed = []
    candidates = {}
    pending_restore = None
    consumed = None
    for name in names:
        target = current / name
        if linked_path(target) or not target.is_file():
            raise ValueError(refused)
        staged = replacement / name
        if not target.samefile(rollback / name):
            if os.path.lexists(staged):
                # Recovery itself may have stopped between link and replace.
                # Only the exact original hard link is safe to resume.
                if linked_path(staged) or not staged.samefile(rollback / name):
                    raise ValueError(refused)
                pending_restore = name
            installed.append(name)
            staged = target
        elif not os.path.lexists(staged):
            # An atomic restore consumes the staged hard link. A second
            # interruption can leave both originals and one unused candidate.
            if consumed is not None:
                raise ValueError(refused)
            consumed = name
            continue
        candidates[name] = recovery_identity(staged)
    if consumed:
        saved = record.get("candidate")
        prior = saved.get(consumed) if isinstance(saved, dict) else None
        if installed or not isinstance(prior, list) or len(prior) != 3:
            raise ValueError(refused)
        candidates[consumed] = prior
    if ((pending_restore and installed != [pending_restore]) or
            record.get("candidate") != candidates or candidates[names[0]][2] != candidates[names[1]][2]
            or not (current / "SDL3.dll").samefile(rollback / "SDL3.dll")):
        raise ValueError(refused)
    if len(installed) == 1:
        name = installed[0]
        target = current / name
        peer = next(other for other in names if other != name)
        restore = replacement / name
        if pending_restore is None:
            os.link(rollback / name, restore)
        try:
            # The destination or its peer can change while preparing the
            # restore link. Never replace an owner file or discard its backup.
            if (recovery_identity(restore) != record["original"][name]
                    or recovery_identity(current / peer) != record["original"][peer]
                    or recovery_identity(target) != candidates[name]):
                raise ValueError(refused)
            os.replace(restore, target)
        except (OSError, ValueError):
            # A sharing violation must leave the same transaction retryable.
            if restore.is_file() and not linked_path(restore) and restore.samefile(rollback / name):
                restore.unlink()
            raise
        print("Restored the original Latest executable pair after an interrupted update.", flush=True)
    return len(installed) == len(names)


def install_payload(root, build, current, stage, pins, *, odst_previous=None, staged_notices=None, ark_guard=None):
    # Rollback belongs only to this transaction, never a second installation.
    if current != playtest_directory(root) or build != root / "build":
        raise ValueError("Only Latest may receive a release")
    temporary = build / "playtest-promotion"
    try:
        temporary.mkdir()
    except FileExistsError as exc:
        raise ValueError(f"Another installation is active or interrupted. Preserve {temporary} "
                         "and check its rollback before retrying.") from exc
    replacement = temporary / "replacement"
    rollback = temporary / "rollback"
    installed = {}
    recoverable = True
    try:
        for name, digest in pins.items():
            target = replacement / name
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(stage / name, target)
            if file_checksum(target) != digest.lower():
                raise ValueError(f"Staged file changed while copying: {name}")

        # Spark discovery and old shortcuts still open halo.exe. Windows hard
        # links share file attributes, so hide only an independent legacy copy.
        legacy = replacement / "halo.exe"
        shutil.copyfile(legacy, replacement / GAME_EXE)
        if file_checksum(replacement / GAME_EXE) != pins["halo.exe"].lower():
            raise ValueError("Installed executable checksum mismatch")
        if os.name == "nt":
            import ctypes
            import stat
            if not ctypes.windll.kernel32.SetFileAttributesW(
                    str(legacy), legacy.stat().st_file_attributes | stat.FILE_ATTRIBUTE_HIDDEN):
                raise ctypes.WinError()

        # Only back up potential replacements. The native checks have already
        # validated the installed map pairs. The loader and old compatibility
        # executable remain mandatory for the existing rollback verifier.
        destinations = {**pins, GAME_EXE: pins["halo.exe"]}
        # The bundled index is only a default. A user may have installed one
        # while the candidate was being built or tested.
        if os.path.lexists(current / MAP_INDEX):
            destinations.pop(MAP_INDEX, None)
        files = {}
        for name in dict.fromkeys(("halo.exe", "SDL3.dll", *destinations)):
            file = current / (name if odst_previous and name in ODST_FILES else payload_name(name))
            if linked_path(file):
                raise ValueError(f"Linked installation target: {file}")
            if name == MAP_INDEX:
                continue  # Always publish the default with create-only semantics.
            if os.path.lexists(file) or name in ("halo.exe", "SDL3.dll"):
                if not file.is_file():
                    raise ValueError(f"Missing or invalid installation file: {file}")
                files[name] = file
        require_idle_playtest(current)
        for name, file in files.items():
            backup = rollback / name
            backup.parent.mkdir(parents=True, exist_ok=True)
            os.link(file, backup)
        config = current / "config.toml"
        if linked_path(config) or not config.is_file():
            raise ValueError("The installed playtest config is missing or linked")
        shutil.copyfile(config, rollback / "config.toml")
        seal_rollback(rollback)
        check_rollback(rollback)
        # A plain executable refresh can be recovered without guessing which
        # maps, providers or new files belong to an interrupted installation.
        if set(destinations) == {"halo.exe", GAME_EXE} and GAME_EXE in files:
            record = dict(original={p.name: recovery_identity(p) for p in rollback.iterdir()},
                          candidate={name: recovery_identity(replacement / name) for name in destinations})
            if any(identity[2] != pins["halo.exe"].lower() for identity in record["candidate"].values()):
                raise ValueError("An executable changed after staging. Retry the update.")
            if staged_notices:
                record["notices"] = _journal_notices(current, replacement, staged_notices)
            with (temporary / "executables.json").open("x", encoding="ascii") as marker:
                json.dump(record, marker)
                marker.flush()
                os.fsync(marker.fileno())
        # Check again after preparing the rollback. A client may have
        # started while a large map was being copied or verified.
        require_idle_playtest(current)
        for name, digest in (odst_previous or ark_guard or {}).items():
            original = current / name
            if digest is None:
                if os.path.lexists(original):
                    raise ValueError(f"Ark component appeared during validation: {name}")
            elif linked_path(original) or not original.is_file() or file_checksum(original) != digest:
                raise ValueError(f"Installed file changed during Ark validation: {name}")
        for name in destinations:
            target = current / name
            target.parent.mkdir(parents=True, exist_ok=True)
            staged = (replacement / name).stat()
            if linked_path(target):
                raise ValueError(f"Linked installation target: {target}")
            if name in files:
                if not target.samefile(rollback / name):
                    raise ValueError(f"Installation file changed after backup: {name}. Retry the update.")
                os.replace(replacement / name, target)
            else:
                # Never overwrite a new file without a rollback copy.
                try:
                    os.link(replacement / name, target)
                except FileExistsError as exc:
                    if name == MAP_INDEX:
                        continue
                    raise ValueError(f"New file appeared during installation: {name}. Retry the update.") from exc
            installed[name] = staged
        for name in installed:
            expected = destinations[name]
            target = current / name
            if linked_path(target) or file_checksum(target) != expected.lower():
                raise ValueError(f"Post-install verification failed for {name}. Restoring previous files.")
        # Keep the original binaries until notice publication and readback succeed.
        if staged_notices:
            install_runtime_notices(staged_notices)
    except BaseException:
        # One locked or externally replaced file must not prevent restoring
        # the remaining payload. Keep the sealed originals for manual recovery.
        failures = []
        for name in reversed(installed):
            target = current / name
            try:
                if linked_path(target) or not os.path.samestat(target.stat(), installed[name]):
                    raise OSError("destination changed during promotion")
                if name in files:
                    copy = replacement / name
                    os.link(rollback / name, copy)
                    os.replace(copy, target)
                else:
                    target.unlink()
            except OSError as error:
                failures.append(f"{name}: {error}")
        if failures:
            recoverable = False
            raise RuntimeError(f"Restore the interrupted promotion from {temporary}. " + "; ".join(failures))
        raise
    finally:
        if recoverable and temporary.resolve().parent == build and not linked_path(temporary):
            shutil.rmtree(temporary)
    print(current / GAME_EXE)


def installed_acceptance_maps(current):
    # A partial update must fail staging instead of quietly testing an older map.
    def present(name):
        return any(os.path.lexists(current / "mcc_maps" / (name + suffix))
                   for suffix in (".map", ".spark-mode.json"))

    integrated = "megaworld_19_extraction_supply"
    enhanced = "zombie_apocalypse_enhanced_kit"
    maps = [integrated if present(integrated) else "megaworld_19_playtest",
            "zombie_apocalypse_restored"]
    if present(enhanced):
        maps.append(enhanced)
    return maps


def validate_installed_pairs(executable, data, maps):
    """Use the same native admission for installed and staged revisions."""
    env = {k: v for k, v in os.environ.items() if not k.upper().startswith("HALO_")}
    env.update(HALO_NET_ONLINE="false", HALO_UPDATE_AUTO="false", HALO_CRASH_REPORTS="no")
    records = {}
    for name in maps:
        cache = data / "mcc_maps" / (name + ".map")
        mode = cache.with_suffix(".spark-mode.json")
        for source in (cache, mode):
            if linked_path(source) or not source.is_file():
                raise ValueError(f"Missing or linked {source}. Install the matching Spark pair together.")
        check = subprocess.run([str(executable), "--spark-check-map", str(cache)],
                               cwd=executable.parent, env=env, capture_output=True, timeout=45,
                               creationflags=subprocess.CREATE_NO_WINDOW if os.name == "nt" else 0)
        if check.returncode:
            detail = (check.stderr or check.stdout).decode(errors="replace").strip()
            raise ValueError(f"{name}: native admission failed. {detail}")
        receipt = json.loads(check.stdout)
        family = receipt.get("runtimeMode", receipt.get("mode"))
        expected = {"zombie_apocalypse_restored": "zombieSurvival",
                    "zombie_apocalypse_enhanced_kit": "firefight"}.get(name, "extraction")
        if family != expected:
            raise ValueError(f"{name}: expected {expected}, received {family}")
        records[name] = dict(receipt=receipt, map=file_checksum(cache), mode=file_checksum(mode))
    return records


def installed_ark(current, capabilities, *, odst_root=None):
    """Read the optional package once for all advertised modes, without launching it."""
    modes = [c for c in capabilities.get("compatibility_components", ())
             if c.get("path") == "Ark/chupathingy.exe" and c.get("provider") == "ChupathingyCE"]
    if not modes:
        return {"status": "unsupported"}
    component = modes[0]
    fields = ("revision", "sha256", "sdl_sha256", "license_sha256", "notices_sha256")
    # Older discovery v1 catalogs omit both documentation pins.
    pinned_docs = any(key in c for c in modes for key in fields[-2:])
    if pinned_docs and any(not c.get(key) for c in modes for key in fields[-2:]):
        raise ValueError("Incomplete Ark license and notices identities")
    if any(any(c.get(key) != component.get(key) for key in fields) for c in modes):
        raise ValueError("Inconsistent Ark component identities in the runtime catalog")
    folder = current / "Ark"
    if not os.path.lexists(folder):
        return {"status": "absent"}
    issues = []
    hashes = {}
    for relative, key in ARK_FILES.items():
        path = current / relative
        name = path.name
        if linked_path(path) or not path.is_file() or not path.stat().st_size:
            issues.append(f"Missing, empty or linked Ark/{name}")
        elif pinned_docs or key not in fields[-2:]:
            hashes[key] = file_checksum(path)
            if key == "sha256" and pinned_docs and hashes[key] == component.get("legacy_sha256"):
                alternate = {k: component.get("legacy_" + k) for k in ("revision", "sha256", "notices_sha256")}
                if not all(alternate.values()) or any(
                        c.get("legacy_" + k) != v for c in modes for k, v in alternate.items()):
                    raise ValueError("Inconsistent legacy Ark identities in the runtime catalog")
                component = dict(component, **alternate)
            if hashes[key] != component.get(key):
                issues.append(f"Ark/{name} differs from the runtime pin")
    if any(os.path.lexists(current / name) for name in STABLE_FILES):
        stable = next((m.get("stable_component") for m in modes if m["mode"] == "halo2"), None) or {}
        for name, key in zip(STABLE_FILES, ("sha256", "notices_sha256")):
            path = current / name
            if linked_path(path) or not path.is_file() or file_checksum(path) != stable.get(key):
                issues.append(f"{name} missing or differs from the Halo 2 stable pin")
            else:
                hashes["stable_" + key] = stable[key]
    odst = next((mode for mode in modes if mode["mode"] == "halo3odst"), {})
    offline = odst.get("offline_component")
    if offline is not None and not isinstance(offline, dict):
        raise ValueError("Invalid offline Ark component")
    # Older catalogs numbered Firefight only. Once the companion itself
    # has a patch number it must agree with every consumer of that binary.
    if offline and "patch_level" in offline:
        level = offline["patch_level"]
        firefight = odst.get("offline_firefight")
        if (type(level) is not int or level < 1 or
                (firefight is not None and (not isinstance(firefight, dict)
                 or type(firefight.get("patch_level")) is not int or firefight["patch_level"] != level))):
            raise ValueError("Inconsistent Ark offline patch level")
    # One companion supplies the offline title and both optional preview
    # modes. Reject contradictory catalogs before trusting its file hashes.
    for mode in modes:
        if "preview_component" not in mode:
            continue
        preview = mode["preview_component"]
        if (mode["mode"] not in ("halo2", "halo3") or not isinstance(preview, dict)
                or not offline or preview.get("notices") != ODST_FILES[1]
                or ("patch_level" in preview and type(preview["patch_level"]) is not int)
                or preview.get("patch_level") != offline.get("patch_level")
                or any(not offline.get(key) or preview.get(key) != offline[key]
                       for key in ("path", "revision", "sha256", "notices_sha256"))):
            raise ValueError("Inconsistent Ark Preview component identities")
    if offline:
        # The host package, SDL and licenses must still come from Latest
        # even when validating a staged private child against a new catalog.
        path, notices = ((odst_root or current) / name for name in ODST_FILES)
        if offline.get("path") != ODST_FILES[0] or offline.get("sdl_sha256") != component.get("sdl_sha256"):
            raise ValueError("ODST component does not match the Ark package")
        if not os.path.lexists(path) and os.path.lexists(notices):
            issues.append("Offline ODST notices present without the matching executable")
        if os.path.lexists(path):
            if linked_path(path) or not path.is_file() or not 0 < path.stat().st_size <= 256 * 1024**2:
                issues.append("Invalid offline ODST executable")
            else:
                hashes["odst_sha256"] = file_checksum(path)
                if hashes["odst_sha256"] != offline.get("sha256"):
                    issues.append("Offline ODST executable differs from the runtime pin")
            if linked_path(notices.parent) or linked_path(notices) or not notices.is_file() or not notices.stat().st_size:
                issues.append("Missing or linked ODST notices")
            else:
                hashes["odst_notices_sha256"] = file_checksum(notices)
                if hashes["odst_notices_sha256"] != offline.get("notices_sha256"):
                    issues.append("Offline ODST notices differ from the runtime pin")
    return dict(status="mismatch" if issues else "verified", issues=issues,
                documentationVerified=pinned_docs and all(hashes.get(k) == component[k] for k in fields[-2:]),
                expectedRevision=component["revision"], modes=[c["mode"] for c in modes], **hashes)


def check_installed(root):
    from spark_runtime import discover

    current = playtest_directory(root)
    primary, legacy = current / GAME_EXE, current / "halo.exe"
    for source in (primary, legacy, current / "SDL3.dll"):
        if linked_path(source) or not source.is_file():
            raise ValueError(f"Missing or linked installation file: {source}")
    digest = file_checksum(primary)
    if file_checksum(legacy) != digest:
        raise ValueError("Latest executable versions differ. Run Update Latest.bat before testing.")
    capabilities = discover(primary)
    if "--spark-check-map" not in capabilities.get("process_entrypoints", ()):
        raise ValueError("Installed runtime does not support Spark map validation")
    maps = installed_acceptance_maps(current)
    records = validate_installed_pairs(primary, current, maps)
    return dict(runtime=str(primary), build=capabilities["build"], executableSha256=digest,
                compatibilitySha256=digest, sdlSha256=file_checksum(current / "SDL3.dll"),
                nativeFeatures=capabilities["native_features"], pairs=records,
                arkPackage=installed_ark(current, capabilities))


def update_source(root):
    import third_party_notices as notices
    from forerunner_build import git
    revision = git(root, "rev-parse", "HEAD").decode("ascii").strip()
    inputs = ("port", "source", "server", "tools", "configure.py")
    changes = git(root, "diff", "--no-ext-diff", "--no-textconv", "--binary", revision, "--", *inputs)
    digest = hashlib.sha256(changes)
    # Include the exact files the offline credits renderer consumes. Git can
    # normalize line endings and the standalone LICENSE is copied verbatim.
    extra = {path.relative_to(notices.ROOT).as_posix().encode("utf-8") for path in notices.inputs()}
    extra.add(b"LICENSE")
    # Untracked source files and patches are absent from git diff.
    extra.update(git(root, "ls-files", "-z", "--others", "--exclude-standard", "--", *inputs).split(b"\0"))
    base = Path(root).resolve()
    for name in sorted(extra - {b""}):
        path = base / name.decode("utf-8")
        if linked_path(path) or not path.is_file() or base not in path.resolve().parents:
            raise ValueError(f"Unsafe or missing build input: {path}")
        digest.update(b"\0" + name + b"\0" + bytes.fromhex(file_checksum(path)))
    return revision, digest.hexdigest()


def update_windows64(root, ninja, *, odst_payload=None):
    """One lease, with the existing CPU build and GPU smoke guards kept separate."""
    from forerunner_build import executable_path, incremental_build, latest_update_lease
    source = update_source(root)
    with latest_update_lease():
        require_idle_playtest(playtest_directory(root))
        if os.path.lexists(root / "build/playtest-promotion"):
            with scratch_admission(root, 1024 * 1024):
                recover_executables(root)
        if update_source(root) != source:
            raise ValueError("Source changed while waiting for Latest. Restart the update.")
        if incremental_build("windows64", executable_path(ninja, "ninja"), min(os.cpu_count() or 1, 4)):
            raise RuntimeError("Windows64 compilation failed. Latest was not changed.")
        verify_and_install_windows64(root, source=source, odst_payload=odst_payload)


def built_openremix_files(build, provider_sha=None):
    import third_party_notices as notices

    # The reviewed provider is built separately so the shared SDK/cache can
    # still reproduce the installed version. Never select it by presence alone.
    isolated = build / "qa-remix-0014"
    if provider_sha == notices.OPENREMIX_0014_SHA256 and os.path.lexists(isolated):
        if linked_path(isolated) or not isolated.is_dir():
            raise ValueError("OpenRemix staging must be a physical directory")
        return {name: isolated / name for name in OPENREMIX_FILES}
    provider = build / "openremix-win64"
    checkout = provider / "OpenRemix-13c3a1001be4d5eb40a8037c136ca6efca8461eb"
    return dict(zip(OPENREMIX_FILES, (provider / "output/src/native/remix.dll", checkout / "LICENSE",
                                      checkout / "ThirdPartyLicenses.txt")))


# Private comparison build. Keep out of the release list until rendered acceptance.
PRIVATE_FILTERED_PROVIDER = "b17d7d4ce8ff5c79a656ad5961b54b1aab3a3b00a1f0085b25601ae5c13ac3cc"


def verify_openremix_notices(pins, *, promotion=False):
    import third_party_notices as notices

    filtered = pins.get("remix.dll") == PRIVATE_FILTERED_PROVIDER
    if filtered and promotion:
        raise ValueError("OpenRemix 0015 is private pending rendered acceptance")
    if filtered or pins.get("remix.dll") == notices.OPENREMIX_0014_SHA256:
        for name, digest in notices.OPENREMIX_0014_DOCUMENTS.items():
            if pins.get(name) != digest:
                raise ValueError(f"OpenRemix {'0015' if filtered else '0014'} notice mismatch: {name}")


def stage_runtime_notices(current, stage, revision, provider_sha=None):
    """Collect the same license texts as native Win64 packages, under the update lease."""
    import third_party_notices as notices

    if not re.fullmatch(r"[0-9a-f]{8,40}", revision):
        raise ValueError("Expected a verified runtime revision for the license notices")
    features = ["sdl3", "bgfx", "vulkan", "spirv-cross"]
    provider = current / OPENREMIX_FILES[0]
    if not provider_sha and provider.is_file() and not linked_path(provider):
        provider_sha = file_checksum(provider)
    if provider_sha in notices.OPENREMIX_NOTICE_HASHES:
        features.append("openremix-win64")
    body = notices.render("game", features, revision=revision).encode("utf-8")
    marker = b"\nForerunner private notice digest: "
    documents = {"LICENSE.txt": (ROOT / "LICENSE").read_bytes(),
                 notices.NAME: body + marker + hashlib.sha256(body).hexdigest().encode("ascii") + b"\n"}
    staged = {}
    for name, content in documents.items():
        destination = current / name
        previous = None
        if os.path.lexists(destination):
            if linked_path(destination) or not destination.is_file() or destination.stat().st_size > 16 * 1024**2:
                raise ValueError(f"Preserving unrecognized notice file: {destination}")
            before = destination.read_bytes()
            if before == content:
                digest = hashlib.sha256(before).hexdigest()
                staged[destination] = (None, digest, digest)
                continue
            payload, sep, checksum = before.rpartition(marker)
            if (name != notices.NAME or not sep or not payload.startswith(b"THIRD-PARTY NOTICES\n")
                    or checksum != hashlib.sha256(payload).hexdigest().encode("ascii") + b"\n"):
                raise ValueError(f"Preserving an existing or edited notice: {destination}")
            previous = hashlib.sha256(before).hexdigest()
        candidate = stage / name
        with candidate.open("xb") as f:
            f.write(content)
        staged[destination] = (candidate, previous, hashlib.sha256(content).hexdigest())
    return staged


def validate_runtime_notices(staged):
    """Check the entire notice set before promoting binaries or publishing documents."""
    for destination, (candidate, previous, digest) in staged.items():
        if linked_path(destination) or (previous is None and os.path.lexists(destination)):
            raise ValueError(f"Preserving changed notice: {destination}")
        if previous is not None and (not destination.is_file() or file_checksum(destination) != previous):
            raise ValueError(f"Preserving changed notice: {destination}")
        if candidate is not None and (linked_path(candidate) or not candidate.is_file()
                                      or file_checksum(candidate) != digest):
            raise ValueError(f"License material changed during validation: {destination}")


def install_runtime_notices(staged):
    """Publish notices together, preserving edits made during publication."""
    validate_runtime_notices(staged)
    published = []
    try:
        for destination, (candidate, previous, digest) in staged.items():
            if candidate is None:
                continue
            if linked_path(destination) or linked_path(candidate) or file_checksum(candidate) != digest:
                raise ValueError(f"License material changed during validation: {destination}")
            identity = candidate.stat()
            backup = None
            if previous is None:
                os.link(candidate, destination)
            else:
                backup = candidate.with_name(candidate.name + ".previous")
                os.link(destination, backup)
                # The disposable stage owns this link until its normal cleanup.
                if (linked_path(backup) or file_checksum(backup) != previous
                        or linked_path(destination) or not backup.samefile(destination)):
                    raise ValueError(f"Preserving changed notice: {destination}")
                os.replace(candidate, destination)
            published.append((destination, identity, digest, backup))
            if file_checksum(destination) != digest:
                raise ValueError(f"Notice readback failed: {destination}")
    except BaseException:
        failures = []
        for destination, identity, digest, backup in reversed(published):
            try:
                if (linked_path(destination) or not os.path.samestat(destination.stat(), identity)
                        or file_checksum(destination) != digest):
                    raise OSError("notice changed after publication")
                if backup is None:
                    destination.unlink()
                else:
                    if linked_path(backup) or file_checksum(backup) != staged[destination][1]:
                        raise OSError("notice backup changed")
                    os.replace(backup, destination)
            except OSError as exc:
                failures.append(f"{destination}: {exc}")
        if failures:
            raise RuntimeError("Notice recovery needs attention. " + "; ".join(failures))
        raise


def verify_and_install_windows64(root, *, source=None, odst_payload=None):
    """Smoke the exact executable against the installed maps before promotion."""
    from mcc_native_smoke import run_smoke
    from net_compare import qa_batch

    build = root / "build"
    current = playtest_directory(root)
    maps = installed_acceptance_maps(current)
    require_idle_playtest(current)
    # Settings and saves alone do not constitute a runtime. Track absent
    # package files too, in case a recovery finishes during the smoke run.
    ark_guard = dict.fromkeys((*ARK_FILES, *ODST_FILES, *STABLE_FILES))
    installed = {name for name in ark_guard if os.path.lexists(current / name)}
    has_odst = ODST_FILES[0] in installed
    if has_odst != (ODST_FILES[1] in installed):
        raise ValueError("Incomplete Ark ODST executable and notices pair. Restore the matching files first.")
    if odst_payload is not None and (os.name != "nt" or not has_odst or source is None):
        raise ValueError("ODST updates require a pinned Windows build and an existing offline component")
    with ExitStack() as cleanup:
        with qa_batch(root, "update smoke") as watch, scratch_admission(root, 2 * GIB):
            stage = Path(cleanup.enter_context(TemporaryDirectory(prefix="update-latest-", dir=build)))
            data = stage / "data"
            (data / "maps").mkdir(parents=True)
            (data / "mcc_maps").mkdir()
            sources = [
                (build / "windows64" / "halo.exe", stage / "halo.exe"),
                (current / "SDL3.dll", stage / "SDL3.dll"),
                (current / "maps" / "ui.map", data / "maps" / "ui.map"),
            ]
            if odst_payload is not None:
                for name in ODST_FILES:
                    artifact = Path(odst_payload) / Path(name).name
                    if linked_path(artifact) or not artifact.is_file() or not 0 < artifact.stat().st_size <= 256 * 1024**2:
                        raise ValueError(f"Missing or invalid ODST update file: {artifact}")
                    (stage / name).parent.mkdir(parents=True, exist_ok=True)
                    sources.append((artifact, stage / name))
            # Only an explicitly pinned provider release replaces the installed DLL.
            provider_pin = os.environ.get("FORERUNNER_OPENREMIX_SHA256", "").lower()
            if provider_pin:
                sources.extend((path, stage / name) for name, path in built_openremix_files(build, provider_pin).items())
            # Fresh installs need the approved list even with torrents disabled.
            # Leave an owner-supplied index intact.
            add_index = not os.path.lexists(current / MAP_INDEX)
            if add_index:
                sources.append((build / "windows64" / MAP_INDEX, stage / MAP_INDEX))
            for name in maps:
                for suffix in (".map", ".spark-mode.json"):
                    relative = Path("mcc_maps") / (name + suffix)
                    sources.append((current / relative, data / relative))
            for artifact, target in sources:
                if not artifact.is_file() or linked_path(artifact):
                    raise ValueError(f"Missing or linked smoke input: {artifact}")
                shutil.copyfile(artifact, target)

            pins = {"halo.exe": file_checksum(stage / "halo.exe")}
            if source is not None or installed:
                from spark_runtime import discover
                candidate = discover(stage / "halo.exe")
            if source is not None:
                commit = candidate["build"].get("commit", "")
                if (not isinstance(commit, str) or not re.fullmatch(r"[0-9a-f]{8,40}", commit)
                        or not source[0].startswith(commit) or update_source(root) != source):
                    raise ValueError("Staged runtime and source revision differ. Rebuild before installing.")
                print(f"Latest candidate {commit} SHA-256 {pins['halo.exe']}", flush=True)
            promotion = {}
            if installed:
                replacement = installed_ark(current, candidate, odst_root=stage if odst_payload is not None else None)
                if replacement["status"] != "verified":
                    raise ValueError("Ark package does not match the candidate runtime. Check the installed files and notices.")
                if has_odst and "odst_sha256" not in replacement:
                    raise ValueError("ODST does not match the candidate runtime. Supply --install-ark-odst with its matching offline build "
                                     "and notices and check the Ark package.")
                if odst_payload is not None:
                    for name in (GAME_EXE, "halo.exe"):
                        if linked_path(current / name) or not (current / name).is_file():
                            raise ValueError(f"Missing or linked installation file: {name}")
                    digest = file_checksum(current / GAME_EXE)
                    if file_checksum(current / "halo.exe") != digest:
                        raise ValueError("Latest executable versions differ. ODST update cancelled.")
                    previous = installed_ark(current, discover(current / GAME_EXE))
                    if previous["status"] != "verified" or "odst_sha256" not in previous:
                        raise ValueError("Installed ODST does not match the current runtime. Update cancelled.")
                    promotion["odst_previous"] = {
                        GAME_EXE: digest, "halo.exe": digest,
                        ODST_FILES[0]: previous["odst_sha256"], ODST_FILES[1]: previous["odst_notices_sha256"],
                        "Ark/chupathingy.exe": previous["sha256"], "Ark/SDL3.dll": previous["sdl_sha256"],
                        **{"Ark/" + name: file_checksum(current / "Ark" / name)
                           for name in ("LICENSE.txt", "THIRD-PARTY-NOTICES.txt")},
                    }
                    pins[ODST_FILES[0]] = replacement["odst_sha256"]
                    pins[ODST_FILES[1]] = replacement["odst_notices_sha256"]
                else:
                    for name, key in ARK_FILES.items():
                        # Older discovery catalogs omit documentation hashes.
                        ark_guard[name] = replacement.get(key) or file_checksum(current / name)
                    ark_guard[STABLE_FILES[0]] = replacement.get("stable_sha256")
                    ark_guard[STABLE_FILES[1]] = replacement.get("stable_notices_sha256")
                    if has_odst:
                        ark_guard[ODST_FILES[0]] = replacement["odst_sha256"]
                        ark_guard[ODST_FILES[1]] = replacement["odst_notices_sha256"]
            if odst_payload is None:
                promotion["ark_guard"] = ark_guard
            if provider_pin:
                pins.update((name, file_checksum(stage / name)) for name in OPENREMIX_FILES)
                if pins["remix.dll"].lower() != provider_pin:
                    raise ValueError("Staged OpenRemix DLL differs from the validated build")
                verify_openremix_notices(pins, promotion=True)
                import third_party_notices
                if provider_pin == third_party_notices.OPENREMIX_0014_SHA256:
                    if source is None:
                        raise ValueError("OpenRemix 0014 requires a revision-checked Windows build")
                    tracing = discover(stage / "halo.exe", authoring=True).get("world_tracing", {})
                    if not all(tracing.get(key) is True for key in (
                            "rgb_mask_binding_compiled", "specular_tint_binding_compiled")):
                        raise ValueError("Rebuild the Win64 client with RGB masks and specular tint support")
            dependencies = {
                current / "SDL3.dll": file_checksum(stage / "SDL3.dll"),
                current / "maps/ui.map": file_checksum(data / "maps/ui.map"),
            }
            tested = validate_installed_pairs(stage / "halo.exe", data, maps)
            for name, pair in tested.items():
                print(f"{name} map={pair['map']} mode={pair['mode']}", flush=True)

            if add_index:
                pins[MAP_INDEX] = file_checksum(stage / MAP_INDEX)
                if pins[MAP_INDEX] != file_checksum(root / "port/assets/network" / MAP_INDEX):
                    raise ValueError("Staged approved map list differs from the bundled index")
            staged_notices = (stage_runtime_notices(current, stage, source[0], provider_pin)
                              if source is not None else {})
            output = stage / "smoke"
            scratch = output / "scratch"
            scratch.mkdir(parents=True)
            args = SimpleNamespace(executable=stage / "halo.exe", data_root=data,
                                   output=output, scratch=scratch, maps=maps,
                                   seconds=30, port=23251, writer=None,
                                   headless=watch is not None and not watch.graphics,
                                   update_watch=watch)
            if run_smoke(args):
                raise RuntimeError("Native startup checks failed. See diagnostics above.")
            if installed_acceptance_maps(current) != maps or validate_installed_pairs(
                    stage / "halo.exe", current, maps) != tested:
                raise ValueError("Installed Spark content changed during testing. Update cancelled.")
        for path, digest in dependencies.items():
            if linked_path(path) or not path.is_file() or file_checksum(path) != digest:
                raise ValueError(f"Installed content changed during validation: {path}. Restart Update Latest.")
        if source is not None and update_source(root) != source:
            raise ValueError("Source changed during validation. Latest was not changed.")
        validate_runtime_notices(staged_notices)
        if staged_notices:
            promotion["staged_notices"] = staged_notices
        promote(root, stage, pins, **promotion)


def launch_private_extraction(root, manifest, export=None, renderer="gl", lighting=False):
    """Pin the runtime for both the bundled trial and editor exports."""
    receipt = json.loads(manifest.read_text(encoding="utf-8"))
    revision = receipt.get("runtimeRevision", "") if isinstance(receipt, dict) else ""
    if not isinstance(revision, str) or not re.fullmatch(r"[0-9a-f]{40}", revision):
        raise ValueError("Supply the full candidate runtime source revision")
    fixed = {"runtime": GAME_EXE, "sdl": "SDL3.dll", "ui": "maps/ui.map"}
    fixed.update((name, name) for name in (*OPENXR_FILES, *OPENREMIX_FILES) if name in receipt)
    if export is None:
        fixed.update(map=None, mode=None)
    for key in fixed:
        item = receipt.get(key)
        if (not isinstance(item, dict) or not isinstance(item.get("path"), str)
                or not isinstance(item.get("sha256"), str)
                or not re.fullmatch(r"[0-9a-f]{64}", item["sha256"])):
            raise ValueError(f"Supply the candidate {key} path and SHA-256")
    path = export if export is not None else root / receipt["map"]["path"]
    launch_spark_map(root, path, renderer, lighting, receipt, fixed)


def spark_campaign_inputs(path, sources, inputs, parsed):
    """Stage only the flat chapter files written by Spark install_campaign_set."""
    folder = path.absolute().parent
    if not re.fullmatch(r"[a-zA-Z0-9][a-zA-Z0-9_-]{0,21}", folder.name) or linked_path(folder):
        raise ValueError("Choose CampaignInfo.json in the original Spark campaign directory")

    def add(key, name):
        source = folder / name
        if linked_path(source) or not source.is_file():
            raise ValueError(f"Missing or linked campaign file: {source}")
        sources[key] = source
        inputs[key] = f"mcc_maps/{folder.name}/{name}"
        return source

    def document(key, name):
        source = add(key, name)
        if source.stat().st_size > 256 * 1024:
            raise ValueError(f"Campaign metadata exceeds 256 KiB: {source}")
        try:
            data = source.read_bytes()
            parsed[key] = hashlib.sha256(data).hexdigest()
            value = json.loads(data.decode("utf-8-sig"))
        except (ValueError, RecursionError) as error:
            raise ValueError(f"Invalid campaign metadata: {source}") from error
        if not isinstance(value, dict):
            raise ValueError(f"Expected a JSON object in {source}")
        return value

    order = document("campaign", "CampaignInfo.json").get("CampaignMaps")
    mod = document("mod", "ModInfo.json")
    contents = mod.get("GameModContents")
    if mod.get("Engine") != "Halo1":
        raise ValueError("ModInfo.json must target Engine Halo1")
    if not isinstance(contents, dict) or contents.get("HasCampaign") is not True:
        raise ValueError("Set GameModContents.HasCampaign to true in ModInfo.json")
    if not isinstance(order, list) or not 2 <= len(order) <= 64:
        raise ValueError("Expected 2 to 64 ordered chapters in CampaignInfo.json")
    chapters = []
    for index, filename in enumerate(order, 1):
        if not isinstance(filename, str) or not re.fullmatch(r"mission-[1-9][0-9]?\.json", filename):
            raise ValueError(f"Chapter {index} must reference a local Spark mission-N.json")
        mission = document(f"mission{index}", filename)
        kind = mission.get("CampaignMapKind", "Default")
        if not isinstance(kind, str) or not kind.isascii() or kind.lower() != "default":
            raise ValueError(f"Chapter {index}: set CampaignMapKind to Default in {filename}")
        name = mission.get("ScenarioFile")
        if (not isinstance(name, str) or not re.fullmatch(r"[a-zA-Z0-9][a-zA-Z0-9_-]{0,30}", name)
                or name.casefold() in (*chapters, "bitmaps", "sounds", "loc") or Path(name + ".map").is_reserved()):
            raise ValueError(f"Check the unique chapter name in {filename}")
        cache = add("map" if index == 1 else f"chapter{index}", name + ".map")
        if os.path.lexists(cache.with_suffix(".spark-mode.json")):
            raise ValueError(f"Use a clean Spark campaign export. Cannot ignore a mode receipt beside {cache}")
        chapters.append(name.casefold())
    return chapters


def check_standalone_ce_header(path, sidecar):
    with path.open("rb") as stream:
        header = stream.read(2048)
    if (len(header) != 2048 or header[:4] != b"daeh" or header[-4:] != b"toof"
            or struct.unpack_from("<I", header, 4)[0] != 609 or struct.unpack_from("<H", header, 96)[0] != 1):
        raise ValueError(f"Standalone lighting needs a CE609 multiplayer cache. Otherwise export {sidecar}")


def launch_spark_map(root, path, renderer="gl", lighting=False, candidate=None, fixed=None, *, installed=False,
                     world_tracing=None, provider_sha=None, require_rgb_masks=False, require_specular_tints=False,
                     private_tracing_build=None, material_views=False):
    """Test an editor export with the local build, without creating an install manifest."""
    from spark_runtime import discover

    if require_specular_tints and not world_tracing:
        raise ValueError("Specular tint validation requires --world-tracing ray or path")
    if require_rgb_masks and not world_tracing:
        raise ValueError("RGB reflection mask validation requires --world-tracing ray or path")
    if world_tracing is not None and (world_tracing not in ("ray", "path") or renderer != "vulkan"
                                      or not lighting or candidate):
        raise ValueError("World tracing requires --spark-map --renderer vulkan --check-lighting and ray or path")
    if provider_sha is not None and (not world_tracing or installed or not re.fullmatch("[0-9a-f]{64}", provider_sha)):
        raise ValueError("Select a development tracing check and the full candidate provider SHA-256")
    campaign = path.name.casefold() == "campaigninfo.json"
    if campaign and (candidate or lighting):
        raise ValueError("Use an ordered campaign separately from pinned trials or lighting captures")
    selected_mode = path.name.endswith(".spark-mode.json")
    if selected_mode:
        path = path.with_name(path.name.removesuffix(".spark-mode.json") + ".map")
    if not campaign and not re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9 _-]*\.map", path.name):
        raise ValueError("Select a Spark .map or its matching .spark-mode.json")
    path = path.absolute()
    sidecar = path.with_suffix(".spark-mode.json")
    latest = playtest_directory(root) if installed else root / "Latest"
    runtime = latest if installed else root / "build/windows64"
    if private_tracing_build is not None:
        runtime = Path(private_tracing_build).absolute()
        if (not provider_sha or installed or candidate or not world_tracing
                or runtime.parent != (root / "build").absolute()
                or not re.fullmatch(r"qa-remix-[a-zA-Z0-9_-]+", runtime.name)
                or linked_path(runtime) or not runtime.is_dir()):
            raise ValueError("Select an isolated build/qa-remix-* folder and pin its provider for private tracing")
    sources = {"runtime": runtime / (GAME_EXE if installed else "halo.exe"), "sdl": runtime / "SDL3.dll",
               "ui": latest / "maps/ui.map", "map": path, "mode": sidecar}
    inputs = {"runtime": GAME_EXE, "sdl": "SDL3.dll", "ui": "maps/ui.map"}
    if candidate:
        for key, target in fixed.items():
            source = root / candidate[key]["path"]
            if key in ("map", "mode") and sources[key] != source.absolute():
                raise ValueError(f"Private {key} path must match the selected export")
            if not source.is_file() or linked_path(source) or file_checksum(source) != candidate[key]["sha256"]:
                raise ValueError(f"Missing, linked or changed private {key}: {source}")
            sources[key] = source
            if target:
                inputs[key] = target
    parsed = {}
    standalone = lighting and not selected_mode and not candidate and not os.path.lexists(sidecar)
    if material_views and (not standalone or installed or renderer != "vulkan"):
        raise ValueError("Material views require a standalone development Vulkan lighting capture")
    if campaign:
        del sources["mode"]
        chapters = spark_campaign_inputs(path, sources, inputs, parsed)
        mode = dict(cacheVersion=13, scenarioType=0, requiredNativeFeatures=[])
    elif standalone:
        # Spark's native CE lightmap rebuilds have no mode receipt. Restrict this
        # path to local multiplayer captures and check native load and scene IDs.
        del sources["mode"]
        if linked_path(path) or not path.is_file() or path.name.lower() in ("bitmaps.map", "loc.map", "sounds.map"):
            raise ValueError("Select an ordinary CE multiplayer cache for a standalone lighting check")
        check_standalone_ce_header(path, sidecar)
        mode = dict(cacheVersion=609, scenarioType=1, requiredNativeFeatures=[])
    else:
        if not sidecar.is_file():
            raise ValueError(f"Export the map and matching mode together from Spark. Missing {sidecar}")
    for source in sources.values():
        if not source.is_file() or linked_path(source):
            raise ValueError(f"Missing or linked playtest input: {source}")
    if not standalone and not campaign:
        if sidecar.stat().st_size >= 32768:
            raise ValueError("Spark mode receipt must be smaller than 32768 bytes")
        try:
            data = sidecar.read_bytes()
            parsed["mode"] = hashlib.sha256(data).hexdigest()
            mode = json.loads(data.decode("utf-8-sig"))
        except ValueError as error:
            raise ValueError(f"Invalid Spark mode file {sidecar}. Re-export the matching mode. {error}") from error
        if not isinstance(mode, dict) or not isinstance(mode.get("requiredNativeFeatures"), list) or not all(
                isinstance(name, str) for name in mode["requiredNativeFeatures"]):
            raise ValueError("Expected a Spark receipt with requiredNativeFeatures as an array of names")
    folder = "maps_ce" if mode.get("cacheVersion") == 609 else "mcc_maps"
    if not campaign:
        inputs["map"] = f"{folder}/{path.name}"
    if not standalone and not campaign:
        inputs["mode"] = f"{folder}/{sidecar.name}"
    if folder == "maps_ce":
        if path.name.casefold() in ("bitmaps.map", "loc.map", "sounds.map"):
            raise ValueError(f"{path.name} is a reserved CE resource. Rename the map in Spark and re-export it")
        # The system-link lobby requests the stock placeholder before
        # the selected cooperative scenario replaces it.
        if mode.get("scenarioType") == 0:
            inputs["lobby"] = "maps/carousel.map"
            sources["lobby"] = latest / inputs["lobby"]
        for bank in ("bitmaps.map", "loc.map", "sounds.map"):
            inputs[bank] = f"maps_ce/{bank}"
            sources[bank] = latest / inputs[bank]
    description = path.with_suffix(".txt")
    if not campaign and description.exists():
        inputs["description"] = f"{folder}/{description.name}"
        sources["description"] = description
    if installed:
        for group in (OPENXR_FILES, OPENREMIX_FILES):
            if (runtime / group[0]).is_file():
                for name in group:
                    inputs[name] = name
                    sources[name] = runtime / name
    elif not candidate and (runtime / "openxr_loader.dll").is_file():
        inputs["xr"] = "openxr_loader.dll"
        sources["xr"] = runtime / inputs["xr"]
    # Never mix a provider with a different build's license files. An explicit
    # trial pin selects the build output without writing into either runtime.
    installed_provider = False
    if not installed and not candidate and renderer == "vulkan":
        if private_tracing_build is not None:
            sources.update({name: runtime / name for name in OPENREMIX_FILES})
        elif provider_sha:
            sources.update(built_openremix_files(root / "build", provider_sha))
        elif os.path.lexists(latest / OPENREMIX_FILES[0]):
            installed_provider = True
            sources.update({name: latest / name for name in OPENREMIX_FILES})
        elif (runtime / OPENREMIX_FILES[0]).is_file():
            sources.update({name: runtime / name for name in OPENREMIX_FILES})
        inputs.update({name: name for name in OPENREMIX_FILES if name in sources})
    if world_tracing and OPENREMIX_FILES[0] not in sources:
        raise ValueError("World tracing requires an OpenRemix provider and both license files")
    for source in sources.values():
        if not source.is_file() or linked_path(source):
            raise ValueError(f"Missing or linked playtest input: {source}")
    if sum(source.stat().st_size for source in sources.values()) > 2 * GIB:
        raise ValueError("The selected playtest exceeds the private staging allowance")
    # Pin the files before discovery can race a rebuild or a new Spark export.
    # Metadata must match the bytes actually parsed, including a possible BOM.
    pins = {key: candidate[key]["sha256"] if candidate and key in fixed else parsed.get(key) or file_checksum(source)
            for key, source in sources.items()}
    if installed_provider:
        import third_party_notices
        if pins["remix.dll"] not in (third_party_notices.OPENREMIX_WIN64_SHA256,
                                     third_party_notices.OPENREMIX_0014_SHA256):
            raise ValueError("OpenRemix provider SHA-256 mismatch in Latest")
    if provider_sha and pins[OPENREMIX_FILES[0]] != provider_sha:
        raise ValueError("OpenRemix provider SHA-256 mismatch. Check the selected DLL before launching")
    verify_openremix_notices(pins)
    if any(pins[key] != digest for key, digest in parsed.items()):
        raise ValueError("The selected metadata changed during staging. Retry with the complete export")
    if not standalone and not campaign and (mode.get("fileName") != path.name or mode.get("cacheSha256") != pins["map"]):
        raise ValueError(f"Re-export the matching mode for {path.name}. Actual map SHA-256 {pins['map']}")
    capabilities = discover(sources["runtime"], required_features=mode["requiredNativeFeatures"])
    if "--spark-check-map" not in capabilities.get("process_entrypoints", ()):
        raise ValueError("The selected runtime lacks native Spark pair validation")
    if campaign and "--spark-check-campaign" not in capabilities["process_entrypoints"]:
        raise ValueError("Update Forerunner for ordered campaign validation")
    receipt = {key: {"path": str(source), "sha256": pins[key]} for key, source in sources.items()}
    if campaign:
        receipt["chapterOrder"] = chapters
        receipt["campaignSha256"] = hashlib.sha256(json.dumps(
            [(inputs[k], pins[k]) for k in inputs if inputs[k].startswith("mcc_maps/")],
            separators=(",", ":")).encode()).hexdigest()
    receipt.update(runtimeRevision=capabilities["build"]["commit"], build=capabilities["build"])
    if candidate:
        if not receipt["runtimeRevision"] or not candidate["runtimeRevision"].startswith(receipt["runtimeRevision"]):
            raise ValueError("The runtime build revision differs from the private manifest")
        receipt["runtimeRevision"] = candidate["runtimeRevision"]
        receipt["editorBuild"] = candidate.get("editorBuild")
        if "map" in fixed:
            if mode.get("runtimeMode", mode.get("mode")) != "extraction":
                raise ValueError("The default trial requires the paired Extraction mode")
            receipt["sparkRevision"] = candidate.get("sparkRevision")
    if material_views:
        if folder != "maps_ce":
            raise ValueError("Material views require CE609 camera points")
        receipt["materialViews"] = ["qa_overhead", "qa_grazing"]
    if world_tracing:
        receipt["worldTracingRequested"] = world_tracing
        if require_rgb_masks:
            receipt["requireRgbMasks"] = True
        if require_specular_tints:
            receipt["requireSpecularTints"] = True
    run_private_pair(root, inputs, sources, pins, receipt, renderer, lighting,
                     pinned_trial=bool(candidate and "map" in fixed))


def lighting_receipt(stage):
    """Summarize the existing native capture without retaining extracted assets."""
    scene = stage / "lighting.obj"
    if not scene.is_file():
        return {"error": "No gameplay BSP capture. Enter gameplay for at least 30 ticks and check runtime.log."}
    pages = {}
    missing_uv = set()
    with scene.open(encoding="utf-8", errors="replace") as stream:
        header = stream.readline().strip()
        camera = stream.readline().strip()
        for line in stream:
            if line.startswith("# missing_lightmap_uv "):
                missing_uv.add("-".join(line.split()[2:]))
            if not line.startswith("# material "):
                continue
            match = re.search(r" lightmap ([0-9a-f]{8}) ([0-9]+) ", line)
            if match and match[1] != "ffffffff":
                key = f"{match[1]}-{match[2]}"
                pages[key] = pages.get(key, 0) + 1
    result = {"scene": header, "camera": camera, "pages": []}
    for key, count in pages.items():
        texture = stage / f"lighting.obj-{key}.tga"
        page = {"bitmap": key, "materialReferences": count}
        result["pages"].append(page)
        if linked_path(texture):
            page["error"] = "linked file"
        elif not texture.is_file():
            page["error"] = "missing file"
        else:
            with texture.open("rb") as stream:
                data = stream.read(18)
                width = int.from_bytes(data[12:14], "little")
                height = int.from_bytes(data[14:16], "little")
                size = 4 * width * height
                # pathtrace_scene.c emits uncompressed top-left BGRA8.
                # Compare the native mip with Spark's decoded RGBA8 after
                # compilation, independent of PNG/TGA headers and padding.
                if (len(data) == 18 and data[:3] == bytes((0, 0, 2)) and data[16:] == bytes((32, 0x28))
                        and 0 < size <= 32 * 1024 * 1024 and texture.stat().st_size == 18 + size):
                    pixels = bytearray(stream.read(size))
                    if len(pixels) == size:
                        digest = hashlib.sha256(data)
                        digest.update(pixels)
                        pixels[0::4], pixels[2::4] = pixels[2::4], pixels[0::4]
                        page.update(width=width, height=height, tgaSha256=digest.hexdigest(),
                                    rgba8Sha256=hashlib.sha256(pixels).hexdigest())
                        continue
            page["error"] = "invalid or incomplete BGRA8 image"
    failures = [f"{item['bitmap']} ({item['error']})" for item in result["pages"] if "error" in item]
    if failures:
        result["error"] = ("Incomplete page capture for " + ", ".join(failures)
                           + ". Check bitmap references and the 128-texture / 32 MiB capture limit.")
    if missing_uv:
        result["missingUvPages"] = sorted(missing_uv)
    if not pages:
        result["error"] = "No authored lightmap references in the captured BSP. Check the scenario and lightmap group."
    return result


def complete_native_frame(path, black_frames=None):
    """Check a native BGRA screenshot in bounded chunks. Alpha alone is not visible."""
    if linked_path(path) or not path.is_file():
        return False
    with path.open("rb") as stream:
        header = stream.read(54)
        if len(header) != 54:
            return False
        magic, size, offset, dib, width, height, planes, bits, compression, pixels = struct.unpack_from(
            "<2sI4xIIiiHHII", header)
        valid = ((magic, offset, dib, planes, bits, compression) == (b"BM", 54, 40, 1, 32, 0)
                and width > 0 and height != 0 and pixels == width * abs(height) * 4
                and size == offset + pixels == os.fstat(stream.fileno()).st_size)
        if not valid:
            return False
        while block := stream.read(65536):
            if any(any(block[c::4]) for c in range(3)):
                return True
        if black_frames is not None:
            black_frames.append(path.name)
        return False


def lighting_frame_stats(path, expected_ce):
    """Match the native frame log to the selected CE level, excluding five warmup seconds."""
    from bench import summarize

    frames = []
    start = None
    if not path.is_file() or linked_path(path):
        return None
    with path.open(encoding="utf-8", errors="replace") as stream:
        for line in stream:
            fields = line.rstrip("\r\n").split("\t")
            if len(fields) != 4 or fields[0] != "frame" or fields[3].casefold() != expected_ce.casefold() + "@ce":
                continue
            timestamp = float(fields[1])
            if start is None:
                start = timestamp
            if timestamp - start >= 5 and float(fields[2]) > 0:
                frames.append((round(float(fields[2]) * 1000), -1))
    stats = summarize(frames)
    if stats:
        stats.pop("cpu_ms")
    return stats


def record_playtest_result(logs, stage, renderer, lighting, exit_code, expected_mcc=None, expected_ce=None,
                           *, standalone=False, campaign=None, package=None, world_tracing=None,
                           require_rgb_masks=False, require_specular_tints=False, material_views=False):
    actual = None
    camera_ticks = {}
    sweep = []
    sweep_x = None
    camera_sample = None
    view_frames = {"qa_overhead": "frame00600.bmp", "qa_grazing": "frame01500.bmp"}
    last_tick = 0
    trace_events = []
    trace_scene = None
    composites = []
    rgb_uploaded = tinted = 0
    material_composites = []
    loaded = []
    incomplete = False
    with (logs / "runtime.log").open(encoding="utf-8", errors="replace") as stream:
        for line in stream:
            match = re.search(r"(?:^|: )renderer=([\w-]+)", line)
            if match:
                actual = match[1]
            if "Path tracing scene capture:" in line and "(incomplete capture)" in line:
                incomplete = True
            if "OpenRemix preview:" in line:
                message = line.split("OpenRemix preview:", 1)[1].strip()
                scene = re.match(r"(.+) BSP (-?\d+) uses (\d+) indirect bounces at ", message)
                if scene:
                    trace_scene = (scene[1].casefold(), int(scene[2]), int(scene[3]))
                    rgb_uploaded = tinted = 0
                elif "continuing with the native raster" in message:
                    trace_scene = None
                    rgb_uploaded = tinted = 0
                elif message.startswith("native specular tints "):
                    tinted = 0
                    tint = re.fullmatch(r"native specular tints on ([1-9]\d*) materials for "
                                        r"(.+) BSP (-?\d+) \(view dependent\)", message)
                    if tint and trace_scene and (tint[2].casefold(), int(tint[3])) == trace_scene[:2]:
                        tinted = int(tint[1])
                elif message.startswith("native RGB reflection masks "):
                    # Only count the current upload, never an earlier residency or a gloss fallback.
                    rgb_uploaded = 0
                    masks = re.fullmatch(r"native RGB reflection masks (\d+)/(\d+) uploaded for "
                                         r"(.+) BSP (-?\d+) \(repeated mask\)", message)
                    if (masks and trace_scene and (masks[3].casefold(), int(masks[4])) == trace_scene[:2]
                            and int(masks[1]) == int(masks[2])):
                        rgb_uploaded = int(masks[1])
                elif trace_scene and re.fullmatch(
                        r"live BSP composited before the HUD at [1-9]\d*x[1-9]\d* \([1-9]\d* BSP coverage draws\)", message):
                    if len(composites) < 32 and trace_scene not in composites:
                        composites.append(trace_scene)
                    # Both bindings must precede this draw in the same residency.
                    entry = (*trace_scene, rgb_uploaded, tinted)
                    if (rgb_uploaded or tinted) and len(material_composites) < 32 and entry not in material_composites:
                        material_composites.append(entry)
                if len(trace_events) < 32 and (scene or any(term in message for term in (
                        "native irradiance", "native RGB reflection masks", "native specular tints",
                        "composited before the HUD",
                        "keeping native", "continuing with the native raster", "path tracing status"))):
                    trace_events.append(message[:320])
            if standalone and (tick := re.search(r"network test: tick ([0-9]+) player 0:", line)):
                last_tick = max(last_tick, int(tick[1]))
                camera_sample = None
                sweep_x = None
                if material_views and (camera := re.search(r" local 0 camera \(([^)]+)\)", line)):
                    xyz = camera[1].split()
                    if (720 <= int(tick[1]) <= 1050 and len(xyz) == 3
                            and -5.45 < float(xyz[0]) < -3.75
                            and abs(float(xyz[1]) - 18.2) <= .051
                            and abs(float(xyz[2]) + 1.3) <= .051):
                        sweep_x = float(xyz[0])
                    for name, x, low, high in (("qa_overhead", -3.66, 150, 600),
                                                ("qa_grazing", -5.52, 820, 1500)):
                        if low <= int(tick[1]) <= high and len(xyz) == 3 and all(
                                abs(float(value) - target) <= 0.051
                                for value, target in zip(xyz, (x, 18.2, -1.3))):
                            camera_sample = name
            if sweep_x is not None and "bgfx: screenshot " in line:
                sample = re.search(r"(frame[0-9]{5}\.bmp)$", line.strip())
                if sample and complete_native_frame(logs / sample[1]):
                    sweep.append((last_tick, sweep_x, sample[1]))
            if material_views and camera_sample and "bgfx: screenshot " in line:
                if line.strip().replace("\\", "/").endswith("/" + view_frames[camera_sample]):
                    camera_ticks[camera_sample] = last_tick
            # Only a completed native tag load identifies the played package.
            match = re.search(r"(?:^|: )mcc: loaded (.+ \([1-9]\d* tags(?:, [1-9]\d* bytes of runtime tags)?\))\s*$", line)
            if match:
                loaded.append(match[1])
    result = {"exitCode": exit_code, "rendererRequested": renderer, "rendererActual": actual,
              "mccLoads": loaded}
    if trace_events:
        result["traceEvents"] = trace_events
    problems = []
    if material_views:
        result["materialCameraTicks"] = camera_ticks
        result["materialSweep"] = sweep
        if (len(sweep) < 3 or sweep[0][1] - sweep[-1][1] < .6
                or any(a[0] >= b[0] or a[1] < b[1] or a[2] >= b[2]
                       for a, b in zip(sweep, sweep[1:]))):
            problems.append("Missing ordered material camera sweep between fixed views")
        if len(camera_ticks) != 2:
            problems.append("Missing fixed material camera at screenshot time. Check qa_overhead and qa_grazing.")
        for name, filename in view_frames.items():
            if not complete_native_frame(logs / filename):
                problems.append(f"Missing or invalid {name} capture {filename}. Check frame times and camera cues")
    if standalone:
        result["lastPlayerTick"] = last_tick
        result["framesAfterWarmup"] = lighting_frame_stats(logs / "frames.csv", expected_ce)
        if last_tick < 150 or not result["framesAfterWarmup"]:
            problems.append("No sustained local gameplay recorded. Check player spawn and frames.csv")
    observed = [entry.rsplit(" (", 1)[0].replace("\\", "/").casefold() for entry in loaded]
    if campaign:
        prefix = f"mcc_maps/{package}/".casefold()
        result["campaignLoads"] = [name[len(prefix):] for name in observed if name.startswith(prefix)]
        # Only the selected package counts. Reopening the current chapter
        # after death or checkpoint recovery does not advance the sequence.
        order = [name.casefold() for name in campaign]
        matched = 0
        for name in result["campaignLoads"]:
            if matched and name == order[matched - 1]:
                continue
            if matched == len(order) or name != order[matched]:
                result["campaignOrderMismatch"] = name
                break
            matched += 1
        result["campaignOrderedLoads"] = order[:matched]
        result["campaignSequenceLoaded"] = matched == len(order) and "campaignOrderMismatch" not in result
        if matched < len(order):
            result["campaignNextExpected"] = order[matched]
        result["selectedMccLoaded"] = matched > 0
        if not matched and result["campaignLoads"]:
            problems.append(f"Campaign opened {result['campaignLoads'][0]} instead of {order[0]}. Select the first chapter")
        elif not matched:
            problems.append(f"No native load recorded for {prefix}{campaign[0]}. Select the first chapter")
    elif expected_mcc:
        result["selectedMccLoaded"] = f"mcc_maps/{expected_mcc}".casefold() in observed
        if not result["selectedMccLoaded"]:
            problems.append(f"No native load recorded for {expected_mcc}. Check menu selection and lobby admission")
    if expected_ce:
        # A lobby hash or a "checked" line alone never loaded the CE tags.
        debug = logs / "debug.txt"
        result["selectedCeTagsLoaded"] = False
        if debug.is_file():
            pattern = re.compile(r"Custom Edition map " + re.escape(expected_ce) +
                                 r"@ce: [1-9]\d* tags, \d+ model parts \(", re.I)
            with debug.open(encoding="utf-8", errors="replace") as stream:
                result["selectedCeTagsLoaded"] = any(pattern.search(line) for line in stream)
        if not result["selectedCeTagsLoaded"]:
            problems.append(f"No native CE tag load recorded for {expected_ce}@ce. Check debug.txt and resource banks")
    if exit_code:
        problems.append(f"Runtime exited with code {exit_code}")
    expected = {"gl": "gl", "vulkan": "bgfx-vulkan", "d3d11": "bgfx-d3d11"}[renderer]
    if actual != expected:
        problems.append(f"Requested {expected}, observed {actual or 'no renderer'}. Check startup and fallback in runtime.log")
    if lighting:
        audit = lighting_receipt(stage)
        expected_map = f"{expected_ce}@ce" if expected_ce else expected_mcc
        header = re.fullmatch(r"# Forerunner BSP (-?\d+) map (.+)", audit.get("scene", ""))
        if world_tracing:
            result.update(worldTracingRequested=world_tracing, tracedComposites=composites)
            def matches_scene(name, bsp, bounces):
                return (header and name == header[2].casefold() and bsp == int(header[1])
                        and (bounces == 0 if world_tracing == "ray" else bounces in (1, 2)))

            if not any(matches_scene(*scene) for scene in composites):
                problems.append(f"No {world_tracing} composite for the captured BSP. Check provider, GPU and runtime.log")
            if require_rgb_masks:
                rgb_composites = [entry[:4] for entry in material_composites if entry[3]]
                result.update(requireRgbMasks=True, rgbMaskComposites=rgb_composites)
                if not any(matches_scene(*entry[:3]) for entry in rgb_composites):
                    problems.append("No complete RGB mask upload composited for the captured BSP. "
                                    "Check the authored mask flag, bitmap, UV repeats and provider support")
            if require_specular_tints:
                tints = [(*entry[:3], entry[4]) for entry in material_composites if entry[4]]
                result.update(requireSpecularTints=True, specularTintComposites=tints)
                if not any(matches_scene(*entry[:3]) for entry in tints):
                    problems.append("No view-dependent specular tint composited for the captured BSP. "
                                    "Check the authored reflection colors and provider tint support")
                elif require_rgb_masks:
                    both = [entry for entry in material_composites if entry[3] and entry[4]]
                    result["tracedMaterialComposites"] = both
                    if not any(matches_scene(*entry[:3]) for entry in both):
                        problems.append("RGB masks and specular tints must be composited together in one BSP visit")
        if expected_map and "scene" in audit:
            if not header:
                problems.append("Invalid lighting capture header. Check lighting.obj and the selected runtime")
            elif header[2].casefold() != expected_map.casefold():
                problems.append(f"Captured BSP belongs to {header[2]}, expected {expected_map}. "
                                "Restart and load the selected map first")
        debug = logs / "debug.txt"
        if debug.is_file():
            with debug.open(encoding="utf-8", errors="replace") as stream:
                for line in stream:
                    if "Path tracing scene capture:" in line and "(incomplete capture)" in line:
                        incomplete = True
                        break
        if incomplete:
            problems.append("Incomplete BSP capture. Inspect material vertex and surface ranges")
        if "missingUvPages" in audit:
            problems.append("Check materials without lightmap UVs on pages: " + ", ".join(audit["missingUvPages"]))
        black_frames = []
        audit["completeFrames"] = sorted(path.name for path in logs.glob("*.bmp")
                                         if re.fullmatch(r"(?:frame|window)\d{5,}\.bmp", path.name)
                                         and complete_native_frame(path, black_frames))
        if black_frames:
            audit["blackFrames"] = sorted(black_frames)
        if not audit["completeFrames"]:
            problems.append("No complete native frame with visible RGB saved. Check blackFrames and screenshot output before comparing lighting")
        result["lighting"] = audit
        if "error" in audit:
            problems.append(audit["error"])
    result["problems"] = problems
    (logs / "result.json").write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    if problems:
        raise RuntimeError(". ".join(problems) + f" See {logs}")
    print(f"Renderer {actual}. Session receipt: {logs / 'result.json'}", flush=True)


def run_private_pair(root, inputs, sources, pins, receipt, renderer="gl", lighting=False, *, pinned_trial=False):
    map_name = sources["map"].name
    mode_name = sources["mode"].name if "mode" in sources else None
    campaign = receipt.get("chapterOrder")
    standalone = mode_name is None and not campaign
    if standalone and (not lighting or pinned_trial):
        raise ValueError("A matching mode is required outside standalone lighting checks")
    revision = receipt["runtimeRevision"]
    private = "private-extraction" if pinned_trial else "private-spark"
    # Keep this candidate's profiles and per-run receipts out of both release folders.
    import net_compare
    # Both paths take the shared slot before scratch. Interactive sessions
    # have no automated capture deadline or QA graphics overrides.
    operation = "lighting tracing" if receipt.get("worldTracingRequested") else "lighting " + renderer
    if lighting:
        batch = net_compare.qa_batch(root, operation)
    elif os.name == "nt":
        from forerunner_build import intensive_lease
        batch = intensive_lease("desktop-playtest")
    else:
        batch = nullcontext()
    with batch as watch, scratch_admission(root, 2 * GIB), TemporaryDirectory(
            prefix=private + "-", dir=root / "build") as work:
        stage = Path(work)
        for key, target in inputs.items():
            destination = stage / target
            destination.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(sources[key], destination)
            if file_checksum(destination) != pins[key]:
                raise ValueError(f"Candidate {key} changed during staging")
        if standalone:
            # Discovery or a wait for the shared slot can span a Spark export.
            # Validate the exact pinned bytes that the game will open.
            sidecar = sources["map"].with_suffix(".spark-mode.json")
            if os.path.lexists(sidecar):
                raise ValueError(f"Spark mode appeared during staging. Retry with {sidecar}")
            check_standalone_ce_header(stage / inputs["map"], sidecar)
        candidate = root
        identity = "-".join(pins.get(key, "standalone")[:12] for key in ("map", "mode", "runtime"))
        if campaign:
            identity = receipt["campaignSha256"][:24] + "-" + pins["runtime"][:12]
        for part in ("playtest-data", private, identity):
            candidate /= part
            if linked_path(candidate):
                raise ValueError(f"Linked private playtest directory: {candidate}")
            candidate.mkdir(exist_ok=True)
        saves = candidate / "saves"
        if linked_path(saves):
            raise ValueError(f"Linked private save directory: {saves}")
        saves.mkdir(exist_ok=True)
        settings = (stage if standalone else candidate) / "config.toml"
        if linked_path(settings) or (settings.exists() and not settings.is_file()):
            raise ValueError(f"Invalid or linked private settings file: {settings}")
        logs = candidate / stage.name
        logs.mkdir()

        report = {**receipt, "selectedMap": map_name, "selectedMode": mode_name,
                  "dataRoot": str(stage), "saveRoot": str(saves), "logRoot": str(logs),
                  "configFile": str(settings)}
        environment = {k: v for k, v in os.environ.items() if not k.upper().startswith("HALO_")}
        environment.update(HALO_NET_ONLINE="false", HALO_UPDATE_AUTO="false", HALO_LOG_ROOT=str(logs))
        if standalone:
            validation = dict(mode="multiplayer", cacheVersion=609, scenarioType=1, standaloneLighting=True)
        else:
            check_args = (["--spark-check-campaign", str(Path(inputs["map"]).parent)] if campaign
                          else ["--spark-check-map", inputs["map"]])
            check = subprocess.run([str(stage / GAME_EXE), *check_args],
                                   cwd=stage, env=environment, capture_output=True, timeout=45,
                                   creationflags=subprocess.CREATE_NO_WINDOW if os.name == "nt" else 0)
            (logs / "validation.log").write_bytes(check.stderr + check.stdout)
            if check.returncode:
                reason = (check.stderr or check.stdout).decode(errors="replace").strip().splitlines()
                raise ValueError(f"{reason[-1] if reason else 'Spark validation failed'}. See {logs}")
            validation = json.loads(check.stdout)
            if campaign and [name.casefold() for name in validation.get("chapters", [])] != campaign:
                raise ValueError(f"Native campaign order differs from the selected package. See {logs}")
        report["validation"] = validation
        family = validation.get("runtimeMode", validation["mode"])
        menu = ("Extraction" if family == "extraction" else
                "Campaign / custom missions" if validation["scenarioType"] == 0 else
                "Survival" if family == "zombieSurvival" else "Multiplayer")
        if not standalone:
            print(f"Native receipt accepted: {validation['mode']} (cache {validation['cacheVersion']})", flush=True)
        if standalone or (watch and watch.compact):
            report.update(qaWindowSize="640x480", qaFpsCap=30)
            print("Compact lighting check at 640x480, 30 FPS cap. Private settings retained.", flush=True)
        report.update(rendererRequested=renderer, lightingCheck=lighting)
        (logs / "launch.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
        print(f"Private {menu} | {map_name}\nRuntime source {revision}", flush=True)
        if receipt.get("sparkRevision"):
            print(f"Spark source {receipt['sparkRevision']}", flush=True)
        for key in ("runtime", "map", "mode"):
            if key in pins:
                print(f"{key.capitalize()} SHA-256 {pins[key]}", flush=True)
        if campaign:
            print(f"Campaign SHA-256 {receipt['campaignSha256']}", flush=True)
            print(f"Choose Campaign, then {campaign[0]}. Order: {' -> '.join(campaign)}. Logs: {logs}", flush=True)
        elif standalone:
            print(f"Standalone CE lighting capture without a mode receipt. Logs: {logs}", flush=True)
        else:
            print(f"Choose {menu} in the main menu. Log and launch receipt: {logs}", flush=True)
        if menu == "Extraction":
            print("Choose the map and difficulty if offered. In Server Setup, wait for START GAME.", flush=True)
        print(f"Private settings: {settings}", flush=True)
        environment = {k: v for k, v in os.environ.items() if not k.upper().startswith("HALO_")}
        environment.update(
            HALO_DATA_ROOT=str(stage), HALO_SAVE_ROOT=str(saves), HALO_LOG_ROOT=str(logs),
            HALO_CONFIG_FILE=str(settings), HALO_CACHE_ROOT=str(stage / "cache"),
            HALO_RENDERER=renderer, HALO_BOTS="0",
            HALO_NET_ONLINE="false", HALO_NET_PUBLIC_LOBBY="false", HALO_NET_ALLOW_UPNP="false",
            HALO_NET_LIST_GAMES="0", HALO_NET_REPORT_HOSTED="0", HALO_NET_REPORT_GAMES="0",
            HALO_WORKSHOP_MAPS="false", HALO_MAP_TORRENTS="false", HALO_NET_FIREFIGHT_ENCOUNTER="false",
            HALO_NET_REPORT_EVENTS="false", HALO_UPDATE_AUTO="false", HALO_UPDATE_ANSWER="never",
            HALO_USAGE_STATS="0", HALO_CRASH_REPORTS="no", HALO_CONSOLE_LOG="all")
        if campaign:
            environment.update(HALO_MCC_CAMPAIGNS="true")
        if lighting:
            if receipt.get("worldTracingRequested"):
                environment["HALO_WORLD_TRACING"] = receipt["worldTracingRequested"]
            environment.update(HALO_PATHTRACE_SCENE="lighting.obj", HALO_PATHTRACE_TEXTURES="1",
                               HALO_SCREENSHOT_DIR=str(logs))
            if standalone:
                environment.update(HALO_VR="0", HALO_NETWORK_TEST=f"local:{sources['map'].stem}@ce:slayer",
                                   HALO_NETWORK_TEST_START="4", HALO_TEST_INPUT="bot:7",
                                   HALO_FRAME_TIMES=str(logs / "frames.csv"), HALO_EXIT_AFTER="65",
                                   HALO_SCREENSHOT_EVERY="300", HALO_SCREENSHOT_LIMIT="7",
                                   HALO_NO_AUDIO="1", HALO_HIDDEN_WINDOW="1")
                if receipt.get("materialViews"):
                    environment.pop("HALO_TEST_INPUT", None)
                    # Two missed 30 Hz intervals. Enable native CPU, Vulkan and
                    # provider diagnostics only in the fixed-camera capture.
                    environment["HALO_FRAME_HITCHES"] = "67"
                    # Keep frames 600 and 1500, sampling the ten-second move in between.
                    environment.update(HALO_SCREENSHOT_EVERY="60", HALO_SCREENSHOT_LIMIT="31")
                    environment["HALO_NETWORK_TEST_CUES"] = (
                        "1 (camera_control true)|1 (camera_set qa_overhead 0)|"
                        "24 (camera_set qa_grazing 300)")
            if standalone or (watch and watch.compact):
                environment.update(HALO_WINDOW_SIZE="640x480", HALO_DISPLAY_MODE="windowed",
                                   HALO_FULLSCREEN="0", HALO_MAX_FPS="30", HALO_NO_VSYNC="1")
        try:
            with (logs / "runtime.log").open("wb") as runtime_log:
                options = dict(cwd=stage, env=environment, stdout=runtime_log, stderr=subprocess.STDOUT)
                if watch:
                    result = net_compare.run_owned([str(stage / GAME_EXE)], timeout=600,
                                                   operation=operation, **options)
                else:
                    result = subprocess.run([str(stage / GAME_EXE)], **options)
        finally:
            # The Xbox filesystem puts decompressed cache slots beside the local saves.
            for slot in range(6):
                cache = saves / "z" / f"cache{slot:03d}.map"
                if cache.is_file() and not linked_path(cache):
                    cache.unlink()
        expected_mcc = sources["map"].stem if validation["cacheVersion"] == 13 else None
        expected_ce = sources["map"].stem if validation["cacheVersion"] == 609 else None
        record_playtest_result(logs, stage, renderer, lighting, result.returncode, expected_mcc, expected_ce,
                               standalone=standalone, campaign=campaign, world_tracing=receipt.get("worldTracingRequested"),
                               require_rgb_masks=receipt.get("requireRgbMasks", False),
                               require_specular_tints=receipt.get("requireSpecularTints", False),
                               material_views=bool(receipt.get("materialViews")),
                               package=sources["map"].parent.name if campaign else None)

ARK_ARCHIVE_SHA256 = "7e0d92144abcdd606e48d37dbc95f5a6acfde0d6d8c88d02f93c9ff96ace467b"
ARK_LEGACY_ARCHIVE_SHA256 = "06c5831acd35b0414ee37a49d9c4933c8d93e558026b559a68b16881741e02dc"


def install_ark_stable(current, archive):
    """Attach the pinned upstream Halo 2 protocol without copying shared dependencies."""
    from spark_runtime import discover
    from tempfile import TemporaryDirectory
    from zipfile import ZipFile
    from io import BytesIO

    root = current / "Ark"
    exe, notices = (current / n for n in STABLE_FILES)
    if os.name != "nt" or any(linked_path(n) for n in (current, root, archive, current / GAME_EXE)):
        raise ValueError("Expected physical Windows installation and archive")
    if any(os.path.lexists(n) for n in (exe, notices)):
        raise ValueError("Existing stable component preserved")
    require_idle_playtest(current)
    identity = file_checksum(current / GAME_EXE)
    catalog = discover(current / GAME_EXE)
    if installed_ark(current, catalog)["status"] != "verified":
        raise ValueError("Install the matching Ark package first")
    stable = next(c.get("stable_component") for c in catalog["compatibility_components"] if c["mode"] == "halo2")
    if not stable or (stable["path"], stable["notices"]) != STABLE_FILES:
        raise ValueError("Runtime lacks Halo 2 stable support")
    with archive.open("rb") as source:
        data = source.read(55740096)
    if hashlib.sha256(data).hexdigest() != "434b2a037a1fe544dd4ff53727872def2daf009d23d3d05ebff708c2d2dd3a11":
        raise ValueError("Expected ChupathingyCE v0.9.3a Windows x64 archive")
    with ZipFile(BytesIO(data)) as package, TemporaryDirectory(dir=root) as stage:
        for name in ("SDL3.dll", "LICENSE.txt"):
            if hashlib.sha256(package.read(name)).hexdigest() != file_checksum(root / name):
                raise ValueError(f"Incompatible shared {name}")
        for target, member, key in ((exe, "chupathingy.exe", "sha256"),
                                    (notices, "THIRD-PARTY-NOTICES.txt", "notices_sha256")):
            staged = Path(stage) / target.name
            staged.write_bytes(package.read(member))
            if file_checksum(staged) != stable[key]:
                raise ValueError(f"Unexpected stable {member}")
        require_idle_playtest(current)
        if identity != file_checksum(current / GAME_EXE) or installed_ark(current, catalog)["status"] != "verified":
            raise ValueError("Installation changed before activation")
        (Path(stage) / notices.name).rename(notices)
        try:
            (Path(stage) / exe.name).rename(exe)
        except OSError:
            if not linked_path(notices) and file_checksum(notices) == stable["notices_sha256"]:
                notices.unlink()
            raise
    return exe


def install_ark_odst(current, folder):
    """Install the optional private ODST correction without replacing an Ark profile."""
    from spark_runtime import discover

    root = current / "Ark"
    name = "forerunner-odst.exe"
    notices = "THIRD-PARTY-NOTICES.txt"
    if os.name != "nt" or linked_path(current) or linked_path(root) or linked_path(folder):
        raise ValueError("ODST needs physical Windows folders")
    if os.path.lexists(root / name) or os.path.lexists(root / "odst"):
        raise ValueError("Keep the existing offline ODST component and profile intact")
    require_idle_playtest(current)
    catalog = discover(current / GAME_EXE)
    if installed_ark(current, catalog)["status"] != "verified":
        raise ValueError("Install the matching Ark package first")
    offline = next((c.get("offline_component") for c in catalog["compatibility_components"]
                    if c["mode"] == "halo3odst"), None)
    if not offline:
        raise ValueError("This runtime does not support the offline ODST correction")
    with TemporaryDirectory(dir=root, prefix=".odst-stage-") as temporary:
        stage = Path(temporary)
        profile = stage / "odst"
        profile.mkdir()
        for subdir in ("saves", "cache"):
            (profile / subdir).mkdir()
        for source, target, key in ((folder / name, stage / name, "sha256"),
                                    (folder / notices, profile / notices, "notices_sha256")):
            if linked_path(source) or not source.is_file() or not 0 < source.stat().st_size <= 256 * 1024**2:
                raise ValueError(f"Missing or invalid {source.name}")
            shutil.copyfile(source, target)
            if file_checksum(target) != offline[key]:
                raise ValueError(f"{source.name} does not match this Windows runtime")
        profile.rename(root / "odst")
        try:
            (stage / name).rename(root / name)
        except OSError:
            (root / "odst").rename(profile)
            raise
    return root / name


def install_ark(current, archive):
    """Private, first-time install of the pinned ChupathingyCE Windows nightly.
    The companion reads the owner's own Blood Gulch cache for its conversion kit.
    Never update either user's saves or replace an existing component here.
    """
    from zipfile import ZipFile
    from io import BytesIO

    kit = current / "maps" / "bloodgulch.map"
    destination = current / "Ark"
    if os.name != "nt" or linked_path(current) or linked_path(current / "maps") or linked_path(kit):
        raise ValueError("Ark needs physical Windows game and maps folders")
    if os.path.lexists(destination):
        raise ValueError("Ark already exists. Keep its settings and saves intact.")
    if not kit.is_file() or not 2048 < kit.stat().st_size <= 256 * 1024**2:
        raise ValueError("Add your Xbox maps including bloodgulch.map first")
    with kit.open("rb") as source:
        if source.read(8) != b"daeh\x05\0\0\0":
            raise ValueError("Ark requires Xbox Blood Gulch, not a PC or Custom Edition map")
    with archive.open("rb") as source:
        data = source.read(57639901)
        trailing = source.read(1)
    if trailing or hashlib.sha256(data).hexdigest() not in (ARK_ARCHIVE_SHA256, ARK_LEGACY_ARCHIVE_SHA256):
        raise ValueError("Wrong Ark build. Expected ChupathingyCE Win64 nightly 245c9bff3cee or 0b53ca82180a.")
    from spark_runtime import discover
    require_idle_playtest(current)
    runtime = current / GAME_EXE
    if linked_path(runtime) or not runtime.is_file():
        raise ValueError("Missing or linked Forerunner runtime")
    identity = file_checksum(runtime)
    catalog = discover(runtime)
    with TemporaryDirectory(dir=current, prefix=".ark-stage-") as temporary, ZipFile(BytesIO(data)) as package:
        stage = Path(temporary) / "Ark"
        maps = stage / "assets_halo" / "maps"
        maps.mkdir(parents=True)
        for name in ("chupathingy.exe", "SDL3.dll", "LICENSE.txt", "THIRD-PARTY-NOTICES.txt",
                     "brokers.txt", "recomplauncher.json"):
            (stage / name).write_bytes(package.read(name))
        if installed_ark(stage.parent, catalog)["status"] != "verified":
            raise ValueError("Ark package does not match the installed runtime. Latest was not changed.")
        shutil.copyfile(kit, maps / kit.name)
        if file_checksum(kit) != file_checksum(maps / kit.name):
            raise ValueError("Blood Gulch changed during staging")
        for directory in ("saves", "cache"):
            (stage / directory).mkdir()
        require_idle_playtest(current)
        if linked_path(runtime) or file_checksum(runtime) != identity:
            raise ValueError("Forerunner changed during Ark recovery. Retry with the installed runtime.")
        stage.rename(destination)
    return destination


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("stage", type=Path, nargs="?")
    parser.add_argument("sha256", nargs="?")
    parser.add_argument("--install-ark-stable", type=Path, help="add Halo 2 stable network support from v0.9.3a")
    parser.add_argument("--install-ark-odst", type=Path, help="install the matching private ODST kit, or replace a verified kit with --update-windows64")
    parser.add_argument("--install-ark", type=Path, help="install the pinned Windows Project Ark archive beside Latest")
    parser.add_argument("--check-installed", action="store_true",
                        help="report Latest runtime, executable parity and native acceptance-map identities")
    parser.add_argument("--installed", action="store_true", help="use Latest for a private --spark-map export")
    parser.add_argument("--update-windows64", type=Path, metavar="NINJA",
                        help="build, verify and install Windows64 under one shared QA reservation")
    parser.add_argument("--verify-windows64", action="store_true",
                        help="smoke the incremental Windows64 build on the installed maps and install it")
    parser.add_argument("--renderer", choices=("gl", "vulkan", "d3d11"), help="private Spark renderer")
    parser.add_argument("--world-tracing", choices=("ray", "path"), help="require a traced Vulkan lighting capture")
    parser.add_argument("--require-specular-tints", action="store_true",
                        help="require a view-dependent specular tint on the traced BSP before composition")
    parser.add_argument("--require-rgb-masks", action="store_true",
                        help="require full RGB reflection mask uploads on the traced BSP before composition")
    parser.add_argument("--provider-sha256", type=str.lower, help="pin the private OpenRemix build for a tracing check")
    parser.add_argument("--private-tracing-build", type=Path,
                        help="use a matching isolated build/qa-remix-* client, DLL and notices with --provider-sha256")
    parser.add_argument("--material-views", action="store_true",
                        help="compare CE test cameras qa_overhead and qa_grazing during Vulkan lighting capture")
    parser.add_argument("--check-lighting", action="store_true", help="inspect first gameplay BSP and decoded lightmaps")
    parser.add_argument("--spark-map", type=Path, help="privately play a Spark map and mode pair or ordered CampaignInfo.json")
    parser.add_argument("--private-extraction", type=Path, metavar="MANIFEST",
                        help="use the pinned runtime with its Extraction trial or a selected --spark-map")
    parser.add_argument("--file", action="append", default=[], metavar="PATH=SHA256")
    parser.add_argument("--production-megaworld", action="store_true",
                        help="require a staged Extraction receipt covering the whole MegaWorld")
    args = parser.parse_args()
    if args.material_views and (not args.spark_map or args.private_extraction or args.installed):
        parser.error("--material-views requires a private development --spark-map capture")
    if args.private_tracing_build and (not args.provider_sha256 or not args.world_tracing or args.installed):
        parser.error("--private-tracing-build requires --provider-sha256 and --world-tracing without --installed")
    if args.require_specular_tints and not args.world_tracing:
        parser.error("--require-specular-tints requires --world-tracing ray or path")
    if args.require_rgb_masks and not args.world_tracing:
        parser.error("--require-rgb-masks requires --world-tracing ray or path")
    if (args.world_tracing or args.provider_sha256) and (not args.spark_map or args.private_extraction):
        parser.error("Use --world-tracing and --provider-sha256 only with an unpinned --spark-map")
    if args.installed and (not args.spark_map or args.private_extraction):
        parser.error("--installed requires --spark-map without a pinned trial")
    if args.check_installed and any(value for key, value in vars(args).items() if key != "check_installed"):
        parser.error("--check-installed takes no other options")
    if (args.renderer or args.check_lighting) and not (args.spark_map or args.private_extraction):
        parser.error("--renderer and --check-lighting require --spark-map or --private-extraction")
    try:
        if args.update_windows64:
            if os.name != "nt" or any(v for k, v in vars(args).items()
                                      if k not in ("update_windows64", "install_ark_odst")):
                parser.error("--update-windows64 takes a Windows Ninja path and optional --install-ark-odst folder")
            update_windows64(ROOT, args.update_windows64, odst_payload=args.install_ark_odst)
            return
        if args.install_ark or args.install_ark_odst or args.install_ark_stable:
            option = "install_ark_stable" if args.install_ark_stable else "install_ark_odst" if args.install_ark_odst else "install_ark"
            if any(v for k, v in vars(args).items() if k != option):
                parser.error("Install one local Ark component at a time")
            from net_compare import qa_batch
            with qa_batch(ROOT, "build"), scratch_admission(ROOT, GIB):
                install = install_ark_stable if args.install_ark_stable else install_ark_odst if args.install_ark_odst else install_ark
                print(install(ROOT / "Latest", getattr(args, option)))
            return
        if args.check_installed:
            print(json.dumps(check_installed(ROOT), indent=2))
            return
        if args.spark_map and not args.private_extraction:
            if (os.name != "nt" or args.stage or args.sha256 or args.file
                    or args.production_megaworld or args.verify_windows64):
                parser.error("--spark-map takes only the Windows Spark export path")
            launch_spark_map(ROOT, args.spark_map, args.renderer or "gl", args.check_lighting, installed=args.installed,
                             world_tracing=args.world_tracing, provider_sha=args.provider_sha256,
                             require_rgb_masks=args.require_rgb_masks, require_specular_tints=args.require_specular_tints,
                             private_tracing_build=args.private_tracing_build, material_views=args.material_views)
            return
        if args.private_extraction:
            if (os.name != "nt" or args.stage or args.sha256 or args.file
                    or args.production_megaworld or args.verify_windows64):
                parser.error("--private-extraction takes only the Windows candidate manifest")
            launch_private_extraction(ROOT, args.private_extraction, args.spark_map, args.renderer or "gl", args.check_lighting)
            return
        if args.verify_windows64:
            if os.name != "nt" or args.stage or args.sha256 or args.file or args.production_megaworld:
                parser.error("--verify-windows64 is Windows-only and takes no additional options")
            verify_and_install_windows64(ROOT)
            return
        if args.stage is None or args.sha256 is None:
            parser.error("supply the stage and tested SHA-256 or use --verify-windows64")
        pins = dict(entry.rsplit("=", 1) for entry in args.file)
        if "halo.exe" in pins or len(pins) != len(args.file):
            raise ValueError("Supply each staged file pin once")
        promote(ROOT, args.stage, {"halo.exe": args.sha256, **pins},
                production_megaworld=args.production_megaworld)
    except subprocess.TimeoutExpired as error:
        parser.exit(2, f"Playtest check timed out after {error.timeout} seconds. Check the selected runtime and map.\n")
    except (ValueError, OSError, RuntimeError, subprocess.CalledProcessError) as error:
        parser.exit(2, f"forerunner_playtest: {error}\n")


if __name__ == "__main__":
    main()
