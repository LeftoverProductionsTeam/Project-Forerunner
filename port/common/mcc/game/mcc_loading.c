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
#include "../../../linux/include/halo_port_features.h"
#endif
#if !defined(HALO_MCC) || HALO_MCC /* Halo MCC maps (halo_port_features.h, above): a console builds this to nothing */
#include "cseries.h"
#include "errors.h"
#include "game/game.h"
#include "mcc_cache.h"
#include "mcc_loading.h"
#include "mcc_load_network.h"
#include "loading_screen.h"
#include "vr_render.h"
#include "interface/progress_bar.h"
#include <xtl.h>
#include "rasterizer/xbox/rasterizer_xbox.h"
#include <string.h>

int config_boolean(char const *name);
boolean loading_screen_skip_pressed(void); /* loading_screen.c */

static struct {
    int active, drawing, stage, joining;
    int preparing_pipelines;
    DWORD last_frame, hold_start, hold;
    real progress;
    /* the least time the screen stays up, from when it began (mcc_loading_hold) */
    DWORD hold, hold_start;
} mcc_loading;

/* the next load's hold, taken by mcc_loading_begin */
static DWORD mcc_loading_next_hold;

void mcc_loading_hold(unsigned long milliseconds)
{
    mcc_loading_next_hold = (DWORD)milliseconds;
}

/* the progress shown: the load's, or the time held, whichever is slower (as
 * game.c's timed loading screen moves) */
static real mcc_loading_shown(void)
{
    real held;
    if (!mcc_loading.hold) return mcc_loading.progress;
    held = (real)(GetTickCount() - mcc_loading.hold_start) / (real)mcc_loading.hold;
    if (held < 0.001f) held = 0.001f;
    return held < mcc_loading.progress ? held : mcc_loading.progress;
}

/* Stage weights describe completed work, not an estimate of seconds left. */
static real const mcc_loading_limits[] = {0.001f, 0.12f, 0.16f, 0.22f,
    0.30f, 0.55f, 0.88f, 0.96f, 0.99f};

