"""MCC maps' textures under the bgfx renderer (d3d8_bgfx.inl).

An MCC map's textures live outside the Xbox's memory, behind headers whose
Data word names nothing (mcc_texture_bridge.c). The bgfx renderer only knew
textures in the Xbox's memory, so with display.renderer = "bgfx" an MCC map
drew its world black and its HUD as flat boxes. These tests compile the
bgfx side's MCC lookup against stubs: an MCC header is uploaded once and
reused, a paletted one once for each palette, one that cannot be made is
logged once and never retried, a header that is not MCC's goes on to the
ordinary path, and a map's headers going take their copies with them.
"""
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

from harness import function, macro, mutated, read, structure
from test_hud_button_style import run_c

ROOT = Path(__file__).resolve().parents[1]
BGFX = "port/linux/src/d3d8_bgfx.inl"
BRIDGE = "port/linux/src/mcc_texture_bridge.c"

STUBS = r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef unsigned long DWORD;
typedef int BOOL;
typedef DWORD D3DCOLOR;
#define TRUE 1
#define FALSE 0
typedef struct { unsigned short idx; } bgfx_texture_handle_t;
struct xgpu_texture_description {
    DWORD format; unsigned long width, height, depth, levels;
    BOOL compressed, linear, cube_map, hires, hires_coverage, hires_point_threshold;
};
static struct { BOOL ready; } bg = { TRUE };
static int uploads, destroyed, failures, hud_textures, high_res_hud;
static BOOL refuse_upload;
static unsigned short next_handle = 1;
static DWORD mcc_headers[3][5];
static unsigned char pixels[64];
static unsigned long bg_palette_hash(const D3DCOLOR *palette) { return palette ? (unsigned long)palette[0] | 1 : 0; }
static int config_boolean(const char *name) { (void)name; return high_res_hud; }
static unsigned int hud_hires_override_texture(long asset, unsigned long *levels) {
    *levels = 1; return asset == 7 ? (hud_textures++, 99u) : 0u;
}
static void xgpu_mcc_texture_failed(struct xgpu_texture_description const *d, char const *reason) {
    (void)d; (void)reason; failures++;
}
static BOOL xgpu_mcc_texture_source(const DWORD *resource, struct xgpu_texture_description *d,
    const void **out, unsigned long *bytes, long *hud_asset) {
    int index;
    for (index = 0; index < 3; index++) {
        if (resource != mcc_headers[index]) continue;
        memset(d, 0, sizeof(*d));
        d->width = d->height = 4; d->depth = d->levels = 1;
        d->format = index == 1 ? 0x0b : 0x06;      /* the second: paletted */
        d->hires_coverage = index == 2;            /* the third: a converted meter */
        *out = pixels; *bytes = sizeof(pixels); *hud_asset = index == 2 ? 7 : -1;
        return TRUE;
    }
    return FALSE;
}
struct bg_texture;
static void bgfx_destroy_texture(bgfx_texture_handle_t handle) { (void)handle; destroyed++; }
'''

MAIN = r'''
static void bg_texture_upload(struct bg_texture *entry, const unsigned char *base, const D3DCOLOR *palette)
{
    (void)base; (void)palette; uploads++;
    if (refuse_upload) { entry->failed = TRUE; return; }
    entry->created = TRUE; entry->texture.idx = next_handle++; entry->mipmapped = FALSE;
}

