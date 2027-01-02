/* (port, this fork: the 64-bit builds compile MCC's code, but play no MCC
map, mcc_cache.c's MCC_CACHE_64BIT_REFUSED: its tag addresses are a 32-bit
build's pointers, which this build's Xbox addresses are not) */
#if defined(HALO_64BIT) && defined(__clang__)
#pragma clang diagnostic ignored "-Wint-conversion"
#pragma clang diagnostic ignored "-Wint-to-pointer-cast"
#pragma clang diagnostic ignored "-Wpointer-to-int-cast"
#pragma clang diagnostic ignored "-Wpointer-integer-compare"
#pragma clang diagnostic ignored "-Wincompatible-pointer-types"
#endif
/* MCC audio normalization. An MCC-owned Vorbis adapter handles codec differences;
 * no Custom Edition state or sound conversion routine is used. A damaged or
 * unsupported permutation rejects the map, rather than quietly silencing it. */
#ifndef HALO_MCC
#include "../../../linux/include/halo_port_features.h"
#endif
#if !defined(HALO_MCC) || HALO_MCC /* Halo MCC maps (halo_port_features.h, above): a console builds this to nothing */
#include "cseries.h"
#include "errors.h"
#include "sound/sound_definitions.h"
#include "../../../linux/game/mcc_runtime.h"
#include "../../../linux/game/mcc_resources.h"
#include "../../../linux/game/mcc_vorbis.h"
#include "../../../linux/game/mcc_loading.h"
#include "../../../linux/game/content_audio.h"
#include <stdlib.h>
#include <string.h>
#include "../../../linux/game/mcc_host_memory.h"

#define MCC_AUDIO_BASE 0x50000000u
#define MCC_AUDIO_LIMIT 0x10000000u
#define MCC_AUDIO_STORAGE_LIMIT 0x40000000u
#define MCC_AUDIO_FRAME_LIMIT 0x1000000u

struct mcc_audio_storage { unsigned char *bytes; uint32_t used, capacity, limit, handle; };
/* Cache reads carry the owning sound tag. Its virtual offsets can therefore
 * be reused by other sounds, just as MCC bitmap offsets are scoped by tag. */
struct mcc_audio_tags {
    struct mcc_audio_storage *items;
    uint32_t count,used,capacity,stream_end;
};
struct mcc_pcm { short *samples; uint32_t frames, rate; int channels, vorbis_owned; };
struct mcc_ima { int value, step; };

/* (the IMA ADPCM step and its tables, part of the public codec format:
content_audio.c). MCC's block decoder starts each channel from its header
and takes all 64 nibbles as samples, not the mixer's (the header's sample
first): it stays MCC's own. What this file writes is the mixer's format,
content_xbox_adpcm_encode's. */
static int mcc_ima_advance(struct mcc_ima *state, unsigned code)
{
    int quantizer=mcc_ima_steps[state->step];
    int delta=quantizer/8;
    if (code&1) delta+=quantizer/4;
    if (code&2) delta+=quantizer/2;
    if (code&4) delta+=quantizer;
    state->value+=(code&8) ? -delta : delta;
    state->value=PIN(state->value,-32768,32767);
    state->step=PIN(state->step+mcc_ima_changes[code&7],0,88);
    return state->value;
}

static unsigned mcc_ima_quantize(struct mcc_ima *state, int sample)
{
    int error=sample-state->value, divisor=mcc_ima_steps[state->step];
    unsigned code=error<0 ? 8 : 0, bit;
    if (error<0) error=-error;
    for (bit=4; bit; bit>>=1,divisor>>=1) {
        if (error>=divisor) {code|=bit; error-=divisor;}
    }
    /* The loop has already subtracted every selected step from error.
     * The only remaining predictor term is the IMA eighth-step bias. */
    int predicted=sample+((code&8) ? error-divisor : divisor-error);
    state->value=PIN(predicted,-32768,32767);
    state->step=PIN(state->step+mcc_ima_changes[code&7],0,88);
    return code;
}

