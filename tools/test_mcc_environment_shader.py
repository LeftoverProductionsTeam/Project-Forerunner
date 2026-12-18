"""Exercise the real combiner generator, including its untouched legacy path."""
from pathlib import Path
import os
import shutil
import subprocess

import pytest

ROOT = Path(__file__).resolve().parents[1]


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
static struct { unsigned detail_bitmap_count; struct preview_detail_bitmap detail_bitmaps[3]; } preview;
''' + detail + "\n" + function(shaders, "shader_environment_get_detail") + function(provider, "find_data_bitmap") + r'''
int main(void) {
    struct shader s={0};
    struct shader_environment_detail d={0};
    struct bitmap_data page={0},other={0};
    s.base.type=_shader_type_environment;
    s.environment.diffuse.primary.index=s.environment.diffuse.secondary.index=s.environment.diffuse.micro.index=NONE;
    s.environment.diffuse.bump_map.index=7;
    s.environment.diffuse.bump_scale=2;
    s.environment.flags=2;
    assert(!shader_environment_get_detail(&s,&d) && d.bump_group==NONE);
    s.environment.diffuse.primary.index=3;
    assert(shader_environment_get_detail(&s,&d) && d.groups[0]==3 && d.bump_group==NONE);
    s.environment.flags=8;
    assert(shader_environment_get_detail(&s,&d) && d.bump_group==7 && d.bump_repeat.i==2);
    preview.detail_bitmaps[0]=(struct preview_detail_bitmap){&page,_preview_color_detail};
    preview.detail_bitmaps[1]=(struct preview_detail_bitmap){&page,_preview_normal};
    preview.detail_bitmap_count=2;
    assert(find_data_bitmap(&page,_preview_baked_chart)==2);
    preview.detail_bitmaps[2]=(struct preview_detail_bitmap){&page,_preview_baked_chart};
    preview.detail_bitmap_count=3;
    assert(find_data_bitmap(&page,_preview_color_detail)==0);
    assert(find_data_bitmap(&page,_preview_normal)==1);
    assert(find_data_bitmap(&page,_preview_baked_chart)==2);
    assert(find_data_bitmap(&other,_preview_baked_chart)==3);
}
'''
    source = tmp_path / "roles.c"
    binary = tmp_path / ("roles.exe" if os.name == "nt" else "roles")
    source.write_text(code)
    subprocess.run([compiler, "-std=c11", str(source), "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)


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
#define TRUE 1
#define FALSE 0
#define NONE -1
#define NUMBEROF(a) (sizeof(a)/sizeof((a)[0]))
#define REMIXAPI_STRUCT_TYPE_MATERIAL_BAKED_IRRADIANCE_EXT 1
enum { maximum_preview_material_sections=4, maximum_preview_texture_side=1024 };
typedef int remixapi_MeshInfoSurfaceTriangles;
struct bitmap_data { int width,height; } image={64,64};
struct preview_texture_layers { int id; };
struct preview_texture {
    struct bitmap_data *bitmap;
    int width,height,detail_shader,detail,alpha_tested,mip,maximum_mip,group,page;
    struct preview_texture_layers layers;
    float roughness,metallic;
    unsigned long long hash;
    struct preview_texture *shared_base;
};
static struct {
    struct preview_texture textures[2];
    unsigned texture_count,fixture_sections,fixture_triangles,mesh_generation;
    int baked_scene;
} preview;
#define emissive_radiosity(m) ((m)->shader==1)
#define bitmap_group_try_and_get_bitmap(g,i) (&image)
#define detail_shader(m,d) 0
#define native_material_finish(m,r,t) ((void)0)
""" + structure(scene, "pathtrace_material") + structure(provider, "preview_section") + structure(provider, "preview_mesh") + r"""
static unsigned find_texture(const struct pathtrace_material *m, struct preview_texture_layers *layers) {
    layers->id=1;
    return m->diffuse_bitmap;
}
""" + function(provider, "plan_texture") + function(provider, "can_bind_chart") + r"""
int main(void) {
    struct preview_mesh mesh={0};
    struct pathtrace_material m={0};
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
