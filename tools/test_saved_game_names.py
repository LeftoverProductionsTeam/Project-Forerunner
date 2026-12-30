"""Tests that a player profile or a game variant read from a file (source/
saved games/player_profile.c, playlist_profile.c) has its name ended within
it: a file whose checksum is right may come from anyone (the checksum is
not a secret), and a name with all twelve characters set ran on into the
fields after it wherever it was read as text. Each loader's own helper is
built here with the build machine's C compiler, and each place a file's
bytes are taken is checked to call it."""
import re
import shutil
import sys
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parent.parent
SAVED = ROOT / "source" / "saved games"
PLAYER = (SAVED / "player_profile.c").read_text(encoding="utf-8")
PLAYLIST = (SAVED / "playlist_profile.c").read_text(encoding="utf-8")

TEST = r"""
#include <stdio.h>
#include <string.h>
#include <wchar.h>
enum { MAXIMUM_PLAYER_PROFILE_NAME_LENGTH = 12, MAXIMUM_GAME_VARIANT_NAME_LENGTH = 12 };
struct player_profile { wchar_t player_name[MAXIMUM_PLAYER_PROFILE_NAME_LENGTH]; short primary_color_index; };
struct game_variant { wchar_t human_readable_game_description[12]; long game_engine_index; };

%s

%s

int main(void)
{
	struct player_profile profile;
	struct game_variant variant;
	int failures = 0;

	memset(&profile, 0x41, sizeof(profile));
	memset(&variant, 0x41, sizeof(variant));
	player_profile_loaded(&profile);
	playlist_profile_loaded(&variant);
	if (profile.player_name[11] != 0 || profile.player_name[10] == 0)
		failures++, printf("FAIL: the profile's name is not ended in its last place\n");
	if (variant.human_readable_game_description[11] != 0 || variant.human_readable_game_description[10] == 0)
		failures++, printf("FAIL: the variant's name is not ended in its last place\n");
	return failures != 0;
}
"""


def helper(text, name):
    match = re.search(r"static void " + name + r"\(\n[^{]*\{.*?\n\}\n", text, re.S)
    assert match, f"{name} is missing"
    return match.group(0)


def test_loaded_names_end(tmp_path):
    cc = next((path for path in map(shutil.which, ("clang", "cc", "gcc")) if path), None)
    if not cc:
        pytest.skip("no C compiler")
    source = tmp_path / "saved_game_names_test.c"
    source.write_text(TEST % (helper(PLAYER, "player_profile_loaded"), helper(PLAYLIST, "playlist_profile_loaded")),
                      encoding="utf-8")
    binary = tmp_path / "saved_game_names_test"
    build = subprocess.run([cc, "-std=c11", "-Wall", "-Wextra", "-Werror", str(source), "-o", str(binary)],
                           capture_output=True, text=True)
    assert build.returncode == 0, build.stdout + build.stderr
    result = subprocess.run([str(binary)], capture_output=True, text=True)
    assert result.returncode == 0, result.stdout + result.stderr


def test_every_file_read_ends_the_name():
    # (each copy of a file's block into a profile or a variant is followed
    # by its loader's helper: player_profile_get_from_path and
    # player_profile_read, playlist_profile_get_from_path and
    # playlist_profile_read)
    profile_copies = re.findall(r"csmemcpy\(profile, block, sizeof\(struct player_profile\)\);\n\s*(\S+)\(", PLAYER)
    assert profile_copies == ["player_profile_loaded", "player_profile_loaded"]
    variant_copies = re.findall(r"csmemcpy\(\s*variant,\s*block,\s*sizeof\(struct game_variant\)\);\n\s*(\S+)\(",
                                PLAYLIST)
    assert variant_copies == ["playlist_profile_loaded", "playlist_profile_loaded"]


