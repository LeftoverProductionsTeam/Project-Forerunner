#include "harness.h"
#include <stdint.h>
#include <stdbool.h>
#define HALO_OPENXR
#define HALO_BGFX
#define HALO_GL_ES
typedef int BOOL, bgfx_texture_format_t;
typedef unsigned long DWORD;
typedef struct {unsigned short idx;} bgfx_texture_handle_t;
typedef bgfx_texture_handle_t bgfx_frame_buffer_handle_t;
typedef bgfx_texture_handle_t bgfx_program_handle_t;
#define BGFX_INVALID_HANDLE {UINT16_MAX}
#define BGFX_HANDLE_IS_VALID(h) ((h).idx!=UINT16_MAX)
enum {BGFX_TEXTURE_FORMAT_BGRA8=0,BGFX_TEXTURE_FORMAT_RGBA8=1, BGFX_TEXTURE_FORMAT_RGBA16F=3,
 BGFX_CAPS_FORMAT_TEXTURE_FRAMEBUFFER_MSAA_X2=2,BGFX_CAPS_FORMAT_TEXTURE_FRAMEBUFFER_MSAA_X4=4,
 BGFX_CAPS_FORMAT_TEXTURE_FRAMEBUFFER_MSAA_X8=8,BGFX_CAPS_FORMAT_TEXTURE_FRAMEBUFFER_MSAA_X16=16,
 BGFX_TEXTURE_RT=32,BGFX_TEXTURE_SRGB=64,BGFX_TEXTURE_RT_MSAA_X2=128,BGFX_TEXTURE_RT_MSAA_X4=256,
 BGFX_TEXTURE_RT_MSAA_X8=512,BGFX_TEXTURE_RT_WRITE_ONLY=1024,BGFX_SAMPLER_U_CLAMP=2048,BGFX_SAMPLER_V_CLAMP=4096,
 BGFX_VIEW_MODE_SEQUENTIAL=0,BGFX_CLEAR_NONE=0,BGFX_CLEAR_COLOR=1,BGFX_STATE_WRITE_RGB=1,
 BGFX_STATE_WRITE_A=2,BGFX_STATE_PT_TRISTRIP=4,BGFX_DISCARD_ALL=0};