static int mcc_pcm_open(unsigned char const *bytes, uint32_t size, int compression,
    int channels, uint32_t rate, int decode_adpcm, struct mcc_pcm *pcm)
{
    uint32_t i;
    memset(pcm,0,sizeof(*pcm));
    pcm->channels=channels; pcm->rate=rate;
    if (compression==3) {
        pcm->vorbis_owned=1;
        return mcc_vorbis_decode(bytes,size,MCC_AUDIO_FRAME_LIMIT,
            &pcm->samples,&pcm->frames,&pcm->rate,&pcm->channels);
    }
    if (compression==0) {
        if (size%(2*channels)) return 0;
        pcm->frames=size/(2*channels);
    } else if (compression==1) {
        if (size%(36*channels)) return 0;
        pcm->frames=size/(36*channels)*64;
    } else return 0;
    if (!pcm->frames || pcm->frames>MCC_AUDIO_FRAME_LIMIT) return 0;
    /* Same-rate ADPCM stays in the original cache or is copied verbatim.
     * Validate every channel header even when no PCM buffer is needed. */
    if (compression!=1 || decode_adpcm) {
        pcm->samples=malloc(pcm->frames*channels*sizeof(short));
        if (!pcm->samples) return 0;
    }
    if (!compression) {
        for (i=0;i<pcm->frames*(uint32_t)channels;i++)
            pcm->samples[i]=(short)(bytes[i*2]|bytes[i*2+1]<<8);
    } else {
        for (i=0;i<pcm->frames/64;i++) {
            int channel;
            unsigned char const *block=bytes+i*36*channels;
            for (channel=0;channel<channels;channel++) {
                struct mcc_ima state;
                uint32_t frame;
                state.value=(short)(block[channel*4]|block[channel*4+1]<<8);
                state.step=block[channel*4+2];
                if (state.step>88 || block[channel*4+3]) return 0;
                if (!decode_adpcm) continue;
                for (frame=0;frame<64;frame++) {
                    unsigned char packed=block[channels*4+(frame/8*channels+channel)*4+frame%8/2];
                    unsigned nibble=(packed>>(frame%2*4))&15;
                    pcm->samples[(i*64+frame)*channels+channel]=(short)mcc_ima_advance(&state,nibble);
                }
            }
        }
    }
    return 1;
}

static void mcc_pcm_close(struct mcc_pcm *pcm)
{
    /* mcc_vorbis uses the C runtime allocator; cseries remaps this module's free
     * to debug_free. Preserve ownership even after the permutation is converted
     * to ADPCM, so each allocation returns to the allocator that created it. */
    if (pcm->samples) {
        if (pcm->vorbis_owned) mcc_vorbis_free(pcm->samples);
        else free(pcm->samples);
    }
    pcm->samples=NULL;
}

static int mcc_pcm_sample(struct mcc_pcm const *pcm, uint32_t frame, int channel, int channels)
{
    if (pcm->channels==1) return pcm->samples[frame];
    if (channels==1) return ((int)pcm->samples[frame*2]+pcm->samples[frame*2+1])/2;
    return pcm->samples[frame*2+channel];
}

static int mcc_resampled(struct mcc_pcm const *pcm, uint32_t frame, int channel, int channels, uint32_t rate)
{
    if (rate==pcm->rate) return mcc_pcm_sample(pcm,frame,channel,channels);
    if (pcm->rate==2u*rate) return mcc_pcm_sample(pcm,frame*2u,channel,channels);
    uint64_t position=(uint64_t)frame*pcm->rate;
    uint32_t first=(uint32_t)(position/rate), fraction=(uint32_t)(position%rate), next;
    int a,b;
    if (first>=pcm->frames) first=pcm->frames-1;
    next=first+1<pcm->frames ? first+1 : first;
    a=mcc_pcm_sample(pcm,first,channel,channels);
    b=mcc_pcm_sample(pcm,next,channel,channels);
    return a+(int)((int64_t)(b-a)*fraction/rate);
}

/* The engine's tracked allocator requires each allocation to be strictly
 * below 256 MiB. Rounding the final growth step to that boundary used to
 * assert before the converter could report an exhausted virtual stream. */
