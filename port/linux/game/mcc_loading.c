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
/* MCC conversion runs synchronously on the render thread. Present only the
 * standalone loading effect: normal frames can dereference unfinished tags. */
#ifndef HALO_MCC
#include "../include/halo_port_features.h"
#endif
#if !defined(HALO_MCC) || HALO_MCC /* Halo MCC maps (halo_port_features.h, above): a console builds this to nothing */
#include "cseries.h"
#include "errors.h"
#include "mcc_cache.h"
#include "mcc_loading.h"
#include "mcc_load_network.h"
#include "loading_screen.h"
#include "interface/progress_bar.h"
#include <xtl.h>
#include "rasterizer/xbox/rasterizer_xbox.h"
#include <string.h>

int config_boolean(char const *name);

static struct {
    int active, drawing, stage;
    DWORD last_frame, hold_start, hold;
    real progress;
} mcc_loading;

/* Stage weights describe completed work, not an estimate of seconds left. */
static real const mcc_loading_limits[] = {0.001f, 0.12f, 0.16f, 0.22f,
    0.30f, 0.55f, 0.88f, 0.96f, 0.99f};

static void mcc_loading_draw(void)
{
    DWORD now;
    D3DVIEWPORT8 viewport;
    IDirect3DSurface8 *surface;
    D3DSURFACE_DESC description;
    real shown;
    if (!mcc_loading.active || mcc_loading.drawing) return;
    now = GetTickCount();
    if ((DWORD)(now - mcc_loading.last_frame) < 50) return;
    mcc_loading.last_frame = now;
    mcc_loading.drawing = 1;
    /* No frame/window setup, widgets, console commands or network dispatch.
     * The MCC work pulse above only writes a bounded transport message.
     * Present pumps platform window events through the existing device API. */
    surface = NULL;
    if (IDirect3DDevice8_GetBackBuffer(global_d3d_device, 0, 0, &surface) < 0 || !surface) {
        mcc_loading.drawing = 0;
        return;
    }
    if (IDirect3DSurface8_GetDesc(surface, &description) < 0) {
        IDirect3DSurface8_Release(surface);
        mcc_loading.drawing = 0;
        return;
    }
    /* A standalone draw can inherit a prior scene's offscreen/depth targets.
     * The effect needs only the backbuffer; its capture must not pair that
     * buffer with an unrelated depth surface. The next game window installs
     * its own color/depth targets through the ordinary rasterizer setup. */
    IDirect3DDevice8_SetRenderTarget(global_d3d_device, surface, NULL);
    IDirect3DSurface8_Release(surface);
    memset(&viewport, 0, sizeof(viewport));
    viewport.Width = description.Width;
    viewport.Height = description.Height;
    viewport.MaxZ = 1.f;
    IDirect3DDevice8_SetViewport(global_d3d_device, &viewport);
    IDirect3DDevice8_BeginScene(global_d3d_device);
    shown = mcc_loading.progress;
    if (mcc_loading.hold) {
        real held = (real)(now - mcc_loading.hold_start) / (real)mcc_loading.hold;
        shown = MIN(shown, MAX(held, 0.001f));
    }
    progress_bar_display(shown);
    IDirect3DDevice8_EndScene(global_d3d_device);
    IDirect3DDevice8_Present(global_d3d_device, NULL, NULL, NULL, NULL);
    /* The next game window installs its own viewport. The loading renderer
     * already invalidates the rasterizer's cached device states. */
    mcc_loading.last_frame = GetTickCount();
    mcc_loading.drawing = 0;
}

void mcc_loading_pulse(void)
{
    if (mcc_loading.drawing) return;
    mcc_load_network_pulse();
    mcc_loading_draw();
}

int mcc_loading_begin(char const *name, unsigned long hold_milliseconds)
{
    if (mcc_loading.active) return 0;
    mcc_load_network_begin(name);
    if (!mcc_level_name(name) || !global_d3d_device ||
        config_boolean("debug.null_renderer") || progress_bar_is_active()) return 0;
    memset(&mcc_loading, 0, sizeof(mcc_loading));
    mcc_loading.active = 1;
    mcc_loading.stage = -1;
    mcc_loading.progress = mcc_loading_limits[0];
    mcc_loading.hold = (DWORD)hold_milliseconds;
    mcc_loading.hold_start = GetTickCount();
    mcc_loading.last_frame = mcc_loading.hold_start - 50;
    progress_bar_eachframe();
    progress_bar_begin(FALSE);
    mcc_loading_stage(MCC_LOADING_RESOURCES);
#ifdef HALO_SHADER_PREP
    /* Submit cached Vulkan pipelines on the same screen, before changing tags. */
    {
        extern int d3d8_gl_cached_map_pipelines(char const *name);
        extern int d3d8_gl_map_waiting(void);
        if (d3d8_gl_cached_map_pipelines(name)) {
            while (d3d8_gl_map_waiting()) {
                if (loading_screen_skip_pressed()) {
                    mcc_loading.hold = 0;
                    break;
                }
                mcc_loading_draw();
                Sleep(10);
            }
        }
    }
#endif
    return 1;
}

void mcc_loading_stage(enum mcc_loading_stage stage)
{
    static char const *const names[] = {"checking resources", "converting tags",
        "converting scripts", "converting geometry", "converting audio",
        "converting textures", "validating tags", "preparing scenario"};
    mcc_load_network_work(stage,0,0);
    if (!mcc_loading.active || stage < 0 || stage >= MCC_LOADING_STAGES ||
        (int)stage <= mcc_loading.stage) return;
    mcc_loading.stage = stage;
    mcc_loading.progress = mcc_loading_limits[stage];
    error(_error_silent, "mcc loading: %s", names[stage]);
    mcc_loading_pulse();
}

void mcc_loading_update(enum mcc_loading_stage stage, unsigned long done, unsigned long total)
{
    real progress;
    mcc_load_network_work(stage,done,total);
    if (!mcc_loading.active || stage < 0 || stage >= MCC_LOADING_STAGES ||
        (int)stage != mcc_loading.stage || !total || done > total) return;
    progress = mcc_loading_limits[stage] + (mcc_loading_limits[stage + 1] -
        mcc_loading_limits[stage]) * ((real)done / (real)total);
    if (progress > mcc_loading.progress) {
        mcc_loading.progress = progress;
        mcc_loading_pulse();
    }
}

void mcc_loading_end(int success)
{
    mcc_load_network_end();
    if (!mcc_loading.active) return;
    if (success) {
        mcc_loading.progress = 1.f;
        while ((DWORD)(GetTickCount() - mcc_loading.hold_start) < mcc_loading.hold) {
            if (loading_screen_skip_pressed()) {
                mcc_loading.hold = 0;
                break;
            }
            mcc_loading_draw();
            Sleep(10);
        }
        mcc_loading.last_frame = GetTickCount() - 50;
        mcc_loading_draw();
    }
    progress_bar_end();
    progress_bar_eachframe();
    memset(&mcc_loading, 0, sizeof(mcc_loading));
}
#endif /* HALO_MCC */
