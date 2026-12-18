#include "harness.h"
typedef unsigned long DWORD, pixel32;
#include "types.inc"

enum { NUMBER_OF_SHADER_MODEL_DETAIL_FUNCTIONS = 3, NUMBER_OF_SHADER_MODEL_DETAIL_MASKS = 9,
       _rasterizer_statistics_mode_enabled = 2 };
static struct { int statistics_mode; } rasterizer_debug_options;
static struct { int pixel_shader_pushbuffer_bytes; } rasterizer_frame_statistics;
static struct pixel_shader_definition pixel_shader, bound;
static boolean local_pixel_shader_dirty_flag;
#define csmemset memset
#define rasterizer_set_pixel_shader(def) (bound = *(def))
#define IDirect3DDevice8_SetRenderState(device, state, value) ((void)0)
#include "under_test.inc"

int main(void)
{
    for (int i = 0; i < 108; ++i)
    {
        struct pixel_shader_definition clean;
        for (int meter = 0; meter < 2; ++meter)
        {
            memset(&pixel_shader, 0, sizeof(pixel_shader));
            if (meter)
            {
                /* The fourth HUD meter stage seen on the joining guest. */
                pixel_shader.alpha_inputs[3] = 0x12201120;
                pixel_shader.alpha_outputs[3] = 0x4c00;
            }
            local_pixel_shader_dirty_flag = TRUE;
            set_environment_shader_pixel_shader(1, i % 3, i / 3 % 9, 2, 3, 4, 5, i / 27 % 2, i / 54);
            CHECK((bound.combiner_count & 255) == 8 && bound.alpha_inputs[2], "missing model stage");
            if (!meter) clean = bound;
            else CHECK(!memcmp(&bound, &clean, sizeof(clean)), "meter changed model %d", i);
        }
    }
    for (int stages = 0; stages <= 9; ++stages)
    {
        struct nv2a_pixel_shader_key key, expected;
        memset(&key, 0x5a, sizeof(key));
        key.combiner_state[D3DRS_PSCOMBINERCOUNT] = 0x11000 | stages;
        expected = key;
        for (int i = stages; i < 8; ++i)
        {
            expected.combiner_state[D3DRS_PSALPHAINPUTS0+i] = 0;
            expected.combiner_state[D3DRS_PSALPHAOUTPUTS0+i] = 0;
            expected.combiner_state[D3DRS_PSRGBINPUTS0+i] = 0;
            expected.combiner_state[D3DRS_PSRGBOUTPUTS0+i] = 0;
        }
        pixel_key_clear_unused_stages(&key);
        CHECK(!memcmp(&key, &expected, sizeof(key)), "incorrect key at %d stages", stages);
    }
    return 0;
}
