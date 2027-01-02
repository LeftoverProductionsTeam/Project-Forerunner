"""THIRD-PARTY-NOTICES.txt (tools/third_party_notices.py, from
port/notices/components.json): every library in port/third_party, every
bundled font and data set and every license file under port/ has an entry;
the generated file carries each entry's license texts in full; and the
native packages use the generator."""
import json
import re
import shutil
import subprocess
from pathlib import Path

import pytest

from tools import third_party_notices as notices

ROOT = Path(__file__).resolve().parent.parent
# what the builds embed or ship beside the game that others made: the fonts,
# the prompt icons, the platform logos and the HUD art's notice
BUNDLED_DATA = ["port/assets/fonts/*.ttf", "port/linux/ui/fonts/*.ttf",
                "port/assets/prompts", "port/linux/ui/fonts/platform_icons", "port/assets/hud/NOTICE.md"]
LICENSE_FILE = re.compile(r"^(LICEN[CS]E|COPYING|COPYRIGHT|NOTICE)|OFL|CC0|-LICENSE", re.IGNORECASE)
ALL_FEATURES = list(notices.FEATURES)


def manifest():
    return json.loads((ROOT / "port/notices/components.json").read_text(encoding="utf-8"))


def covered():
    paths = set()
    for entry in manifest()["components"]:
        paths.update(entry["covers"])
        paths.update(entry.get("files", []))
    for text in manifest()["shared_texts"].values():
        paths.add(text["file"])
    return paths


def is_covered(path, paths):
    return any(path == entry or path.startswith(entry.rstrip("/") + "/") for entry in paths)


def normalized(text):
    return " ".join(text.split())


def test_every_third_party_library_has_an_entry():
    paths = covered()
    missing = [folder.relative_to(ROOT).as_posix() for folder in sorted((ROOT / "port/third_party").iterdir())
               if folder.is_dir() and not is_covered(folder.relative_to(ROOT).as_posix(), paths)]
    assert not missing, f"no entry in port/notices/components.json for {missing}"


def test_every_bundled_font_and_data_set_has_an_entry():
    paths = covered()
    found = [path.relative_to(ROOT).as_posix() for pattern in BUNDLED_DATA for path in sorted(ROOT.glob(pattern))]
    assert found, "the bundled data's paths have moved: update BUNDLED_DATA"
    missing = [path for path in found if not is_covered(path, paths)]
    assert not missing, f"no entry in port/notices/components.json for {missing}"


def test_every_license_file_under_port_has_an_entry():
    """a license file anywhere under port/ (a new vendored library's, a font's)
    is listed, so that its text reaches the downloads"""
    paths = covered()
    missing = []
    for path in sorted((ROOT / "port").rglob("*")):
        relative = path.relative_to(ROOT).as_posix()
        if (path.is_file() and path.suffix != ".py" and LICENSE_FILE.search(path.name) and "/build" not in relative
                and not relative.startswith("port/android/app/build") and not is_covered(relative, paths)):
            missing.append(relative)
    assert not missing, f"license files with no entry in port/notices/components.json: {missing}"


def test_entries_are_complete():
    shared = manifest()["shared_texts"]
    names = set()
    for entry in manifest()["components"]:
        assert entry["name"] not in names, entry["name"]
        names.add(entry["name"])
        for field in ("use", "source", "copyright", "license", "packages", "covers"):
            assert entry.get(field) is not None, f"{entry['name']}: no {field}"
        assert entry["copyright"], entry["name"]
        assert set(entry["packages"]) <= set(notices.PACKAGES), entry["name"]
        assert entry.get("requires") in (None, *notices.FEATURES), entry["name"]
        # (a license text, or a credit for what needs none)
        assert entry.get("files") or entry.get("shared") or entry.get("credit"), entry["name"]
        assert entry.get("shared") in (None, *shared), entry["name"]
        for name in [*entry.get("files", []), *entry["covers"]]:
            assert (ROOT / name).exists(), f"{entry['name']}: {name} is not in the repository"


