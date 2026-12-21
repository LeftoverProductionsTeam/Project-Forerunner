"""Real completion journal: profile/mission isolation and interrupted writes."""
import json
import re
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]


def run_c(tmp_path, code, journal=False):
    compiler = shutil.which('clang')
    if not compiler:
        pytest.skip('clang required')
    source = tmp_path / 'style.c'
    binary = tmp_path / 'style.exe'
    source.write_text(code)
    target = ['--target=i686-pc-windows-msvc'] if sys.platform == 'win32' and 'mingw' not in compiler.lower() else []
    backend = 'port/windows/src/win32_files.c' if sys.platform == 'win32' else 'port/linux/src/posix_files.c'
    files = ['-I', str(ROOT / 'port/linux/src'), str(ROOT / backend)] if journal else []
    result = subprocess.run([compiler, *target, '-std=gnu89', '-O1', *files, str(source), '-o', str(binary)],
                            capture_output=True, text=True)
    assert result.returncode == 0, result.stderr
    subprocess.run([str(binary)], check=True, timeout=10)


def journal_source(tmp_path):
    for i in range(3): (tmp_path/str(i)).mkdir()
    code = re.sub(r'^#include[^\n]*\n', '', (ROOT/'port/linux/game/mcc_progress.c').read_text(), flags=re.M)
    return r'''
#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>
#include "posix.h"
void platform_translate_path(char const *path,char *host,unsigned long size){snprintf(host,size,"%s",path);}
typedef int boolean;
#define TRUE 1
#define FALSE 0
#define NONE (-1)
#define _error_silent 0
typedef unsigned long DWORD;
#define INVALID_FILE_ATTRIBUTES ((DWORD)-1)
#define FILE_ATTRIBUTE_DIRECTORY 16
#define ERROR_FILE_NOT_FOUND 2
#define ERROR_PATH_NOT_FOUND 3
static DWORD GetFileAttributesA(const char *path){FILE *f=fopen(path,"rb");if(!f)return INVALID_FILE_ATTRIBUTES;fclose(f);return 0;}
static DWORD GetLastError(void){return ERROR_FILE_NOT_FOUND;}
static int CopyFileA(const char *from,const char *to,int exclusive){
 FILE *in,*out;int c;(void)exclusive;out=fopen(to,"rb");if(out){fclose(out);return 0;}
 in=fopen(from,"rb");if(!in)return 0;out=fopen(to,"wb");if(!out){fclose(in);return 0;}
 while((c=fgetc(in))!=EOF)fputc(c,out);fclose(in);return fclose(out)==0;
}
static short player_spawn_count=2;
static long profiles[4]={0,1,-1,-1};
static int warnings;
static long player_ui_get_active_player_profile_index(short player) {return profiles[player];}
static int player_profile_get_enclosing_directory_path(long profile,char *path) {
 if(profile<0||profile>1)return 0;
 snprintf(path,256,"%s/%ld/",TEST_ROOT,profile);return 1;
}
static int csstrcasecmp(const char *a,const char *b) {
 while(*a&&tolower((unsigned char)*a)==tolower((unsigned char)*b)){a++;b++;}
 return tolower((unsigned char)*a)-tolower((unsigned char)*b);
}
static void error(int severity,const char *format,...) {(void)severity;(void)format;warnings++;}
'''.replace('TEST_ROOT', json.dumps(tmp_path.as_posix())) + code


