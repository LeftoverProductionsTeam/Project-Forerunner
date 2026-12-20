/* Private HREC game mix. Frames are interleaved signed 16-bit stereo. */
#pragma once

enum { HREC_AUDIO_RATE = 24000, HREC_AUDIO_CAPACITY = HREC_AUDIO_RATE / 4 };
void hrec_audio_capture(int enabled);
unsigned hrec_audio_read(short *stereo, unsigned frames);
void hrec_audio_review(int enabled, float speed);
void hrec_audio_queue(const short *stereo, unsigned frames);
