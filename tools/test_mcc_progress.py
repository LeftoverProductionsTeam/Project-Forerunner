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


def journal_source(tmp_path, single=False):
    if not single:
        for i in range(3): (tmp_path/str(i)).mkdir()
    code = re.sub(r'^#include[^\n]*\n', '', (ROOT/'port/linux/game/mcc_progress.c').read_text(), flags=re.M)
    harness = r'''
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
'''
    if single:
        harness = harness.replace('"%s/%ld/",TEST_ROOT,profile', '"%s/",TEST_ROOT')
    return harness.replace('TEST_ROOT', json.dumps(tmp_path.resolve().as_posix())) + code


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
 assert(size(path)==76); /* new difficulty uses the original mission mask */
 assert(mcc_progress_flags(0,a)==10&&mcc_progress_flags(1,a)==2);
 mcc_progress_complete(b,2);assert(mcc_progress_flags(0,b)==4&&mcc_progress_flags(0,a)==10);
 assert(!mcc_progress_flags(0,"levels\\a10\\a10"));
 assert(!mcc_progress_save(0,"custom_maps\\a10",1));
 assert(!mcc_progress_save(0,a,-1)&&!mcc_progress_save(0,a,4));
 assert(!mcc_progress_save(-1,a,1));
 f=fopen(path,"ab");assert(f);fwrite("MCC1bad",1,7,f);fclose(f);
 assert(mcc_progress_flags(0,a)==10); /* prior good records survive a torn append */
 assert(!mcc_progress_save(0,a,2)&&size(path)==159);
 mcc_progress_complete(a,2);assert(warnings==1&&size(path)==159);
 strcpy(original,path);strcpy(strrchr(original,'/')+1,"blam.sav");
 snprintf(renamed,sizeof(renamed),"%s/2/",TEST_ROOT);
 assert(mcc_progress_copy(original,renamed)); /* rename preserves even a damaged tail */
 strcat(renamed,"mcc_completed.dat");assert(size(renamed)==159&&size(path)==159);
 assert(!mcc_progress_copy(original,destination)); /* exclusive copy refuses an existing companion */
 assert(size(path)==159); /* failure cannot delete the original */
 /* A checksum mismatch and unsupported version cannot manufacture badges. */
 assert(mcc_progress_path(1,path));f=fopen(path,"r+b");assert(f);fputc('X',f);fclose(f);
 assert(!mcc_progress_flags(1,a)&&!mcc_progress_save(1,a,1));
 f=fopen(path,"wb");assert(f);
 memcpy(record,"MCC1",4);strcpy((char*)record+4,a);record[68]=1;
 checksum=mcc_progress_checksum(record);for(i=0;i<4;i++)record[72+i]=(unsigned char)(checksum>>(8*i));
 for(i=0;i<4096;i++)assert(fwrite(record,1,76,f)==76);fclose(f);
 assert(mcc_progress_flags(1,a)==1);
 assert(mcc_progress_save(1,a,2)&&mcc_progress_flags(1,a)==5);
 assert(mcc_progress_save(1,a,1)&&mcc_progress_save(1,a,3));
 assert(mcc_progress_flags(1,a)==15&&!mcc_progress_flags(1,b));
 assert(size(path)==4096*76);
 assert(mcc_progress_save(1,b,2)&&mcc_progress_flags(1,b)==4);
 assert(mcc_progress_flags(1,a)==15&&size(path)==4096*76);
 /* Only the first and last records refer to the same mission. */
 f=fopen(path,"wb");assert(f);
 for(i=0;i<4096;i++){
  memset(record+4,0,64);
  if(i==0||i==4095)strcpy((char*)record+4,i?a:"mcc_maps\\ONE\\A10");
  else snprintf((char*)record+4,64,"mcc_maps\\other\\%d",i);
  record[68]=i==0?8:2;
  checksum=mcc_progress_checksum(record);
  {int j;for(j=0;j<4;j++)record[72+j]=(unsigned char)(checksum>>(8*j));}
  assert(fwrite(record,1,76,f)==76);
 }
 fclose(f);
 /* Never replace a damaged full journal or lose a win on failed commit. */
 f=fopen(path,"r+b");assert(f&&!fseek(f,-1,SEEK_END));fputc(record[75]^1,f);fclose(f);
 assert(!mcc_progress_save(1,b,2)&&!mcc_progress_flags(1,b));
 f=fopen(path,"r+b");assert(f&&!fseek(f,-1,SEEK_END));assert(fgetc(f)==(record[75]^1));
 assert(!fseek(f,-1,SEEK_END));fputc(record[75],f);fclose(f);
