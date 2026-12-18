"""Lock the PC fallback's animation to the pre-optimization RGBA output."""
from test_hud_button_style import ROOT, run_c


def test_loading_screen_feedback_and_repeated_frames(tmp_path):
    source = (ROOT / "port/linux/game/loading_screen.c").read_text()
    impl = source[source.index("#define LOADING_SCREEN_WIDTH"):
                  source.index("#endif /* HALO_CPU_LOADING_SCREEN")]
    run_c(tmp_path, r'''
#include <assert.h>
#include <string.h>
typedef int boolean;
#define TRUE 1
#define FALSE 0
#define csmemset memset
static unsigned long system_milliseconds(void) { return 99; }
static unsigned char displayed[640*480*4], saved[640*480*4];
static void halo_draw_picture(const unsigned char *data, long w, long h)
{
    assert(w == 640 && h == 480);
    memcpy(displayed, data, sizeof displayed);
}
''' + impl + r'''
static unsigned int pic[640*480], mask[128*16];
int main(void)
{
    /* 5300fddf4f, including one-texel axes, missing layers and restart. */
    unsigned expected[] = {0x4a75d91a,0x5345107a,0xa002118d,0xcd5171cd,0x446414ba,
        0x762e4779,0x824264b6,0xe41bf86a,0xf290a173,0xcfdb8514};
    unsigned seed=17, i, k;
    for (i=0;i<640*480;i++) {
        seed=1664525*seed+1013904223;
        pic[i]=seed;
        if (i<2048) mask[i]=seed;
    }
    for (i=0;i<40;i++) {
        unsigned hash=2166136261u;
        if (i==0 || i==8) {
            loading_screen_reset();
            assert(loading_screen_step_due());
        }
        loading_screen_draw(i/39.f,i==3?0.f:1.23f,i==4?-.1f:.9f,i==5?NULL:pic,
            i==1?1:i==2?237:640,i==2?1:i==1?133:480,i==6?NULL:mask,128,16);
        if (i<9 || i==39) {
            for (k=0;k<sizeof displayed;k++) hash=(hash^displayed[k])*16777619u;
            assert(hash==expected[i==39?9:i]);
        }
        memcpy(saved,displayed,sizeof saved);
        memset(displayed,0,sizeof displayed);
        assert(!loading_screen_step_due());
        assert(!memcmp(saved,displayed,sizeof saved));
    }
    return 0;
}
''')
