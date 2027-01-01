"""Exercise the real combiner generator, including its untouched legacy path."""
from pathlib import Path
import os
import shutil
import subprocess

import pytest

ROOT = Path(__file__).resolve().parents[1]


def reflection_probes(source, tmp_path, *, fixed_views=False):
    """Make a matched white and striped pair for private CE rendering checks."""
    import hashlib
    import struct
    import ce_cache as ce

    cache = ce.CacheFile(source)
    if hashlib.sha256(cache.data).hexdigest() != "59be0cda8bc90d27bf0b2b66ca4fcedba81a0dcd91ea74f1270deac7341a6b77":
        raise ValueError("Expected the reviewed CE609 Fissurefall input")
    # The other floor (2361) keeps the shared tangent normal. Only 2352
    # receives the new tag. Keep the BSP, original map name and lightmaps.
    floor = cache.tags[2352]
    assert floor["group"] == "senv" and floor["name"].endswith(r"\geph_metal_plate_floor_ext")
    shader = floor["base"]
    bump = shader + 0x128
    assert cache.long(bump + 12) == cache.long(cache.tags[2361]["base"] + 0x134)
    assert cache.long(shader + 0x28) & 3 == 0
    colors = (0xf800, 0x07e0, 0x001f, 0, 0xffff, 0x8410, 0x07ff, 0xf81f)
    paths = []
    for label, values in (("rgb", colors), ("white", (0xffff,) * 8)):
        builder = ce.Builder(cache)
        if fixed_views:
            # CE609 scnr.cutscene_camera_points. Look across the same
            # horizontal 2352 floor at z=-2 from two incidence angles.
            cameras = cache.tags[cache.by_id[cache.scenario]]["base"] + 0x4F0
            assert builder.get(cameras) == 0
            # With yaw zero the native camera pitches around the floor's Y axis.
            points = b"".join(struct.pack("<4x32s4x7f36x", name, x, 18.2, -1.3,
                                          0, pitch, 0, 1.22173)
                              for name, x, pitch in ((b"qa_overhead", -3.66, -1.48),
                                                     (b"qa_grazing", -5.52, -0.35)))
            builder.put(cameras, 2)
            builder.put(cameras + 4, builder.append_tags(points))
        pixels = b"".join(struct.pack("<H", value) * 8 for value in values) * 64
        offset = ce.HEADER_SIZE + len(builder.prefix)
        builder.prefix += pixels
        # One native 64x64 R5G6B5 bitmap, one sequence and no shared bank.
        data = bytearray(108 + 64 + ce.BITMAP_DATA_SIZE)
        base = builder.append_tags(data)
        group = ce.group_tag("bitm")
        index = builder.new_instance(group, (ce.NONE, ce.NONE), r"qa\floor_specular", base, 0, len(data))
        tag = builder.ids[index]
        struct.pack_into("<hh", data, 0x18, 64, 64)
        struct.pack_into("<6I", data, 84, 1, base + 108, 0, 1, base + 172, 0)
        struct.pack_into("<32shh", data, 108, b"floor", 0, 1)
        struct.pack_into("<I10H6I", data, 172, group, 64, 64, 1, 0, 6, 0x81, 32, 32,
                         0, 0, offset, len(pixels), tag, ce.NONE, 0, 0)
        at = base - ce.TAG_CACHE_BASE
        builder.tags[at:at + len(data)] = data
        builder.put(shader + 0x28, builder.get(shader + 0x28) | 2)
        builder.put(bump + 4, builder.name_addresses[index])
        builder.put(bump + 12, tag)
        folder = tmp_path / label
        folder.mkdir()
        path = folder / "fissurefall.map"
        builder.write(path, cache.name)
        paths.append(path)
    return paths


def test_ce_reflection_probes(tmp_path):
    """Read back both inputs before using them in a rendered comparison."""
    import hashlib
    import ce_cache as ce

    source = os.environ.get("FORERUNNER_TEST_FISSUREFALL")
    if not source:
        pytest.skip("set FORERUNNER_TEST_FISSUREFALL to the reviewed CE map")
    striped, white = (ce.CacheFile(p) for p in reflection_probes(source, tmp_path))
    assert striped.tag_count == white.tag_count == 2382
    floor = striped.tags[2352]["base"]
    assert striped.long(floor + 0x28) & 2
    assert striped.long(floor + 0x134) == striped.tags[-1]["id"]
    assert striped.long(striped.tags[2361]["base"] + 0x134) == striped.tags[2354]["id"]
    (pointer, size, external), = striped.raw_fields(2381)
    start = striped.long(pointer)
    end = start + striped.long(size)
    assert not external and end - start == 8192
    assert striped.data[:100] == white.data[:100]
    assert striped.data[104:start] == white.data[104:start]
    assert striped.data[start:end] != white.data[start:end] == bytes([255]) * 8192
    assert striped.data[end:] == white.data[end:]
    assert hashlib.sha256(striped.data).hexdigest() == "569ddcade2e796bc41dda572678a54bf8fde2bdeb2d199b6d6a78a5cf7b0ef8a"
    assert hashlib.sha256(white.data).hexdigest() == "9242375197b5c2a1a2460e75e77f53f78abde2b387c48e395bb4ee8c39d3adae"