#ifdef _WIN32
 {
  char temp[310];int lock;
  snprintf(temp,sizeof(temp),"%s.new",path);
  lock=posix_gear_lock(temp);assert(lock>=0);
  assert(!mcc_progress_save(1,b,2)&&!mcc_progress_flags(1,b)&&mcc_progress_flags(1,a)==10);
  posix_gear_unlock(lock);
 }
#endif
 assert(mcc_progress_save(1,b,2)&&size(path)==4096*76);
 assert(mcc_progress_flags(1,a)==10&&mcc_progress_flags(1,b)==4);
 assert(!mcc_progress_save(1,"mcc_maps\\next\\a10",0));
 assert(mcc_progress_flags(1,"mcc_maps\\other\\4094")==2&&size(path)==4096*76);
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


def test_replayed_torn_completion(tmp_path):
    run_c(tmp_path, journal_source(tmp_path, single=True) + r'''
int main(void) {
 const char *a="mcc_maps\\one\\a10",*b="mcc_maps\\two\\a10";
 char path[300]; unsigned char record[76],pair[152]; FILE *f;
 assert(mcc_progress_path(0,path) && mcc_progress_save(0,a,1));
 f=fopen(path,"rb");assert(f&&fread(record,1,76,f)==76);fclose(f);
 f=fopen(path,"ab");assert(f&&fwrite(record,1,71,f)==71);fclose(f);
 /* An already earned difficulty must not hide an unfinished replay. */
 assert(!mcc_progress_save(0,b,1));
 assert(mcc_progress_save(0,a,1));
 f=fopen(path,"rb");assert(f&&fread(pair,1,152,f)==152&&fgetc(f)==EOF);fclose(f);
 assert(!memcmp(record,pair,76)&&!memcmp(record,pair+76,76));
 assert(mcc_progress_save(0,b,1)&&mcc_progress_flags(0,b)==2);
 return 0;
}
''', journal=True)


def guest_source(tmp_path, single=False):
    from harness import function, read
    main = read('source/main/main.c')
    crc = read('source/memory/crc.c')
    code = journal_source(tmp_path, single=single) + r'''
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
static int guest, test_difficulty=2, firefight, in_game=1, cooperative=1, extraction;
static const char *test_loaded="mcc_maps\\host\\one";
#define network_game_get_game() (&session)
#define game_connection() guest
#define network_coop_active() cooperative
#define game_in_progress() in_game
#define game_difficulty_level_get() test_difficulty
#define mcc_cache_loaded_level() test_loaded
#define mcc_cache_scenario_type() 0
#define mcc_level_name(n) (!strncmp(n,"mcc_maps\\",9))
#define mcc_identity_local_name(n) (guest ? "mcc_maps\\local\\one" : (n))
#define stubbs_mode_active() 0
#define extraction_owns_map() extraction
#define coop_enemies_firefight_active() 0
#define coop_enemies_authored_round() firefight
#define NUMBER_OF_SINGLE_PLAYER_LEVELS 10
#define main_get_solo_level_from_name(name) (!strcmp(name,"a10") ? 0 : !strcmp(name,"a30") ? 1 : NONE)
static int stock_wins;
#define main_credit_coop_campaign_players(level) (assert((level)==0),++stock_wins)
''' + crc[crc.index('struct crc_globals\n'):crc.index('#pragma pack(pop)')] + r'''
static struct crc_globals crc_globals;
'''
    for name in ('crc_new','build_crc_table','crc_checksum_buffer'):
        code += function(crc, name) + '\n'
    code += function(read('port/linux/game/mcc_package.c'), 'mcc_package_name') + '\n'
    for name in ('main_coop_campaign_completion_code','main_mcc_coop_completion_code','main_coop_switch_marker','main_coop_recover_credit','main_coop_campaign_complete'):
        code += function(main, name) + '\n'
    return code


