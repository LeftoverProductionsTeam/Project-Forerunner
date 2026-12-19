"""Verify the cache audio fast paths against the native decoder."""
import subprocess
from mcc_test_support import ROOT, compile_tool


def test_audio_passthrough_and_predictor(tmp_path):
    source = (ROOT / 'port/linux/game/mcc_audio.c').read_text()
    codec = source[source.index('#define MCC_AUDIO_FRAME_LIMIT'):source.index('/* The engine\'s tracked allocator')]
    reserve = source[source.index('static int mcc_audio_reserve'):source.index('static int mcc_audio_store(')]
    fixture = tmp_path / 'audio.c'
    fixture.write_text(r'''
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#define PIN(x,a,b) ((x)<(a)?(a):((x)>(b)?(b):(x)))
#define mcc_vorbis_decode(...) 0
#define mcc_vorbis_free free
#define mcc_loading_pulse() ((void)0)
#define MCC_AUDIO_LIMIT 0x10000000u
#define MIN(a,b) ((a)<(b)?(a):(b))
static unsigned long completed,expected;
#define mcc_loading_update(stage,a,b) (completed=(a),expected=(b))
''' + codec + reserve + r'''
int main(void) {
    unsigned char data[144]={0};
    struct mcc_pcm pcm;
    int c,step,value,sample;
    struct mcc_audio_storage storage={0};
    storage.limit=8192;
    assert(mcc_audio_reserve(&storage,4096));
    memset(storage.bytes,42,4096);
    storage.used=4096;
    assert(mcc_audio_reserve(&storage,sizeof(data)));
    memcpy(storage.bytes+storage.used,data,sizeof(data));
    assert(mcc_pcm_open(storage.bytes+storage.used,sizeof(data),1,2,44100,0,&pcm));
    assert(!pcm.samples && storage.bytes[4095]==42);
    storage.bytes[storage.used+sizeof(data)-72+7]=1; /* second stereo block, channel 1 reserved byte */
    assert(!mcc_pcm_open(storage.bytes+storage.used,sizeof(data),1,2,44100,0,&pcm));
    assert(storage.used==4096 && !mcc_audio_reserve(&storage,4097));
    free(storage.bytes);
    mcc_audio_progress(1ULL<<32,1ULL<<33);
    assert(completed && completed*2==expected);
    mcc_audio_progress(1ULL<<33,1ULL<<33);
    assert(completed==expected && expected);

    for (c=1;c<=2;c++) {
        assert(mcc_pcm_open(data,sizeof(data),1,c,44100,0,&pcm));
        assert(!pcm.samples);
        assert(!mcc_pcm_open(data,sizeof(data)-1,1,c,44100,0,&pcm));
        data[sizeof(data)-36*c+4*c-2]=89;
        assert(!mcc_pcm_open(data,sizeof(data),1,c,44100,0,&pcm));
        data[sizeof(data)-36*c+4*c-2]=88;
        data[sizeof(data)-36*c+4*c-1]=1;
        assert(!mcc_pcm_open(data,sizeof(data),1,c,44100,0,&pcm));
        memset(data,0,sizeof(data));
        assert(mcc_pcm_open(data,sizeof(data),1,c,44100,1,&pcm));
        assert(pcm.samples);
        for (sample=0;sample<(int)pcm.frames;sample++) {
            pcm.samples[sample*c]=sample;
            assert(mcc_resampled(&pcm,sample,0,c,44100)==sample);
            if (!(sample%2)) assert(mcc_resampled(&pcm,sample/2,0,c,22050)==sample);
        }
        mcc_pcm_close(&pcm);
    }
    for (step=0;step<=88;step++) for(value=-32768;value<=32767;value+=13107)
        for(sample=-32768;sample<=32767;sample+=17) {
            struct mcc_ima a={value,step},b=a;
            unsigned code=mcc_ima_quantize(&a,sample);
            assert(mcc_ima_advance(&b,code)==a.value && b.step==a.step);
        }
    return 0;
}
''')
    subprocess.run([compile_tool(tmp_path, [fixture])], check=True)