@pytest.mark.parametrize("package", notices.PACKAGES)
def test_generated_file_carries_every_license_text(package, tmp_path):
    output = notices.write(tmp_path / notices.NAME, package, ALL_FEATURES)
    text = normalized(output.read_text(encoding="utf-8"))
    entries = notices.components(package, ALL_FEATURES)
    assert entries
    for entry in entries:
        assert normalized(entry["name"]) in text
        for line in entry["copyright"]:
            assert normalized(line) in text, f"{entry['name']}: {line}"
        for name in entry.get("files", []):
            assert normalized(notices.read_text(name)) in text, f"{entry['name']}: {name} not carried in full"
        if entry.get("shared"):
            shared = manifest()["shared_texts"][entry["shared"]]["file"]
            assert normalized(notices.read_text(shared)) in text, f"{entry['name']}: {shared}"
    assert "https://github.com/ChupathingyCE/chupathingyce" in text
    for name in notices.COMMUNITY_FILES:
        assert normalized(notices.read_text(name)) in text
    assert "LICENSE.txt" in text


def test_ark_pins_and_patch_sources_reach_player_credits():
    header = notices.read_text("port/linux/src/ark_component.h")
    pins = re.findall(r'#define ARK_(?:ODST_)?REVISION "([0-9a-f]{40})"', header)
    assert len(pins) == 2
    credits = notices.read_text("CONTRIBUTORS.md")
    packaged = notices.render("game", [])
    repository = "https://github.com/ChupathingyCE/chupathingyce"
    sources = {f"{repository}/commit/{pin}" for pin in pins}
    patches = sorted((ROOT / "tools/ark-patches").glob("*.patch"))
    assert patches
    level = int(re.search(r"(?m)^#define ARK_ODST_PATCH_LEVEL (\d+)$", header)[1])
    # Staged source may be newer than the qualified Windows companion.
    assert [int(p.name[:4]) for p in patches[:level]] == list(range(1, level + 1))
    assert f"0001–{level:04d}." in credits
    for patch in patches:
        provenance, diff, _ = patch.read_text(encoding="utf-8").partition("\ndiff --git ")
        assert diff and f"Upstream: {repository}" in provenance and "Upstream-License:" in provenance, patch
        # Each local adaptation also has a named implementation credit.
        # A build pin alone identifies the archive, not the work adapted.
        patch_id = patch.name.split("-", 1)[0]
        byline = next((row for row in credits.splitlines()
                       if row.startswith(f"| Ark patch {patch_id} ")), "")
        assert re.search(re.escape(repository) + r"/commit/[0-9a-f]{40}\b", byline), patch
        assert byline in packaged, patch
        sources.update(f"{repository}/commit/{sha}" for sha in re.findall(r"\b[0-9a-f]{40}\b", provenance))
        sources.update(re.findall(re.escape(repository) + r"/pull/\d+", provenance))
    for source in sorted(sources):
        assert source in credits and source in packaged, source