def test_coop_guest_completion(tmp_path):
    code = guest_source(tmp_path)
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
    /* A late packet during teardown or a mode change cannot grant credit. */
    in_game=0;main_coop_campaign_complete(won);in_game=1;
    cooperative=0;main_coop_campaign_complete(won);cooperative=1;
    extraction=1;main_coop_campaign_complete(won);extraction=0;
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
    assert(mcc_progress_menu_flags(0,test_loaded,100)==4);
    test_difficulty=3;
    main_coop_campaign_complete(won); /* old difficulty cannot grant a new badge */
    assert(mcc_progress_menu_flags(0,test_loaded,101)==4);
    main_coop_campaign_complete(main_mcc_coop_completion_code());
    assert(mcc_progress_menu_flags(0,test_loaded,102)==12);
    assert(mcc_progress_flags(1,test_loaded)==12);
    return 0;
}
''', journal=True)
    for profile in ('0','1'):
        assert (tmp_path/profile/'mcc_completed.dat').stat().st_size == 76



def coop_handlers(tmp_path, native=False):
    from harness import read, function
    client = read('source/networking/network_client_message_handler.c')
    code = guest_source(tmp_path, single=True)
    code += re.search(r'^struct message_server_game_over\s*\{[^}]+\};',read('source/networking/network_messages.h'),re.M).group(0)
    code += re.search(r'^struct message_server_switch_to_pregame\s*\{[^}]+\};',client,re.M).group(0)
    code += r'''
typedef unsigned short word;
struct network_game_client {int state;};
struct transport_address {int host;};
enum { _network_game_client_state_ingame=1, _network_game_client_state_postgame,
       _message_server_game_over=23, _network_game_packet_class_ingame=4,
       _message_server_switch_to_pregame=30, NETWORK_GAME_MESSAGE_VERSION=1, _network_game_packet_class_postgame=6 };
static long wire;
static int decoded=1, transitions;
#define network_event(...) ((void)0)
#define network_game_client_address_matches_server(c,s) ((s)->host)
#define global_network_game_server_get() (guest ? NULL : &session)
#define network_game_client_get_state(c,p) ((c)->state)
#ifndef CAMPAIGN_NATIVE_CODEC
#define decode_network_game_message(out,data,size,...) (--*(size),(out)->campaign_completion=wire,decoded)
#endif
#define network_game_client_switch_to_postgame(c) ((c)->state=_network_game_client_state_postgame)
#define network_game_client_switch_to_pregame(c) (assert((c)->state==_network_game_client_state_postgame),++transitions,(c)->state=0,1)
'''
    code += function(client,'network_game_client_handle_message_server_game_over') + '\n'
    code += function(client,'network_game_client_handle_message_server_switch_to_pregame')
    if native:
        # Reuse the wire driver's capture buffer and engine support functions.
        driver = read('tools/tests/network_messages_test.c').split('/* ---------- the test */')[0]
        code = '#define CAMPAIGN_NATIVE_CODEC\n' + driver + '\n#define error journal_error\n' + code
    return code


def campaign_codec_source(tmp_path):
    # Link with the packet objects from test_network_messages and the Win32
    # journal backend. Run first without arguments, then with "reopen".
    return coop_handlers(tmp_path, native=True) + r'''
