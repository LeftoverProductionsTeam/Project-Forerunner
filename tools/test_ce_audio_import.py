"""Exercise CE import at the existing mixer quality settings, without game assets."""
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]


@pytest.mark.parametrize("mode", ["classic", "filter", "rates", "channels"])
def test_ce_audio_import(tmp_path, mode):
    from harness import function
    from test_hud_button_style import run_c

    ce = (ROOT / "port/linux/game/ce_vorbis.c").read_text()
    mod = (ROOT / "port/linux/game/mod_sounds.c").read_text()
    code = ce[ce.index("#define RESAMPLE_ZERO_CROSSINGS"):ce.index("/* the samples ce_vorbis_decode gave (freed")]
    frames = mod[mod.index("struct frames\n{"):mod.index("static boolean vorbis_decode(")]
    run_c(tmp_path, "#define CHECK_" + mode + r"""
#include <assert.h>
#include <math.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>
#define HALO_CUSTOM_EDITION 1
#define MAXIMUM_FRAMES 0x1000000
#define CE_VORBIS_MAXIMUM_FRAMES MAXIMUM_FRAMES
#define CE_VORBIS_MAXIMUM_CHANNELS 2
#define MIN(a,b) ((a)<(b)?(a):(b))
#define FALSE 0
typedef int boolean;
static const char *setting = "sinc";
static const char *config_string(const char *key) {
    assert(!strcmp(key,"audio.resampler"));
    return setting;
}
""" + code + frames + function(mod, "frames_conform") + r"""
int main(void) {
    int i, count;
    short *buf = malloc(4800 * sizeof(short)), *original = buf;
    struct frames f = {0};
    assert(buf);
#ifdef CHECK_classic
    setting = "xbox";
    buf[0]=100; buf[1]=200; buf[2]=-100; buf[3]=-200;
    assert(ce_vorbis_resample(&buf,4,1,44100,22050)==2);
    assert(buf==original && buf[0]==150 && buf[1]==-150);
    setting = "linear";
    assert(ce_vorbis_resample(&buf,2,1,22050,44100)==4);
    assert(buf[0]==150 && buf[1]==0 && buf[2]==-150 && buf[3]==-150);
#elif defined(CHECK_filter)
    /* 16.5375 kHz aliases at 5.5125 kHz when every other frame is taken.
       A simultaneous 2.205 kHz tone must survive the conversion. */
    for(i=0;i<4800;i++)
        buf[i]=(short)lround(12000*sin(2*RESAMPLE_PI*i*3/8)+6000*sin(2*RESAMPLE_PI*i/20));
    f.samples=buf; f.count=4800; f.channels=1; f.rate=44100;
    assert(frames_conform(&f,1,22050) && f.count==2400);
    buf=f.samples;
    for(i=64;i<2336;i++)
        assert(fabs(buf[i]-6000*sin(2*RESAMPLE_PI*i/10))<4);
#elif defined(CHECK_rates)
    assert(ce_vorbis_resample(&buf,4800,1,44100,44100)==4800 && buf==original);
    assert(ce_vorbis_resample(&buf,4800,1,0,44100)==-1 && buf==original);
    assert(ce_vorbis_resample(&buf,4800,1,1,44100)==-1 && buf==original);
    for(i=0;i<4800;i++) buf[i]=1234;
    count=ce_vorbis_resample(&buf,4800,1,48000,22050);
    assert(count==2205);
    for(i=64;i<count-64;i++) assert(abs(buf[i]-1234)<=1);
#elif defined(CHECK_channels)
    for(i=0;i<2400;i++){buf[i*2]=30000;buf[i*2+1]=-10000;}
    f.samples=buf; f.count=2400; f.channels=2; f.rate=44100;
    assert(frames_conform(&f,1,22050) && f.count==1200);
    assert(frames_conform(&f,2,44100) && f.count==2400);
    buf=f.samples;
    for(i=160;i<2240;i++) assert(abs(buf[2*i]-10000)<3 && buf[2*i]==buf[2*i+1]);
#endif
    free(buf);
    return 0;
}
""")