def test_upstream_source_references_ship_in_both_packages():
    """A direct link or a shortened source revision must resolve in the offline credits.

    Work in exported trees too. Do not fetch, consult a moving branch or infer an
    author from the person who merged the change.
    """
    credit = "\n".join(notices.read_text(path) for path in ("CONTRIBUTORS.md", "THIRD_PARTY_NOTICES.md"))
    links = re.compile(r"https://github\.com/([\w.-]+/[\w.-]+)/(commit|pull)/([0-9a-f]+)\b")
    revisions = {}
    for repo, kind, ref in links.findall(credit):
        if kind == "commit":
            assert re.fullmatch("[0-9a-f]{40}", ref), (repo, ref)
            revisions.setdefault(repo.casefold(), set()).add(ref)
        else:
            assert ref.isdecimal() and int(ref) > 0, (repo, ref)
    aliases = {
        "goath1": "OpenH1/goath1", "openh1": "OpenH1/goath1",
        "chupathingy": "ChupathingyCE/chupathingyce", "chupathingyce": "ChupathingyCE/chupathingyce",
        "opence": "OpenCommunityEdition/OpenCE", "gulchce": "chestahh/GulchCE",
        "slipstreamce": "thelinkin3000/SlipstreamCE", "opence-faber": "SutlabSol/OpenCE-Faber",
    }
    shorthand = re.compile(rb"\b(" + b"|".join(k.encode() for k in aliases)
                           + rb")(?:/[\w.-]+)?(?:\s+#\d+)?[ :@]+([0-9a-f]{7,40})\b", re.I)
    missing = []
    for folder in ("source", "port/linux", "port/windows", "tools"):
        for path in (ROOT / folder).rglob("*"):
            # Renderer backends and generated native tag tables also carry upstream revisions.
            if path.suffix.lower() not in (".c", ".cc", ".cpp", ".h", ".hpp", ".inl", ".inc",
                                           ".glsl", ".hlsl", ".py", ".patch") or path == Path(__file__):
                continue
            body = path.read_bytes()
            if b"github.com/" in body:
                for repo, kind, ref in links.findall(body.decode("utf-8", errors="replace")):
                    if kind == "pull" and f"https://github.com/{repo}/pull/{ref}" not in credit:
                        missing.append((path.relative_to(ROOT), repo, kind, ref))
                    if kind == "commit" and ref not in revisions.get(repo.casefold(), ()):
                        missing.append((path.relative_to(ROOT), repo, kind, ref))
            for alias, token in shorthand.findall(body):
                repo = aliases[alias.decode().lower()].casefold()
                if sum(s.startswith(token.decode()) for s in revisions.get(repo, ())) != 1:
                    missing.append((path.relative_to(ROOT), repo, token.decode()))
    assert not missing, missing
    for package in ("game", "server"):
        rendered = normalized(notices.render(package, []))
        for doc in ("CONTRIBUTORS.md", "THIRD_PARTY_NOTICES.md"):
            assert normalized(notices.read_text(doc)) in rendered, (package, doc)


def test_locally_available_sources_credit_the_git_author():
    """Use the original author, even if a different developer merged the patch."""
    if not (ROOT / ".git").exists() or not shutil.which("git"):
        pytest.skip("No local Git history in this source export")
    refs = []
    for doc in ("CONTRIBUTORS.md", "THIRD_PARTY_NOTICES.md"):
        paragraphs = notices.read_text(doc).split("\n\n")
        for index, paragraph in enumerate(paragraphs):
            # Some tables are introduced by a shared author credit.
            intro = paragraphs[index - 1] if index and paragraph.startswith("|") else ""
            for line in paragraph.splitlines():
                for sha in re.findall(r"https://github\.com/[\w.-]+/[\w.-]+/commit/([0-9a-f]{40})\b", line):
                    refs.append((doc, sha, line, intro))
    assert refs
    git = ["git", "--no-lazy-fetch", "-C", str(ROOT)]
    # A shallow checkout may have none of the upstream remotes. Never
    # contact a promisor remote or require a developer to clone extra forks.
    result = subprocess.run([*git, "cat-file", "--batch-check=%(objecttype) %(objectname)"],
                            input="".join(sha + "\n" for sha in sorted({r[1] for r in refs})),
                            capture_output=True, text=True, timeout=15)
    if result.returncode and "unknown option: --no-lazy-fetch" in result.stderr:
        pytest.skip("Git lacks offline object lookup")
    result.check_returncode()
    commits = [row.split()[1] for row in result.stdout.splitlines() if row.startswith("commit ")]
    if not commits:
        pytest.skip("No cited upstream commits in the local object database")
    records = subprocess.check_output([*git, "log", "--no-walk=unsorted", "--no-show-signature",
                                       "--format=%H%x09%an", "--stdin"],
                                      input="\n".join(commits) + "\n", encoding="utf-8", timeout=15)
    authors = dict(row.split("\t", 1) for row in records.splitlines())
    assert set(authors) == set(commits)
    missing = []
    for doc, sha, line, intro in refs:
        if sha in authors:
            name = authors[sha].strip()
            # An owner in a URL alone is not a visible developer credit.
            visible = re.sub(r"https?://[^\s)]+", "", line + "\n" + intro)
            if not name or not re.search(r"(?<!\w)" + re.escape(name) + r"(?!\w)", visible, re.I):
                missing.append((doc, sha, name))
    assert not missing, missing


