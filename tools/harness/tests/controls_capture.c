#include "harness.h"
#include <wchar.h>
#include <strings.h>
#define NUMBEROF(a) ((int)(sizeof(a)/sizeof((a)[0])))
#define _stricmp strcasecmp
/* sdl_platform.c's lock and clock */
typedef unsigned long long Uint64;
typedef int BOOL;
#define pthread_mutex_lock(lock) ((void)0)
#define pthread_mutex_unlock(lock) ((void)0)
static Uint64 input_clock;
static Uint64 SDL_GetTicks(void){return input_clock;}
struct widget_instance {
 char const *name; struct widget_instance *parent, *child, *next;
 short type;
 union {struct {short selected_index;} list;} parameters;
};
static struct widget_instance screen,spinner,row;
static struct widget_instance *named(struct widget_instance *w,char const *name,long nth)
{(void)w;(void)nth;return !strcmp(name,"group_spinner")?&spinner:NULL;}
static struct widget_instance *screen_of(struct widget_instance *w){(void)w;return &screen;}
/* config.toml: the saved bindings ("W, Up", until one is written), and what is written (each key as it is set,
and OK) */
static char written[64][128];static int writes;
static char const *config_string(char const *name)
{
 size_t length=strlen(name);
 for(int w=writes<64?writes:64;w-->0;)if(!strncmp(written[w],name,length)&&written[w][length]=='=')return written[w]+length+1;
 return "W, Up";
}
static int config_default(char const *name,char *text,unsigned size){(void)name;snprintf(text,size,"S");return 1;}
static int config_write(char const *name,char const *value){(void)name;snprintf(written[writes++%64],128,"%s=%s",name,value);return 1;}
#define platform_log(...) ((void)0)
static void halo_input_name(int input,char *name,unsigned size){snprintf(name,size,"Key %d",input);}
static int went_back;
static void ui_widget_port_go_back(struct widget_instance *w){(void)w;went_back++;}
/* ui_widget.c's column of a click that pressed a row's A (NONE: A pressed on the controller) */
static short item_click_x=NONE;
short ui_widget_port_item_click_x(void){short x=item_click_x;item_click_x=NONE;return x;}
#include "under_test.inc"
/* sdl_platform.c's key event while a binding is waited for */
static void key_down(int scancode,int result)
{
 if(binding_capture==_binding_capture_waiting){binding_capture=_binding_capture_taken;binding_capture_result=result;binding_captured_input=scancode;}
}
static short control_named(char const *setting)
{for(short c=0;c<NUMBEROF(controls);c++)if(!strcmp(controls[c].setting,setting))return c;return NONE;}
/* A on the group's first row */
static void begin(short group)
{
 spinner.parameters.list.selected_index=group;row.name="op_command_1";row.parent=&screen;
 CHECK(control_capture_begin(&row),"no capture begun");
}
static boolean b(void){boolean deleted=FALSE;CHECK(controls_back(&screen,&deleted),"B not handled");return deleted;}