static int mcc_audio_reserve(struct mcc_audio_storage *storage,uint32_t size)
{
    uint32_t capacity;
    unsigned char *larger;
    if (storage->limit>=MCC_AUDIO_LIMIT || storage->used>storage->limit || size>storage->limit-storage->used) return 0;
    if (storage->used+size<=storage->capacity) return 1;
    capacity=MIN((storage->used+size+0xFFF)&~0xFFFu,storage->limit);
    larger=malloc(capacity);
    if (!larger) return 0;
    if (storage->used) memcpy(larger,storage->bytes,storage->used);
    if (storage->bytes) free(storage->bytes);
    storage->bytes=larger;storage->capacity=capacity;
    return 1;
}

/* Byte-weighted loading adapted from chestahh, OpenCE d16b99f1c7. */
/* references can share payloads, so the work across all tags can
exceed a 32-bit file size even before conversion */
static void mcc_audio_progress(uint64_t done, uint64_t total)
{
    while (total>UINT32_MAX) {
        done>>=1;
        total>>=1;
    }
    mcc_loading_update(MCC_LOADING_AUDIO,(unsigned long)done,(unsigned long)total);
}

static int mcc_audio_store(struct mcc_audio_storage *storage, struct mcc_pcm const *pcm,
    int channels, uint32_t rate, struct sound_permutation *permutation, uint64_t done, uint64_t total)
{
    uint64_t frames64=((uint64_t)pcm->frames*rate+pcm->rate-1)/pcm->rate;
    uint32_t frames,blocks,size,block;
    int steps[2]={0,0};
    struct content_resample resample;
    float *kernels=NULL;
    size_t kernel_floats;
    int sinc;
    short block_frames[CONTENT_XBOX_ADPCM_BLOCK_SAMPLES*2];
    if (!frames64 || frames64>MCC_AUDIO_FRAME_LIMIT) return 0;
    frames=(uint32_t)frames64; blocks=(frames+63)/64; size=blocks*36*channels;
    if (!mcc_audio_reserve(storage,size)) return 0;
    kernel_floats=content_resample_kernel_floats((long)pcm->rate,(long)rate);
    if (kernel_floats && kernel_floats<=MCC_AUDIO_KERNEL_FLOATS) kernels=malloc(kernel_floats*sizeof(float));
    sinc=(!kernel_floats || kernels) &&
        content_resample_begin(&resample,(long)pcm->rate,(long)rate,kernels,kernels ? kernel_floats : 0);
    for (block=0;block<blocks;block++) {
        unsigned char *out=storage->bytes+storage->used+block*36*channels;
        int channel;
        if (!(block & 255u))
            mcc_audio_progress(done+(uint64_t)permutation->samples.size*block/blocks,total);
        for (channel=0;channel<channels;channel++) {
            uint32_t pair;
            out[channel*4]=(unsigned char)states[channel].value;
            out[channel*4+1]=(unsigned char)(states[channel].value>>8);
            out[channel*4+2]=(unsigned char)states[channel].step;
            out[channel*4+3]=0;
            for (pair=0;pair<32;pair++) {
                uint32_t f=block*64+pair*2;
                unsigned lo=mcc_ima_quantize(&states[channel],mcc_resampled(pcm,MIN(f,frames-1),channel,channels,rate));
                unsigned hi=mcc_ima_quantize(&states[channel],mcc_resampled(pcm,MIN(f+1,frames-1),channel,channels,rate));
                out[channels*4+(pair/4*channels+channel)*4+pair%4]=(unsigned char)(lo|(hi<<4));
            }
        }
    }
    if (kernels) free(kernels);
    permutation->samples.file_offset=MCC_AUDIO_BASE+storage->used;
    permutation->samples.size=size;
    permutation->sample_buffer_size=0;
    permutation->compression=1;
    storage->used+=size;
    return 1;
}

