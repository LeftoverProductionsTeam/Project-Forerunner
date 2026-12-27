/*
CE_VORBIS.C

Halo PC's Ogg Vorbis sounds decoded to 16-bit PCM (ce_resources.c), with
stb_vorbis (port/third_party/stb).
*/

#ifdef HALO_CUSTOM_EDITION

#define STB_VORBIS_NO_STDIO
#define STB_VORBIS_NO_PUSHDATA_API
#include <stdlib.h>
#include <math.h>
#include <stdatomic.h>
#include <string.h>
#include "../src/port_config.h"
#include "ce_resample.h"
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#endif
/* (port/third_party/stb, a game include directory: port/linux/port.json) */
#include "stb_vorbis.c"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

/* the most samples per channel a sound's permutation is decoded to (as
ce_resources.c keeps no more), and the most channels (the game's sounds are
mono or stereo) */
#define CE_VORBIS_MAXIMUM_FRAMES 0x1000000
#define CE_VORBIS_MAXIMUM_CHANNELS 2

/* an Ogg Vorbis stream's samples, interleaved 16-bit (malloc'd: free them),
their channels and rate; the count of samples per channel, or -1. As
stb_vorbis_decode_memory, but a stream of more channels than a sound has, or
longer than one is kept, is refused as it is found to be, not decoded whole
first (a map's sounds are anyone's) */
int ce_vorbis_decode(const unsigned char *data, int size, int *channels, int *sample_rate, short **samples)
{
	int error = 0;
	stb_vorbis *vorbis = stb_vorbis_open_memory(data, size, &error, NULL);
	short *buffer;
	int frames = 0;
	int capacity, used = 0;

	*samples = NULL;
	if (!vorbis)
		return -1;
	*channels = vorbis->channels;
	*sample_rate = (int)vorbis->sample_rate;
	if (vorbis->channels < 1 || vorbis->channels > CE_VORBIS_MAXIMUM_CHANNELS)
	{
		stb_vorbis_close(vorbis);
		return -1;
	}
	capacity = vorbis->channels * 4096;
	buffer = malloc((size_t)capacity * sizeof(*buffer));
	while (buffer)
	{
		int count = stb_vorbis_get_frame_short_interleaved(vorbis, vorbis->channels, buffer + used, capacity - used);

		if (!count)
		{
			*samples = buffer;
			stb_vorbis_close(vorbis);
			return frames;
		}
		frames += count;
		used += count * vorbis->channels;
		if (frames > CE_VORBIS_MAXIMUM_FRAMES)
			break;
		if (used + vorbis->channels * 4096 > capacity)
		{
			short *larger = realloc(buffer, (size_t)capacity * 2 * sizeof(*buffer));

			if (!larger)
				break;
			buffer = larger;
			capacity *= 2;
		}
	}
	if (buffer)
		free(buffer);
	stb_vorbis_close(vorbis);
	return -1;
}

/* Kaiser-windowed sinc from erin.cena, OpenH1/goath1 85847b823e
(AGPL-3.0, #1156). See CONTRIBUTORS.md for Forerunner adaptations. */
#define RESAMPLE_ZERO_CROSSINGS 32
#define RESAMPLE_TABLE_STEPS 512
#define RESAMPLE_CUTOFF 0.9
#define RESAMPLE_KAISER_BETA 9.0
#define RESAMPLE_PI 3.14159265358979323846

static float resample_table[RESAMPLE_ZERO_CROSSINGS * RESAMPLE_TABLE_STEPS + 2];
static atomic_int resample_state;

static double bessel_i0(
	double x)
{
	double sum = 1.0;
	double term = 1.0;
	long k;

	for (k = 1; k < 64; k++)
	{
		term *= (x / (2.0 * k)) * (x / (2.0 * k));
		sum += term;
		if (term < sum * 1e-17)
			break;
	}

	return sum;
}

/* the windowed sinc, from its middle out to RESAMPLE_ZERO_CROSSINGS, made once */
static void resample_table_make(
	void)
{
	long index;
	double window_scale;
	int expected = 0;

	if (atomic_load(&resample_state) == 2)
		return;
	if (!atomic_compare_exchange_strong(&resample_state, &expected, 1))
	{
		while (atomic_load(&resample_state) != 2)
			;
		return;
	}
	window_scale = 1.0 / bessel_i0(RESAMPLE_KAISER_BETA);
	for (index = 0; index <= RESAMPLE_ZERO_CROSSINGS * RESAMPLE_TABLE_STEPS; index++)
	{
		double x = (double)index / RESAMPLE_TABLE_STEPS;
		double ratio = x / RESAMPLE_ZERO_CROSSINGS;
		double sinc = index ? sin(RESAMPLE_PI * x) / (RESAMPLE_PI * x) : 1.0;
		double window = bessel_i0(RESAMPLE_KAISER_BETA * sqrt(fmax(0.0, 1.0 - ratio * ratio))) * window_scale;

		resample_table[index] = (float)(sinc * window);
	}
	resample_table[RESAMPLE_ZERO_CROSSINGS * RESAMPLE_TABLE_STEPS + 1] = 0.0f;
	atomic_store(&resample_state, 2);
}