@pytest.mark.skipif(sys.platform != "win32", reason="Win64 native profile storage")
def test_pc_rename_keeps_profile_and_gear_identity(tmp_path):
    """Exercise native save selection, metadata writes and deletion lookup on disposable profiles."""
    cc = shutil.which("clang")
    if not cc:
        pytest.skip("clang required")
    api = (ROOT / "port/linux/src/xbox_xapi.c").read_text()
    files = (ROOT / "source/saved games/saved_game_files.c").read_text()
    code = r'''
#include <windows.h>
#include <assert.h>
#include <stdio.h>
#include <wchar.h>
#include "posix.h"
#define MAX_GAMENAME 128
#define MAXIMUM_FILENAME_LENGTH 259
#define ustrlen wcslen
#define csstrcasecmp _stricmp
typedef struct { WIN32_FIND_DATAA wfd; char szSaveGameDirectory[MAX_PATH]; WCHAR szSaveGameName[128]; } XGAME_FIND_DATA;
struct enumerated_saved_game_file { char path[MAX_PATH]; WCHAR display_name[128]; };
static void platform_translate_path(char const *p, char *out, unsigned long size) { snprintf(out,size,"%s",p); }
''' + api[api.index('#define SAVE_DATA_DIRECTORY'):api.index('/* A PC profile')] + r'''
/* Substitute only the Xbox enumeration handle around native Win32 directory reads. */
static BOOL fill(XGAME_FIND_DATA *d) {
    snprintf(d->szSaveGameDirectory,MAX_PATH,".\\UDATA\\%s\\",d->wfd.cFileName);
    return strlen(d->wfd.cFileName)==12 && save_read_name(d->szSaveGameDirectory,d->szSaveGameName,128);
}
static BOOL XFindNextSaveGame(HANDLE h,XGAME_FIND_DATA *d) {
    while(FindNextFileA(h,&d->wfd)) if(fill(d))return TRUE;
    return FALSE;
}
static HANDLE XFindFirstSaveGame(LPCSTR root,XGAME_FIND_DATA *d) {
    HANDLE h=FindFirstFileA(".\\UDATA\\*",&d->wfd);
    if(h!=INVALID_HANDLE_VALUE && !fill(d) && !XFindNextSaveGame(h,d)){ FindClose(h);return INVALID_HANDLE_VALUE; }
    return h;
}
#define XFindClose FindClose
''' + api[api.index('static BOOL save_find_named'):api.index('static void delete_tree')] + r'''
static char deleted[MAX_PATH];
static void delete_tree(const char *directory){strcpy(deleted,directory);}
''' + api[api.index('DWORD WINAPI XDeleteSaveGame'):api.index('struct save_game_find\n')] + \
        files[files.index('static boolean saved_game_rename_profile'):files.index('#endif', files.index('static boolean saved_game_rename_profile'))] + r'''
int main(void) {
    struct enumerated_saved_game_file file = {0};
    char first[MAX_PATH],other[MAX_PATH],path[MAX_PATH];
    int lock;
    assert(!XCreateSaveGame(".",L"Pilot",CREATE_NEW,0,first,sizeof(first)));
    assert(!XCreateSaveGame(".",L"Bravo",CREATE_NEW,0,other,sizeof(other)));
    snprintf(file.path,sizeof(file.path),"%sblam.sav",first);
    wcscpy(file.display_name,L"Pilot");
    assert(!saved_game_rename_profile(".",&file,L"Bravo"));
    snprintf(path,sizeof(path),"%sSaveMeta.xbx.lock",first);
    lock=posix_gear_lock(path);assert(lock>=0);
    assert(!saved_game_rename_profile(".",&file,L"Alpha"));
    posix_gear_unlock(lock);
    assert(saved_game_rename_profile(".",&file,L"Alpha"));
    assert(saved_game_rename_profile(".",&file,L"Alpha")); /* mapfile refresh retry */
    assert(!XCreateSaveGame(".",L"Alpha",OPEN_EXISTING,0,path,sizeof(path)) && !strcmp(first,path));
    assert(XCreateSaveGame(".",L"Alpha",CREATE_NEW,0,path,sizeof(path))==ERROR_ALREADY_EXISTS);
    assert(XDeleteSaveGame(".",L"Pilot")==ERROR_PATH_NOT_FOUND && !deleted[0]);
    assert(!XCreateSaveGame(".",L"Pilot",CREATE_NEW,0,path,sizeof(path)) && strcmp(first,path));
    assert(!XDeleteSaveGame(".",L"Pilot") && !strcmp(path,deleted));
    assert(!XDeleteSaveGame(".",L"Alpha") && !strcmp(first,deleted));
    return 0;
}
'''
    source = tmp_path / "rename.c"
    source.write_text(code)
    exe = tmp_path / "rename.exe"
    subprocess.run([cc, "-std=gnu99", "-I", str(ROOT / "port/linux/src"), str(source),
                    str(ROOT / "port/windows/src/win32_files.c"), "-o", str(exe)], check=True, timeout=30)
    subprocess.run([str(exe)], cwd=tmp_path, check=True, timeout=10)