static int mcc_loading_draw(DWORD interval)
{
    DWORD now;
    D3DVIEWPORT8 viewport;
    IDirect3DSurface8 *surface;
    D3DSURFACE_DESC description;
    real shown;
    if ((!mcc_loading.active && !mcc_loading.joining) || mcc_loading.drawing) return 0;
    now = GetTickCount();
    if ((DWORD)(now - mcc_loading.last_frame) < interval) return 0;
    mcc_loading.last_frame = now;
    mcc_loading.drawing = 1;
    /* No frame/window setup, widgets, console commands or network dispatch.
     * The MCC work pulse above only writes a bounded transport message.
     * Present pumps platform window events through the existing device API. */
    surface = NULL;
    if (IDirect3DDevice8_GetBackBuffer(global_d3d_device, 0, 0, &surface) < 0 || !surface) {
        mcc_loading.drawing = 0;
        return 0;
    }
    if (IDirect3DSurface8_GetDesc(surface, &description) < 0) {
        IDirect3DSurface8_Release(surface);
        mcc_loading.drawing = 0;
        return 0;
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
    if (!mcc_loading.active) {
        if (!progress_bar_wait_for_players()) {
            IDirect3DDevice8_EndScene(global_d3d_device);
            mcc_loading.joining = 0;
            mcc_loading.drawing = 0;
            return 0;
        }
    }
    else
        progress_bar_display(mcc_loading.joining ? MIN(shown, .90f) : shown);
    IDirect3DDevice8_EndScene(global_d3d_device);
    IDirect3DDevice8_Present(global_d3d_device, NULL, NULL, NULL, NULL);
    /* The next game window installs its own viewport. The loading renderer
     * already invalidates the rasterizer's cached device states. */
    if (mcc_loading.active && mcc_loading.stage >= 0 && !mcc_loading.preparing_pipelines)
        mcc_loading.last_frame = GetTickCount();
    mcc_loading.drawing = 0;
    return 1;
}

void mcc_loading_pulse(void)
{
    if (mcc_loading.drawing) return;
    mcc_load_network_pulse();
    /* Give the last texture upload pass the same cadence as the network
     * wait. A full conversion interval plus that pass can span 100 ms. */
    if (mcc_loading.active) {
#ifdef HALO_SHADER_PREP
        if (mcc_loading.preparing_pipelines) {
            extern int d3d8_gl_map_waiting(void);
            if (loading_screen_skip_pressed()) {
                mcc_loading.hold = 0;
                mcc_loading.preparing_pipelines = 0;
            } else if (d3d8_gl_map_waiting()) {
                mcc_loading_draw(16);
                return;
            } else {
                mcc_loading.preparing_pipelines = 0;
            }
        }
#endif
        mcc_loading_draw(mcc_loading.joining && mcc_loading.stage == MCC_LOADING_SCENARIO ? 16 : 50);
    }
}

static int mcc_loading_start_screen(char const *name)
{
    mcc_loading.joining = 0;
    if (!mcc_level_name(name) || !global_d3d_device ||
        config_boolean("debug.null_renderer") || progress_bar_is_active()) return 0;
    memset(&mcc_loading, 0, sizeof(mcc_loading));
    mcc_loading.active = 1;
    mcc_loading.hold = hold;
    mcc_loading.hold_start = GetTickCount();
    mcc_loading.stage = -1;
#if defined(_WIN32) && defined(HALO_DESKTOP_LOADING_FALLBACK)
    mcc_loading.joining =
#ifdef HALO_OPENXR
        (loading_screen_bgfx_active() || !vr_openxr_running()) &&
#endif
        (game_connection() == _game_connection_network_client || game_connection() == _game_connection_network_server);
#endif
    mcc_loading.progress = mcc_loading_limits[0];
    mcc_loading.hold_start = GetTickCount();
    mcc_loading.last_frame = mcc_loading.hold_start - 50;
    progress_bar_eachframe();
    progress_bar_begin(FALSE);
    return 1;
}

#if defined(_WIN32) && defined(HALO_DESKTOP_LOADING_FALLBACK)
/* After network admission the next game_load is unconditional. Use the
 * existing 300 ms menu sound fade to submit cached pipelines on the same
 * screen. No conversion work or network lease until game_load begins. */
void mcc_loading_network_fade_begin(char const *name)
{
    if (mcc_loading.active || !config_boolean("audio.enabled") ||
        (game_connection() != _game_connection_network_client && game_connection() != _game_connection_network_server)
#ifdef HALO_OPENXR
        || vr_openxr_running()
#endif
        ) return;
    if (!mcc_loading_start_screen(name)) return;
#ifdef HALO_SHADER_PREP
    {
        extern int d3d8_gl_cached_map_pipelines(char const *name);
        d3d8_gl_cached_map_pipelines(name);
    }
#endif
}

void mcc_loading_network_fade_pulse(void)
{
    if (mcc_loading.active && mcc_loading.stage == -1)
        mcc_loading_draw(16);
}
#endif

int mcc_loading_begin(char const *name, unsigned long hold_milliseconds)
{
    if (mcc_loading.active && mcc_loading.stage != -1) return 0;
    mcc_load_network_begin(name);
    if (!mcc_loading.active && !mcc_loading_start_screen(name)) return 0;
    mcc_loading.hold = (DWORD)hold_milliseconds;
#if defined(_WIN32) && defined(HALO_DESKTOP_LOADING_FALLBACK) && defined(HALO_SHADER_PREP)
    /* GL has no bgfx pipeline recipes. Start its normal shader queue
     * before conversion so the loading presents can service it, instead
     * of starting compilation at the first playable frame. */
    if (mcc_loading.joining && !loading_screen_bgfx_active()) {
        extern void d3d8_gl_map_loading(const char *name);
        d3d8_gl_map_loading(name);
    }
#endif
    mcc_loading_stage(MCC_LOADING_RESOURCES);
#ifdef HALO_SHADER_PREP
    /* The existing presents during CPU conversion also submit cached
     * draws into private targets. Drain any remainder before GPU upload,
     * instead of serializing the entire queue ahead of conversion. */
    {
        extern int d3d8_gl_cached_map_pipelines(char const *name);
        mcc_loading.preparing_pipelines = d3d8_gl_cached_map_pipelines(name);
    }
#endif
    return 1;
}

#ifdef HALO_SHADER_PREP
static void mcc_loading_finish_pipelines(void)
{
    extern int d3d8_gl_map_waiting(void);
    while (mcc_loading.preparing_pipelines && d3d8_gl_map_waiting()) {
        DWORD started;
        if (loading_screen_skip_pressed()) {
            mcc_loading.hold = 0;
            break;
        }
        mcc_load_network_pulse();
        started = GetTickCount();
        if (!mcc_loading_draw(0)) break;
        if (d3d8_gl_map_waiting()) {
            DWORD elapsed = GetTickCount() - started;
            if (elapsed < 16) Sleep(16 - elapsed);
        }
    }
    mcc_loading.preparing_pipelines = 0;
}
#endif

void mcc_loading_stage(enum mcc_loading_stage stage)
{
    static char const *const names[] = {"checking resources", "converting tags",
        "converting scripts", "converting geometry", "converting audio",
        "converting textures", "validating tags", "preparing scenario"};
    mcc_load_network_work(stage,0,0);
    if (!mcc_loading.active || stage < 0 || stage >= MCC_LOADING_STAGES ||
        (int)stage <= mcc_loading.stage) return;
#ifdef HALO_SHADER_PREP
    if (stage == MCC_LOADING_VALIDATION) mcc_loading_finish_pipelines();
#endif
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
            mcc_loading_draw(50);
            Sleep(10);
        }
        mcc_loading_draw(0);
    }
    progress_bar_end();
    mcc_loading.active = 0;
    /* The first normal render calls progress_bar_eachframe and releases
     * these textures. On failed or non-network loads release as before. */
    if (success && mcc_loading.joining) return;
    progress_bar_eachframe();
    memset(&mcc_loading, 0, sizeof(mcc_loading));
}

int mcc_loading_network_wait(void)
{
    /* No sleep or polling loop here. Keep processing input and the network
     * every pass while the other machines finish joining. */
    if (mcc_loading.joining && !mcc_loading.active && global_d3d_device &&
        progress_bar_is_stuff_ready() && !progress_bar_is_active())
        return mcc_loading_draw(16);
    return 0;
}
#endif /* HALO_MCC */