def test_runtime_credits_and_optional_provider_notices():
    credits = notices.read_text("CONTRIBUTORS.md")
    for ref in ("OpenCommunityEdition/OpenCE", "ChupathingyCE/chupathingyce", "OpenH1/goath1",
                "thelinkin3000/SlipstreamCE", "SutlabSol/OpenCE-Faber", "chestahh/GulchCE"):
        assert re.search(re.escape(f"https://github.com/{ref}/commit/") + "[a-f0-9]{40}\\)", credits)
    for package in ("game", "server"):
        text = notices.render(package, [])
        assert "Copyright (c) 2015, Ben Vanik." in text
        assert "OpenRemix Win64 supplemental dependency notices" not in text
    provider = notices.render("game", ["openremix-win64"])
    assert notices.OPENREMIX_WIN64_SHA256 in provider
    for name in ("third_party/nrd/LICENSE.txt", "LICENSE-blue-noise.txt", "third_party/xz-embedded/COPYING",
                 "OpenUSD-LICENSE.txt", "MIT License", "Musa Haji", "1998-2020 Matt Pharr"):
        assert name in provider


@pytest.mark.parametrize("provider_sha", notices.OPENREMIX_NOTICE_HASHES)
def test_private_windows_notices_retain_owner_edits_and_pin_the_runtime(tmp_path, provider_sha):
    import forerunner_playtest as playtest

    current = tmp_path / "Latest"
    current.mkdir()
    first = tmp_path / "first"
    first.mkdir()
    for name in ("halo.exe", "forerunner.exe"):
        (current / name).write_bytes(b"unchanged")
    plan = playtest.stage_runtime_notices(current, first, "0123abcd", provider_sha)
    assert not (current / notices.NAME).exists()
    playtest.install_runtime_notices(plan)
    document = current / notices.NAME
    assert (current / "LICENSE.txt").read_bytes() == (ROOT / "LICENSE").read_bytes()
    text = document.read_text(encoding="utf-8")
    assert "/tree/0123abcd" in text and provider_sha in text and "g0atbutt" in text
    second = tmp_path / "second"
    second.mkdir()
    playtest.install_runtime_notices(playtest.stage_runtime_notices(current, second, "22222222"))
    assert "/tree/22222222" in document.read_text(encoding="utf-8")
    assert notices.OPENREMIX_WIN64_SHA256 not in document.read_text(encoding="utf-8")
    third = tmp_path / "third"
    third.mkdir()
    pending = playtest.stage_runtime_notices(current, third, "33333333")
    license_file = current / "LICENSE.txt"
    original = license_file.read_bytes()
    license_file.write_bytes(original + b"owner edit")
    with pytest.raises(ValueError, match="Preserving changed"):
        playtest.validate_runtime_notices(pending)
    license_file.write_bytes(original)
    playtest.validate_runtime_notices(pending)
    edited = document.read_bytes() + b"local notes"
    document.write_bytes(edited)
    with pytest.raises(ValueError, match="Preserving changed"):
        playtest.install_runtime_notices(pending)
    with pytest.raises(ValueError, match="existing or edited"):
        playtest.stage_runtime_notices(current, third, "44444444")
    assert document.read_bytes() == edited
    assert all((current / name).read_bytes() == b"unchanged" for name in ("halo.exe", "forerunner.exe"))