@pytest.mark.skipif(sys.platform != "win32", reason="Windows native save locks")
def test_profile_slot_during_lock(tmp_path):
    from harness import function
    cc = shutil.which("clang")
    if not cc:
        pytest.skip("clang required")
    files = (SAVED / "saved_game_files.c").read_text()
    code = r"""
#include <windows.h>
#include <stdio.h>
#include <assert.h>
#include "posix.h"
#define NATIVE_ATOMIC_PLAYER_PROFILES
#define SAVED_GAME_FILE_BLOCK_SIZE 4096
#define SAVED_GAME_FILE_INDEX_TYPE(i) (i)
#define SAVED_GAME_FILE_INDEX_MEMORY_UNIT(i) 0
#define SAVED_GAME_FILE_INDEX_FILE_INDEX(i) 0
#define MAXIMUM_ENUMERATED_SAVED_GAME_FILES_ANY_TYPE_PER_MEMORY_UNIT 10
#define TEST_FLAG(i,b) (b)
#define _saved_game_file_index_valid_bit 1
#define _saved_game_file_index_read_only_bit 0
#define _memory_unit_hard_drive 0
#define error(...) abort()
struct enumerated_saved_game_file {int type,read_only; char path[256];};
static int kind,reads,change,published;
static void platform_translate_path(const char *p,char *out,unsigned long size){snprintf(out,size,"%s",p);}
static int get_nth_entry_in_mapfile(int a,int b,struct enumerated_saved_game_file *f){
    f->type=kind;f->read_only=0;strcpy(f->path,"slot.bin");
    if(++reads==2){
        if(change==1)strcpy(f->path,"other.bin");
        if(change==2)f->read_only=1;
        if(change==3)f->type=!kind;
        if(change==4)return 0;
    }
    return 1;
}
static boolean publish(void *context){published++;return change!=5;}
""" + function(files,"saved_game_file_write_profile_block") + r"""
int main(void){
    unsigned char before[4096]={41},after[4096]={42},actual[4096];
    posix_ulong size;
    for(kind=0;kind<=1;kind++)for(change=0;change<=5;change++){
        reads=published=0;
        assert(posix_gear_replace("slot.bin",before,sizeof(before)));
        assert(saved_game_file_write_profile_block(kind,kind,after,publish,NULL)==(change==0));
        assert(published==(change==0||change==5));
        assert(posix_gear_read("slot.bin",actual,sizeof(actual),&size)==1);
        assert(size==sizeof(actual)&&!memcmp(actual,change?before:after,size));
        int lock=posix_gear_lock("slot.bin.lock");assert(lock>=0);posix_gear_unlock(lock);
    }
    return 0;
}
"""
    source, exe = tmp_path / "slot.c", tmp_path / "slot.exe"
    source.write_text(code)
    subprocess.run([cc, "-std=gnu99", "-I", str(ROOT / "port/linux/src"), str(source),
                    str(ROOT / "port/windows/src/win32_files.c"), "-o", str(exe)], check=True, timeout=30)
    subprocess.run([str(exe)], cwd=tmp_path, check=True, timeout=10)