#define SCREEN_HEIGHT 480
#define SECONDARY_TARGET_WIDTH 320
#define SECONDARY_TARGET_HEIGHT 240
enum {_render_target_secondary};
typedef struct {DWORD Data;unsigned long width,height;BOOL depth;} D3DSurface;
typedef struct {unsigned int formats[4];} bgfx_caps_t;
struct platform_input_state {int menus;};
#include "types.inc"
#include "state.inc"
static struct {
 int window_width,window_height;
 BOOL ready,view_used,hdr_failed;int depth_format;unsigned short view,view_rect[4];
 bgfx_texture_handle_t full_quad,samplers[4];bgfx_program_handle_t copy;
 bgfx_frame_buffer_handle_t framebuffer,view_framebuffer;
 struct bg_framebuffer *framebuffers;struct bg_target *targets[BG_TARGET_BUCKETS];
} bg;
static struct {D3DSurface back_buffer;} device;
static struct {BOOL active;} hdr;
static float screen_scale[2]={2,2};
static int bg_vulkan=TRUE,mode=_anti_aliasing_msaa,anti_aliasing_value;
static struct {int samples;} anti_aliasing_values[]={{8}};
static bgfx_caps_t caps;
static struct vr_openxr_image images[2]={{1001,1280,1440,1},{1002,1280,1440,1}};
static int acquired[2],release_count,owned_created,owned_freed,framebuffers_freed,imported_count;
#define HALO_GUIDE 1
static int guide_capture;
static int menu,fail_allocation,fail_framebuffer,fail_submission;
static int copies,layer=-1,queue_finished,events,copy_event,queue_event,end_event;
static unsigned short next_texture=10,next_framebuffer=200,source_texture,destination_framebuffer;
static struct {int external,samples;unsigned long width,height;} textures[128];
static struct {unsigned short color,depth;} framebuffers[256];
static int anti_aliasing(void){return mode;}
static int bg_active(void){return bg.ready;}
static const bgfx_caps_t *bgfx_get_caps(void){return &caps;}
static void platform_log(const char *text,...){(void)text;}
static void bg_log_once(const char *text){(void)text;}
static int halo_screen_width(void){return 640;}
static int dimension_reads;
static void surface_dimensions(const D3DSurface *s,unsigned long *w,unsigned long *h,BOOL *depth){dimension_reads++;*w=s->width;*h=s->height;*depth=s->depth;}
static BOOL surface_is_shadow_map(const D3DSurface *s){(void)s;return FALSE;}
static void render_target_scale(int target,float scale[2]){(void)target;scale[0]=scale[1]=2;}
static int halo_shadow_map_scale(void){return 1;}
static bgfx_texture_handle_t bgfx_create_texture_2d(uint16_t w,uint16_t h,bool mips,uint16_t layers,
 bgfx_texture_format_t format,uint64_t flags,const void *memory,uint64_t external)
{
 unsigned short index=next_texture++;(void)format;(void)memory;CHECK(!mips&&layers==1,"wrong eye texture layout");
 CHECK(index<128,"fixture texture table full");
 if(external)imported_count++;else if(!((flags&BGFX_TEXTURE_RT_WRITE_ONLY)!=0))owned_created++;
 if(!external && fail_allocation)return (bgfx_texture_handle_t)BGFX_INVALID_HANDLE;
 textures[index].external=external!=0;textures[index].width=w;textures[index].height=h;
 textures[index].samples=flags&BGFX_TEXTURE_RT_MSAA_X8?8:flags&BGFX_TEXTURE_RT_MSAA_X4?4:flags&BGFX_TEXTURE_RT_MSAA_X2?2:0;
 return (bgfx_texture_handle_t){index};
}
static void bgfx_destroy_texture(bgfx_texture_handle_t h){CHECK(!textures[h.idx].external,"freed runtime image");owned_freed++;}
static bgfx_frame_buffer_handle_t bgfx_create_frame_buffer_from_handles(uint8_t count,const bgfx_texture_handle_t *h,bool destroy)
{
 unsigned short index=next_framebuffer++;CHECK(count>0&&count<=2&&!destroy,"wrong framebuffer ownership");
 CHECK(index<256,"fixture framebuffer table full");
 if(fail_framebuffer&&!textures[h[0].idx].external&&textures[h[0].idx].samples)return (bgfx_frame_buffer_handle_t)BGFX_INVALID_HANDLE;
 framebuffers[index].color=h[0].idx;framebuffers[index].depth=count==2?h[1].idx:UINT16_MAX;
 return (bgfx_frame_buffer_handle_t){index};
}
static void bgfx_destroy_frame_buffer(bgfx_frame_buffer_handle_t h){CHECK(BGFX_HANDLE_IS_VALID(h),"invalid framebuffer destroy");framebuffers_freed++;}
static void bgfx_set_view_mode(unsigned short view,int seq){(void)view;CHECK(seq==BGFX_VIEW_MODE_SEQUENTIAL,"unordered eyes");}
static void bgfx_set_view_clear(unsigned short view,int clear,int color,float depth,int stencil){(void)view;(void)clear;(void)color;(void)depth;(void)stencil;}
static void bgfx_set_view_frame_buffer(unsigned short view,bgfx_frame_buffer_handle_t h){(void)view;destination_framebuffer=h.idx;}
static void bgfx_set_view_rect(unsigned short view,unsigned short x,unsigned short y,uint16_t w,uint16_t h,float z0,float z1){(void)view;(void)x;(void)y;(void)w;(void)h;(void)z0;(void)z1;}
static void bgfx_set_scissor(unsigned short x,unsigned short y,unsigned short w,unsigned short h){(void)x;(void)y;(void)w;(void)h;}
static void bgfx_set_vertex_buffer(int stream,bgfx_texture_handle_t h,int first,int count){(void)stream;(void)first;CHECK(h.idx==bg.full_quad.idx&&count==4,"resolve used new geometry");}
static void bgfx_set_texture(int stage,bgfx_texture_handle_t sampler,bgfx_texture_handle_t h,uint64_t flags){(void)stage;(void)sampler;(void)flags;source_texture=h.idx;}
static void bgfx_set_state(uint64_t state,int rgba){(void)state;(void)rgba;}
static void bgfx_touch(unsigned short view){(void)view;}
static void bgfx_submit(unsigned short view,bgfx_program_handle_t program,int depth,int discard)
{
 unsigned short to=framebuffers[destination_framebuffer].color;(void)view;(void)depth;(void)discard;
 CHECK(program.idx==bg.copy.idx,"wrong resolve program");
 if (BGFX_HANDLE_IS_VALID(bg_openxr.scope_texture) && source_texture==bg_openxr.scope_texture.idx) {
  CHECK(to==bg_openxr.draw_target->texture.idx && to!=source_texture,"scope copy missed eye target");
  copies++;return;
 }
 CHECK(textures[to].external,"resolve did not reach runtime image");
 CHECK(!textures[source_texture].external&&textures[source_texture].samples>=2,"runtime image was rendered multisampled/read back");
 CHECK(to!=source_texture,"resolve feedback");copies++;copy_event=++events;
}
static int vr_openxr_frame_begin(struct vr_openxr_frame *frame){frame->should_render=1;return 1;}
static BOOL platform_menus_active(void){return menu;}
static int vr_openxr_eye_acquire(int eye,struct vr_openxr_image *image){CHECK(!acquired[eye],"eye acquired twice");acquired[eye]=1;*image=images[eye];return 1;}
static int bgfx_vk_openxr_finish_frame(void){queue_finished=1;queue_event=++events;return !fail_submission;}
static void vr_openxr_eye_release(int eye){CHECK(queue_finished,"image released before queue submission");if(acquired[eye]){acquired[eye]=0;release_count++;}++events;}
static void vr_openxr_frame_end(enum vr_openxr_layer value,float aspect){(void)aspect;CHECK(!acquired[0]&&!acquired[1],"frame ended holding image");layer=value;end_event=++events;}
static struct bg_target *mirror_source;
static const char *mirror_eye="right";
static const char *config_string(const char *key){(void)key;return mirror_eye;}
static BOOL bg_blit_to(unsigned short view,int box[4],struct bg_target *target,
 bgfx_frame_buffer_handle_t buffer,unsigned long width,unsigned long height){
 (void)view;(void)box;(void)buffer;(void)width;(void)height;
 mirror_source=target;return TRUE;
}
#include "under_test.inc"
static void start(void){struct vr_openxr_frame frame;queue_finished=0;CHECK(xgpu_openxr_frame_begin(&frame,0),"frame did not start");}
static void eyes(void){for(int eye=0;eye<2;eye++){CHECK(xgpu_openxr_eye_begin(eye),"eye begin failed");xgpu_openxr_eye_end();}}
static int cached_texture(unsigned short index){for(struct bg_framebuffer *f=bg.framebuffers;f;f=f->next)if(f->color==index||f->depth==index)return 1;return 0;}

