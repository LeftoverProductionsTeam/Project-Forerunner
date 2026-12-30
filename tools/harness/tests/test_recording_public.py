"""The real filter of a recording's public copy (port/linux/game/network_recording.c, public_records): no player's
hardware id or address, no fair play verdict and no refused move reaches what anyone may watch; the rest is kept."""

import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import build, enum_with, function, mutated, read, run  # noqa: E402

CASES = ["in-place-filter", "delay-full", "delay-bytes", "delay-drain", "delay-write-failure", "network-segments", "solo-campaign", "session-collision", "regional-camera", "film-library", "film-window", "game-audio", "camera-timing", "actor-poses", "camera-recovery", "flush-failure", "camera-cuts", "no-private-data", "hit-without-verdict", "no-moves", "truncated", "no-moderation-events", "no-team-chat", "no-camera-track"]

# a fault in public_records, and the case that must catch it
NEGATIVE_CONTROLS = {
    "early-delay": (("if (!all && (long long)now", "if (!all && recording.pending_count < PUBLIC_MAXIMUM_BLOCKS && (long long)now"), "delay-full"),
    "private-data-kept": (("if (type == _record_player)", "if (0 && type == _record_player)"),
                          "no-private-data"),
    "verdict-kept": (("csmemset(out + written + 5 + 18, 0, 9);", ";"), "hit-without-verdict"),
    "audio-track-kept": (("type == _record_game_audio || ", ""), "no-camera-track"),
    "projectile-track-kept": ((" || type == _record_projectiles", ""), "no-camera-track"),
    "loose-track-kept": ((" || type == _record_loose_weapons", ""), "no-camera-track"),
    "actor-track-kept": ((" || type == _record_actors", ""), "no-camera-track"),
    "camera-kept": (("type == _record_camera || type == _record_camera_bsp", "type == _record_camera_bsp"),
                    "no-camera-track"),
    "camera-bsp-kept": (("type == _record_camera || type == _record_camera_bsp", "type == _record_camera"),
                        "no-camera-track"),
    "moves-kept": (("if (type == _record_move)\n\t\t\tcontinue;", ""), "no-moves"),
    "join-shown-live": (("type != _record_tag && type != _record_player &&", "type != _record_tag &&"),
                        "no-private-data"),
    "team-chat-kept": (("payload[5] == RECORDING_CHAT_SCOPE_TEAM", "0"), "no-team-chat"),
    "flags-kept": (("(payload[4] == RECORDING_EVENT_MODERATION || payload[4] == RECORDING_EVENT_FLAG)", "(0)"),
                   "no-moderation-events"),
}


def generated(fault=None):
    source = read("port/linux/game/network_recording.c").replace("\r\n", "\n")
    code = function(source, "public_records") + "\n" + function(source, "network_recording_review_cut")
    code += "\n" + "\n".join(function(source, name) for name in (
        "recording_begin", "recording_camera_begin", "recording_open_file", "recording_create_session", "block_write", "public_finish", "public_write", "public_write_due", "public_add"))
    if fault:
        code = mutated(code, *fault)
    records = enum_with(source, "_record_player") + "\n" + enum_with(source, "RECORDING_EVENT_MODERATION") + "\n"
    return (("records.inc", records), ("under_test.inc", code + "\n"),
            ("review.inc", enum_with(source, "ACTOR_HEADER_BYTES") + "\n" +
             "\n".join(function(source, name) for name in (
                 "review_basename", "review_order", "review_farther", "review_collect",
                 "recording_read_u32", "recording_read_real", "actor_u16", "actor_center",
                 "review_camera_bsp_record", "network_recording_solo_end", "recording_segment_full", "recording_continue_private_game", "recording_solo_frame", "review_audio_record", "review_advance", "review_seek_time", "review_elapsed", "review_pose_record", "review_actor_sample", "network_recording_review_has_loose_weapons", "network_recording_review_has_projectiles", "network_recording_review_has_actors", "review_read")) + "\n#undef error\n#define error(...) ((void)0)\n" +
             function(source, "network_recording_review_update")))


@pytest.mark.parametrize("case", CASES)
def test_case(case):
    status, output = run(build("recording_public", generated()), case)
    assert status == 0, output


@pytest.mark.parametrize("control", NEGATIVE_CONTROLS)
def test_negative_control(control):
    fault, case = NEGATIVE_CONTROLS[control]
    status, output = run(build("recording_public", generated(fault)), case)
    assert status != 0, f"{control}: {case} did not catch it"