int main(void)
{
    struct xgpu_texture_description d;
    bgfx_texture_handle_t handle, first;
    BOOL mipmapped;
    long override;
    DWORD stock[5] = {0};
    D3DCOLOR red[256] = {0xff0000}, blue[256] = {0x0000ff};

    /* a header outside the MCC map: the ordinary path's */
    assert(bg_mcc_texture_get(stock, NULL, &d, &handle, &mipmapped, &override) == -1);
    assert(uploads == 0);

    /* an MCC header: made once, then the same texture */
    assert(bg_mcc_texture_get(mcc_headers[0], NULL, &d, &first, &mipmapped, &override) == TRUE);
    assert(override == -1 && uploads == 1);
    assert(bg_mcc_texture_get(mcc_headers[0], NULL, &d, &handle, &mipmapped, &override) == TRUE);
    assert(uploads == 1 && handle.idx == first.idx);

    /* a paletted one: once for each palette it is drawn with */
    assert(bg_mcc_texture_get(mcc_headers[1], red, &d, &handle, &mipmapped, &override) == TRUE);
    assert(bg_mcc_texture_get(mcc_headers[1], blue, &d, &handle, &mipmapped, &override) == TRUE);
    assert(bg_mcc_texture_get(mcc_headers[1], red, &d, &handle, &mipmapped, &override) == TRUE);
    assert(uploads == 3);

    /* a meter keeps its coverage description; with High-Res HUD its stand-in */
    assert(bg_mcc_texture_get(mcc_headers[2], NULL, &d, &handle, &mipmapped, &override) == TRUE);
    assert(d.hires_coverage && override == -1 && uploads == 4);
    high_res_hud = 1;
    assert(bg_mcc_texture_get(mcc_headers[2], NULL, &d, &handle, &mipmapped, &override) == TRUE);
    assert(override == 7 && uploads == 4);
    high_res_hud = 0;

    /* the map goes: its copies with it, and a new one at the same header is made again */
    bg_mcc_texture_forget(mcc_headers[0]);
    bg_mcc_texture_forget(mcc_headers[1]);
    assert(destroyed == 3);
    assert(bg_mcc_texture_get(mcc_headers[0], NULL, &d, &handle, &mipmapped, &override) == TRUE);
    assert(uploads == 5);
    bg_mcc_texture_forget(mcc_headers[0]);

    /* one that cannot be made: logged once, never retried, not drawn */
    refuse_upload = TRUE;
    assert(bg_mcc_texture_get(mcc_headers[0], NULL, &d, &handle, &mipmapped, &override) == FALSE);
    assert(bg_mcc_texture_get(mcc_headers[0], NULL, &d, &handle, &mipmapped, &override) == FALSE);
    assert(uploads == 6 && failures == 1);
    bg_mcc_texture_forget(mcc_headers[0]);
    /* A failed speculative load cannot suppress a later real draw. */
    assert(!xgpu_mcc_texture_prepare_bgfx(mcc_headers[0]));
    refuse_upload = FALSE;
    assert(bg_mcc_texture_get(mcc_headers[0], NULL, &d, &handle, &mipmapped, &override) == TRUE);
    assert(uploads == 8);
    bg_mcc_texture_forget(mcc_headers[0]);
    assert(xgpu_mcc_texture_prepare_bgfx(mcc_headers[0]));
    assert(!xgpu_mcc_texture_prepare_bgfx(mcc_headers[0]));
    assert(bg_mcc_texture_get(mcc_headers[0], NULL, &d, &handle, &mipmapped, &override) == TRUE);
    assert(uploads == 9);
    bg_mcc_texture_forget(mcc_headers[0]);
    assert(destroyed == 6);
    printf("ok\n");
    return 0;
}
'''


def program(tmp_path, source=None):
    clang = shutil.which("clang") or shutil.which("cc")
    if not clang:
        pytest.skip("a C compiler is required")
    source = source if source is not None else read(BGFX)
    parts = [structure(source, "bg_texture"), structure(source, "bg_mcc_texture"),
             "#define BG_MCC_TEXTURE_BUCKETS 512",
             "static struct bg_mcc_texture *bg_mcc_textures[BG_MCC_TEXTURE_BUCKETS];",
             "static void bg_texture_upload(struct bg_texture *entry, const unsigned char *base, const D3DCOLOR *palette);",
             function(source, "bg_mcc_bucket"), function(source, "bg_mcc_texture_get"),
             function(source, "bg_mcc_texture_forget"),
             "static BOOL bg_active(void) { return TRUE; }",
             function(source, "xgpu_mcc_texture_prepare_bgfx")]
    text = STUBS + "\n".join(parts) + MAIN
    # (bg_texture's members the test leaves alone)
    text = text.replace("#ifdef HALO_SHADER_PREP", "#if 0")
    (tmp_path / "test.c").write_text(text)
    exe = tmp_path / ("test.exe" if sys.platform == "win32" else "test")
    result = subprocess.run([clang, "-std=gnu99", "-Wall", "-Wno-unused-function", str(tmp_path / "test.c"),
                             "-o", str(exe)], capture_output=True, text=True)
    assert result.returncode == 0, result.stderr
    return subprocess.run([str(exe)], capture_output=True, text=True)


def test_mcc_textures_drawn_by_bgfx(tmp_path):
    result = program(tmp_path)
    assert result.returncode == 0 and result.stdout.strip() == "ok", result.stdout + result.stderr


def test_failed_texture_is_not_retried_negative_control(tmp_path):
    source = mutated(read(BGFX), "\tif (entry->texture.failed)\n\t\treturn FALSE;\n\t*handle", "\t*handle")
    assert program(tmp_path, source).returncode != 0


def test_bgfx_binds_mcc_textures_before_the_xbox_path():
    source = read(BGFX)
    bind = function(source, "bg_bind_textures")
    assert bind.index("bg_mcc_texture_get(") < bind.index("bg_texture_get((const DWORD *)texture")
    unbind = function(read("port/linux/src/d3d8_gl.c"), "xgpu_mcc_texture_unbind")
    assert "bg_mcc_texture_forget(resource)" in unbind


def test_preview_release_detaches_borrowed_stages_before_free(tmp_path):
    """A menu preview can be evicted while its texture is still bound."""
    header = read("port/include/xdk/xdk_d3d8.h")
    renderer = read("port/linux/src/d3d8_gl.c")
    constants = "\n".join(macro(header, name) for name in (
        "D3DTSS_MAXSTAGES", "D3DCOMMON_REFCOUNT_MASK", "D3DCOMMON_TYPE_MASK", "D3DCOMMON_D3DCREATED",
        "D3DCOMMON_TYPE_TEXTURE", "D3DCOMMON_TYPE_PALETTE", "D3DCOMMON_TYPE_INDEXBUFFER"))
    device = "\n".join(function(renderer, name) for name in (
        "D3DDevice_SetTexture", "D3DDevice_SetPalette", "xgpu_unbind_texture_resource", "xgpu_mcc_texture_unbind"))
    release = function(read("port/linux/src/d3d8_resources.c"), "D3DResource_Release")
    run_c(tmp_path, constants + r"""
#include <assert.h>
#include <stddef.h>
#define HALO_64BIT 1
#define HALO_BGFX 1
#define WINAPI
typedef unsigned long DWORD, ULONG;
typedef struct { DWORD common, data, lock; } D3DResource, D3DBaseTexture, D3DPalette;
static struct {
    D3DBaseTexture *textures[D3DTSS_MAXSTAGES];
    D3DPalette *palettes[D3DTSS_MAXSTAGES];
} device;
static D3DResource *releasing;
static unsigned pages, headers, forgotten;
static void *xbox_pointer(DWORD address) { return (void *)address; }
#define PLATFORM_PHYSICAL_TO_VIRTUAL(address) xbox_pointer(address)
static void platform_contiguous_free(void *address)
{
    unsigned stage;
    assert(address == xbox_pointer(releasing->data));
    for (stage = 0; stage < D3DTSS_MAXSTAGES; ++stage) {
        assert(device.textures[stage] != releasing);
        assert(device.palettes[stage] != releasing);
    }
    ++pages;
}
static void xbox_heap_free(void *header) { assert(header == releasing && pages == headers + 1); ++headers; }
static void bg_mcc_texture_forget(DWORD const *header) { assert(header == &releasing->common); ++forgotten; }
""" + device + "\n" + release + r"""
int main(void)
{
    D3DBaseTexture preview = {D3DCOMMON_D3DCREATED | D3DCOMMON_TYPE_TEXTURE | 2, 0x1000};
    D3DBaseTexture other = {D3DCOMMON_TYPE_TEXTURE | 1, 0x2000};
    D3DPalette palette = {D3DCOMMON_D3DCREATED | D3DCOMMON_TYPE_PALETTE | 1, 0x3000};
    D3DDevice_SetTexture(0, &preview);
    D3DDevice_SetTexture(3, &preview);
    D3DDevice_SetTexture(1, &other);
    D3DDevice_SetPalette(0, &palette);
    D3DDevice_SetPalette(2, &palette);
    releasing = &preview;
    assert(D3DResource_Release(&preview) == 1 && !headers && !pages);
    assert(device.textures[0] == &preview && device.textures[3] == &preview);
    assert(D3DResource_Release(&preview) == 0 && headers == 1 && !forgotten);
    assert(!device.textures[0] && !device.textures[3] && device.textures[1] == &other);
    assert(device.palettes[0] == &palette && device.palettes[2] == &palette);
    releasing = &palette;
    assert(!D3DResource_Release(&palette) && headers == 2 && !forgotten);
    assert(!device.palettes[0] && !device.palettes[2] && device.textures[1] == &other);
    /* Map-owned headers use the separate unload path. */
    releasing = &other;
    assert(!D3DResource_Release(&other) && headers == 2 && device.textures[1] == &other);
    xgpu_mcc_texture_unbind(&other.common);
    assert(!device.textures[1] && forgotten == 1 && pages == 2);
    return 0;
}
""")


def test_bridge_logs_textures_not_drawn_and_skips_gl_warmup_under_bgfx():
    bridge = read(BRIDGE)
    assert "mcc textures: %lu textures of this map were not drawn" in function(bridge, "mcc_texture_bridge_dispose")
    assert "xgpu_mcc_texture_failed(" in function(bridge, "xgpu_mcc_texture_get")
    prepare = function(bridge, "mcc_texture_bridge_prepare")
    call = prepare.index("xgpu_mcc_texture_prepare_bgfx(entry->header)")
    assert prepare.index("estimate>budget) return 0;") < call < prepare.index("glGenTextures")
    assert prepare.index("description->format==0x0b") < call
    assert prepare.index("entry->hud_asset>=0") < call
    assert '"display.mcc_texture_prepare_mb"' in read("port/linux/src/port_config.c")


def test_mcc_native_swizzle_preserves_layout(tmp_path):
    """Check packed bytes for linear, Morton, cube and volume descriptors."""
    mcc = read("port/linux/game/mcc_bitmaps.c")
    swizzle = read("source/rasterizer/rasterizer_swizzle.c")
    helpers = [function(swizzle, 'compute_swizzle_masks')]
    for dim in ('2d', '3d'):
        for width in ('byte', 'word', 'long'):
            helpers.append(function(swizzle, f'rasterizer_xbox_bitmap_swizzle{dim}_{width}'))
    run_c(tmp_path, r"""
#include <assert.h>
#include <stdint.h>
#include <string.h>
typedef uint8_t byte;
typedef uint16_t word;
#define match_assert(file,line,condition) assert(condition)
#define MAX(a,b) ((a) > (b) ? (a) : (b))
struct bitmap_data {short type, format, width, height, depth, mipmap_count, flags;};
static unsigned long rasterizer_swizzle_x_mask, rasterizer_swizzle_y_mask, rasterizer_swizzle_z_mask;
static unsigned rasterizer_xbox_bitmap_get_max_mipmap_count(struct bitmap_data *bitmap)
{
    return bitmap->flags & 2 ? 0 : bitmap->mipmap_count;
}
""" + "\n".join(helpers + [function(mcc, 'mcc_bitmap_bytes'), function(mcc, 'mcc_bitmap_pack')]) + r"""
/* Independent Morton address oracle for rectangular and volume textures. */
static unsigned address(unsigned x, unsigned y, unsigned z, unsigned w, unsigned h, unsigned d)
{
    unsigned bit, position = 1, result = 0;
    for (bit = 1; bit < w || bit < h || bit < d; bit <<= 1) {
        if (bit < w) { if (x & bit) result |= position; position <<= 1; }
        if (bit < h) { if (y & bit) result |= position; position <<= 1; }
        if (bit < d) { if (z & bit) result |= position; position <<= 1; }
    }
    return result;
}
static void check(struct bitmap_data bitmap)
{
    static const unsigned cube_faces[] = {0, 2, 1, 3, 4, 5};
    uint32_t input[4096], result[4096], expected[4096];
    byte *src = (byte *)input, *dst = (byte *)expected;
    unsigned faces = bitmap.type == 2 ? 6 : 1, bytes = mcc_bitmap_bytes(bitmap.format);
    unsigned i, face, level, end = 0, input_size = 0;
    for (i = 0; i < sizeof(input); i++) src[i] = (i * 173 + i / 19) & 255;
    memset(result, 0, sizeof(result));
    memset(expected, 0, sizeof(expected));
    for (face = 0; face < faces; face++) {
        input_size = 0;
        for (level = 0; level <= bitmap.mipmap_count; level++) {
            unsigned w = MAX(bitmap.width >> level, 1), h = MAX(bitmap.height >> level, 1);
            unsigned d = MAX(bitmap.depth >> level, 1);
            unsigned len = bytes ? w * h * d * bytes : ((w+3)/4) * ((h+3)/4) * d * 8;
            unsigned src_offset = input_size + (faces == 6 ? cube_faces[face] : 0) * len;
            unsigned x, y, z;
            if (bitmap.flags & 16) {
                unsigned pitch = (w * bytes + 63) & ~63u;
                for (y = 0; y < h; y++)
                    memcpy(dst + end + y*pitch, src + src_offset + y*w*bytes, w*bytes);
                end += pitch * h;
            } else {
                if (!bytes) memcpy(dst + end, src + src_offset, len);
                else for (z = 0; z < d; z++) for (y = 0; y < h; y++) for (x = 0; x < w; x++)
                    memcpy(dst + end + address(x,y,z,w,h,d)*bytes,
                        src + src_offset + ((z*h+y)*w+x)*bytes, bytes);
                end += len;
            }
            input_size += len * faces;
        }
        end = (end + 127) & ~127u;
    }
    assert(mcc_bitmap_pack(&bitmap, src, input_size, (byte *)result, end));
    assert(!memcmp(result, expected, sizeof(result)));
    assert(!mcc_bitmap_pack(&bitmap, src, input_size-1, (byte *)result, end));
}
int main(void)
{
    static const short formats[] = {0, 6, 11};
    unsigned i;
    for (i = 0; i < 3; i++) {
        struct bitmap_data rectangular = {0,formats[i],16,4,1,4,0};
        struct bitmap_data cube = {2,formats[i],8,8,1,3,0};
        struct bitmap_data volume = {1,formats[i],8,4,4,3,0};
        check(rectangular); check(cube); check(volume);
    }
    {
        struct bitmap_data linear = {0,11,7,5,1,0,16};
        struct bitmap_data compressed = {0,14,16,8,1,4,2};
        check(linear); check(compressed);
    }
    return 0;
}
""")


def test_standard_texture_key_hashes_only_paletted_pixels(tmp_path):
    code = function(read(BGFX), "bg_texture_get")
    key = code[code.index("BOOL palettized ="):code.index("unsigned long bucket =")]
    run_c(tmp_path, r"""
#include <assert.h>
#define BOOL int
#define D3DFORMAT_FORMAT_MASK 0xff00
#define D3DFORMAT_FORMAT_SHIFT 8
static int calls;
static unsigned long bg_palette_hash(const unsigned *palette){
    calls++;
    return palette ? *palette : 0;
}
static unsigned long bind_key(unsigned format_word, const unsigned *palette){
""" + key + r"""
    return hash;
}
int main(void){
    unsigned a=3,b=7;
    assert(bind_key(0x0600,&a)==bind_key(0x0600,&b) && !calls);
    assert(bind_key(0x0b00,&a)==3 && bind_key(0x0b00,&b)==7 && calls==2);
    return 0;
}
""")

def test_d3d11_partial_mip_chains_accept_later_uploads(tmp_path):
    code = STUBS[:STUBS.index("static struct { BOOL ready;")] + r"""
#define BGFX_TEXTURE_NONE 0
#define BGFX_TEXTURE_BLIT_DST 64
#define BGFX_SAMPLER_NONE 0
typedef struct {uint8_t *data;} bgfx_memory_t;
static uint32_t header[32];
static BOOL bg_d3d11;
static unsigned flags;
static bgfx_memory_t *bgfx_alloc(unsigned bytes) {
    static bgfx_memory_t data = {(uint8_t *)header};
    assert(bytes == sizeof(header));
    return &data;
}
static bgfx_texture_handle_t bgfx_create_texture(const bgfx_memory_t *mem, unsigned f, int skip, void *info) {
    bgfx_texture_handle_t h = {1};
    assert(mem->data == (uint8_t *)header && header[7] == 3);
    flags=f;
    return h;
}
""" + function(read(BGFX), "bg_texture_levels_create") + r"""
int main(void) {
    struct xgpu_texture_description d={0};
    int shape,backend;
    d.width=d.height=64;
    for (shape=0;shape<3;shape++) {
        d.cube_map=shape==1;
        d.depth=shape==2 ? 8 : 1;
        for (backend=0;backend<2;backend++) {
            bg_d3d11=backend;
            bg_texture_levels_create(&d,1,3);
            assert(flags==(backend ? BGFX_TEXTURE_BLIT_DST : 0));
            assert(header[21]==0x31545844);
        }
    }
    return 0;
}
"""
    run_c(tmp_path, code)


def test_mcc_dxt_reuse_only_for_matching_native_chains(tmp_path):
    prepare = function(read("port/linux/game/mcc_bitmaps.c"), "mcc_texture_prepare")
    decision = prepare[prepare.index("direct_dxt="):prepare.index("raw=malloc(")]
    pad = prepare[prepare.index("if (direct_dxt)"):prepare.index("} else {", prepare.index("if (direct_dxt)"))+1]
    run_c(tmp_path, r"""
#include <assert.h>
#include <stdint.h>
#include <string.h>
static void check(int convert,int type,int flags,int raw_size,int allocation,int expected) {
    struct {int type,flags;} normalized={type,flags};
    unsigned char pixels[257];
    int direct_dxt,i;
    memset(pixels,0xaa,sizeof(pixels));
""" + decision + pad + r"""
    assert(direct_dxt==expected);
    for(i=0;i<=256;i++) assert(pixels[i]==(expected && i>=raw_size && i<allocation ? 0 : 0xaa));
}
int main(void) {
    check(0,0,2,128,128,1);
    check(0,0,2,184,256,1);
    check(0,0,2,8,128,1);
    check(0,0,2,8,256,0);
    check(1,0,2,128,128,0);
    check(0,1,2,128,128,0);
    check(0,2,2,128,128,0);
    check(0,0,18,128,128,0);
    check(0,0,0,128,128,0);
    return 0;
}
""")