static struct network_game_client c={1};
static struct transport_address addr={1};
static int send_result(int lobby, long credit, const unsigned char *tail, short length) {
    word msg[7]={0};
    assert(create_network_game_message_with_tail_bytes(lobby ? 30 : 23,
        &credit, sizeof(credit), tail, length));
    assert(captured_size+sizeof(word)<=sizeof(msg));
    memcpy(msg+1,captured,captured_size);
    return lobby ?
        network_game_client_handle_message_server_switch_to_pregame(&c,msg,captured_size+sizeof(word),&addr) :
        network_game_client_handle_message_server_game_over(&c,msg,captured_size+sizeof(word),&addr);
}
int main(int argc, char **argv) {
    unsigned char tag[]={ 'F','R',0,0,0,1 };
    long won;
    player_spawn_count=1;guest=1;test_loaded="mcc_maps\\local\\one";
    if (argc==2 && !strcmp(argv[1],"reopen")) {
        assert(mcc_progress_flags(0,test_loaded)==12 && !warnings);
        return 0;
    }
    assert(sizeof(long)==4 && !mcc_progress_flags(0,test_loaded));
    initialize_network_game_packets();
    won=main_mcc_coop_completion_code();
    assert(won && send_result(0,won,NULL,0));
    assert(!send_result(1,won^4,NULL,0) && c.state==2 && !transitions);
    assert(send_result(1,won,NULL,0) && transitions==1 && mcc_progress_flags(0,test_loaded)==4);
    c.state=1;test_difficulty=3;++session.number_of_games_played;
    assert(!send_result(0,won,NULL,0) && c.state==1);
    assert(send_result(1,main_mcc_coop_completion_code(),NULL,0) && transitions==2);
    assert(mcc_progress_flags(0,test_loaded)==12 && !warnings);
    strcpy(session.map.name,"a10");c.state=1;
    assert(!send_result(0,0x46524303L,tag,6) && !stock_wins && c.state==1);
    tag[5]=3;
    assert(!send_result(0,0x46524303L,tag,1) && !stock_wins && c.state==1);
    assert(send_result(0,0x46524303L,tag,6) && stock_wins==1);
    assert(!send_result(1,0x43000203L,NULL,0) && transitions==2 && c.state==2);
    assert(send_result(1,0x43000303L,NULL,0) && transitions==3 && stock_wins==1);
    return 0;
}
'''


def test_coop_missing_game_over(tmp_path):
    code = coop_handlers(tmp_path)
    run_c(tmp_path, code + r'''
