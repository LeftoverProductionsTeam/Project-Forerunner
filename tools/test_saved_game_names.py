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
enum { _saved_game_file_type_game_variant=1 };
struct enumerated_saved_game_file { char path[MAX_PATH]; WCHAR display_name[128]; int type; };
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


@pytest.mark.skipif(sys.platform != "win32", reason="Win64 native playlist storage")
def test_playlist_rename_rollback(tmp_path):
    """Real block, metadata and publish callbacks with simulated menu and TOML outcomes."""
    cc = shutil.which("clang")
    if not cc:
        pytest.skip("clang required")
    files = (ROOT / "source/saved games/saved_game_files.c").read_text()
    playlist = (ROOT / "source/saved games/playlist_profile.c").read_text()

    def body(source, declaration):
        start = source.index(declaration)
        return source[start:source.index("\n}", start)+2] + "\n"

    code = r'''
#include <windows.h>
#include <wchar.h>
#include <stdio.h>
#include <assert.h>
#include "posix.h"
#define NATIVE_ATOMIC_PLAYER_PROFILES
#define MAX_GAMENAME 128
#define MAXIMUM_FILENAME_LENGTH 259
#define MAXIMUM_SAVED_GAME_NAME_LENGTH 128
#define MEMORY_UNIT_ROOT_PATH_SIZE 16
#define MAXIMUM_ENUMERATED_SAVED_GAME_FILES_ANY_TYPE_PER_MEMORY_UNIT 10
#define SAVED_GAME_FILE_BLOCK_SIZE 4096
#define SAVED_GAME_FILE_INDEX_TYPE(i) 1
#define SAVED_GAME_FILE_INDEX_MEMORY_UNIT(i) 0
#define SAVED_GAME_FILE_INDEX_FILE_INDEX(i) 0
#define TEST_FLAG(i,b) (b)
#define _saved_game_file_index_valid_bit 1
#define _saved_game_file_index_read_only_bit 0
#define _memory_unit_hard_drive 0
#define _saved_game_file_type_game_variant 1
#define _saved_game_file_type_player_profile 0
#define match_assert(...)
#define error(...)
#define ustrlen wcslen
#define ustrncpy wcsncpy
#define ustrcmp wcscmp
#define csstrcasecmp _stricmp
#define csstrncpy strncpy
#define csstrncat strncat
#define wide_to_ascii(a,b,c) strcpy(b,".")
#define XDeleteSaveGame(...) (abort(),1)
#define mcc_progress_copy(...) FALSE
#define game_state_get_persistent_storage_filename() "unused"
struct enumerated_saved_game_file { int type,read_only; char path[260]; wchar_t display_name[128]; };
static struct enumerated_saved_game_file entry={1,0,"blam.lst",L"Original"};
static unsigned char playlist_profile_write_modes[16];
static int refuse_index,refuse_export,exports,playlist_profile_write_options;
static int get_nth_entry_in_mapfile(int a,int b,struct enumerated_saved_game_file *out){*out=entry;return 1;}
static int set_nth_entry_in_mapfile(int a,int b,struct enumerated_saved_game_file *in){
    if(refuse_index)return 0;entry=*in;return 1;
}
static void platform_translate_path(const char *p,char *out,unsigned long size){snprintf(out,size,"%s",p);}
static int XCreateSaveGame(const char *root,const wchar_t *name,int mode,int flags,char *dir,size_t n){
    wchar_t actual[128]={0};posix_ulong size;
    assert(mode==OPEN_EXISTING);
    if(!wcscmp(name,L"Taken")){strcpy(dir,"other/");return 0;}
    assert(posix_gear_read("SaveMeta.xbx",actual,sizeof(actual),&size)==1);
    dir[0]=0;return wcscmp(actual,name)!=0;
}
struct variant {wchar_t human_readable_game_description[32];};
struct playlist_profile_write_request {long playlist_profile_index;struct variant variant;};
static int playlist_profile_get_display_name(long i,wchar_t *out){wcscpy(out,entry.display_name);return 1;}
static int gametype_files_profile_saved(long i,const wchar_t *previous,struct variant *v,int *opts,const unsigned char *modes){
    assert(modes==playlist_profile_write_modes);
    assert(!wcscmp(previous,L"Original"));
    assert(!wcscmp(entry.display_name,v->human_readable_game_description));exports++;return !refuse_export;
}
''' + body(files,"static boolean saved_game_file_write_profile_block(") + \
        body(files,"static boolean saved_game_rename_profile(") + \
        body(files,"boolean synchronize_metadata_display_name_with_profile_name(") + \
        body(playlist,"static boolean playlist_profile_publish(") + r'''
int main(void){
    unsigned char original[4096]={41},next[4096]={42},readback[4096];
    struct playlist_profile_write_request request={0,{L"Taken"}};
    assert(posix_gear_replace("blam.lst",original,sizeof(original)));
    assert(posix_gear_replace("SaveMeta.xbx",L"Original",8*sizeof(wchar_t)));
    for(int i=0;i<4;i++){
        wchar_t title[128]={0};posix_ulong n;
        if(i)wcscpy(request.variant.human_readable_game_description,L"Changed");
        refuse_index=i==1;refuse_export=i==2;
        assert(saved_game_file_write_profile_block(1,0,next,playlist_profile_publish,&request)==(i==3));
        assert(exports==(i<2?0:i-1));
        assert(posix_gear_read("blam.lst",readback,sizeof(readback),&n)==1 && n==4096);
        assert(!memcmp(readback,i==3?next:original,n));
        assert(posix_gear_read("SaveMeta.xbx",title,sizeof(title),&n)==1);
        assert(!wcscmp(title,i==3?L"Changed":L"Original") && !wcscmp(entry.display_name,title));
    }
    return 0;
}
'''
    source = tmp_path / "rename.c"
    source.write_text(code)
    exe = tmp_path / "rename.exe"
    subprocess.run([cc, "-std=gnu99", "-I", str(ROOT / "port/linux/src"), str(source),
                    str(ROOT / "port/windows/src/win32_files.c"), "-o", str(exe)], check=True, timeout=30)
    subprocess.run([str(exe)], cwd=tmp_path, check=True, timeout=10)