def test_fetched_licenses_match_ours():
    """a build's downloaded libraries (SDL3, bgfx's) whose license is in the
    build folder: the same text as port/notices' copy (nothing to compare
    without a build)"""
    assert notices.check_fetched() == []


def test_packages_and_features_choose_entries():
    game = {entry["name"] for entry in notices.components("game", [])}
    server = {entry["name"] for entry in notices.components("server", [])}
    desktop = {entry["name"] for entry in notices.components("game", ALL_FEATURES)}
    assert "Opus" in game and "Opus" not in server
    assert "SDL3" not in game and "SDL3" in desktop
    assert "SPIRV-Cross" in desktop and "glslang" in desktop and "glslang" not in game
    assert "Mbed TLS" in server and "Cyborg Interface Gothic" in server


@pytest.fixture
def fresh_commit():
    """(tools/version.py keeps the commit it found)"""
    notices.commit.cache_clear()
    yield
    notices.commit.cache_clear()


def test_appimage_and_vulkan_entries(tmp_path):
    """the AppImage's runtime only in the AppImage's notices (with the musl,
    Zstandard and zlib sections its libfuse entry points to); the Vulkan
    headers only with the Vulkan back end"""
    linux64 = ["sdl3", "bgfx", "vulkan"]
    names = {entry["name"] for entry in notices.components("game", linux64)}
    assert "Vulkan headers" in names and "AppImage runtime" not in names
    assert "Vulkan headers" not in {entry["name"] for entry in notices.components("game", ["sdl3", "bgfx"])}
    appimage = {entry["name"] for entry in notices.components("game", [*linux64, "appimage"])}
    for name in ("AppImage runtime", "libfuse (in the AppImage runtime)", "squashfuse (in the AppImage runtime)",
                 "mimalloc (in the AppImage runtime)", "musl", "Zstandard", "zlib"):
        assert name in appimage, name
    # (tools/linux_appimage.py reads the linux64 build's features back)
    written = notices.write(tmp_path / notices.NAME, "game", linux64)
    assert notices.features_in(written) == linux64
    notices.write(written, "game", [*notices.features_in(written), "appimage"])
    assert notices.features_in(written) == [*linux64, "appimage"]
    assert "GNU LESSER GENERAL PUBLIC LICENSE" in written.read_text(encoding="utf-8")


def test_header_names_the_source(monkeypatch, fresh_commit):
    monkeypatch.setenv("HALO_VERSION", "1.2.3")
    monkeypatch.setenv("HALO_RELEASE_BUILD", "1")
    monkeypatch.setenv("HALO_COMMIT", "0123abcd")
    text = notices.render("game", [])
    assert "https://github.com/LeftoverProductionsTeam/Project-Forerunner/tree/v1.2.3" in text
    monkeypatch.delenv("HALO_RELEASE_BUILD")
    monkeypatch.delenv("HALO_UPDATE_CHANNEL", raising=False)
    monkeypatch.setenv("HALO_VERSION", "1.2.3-nightly.4")
    assert "https://github.com/LeftoverProductionsTeam/Project-Forerunner/tree/0123abcd" in notices.render("game", [])


def test_packages_carry_the_consolidated_notices():
    """Native distributions and Android APKs use the existing generator."""
    ci_build = (ROOT / "tools/ci_build.py").read_text(encoding="utf-8")
    assert 'third_party_notices.write(dist / third_party_notices.NAME, "game", features)' in ci_build
    assert 'third_party_notices.write(dist / third_party_notices.NAME, "server")' in ci_build
    for build in ("tools/android_build.py", "tools/android32_build.py", "tools/android64_build.py"):
        text = (ROOT / build).read_text(encoding="utf-8")
        assert "ninja_notices(n, " in text, build
        assert "bcdec-LICENSE" not in text, build