def test_editor_tracks_profile_directory(tmp_path):
    """Exercise both native editor entry points against a moving profile list."""
    from harness import function
    from test_hud_button_style import run_c
    ui = (ROOT / "source/interface/player_ui.c").read_text()
    storage = (ROOT / "source/saved games/saved_game_files.c").read_text()
    run_c(tmp_path, r"""
#include <assert.h>
#include <string.h>
#include <wchar.h>
typedef int boolean;
enum { FALSE=0, TRUE=1, NONE=-1, _saved_game_file_type_player_profile=0,
 _saved_game_file_type_game_variant=1, MAXIMUM_NUMBER_OF_LOCAL_PLAYERS=1 };
#define TEST_FLAG(i,b) ((i)&8)
#define SET_FLAG(f,b,v) ((f)=0)
#define NUMBEROF(a) (sizeof(a)/sizeof((a)[0]))
#define ustrncmp wcsncmp
#define csmemcpy memcpy
#define csstrcmp strcmp
#define error(...)
#define mcc_ui_settings_profile_released() ((void)0)
#define player_ui_edit_profile_is_dirty() 1
#define player_ui_set_active_player_profile(...) ((void)0)
#define saved_game_file_remember_last_used_multiplayer_variant_directory(...) ((void)0)
struct player_profile { int color; };
struct game_variant { int flags; wchar_t human_readable_game_description[12]; };
struct draft {struct player_profile player;struct game_variant variant;};
static struct {long edit_profile_index; struct {struct draft original,current;} edit_profile;
 struct {long active_profile_index;} local_players[1];} player_ui_globals;
static struct {int current,original;} player_ui_edit_options;
static char edit_profile_directory[256];
static const char *directory;
static int kind,writes,clears;
static long last;
#define saved_game_file_get_type(i) kind
#define player_profile_get(i,p) 1
#define playlist_profile_get(i,p) 1
#define playlist_profile_get_options(i,o) (*(o)=17)
#define playlist_profile_new(...) 6
#define playlist_profile_create_with_options(...) 6
#define player_profile_save_checked(i,p) (last=(i),++writes,TRUE)
#define playlist_profile_save_with_options(i,p,o) (last=(i),++writes,TRUE)
#define clear_profile_edit_data() (++clears)
#include <stdio.h>
#define match_assert(...)
#define SAVED_GAME_FILE_INDEX_MEMORY_UNIT(i) 0
#define SAVED_GAME_FILE_INDEX_FILE_INDEX(i) (i)
#define NUMBER_OF_MEMORY_UNITS 1
#define MAXIMUM_ENUMERATED_SAVED_GAME_FILES_ANY_TYPE_PER_MEMORY_UNIT 16
#define csstrcasecmp _stricmp
struct enumerated_saved_game_file {char path[256];int type,read_only;};
static int get_nth_entry_in_mapfile(int unit,int index,struct enumerated_saved_game_file *file){
 if(!directory)return FALSE;
 file->type=kind;file->read_only=0;
 snprintf(file->path,sizeof(file->path),"D:\\blam.sav backups\\blam.lst\\%s\\%s",directory,kind?"BLAM.LST":"blam.sav");
 if(index==5)strcat(file->path,".old");
 if(index==6)memset(file->path,'x',sizeof(file->path));
 return TRUE;
}
""" + function(storage,"saved_game_file_get_path_to_enclosing_directory") + function(ui,"player_ui_begin_editing_profile") + function(ui,"player_ui_save_profile") + r"""
int main(void){
 for(kind=0;kind<2;kind++){
  writes=clears=0;
  directory="A";player_ui_begin_editing_profile(3);
  assert(player_ui_globals.edit_profile_index==3);
  char path[256];
  assert(saved_game_file_get_path_to_enclosing_directory(3,path));
  assert(!strcmp(path,"D:\\blam.sav backups\\blam.lst\\A\\"));
  assert(!saved_game_file_get_path_to_enclosing_directory(5,path)&&!path[0]);
  assert(!saved_game_file_get_path_to_enclosing_directory(6,path)&&!path[0]);
  assert(!saved_game_file_get_path_to_enclosing_directory(11,path)&&!path[0]);
  player_ui_globals.edit_profile.current.player.color=7;
  player_ui_edit_options.current=83;
  directory="B";assert(!player_ui_save_profile());
  directory=NULL;assert(!player_ui_save_profile());
  assert(!writes&&!clears&&player_ui_globals.edit_profile.current.player.color==7&&player_ui_edit_options.current==83);
  directory="A";player_ui_globals.edit_profile_index=2;
  assert(player_ui_save_profile()&&last==2&&writes==1&&clears==1);
  directory=NULL;player_ui_begin_editing_profile(3);
  assert(player_ui_globals.edit_profile_index==NONE&&!player_ui_save_profile()&&writes==1);
 }
 kind=1;directory=NULL;player_ui_begin_editing_profile(8);
 wcscpy(player_ui_globals.edit_profile.current.variant.human_readable_game_description,L"Copy");
 assert(player_ui_save_profile()&&player_ui_globals.edit_profile_index==6);
 return 0;
}
""")