typedef int SRWLOCK, XrSession, XrAction, XrPath, XrResult;
typedef int64_t XrDuration;
typedef struct { int type; XrAction action; XrPath subactionPath; } XrHapticActionInfo;
typedef struct { int type; float frequency, amplitude; XrDuration duration; } XrHapticVibration;
typedef struct { int type; } XrHapticBaseHeader;
enum { XR_TYPE_HAPTIC_ACTION_INFO, XR_TYPE_HAPTIC_VIBRATION, XR_SUCCESS=0,
 XR_FREQUENCY_UNSPECIFIED=0, _action_haptic=0 };
#define SRWLOCK_INIT 0
static struct { XrSession session; XrAction actions[1]; XrPath hands[2]; int unavailable; } vr;
static double strength_setting=1.0;
static double config_real(const char *key){CHECK(!strcmp(key,"vr.haptics"),"wrong setting");return strength_setting;}
static int haptic_lock_depth, haptic_pulses, haptic_stops;
static void AcquireSRWLockExclusive(SRWLOCK *lock)
{
 CHECK(!*lock && !haptic_lock_depth,"haptics entered the lock twice");
 *lock=1;haptic_lock_depth=1;
}
static void ReleaseSRWLockExclusive(SRWLOCK *lock)
{
 CHECK(*lock && haptic_lock_depth,"haptics unlocked outside its lock");
 haptic_lock_depth=0;*lock=0;
}
static XrResult xrApplyHapticFeedback(XrSession session, const XrHapticActionInfo *info,
 const XrHapticBaseHeader *base)
{
 const XrHapticVibration *pulse=(const XrHapticVibration *)base;
 CHECK(haptic_lock_depth && session==5 && info->action==6 && info->subactionPath==8,
  "haptic pulse used a closed or wrong binding");
 CHECK(pulse->amplitude==strength_setting && pulse->duration==1000000000,"haptic clamp changed");
 haptic_pulses++;
 return XR_SUCCESS;
}
static XrResult xrStopHapticFeedback(XrSession session, const XrHapticActionInfo *info)
{
 CHECK(haptic_lock_depth && session==5 && info->action==6 && info->subactionPath==8,
  "haptic stop used a closed or wrong binding");
 haptic_stops++;
 return XR_SUCCESS;
}
static unsigned long long GetTickCount64(void){return 100;}
#include <math.h>
typedef struct {float angleLeft,angleRight,angleUp,angleDown;} XrFovf;
typedef struct {XrFovf fov;struct {struct {float x,y,z;} position;} pose;} XrView;
typedef struct {struct {float x,y,z,w;} orientation;struct {float x,y,z;} position;} PanelPose;
typedef struct {int space,eyeVisibility,subImage;PanelPose pose;struct {float width,height;} size;} XrCompositionLayerQuad;
typedef struct {int space,eyeVisibility,subImage;PanelPose pose;float radius,centralAngle,aspectRatio;} XrCompositionLayerCylinderKHR;
#include "haptics.inc"