@pytest.mark.skipif(sys.platform != "win32", reason="Windows native playlist storage")
def test_bound_playlist_rename(tmp_path):
    """Keep the assigned TOML stem when a native playlist changes title."""
    cc = shutil.which("clang")
    if not cc:
        pytest.skip("clang required")
    files = (ROOT / "port/linux/game/gametype_files.c").read_text()
    code = r'''
#include <assert.h>
#include <stdio.h>
#include <process.h>
#include <string.h>
#include <wchar.h>
#include "server_config.h"
#include "gametype_folder.h"
typedef int boolean;
#define TRUE 1
#define FALSE 0
#define NONE -1
#define MAX_GAMENAME 128
#define HALO_SERVER_BUILD 1
#include "gametype_files.h"
#define platform_log(...)
#define platform_folder(x) "."
struct game_variant {int score;};
struct game_variant_options {int unused;};
static int intervening_change;
static int checked_read(const char *dir,const char *stem,char *text,int size,int *absent){
    int change=intervening_change;
    intervening_change=0;
    if(change==1)
        assert(gametype_folder_write(dir,stem,"name = \"Private 50\"\nbase = \"oddball\"\nscore_limit = 55\n"));
    if(change==2)
        assert(gametype_folder_remove(dir,stem));
    int result=gametype_folder_read_checked(dir,stem,text,size,absent);
    /* Another editor opens the same preset after the publisher reads it. */
    if(change==3)
        assert(_spawnl(_P_WAIT, ".\\bound.exe", "bound.exe", "compete", (char *)0)==42);
    return result;
}
#define gametype_folder_read_checked checked_read
static const wchar_t *current;
static int deleted;
static boolean delete_enumerated_saved_game_file(long i){assert(i==0);deleted++;return TRUE;}
static boolean playlist_profile_get_display_name(long i,wchar_t *title){wcscpy(title,current);return TRUE;}
typedef unsigned char byte;
#define server_gametype_variant_capture_modes(g,m) ((void)(m))
static void server_gametype_variant_capture(const struct game_variant *variant,
    const struct game_variant_options *options,const char *title,struct server_gametype *game){
    char text[256],error[256];
    snprintf(text,sizeof(text),"name = \"%s\"\nbase = \"oddball\"\nscore_limit = %d\n",title,variant->score);
    assert(server_gametype_parse(text,strlen(text),game,error,sizeof(error)));
}
''' + files[files.index('/* ---------- constants'):files.index('static void gametype_title(')] + \
        files[files.index('void gametype_files_name('):files.index('long gametype_files_profile_find(')] + \
        files[files.index('boolean gametype_files_profile_saved('):files.index('/* Legacy game type files adapted')] + r'''
static int imported,existing;
#define server_gametype_opence_text(...) 0
#define gametype_title(...) ((void)0)
#define blam_import() ((void)0)
long gametype_files_profile_find(const char *name) {
    assert(!strcmp(name,"Revised"));
    return existing?0:NONE;
}
static int playlist_profile_get_with_options(long id,struct game_variant *v,struct game_variant_options *o){
    v->score=70;return 1;
}
static void gametype_build(const struct server_gametype *game,const char *name,struct game_variant *v,
                           struct game_variant_options *o){v->score=game->values[SERVER_GAMETYPE_SCORE_LIMIT];}
static long profile_write(const struct server_gametype *game,const char *name){
    if(!strcmp(name,"Private 50")){assert(game->values[SERVER_GAMETYPE_SCORE_LIMIT]==60);return 0;}
    assert(!strcmp(name,"Revised") && game->values[SERVER_GAMETYPE_SCORE_LIMIT]==70);
    imported++;return 0;
}
''' + files[files.index('enum gametype_save_result gametype_files_save('):files.index('boolean gametype_files_profile_writable(')] + r'''
''' + files[files.index('void gametype_files_import('):files.index('long gametype_files_opence_count(')] + r'''
static void reload(const char *title,int score){
    char text[GAMETYPE_FOLDER_TEXT_SIZE],error[256],names[4][GAMETYPE_FOLDER_NAME_SIZE];
    struct server_gametype parsed;
    assert(gametype_folder_list(".",names,4)==1 && !strcmp(names[0],"custom_slot"));
    int n=gametype_folder_read(".",names[0],text,sizeof(text));
    assert(n>0 && profile_rules_parse(text,n,&parsed,error,sizeof(error)));
    assert(!strcmp(parsed.title,title) && parsed.values[SERVER_GAMETYPE_SCORE_LIMIT]==score);
    memset(gametype_sources,0,sizeof(gametype_sources));
    source_remember(parsed.title,names[0],text,n);
}
int main(int argc,char **argv){
    struct game_variant mode={60};
    const char *source="name = \"Private 50\"\nbase = \"oddball\"\nscore_limit = 50\n";
    if(argc==2){
        assert(!strcmp(argv[1],"compete"));
        struct server_gametype other;
        current=L"Private 50";
        mode.score=85;
        reload("Private 50",50);
        server_gametype_variant_capture(&mode,NULL,"Private 50",&other);
        assert(gametype_files_save(&other,"Private 50")==GAMETYPE_SAVE_CONFLICT);
        assert(!gametype_files_profile_delete(0) && !deleted);
        reload("Private 50",50);
        return 42;
    }
    if(!gametype_folder_create(".","custom_slot",source)){
        gametype_files_import();
        assert(imported==1);
        existing=1;
        gametype_files_import();
        assert(imported==1);
        reload("Revised",70);
        current=L"Revised";
        int busy=gametype_folder_lock(".");
        assert(busy>=0 && !gametype_files_profile_delete(0) && !deleted);
        gametype_folder_unlock(busy);
        reload("Revised",70);
        assert(gametype_files_profile_delete(0) && deleted==1);
        assert(!fopen("custom_slot.toml","rb"));
        return 0;
    }
    assert(!rename("custom_slot.toml","CUSTOM_SLOT.toml"));
    assert(!gametype_folder_create(".","custom_slot","cannot overwrite"));
    assert(!rename("CUSTOM_SLOT.toml","custom_slot.toml"));
    reload("Private 50",50);
    struct server_gametype edit;
    server_gametype_variant_capture(&mode,NULL,"Private 50",&edit);
    intervening_change=1;
    assert(gametype_files_save(&edit,"Private 50")==GAMETYPE_SAVE_CONFLICT);
    reload("Private 50",55);
    intervening_change=2;
    assert(gametype_files_save(&edit,"Private 50")==GAMETYPE_SAVE_CONFLICT);
    assert(gametype_folder_create(".","custom_slot",source));
    reload("Private 50",50);
    intervening_change=3;
    assert(gametype_files_save(&edit,"Private 50")==GAMETYPE_SAVE_OK);
    assert(!intervening_change);
    reload("Private 50",60);
    current=L"Private 60";
    source_remember("Private 60","reserved",source,strlen(source));
    assert(!gametype_files_profile_saved(0,L"Private 50",&mode,NULL,NULL));
    reload("Private 50",60);
    assert(gametype_files_profile_saved(0,L"Private 50",&mode,NULL,NULL));
    assert(!gametype_sources[source_slot("Private 50")].stem[0]);
    current=L"Revised";mode.score=70;
    assert(gametype_files_profile_saved(0,L"Private 60",&mode,NULL,NULL));
    reload("Revised",70);
    assert(gametype_folder_write(".","custom_slot",source));
    current=L"Conflict";
    assert(!gametype_files_profile_saved(0,L"Revised",&mode,NULL,NULL));
    reload("Private 50",50);
    current=L"Revised";
    assert(gametype_files_profile_saved(0,L"Private 50",&mode,NULL,NULL));
    return 0;
}
'''
    source = tmp_path / "bound.c"
    source.write_text(code)
    exe = tmp_path / "bound.exe"
    subprocess.run([cc, "-std=gnu99", "-O1", "-Iport/linux/game", "-Iport/linux/src",
                    "-Iserver/src", str(source), "server/src/server_config.c", "server/src/command_line.c",
                    "port/linux/src/gametype_folder.c", "port/windows/src/win32_files.c", "-o", str(exe)],
                   cwd=ROOT, check=True, timeout=30)
    for _ in range(2):
        subprocess.run([str(exe)], cwd=tmp_path, check=True, timeout=10)


