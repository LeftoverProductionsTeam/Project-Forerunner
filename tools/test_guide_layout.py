"""Runs the C tests of the Guide's pane layouts (port/linux/src/guide_layout.c):
the Workshop item's page and the Steam sign-in's window keep their pieces
apart and in their boxes at any length of text, and Steam's markup is
stripped. The unit has no SDL or game dependency, so it compiles anywhere."""
import shutil
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parent.parent


def compiler():
    """Finds a C compiler on the build machine.

    Returns the path of clang, cc or gcc (the first found), or None.
    """
    for name in ("clang", "cc", "gcc"):
        path = shutil.which(name)
        if path:
            return path
    return None


def test_guide_layout(tmp_path):
    """Builds the layout unit with its tests, warnings as errors, and runs them."""
    cc = compiler()
    if not cc:
        pytest.skip("no C compiler")
    binary = tmp_path / "guide_layout_test"
    build = subprocess.run(
        [cc, "-std=c11", "-Wall", "-Wextra", "-Werror", "-O1",
         str(ROOT / "port" / "linux" / "tests" / "guide_layout_test.c"),
         str(ROOT / "port" / "linux" / "src" / "guide_layout.c"),
         "-o", str(binary)],
        capture_output=True, text=True,
    )
    assert build.returncode == 0, build.stdout + build.stderr
    result = subprocess.run([str(binary)], capture_output=True, text=True)
    assert result.returncode == 0, result.stdout + result.stderr


def test_guide_layout_address_sanitizer(tmp_path):
    """The same tests under AddressSanitizer and UndefinedBehaviorSanitizer:
    the wrap past its line's buffer and the plain text past its end the
    review found stay caught. Skipped where the compiler has no sanitizers."""
    cc = compiler()
    if not cc:
        pytest.skip("no C compiler")
    binary = tmp_path / "guide_layout_test_asan"
    build = subprocess.run(
        [cc, "-std=c11", "-Wall", "-Wextra", "-Werror", "-O1", "-g", "-fno-omit-frame-pointer",
         "-fsanitize=address,undefined", "-fno-sanitize-recover=all",
         str(ROOT / "port" / "linux" / "tests" / "guide_layout_test.c"),
         str(ROOT / "port" / "linux" / "src" / "guide_layout.c"),
         "-o", str(binary)],
        capture_output=True, text=True,
    )
    if build.returncode != 0 and "sanitize" in (build.stdout + build.stderr):
        pytest.skip("no sanitizers here: " + (build.stdout + build.stderr)[-200:])
    assert build.returncode == 0, build.stdout + build.stderr
    result = subprocess.run([str(binary)], capture_output=True, text=True)
    assert result.returncode == 0, result.stdout + result.stderr