static void verify_haptic_lifetime(void)
{
 vr_openxr_haptic(1,2.f,2.f);
 CHECK(!haptic_pulses,"unpublished session accepted a haptic pulse");
 vr.session=5;vr.actions[0]=6;vr.hands[0]=7;vr.hands[1]=8;
 strength_setting=0;
 haptics_set_session(1);
 vr_openxr_haptic(1,2.f,2.f);
 CHECK(!haptic_pulses,"disabled vibration produced feedback");
 strength_setting=.5;
 haptics_set_session(1);
 vr_openxr_haptic(1,2.f,2.f);
 vr_openxr_haptic(1,.3f,.025f);
 CHECK(haptic_pulses==1,"short grip cue interrupted a stronger event");
 vr_openxr_motor(1,0.f,.1f);
 vr_openxr_motor(1,.2f,.1f);
 CHECK(!haptic_stops && haptic_pulses==1,"motor refresh interrupted event pulse");
 vr_openxr_haptic(1,0.f,1.f);
 CHECK(haptic_pulses==1 && haptic_stops==1,"explicit release lost the stop");
 vr_openxr_haptic(1,2.f,2.f);
 strength_setting=0;haptics_set_session(1);
 CHECK(haptic_stops==2,"disabling vibration left a pulse active");
 strength_setting=.5;haptics_set_session(1);vr_openxr_haptic(1,2.f,2.f);
 openxr_session_unavailable();
 CHECK(vr.unavailable && haptic_stops==3,"runtime loss left a pulse active");
 vr_openxr_haptic(1,2.f,2.f);
 haptics_set_session(0);
 CHECK(haptic_pulses==3 && haptic_stops==3,"inactive session allowed a pulse or repeated its stop");
}

