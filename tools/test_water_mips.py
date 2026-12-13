"""Exercise native target selection and serial caching with distinguishable mip data."""
import os
from pathlib import Path
import shutil
import subprocess

import pytest
from harness import function


def test_sparse_water_targets(tmp_path):
    compiler = shutil.which("clang")
    if not compiler:
        pytest.skip("clang required")
    src = Path(__file__).resolve().parents[1] / "port/linux/src"
    gl = (src / "d3d8_gl.c").read_text()
    bg = (src / "d3d8_bgfx.inl").read_text()
    code = r'''
#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
typedef unsigned long DWORD, GLuint, GLint, GLsizei, BOOL;
#define FALSE 0
#define TRUE 1
#define MIP_COMPOSITE_LEVELS 16
#define BG_COMPOSITE_LEVELS 16
struct xgpu_texture_description { unsigned long width,height,levels; };
static int mask, serial[4], gpu[4], copies, fail;
static int offset(const struct xgpu_texture_description *d, int i) {
    assert(i < d->levels);
    return i;
}
#define xgpu_texture_level_offset offset
struct xgpu_render_target { unsigned width,height,gl_width,gl_height,texture,written; } gt[4];
static struct xgpu_render_target *xgpu_render_target_find(int i) {
    return mask & (1<<i) ? gt+i : NULL;
}
#define device_record_new(x) calloc(1,x)
#define glGenTextures(n,t) (*(t)=42)
#define glBindTexture(...)
#define glTexImage2D(...)
#define xgpu_gl_state_invalidate()
#define render_target_resolve(x)
#define GL_TEXTURE_BASE_LEVEL 0
#define GL_TEXTURE_MAX_LEVEL 1
static int bounds[2];
#define glTexParameteri(t,k,v) (bounds[k]=(v))
#define glCopyImageSubData(s,t,a,b,c,d,e,f,l,...) (gpu[l]=serial[s],copies++)
static void generate(void) {
    for(int i=bounds[0]+1;i<=bounds[1];i++) gpu[i]=gpu[i-1];
}
#define glGenerateMipmap(t) generate()
''' + gl[gl.index("struct mip_composite\n"):gl.index("static struct mip_composite *mip_composites;")] + '''
static struct mip_composite *mip_composites;
''' + function(gl, "mip_composite_get") + r'''
typedef struct { int idx; } bgfx_texture_handle_t, bgfx_frame_buffer_handle_t;
struct bg_target { unsigned width,height,pixel_width,pixel_height,written; bgfx_texture_handle_t texture; } bt[4];
static struct bg_target *bg_target_find(int i) {return mask & (1<<i) ? bt+i : NULL;}
#define BGFX_INVALID_HANDLE {-1}
#define BGFX_HANDLE_IS_VALID(h) ((h).idx>=0)
#define bgfx_create_texture_2d(...) ((bgfx_texture_handle_t){42})
static struct {struct bg_composite *composites; unsigned frame;} bg;
''' + bg[bg.index("struct bg_composite\n"):bg.index("\n};", bg.index("struct bg_composite\n"))+3] + r'''
#define bg_composite_level_framebuffer(c,i) (i)
#define bg_composite_scratch(c,i,h) ((c)->scratch[i]=(h))
static int bg_composite_copy(int i,int w,int h,bgfx_texture_handle_t t,void *rect) {
    copies++;
    gpu[i]=serial[t.idx];
    return !fail;
}
''' + function(bg, "bg_composite_find") + "\n" + function(bg, "bg_composite_fill") + r'''
static void draw(int backend, int levels) {
    struct xgpu_texture_description d={8,8,levels};
    copies=0;
    for(int i=0;i<4;i++){
        unsigned w=8>>i;
        gt[i]=(struct xgpu_render_target){w,w,w,w,i,serial[i]};
        bt[i]=(struct bg_target){w,w,w,w,serial[i],{i}};
    }
    if (backend) bg_composite_fill(&d,0,bt);
    else {
        mip_composite_get(&d,0,gt);
        assert(bounds[0]==0 && bounds[1]==levels-1);
    }
    if (!fail) {
        for(int i=0,last=0;i<(backend?4:levels);i++){
            if(i<levels && (mask & (1<<i))) last=i;
            assert(gpu[i]==serial[last]);
        }
    }
}
int main(void) {
    for(int b=0;b<2;b++){
        for(int i=0;i<4;i++) serial[i]=10+i;
        mask=15; draw(b,4); assert(copies==4);
        draw(b,4); assert(!copies);
        serial[2]++; draw(b,4); assert(copies==1);
        for(int pass=0;pass<2;pass++)
            for(mask=1;mask<16;mask+=2) {
                draw(b,4); draw(b,4); assert(!copies);
                for(int i=0;i<4;i++){serial[i]++; draw(b,4);}
            }
        mask=15; draw(b,4);
        if(b){
            draw(b,2); draw(b,4);
            fail=1;serial[1]++;draw(b,4);
            fail=0;draw(b,4);assert(copies==4);
        }
    }
}
'''
    path = tmp_path / "water.c"
    path.write_text(code)
    binary = tmp_path / ("water.exe" if os.name == "nt" else "water")
    subprocess.run([compiler, "-std=c11", str(path), "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)