@pytest.mark.skipif(sys.platform != "win32", reason="Windows profile metadata")
def test_metadata_identity_and_failed_creation(tmp_path):
    cc = shutil.which("clang")
    if not cc:
        pytest.skip("clang required")
    api = (ROOT / "port/linux/src/xbox_xapi.c").read_text()
    source, exe = tmp_path / "metadata.c", tmp_path / "metadata.exe"
    source.write_text(r'''
#include <windows.h>
#include <stdio.h>
#include <wchar.h>
#include <assert.h>
#define MAX_GAMENAME 128
''' + api[api.index('#define SAVE_DATA_DIRECTORY'):api.index('/* A PC profile')] + r'''
static int made,removed;
static BOOL save_find_named(LPCSTR root,LPCWSTR name,char *dir) {return FALSE;}
#define GetFileAttributesA(p) INVALID_FILE_ATTRIBUTES
#define CreateDirectoryA(p,s) (++made)
#define RemoveDirectoryA(p) (++removed,SetLastError(ERROR_DIR_NOT_EMPTY),TRUE)
static HANDLE fail_open(DWORD mode) {
    assert(mode==CREATE_NEW);
    SetLastError(ERROR_ACCESS_DENIED);
    return INVALID_HANDLE_VALUE;
}
#define CreateFileA(a,b,c,d,e,f,g) fail_open(e)
''' + api[api.index('DWORD WINAPI XCreateSaveGame'):api.index('static void delete_tree')] + r'''
static void check(const void *value, size_t bytes, int expected) {
    WCHAR readback[128];
    FILE *file=fopen(SAVE_META_FILE,"wb");assert(file);
    assert(fwrite(value,1,bytes,file)==bytes && !fclose(file));
    assert(!!save_read_name("",readback,128)==expected);
    if(expected) assert(wcslen(readback)*sizeof(WCHAR)==bytes && !memcmp(value,readback,bytes));
}
int main(void) {
    WCHAR long_name[129];
    char path[MAX_PATH];
    for(int i=0;i<129;i++)long_name[i]='A';
    check(L"Pilot",10,1);check(L"Pilot",0,0);check(L"Pilot",9,0);
    check(L"Pilot\0Bravo",22,0);
    check(long_name,254,1);check(long_name,256,0);check(long_name,258,0);
    assert(XCreateSaveGame(".",L"Pilot",CREATE_NEW,0,path,2)==ERROR_INSUFFICIENT_BUFFER);
    assert(!made && !removed);
    assert(XCreateSaveGame(".",L"Pilot",CREATE_NEW,0,path,sizeof(path))==ERROR_ACCESS_DENIED);
    assert(made==3 && removed==1);
    return 0;
}
''')
    subprocess.run([cc, "-std=gnu99", str(source), "-o", str(exe)], check=True, timeout=30)
    subprocess.run([str(exe.resolve())], cwd=tmp_path, check=True, timeout=5)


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