int main(void) {
    struct network_game_client c={1};
    struct transport_address addr={1};
    word msg[7]={0};
    unsigned char *tag=(unsigned char *)msg+7;
    long won=main_mcc_coop_completion_code();
    player_spawn_count=1;guest=1;test_loaded="mcc_maps\\local\\one";
#define deliver() network_game_client_handle_message_server_switch_to_pregame(&c,msg,8,&addr)
    assert(won && !deliver());
    wire=won;addr.host=0;deliver();addr.host=1;
#define finish(n) network_game_client_handle_message_server_game_over(&c,msg,n,&addr)
    /* The native frame is two header bytes plus the six codec bytes.
     * Even a permissive decoder must not accept a truncated completion. */
    for (short bytes=0; bytes<8; ++bytes) {
        assert(!finish(bytes));
        assert(!network_game_client_handle_message_server_switch_to_pregame(&c,msg,bytes,&addr));
        assert(c.state==1 && !transitions);
    }
    decoded=0;assert(!finish(8));assert(!deliver());decoded=1;
    ++session.number_of_games_played;
    assert(!finish(8) && c.state==1 && !deliver());
    --session.number_of_games_played;
    assert(!transitions && c.state==1 && !mcc_progress_flags(0,test_loaded));
    assert(deliver() && transitions==1 && mcc_progress_flags(0,test_loaded)==4);
    deliver();assert(transitions==1);
    c.state=_network_game_client_state_postgame;test_difficulty=3;
    assert(!deliver() && c.state==2 && transitions==1);
    wire=main_mcc_coop_completion_code();
    assert(deliver() && transitions==2 && mcc_progress_flags(0,test_loaded)==4);
    strcpy(session.map.name,"a30");c.state=1;
    wire=0x43000203L; /* a10, third round, Legendary from pregame_load */
    assert(!deliver()); /* different stock mission */
    strcpy(session.map.name,"a10");
    ++session.number_of_games_played;assert(!deliver());--session.number_of_games_played;
    firefight=1;assert(!deliver());firefight=0;
    test_difficulty=2;assert(!deliver());test_difficulty=3;
    assert(!stock_wins && transitions==2 && c.state==1);
    assert(deliver() && stock_wins==1 && transitions==3);
    deliver();assert(stock_wins==1 && transitions==3);
    c.state=1;wire=0x46524313L;
    assert(!finish(8) && c.state==1 && stock_wins==1);
    wire=0x46524302L;
    assert(!finish(8) && c.state==1 && stock_wins==1);
    wire=0x46524303L;
    decoded=0;assert(!finish(8) && c.state==1);decoded=1;
    memcpy(tag,"FR\0\0\0\1",6);
    for(short size=9;size<=14;size++)
        assert(!finish(size) && c.state==1 && stock_wins==1);
    tag[5]=2;
    assert(finish(14) && stock_wins==2 && c.state==_network_game_client_state_postgame);
    wire=0x43000103L;
    assert(!deliver() && c.state==2 && transitions==3);
    wire=0x43000203L;
    assert(deliver() && stock_wins==2 && transitions==4);
    guest=0;c.state=1;++session.number_of_games_played;wire=0x46524303L;
    tag[5]=1;assert(!finish(14) && c.state==1);
    tag[5]=2;assert(finish(14) && c.state==2);
    wire=0x43000203L;assert(deliver() && transitions==5 && stock_wins==2);
    guest=1;--session.number_of_games_played;
    c.state=1;wire=0x46524303L;assert(finish(8) && stock_wins==3 && c.state==2);
    c.state=1;wire=0;
    assert(finish(8) && c.state==2 && stock_wins==3);
    c.state=1;wire=123;
    assert(finish(8) && c.state==2 && stock_wins==3);
    return 0;
}
''',journal=True)


def test_completion_uses_loaded_package(tmp_path):
    source = (ROOT / 'port/linux/game/mcc_main.c').read_text()
    won = source[source.index('boolean mcc_main_campaign_won('):source.index('boolean mcc_main_map_completed(')]
    run_c(tmp_path, journal_source(tmp_path, single=True) + r'''
