"""A co-op host's script looping sounds: where nothing draws (a dedicated server), one that plays once is ended in time."""
import re
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import CHECK_FAILED, build, constant, enum_with, function, mutated, read, run, structure

# a fault in network_coop.c, the function it is in, and the case that must catch it
NEGATIVE_CONTROLS = {
    'missed-dedicated': (('if (dedicated_server_active())', 'if (0)'),
                         'host_plays_no_sound', 'dedicated-drawing'),
    'never-ended': (('if (length > 0 && played >= length + LOOPING_SOUND_END_MARGIN_TICKS &&', 'if (0 &&'),
                    'host_send_looping_sounds', 'ended'),
    'resent-to-the-end': ((' && !(length > 0 && played + LOOPING_SOUND_END_MARGIN_TICKS >= length)', ''),
                          'host_send_looping_sounds', 'not-resent-near-end'),
    'ended-where-drawn': (('host_plays_no_sound() ? host_looping_sounds[index].length : 0', 'host_looping_sounds[index].length'),
                          'host_send_looping_sounds', 'drawing-host'),
    'alternate-loop-ignored': (('MAX(looping_sound_part_milliseconds(track->loop_sound.index),\n'
                                '\t\t\t\tlooping_sound_part_milliseconds(track->alternate_loop_sound.index))',
                                'looping_sound_part_milliseconds(track->loop_sound.index)'),
                               'looping_sound_play_once_ticks', 'length'),
    'huge-length-kept': (('return PIN(length, 0, MAXIMUM_LOOPING_SOUND_PART_MILLISECONDS);', 'return length;'),
                         'looping_sound_part_milliseconds', 'length'),
    'start-time-kept': (('\t\t\thost_looping_sounds[index].start_time = game_time_get();\n', ''),
                        'network_coop_note_sound', 'started-again'),
    'time-not-sent': (('\t\t\t\tevent->target = played * 1000 / TICKS_PER_SECOND;\n', '\t\t\t\t;\n'),
                      'host_send_looping_sounds', 'resent-time'),
    'music-time-sent': (('if (host_looping_sounds[index].length > 0 && played > 0)', 'if (played > 0)'),
                        'host_send_looping_sounds', 'resent-time'),
}


def generated(fault=None, faulty_function=None):
    coop = read('port/linux/game/network_coop.c')
    sound = read('source/sound/game_sound.c')
    definitions = read('source/sound/sound_definitions.h')
    tags = read('source/tag_files/tag_groups.h')
    net = read('port/linux/game/network_distributed.h')
    types = '#define MAXIMUM_QUEUED_EVENTS %d\n#define EVENT_SENDS %d\n' % (
        constant(coop, 'MAXIMUM_QUEUED_EVENTS'), constant(coop, 'EVENT_SENDS'))
    types += structure(net, 'distributed_message_header') + '\n'
    types += structure(coop, 'distributed_coop_event') + '\n'
    types += structure(coop, 'distributed_coop_events_message') + '\n'
    types += enum_with(coop, '_coop_event_sound') + '\n'
    types += enum_with(read('port/linux/game/network_coop.h'), '_coop_nav_point_unit_flag') + '\n'
    types += enum_with(read('port/linux/game/network_distributed.h'), '_coop_sound_impulse') + '\n'
    types += enum_with(definitions, '_looping_sound_fake_impulse_sound_bit') + '\n'
    types += enum_with(definitions, 'MAXIMUM_TRACKS_PER_LOOPING_SOUND') + '\n'
    for name in ('tag_block', 'tag_reference'):
        types += structure(tags, name) + '\n'
    for name in ('looping_sound_scale_modifiers', 'looping_sound_track', 'looping_sound_definition'):
        types += structure(definitions, name) + '\n'
    # the host's list of looping sounds, as network_coop.c declares it
    host = re.search(r'^enum\n\{\n\tMAXIMUM_LOOPING_SOUNDS.*?^static short host_looping_sound_stop_count;\n', coop, re.M | re.S)
    assert host, 'host_looping_sounds not found in network_coop.c'
    types += host.group(0)
    code = ''
    for name in ('host_looping_sound_find', 'looping_sound_part_milliseconds', 'looping_sound_play_once_ticks',
                 'host_plays_no_sound', 'host_resend_looping_sound_stops', 'host_send_looping_sounds', 'network_coop_note_sound'):
        text = function(coop, name)
        if fault and name == faulty_function:
            text = mutated(text, *fault)
        code += text + '\n'
    for name in ('unattached_looping_sound_stop', 'scripted_looping_sound_stop_internal', 'scripted_looping_sound_stop',
                 'unattached_looping_sound_start', 'scripted_looping_sound_start'):
        code += function(sound, name) + '\n'
    code += function(sound, 'game_sound_restore') + '\n'
    code += function(sound, 'game_sound_next_scripted_loop') + '\n'
    code += function(coop, 'checkpoint_scripted_loops') + '\n'
    queue = re.search(r'^static struct\n\{\n\tstruct distributed_coop_event events\[MAXIMUM_QUEUED_EVENTS\];.*?^} coop_events;', coop, re.M | re.S)
    assert queue
    queue_code = queue.group(0) + '\n' + '\n'.join(function(coop, name) for name in (
        'regional_world_sync_active', 'authored_multiplayer_device_sync', 'network_coop_devices_remote', 'event_new', 'host_send_events', 'network_coop_private_sound',
        'regional_unit_nav_point', 'network_coop_note_script_facing', 'client_apply_script_facing', 'network_coop_handle_events'))
    audio_code = '\n'.join(function(sound, name) for name in (
        'scripted_sound_trace', 'scripted_sound_new_internal', 'scripted_sound_new', 'scripted_sound_new_private', 'scripted_sound_time'))
    return (('types.inc', types), ('under_test.inc', code), ('event_queue.inc', queue_code), ('impulse.inc', audio_code))