def test_completion_journal(tmp_path):
    run_c(tmp_path, journal_source(tmp_path) + r'''
static long size(const char *path) {FILE *f=fopen(path,"rb");long n;assert(f);fseek(f,0,SEEK_END);n=ftell(f);fclose(f);return n;}
int main(void) {
 const char *a="mcc_maps\\one\\a10",*b="mcc_maps\\two\\a10";
 char path[300],renamed[300],destination[300],original[300];FILE *f;unsigned char record[76]={0};unsigned checksum;int i;
 snprintf(original,sizeof(original),"%s/0/blam.sav",TEST_ROOT);
 snprintf(destination,sizeof(destination),"%s/2/",TEST_ROOT);
 assert(mcc_progress_copy(original,destination)); /* no companion leaves native rename untouched */
 assert(!mcc_progress_flags(0,a));
 mcc_progress_complete(a,1);
 assert(mcc_progress_flags(0,a)==2&&mcc_progress_flags(1,a)==2&&!mcc_progress_flags(0,b));
 assert(mcc_progress_flags(0,"mcc_maps\\ONE\\A10")==2);
 assert(mcc_progress_path(0,path)&&size(path)==76);
 mcc_progress_complete(a,1);assert(size(path)==76); /* replay is idempotent */
 profiles[1]=-1;mcc_progress_complete(a,3);
 assert(mcc_progress_flags(0,a)==10&&mcc_progress_flags(1,a)==2);
 mcc_progress_complete(b,2);assert(mcc_progress_flags(0,b)==4&&mcc_progress_flags(0,a)==10);
 assert(!mcc_progress_flags(0,"levels\\a10\\a10"));
 assert(!mcc_progress_save(0,"custom_maps\\a10",1));
 assert(!mcc_progress_save(0,a,-1)&&!mcc_progress_save(0,a,4));
 assert(!mcc_progress_save(-1,a,1));
 f=fopen(path,"ab");assert(f);fwrite("MCC1bad",1,7,f);fclose(f);
 assert(mcc_progress_flags(0,a)==10); /* prior good records survive a torn append */
 assert(!mcc_progress_save(0,a,2)&&size(path)==235);
 mcc_progress_complete(a,2);assert(warnings==1&&size(path)==235);
 strcpy(original,path);strcpy(strrchr(original,'/')+1,"blam.sav");
 snprintf(renamed,sizeof(renamed),"%s/2/",TEST_ROOT);
 assert(mcc_progress_copy(original,renamed)); /* rename preserves even a damaged tail */
 strcat(renamed,"mcc_completed.dat");assert(size(renamed)==235&&size(path)==235);
 assert(!mcc_progress_copy(original,destination)); /* exclusive copy refuses an existing companion */
 assert(size(path)==235); /* failure cannot delete the original */
 /* A checksum mismatch and unsupported version cannot manufacture badges. */
 assert(mcc_progress_path(1,path));f=fopen(path,"r+b");assert(f);fputc('X',f);fclose(f);
 assert(!mcc_progress_flags(1,a)&&!mcc_progress_save(1,a,1));
 f=fopen(path,"wb");assert(f);
 memcpy(record,"MCC1",4);strcpy((char*)record+4,a);record[68]=1;
 checksum=mcc_progress_checksum(record);for(i=0;i<4;i++)record[72+i]=(unsigned char)(checksum>>(8*i));
 for(i=0;i<4096;i++)assert(fwrite(record,1,76,f)==76);fclose(f);
 assert(mcc_progress_flags(1,a)==1&&!mcc_progress_save(1,a,2));
 assert(size(path)==4096*76);
 /* Exercise native locking and failed replacement before replaying a torn win. */
 {
  int lock; char temp[310]; unsigned char saved[76],check[76];
  f=fopen(path,"wb");assert(f);fclose(f);
  snprintf(temp,sizeof(temp),"%s.lock",path);
  lock=posix_gear_lock(temp);assert(lock>=0);
  assert(!mcc_progress_save(1,a,1)&&size(path)==0);
  posix_gear_unlock(lock);
  assert(mcc_progress_save(1,a,1));
  f=fopen(path,"rb");assert(f&&fread(saved,1,76,f)==76);fclose(f);
  f=fopen(path,"wb");assert(f&&fwrite(saved,1,71,f)==71);fclose(f);
  assert(!mcc_progress_save(1,b,1)&&!mcc_progress_save(1,a,3)&&size(path)==71);
  snprintf(temp,sizeof(temp),"%s.new",path);
  lock=posix_gear_lock(temp);assert(lock>=0);
#ifdef _WIN32
  assert(!mcc_progress_save(1,a,1)&&size(path)==71);
#endif
  posix_gear_unlock(lock);
  assert(mcc_progress_save(1,a,1)&&size(path)==76);
  f=fopen(path,"rb");assert(f&&fread(check,1,76,f)==76);fclose(f);
  assert(!memcmp(saved,check,76));
  assert(mcc_progress_save(1,b,3)&&size(path)==152);
  assert(mcc_progress_flags(1,a)==2&&mcc_progress_flags(1,b)==8);
 }
 return 0;
}
'''.replace('TEST_ROOT', json.dumps(tmp_path.as_posix())), journal=True)