#include <assert.h>
#include <string.h>
#include <stddef.h>
enum { _game_connection_network_server = 2, _game_connection_network_client };
static int role, difficulty = 2, advances, lobby, ordered = 1;
static int dedicated, resets;
#define halo_server_mode() dedicated
#define main_mcc_coop_completion_code() 0x4d123456L
static void network_game_server_port_cooperative_won(const char *next, long credit) {
    assert(dedicated && !next && credit == 0x4d123456L);
    resets++;
}
static const char *loaded = "mcc_maps\\local_pack\\first";
#define game_connection() role
#define mcc_cache_tags_loaded() 1
#define mcc_cache_scenario_type() 0
#define mcc_cache_loaded_level() loaded
#define mcc_maps_campaign_order(name) (ordered && !strcmp(name, loaded))
#define game_difficulty_level_get() difficulty
#define error(...) ((void)0)
#define mcc_error_text(...) assert(0)
#define display_error_text_deferred(...) assert(0)
#define main_goto_main_menu() assert(0)
#define main_disallow_persistent_storage() ((void)0)
static int mcc_maps_next_mission(const char *name, char *next) {
    assert(!strcmp(name, loaded)); strcpy(next, "second"); return 1;
}
static void main_set_map_name(const char *next) {assert(!strcmp(next,"second")); advances++;}
static void mcc_ui_network_campaign_won(const char *next) {assert(!strcmp(next,"script")); lobby++;}
''' + won + r'''
int main(void) {
    player_spawn_count = 1;
    assert(!mcc_progress_menu_flags(0, loaded, 100));
    assert(mcc_main_campaign_won(NULL));
    assert(mcc_progress_menu_flags(0, loaded, 100) == 4);
    difficulty = 3;
    role = _game_connection_network_server;
    assert(mcc_main_campaign_won("script"));
    assert(mcc_progress_menu_flags(0, loaded, 101) == 12);
    assert(!mcc_progress_menu_flags(0, "mcc_maps\\other_pack\\first", 101));
    difficulty = 1;
    role = _game_connection_network_client;
    assert(mcc_main_campaign_won(NULL));
    assert(mcc_progress_menu_flags(0, loaded, 102) == 12 && !warnings);
    /* A guest's manifest preference must never trigger the local menu
       while the host is advancing. No guest credit before the host packet. */
    ordered = 0;
    assert(mcc_main_campaign_won(NULL));
    assert(mcc_main_campaign_won("script"));
    role = 0;
    assert(!mcc_main_campaign_won(NULL));
    role = _game_connection_network_server;
    assert(!mcc_main_campaign_won(NULL));
    assert(mcc_progress_flags(0, loaded) == 12 && !warnings);
    /* Dedicated rotation owns the next pick. Never advertise an interim
       manifest or scripted map, pause for a host UI, or write a local badge. */
    ordered = dedicated = 1;
    assert(mcc_main_campaign_won(NULL));
    assert(mcc_main_campaign_won("script"));
    assert(resets == 2 && lobby == 1 && advances == 1);
    assert(mcc_progress_flags(0, loaded) == 12 && !warnings);
    loaded = NULL;
    assert(!mcc_main_campaign_won(NULL));
    assert(advances == 1 && lobby == 1);
    return 0;
}
''', journal=True)


def test_stock_campaign_profile_workers(tmp_path):
    if sys.platform != 'win32':
        pytest.skip('Windows worker handles required')
    from harness import read, function, structure
    threads = read('source/bungie_net/common/thread_win32.c')
    profile = read('source/saved games/player_profile.c')
    files = read('source/saved games/saved_game_files.c')
    code = r'''
#include <windows.h>
#include <assert.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "posix.h"
typedef unsigned short word;
#define FLAG(n) (1u<<(n))
#define TEST_FLAG(x,n) ((x)&FLAG(n))
#define match_assert(file,line,x) assert(x)
#define match_vassert(file,line,x,msg) assert(x)
#define csmemcpy memcpy
#define csmemset memset
#define error(...) ((void)0)
''' + threads[threads.index('enum\n{'):threads.index('boolean create_mutex(')] + function(threads,'get_thread_from_pool') + r'''
struct player_profile { byte prefix[28]; unsigned char single_player_map_flags[10]; int player_name, last_single_player_map_played; };
struct player_profile_file_block { struct player_profile profile; byte checksum[512-sizeof(struct player_profile)]; };
''' + structure(profile,'player_profile_write_request') + structure(profile,'player_profile_runtime_globals') + r'''
static struct player_profile_runtime_globals player_profile_globals;
static struct player_profile active[2];
static int difficulty, requests[2];
enum { MAXIMUM_NUMBER_OF_LOCAL_PLAYERS=2, NUMBER_OF_SINGLE_PLAYER_LEVELS=10,
       NUMBER_OF_GAME_DIFFICULTY_LEVELS=4, NONE=-1 };