def test_traced_environment_roles(tmp_path):
    from harness import function, structure
    compiler = shutil.which("clang")
    if not compiler:
        pytest.skip("clang required")
    shaders = (ROOT / "source/shaders/shaders.c").read_text()
    provider = (ROOT / "port/linux/game/pathtrace_provider.c").read_text()
    roles = provider[provider.index("enum preview_bitmap_role"):provider.index("#endif", provider.index("enum preview_bitmap_role"))]
    detail = structure((ROOT / "source/shaders/shaders.h").read_text(), "shader_environment_detail")
    code = r'''
#include <assert.h>
#include <stdint.h>
#define NONE -1
#define FALSE 0
#define TEST_FLAG(v,b) ((v)&(1u<<(b)))
#define SHADER_GET_ENVIRONMENT(s) (&(s)->environment)
enum { _shader_type_environment=1, _shader_environment_bump_map_is_specular_mask_bit=1 };
typedef int boolean;
typedef float real;
typedef struct {float i,j;} real_vector2d;
struct bitmap_data {int unused;};
typedef void *remixapi_TextureHandle;
struct shader_environment_diffuse_properties {
    struct {long index;} primary,secondary,micro,bump_map;
    float primary_scale,secondary_scale,micro_scale,bump_scale;
    real_vector2d runtime_bump_scale;
    int flags,detail_function,micro_function;
};
struct shader_environment_definition { int flags,type; struct shader_environment_diffuse_properties diffuse; };
struct shader { struct {int type;} base; struct shader_environment_definition environment; };
''' + roles + r'''
static struct { unsigned detail_bitmap_count; struct preview_detail_bitmap detail_bitmaps[4]; } preview;
''' + detail + "\n" + function(shaders, "shader_environment_get_detail") + function(provider, "find_data_bitmap") + r'''
int main(void) {
    struct shader s={0};
    struct shader_environment_detail d={0};
    struct bitmap_data page={0},other={0};
    s.base.type=_shader_type_environment;
    s.environment.diffuse.primary.index=s.environment.diffuse.secondary.index=s.environment.diffuse.micro.index=NONE;
    s.environment.diffuse.bump_map.index=7;
    s.environment.diffuse.bump_scale=2;
    for(int mask=0;mask<=1;++mask) {
        s.environment.flags=mask<<1;
        for(int type=-1;type<=3;++type) {
            s.environment.type=type;
            assert(shader_environment_get_detail(&s,&d));
            assert(d.bump_group==7 && !!d.bump_is_specular_mask==mask);
            assert(d.gloss_mode==(type>=0 && type<=2 ? type+1 : 0));
            assert(d.bump_repeat.i==2 && d.bump_repeat.j==2);
        }
    }
    s.environment.type=0;
    s.environment.flags=2;
    s.environment.diffuse.bump_map.index=NONE;
    assert(!shader_environment_get_detail(&s,&d) && d.bump_group==NONE && !d.bump_is_specular_mask && d.gloss_mode==1);
    s.environment.diffuse.primary.index=3;
    assert(shader_environment_get_detail(&s,&d) && d.groups[0]==3 && d.bump_group==NONE && d.gloss_mode==1);
    s.environment.diffuse.bump_map.index=7;
    assert(shader_environment_get_detail(&s,&d) && d.groups[0]==3 && d.bump_is_specular_mask && d.bump_group==7);
    s.environment.flags=8;
    assert(shader_environment_get_detail(&s,&d) && !d.bump_is_specular_mask && d.bump_group==7);
    preview.detail_bitmaps[0]=(struct preview_detail_bitmap){&page,_preview_color_detail};
    preview.detail_bitmaps[1]=(struct preview_detail_bitmap){&page,_preview_normal};
    preview.detail_bitmap_count=2;
    assert(find_data_bitmap(&page,_preview_baked_chart)==2);
    preview.detail_bitmaps[2]=(struct preview_detail_bitmap){&page,_preview_baked_chart};
    preview.detail_bitmap_count=3;
    assert(find_data_bitmap(&page,_preview_specular_mask)==3);
    preview.detail_bitmaps[3]=(struct preview_detail_bitmap){&page,_preview_specular_mask};
    preview.detail_bitmap_count=4;
    assert(find_data_bitmap(&page,_preview_color_detail)==0);
    assert(find_data_bitmap(&page,_preview_normal)==1);
    assert(find_data_bitmap(&page,_preview_baked_chart)==2);
    assert(find_data_bitmap(&page,_preview_specular_mask)==3);
    assert(find_data_bitmap(&other,_preview_baked_chart)==4);
}
'''
    source = tmp_path / "roles.c"
    binary = tmp_path / ("roles.exe" if os.name == "nt" else "roles")
    source.write_text(code)
    subprocess.run([compiler, "-std=c11", str(source), "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)


def test_baked_indirect_sources(tmp_path):
    """Compile the provider patch's early exit and check both denoising paths."""
    from test_hud_button_style import run_c
    patch = ROOT / "tools/openremix-patches/0013-keep-outdoor-light-on-baked-receivers.patch"
    guard = "\n".join(line[1:] for line in patch.read_text().splitlines() if line.startswith("+")
                      and not line.startswith("+++"))
    code = r"""
#include <assert.h>
#include <stdbool.h>
typedef float rgba __attribute__((ext_vector_type(4)));
#define vec3(x) ((float)(x))
#define greaterThan(a,b) ((a)>(b))
#define any(v) ((v).x || (v).y || (v).z)
static struct { bool baked; } primary;
static struct { struct {unsigned x,y;} config,localConfig; rgba skyRadiance,lightRadiance; } frame;
static int cleared;
static void clearIndirect(int pixel, int value) {
    assert(pixel == 11 && value == 0);
    cleared++;
}
"""
    for mode in ("plain", "temporal"):
        if mode == "temporal":
            code += "#define TEMPORAL\n"
        code += "static int " + mode + "(void) {\n int pixel=11, result=0;\n" + guard + "\n return 1;\n}\n"
    run_c(tmp_path, code + r"""
int main(void) {
    int baked, local, bounces, dome, sky, sun;
    for(baked=0;baked<=1;baked++) for(local=0;local<=1;local++)
    for(bounces=0;bounces<=2;bounces++) for(dome=-1;dome<=1;dome++)
    for(sky=-1;sky<3;sky++) for(sun=-1;sun<3;sun++) {
        /* The dome has explicit visibility even at zero bounces. Other
           sky and direct sun contribute to indirect via secondary rays. */
        int trace=!baked || local || (dome && sky>=0) || (bounces && (sky>=0 || sun>=0));
        primary.baked=baked;
        frame.localConfig.x=local;
        frame.config.y=bounces;
        frame.skyRadiance=(rgba){0,0,0,dome};
        frame.lightRadiance=(rgba){0,0,0,1};
        if(sky>=0) frame.skyRadiance[sky]=.1f;
        if(sun>=0) frame.lightRadiance[sun]=.1f;
        cleared=0;
        assert(plain()==trace && cleared==0);
        assert(temporal()==trace && cleared==!trace);
    }
    return 0;
}
""")


def test_traced_history_after_native_fallback(tmp_path):
    from test_hud_button_style import run_c
    provider = (ROOT / "port/linux/game/pathtrace_provider.c").read_text()
    # Exercise the real admission and temporal block with an already loaded BSP.
    start = provider.index("int pathtrace_provider_draw(")
    body = provider[provider.index("if (use_baked && !preview.baked_supported)", start):
                    provider.index("camera_info.sType =", start)]
    run_c(tmp_path, r"""
#include <assert.h>
#include <string.h>
#define FALSE 0
#define TRUE 1
#define NONE -1
#define platform_log(...) ((void)0)
#define status(call, message) 1
#include <stdint.h>
static int retired;
#define retire_bsp() (++retired)
static struct test_bsp { struct {long index;} lightmap_group; struct {long count; void *address;} lightmaps; } world;
#define prepare_local_lights() ((void)0)
static struct sky_sample { float direction, sun, ambient, diameter; } outdoor;
static int outdoor_lighting, sky_uploads;
#define upload_sky(s,...) (preview.sky=(s),preview.sky_available=outdoor_lighting,++sky_uploads,1)
#define upload_bsp(s) 1
enum { pathtrace_provider_no_sky=-1, pathtrace_provider_error=-2, REMIXAPI_STRUCT_TYPE_CAMERA_TEMPORAL_EXT };
static struct {
    int baked_supported,denoiser_supported,default_samples,baked_scene,zombie_outdoors,last_tick;
    struct test_bsp *structure;
    long lightmap_group,lightmap_count;
    uintptr_t lightmap_table;
    int bsp,native_only,scene_unlit,fsr_reported,sky,mesh,sky_available,local_light_count;
    int emitter_count,baked_sections,camera_epoch,history_generation,mesh_generation,temporal_readback_frames;
    int history_pending;
    struct sky_sample sky_lighting;
    char map[16],samples_setting[4];
} preview;
static int draw(int tick,int use_baked,int camera_epoch) {
    const char *map="test", *scene_samples;
    struct test_bsp *structure=&world;
    int bsp=1,sky=1,zombie_outdoors=0,denoise,rewound,new_scene,new_sky;
    struct {int sType,worldEpoch,historyResetEpoch;} temporal;
""" + body + r"""
    return temporal.historyResetEpoch;
}
int main(void) {
    preview.mesh=preview.local_light_count=1;
    assert(draw(1,0,0)==1 && draw(2,0,0)==1);
    preview.temporal_readback_frames=8;
    preview.local_light_count=0;
    assert(draw(3,0,0)==-1 && draw(4,0,0)==-1);
    preview.local_light_count=1;
    assert(draw(5,0,0)==2 && !preview.temporal_readback_frames);
    assert(draw(6,0,0)==2);
    assert(draw(7,1,0)==-1 && draw(8,0,0)==3);
    preview.native_only=1;
    assert(draw(9,0,0)==-1);
    preview.native_only=0;
    assert(draw(10,0,1)==4 && draw(11,0,1)==4);
    assert(draw(1,0,1)==5);
    assert(sky_uploads==1);
    /* A live edit can keep the BSP, camera and sky index unchanged. */
    outdoor_lighting=1; outdoor.sun=2;
    assert(draw(2,0,1)==6 && sky_uploads==2);
    outdoor.direction=0.25f;
    assert(draw(3,0,1)==7 && draw(4,0,1)==7 && sky_uploads==3);
    outdoor.ambient=0.75f;
    assert(draw(5,0,1)==8 && sky_uploads==4);
    outdoor.diameter=0.5f;
    assert(draw(6,0,1)==9 && sky_uploads==5);
    outdoor_lighting=0; memset(&outdoor,0,sizeof(outdoor));
    preview.local_light_count=0;
    assert(draw(7,0,1)==-1 && sky_uploads==6);
    outdoor_lighting=1; outdoor.sun=3;
    assert(draw(8,0,1)==10 && draw(9,0,1)==10 && sky_uploads==7);
    preview.baked_supported=preview.baked_sections=1;
    world.lightmap_group.index=42;
    world.lightmaps.count=1;
    world.lightmaps.address=&world;
    assert(draw(10,1,1)==11);
    int before=retired;
    world.lightmap_group.index=43;
    assert(draw(11,1,1)==12 && draw(12,1,1)==12 && retired==before+1);
    preview.native_only=1;
    assert(draw(13,1,1)==-1);
    world.lightmaps.count=2;
    assert(draw(14,1,1)==13 && draw(15,1,1)==13 && retired==before+2);
    world.lightmaps.address=&preview;
    assert(draw(16,1,1)==14 && draw(17,1,1)==14 && retired==before+3);
    return 0;
}
""")


def test_traced_baked_sky_exposure(tmp_path):
    from harness import function
    from test_hud_button_style import run_c
    provider = (ROOT / "port/linux/game/pathtrace_provider.c").read_text()
    run_c(tmp_path, r"""
#include <assert.h>
#include <math.h>
#define MAX(a,b) ((a)>(b)?(a):(b))
#define MIN(a,b) ((a)<(b)?(a):(b))
typedef struct {float red,green,blue;} real_rgb_color;
struct render_sky_outdoor_lighting {real_rgb_color sunlight_radiance,ambient_radiance;};
""" + function(provider, "traced_sky_exposure") + r"""
int main(void) {
    struct render_sky_outdoor_lighting map={{.489f,.483f,.430f},{.052f,.051f,.045f}};
    struct render_sky_outdoor_lighting dark={0};
    float e=traced_sky_exposure(&map,1);
    assert(fabsf(e*(1.f+.489f/3.14159265f+.052f)-.86f)<1e-6f);
    assert(traced_sky_exposure(&dark,1)==.86f);
    assert(traced_sky_exposure(&map,0)==.86f);
    map.ambient_radiance.blue=500;
    assert(traced_sky_exposure(&map,1)==.43f);
    assert(traced_sky_exposure(&map,0)==.86f);
}
""")


def test_traced_environment_normal_slopes(tmp_path):
    from harness import function
    from test_hud_button_style import run_c
    provider = (ROOT / "port/linux/game/pathtrace_provider.c").read_text()
    run_c(tmp_path, r"""
#include <assert.h>
#include <math.h>
#define MAX(x,y) ((x)>(y)?(x):(y))
typedef unsigned int pixel32;
""" + function(provider, "prepare_environment_bump") + r"""
int main(void) {
    pixel32 p[] = {0x428080ffu,0x11bc80d0u,0x224480d0u,0x33808080u};
    prepare_environment_bump(p,4);
    assert(p[0]==0x428080ffu && p[3]==0x338080ffu);
    /* Mirrored 3:4 slopes, no extra gain. */
    assert(p[1]==0x11cc80e6u && p[2]==0x223380e6u);
    return 0;
}
""")


def test_traced_native_highlights(tmp_path):
    from harness import function
    from test_hud_button_style import run_c
    shaders = (ROOT / "source/shaders/shaders.c").read_text()
    provider = (ROOT / "port/linux/game/pathtrace_provider.c").read_text()
    run_c(tmp_path, r"""
#include <assert.h>
#include <math.h>
#include <float.h>
#include <stddef.h>
#define FALSE 0
#define MAX(a,b) ((a)>(b)?(a):(b))
#define MIN(a,b) ((a)<(b)?(a):(b))
#define TEST_FLAG(v,b) (((v)&(1u<<(b)))!=0)
#define SHADER_GET_ENVIRONMENT(s) (&(s)->environment)
enum { _shader_type_environment=1, _shader_environment_extra_shiny_bit=1 };
enum { _material_dirt, _material_sand, _material_stone, _material_hollow_metal,
       _material_thin_metal, _material_thick_metal, glass };
typedef int boolean;
typedef float real;
typedef struct { float red,green,blue; } real_rgb_color;
struct shader_environment_definition {
    float specular_brightness,view_perpendicular_brightness,view_parallel_brightness;
    real_rgb_color specular_color;
    unsigned specular_flags;
    real_rgb_color specular_parallel_color;
};
struct shader { struct {int type; struct {short material_type;} physics;} base;
    struct shader_environment_definition environment; };
struct pathtrace_material { struct shader *shader; int alpha_tested; };
#define shader_definition_get(x) (x)
""" + function(shaders, "shader_environment_specular_strength") + function(
        shaders, "shader_environment_reflection_strength") + function(provider, "dry_terrain") + function(
        provider, "native_material_finish") + r"""
int main(void) {
    struct shader s={{1,{_material_thin_metal}},{1,0,0,{1,1,1},0}};
    struct pathtrace_material m={&s,0};
    float r,t;
    native_material_finish(&m,&r,&t);
    assert(fabsf(r*r*r*r - 2.f/34.f)<1e-6f && t==.55f);
    s.environment.specular_flags=2;
    s.environment.view_parallel_brightness=.5f;
    native_material_finish(&m,&r,&t);
    assert(fabsf(r*r*r*r - 2.f/130.f)<1e-6f && t==.275f);
    s.base.physics.material_type=_material_sand;
    native_material_finish(&m,&r,&t);
    assert(r>.75f && r<.76f && t==0);
    s.base.physics.material_type=glass;
    s.environment.view_parallel_brightness=0;
    s.environment.specular_brightness=.25f;
    native_material_finish(&m,&r,&t);
    assert(t==0 && r>.7f && r<.75f);
    s.environment.specular_brightness=INFINITY;
    native_material_finish(&m,&r,&t);
    assert(t==0 && r==.85f);
    s.environment.specular_brightness=1;
    s.environment.specular_color.green=NAN;
    native_material_finish(&m,&r,&t);
    assert(t==0 && r==.85f);
    s.environment.specular_color=(real_rgb_color){0};
    s.environment.specular_parallel_color=(real_rgb_color){0,.25f,.5f};
    real_rgb_color colors[2];
    boolean shiny;
    assert(shader_environment_specular_strength(&s,&shiny,colors)==.5f && shiny);
    assert(colors[0].red==0 && colors[1].green==.5f && colors[1].blue==1);
    s.environment.specular_parallel_color.red=INFINITY;
    assert(!shader_environment_specular_strength(&s,&shiny,colors));
    s.environment.specular_parallel_color.red=-1;
    assert(!shader_environment_specular_strength(&s,&shiny,colors));
    s.environment.specular_parallel_color.red=0;
    s.base.type=0;
    native_material_finish(&m,&r,&t);
    assert(t==0 && r==.85f);
}
""")


@pytest.mark.parametrize("tint_sdk", ["legacy", "0013", "0014"])
def test_specular_tint_binding(tmp_path, tint_sdk):
    """Tinted single-layer materials stay distinct and retain the caller's chain."""
    from harness import function
    from test_hud_button_style import run_c
    provider = (ROOT / "port/linux/game/pathtrace_provider.c").read_text()
    guard = "#if defined(REMIXAPI_STRUCT_TYPE_MATERIAL_SPECULAR_MASK_REPEAT_EXT) && !defined("
    compat = guard + provider.split(guard, 1)[1].split("#endif", 1)[0] + "#endif\n"
    patch = (ROOT / "tools/openremix-patches/0014-preserve-view-dependent-specular-colors.patch").read_text()
    header = "\n".join(line[1:] for line in patch.split("--- a/public/include/remix/remix_native_ext.h")[1]
                       .split("--- a/", 1)[0].splitlines() if line.startswith("+") and not line.startswith("+++"))
    declaration = header[header.index("#define REMIXAPI_BACKEND_SPECULAR_TINT_BIT_EXT"):].strip()
    assert declaration in compat
    sdk = "typedef int remixapi_StructType;\n"
    if tint_sdk != "legacy":
        sdk += "#define REMIXAPI_STRUCT_TYPE_MATERIAL_SPECULAR_MASK_REPEAT_EXT 1\n"
    if tint_sdk == "0014":
        sdk += declaration + "\n"
    run_c(tmp_path, sdk + compat + r"""
#if defined(REMIXAPI_STRUCT_TYPE_MATERIAL_SPECULAR_MASK_REPEAT_EXT) != defined(REMIXAPI_STRUCT_TYPE_MATERIAL_SPECULAR_TINT_EXT)
#error Unexpected tint declaration for this SDK
#endif
#include <assert.h>
#include <stddef.h>
#define TRUE 1
#define FALSE 0
#define NONE -1
#define REMIXAPI_ERROR_CODE_SUCCESS 0
typedef int boolean, remixapi_ErrorCode, remixapi_MaterialHandle;
typedef struct { float red, green, blue; } real_rgb_color;
typedef struct { const void *pNext; } remixapi_MaterialInfo, remixapi_MaterialInfoOpaqueEXT;
struct pathtrace_material {long shader;};
struct shader_environment_detail {int layers;};
struct shader {real_rgb_color stops[2];};
static struct shader tag;
static const struct shader *shader_definition_get(long id) {assert(id==27); return &tag;}
static int shader_environment_get_detail(const struct shader *s,struct shader_environment_detail *d) {return d->layers;}
static float shader_environment_specular_strength(const struct shader *s,boolean *extra,real_rgb_color colors[2]) {
    colors[0]=s->stops[0]; colors[1]=s->stops[1]; return 1;
}
static int chart, colored, error;
static int submit(remixapi_MaterialInfo *info, remixapi_MaterialHandle *handle) {
    const remixapi_MaterialInfoOpaqueEXT *opaque=info->pNext;
    if(colored) {
#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_SPECULAR_TINT_EXT
        const remixapi_MaterialSpecularTintEXT *t=opaque->pNext;
        assert(t->sType==0x7fff1044 && t->pNext==&chart && t->perpendicular[0]==1 && t->perpendicular[2]==0);
        assert(t->parallel[0]==0 && t->parallel[1]==.25f && t->parallel[2]==1);
#else
        assert(0);
#endif
    } else assert(opaque->pNext==&chart);
    return error;
}
static struct { int specular_tint_supported,tinted_materials; struct {
    int (*CreateMaterial)(remixapi_MaterialInfo*,remixapi_MaterialHandle*);
} api; } preview;
""" + function(provider,"material_has_tint") + function(provider,"detail_shader") + function(
        provider,"create_surface_material") + r"""
int main(void) {
    struct pathtrace_material m={27};
    struct shader_environment_detail detail={0};
    remixapi_MaterialInfoOpaqueEXT opaque={&chart};
    remixapi_MaterialInfo info={&opaque};
    remixapi_MaterialHandle handle=0;
    preview.api.CreateMaterial=submit;
    tag.stops[0]=(real_rgb_color){1,0,0}; tag.stops[1]=(real_rgb_color){0,.25f,1};
    assert(detail_shader(&m,&detail)==NONE);
    assert(!create_surface_material(&m,&info,&opaque,&handle));
#ifdef REMIXAPI_STRUCT_TYPE_MATERIAL_SPECULAR_TINT_EXT
    preview.specular_tint_supported=colored=1;
    assert(detail_shader(&m,&detail)==27);
    assert(!create_surface_material(&m,&info,&opaque,&handle));
    assert(preview.tinted_materials==1 && opaque.pNext==&chart);
    error=3;
    assert(create_surface_material(&m,&info,&opaque,&handle)==3);
    assert(preview.tinted_materials==1 && opaque.pNext==&chart);
    error=colored=0;
#endif
    tag.stops[1]=tag.stops[0]=(real_rgb_color){1,1,1};
    assert(detail_shader(&m,&detail)==NONE);
    assert(!create_surface_material(&m,&info,&opaque,&handle));
    detail.layers=1;
    assert(detail_shader(&m,&detail)==27);
}
""")


def test_roughness_applies_after_specular_tint():
    """The ray-hit hunk must consume the preceding patch's actual output."""
    patches = ROOT / "tools/openremix-patches"
    tint = patches / "0014-preserve-view-dependent-specular-colors.patch"
    rough = patches / "0015-filter-halo-normal-roughness.patch"

    def hit_lines(patch, side):
        shader = patch.read_text().split("+++ b/src/native/pathtrace/shaders/pathtrace.comp\n")[1]
        hunk = shader.rsplit("@@\n", 1)[1]
        return "\n".join(line[1:] for line in hunk.splitlines() if line.startswith((" ", side)))

    before = hit_lines(rough, "-")
    assert "hit.n=materialNormal" in before
    assert before in hit_lines(tint, "+")


def test_repeated_normal_roughness(tmp_path):
    """Exercise the shared primary and secondary hit filter from patch 0015."""
    from test_hud_button_style import run_c
    patch = ROOT / "tools/openremix-patches/0015-filter-halo-normal-roughness.patch"
    added = "\n".join(line[1:] for line in patch.read_text().splitlines()
                      if line.startswith("+") and not line.startswith("+++"))
    start = added.index("  if(s.pbr.z")
    body = added[start:added.index("\n  }", start) + 4]
    run_c(tmp_path, r"""
#include <math.h>
#include <assert.h>
typedef struct { float x,y,z; } vec3;
#define dot(a,b) ((a).x*(b).x+(a).y*(b).y+(a).z*(b).z)
#define min(a,b) fminf(a,b)
#define clamp(x,a,b) min(fmaxf(x,a),b)
#define inversesqrt(x) (1.f/sqrtf(x))
static float filter(float roughness, unsigned slot, float enabled, vec3 local) {
    struct { vec3 pbr; struct { unsigned x,y; } textureState; } s = {{0,0,enabled},{0,slot}};
""" + body + r"""
    return roughness;
}
int main(void) {
    vec3 flat={0,0,1}, filtered={0,0,.8f}, cancelled={0,0,.001f};
    assert(filter(.3f,1,1,flat)==.3f);
    assert(fabsf(filter(.3f,1,1,filtered)-sqrtf(.34f))<1e-5f);
    assert(fabsf(filter(.3f,1,1,cancelled)-.91f)<1e-5f);
    assert(filter(.98f,1,1,cancelled)==.98f);
    assert(filter(.3f,0x80000001u,1,filtered)==.3f);
    assert(filter(.3f,0,1,filtered)==.3f);
    assert(filter(.3f,1,0,filtered)==.3f);
    return 0;
}
""")


def test_specular_tint_transport(tmp_path):
    """Run the patch's packing, flag handling and shader math on the CPU."""
    from test_hud_button_style import run_c
    patch = ROOT / "tools/openremix-patches/0014-preserve-view-dependent-specular-colors.patch"
    added = "\n".join(l[1:] for l in patch.read_text().splitlines()
                      if l.startswith("+") and not l.startswith("+++"))
    packing = added.split("auto pack = [](const float *rgb) {")[1].split("      };")[0]
    fields = added.split("// detail indicator at bit 31 remain independent of the edge color.\n")[1].split("\n    }")[0]
    stops = added.split("vec3 specularStop(uint code) {")[1].split("\n}")[0]
    tint = added.split("vec3 tint=vec3(1);")[1].split("\n  }")[0]
    run_c(tmp_path, r"""
#include <assert.h>
#include <math.h>
#include <stdint.h>
typedef uint32_t uint;
typedef uint uvec3 __attribute__((ext_vector_type(3)));
typedef float vec3 __attribute__((ext_vector_type(3)));
#define finite(v,n) assert(isfinite((v)[0]) && isfinite((v)[1]) && isfinite((v)[2]))
#define throw return
#define invalid 0xffffffffu
#define uint32_t(x) ((uint)(x))
static uint pack(const float *rgb) {
""" + packing + r"""
}
#define uvec3(x) ((uvec3)(x))
#define vec3(x) __builtin_convertvector((x),vec3)
static vec3 specularStop(uint code) {
""" + stops.replace("uvec3(0u,7u,14u)", "((uvec3){0u,7u,14u})") + r"""
}
#undef vec3
#define vec3(x) ((vec3)(float)(x))
#define uint(x) ((uint)(x))
#define float(x) ((float)(x))
#define mix(a,b,w) ((a)+((b)-(a))*(w))
#define min(a,b) fminf(a,b)
#define pow(a,b) power(a,b)
static vec3 power(vec3 v,vec3 e) {
    return (vec3){powf(v.x,e.x),powf(v.y,e.y),powf(v.z,e.z)};
}
static vec3 shade(uint face,uint edge,float cosine) {
    struct { uint specularFace,specularEdge; } material={face,edge};
    float pbr[4]={0,0,1,0};
    uint decodeOut[4]={0x800000e0u};
""" + fields + r"""
    }
    assert((decodeOut[0]&0x800000ffu)==0x800000e0u);
    struct { vec3 pbr; uvec3 material; } s={{0,0,pbr[2]},{decodeOut[0],0,0}};
    vec3 tint=vec3(1);
""" + tint + r"""
    }
    return tint;
}
int main(void) {
    uint face=pack((float[]){1,0,0}),edge=pack((float[]){0,0,1}),white=pack((float[]){1,1,1});
    assert(white==0x1fffffu && pack((float[]){2,1,1})==invalid);
    vec3 a=shade(face,edge,1),b=shade(face,edge,0),c=shade(face,edge,.5f);
    assert(a.x==1 && a.y==0 && a.z==0 && b.x==0 && b.y==0 && b.z==1);
    assert(fabsf(c.x-powf(.0625f,2.2f))<1e-6f && fabsf(c.z-powf(.9375f,2.2f))<1e-6f);
    assert(shade(0,white,1).x==0 && shade(white,white,.3f).z==1);
    for(uint i=0;i<128;i++) {
        uint triple=i|(i<<7)|(i<<14);
        assert(fabsf(shade(triple,0,1).x-powf(i/127.f,2.2f))<1e-6f);
        assert(fabsf(shade(white,triple,0).y-powf(i/127.f,2.2f))<1e-6f);
    }
    return 0;
}
""")


def test_trace_detail_scale_uses_authored_resolution(tmp_path):
    from harness import function
    from test_hud_button_style import run_c
    provider = (ROOT / "port/linux/game/pathtrace_provider.c").read_text()
    run_c(tmp_path, r"""
#include <assert.h>
#include <math.h>
#define NUMBEROF(a) (sizeof(a)/sizeof((a)[0]))
enum { NONE=-1,FALSE=0,_preview_color_detail,maximum_preview_texture_bytes=32 };
struct bitmap_data {int width,height;};
struct shader_environment_detail {float scales[3];int rescale;};
struct preview_texture {
    struct shader_environment_detail detail;
    struct {struct bitmap_data *detail[3];} layers;
    int handle,detail_bitmap[3];
    struct bitmap_data *bitmap;
    int width,height;
    float detail_repeat[3][2];
};
static struct {int layered_textures;} preview;
static int upload_data_bitmap(struct bitmap_data *b,int role,unsigned budget) {
    assert(b && role==_preview_color_detail && budget==32);
    return role;
}
""" + function(provider, "upload_texture_details") + r"""
int main(void) {
    struct bitmap_data base={2048,1024},fine={256,256},large={4096,2048};
    struct preview_texture t={0};
    t.bitmap=&base;t.width=1024;t.height=512;t.handle=1;
    t.detail.rescale=1;t.detail.scales[0]=t.detail.scales[1]=1;
    t.layers.detail[0]=&fine;t.layers.detail[1]=&large;
    upload_texture_details(&t);
    assert(t.detail_repeat[0][0]==8 && t.detail_repeat[0][1]==4);
    assert(t.detail_repeat[1][0]==.5f && t.detail_repeat[1][1]==.5f);
    assert(t.detail_bitmap[1]==_preview_color_detail && t.detail_bitmap[2]==NONE);
    assert(preview.layered_textures==1);
    t.detail.rescale=0;
    upload_texture_details(&t);
    assert(t.detail_repeat[0][0]==1 && t.detail_repeat[0][1]==1);
}
""")


@pytest.mark.parametrize("mask_sdk", [False, True])
def test_trace_specular_mask_binding(tmp_path, mask_sdk):
    from harness import function
    from test_hud_button_style import run_c
    provider = (ROOT / "port/linux/game/pathtrace_provider.c").read_text()
    sdk = "#define REMIXAPI_STRUCT_TYPE_MATERIAL_SPECULAR_MASK_REPEAT_EXT 12\n" if mask_sdk else ""
    run_c(tmp_path, sdk + r"""
#include <assert.h>
#include <math.h>
#include <wchar.h>
#ifndef _WIN32
#define _snwprintf swprintf
#endif
#define REMIXAPI_STRUCT_TYPE_MATERIAL_NORMAL_REPEAT_EXT 11
enum { NONE=-1,_preview_normal,_preview_specular_mask };
struct bitmap_data {int width,height;};
struct shader_environment_detail {struct {float i,j;} bump_repeat;int bump_is_specular_mask;};
struct preview_texture {
    struct shader_environment_detail detail;
    struct {struct bitmap_data *bump;} layers;
    int handle,bump_bitmap;
};
typedef struct {const wchar_t *normalTexture;} remixapi_MaterialInfo;
typedef struct {void *pNext;int alphaTestType,alphaReferenceValue;} remixapi_MaterialInfoOpaqueEXT;
typedef struct {int sType;float repeat[2];void *pNext;} remixapi_MaterialNormalRepeatEXT;
static struct {
    int bump_supported,specular_mask_supported,bump_textures,specular_mask_textures;
    struct {unsigned long long hash;} detail_bitmaps[2];
} preview;
static int upload_data_bitmap(struct bitmap_data *b,int role,unsigned budget) {
    assert(b && budget==16);
    return role;
}
""" + function(provider, "upload_texture_bump") + function(provider, "bind_texture_bump") + r"""
int main(void) {
    struct bitmap_data large={4096,2048};
    struct preview_texture t={0};
    int mask,flags;
    t.layers.bump=&large;t.handle=1;
    t.detail.bump_repeat.i=2;t.detail.bump_repeat.j=3;
    preview.detail_bitmaps[_preview_normal].hash=42;
    preview.detail_bitmaps[_preview_specular_mask].hash=43;
    for(mask=0;mask<=1;++mask) for(flags=0;flags<4;++flags) {
        remixapi_MaterialInfo info={0};
        remixapi_MaterialInfoOpaqueEXT opaque={&t,4,127};
        remixapi_MaterialNormalRepeatEXT repeat={0};
        wchar_t path[24];
        int role=mask?_preview_specular_mask:_preview_normal;
        int supported=(flags&1) && (!mask || (flags&2));
#ifndef REMIXAPI_STRUCT_TYPE_MATERIAL_SPECULAR_MASK_REPEAT_EXT
        if(mask) supported=0;
#endif
        preview.bump_supported=flags&1;
        preview.specular_mask_supported=(flags&2)!=0;
        preview.bump_textures=preview.specular_mask_textures=0;
        t.detail.bump_is_specular_mask=mask;
        t.bump_bitmap=role;
        upload_texture_bump(&t,16);
        assert(t.bump_bitmap==(supported?role:NONE));
        assert(preview.bump_textures==(supported && !mask));
        assert(preview.specular_mask_textures==(supported && mask));
        /* Even a resident page must not bypass the provider capability check. */
        t.bump_bitmap=role;
        bind_texture_bump(&t,&info,&opaque,&repeat,path);
        assert(opaque.alphaTestType==4 && opaque.alphaReferenceValue==127);
        if(supported) {
            assert(info.normalTexture==path && !wcscmp(path,mask?L"0x000000000000002b":L"0x000000000000002a"));
            assert(repeat.sType==(mask?12:11) && repeat.repeat[0]==2 && repeat.repeat[1]==3);
            assert(opaque.pNext==&repeat && repeat.pNext==&t);
        } else assert(!info.normalTexture && !repeat.sType && opaque.pNext==&t);
    }
}
""")


def test_layer_gloss_coverage(tmp_path):
    from harness import function
    compiler = shutil.which("clang")
    if not compiler:
        pytest.skip("clang required")
    provider = (ROOT / "port/linux/game/pathtrace_provider.c").read_text()
    source, exe = tmp_path / "layers.c", tmp_path / "layers.exe"
    source.write_text(r"""
#include <assert.h>
#include <wchar.h>
#define NUMBEROF(a) (sizeof(a)/sizeof(*(a)))
#define NONE (-1)
#define REMIXAPI_STRUCT_TYPE_MATERIAL_DETAIL_EXT 3
#define _snwprintf swprintf
struct preview_texture { int handle; struct {int function,micro_function,blended,gloss_mode;} detail;
    short detail_bitmap[3]; float detail_repeat[3][2]; };
struct { int layer_gloss_supported; struct {unsigned long long hash;} detail_bitmaps[1]; } preview;
typedef struct { void *pNext; int alphaTestType; float roughnessConstant; } remixapi_MaterialInfoOpaqueEXT;
typedef struct { int sType; unsigned flags; wchar_t *textures[3]; float repeat[3][2]; } remixapi_MaterialDetailEXT;
""" + function(provider, "bind_texture_details") + r"""
int main(void) {
    unsigned cutout[]={0,2,2,0};
    for(int i=0;i<64;i++) {
        int mode=i&3, alpha=i&4, supported=i&8, dry=i&16, empty=i&32;
        struct preview_texture t={1,{1,2,1,mode},{empty?NONE:0,NONE,NONE},{{2,3}}};
        remixapi_MaterialInfoOpaqueEXT m={0,alpha?4:7,dry?.85f:.4f};
        remixapi_MaterialDetailEXT d={0};
        wchar_t paths[3][24];
        preview.layer_gloss_supported=supported;
        bind_texture_details(&t,&m,&d,paths);
        assert((d.flags&31)==25 && m.alphaTestType==(alpha?4:7));
        assert((d.flags>>5)==(!supported||dry||empty?0:alpha?cutout[mode]:(unsigned)mode));
        if(empty) assert(!m.pNext);
        else assert(m.pNext==&d && d.textures[0]==paths[0] && d.repeat[0][1]==3);
    }
    return 0;
}
""")
    subprocess.run([compiler, "-std=c11", str(source), "-o", str(exe)], check=True)
    subprocess.run([str(exe)], check=True)


def test_base_specular_response(tmp_path):
    from harness import function
    compiler = shutil.which("clang")
    if not compiler:
        pytest.skip("clang required")
    provider = (ROOT / "port/linux/game/pathtrace_provider.c").read_text()
    code = r'''
#include <assert.h>
#include <math.h>
typedef const char *remixapi_Path;
typedef struct { int channel; float exponent,bias,scale; } Channel;
typedef struct { int sType; Channel roughness,metallic; } remixapi_MaterialPbrRemapEXT;
typedef struct { int alphaTestType; float roughnessConstant,metallicConstant;
    void *pNext; remixapi_Path roughnessTexture,metallicTexture; } remixapi_MaterialInfoOpaqueEXT;
struct preview_texture { struct {int gloss_mode;} detail; };
#define REMIXAPI_STRUCT_TYPE_MATERIAL_PBR_REMAP_EXT 17
''' + function(provider, "bind_base_specular") + r'''
int main(void) {
    for(int i=0;i<6;++i){
        struct preview_texture tex={{i==1?2:i==4?3:1}};
        remixapi_MaterialInfoOpaqueEXT m={i==2?4:7,i==3?.85f:.28f,i==4?0:.55f};
        remixapi_MaterialPbrRemapEXT r={0};
        if(i==5)m.pNext=&tex;
        bind_base_specular(&tex,&m,&r,"base");
        if(i==0||i==4){
            assert(m.pNext==&r && m.roughnessTexture && r.roughness.channel==3);
            assert(r.roughness.bias==.85f && r.roughness.exponent==1);
            assert(fabsf(r.roughness.bias+r.roughness.scale-.28f)<1e-5f);
            if(!i)assert(m.metallicTexture==m.roughnessTexture && r.metallic.channel==3 &&
                         r.metallic.scale==.55f && !r.metallic.bias);
            else assert(!m.metallicTexture);
        } else assert(!m.roughnessTexture && !m.metallicTexture && (i!=5 || m.pNext==&tex));
    }
}
'''
    source = tmp_path / "mask.c"
    binary = tmp_path / ("mask.exe" if os.name == "nt" else "mask")
    source.write_text(code)
    subprocess.run([compiler, "-std=c11", str(source), "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)


def test_trace_startup_lifetime(tmp_path):
    compiler = shutil.which("clang")
    if not compiler:
        pytest.skip("clang required")
    bg = (ROOT / "port/linux/src/d3d8_bgfx.inl").read_text()
    startup = bg[bg.index("static struct", bg.index("Keep expensive provider")):
                 bg.index("static void bg_pathtrace_release")]
    code = r'''
#include <assert.h>
#include <string.h>
#include <stdio.h>
#define SDLCALL
#define SDL_strlcpy(dst,src,n) snprintf(dst,n,"%s",src)
#define SDL_SetAtomicInt(p,n) (*(p)=(n))
#define SDL_GetAtomicInt(p) (*(p))
typedef int BOOL, SDL_AtomicInt, SDL_Thread;
static int launches, calls, joins, closes, status, fail_thread, success=1;
static int (*fn)(void *);
static void (*drain)(void);
static int atexit(void (*callback)(void)) { assert(!drain); drain=callback; return 0; }
static int bg_trace_open(const char *s) {
    assert(!strcmp(s,"remix.dll")); calls++; return success;
}
static void bg_trace_close(void) { assert(joins==launches); closes++; }
static SDL_Thread *SDL_CreateThread(int (*entry)(void *),const char *name,void *arg) {
    if(fail_thread) return NULL;
    assert(!fn); launches++; fn=entry; return &status;
}
static void complete(void) { status=fn(NULL); fn=NULL; }
static void SDL_WaitThread(SDL_Thread *thread,int *result) {
    if(fn) complete();
    joins++; *result=*thread;
}
''' + startup + r'''
int main(void) {
    char path[]="remix.dll";
    assert(bg_trace_startup(path,0)==bg_trace_pending);
    path[0]='X';
    assert(bg_trace_startup(path,0)==bg_trace_pending && !calls && !joins);
    complete();
    assert(bg_trace_startup(path,0)==bg_trace_ready && launches==1 && joins==1);
    path[0]='r'; success=0;
    assert(bg_trace_startup(path,0)==bg_trace_pending);
    complete();
    assert(bg_trace_startup(path,0)==bg_trace_failed && joins==2);
    success=1;
    assert(bg_trace_startup(path,1)==bg_trace_ready && calls==3);
    fail_thread=1;
    assert(bg_trace_startup(path,0)==bg_trace_ready && calls==4);
    fail_thread=0;
    assert(bg_trace_startup(path,0)==bg_trace_pending);
    drain(); drain();
    assert(calls==5 && joins==3 && closes==1 && !bg_trace_start.thread);
}
'''
    source = tmp_path / "startup.c"
    binary = tmp_path / ("startup.exe" if os.name == "nt" else "startup")
    source.write_text(code)
    subprocess.run([compiler, "-std=c11", str(source), "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)


def test_trace_composite_per_residency(tmp_path):
    from harness import function
    from test_hud_button_style import run_c

    provider = (ROOT / "port/linux/game/pathtrace_provider.c").read_text()
    bg = (ROOT / "port/linux/src/d3d8_bgfx.inl").read_text()
    submit = function(bg, "bg_pathtrace_composite")
    assert submit.index("bgfx_submit(") < submit.index("pathtrace_provider_report_composite(")
    assert submit.index("pathtrace_provider_report_composite(") < submit.index("if (!bg_pathtrace.shown)")
    run_c(tmp_path, r'''
#include <assert.h>
#include <stddef.h>
#define HALO_OPENREMIX_SDK
#define REMIXAPI_STRUCT_TYPE_MATERIAL_NORMAL_REPEAT_EXT
#define TRUE 1
#define FALSE 0
static int reports, releases;
#define platform_log(...) (++reports)
static void release(void *p) { assert(p); ++releases; }
struct preview_texture { void *handle, *shared_base, *material[2]; };
static struct {
    void *mesh;
    struct { void (*DestroyMesh)(void*), (*DestroyLight)(void*), (*DestroyMaterial)(void*), (*DestroyTexture)(void*); } api;
    struct { void *handle; } emitters[1], local_lights[1];
    struct preview_texture textures[2];
    unsigned int emitter_count, texture_count, local_light_count, baked_sections, fixture_sections;
    unsigned int generated_base_mips, fixture_triangles, bump_textures, specular_mask_textures;
    unsigned int texture_bytes, mipmapped_textures, texture_levels, layered_textures;
    unsigned int masked_materials, tinted_materials, composite_reported;
    float fixture_weight;
} preview;
''' + function(provider, "retire_bsp") + function(provider, "pathtrace_provider_report_composite") + r'''
int main(void) {
    preview.api.DestroyMesh = preview.api.DestroyTexture = release;
    preview.mesh = &preview;
    preview.textures[0].handle = preview.textures[1].handle = &preview;
    preview.textures[1].shared_base = preview.textures;
    preview.texture_count = 2;
    preview.masked_materials = preview.tinted_materials = preview.specular_mask_textures = 3;
    pathtrace_provider_report_composite(640,480,0);
    assert(!reports);
    pathtrace_provider_report_composite(640,480,7);
    pathtrace_provider_report_composite(640,480,8);
    assert(reports==1);
    retire_bsp();
    assert(releases==2 && !preview.masked_materials && !preview.tinted_materials && !preview.specular_mask_textures);
    pathtrace_provider_report_composite(640,480,2);
    assert(reports==1);
    preview.mesh = &preview;
    pathtrace_provider_report_composite(640,480,2);
    assert(reports==2);
    return 0;
}
''')


def test_trace_upload_plan(tmp_path):
    from harness import function, structure
    compiler = shutil.which("clang")
    if not compiler:
        pytest.skip("clang required")
    provider = (ROOT / "port/linux/game/pathtrace_provider.c").read_text()
    scene = (ROOT / "port/linux/game/pathtrace_scene.h").read_text()
    code = r"""
#include <assert.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#define TRUE 1
#define FALSE 0
#define NONE -1
#define NUMBEROF(a) (sizeof(a)/sizeof((a)[0]))
#define REMIXAPI_STRUCT_TYPE_MATERIAL_BAKED_IRRADIANCE_EXT 1
enum { maximum_preview_material_sections=4, maximum_preview_texture_side=1024, maximum_preview_texture_bytes=32*1024*1024 };
enum { REMIXAPI_STRUCT_TYPE_TEXTURE_INFO, REMIXAPI_FORMAT_B8G8R8A8_SRGB, REMIXAPI_STRUCT_TYPE_TEXTURE_GENERATE_MIPS_EXT };
typedef struct { int sType,generate; } remixapi_TextureInfoGenerateMipsEXT;
typedef struct {
    int sType,width,height,depth,mipLevels,format,dataSize;
    unsigned long long hash;
    void *data, *pNext;
} remixapi_TextureInfo;
#define status(success,context) (success)
#define terrain_relief(p,w,h,n) assert(0)
#define platform_log(...) ((void)0)
static int capture(remixapi_TextureInfo *info,int *handle) {
    assert(info->width==512 && info->height==1 && info->dataSize==2048 && info->mipLevels==1);
    assert(!info->pNext && *(unsigned int*)info->data==77);
    *handle=19;
    return 1;
}
typedef int remixapi_MeshInfoSurfaceTriangles;
struct bitmap_data { int width,height,mipmap_count; long pixels_size; unsigned char *base_address; };
static unsigned char data[4096 + 2048 + 1024];
static struct bitmap_data image={64,64,0,sizeof(data),data};
typedef unsigned int pixel32;
typedef unsigned char byte;
#define xbox_address(p) (p)
#define xbox_pointer(p) (p)
#define texture_cache_bitmap_load(b) 1
#define rasterizer_xbox_bitmap_get_max_mipmap_count(b) ((b)->mipmap_count)
#define bitmap_mipmap_get_width(b,n) ((b)->width >> (n))
#define bitmap_mipmap_get_height(b,n) 1
#define bitmap_mipmap_get_pixel_data_size(b,n) bitmap_mipmap_get_width(b,n)
static int bitmap_2d_read_color_row(struct bitmap_data *b,short y,pixel32 *pixels) {
    assert(b->height==1 && b->mipmap_count==0 && y==0);
    assert((b->width==1024 && b->base_address==data+6144 && b->pixels_size==1024) ||
           (b->width==512 && b->base_address==data+1024 && b->pixels_size==512));
    pixels[0]=b->base_address[0];
    return TRUE;
}
struct preview_texture_layers { int id; };
struct preview_texture {
    struct bitmap_data *bitmap;
    int width,height,detail_shader,detail,alpha_tested,mip,maximum_mip,group,page,native_level,terrain;
    void *mcc_resource;
    struct preview_texture_layers layers;
    float roughness,metallic;
    unsigned long long hash;
    const struct preview_texture *shared_base;
    int handle, generate_base_mips;
};
static struct {
    struct { int (*CreateTexture)(remixapi_TextureInfo *,int *); } api;
    unsigned texture_bytes,texture_levels,generated_base_mips,mipmapped_textures;
    struct preview_texture textures[2];
    unsigned texture_count,fixture_sections,fixture_triangles,mesh_generation;
    int baked_scene;
} preview;
#define emissive_radiosity(m) ((m)->shader==1)
#define bitmap_group_try_and_get_bitmap(g,i) (&image)
#define detail_shader(m,d) 0
#define MAX(a,b) ((a)>(b)?(a):(b))
#define MIN(a,b) ((a)<(b)?(a):(b))
#define dry_terrain(m) 0
#define native_material_finish(m,r,t) ((void)0)
""" + structure(scene, "pathtrace_material") + structure(provider, "preview_section") + structure(provider, "preview_mesh") + r"""
static unsigned find_texture(const struct pathtrace_material *m, struct preview_texture_layers *layers) {
    layers->id=1;
    return m->diffuse_bitmap;
}
""" + function(provider, "texture_level_texels") + function(provider, "texture_size") + function(
        provider, "base_bitmap_upload_size") + function(provider, "select_native_level") + function(
        provider, "plan_data_bitmap") + function(provider, "read_texture_pixels") + function(
        provider, "plan_texture") + function(provider, "upload_texture") + function(
        provider, "fit_base_images") + function(provider, "upload_planned_textures") + function(
        provider, "can_bind_chart") + r"""
int main(void) {
    struct preview_mesh mesh={0};
    struct pathtrace_material m={0};
    struct bitmap_data large={4096,1,2,sizeof(data),data};
    struct preview_texture reduced={0};
    pixel32 pixels[1024]={0};
    struct preview_texture plan={0};
    plan.bitmap=&large; plan.width=4096; plan.height=1;
    assert(!plan_data_bitmap(&plan,1,65536)); /* preserve baked page dimensions */
    assert(plan_data_bitmap(&plan,0,8188)==8188 && plan.native_level==2 && plan.width==1024);
    plan=(struct preview_texture){0};
    plan.bitmap=&large; plan.width=4096; plan.height=1; plan.mcc_resource=data;
    assert(plan_data_bitmap(&plan,0,8188)==8188 && plan.mip==2 && plan.maximum_mip==2);
    plan.mip=plan.maximum_mip=0;
    assert(!plan_data_bitmap(&plan,0,8187)); /* can't afford even the last authored level */
    data[6144]=123;
    reduced.width=4096; reduced.height=1; reduced.bitmap=&large;
    assert(select_native_level(&reduced,4096,FALSE)==4096 && reduced.native_level==2);
    assert(read_texture_pixels(&reduced,pixels) && pixels[0]==123);
    assert(large.width==4096 && large.mipmap_count==2 && large.base_address==data);
    --large.pixels_size;
    assert(!read_texture_pixels(&reduced,pixels));
    reduced.width=4096; reduced.native_level=0; large.mipmap_count=1;
    assert(!select_native_level(&reduced,4096,FALSE));
    struct bitmap_data base={1024,1,1,1536,data};
    /* Authored charts already take all but 3 KiB. The last base has no
       smaller mip. Its 1 KiB must be reserved before the 4 KiB upload. */
    struct bitmap_data fixed={256,1,0,256,data};
    preview.texture_count=2;
    preview.textures[0]=(struct preview_texture){.bitmap=&base,.width=1024,.height=1};
    preview.textures[1]=(struct preview_texture){.bitmap=&fixed,.width=256,.height=1};
    assert(fit_base_images(maximum_preview_texture_bytes, maximum_preview_texture_bytes)==maximum_preview_texture_bytes);
    assert(!preview.textures[0].native_level);
    assert(fit_base_images(maximum_preview_texture_bytes+2048, maximum_preview_texture_bytes)==maximum_preview_texture_bytes);
    assert(preview.textures[0].native_level==1 && preview.textures[0].width==512);
    assert(!preview.textures[1].native_level && base.width==1024 && fixed.width==256);
    assert(fit_base_images(maximum_preview_texture_bytes+1, maximum_preview_texture_bytes)==maximum_preview_texture_bytes+1);
    preview.texture_bytes=maximum_preview_texture_bytes-3071;
    assert(!upload_planned_textures()); /* no partial CreateTexture on an impossible plan */
    assert(!preview.textures[0].handle && !preview.textures[1].handle);
    preview.textures[0].native_level=0; preview.textures[0].width=1024;
    preview.textures[0].shared_base=&preview.textures[1];
    assert(fit_base_images(maximum_preview_texture_bytes+1, maximum_preview_texture_bytes)==maximum_preview_texture_bytes+1);
    preview.textures[0].shared_base=NULL; preview.textures[0].mcc_resource=data;
    assert(fit_base_images(maximum_preview_texture_bytes+1, maximum_preview_texture_bytes)==maximum_preview_texture_bytes+1);
    /* Base owners fit the hard cap but would crowd out a 2 MiB layer.
       Reduce the larger CE image first, then the MCC chain if necessary. */
    unsigned budget=maximum_preview_texture_bytes-2*1024*1024;
    preview.textures[0].mcc_resource=NULL;
    preview.textures[1].mcc_resource=data;
    preview.textures[1].maximum_mip=1;
    assert(fit_base_images(budget+2048,budget)==budget);
    assert(preview.textures[0].native_level==1 && !preview.textures[1].mip);
    assert(fit_base_images(budget+1024,budget)==budget);
    assert(preview.textures[1].mip==1 && texture_size(&preview.textures[1])==512);
    assert(fit_base_images(budget+1,budget)==budget+1);
    memset(preview.textures,0,sizeof(preview.textures));
    preview.texture_count=0;
    struct preview_texture fallback={.bitmap=&base,.width=1024,.height=1};
    preview.api.CreateTexture=capture;
    preview.texture_bytes=maximum_preview_texture_bytes-2048;
    data[1024]=77;
    upload_texture(&fallback);
    assert(fallback.handle==19 && fallback.native_level==1 && preview.mipmapped_textures==1);
    assert(preview.texture_bytes==maximum_preview_texture_bytes && base.width==1024);
    struct preview_texture alias={.shared_base=&fallback,.width=1024,.height=1};
    upload_texture(&alias);
    assert(alias.handle==19 && preview.texture_levels==1 && preview.texture_bytes==maximum_preview_texture_bytes);
    preview.baked_scene=1;
    assert(plan_texture(&mesh,&m) && !mesh.planned);
    m.opaque=1; m.shader=1; m.surface_count=7;
    assert(plan_texture(&mesh,&m));
    m.diffuse_bitmap=1;
    assert(plan_texture(&mesh,&m));
    assert(preview.textures[1].shared_base==preview.textures);
    m.diffuse_bitmap=0;
    assert(plan_texture(&mesh,&m) && mesh.sections[2].diffuse==0);
    assert(mesh.sections[1].material.diffuse_bitmap==1);
    m.diffuse_group=NONE; m.shader=2;
    assert(plan_texture(&mesh,&m) && can_bind_chart(&mesh.sections[3]));
    mesh.sections[3].material.alpha_tested=1;
    assert(!can_bind_chart(&mesh.sections[3]));
    mesh.sections[3].material.alpha_tested=0;
    mesh.sections[3].material.diffuse_group=7;
    assert(!can_bind_chart(&mesh.sections[3]));
    assert(!plan_texture(&mesh,&m) && mesh.planned==4);
    assert(mesh.scene_emits && preview.fixture_sections==3 && preview.fixture_triangles==21);
}
"""
    source = tmp_path / "plan.c"
    binary = tmp_path / ("plan.exe" if os.name == "nt" else "plan")
    source.write_text(code)
    subprocess.run([compiler, "-std=c11", str(source), "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)


def test_trace_native_material_budget(tmp_path):
    """A smaller authored layer must survive when the full image won't fit."""
    from harness import function
    compiler = shutil.which("clang")
    if not compiler:
        pytest.skip("clang required")
    provider = (ROOT / "port/linux/game/pathtrace_provider.c").read_text()
    code = r"""
#include <assert.h>
#include <stdio.h>
#define TRUE 1
#define FALSE 0
#define MAX(a,b) ((a)>(b)?(a):(b))
#define MIN(a,b) ((a)<(b)?(a):(b))
enum { maximum_preview_texture_side=1024 };
typedef unsigned int pixel32;
struct bitmap_data { unsigned width,height; short mipmap_count; };
struct preview_texture {
    struct bitmap_data *bitmap;
    unsigned width, height, mip, maximum_mip;
    short native_level;
    void *mcc_resource;
};
/* Compressed blocks retain at least four texels on the short axis. */
#define bitmap_mipmap_get_width(b,n) MAX((b)->width >> (n),4)
#define bitmap_mipmap_get_height(b,n) MAX((b)->height >> (n),4)
#define rasterizer_xbox_bitmap_get_max_mipmap_count(b) ((b)->mipmap_count)
""" + "".join(function(provider, name) for name in (
        "texture_level_texels", "texture_size", "base_bitmap_upload_size", "select_native_level",
        "plan_data_bitmap")) + r"""
int main(void) {
    struct bitmap_data layer={1024,4,1};
    struct preview_texture p={&layer,1024,4};
    /* 512x4 top plus 256x2 and 128x1 through 1x1. */
    unsigned bytes=plan_data_bitmap(&p,0,11260);
    printf("native layer %ux%u, level %d, bytes %u\n",p.width,p.height,p.native_level,bytes);
    fflush(stdout);
    assert(bytes==11260 && p.width==512 && p.height==4 && p.native_level==1);
    assert(!p.mip && !p.maximum_mip && texture_size(&p)==8192);
    assert(layer.width==1024 && layer.height==4 && layer.mipmap_count==1);
    p=(struct preview_texture){&layer,1024,4};
    assert(!plan_data_bitmap(&p,0,11259));
    p=(struct preview_texture){&layer,1024,4};
    assert(!plan_data_bitmap(&p,1,11260) && !p.native_level);
    p=(struct preview_texture){&layer,1024,4};
    assert(plan_data_bitmap(&p,1,16384)==16384 && !p.native_level);
    p=(struct preview_texture){&layer,1024,4};
    assert(plan_data_bitmap(&p,0,22524)==22524 && !p.native_level);
    p=(struct preview_texture){&layer,1024,4};
    assert(select_native_level(&p,8192,FALSE)==8192 && p.native_level==1);
    p=(struct preview_texture){&layer,1024,4};
    assert(!select_native_level(&p,8191,FALSE));
}
"""
    source = tmp_path / "layer.c"
    binary = tmp_path / ("layer.exe" if os.name == "nt" else "layer")
    source.write_text(code)
    subprocess.run([compiler, "-std=c11", str(source), "-o", str(binary)], check=True, timeout=15)
    subprocess.run([str(binary)], check=True, timeout=5)


def test_native_chart_bindings(tmp_path):
    from harness import function, structure
    from test_hud_button_style import run_c
    provider = (ROOT / "port/linux/game/pathtrace_provider.c").read_text()
    scene = (ROOT / "port/linux/game/pathtrace_scene.h").read_text()
    run_c(tmp_path, r"""
#include <assert.h>
#include <stddef.h>
#define NONE -1
#define TRUE 1
#define FALSE 0
struct structure_bsp { struct { long index; } lightmap_group; struct { long count; } lightmaps; };
struct bitmap_data { int width, height; };
static struct bitmap_data pages[] = {{256,256},{256,256}};
static struct { unsigned texture_count; } preview;
enum { maximum_preview_texture_side=1024, _preview_baked_chart=3, maximum_preview_texture_bytes=33554432 };
static struct bitmap_data *bitmap_group_try_and_get_bitmap(long group, short page) {
    return group == 1 && page >= 0 && page < 2 ? &pages[page] : NULL;
}
static int calls, failed;
static int upload_data_bitmap(struct bitmap_data *bitmap, int role, unsigned budget) {
    assert(role == _preview_baked_chart && budget == maximum_preview_texture_bytes);
    calls++;
    return failed ? NONE : (int)(bitmap-pages);
}
""" + structure(scene, "pathtrace_material") + structure(provider, "preview_section") +
          "\n".join(function(provider, name) for name in (
              "bsp_has_baked_lighting", "baked_chart", "can_bind_chart", "needs_chart", "plan_baked_chart")) + r"""
int main(void) {
    struct structure_bsp bsp = {{1},{2}};
    struct preview_section section = {0};
    struct pathtrace_material *m = &section.material;
    assert(bsp_has_baked_lighting(&bsp));
    bsp.lightmaps.count = 0;
    assert(!bsp_has_baked_lighting(&bsp));
    bsp.lightmaps.count = 2;
    bsp.lightmap_group.index = NONE;
    assert(!bsp_has_baked_lighting(&bsp));
    preview.texture_count = 1;
    m->lightmap_group = 1;
    m->lightmap_vertices = (const unsigned char *)"uv";
    assert(plan_baked_chart(&section));
    m->lightmap_bitmap = 1;
    assert(plan_baked_chart(&section) && calls == 2);
    failed = 1;
    assert(!plan_baked_chart(&section) && calls == 3);
    failed = 0;
    m->lightmap_bitmap = 2;
    assert(!plan_baked_chart(&section));
    m->lightmap_bitmap = 0;
    pages[0].height = 2048;
    assert(!plan_baked_chart(&section));
    pages[0].height = 256;
    section.diffuse = 1;
    assert(!plan_baked_chart(&section));
    m->diffuse_group = NONE;
    m->alpha_tested = 1;
    assert(!plan_baked_chart(&section));
    m->alpha_tested = 0;
    m->lightmap_vertices = NULL;
    assert(!plan_baked_chart(&section));
    m->lightmap_bitmap = NONE;
    assert(plan_baked_chart(&section) && calls == 3);
    return 0;
}
""")


def test_traced_lights_do_not_leak_or_submit_on_fallback(tmp_path):
    from harness import function
    from test_hud_button_style import run_c
    provider = (ROOT / "port/linux/game/pathtrace_provider.c").read_text()
    run_c(tmp_path, r"""
#include <stdint.h>
#include <string.h>
#include <assert.h>
#define NONE -1
#define TRUE 1
#define FALSE 0
#define NUMBEROF(a) (sizeof(a) / sizeof(*a))
#define MAX(a,b) ((a) > (b) ? (a) : (b))
#define MIN(a,b) ((a) < (b) ? (a) : (b))
#define PIN(x,a,b) MAX(a,MIN(x,b))
#define platform_log(...) ((void)0)
#define director_get_perspective(i) 0
#define player_control_get_unit_index(i) NONE
#define point_light_get_cone(...) 0
#define point_light_is_unit_flashlight(...) 0
#define traced_flashlight_pose(...) ((void)0)
#define status(v,msg) (v)
enum {maximum_preview_local_lights=2, _director_perspective_first_person=1,
      REMIXAPI_STRUCT_TYPE_LIGHT_INFO_SPHERE_EXT, REMIXAPI_STRUCT_TYPE_LIGHT_INFO};
typedef struct {float x,y,z;} remixapi_Float3D, real_point3d;
typedef struct {float i,j,k;} real_vector3d;
struct preview_local_light {
    void *handle;
    struct {
        int sType,shaping_hasvalue;
        float radius;
        remixapi_Float3D position;
        struct {remixapi_Float3D direction; float coneAngleDegrees,coneSoftness;} shaping_value;
    } sphere;
    remixapi_Float3D radiance;
    long source;
};
typedef struct {int sType; void *pNext; uint64_t hash; remixapi_Float3D radiance;} remixapi_LightInfo;
struct rasterizer_light_submit_parameters {
    real_point3d position;
    real_vector3d forward;
    int source_index;
    float radius;
    struct { float red,green,blue; } color;
};
static struct { int light_count; struct rasterizer_light_submit_parameters lights[1]; } rasterizer_lights;
static struct { int local_player_index; struct {int mirrored;} camera;} render;
static int handles[2],destroyed[2],next,draws;
static int create(remixapi_LightInfo *info, void **h) { *h=&handles[next]; return 1; }
static void destroy(void *h) { assert(h); destroyed[h==&handles[1]]++; }
static int draw(void *h) {assert(h==&handles[next]); ++draws; return 1;}
static struct {
    struct {int (*CreateLight)(remixapi_LightInfo*,void**); void (*DestroyLight)(void*); int (*DrawLightInstance)(void*);} api;
    struct preview_local_light local_lights[2];
    unsigned local_light_count;
} preview = {{create,destroy,draw}};
""" + function(provider, "prepare_local_lights") + function(provider, "submit_local_lights") + r"""
int main(void) {
    struct rasterizer_light_submit_parameters *light = rasterizer_lights.lights;
    rasterizer_lights.light_count = 1;
    light->radius = light->color.red = 1;
    prepare_local_lights();
    assert(!draws);
    assert(submit_local_lights() && draws == 1);
    prepare_local_lights();
    light->position.x = 1;
    prepare_local_lights();
    assert(!destroyed[0] && draws == 1);
    next = 1;
    light->position.x = 2;
    prepare_local_lights();
    assert(destroyed[0] == 1 && !destroyed[1]);
    assert(submit_local_lights() && draws == 2);
    rasterizer_lights.light_count = 0;
    prepare_local_lights();
    assert(destroyed[0] == 1 && destroyed[1] == 1);
    return 0;
}
""")


def test_mcc_bump_combiner(tmp_path):
    from harness import function
    compiler = shutil.which("clang")
    if not compiler:
        pytest.skip("clang required")
    source = (ROOT / "port/linux/src/nv2a_psh.c").read_text()
    prefix = source[source.index("enum\n"):source.index("/* ---------- texture stages */")]
    emit = function((ROOT / "port/linux/src/mcc_environment_shader_gl.c").read_text(),
                    "mcc_environment_shader_emit")
    code = r'''
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
typedef unsigned int DWORD;
typedef int BOOL;
#define FALSE 0
#define TRUE 1
enum { D3DRS_PSCOMBINERCOUNT, D3DRS_PSALPHAINPUTS0=8, D3DRS_PSRGBINPUTS0=16,
       D3DRS_PSALPHAOUTPUTS0=24, D3DRS_PSRGBOUTPUTS0=32 };
struct xgpu_text {char data[16000];};
static void xgpu_text_append(struct xgpu_text *t,const char *format,...) {
 va_list args;size_t n=strlen(t->data);va_start(args,format);
 vsnprintf(t->data+n,sizeof(t->data)-n,format,args);va_end(args);
}
''' + emit + prefix + r'''
#define CHECK(x) do {if (!(x)) {fprintf(stderr,"%d: %s\n",__LINE__,#x);return 1;}} while (0)
int main(void) {
 DWORD state[64]={0};struct xgpu_text legacy={{0}},mcc={{0}},other={{0}};
 state[D3DRS_PSRGBINPUTS0]=0x484B0A01;state[D3DRS_PSRGBOUTPUTS0]=0x2000;
 combiner_stage(&legacy,state,0,FALSE);combiner_stage(&mcc,state,0,TRUE);
 CHECK(strstr(legacy.data,"vec3 cAB = vec3(dot(cA, cB));"));
 CHECK(!strstr(legacy.data,"cB.z"));CHECK(strstr(mcc.data,"1.0 + dot(cA, cB) - cB.z"));
 CHECK(strstr(mcc.data,"vec3 cA = (2.0 * max(t0.rgb, 0.0) - 1.0)"));
 CHECK(strstr(mcc.data,"vec3 cB = (2.0 * max(t3.rgb, 0.0) - 1.0)"));
 CHECK(strstr(mcc.data,"float aAB = aA * aB;"));
 state[D3DRS_PSRGBINPUTS0]=0x484A0A01;
 legacy.data[0]=0;combiner_stage(&legacy,state,0,FALSE);combiner_stage(&other,state,0,TRUE);
 CHECK(!strcmp(legacy.data,other.data));
 state[D3DRS_PSRGBOUTPUTS0]=0;legacy.data[0]=other.data[0]=0;
 combiner_stage(&legacy,state,0,FALSE);combiner_stage(&other,state,0,TRUE);
 CHECK(!strcmp(legacy.data,other.data));
 return 0;
}
'''
    path = tmp_path / "shader.c"
    path.write_text(code)
    binary = tmp_path / ("shader.exe" if os.name == "nt" else "shader")
    target = ["--target=i686-pc-windows-msvc", "-fuse-ld=lld", "-D_CRT_SECURE_NO_WARNINGS"] if os.name == "nt" else []
    result = subprocess.run([compiler, *target, "-std=gnu89", str(path), "-o", str(binary)],
                            capture_output=True, text=True)
    assert result.returncode == 0, result.stderr
    result = subprocess.run([str(binary)], capture_output=True, text=True)
    assert result.returncode == 0, result.stderr


def test_terrain_mip_chain(tmp_path):
    from harness import function
    compiler = shutil.which("clang")
    if not compiler:
        pytest.skip("clang required")
    provider = (ROOT / "port/linux/game/pathtrace_provider.c").read_text()
    source, binary = tmp_path / "grain.c", tmp_path / "grain.exe"
    source.write_text(r'''
#include <assert.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
typedef uint32_t pixel32;
#define PIN(x,a,b) ((x)<(a)?(a):((x)>(b)?(b):(x)))
static size_t scratch;
static void *reserve(size_t n){scratch+=n;return malloc(n);}
#define malloc reserve
''' + function(provider, "terrain_relief") + r'''
static int light(pixel32 p){return ((p&255)+2*((p>>8)&255)+((p>>16)&255))/4;}
int main(void){
    static pixel32 original[1024*512+512*256+128], pixels[1024*512+512*256+128];
    unsigned n=sizeof pixels/sizeof *pixels;
    for(unsigned i=0;i<n;i++)original[i]=i*2654435761u;
    memcpy(pixels,original,sizeof pixels);
    terrain_relief(pixels,1024,512,2);
    assert(scratch==3072);
    unsigned offset=0;
    for(unsigned m=0;m<2;++m){
        unsigned w=1024>>m,h=512>>m,changed=0;
        for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
            unsigned i=offset+y*w+x;
            pixel32 expected=original[i];
            if(x&&x+1<w&&y&&y+1<h){
                int d=(4*light(expected)-light(original[i-1])-light(original[i+1])
                    -light(original[i-w])-light(original[i+w]))/10;
                d=PIN(d,-9,7);
                expected &= 0xff000000u;
                for(int c=0;c<24;c+=8){
                    int v=(int)((original[i]>>c)&255)+d;
                    expected|=(pixel32)PIN(v,0,255)<<c;
                }
            }
            assert(pixels[i]==expected);
            changed+=pixels[i]!=original[i];
        }
        assert(changed>0);
        offset+=w*h;
    }
    assert(!memcmp(pixels+offset,original+offset,128*sizeof(pixel32)));
    return 0;
}
''')
    subprocess.run([compiler, "-std=c11", str(source), "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True, timeout=5)