int mcc_audio_prepare(struct mcc_runtime *runtime)
{
    struct mcc_audio_tags *audio;
    struct mcc_audio_storage *storage;
    uint32_t index,converted=0;
    uint64_t done=0;
    long failed_range=NONE,failed_permutation=NONE,failed_codec=NONE;
    char const *stage="sound header", *tag_name="(unavailable)";
    if (runtime->source.size>=MCC_AUDIO_BASE || !runtime->report.tag_count || runtime->report.tag_count>65535) return 0;
    audio=malloc(sizeof(*audio));
    if (!audio) return 0;
    memset(audio,0,sizeof(*audio));runtime->audio=audio;
    audio->items=malloc(runtime->report.tag_count*sizeof(*audio->items));
    if (!audio->items) return 0;
    audio->count=runtime->report.tag_count;
    memset(audio->items,0,audio->count*sizeof(*audio->items));
    for (index=0;index<audio->count;index++) audio->items[index].handle=0xFFFFFFFFu;
    for (index=0;index<runtime->report.tag_count;index++) {
        uint32_t *entry=(uint32_t *)(runtime->tag_index+index*0x20);
        struct sound_definition *sound;
        uint32_t range_index,rate,output_rate;
        int channels;
        if (entry[0]!=(uint32_t)SOUND_DEFINITION_TAG) continue;
        storage=&audio->items[index];storage->handle=entry[3];
        storage->limit=MIN(MCC_AUDIO_LIMIT-1u,MCC_AUDIO_STORAGE_LIMIT-audio->capacity);
        failed_range=failed_permutation=failed_codec=NONE;
        stage="sound header";
        tag_name=mcc_runtime_pointer(runtime,entry[4],256);
        if (!tag_name || !memchr(tag_name,0,256)) tag_name="(unavailable)";
        sound=mcc_runtime_pointer(runtime,entry[5],sizeof(*sound));
        if (!sound || sound->encoding<0 || sound->encoding>1 || sound->sample_rate<NONE || sound->sample_rate>1) goto failed;
        /* Extended's empty dialogue tags use NONE for the sample rate.
         * Normalize their unused header, but never guess a payload's rate. */
        channels=sound->encoding+1; rate=sound->sample_rate==1 ? 44100 : 22050;
        output_rate=channels==1 ? 22050 : rate;
        for (range_index=0;range_index<(uint32_t)sound->pitch_ranges.count;range_index++) {
            struct sound_pitch_range *range=mcc_runtime_pointer(runtime,
                (uint32_t)sound->pitch_ranges.address+range_index*sizeof(*range),sizeof(*range));
            uint32_t permutation_index;
            failed_range=range_index;stage="pitch range";
            if (!range) goto failed;
            for (permutation_index=0;permutation_index<(uint32_t)range->permutations.count;permutation_index++) {
                struct sound_permutation *permutation=mcc_runtime_pointer(runtime,
                    (uint32_t)range->permutations.address+permutation_index*sizeof(*permutation),sizeof(*permutation));
                unsigned char *data;
                struct mcc_pcm pcm;
                uint32_t source_size;
                int ok,external,direct;
                mcc_loading_pulse();
                failed_permutation=permutation_index;stage="permutation header";
                failed_codec=permutation ? permutation->compression : NONE;
                if (!permutation || permutation->samples.size<0 || permutation->samples.size>0x4000000) goto failed;
                external=(permutation->samples.pad&1)!=0;
                permutation->unknown0=NONE;
                permutation->unknown1=0;
                permutation->unknown2=entry[3];
                permutation->unknown3=entry[3];
                permutation->samples.address=XBOX_NULL;
                permutation->sample_buffer_size=0;
                if (!permutation->samples.size) continue;
                stage="nonempty sound has unspecified sample rate";
                if (sound->sample_rate==NONE) goto failed;
                source_size=(uint32_t)permutation->samples.size;
                direct=external && permutation->compression==1 && rate==output_rate;
                /* Validate native ADPCM in the unused tail. Publish it only after
                 * both the resource read and every block header have passed. */
                if (direct) {
                    stage="external ADPCM allocation or 256 MiB per-sound or 1 GiB total audio limit";
                    if (!mcc_audio_reserve(storage,source_size)) goto failed;
                    data=storage->bytes+storage->used;
                } else {
                    stage="input allocation";
                    data=malloc(source_size);
                    if (!data) goto failed;
                }
                stage="sample read";
                if (external) {
                    struct mcc_resource_reference ref={0};
                    stage="external samples (selected MCC sounds.map data does not match)";
                    ref.tag_name=tag_name;ref.type=2;ref.first=range_index;ref.second=permutation_index;
                    ref.offset=permutation->samples.file_offset;ref.bytes=source_size;
                    ref.sound=(uint8_t const *)sound;ref.range=(uint8_t const *)range;
                    ref.permutation=(uint8_t const *)permutation;
                    ok=mcc_resources_read_sound(runtime,&ref,data);
                } else ok=mcc_runtime_read(runtime,permutation->samples.file_offset,permutation->samples.size,data);
                if (!ok) {
                    if (!direct) free(data);
                    goto failed;
                }
                stage="codec decode or sample format";
                ok=mcc_pcm_open(data,permutation->samples.size,permutation->compression,channels,rate,rate!=output_rate,&pcm);
                if (ok && (permutation->compression!=1 || rate!=output_rate)) {
                    stage="ADPCM encoding, allocation, or 256 MiB per-sound or 1 GiB total audio limit";
                    ok=mcc_audio_store(storage,&pcm,channels,output_rate,permutation,done,runtime->report.sound_bytes);
                    if (ok) converted++;
                } else if (ok && direct) {
                    permutation->samples.file_offset=MCC_AUDIO_BASE+storage->used;
                    storage->used+=source_size;
                    converted++;
                }
                if (!direct) free(data);
                if (ok) permutation->samples.pad&=~1;
                mcc_pcm_close(&pcm);
                if (!ok) goto failed;
                done+=source_size;
                mcc_audio_progress(done,runtime->report.sound_bytes);
            }
        }
        sound->compression=1;
        sound->sample_rate=output_rate==44100 ? 1 : 0;
        audio->used+=storage->used;audio->capacity+=storage->capacity;
        audio->stream_end=MAX(audio->stream_end,storage->used);
    }
    error(_error_silent,"mcc audio: %lu permutations converted, %lu ADPCM bytes",converted,audio->used);
    return 1;
failed:
    error(_error_silent,"mcc audio: sound tag #%lu '%s', range %ld, permutation %ld, codec %ld: %s; map refused",
        index,tag_name,failed_range,failed_permutation,failed_codec,stage);
    if (!runtime->failure[0]) snprintf(runtime->failure,sizeof(runtime->failure),
        "Its sounds are damaged or unsupported.");
    return 0;
}