int main(int argc,char **argv)
{
 if (argc>1 && !strcmp(argv[1],"menu-fit")) {
  XrView views[2]={{{-.95f,.85f,.8f,-.9f}},{{-.7f,.96f,.91f,-.75f}}};
  for(int i=1;i<=3;i++){
   XrCompositionLayerQuad flat={0};XrCompositionLayerCylinderKHR curve={0};
   flat.space=5;flat.eyeVisibility=3;flat.subImage=27;flat.pose.position.z=-(float)i;
   flat.size.width=openxr_panel_width(2.f,(float)i,1.78f,views,0);flat.size.height=flat.size.width/1.78f;
   openxr_curve_menu(&flat,&curve);
   float u,v;
   int armed=0;
   CHECK(!openxr_menu_motion(.001f,-.002f,1.78f)&&openxr_menu_motion(-.003f,0,1.78f)&&
    openxr_menu_motion(0,.005f,1.78f),"menu jitter or intentional motion misclassified");
   CHECK(!openxr_menu_press(1,&armed)&&!openxr_menu_press(0,&armed)&&openxr_menu_press(.9f,&armed)&&
    !openxr_menu_press(.6f,&armed)&&!openxr_menu_press(1,&armed),"held trigger clicked a menu");
   for(int curved=0;curved<=1;curved++){
    float angle=curved?curve.centralAngle:0;
    float x=curved?i*sinf(angle*.25f):flat.size.width*.25f;
    float y=curved?i*angle/curve.aspectRatio*.25f:flat.size.height*.25f;
    float z=curved?-i*cosf(angle*.25f):-i;
    CHECK(openxr_menu_hit(.1f,-.1f,-.2f,x-.1f,y+.1f,z+.2f,flat.size.width,flat.size.height,i,angle,&u,&v)&&
     fabsf(u-.75f)<.0001f&&fabsf(v-.25f)<.0001f,"offset controller missed menu target");
    CHECK(!openxr_menu_hit(0,0,0,0,0,1,2,1,i,angle,&u,&v)&&
     !openxr_menu_hit(0,0,0,2,0,-1,2,1,i,angle,&u,&v)&&
     !openxr_menu_hit(0,0,0,0,2,-1,2,1,i,angle,&u,&v)&&
     !openxr_menu_hit(0,0,-4,0,0,-1,2,1,i,angle,&u,&v),"off-panel click");
   }
   CHECK(curve.space==5&&curve.eyeVisibility==3&&curve.subImage==27,"curved panel lost the menu image");
   CHECK(curve.radius==i&&curve.pose.orientation.w==1.f&&curve.pose.position.z==0.f,"wrong cylinder centre");
   CHECK(fabsf(curve.aspectRatio-1.78f)<.0001f&&
    fabsf(2.f*curve.radius*tanf(curve.centralAngle*.5f)-flat.size.width)<.0001f,"menu shape changed visible width or aspect");
  }
  CHECK(openxr_panel_width(1.5f,1.5f,1.78f,views,0)==1.5f,"ordinary menu size changed");
  float w=openxr_panel_width(2.f,1.f,.6f,views,1),theta=atanf(w*.5f);
  CHECK(w>0.f&&theta/(.6f*cosf(theta))<=.8f*tanf(.75f)+.00001f,"curved menu corner outside vertical margin");
  CHECK(openxr_panel_width(1.5f,1.5f,1.78f,views,1)==1.5f,"ordinary curved panel shrank");
  CHECK(fabsf(openxr_panel_width(2.f,1.f,1.78f,views,0)-1.6f*tanf(.7f))<.0001f,"near panel clipped in narrower eye");
  CHECK(fabsf(openxr_panel_width(2.f,1.f,.6f,views,0)-.96f*tanf(.75f))<.0001f,"tall menu clipped vertically");
  for(int axis=0;axis<2;axis++){
   views[0].pose.position.x=axis?0:-.036f;views[1].pose.position.x=axis?0:.036f;
   views[0].pose.position.y=axis?-.036f:0;views[1].pose.position.y=axis?.036f:0;
   for(int bend=0;bend<2;bend++){
    float width=openxr_panel_width(2.f,1.f,1.78f,views,bend);
    float depth=bend?cosf(atanf(.5f*width)):1.f;
    CHECK(width>1.2f&&width*.5f+.036f/depth<=.8f*tanf(.7f)+.00001f,"near panel violated binocular margin");
    CHECK(openxr_panel_width(1.5f,1.5f,1.78f,views,bend)==1.5f,"ordinary panel shrank with IPD");
   }
  }
  return 0;
 }
 if (argc>1 && !strcmp(argv[1],"haptics")) {verify_haptic_lifetime();return 0;}

 const char *case_name=argc>1?argv[1]:"";
 bg.ready=TRUE;bg.depth_format=2;bg.copy.idx=3;bg.full_quad.idx=1;bg.framebuffer=(bgfx_frame_buffer_handle_t)BGFX_INVALID_HANDLE;
 bg.view_framebuffer=(bgfx_frame_buffer_handle_t)BGFX_INVALID_HANDLE;
 device.back_buffer=(D3DSurface){1,640,480,FALSE};caps.formats[0]=caps.formats[1]=caps.formats[2]=2|4;
 if(!strcmp(case_name,"scope")||!strcmp(case_name,"scope-direct")) {
  if(!strcmp(case_name,"scope-direct"))mode=_anti_aliasing_off;
  float rect[4]={.3f,.3f,.4f,.4f};
  start();xgpu_openxr_scope_capture();
  CHECK(BGFX_HANDLE_IS_VALID(bg_openxr.scope_texture),"missing zoom target");
  for (int eye=0;eye<2;eye++){
   CHECK(xgpu_openxr_eye_begin(eye),"scope eye failed");
   xgpu_openxr_scope_draw(rect);xgpu_openxr_eye_end();
  }
  CHECK(copies==(mode==_anti_aliasing_msaa?4:2),"scope copy or MSAA resolve skipped");
  bg_openxr_frame_submitted();start();
  CHECK(!BGFX_HANDLE_IS_VALID(bg_openxr.scope_texture),"stale scope image");
  eyes();bg_openxr_frame_submitted();
 } else CASE("pipeline") {
  D3DSurface depth={2,640,480,TRUE},secondary={3,320,240,FALSE};start();
  for(int eye=0;eye<2;eye++){
   CHECK(xgpu_openxr_eye_begin(eye),"eye failed");CHECK(bg_openxr.draw_target==&bg_openxr.msaa[eye]&&bg_openxr.draw_target->samples==4,"requested samples ignored");
   CHECK(bg_target_get(&device.back_buffer)==bg_openxr.draw_target,"draws bypassed MSAA target");
   CHECK(bg_target_find(device.back_buffer.Data)==bg_openxr.draw_target,"material reads bypassed the active MSAA target");
   struct bg_target *z=bg_target_get(&depth),*color=bg_target_get(&secondary);
   CHECK(z&&color&&z->samples==4&&color->samples==4&&z->pixel_height==images[eye].height,"depth/intermediate samples or pixels disagree");
   CHECK(BGFX_HANDLE_IS_VALID(bg_framebuffer_get(bg_openxr.draw_target,z)),"mixed attachment failed");
   xgpu_openxr_eye_end();CHECK(bg_openxr.rendered[eye]&&!bg_openxr.draw_target,"eye not resolved/cleared");
  }
  bg_openxr_frame_submitted();CHECK(copies==2&&layer==_vr_layer_stereo&&release_count==2,"stereo handoff incomplete");
  CHECK(copy_event<queue_event&&queue_event<end_event,"resolve/submission/release ordering wrong");
 } else CASE("formats") {
  caps.formats[0]=2|4;caps.formats[1]=2|4|8;caps.formats[2]=2|4|8;images[0].bgra=0;
  start();CHECK(xgpu_openxr_eye_begin(0)&&bg_openxr.draw_target->samples==4,"RGBA8 ignored intermediate caps");xgpu_openxr_eye_end();
  caps.formats[0]=0;CHECK(xgpu_openxr_eye_begin(1)&&!bg_openxr.draw_target->samples,"unsupported MSAA did not fall back");xgpu_openxr_eye_end();bg_openxr_frame_submitted();
  caps.formats[0]=2|4|8;caps.formats[1]=2;images[0].handle+=10;
  start();CHECK(xgpu_openxr_eye_begin(0)&&bg_openxr.draw_target->samples==2,"RGBA8 eye caps ignored");
  CHECK(prep_screen_samples()==bg_openxr.draw_target->samples,"prepared alpha-test samples disagree with headset");
  xgpu_openxr_eye_end();bg_openxr_frame_submitted();
  caps.formats[0]=4;caps.formats[1]=2|8;images[0].handle+=10;
  start();CHECK(xgpu_openxr_eye_begin(0)&&!bg_openxr.draw_target->samples,"disjoint sample masks silently chose unsupported count");
  CHECK(!prep_screen_samples(),"prepared alpha samples ignored disjoint formats");xgpu_openxr_eye_end();bg_openxr_frame_submitted();
 } else CASE("reuse-resize") {
  start();eyes();bg_openxr_frame_submitted();CHECK(owned_created==2,"eye resource count wrong");
  unsigned short old=bg_openxr.msaa[0].texture.idx;images[0].handle+=10;images[1].handle+=10;
  start();eyes();bg_openxr_frame_submitted();CHECK(owned_created==2&&imported_count==4,"allocated per swapchain image/frame");
  images[0].width=1600;images[0].handle+=10;start();eyes();bg_openxr_frame_submitted();
  CHECK(owned_created==3&&owned_freed==1&&framebuffers_freed&&!cached_texture(old),"resize retained owned texture/framebuffers");
 } else CASE("off-menu") {
  start();eyes();bg_openxr_frame_submitted();mode=_anti_aliasing_off;start();
  CHECK(owned_freed==2&&!bg_openxr.msaa[0].samples&&!bg_openxr.msaa[1].samples,"off retained eye targets");eyes();bg_openxr_frame_submitted();CHECK(copies==2,"off introduced resolve");
  mode=_anti_aliasing_msaa;menu=1;start();CHECK(xgpu_openxr_eye_begin(0)&&!bg_openxr.draw_target->samples,"menu used MSAA");xgpu_openxr_eye_end();
  bg_openxr.menu_rendered=TRUE;bg_openxr_frame_submitted();CHECK(layer==_vr_layer_menu&&owned_created==2,"menu did not keep native single canvas");
 } else CASE("mirror") {
  int box[4]={0};
  start();eyes();dimension_reads=0;
  bg_blit(0,box);
  CHECK(mirror_source==&bg_openxr.eye[1]->target&&!dimension_reads,"right mirror touched desktop storage");
  mirror_eye="left";bg_blit(0,box);
  CHECK(mirror_source==&bg_openxr.eye[0]->target&&!dimension_reads,"left mirror touched desktop storage");
  mirror_eye="off";mirror_source=NULL;
  CHECK(!bg_blit(0,box)&&!mirror_source&&!dimension_reads,"disabled mirror still copied a stereo frame");
  bg_openxr.failed=TRUE;
  CHECK(bg_blit(0,box)&&mirror_source,"failed stereo frame suppressed desktop fallback");
  bg_openxr.failed=FALSE;
  bg_openxr_frame_submitted();
  CHECK(layer==_vr_layer_stereo&&!acquired[0]&&!acquired[1],"mirror suppressed eye release");
  bg_blit(0,box);
  CHECK(dimension_reads==1&&mirror_source&&mirror_source==bg_target_get(&device.back_buffer),"desktop fallback failed");
 } else CASE("overlay") {
  struct vr_openxr_frame frame;
  start();eyes();bg_openxr_frame_submitted();
  for(int i=0;i<12;i++){
   guide_capture=1;
   CHECK(!menu&&xgpu_openxr_frame_begin(&frame,0)&&!frame.should_render&&bg_openxr.menu_requested,"overlay stayed desktop-only");
   CHECK(xgpu_openxr_eye_begin(0)&&!bg_openxr.draw_target->samples,"overlay used eye MSAA");
   xgpu_openxr_eye_end();bg_openxr.menu_rendered=TRUE;bg_openxr_frame_submitted();
   CHECK(layer==_vr_layer_menu,"overlay missed headset layer");
   guide_capture=0;
   CHECK(xgpu_openxr_frame_begin(&frame,0)&&frame.should_render&&!bg_openxr.menu_requested,"overlay captured after close");
   eyes();bg_openxr_frame_submitted();
   CHECK(layer==_vr_layer_stereo&&owned_created==2&&!owned_freed,"overlay churned eye textures");
  }
 } else CASE("cinematic") {
  struct vr_openxr_frame frame;
  start();eyes();bg_openxr_frame_submitted();
  CHECK(xgpu_openxr_frame_begin(&frame,1)&&!frame.should_render&&bg_openxr.menu_requested,"cinematic requested stereo");
  CHECK(xgpu_openxr_eye_begin(0)&&!bg_openxr.draw_target->samples,"cinema quad used MSAA");
  xgpu_openxr_eye_end();bg_openxr.menu_rendered=TRUE;bg_openxr_frame_submitted();
  CHECK(layer==_vr_layer_cinematic&&owned_created==2&&!owned_freed,"cinema failed to reuse flat canvas or freed stereo targets");
  CHECK(xgpu_openxr_frame_begin(&frame,0)&&frame.should_render&&!bg_openxr.menu_requested,"stereo did not resume after cinema");
  eyes();bg_openxr_frame_submitted();CHECK(layer==_vr_layer_stereo&&owned_created==2,"resumed stereo recreated eye targets");
 } else CASE("allocation-failure") {
  fail_allocation=1;start();eyes();bg_openxr_frame_submitted();int attempts=owned_created;
  start();eyes();bg_openxr_frame_submitted();CHECK(!copies&&owned_created==attempts&&layer==_vr_layer_stereo,"allocation fallback retried or lost native frame");
 } else CASE("framebuffer-failure") {
  fail_framebuffer=1;start();eyes();bg_openxr_frame_submitted();int attempts=owned_created;
  start();eyes();bg_openxr_frame_submitted();CHECK(!copies&&owned_created==attempts&&owned_freed==2&&layer==_vr_layer_stereo,"framebuffer fallback looped/leaked");
 } else CASE("resolve-failure") {
  start();CHECK(xgpu_openxr_eye_begin(0),"eye failed");bg.view=BG_MAXIMUM_VIEWS-2;xgpu_openxr_eye_end();
  CHECK(bg_openxr.failed&&!bg_openxr.rendered[0],"failed resolve claimed rendered eye");bg_openxr_frame_submitted();CHECK(layer==_vr_layer_none&&release_count==1,"failed pair submitted/held image");
 } else CASE("invalid-image") {
  start();images[0].width=0;CHECK(!xgpu_openxr_eye_begin(0),"invalid image admitted");bg_openxr_frame_submitted();CHECK(layer==_vr_layer_none&&release_count==1&&!copies,"invalid image leaked");
  images[0].width=1280;start();CHECK(xgpu_openxr_eye_begin(0),"valid image did not recover");xgpu_openxr_eye_end();bg_openxr_frame_submitted();
  images[0].width=1600;start();CHECK(!xgpu_openxr_eye_begin(0),"reused image handle changed dimensions silently");bg_openxr_frame_submitted();
  CHECK(layer==_vr_layer_none&&release_count==3,"changed image contract leaked or submitted");
 } else CASE("logical-view") {
  start();eyes();bg_openxr_frame_submitted();device.back_buffer.width=800;start();CHECK(xgpu_openxr_eye_begin(0),"eye failed");
  CHECK(owned_created==2&&bg_openxr.draw_target->width==800&&bg_openxr.draw_target->scale[0]==1.6f,"logical view change reallocated or kept old scale");xgpu_openxr_eye_end();bg_openxr_frame_submitted();
 } else return 2;
 return 0;
}