/* Existing native test-input playback, not another capture backend. */
#define HALO_CAPTURE 1
#define SDL_BUTTON_LEFT 1
#define SDL_BUTTON_RIGHT 3
#define SDL_BUTTON_MIDDLE 2
enum { SDL_SCANCODE_LALT, SDL_SCANCODE_COUNT };
struct platform_input_state {
 int menus, mouse_released, mouse_buttons[4];
 unsigned char keys[SDL_SCANCODE_COUNT];
 float mouse_dx, mouse_dy, mouse_wheel;
};
static char test_input_menu[4096];
static Uint64 test_input_menu_since;
static int screenshots,clips,pointer_moves,pointer_clicks,pointer_wheels;
static BOOL halo_ui_point_to_window(short x,short y,float *out_x,float *out_y) {*out_x=x;*out_y=y;return TRUE;}
static void halo_test_screenshot(void) {screenshots++;}
static void capture_request_screenshot(void) {screenshots++;}
static void capture_request_clip(void) {clips++;}
static void platform_test_pointer_event(float x,float y,int button,int wheel) {
 (void)x;(void)y;if(wheel)pointer_wheels+=wheel;else if(button)pointer_clicks++;else pointer_moves++;
}
#define platform_log(...) ((void)0)
#include "test_pointer.inc"
static void replay_input(char const *kind) {
 char const *scripts[]={"shot\r\n","fireshot\n","click:20:30","rclick:20:30","wheel:2","capture\r\n","clip\n"};
 int start=!strcmp(kind,"shot")?0:!strcmp(kind,"pointer")?2:5;
 int end=!strcmp(kind,"shot")?2:!strcmp(kind,"pointer")?5:7;
 struct platform_input_state input={0};
 int script,run;
 for(script=start;script<end;script++)for(run=0;run<2;run++) {
  int shots=screenshots,old_clips=clips,moves=pointer_moves,clicks=pointer_clicks,wheels=pointer_wheels;
  test_input_menu_since+=10000;input_clock=test_input_menu_since;strcpy(test_input_menu,scripts[script]);
  test_input_menu_pointer(&input);test_input_menu_pointer(&input);
  if(script==1)CHECK(screenshots==shots,"fireshot captured before its firing delay");
  input_clock+=650;test_input_menu_pointer(&input);test_input_menu_pointer(&input);
  if(script<2||script==5)CHECK(screenshots==shots+1,"new script lost or duplicated a same-index screenshot");
  if(script==6)CHECK(clips==old_clips+1,"new script lost or duplicated a clip");
  if(script==2||script==3)CHECK(pointer_moves==moves+1&&pointer_clicks==clicks+1,"new script lost or duplicated its pointer move/click");
  if(script==4)CHECK(pointer_wheels==wheels+2,"new script lost or duplicated its wheel action");
 }
}
int main(int argc,char **argv)
{
 const char *case_name=argc>1?argv[1]:"";
 CASE("replay-altwheel") {
  strcpy(test_input_menu,"altwheel:-2 altwheel:1");
  for(int run=0;run<2;run++) {
   test_input_menu_since+=10000;
   for(int step=0;step<2;step++)for(int poll=0;poll<2;poll++) {
    struct platform_input_state input={0};
    input_clock=test_input_menu_since+1000*step+500*poll;
    test_input_menu_pointer(&input);
    CHECK(input.keys[SDL_SCANCODE_LALT],"Alt was not held for the full step");
    CHECK(input.mouse_wheel==(poll?0:step?1:-2),"wrong or repeated camera wheel input");
    CHECK(!pointer_wheels,"camera wheel scrolled the menu");
   }
  }
  return 0;
 }
 if(!strncmp(case_name,"replay-",7)) {replay_input(case_name+7);return 0;}
 controls_load(FALSE);
 short forward=control_named("controls.move_forward"),fire=control_named("controls.fire");
 CASE("cancel") {
  begin(1);CHECK(controls_screen.capturing_control==fire,"not capturing FIRE");
  CHECK(!b(),"B deleted the screen while capturing");
  CHECK(!went_back,"B left the screen while capturing");
  CHECK(controls_screen.capturing_control==NONE,"capture still pending");
  CHECK(binding_capture==_binding_capture_idle,"the platform still waits for a key");
  key_down(4,1);control_capture_poll();
  CHECK(!strcmp(controls_screen.bindings[fire][0],"W")&&!strcmp(controls_screen.bindings[fire][1],"Up"),
   "FIRE changed: %s, %s",controls_screen.bindings[fire][0],controls_screen.bindings[fire][1]);
 } else CASE("leave") {
  CHECK(b(),"B kept the screen");CHECK(went_back==1,"B went back %d times",went_back);
 } else CASE("escape") {
  begin(1);key_down(41,3);control_capture_poll();
  CHECK(controls_screen.capturing_control==NONE,"Escape left the capture pending");
  CHECK(!strcmp(controls_screen.bindings[fire][0],"W"),"Escape changed FIRE");
  CHECK(b()&&went_back==1,"B after Escape did not leave");
 } else CASE("earlier-kept") {
  begin(0);key_down(7,1);control_capture_poll();
  CHECK(!strcmp(controls_screen.bindings[forward][0],"Key 7"),"MOVE FORWARD not set: %s",controls_screen.bindings[forward][0]);
  /* (this fork, ChupathingyCE's: each key written as it is set, so that B, which leaves, keeps it) */
  CHECK(writes==1&&!strcmp(written[0],"controls.move_forward=Key 7, Up"),"the key set wrote %d: %s",writes,written[0]);
  begin(1);CHECK(!b()&&!went_back,"B left the screen while capturing");
  CHECK(!strcmp(controls_screen.bindings[forward][0],"Key 7"),"MOVE FORWARD lost: %s",controls_screen.bindings[forward][0]);
  CHECK(controls_save(),"OK failed");
  CHECK(writes==1,"OK wrote again (%d): %s",writes,written[(writes-1)%64]);
 } else CASE("click-second") {
  /* (a click on a row's second binding, at 410 of the menus' 640, sets that one) */
  item_click_x=420;begin(0);CHECK(controls_screen.capturing_slot==1,"the click set binding %d",controls_screen.capturing_slot);
  key_down(7,1);control_capture_poll();
  CHECK(!strcmp(controls_screen.bindings[forward][0],"W")&&!strcmp(controls_screen.bindings[forward][1],"Key 7"),
   "MOVE FORWARD: %s, %s",controls_screen.bindings[forward][0],controls_screen.bindings[forward][1]);
  CHECK(writes==1&&!strcmp(written[0],"controls.move_forward=W, Key 7"),"wrote %d: %s",writes,written[0]);
 } else return 2;
 return 0;
}