/* the windowed sinc `distance` zero crossings from its middle */
static double resample_weight(
	double distance)
{
	double at;
	long index;

	if (distance < 0.0)
		distance = -distance;
	if (distance >= RESAMPLE_ZERO_CROSSINGS)
		return 0.0;
	at = distance * RESAMPLE_TABLE_STEPS;
	index = (long)at;

	return resample_table[index] + (resample_table[index + 1] - resample_table[index]) * (at - index);
}

void ce_resample_sinc(const short *input, int frames, int channels, int rate,
	short *output, int count, int output_channels, int wanted)
{
	double cutoff = RESAMPLE_CUTOFF * fmin(1.0, (double)wanted / rate);
	double reach = RESAMPLE_ZERO_CROSSINGS / cutoff;
	int frame;

	resample_table_make();
	for (frame = 0; frame < count; frame++)
	{
		double at = (double)frame * rate / wanted;
		int first = (int)ceil(at - reach);
		int last = (int)floor(at + reach);
		double sums[2] = { 0.0, 0.0 };
		int source, channel;

		if (first < 0)
			first = 0;
		if (last >= frames)
			last = frames - 1;
		for (source = first; source <= last; source++)
		{
			double weight = resample_weight((at - source) * cutoff);
			for (channel = 0; channel < channels; channel++)
				sums[channel] += input[source * channels + channel] * weight;
		}
		if (channels == 2 && output_channels == 1)
			sums[0] = (sums[0] + sums[1]) * 0.5;
		else if (channels == 1)
			sums[1] = sums[0];
		for (channel = 0; channel < output_channels; channel++)
		{
			long value = lround(sums[channel] * cutoff);
			output[frame * output_channels + channel] = (short)(value < -32768 ? -32768 : value > 32767 ? 32767 : value);
		}
	}
}

/* Convert a stream to its tag's playback rate. Sinc accepts other source
rates within the mod decoder's limit. Classic keeps the original 2:1 and
1:2 conversions. On failure the caller still owns the original samples. */
int ce_vorbis_resample(short **samples, int frames, int channels, int rate, int wanted)
{
	short *in = *samples;
	int frame, channel;

	if (!in || frames <= 0 || frames > CE_VORBIS_MAXIMUM_FRAMES || channels < 1 ||
		channels > CE_VORBIS_MAXIMUM_CHANNELS || rate <= 0 || rate > 192000 ||
		(wanted != 22050 && wanted != 44100))
		return -1;
	if (rate == wanted)
		return frames;
	if (!strcmp(config_string("audio.resampler"), "sinc"))
	{
		double scaled = (double)frames * wanted / rate;
		short *out;

		if (scaled < 1 || scaled > CE_VORBIS_MAXIMUM_FRAMES)
			return -1;
		out = malloc((size_t)scaled * channels * sizeof(*out));
		if (!out)
			return -1;
		ce_resample_sinc(in, frames, channels, rate, out, (int)scaled, channels, wanted);
		free(in);
		*samples = out;
		return (int)scaled;
	}
	if (rate == wanted * 2)
	{
		int count = frames / 2;

		for (frame = 0; frame < count; frame++)
		{
			for (channel = 0; channel < channels; channel++)
			{
				in[frame * channels + channel] = (short)(((int)in[(2 * frame) * channels + channel] +
					(int)in[(2 * frame + 1) * channels + channel]) / 2);
			}
		}
		return count > 0 ? count : -1;
	}
	if (rate * 2 == wanted && frames <= CE_VORBIS_MAXIMUM_FRAMES / 2)
	{
		short *out = malloc((size_t)frames * 2 * (size_t)channels * sizeof(*out));

		if (!out)
			return -1;
		for (frame = 0; frame < frames; frame++)
		{
			for (channel = 0; channel < channels; channel++)
			{
				int here = in[frame * channels + channel];
				int next = frame + 1 < frames ? in[(frame + 1) * channels + channel] : here;

				out[(2 * frame) * channels + channel] = (short)here;
				out[(2 * frame + 1) * channels + channel] = (short)((here + next) / 2);
			}
		}
		free(in);
		*samples = out;
		return frames * 2;
	}
	return -1;
}

/* the samples ce_vorbis_decode gave (freed as stb_vorbis allocated them: the
game's units free through its own allocator, which takes no NULL: debug_free) */
void ce_vorbis_free(short *samples)
{
	if (samples)
		free(samples);
}

#endif
