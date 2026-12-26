"""MCC sharing navigation and visible-action focus on each platform."""
from pathlib import Path
import shutil
import subprocess
import sys
import xml.etree.ElementTree as ET
import pytest
from mcc_test_support import compile_tool
ROOT = Path(__file__).resolve().parents[1]
GAME = ROOT / "port/linux/game"


@pytest.mark.parametrize("platform", ["desktop", "android", "web"])
@pytest.mark.parametrize("in_game", [False, True])
def test_stock_network_menu_reaches_sharing(platform, in_game):
    """Traverse the shipped Stock widgets without loading optional frontend tags."""
    base = "main_menu/settings_select/player_setup/player_profile_edit/network_setup/"
    widgets = {w.get("name"): w for file in (ROOT / "port/assets/menus/ce").glob("*.xml")
               for w in ET.parse(file).getroot().findall("widget")}
    pending = [base + ("in_game/in_game_network_settings_screen" if in_game else "network_settings_screen")]
    reached = set()
    visible = lambda node: platform in node.get("platform", "desktop android web").split()
    while pending:
        name = pending.pop()
        if name in reached or name not in widgets or not visible(widgets[name]):
            continue
        reached.add(name)
        for node in widgets[name]:
            if visible(node):
                target = node.get("widget") if node.tag == "child" else node.get("open")
                if target:
                    pending.append(target)
    settings = {widgets[name].get("setting") for name in reached}
    assert {"network.map_download", "network.map_seed",
            "game.mcc_campaigns", "game.mcc_collections"} <= settings
    # The desktop Workshop controls and managed-download screen ship together.
    desktop = platform == "desktop"
    for setting in ("game.workshop_maps", "network.workshop_downloads", "network.workshop_downloads_limit_mb"):
        assert (setting in settings) == desktop
    if desktop:
        assert "display.chat_style" in settings
    for child in ("screen", "remove"):
        assert (base + "mcc_downloads/" + child in reached) == desktop