def test_shifted_read_only_profile_slot(tmp_path):
    """A stale index must not open or remove the opposite kind of slot."""
    from harness import function
    from test_hud_button_style import run_c
    files = (SAVED / "saved_game_files.c").read_text()
    run_c(tmp_path, r"""
#include <assert.h>
typedef int boolean;
enum {FALSE=0, TRUE=1, _memory_unit_hard_drive=0, NUMBER_OF_MEMORY_UNITS=1,
 NUMBER_OF_SAVED_GAME_FILE_TYPES=2, MAXIMUM_ENUMERATED_SAVED_GAME_FILES_ANY_TYPE_PER_MEMORY_UNIT=4,
 MEMORY_UNIT_ROOT_PATH_SIZE=16, _saved_game_file_index_read_only_bit=0};
#define SAVED_GAME_FILE_INDEX_TYPE(i) ((i)>>1)
#define SAVED_GAME_FILE_INDEX_MEMORY_UNIT(i) 0
#define SAVED_GAME_FILE_INDEX_FILE_INDEX(i) 1
#define TEST_FLAG(i,b) ((i)&(1<<(b)))
#define match_assert(...)
#define error(...)
struct enumerated_saved_game_file { int type,read_only; };
struct file_reference {int unused;};
static struct {int memory_units_dirty;} saved_game_files_globals;
static struct enumerated_saved_game_file current;
static int opened,deleted,removed,notified;
#define get_nth_entry_in_mapfile(m,n,f) (*(f)=current,1)
#define file_reference_create_from_path(...) 1
#define file_open(...) (++opened,1)
#define XDeleteSaveGame(...) (++deleted,0)
#define remove_nth_entry_in_mapfile(...) (++removed,1)
#define player_ui_saved_game_file_removed(i) (++notified)
#define reset_last_player1_profile_index() ((void)0)
""" + function(files,"saved_game_file_open") + function(files,"delete_enumerated_saved_game_file") + r"""
int main(void){
 struct file_reference file;
 int type,ro;
 for(type=0;type<2;type++)for(ro=0;ro<2;ro++){
  int index=2*type+ro;
  current.type=type;current.read_only=ro;
  opened=deleted=removed=notified=0;
  assert(!saved_game_file_open(&file,index^1));
  assert(!delete_enumerated_saved_game_file(index^1));
  assert(!saved_game_file_open(&file,index^2));
  assert(!delete_enumerated_saved_game_file(index^2));
  assert(!opened&&!deleted&&!removed&&!notified);
  assert(saved_game_file_open(&file,index)&&opened==1);
  assert(delete_enumerated_saved_game_file(index));
  assert(deleted==!ro&&removed==1&&notified==1);
 }
 return 0;
}
"""
    )