def test_coop_guest_completion(tmp_path):
    from harness import function, read
    main = read('source/main/main.c')
    crc = read('source/memory/crc.c')
    code = journal_source(tmp_path) + r'''
typedef unsigned char byte;
#define match_assert(file,line,test) assert(test)
#define VALID_INDEX(i,n) ((unsigned)(i)<(n))
#define NUMBER_OF_GAME_DIFFICULTY_LEVELS 4
#define _game_connection_network_client 1
static struct network_game {
    struct { char name[64]; } map;
    unsigned char mcc_content_sha256[32];
    long number_of_games_played;
} session = {{"mcc_maps\\host\\one"}, {7}, 2};
static int guest, test_difficulty=2, firefight;
static const char *test_loaded="mcc_maps\\host\\one";
#define network_game_get_game() (&session)
#define game_connection() guest
#define network_coop_active() 1
#define game_in_progress() 1
#define game_difficulty_level_get() test_difficulty
#define mcc_cache_loaded_level() test_loaded
#define mcc_cache_scenario_type() 0
#define mcc_level_name(n) (!strncmp(n,"mcc_maps\\",9))
#define mcc_identity_local_name(n) (guest ? "mcc_maps\\local\\one" : (n))
#define stubbs_mode_active() 0
#define extraction_owns_map() 0
#define coop_enemies_firefight_active() 0
#define coop_enemies_authored_round() firefight
#define main_get_solo_level_from_name(name) NONE
#define main_coop_campaign_completion_code(level) 0
#define main_credit_coop_campaign_players(level) assert(0)
''' + crc[crc.index('struct crc_globals\n'):crc.index('#pragma pack(pop)')] + r'''
static struct crc_globals crc_globals;
'''
    for name in ('crc_new','build_crc_table','crc_checksum_buffer'):
        code += function(crc, name) + '\n'
    code += function(read('port/linux/game/mcc_package.c'), 'mcc_package_name') + '\n'
    for name in ('main_mcc_coop_completion_code','main_coop_campaign_complete'):
        code += function(main, name) + '\n'
    run_c(tmp_path, code + r'''
int main(void) {
    long won=main_mcc_coop_completion_code();
    assert(won);
    main_coop_campaign_complete(won);
    assert(!mcc_progress_flags(0,test_loaded));
    guest=1;
    main_coop_campaign_complete(won); /* still test_loaded under the wrong identity */
    assert(!mcc_progress_flags(0,test_loaded));
    test_loaded="mcc_maps\\local\\one";
    session.number_of_games_played++;
    main_coop_campaign_complete(won);
    session.number_of_games_played--;
    session.mcc_content_sha256[0]++;
    main_coop_campaign_complete(won);
    session.mcc_content_sha256[0]--;
    test_difficulty=1;main_coop_campaign_complete(won);test_difficulty=2;
    firefight=1;main_coop_campaign_complete(won);firefight=0;
    main_coop_campaign_complete(0);
    assert(!mcc_progress_flags(0,test_loaded) && !mcc_progress_flags(1,test_loaded));
    main_coop_campaign_complete(won);
    main_coop_campaign_complete(won);
    assert(mcc_progress_flags(0,test_loaded)==4 && mcc_progress_flags(1,test_loaded)==4);
    assert(!mcc_progress_flags(0,session.map.name));
    return 0;
}
''')
    for profile in ('0','1'):
        assert (tmp_path/profile/'mcc_completed.dat').stat().st_size == 76