#define game_difficulty_level_get() difficulty_value()
static int difficulty_value(void) {return difficulty;}
#define player_ui_get_active_player_profile_index(i) ((i)|4)
#define player_ui_get_active_player_profile(i,p) (*(p)=active[i])
#define player_ui_set_active_player_profile(i,j,p) (active[i]=*(p))
#define saved_game_files_take_mutex() 1
#define saved_game_files_release_mutex() ((void)0)
#define saved_game_file_generate_checksum(...) ((void)0)
#define synchronize_metadata_display_name_with_profile_name(...) 1
#define NATIVE_ATOMIC_PLAYER_PROFILES
#define SAVED_GAME_FILE_BLOCK_SIZE 512
#define MAXIMUM_ENUMERATED_SAVED_GAME_FILES_ANY_TYPE_PER_MEMORY_UNIT 2
#define SAVED_GAME_FILE_INDEX_TYPE(i) 0
#define SAVED_GAME_FILE_INDEX_MEMORY_UNIT(i) 0
#define SAVED_GAME_FILE_INDEX_FILE_INDEX(i) ((i)&1)
#define _saved_game_file_index_valid_bit 2
#define _saved_game_file_index_read_only_bit 3
#define _memory_unit_hard_drive 0
#define _saved_game_file_type_player_profile 0
struct enumerated_saved_game_file {int type,read_only;char path[64];};
static const char *paths[]={"slot0.sav","slot1.sav"};
static int get_nth_entry_in_mapfile(int device,int i,struct enumerated_saved_game_file *f){
    requests[i]++;
    Sleep(5);
    f->type=f->read_only=0;
    strcpy(f->path,paths[i]);
    return 1;
}
static void platform_translate_path(const char *p,char *out,unsigned long size){snprintf(out,size,"%s",p);}
''' + function(files,'saved_game_file_write_profile_block') + function(files,'saved_game_file_write_player_profile') + r'''
static void verify(int slot, int first, int second, int third) {
    byte block[512]={0};
    posix_ulong n;
    assert(posix_gear_read(paths[slot],block,sizeof(block),&n)==1 && n==512);
    assert(block[28]==first && block[29]==second && block[30]==third);
}
''' + '\n'.join(function(profile,n) for n in ('player_profile_flush','player_profile_write_thread_proc','player_profile_save_checked','player_profile_write',
        'player_profile_save_campaign_level_completed','player_profiles_dispose')) + r'''