@pytest.mark.parametrize("platform", ["desktop", "android", "web"])
@pytest.mark.parametrize("screen", ["share", "downloads"])
def test_prompt_focus_tracks_visible_actions(tmp_path, platform, screen):
    from harness import function

    source = (GAME / "menu_functions.c").read_text()
    start = source.index(f'else if (!strcmp(name,"port mcc {screen} update")) {{')
    end = source.index('\n    else if' if screen == 'downloads' else '\n\telse if', start)
    body = source[start:end].replace('else if', 'if', 1)
    driver = r'''
#include <assert.h>
#include <string.h>
#include <wchar.h>
typedef int boolean;
#define FALSE 0
#define NONE -1
struct widget_instance {
    struct widget_instance *child,*next,*focused_child;
    int visible;
    wchar_t const *label;
    struct {struct {int selected_index;} list;} parameters;
};
static struct widget_instance children[6];
static int download_on,workshop_on;
static int mcc_share_game_can_download(void) {return download_on;}
static int mcc_share_game_has_workshop(void) {return workshop_on;}
/* download controls */
#define text_set(widget,text) ((widget)->label=(text))
static struct widget_instance *named(struct widget_instance *w,char const *name,int unused) {
    (void)w;(void)unused;
    if(!strcmp(name,"previous") || !strcmp(name,"download")) return children+1;
    if(!strcmp(name,"next") || !strcmp(name,"workshop")) return children+2;
    return children+3;
}
''' + function(source, "focus_row") + '\nstatic void update(struct widget_instance *widget) {char const *name="port mcc share update";\n' + body + r'''
}
int main(void) {
    struct widget_instance screen;
    int d,w,i,expected;
    memset(&screen,0,sizeof(screen));screen.child=children;
    for(i=0;i<6;i++){children[i].visible=1;children[i].next=i<5?children+i+1:0;}
    for(d=0;d<2;d++)for(w=0;w<2;w++) {
        download_on=d;workshop_on=w;
        screen.focused_child=children+1;screen.parameters.list.selected_index=1;
        expected=d?1:w?2:4;
#if defined(HALO_ANDROID) || defined(HALO_WEB)
        if(!d&&w)expected=3;
#endif
        update(&screen);
        assert(screen.focused_child==children+expected);
        assert(screen.parameters.list.selected_index==expected&&screen.focused_child->visible);
        if(w) {
            screen.focused_child=children+3;screen.parameters.list.selected_index=3;
            update(&screen);assert(screen.focused_child==children+3);
            workshop_on=0;update(&screen);assert(screen.focused_child==children+(d?1:4));
        }
    }
    return 0;
}
'''
    if screen == "downloads":
        menu = (GAME / "mcc_share_menu.c").read_text()
        controls = '''
static int count,selected,confirming;
static char notice[160];
#define game_in_progress() 1
#define game_time_menu_scene() 1
#define global_network_game_client_get() download_on
#define global_network_game_server_get() 0
''' + "\n".join(function(menu, f"mcc_share_menu_{method}") for method in
               ("can_step", "step", "can_remove", "confirming"))
        driver = driver.replace("/* download controls */", controls)
        driver = driver.replace('name="port mcc share update"', 'name="port mcc downloads update"')
        start = driver.index('    for(d=0;d<2;d++)')
        driver = driver[:start] + r'''
    (void)mcc_share_game_can_download;(void)mcc_share_game_has_workshop;
    /* An active session prevents removal but can browse multiple items. */
    for (d=0;d<=1;d++) for (count=-1;count<=2;count++) for (w=0;w<=5;w++) {
        download_on=d;
        screen.focused_child=w?children+w:0;
        screen.parameters.list.selected_index=w;
        update(&screen);
        assert(children[1].visible==(count>1) && children[2].visible==(count>1));
        assert(children[3].visible==(count>0 && !d));
        expected=(w==1||w==2) && count>1 ? w : w==3 && count>0 && !d ? 3 : 4;
        assert(screen.focused_child==children+expected);
        assert(screen.parameters.list.selected_index==expected && screen.focused_child->visible);
    }
    /* A stale arrow press cannot clear confirmation or a removal notice. */
    count=1; download_on=0; selected=0; confirming=1; notice[0]='!';
    screen.focused_child=children+3;screen.parameters.list.selected_index=3;
    mcc_share_menu_step(-1);
    update(&screen);
    assert(screen.focused_child==children+3 && notice[0]=='!');
    assert(!wcscmp(children[3].label,L"CONFIRM REMOVAL"));
    count=0;confirming=0;
    update(&screen);
    assert(screen.focused_child==children+4 && !children[1].visible && !children[3].visible);
    count=2;
    update(&screen);
    assert(screen.focused_child==children+4 && children[1].visible && children[2].visible && children[3].visible);
    confirming=1;
    mcc_share_menu_step(-1);
    update(&screen);
    assert(selected==1 && !notice[0] && !wcscmp(children[3].label,L"REMOVE SELECTED"));
    mcc_share_menu_step(1);
    assert(selected==0);
    return 0;
}
'''
    prefix = "" if platform == "desktop" else "#define HALO_" + platform.upper() + " 1\n"
    path = tmp_path / "prompt.c"
    path.write_text(prefix + driver)
    # This widget-only harness has no 32-bit cache pointers. Use the native
    # Win64 compiler rather than requiring the legacy x86 MSVC SDK.
    if sys.platform == "win32":
        cc = shutil.which("clang")
        if not cc:
            pytest.skip("clang required")
        exe = tmp_path / "prompt.exe"
        subprocess.run([cc, "-std=gnu89", "-Wall", "-Wextra", "-Werror", str(path), "-o", str(exe)],
                       check=True, timeout=30)
    else:
        exe = compile_tool(tmp_path, [path])
    subprocess.run([str(exe)], check=True, capture_output=True, timeout=10)