static struct mcc_audio_storage *mcc_audio_tag_storage(struct mcc_runtime *runtime,long tag)
{
    struct mcc_audio_tags *audio=runtime->audio;
    uint32_t index=(uint32_t)tag&0xFFFFu;
    return tag!=NONE && audio && index<audio->count && audio->items[index].handle==(uint32_t)tag ?
        &audio->items[index] : NULL;
}

int mcc_audio_read(struct mcc_runtime *runtime,long tag,uint32_t offset,uint32_t bytes,void *out)
{
    struct mcc_audio_storage *storage=mcc_audio_tag_storage(runtime,tag);
    if (offset<MCC_AUDIO_BASE || offset>=MCC_AUDIO_BASE+MCC_AUDIO_LIMIT) return -1;
    offset-=MCC_AUDIO_BASE;
    if (!storage || offset>storage->used || bytes>storage->used-offset) return 0;
    if (bytes) memcpy(out,storage->bytes+offset,bytes);
    return 1;
}

int mcc_audio_contains(struct mcc_runtime *runtime,long tag,uint32_t offset,uint32_t bytes)
{
    struct mcc_audio_storage *storage=mcc_audio_tag_storage(runtime,tag);
    return storage && offset>=MCC_AUDIO_BASE && offset-MCC_AUDIO_BASE<=storage->used &&
        bytes<=storage->used-(offset-MCC_AUDIO_BASE);
}

void mcc_audio_dispose(struct mcc_runtime *runtime)
{
    struct mcc_audio_tags *audio=runtime->audio;
    uint32_t i;
    if (audio) {
        for (i=0;i<audio->count;i++) if (audio->items[i].bytes) free(audio->items[i].bytes);
        if (audio->items) free(audio->items);
        free(audio);runtime->audio=NULL;
    }
}
#endif /* HALO_MCC */