@pytest.mark.parametrize('case', ['checkpoint-music', 'checkpoint-guest', 'length', 'ended', 'dedicated-drawing', 'not-resent-near-end', 'drawing-host', 'music', 'no-length',
                                  'started-again', 'queue-full', 'resent-time', 'missed-stop', 'restart', 'non-host',
                                  'full-stop', 'ended-locally', 'both-full', 'expired-both-full', 'retries-full', 'private-events', 'private-slot', 'script-facing',
                                  'private-audio', 'ordinary-impulse', 'inaudible-dialogue', 'regional-fracture-events', 'regional-device-authority', 'authored-device-scope'])
def test_host_looping_sounds(case):
    status, output = run(build('coop_host_looping_sounds', generated()), case)
    assert status == 0, output


@pytest.mark.parametrize('control', NEGATIVE_CONTROLS)
def test_negative_control(control):
    fault, faulty_function, case = NEGATIVE_CONTROLS[control]
    status, output = run(build('coop_host_looping_sounds', generated(fault, faulty_function)), case)
    assert status == CHECK_FAILED, f'network_coop.c with a fault ({control}) passed {case!r}: the test cannot see it'


def test_scripted_speech_after_death(tmp_path):
    from test_hud_button_style import run_c

    run_c(tmp_path, r"""
#include <assert.h>
#include <string.h>
enum { NONE=-1, _object_dead_bit=0, TRUE=1, FALSE=0,
       _unit_speech_scripted=2, _unit_play_speech_immediate=3 };
#define TEST_FLAG(x,b) ((x)&(1U<<(b)))
#define MAX(x,y) ((x)>(y)?(x):(y))
#define csmemset memset
#define unit_get(i) (&speaker)
#define unit_test_speech(...) 0
#define ai_communication_packet_new(p) (*(p)=1)
#define ai_communication_started(...) (++started)
#define match_assert(file,line,ok) do { if(!(ok)) ++failed; } while(0)
struct unit_speech_item { int priority,vocalization_type,sound_definition_index,pause_time,ai; };
struct unit_datum {
 struct { int damage_flags; } object;
 struct { struct {
  struct unit_speech_item current;
  int impulse_sound_index,played,pre_delay_timer;
 } speech; } unit;
};
static struct unit_datum speaker;
static int started,failed;
static void unit_speak(long i,short play,struct unit_speech_item *s){
 if(!speaker.object.damage_flags && i==1) speaker.unit.speech.current=*s;
}
""" + function(read("source/units/unit_dialogue.c"), "unit_notify_impulse_sound") + r"""
int main(void){
 unit_notify_impulse_sound(1,11,42);
 assert(!failed && speaker.unit.speech.current.sound_definition_index==11);
 speaker.object.damage_flags=1;
 speaker.unit.speech.played=0;
 unit_notify_impulse_sound(1,12,43);
 assert(!failed && started==2 && speaker.unit.speech.played);
 assert(speaker.unit.speech.current.sound_definition_index==11);
 speaker.object.damage_flags=0;
 unit_notify_impulse_sound(2,13,44);
 assert(failed==1);
 return 0;
}
""")