static struct { struct { long active_profile_index; struct player_profile profile; } local_players[1]; } player_ui_globals;
#define player_ui_get_player1_last_used_profile_index() NONE
#define player_profile_get(i,p) 0
#define player_profiles_enumerate_available_to_local_player_index(...) abort()
#define ustrncpy(...) abort()
''' + function(read('source/interface/player_ui.c'),'player_ui_reset_campaign_progress') + r'''
struct player_datum { int local_player_index, quit_out_of_game; };
struct data_iterator { int next; };
static struct player_datum roster[]={{0,0},{1,1},{-1,0},{2,0},{1,0}};
static int changed_host;
static int network_coop_profile_can_credit(short slot){return slot!=0||!changed_host;}
#define data_iterator_new(it,data) ((it)->next=0)
#define data_iterator_next(it) ((it)->next<5 ? &roster[(it)->next++] : NULL)
#define MAXIMUM_LOCAL_PLAYERS 2
#define VALID_INDEX(i,n) ((unsigned)(i)<(n))
''' + function(read('source/main/main.c'),'main_credit_coop_campaign_players') + r'''
int main(int argc,char **argv) {
    int i,lock;
    byte blank[512]={0};
    assert(sizeof(struct player_profile_file_block)==512);
    if(argc==2) {
        verify(0,12,1,0);
        verify(1,0,11,4);
        player_ui_globals.local_players[0].active_profile_index=4;
        player_ui_globals.local_players[0].profile.single_player_map_flags[0]=12;
        assert(player_ui_reset_campaign_progress(1,NULL,0));
        assert(!player_ui_globals.local_players[0].profile.single_player_map_flags[0]);
        verify(0,0,0,0);
        verify(1,0,11,4);
        return 0;
    }
    for(i=0;i<2;i++) assert(posix_gear_replace(paths[i],blank,sizeof(blank)));
    difficulty=3;
    player_profile_save_campaign_level_completed(0,0);
    assert(player_profile_globals.thread);
    player_profile_save_campaign_level_completed(1,1);
    difficulty=2;
    player_profile_save_campaign_level_completed(0,0);
    player_profiles_dispose();
    assert(!player_profile_globals.thread);
    verify(0,12,0,0);
    verify(1,0,8,0);
    /* Each save checks the slot before and after locking. Refused locks only reach the first lookup. */
    assert(requests[0]==4 && requests[1]==2);
    difficulty=0;
    main_credit_coop_campaign_players(1);
    player_profiles_dispose();
    assert(requests[0]==6 && requests[1]==4);
    difficulty=1;
    changed_host=1;
    main_credit_coop_campaign_players(1);
    player_profiles_dispose();
    assert(requests[0]==6 && requests[1]==6);
    changed_host=0;
    verify(0,12,1,0);
    verify(1,0,11,0);
    difficulty=2;
    for(i=0;i<MAXIMUM_THREAD_REFERENCES;i++) {
        assert(!thread_globals.thread_references[i].in_use);
        thread_globals.thread_references[i].in_use=1;
    }
    player_profile_save_campaign_level_completed(1,2);
    assert(!player_profile_globals.thread);
    assert(requests[1]==8);
    verify(1,0,11,4);
    lock=posix_gear_lock("slot0.sav.lock");
    assert(lock>=0);
    player_profile_save_campaign_level_completed(0,2);
    player_ui_globals.local_players[0].active_profile_index=4;
    player_ui_globals.local_players[0].profile=active[0];
    assert(!player_ui_reset_campaign_progress(1,NULL,0));
    assert(player_ui_globals.local_players[0].profile.single_player_map_flags[0]==12);
    posix_gear_unlock(lock);
    assert(requests[0]==8);
    verify(0,12,1,0);
    return 0;
}
'''
    cc = shutil.which('clang')
    if not cc:
        pytest.skip('clang required')
    source, exe = tmp_path/'profile.c', tmp_path/'profile.exe'
    source.write_text(code)
    subprocess.run([cc, '-std=gnu99', '-I', str(ROOT/'port/linux/src'), str(source),
                    str(ROOT/'port/windows/src/win32_files.c'), '-o', str(exe)], check=True, timeout=30)
    for args in ([], ['reopen']):
        subprocess.run([str(exe), *args], cwd=tmp_path, check=True, timeout=10)


def test_controls_save_retry(tmp_path):
    from harness import function, read
    run_c(tmp_path, r'''
#include <assert.h>
typedef int boolean;
#define FALSE 0
struct widget_instance;
static struct { int own_edit; } controls_page={1};
static int config_ok,profile_ok,ended,errors;
#define settings_each(...) ((void)0)
#define controls_save() config_ok
#define player_ui_edit_profile_is_dirty() 1
#define profile_save_edited() profile_ok
#define player_ui_end_editing_profile() (++ended)
#define platform_log(...) ((void)0)
#define campaign_fail() (++errors,0)
''' + function(read('port/linux/game/menu_functions.c'),'controls_page_accept') + r'''
int main(void) {
    assert(!controls_page_accept(0) && controls_page.own_edit && !ended);
    config_ok=1;
    assert(!controls_page_accept(0) && controls_page.own_edit && !ended && errors==2);
    profile_ok=1;
    assert(controls_page_accept(0) && !controls_page.own_edit && ended==1);
    return 0;
}
''')
