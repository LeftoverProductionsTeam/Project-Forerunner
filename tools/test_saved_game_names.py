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