def test_guide_mouse_selection(tmp_path):
    from harness import function
    from test_hud_button_style import run_c

    source = (ROOT / "port/linux/game/guide.c").read_text(encoding="latin-1")
    assert "pointer_hover(pointer);" in function(source, "guide_pointer")
    run_c(tmp_path, r"""
#include <assert.h>
enum { NONE=-1, _report_step_none=0, GUIDE_SOUND_CURSOR=1,
       SOCIAL_SECTION_PARTY, SOCIAL_SECTION_CLAN, SOCIAL_SECTION_FRIENDS,
       SOCIAL_SECTION_RECENT, SOCIAL_SECTION_WORKSHOP, SETTINGS,
       _target_row, _target_setting };
struct halo_ui_pointer { int moved,touch,x,y,left_clicks,wheel_steps; };
struct guide_target { int x0,x1,y0,y1,kind,index; };
static struct {
 int pointer_x,pointer_y,open,follow_active,code_entry,drawn_section,section;
 int about,options,recent_options,target_count,row[10],party_armed,armed,recent_armed;
 struct guide_target targets[1];
} guide;
static int sounds,report,lands,party,clan,friends;
static int report_player_step(void){return report;}
static int guide_workshop_link_modal(void){return 0;}
static int guide_logs_modal(void){return 0;}
static int section_rows(int s){return 3;}
static void party_selection_keep(void){}
static int party_tap_lands(int i){return lands;}
static void party_selection_remember(void){party++;}
static void clan_chosen_remember(void){clan++;}
static void chosen_remember(void){friends++;}
static void ui_play_audio_feedback_sound(int id){assert(id==1); sounds++;}
""" + function(source, "pointer_hover") + r"""
int main(void){
 struct halo_ui_pointer p={1,0,1,1,0,0};
 struct guide_target t={0,50,0,10,_target_row,2};
 guide.targets[0]=t; guide.open=guide.target_count=1;
 guide.section=guide.drawn_section=SOCIAL_SECTION_FRIENDS;
 pointer_hover(&p);
 assert(friends==1 && guide.armed==NONE && guide.row[guide.section]==2);
 guide.row[guide.section]=1;
 pointer_hover(&p);
 assert(guide.row[guide.section]==1 && sounds==1);
#define MOVE() do { ++p.x; pointer_hover(&p); } while(0)
 p.touch=1; MOVE(); p.touch=0;
 p.wheel_steps=1; MOVE(); p.wheel_steps=0;
 p.left_clicks=1; MOVE(); p.left_clicks=0;
 report=1; MOVE(); report=0;
 guide.options=1; MOVE(); guide.options=0;
 guide.code_entry=1; MOVE(); guide.code_entry=0;
 guide.section=SOCIAL_SECTION_PARTY; MOVE();
 assert(sounds==1 && !party && friends==1);
 guide.drawn_section=guide.section;
 MOVE(); assert(party==1 && sounds==1 && !guide.row[guide.section]);
 lands=1; MOVE(); MOVE();
 assert(party==2 && guide.party_armed==NONE && sounds==2);
 guide.section=guide.drawn_section=SOCIAL_SECTION_CLAN;
 guide.armed=1; MOVE(); assert(clan==1 && guide.armed==NONE);
 guide.section=guide.drawn_section=SOCIAL_SECTION_RECENT;
 MOVE(); assert(guide.recent_armed==NONE);
 guide.section=guide.drawn_section=SETTINGS;
 guide.targets[0].kind=_target_setting;
 guide.targets[0].index=3; MOVE(); assert(sounds==4);
 guide.targets[0].index=1; MOVE(); MOVE();
 assert(guide.row[SETTINGS]==1 && sounds==5);
 return 0;
}
""")


def test_guide_site_and_voice_help(tmp_path):
    from harness import function
    from test_hud_button_style import run_c

    source = (ROOT / "port/linux/game/guide.c").read_text(encoding="latin-1")
    run_c(tmp_path, r"""
#include <assert.h>
#include <string.h>
typedef int boolean;
enum { NONE=-1, _voice_channel_open=0, _voice_channel_voice_off,
       _setting_voice_chat, _setting_voice_channel, _voice_microphone_denied,
       _voice_microphone_missing };
static struct { struct { int has; } party; } guide;
static int allowed,enabled=1,state,mic;
static int browser_site_allowed(void){return allowed;}
static int profile_screen_available(void){return enabled;}
static int profile_screen_section_count(void){assert(enabled && allowed); return 1;}
static char const *profile_screen_section_name(int i){return "LINK PROFILE";}
static int channel_state(void){return state;}
static int voice_microphone(void){return mic;}
static char const *voice_game_channel_reason(int s){return "off";}
""" + function(source, "sign_in_section") + function(source, "party_offline")
          + function(source, "voice_help") + r"""
int main(void){
 assert(party_offline() && sign_in_section()==NONE);
 guide.party.has=1; assert(!party_offline());
 guide.party.has=0; allowed=1;
 assert(!party_offline() && sign_in_section()==0);
 enabled=0; assert(sign_in_section()==NONE);
 assert(!*voice_help(99) && *voice_help(_setting_voice_channel));
 mic=_voice_microphone_missing;
 assert(strstr(voice_help(_setting_voice_chat),"No microphone"));
 state=_voice_channel_voice_off;
 assert(!strcmp(voice_help(99),"off"));
 return 0;
}
""")
