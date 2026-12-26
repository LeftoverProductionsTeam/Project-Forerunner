"""Test OpenCE-style bystander delivery through the native CE event formatter."""
from pathlib import Path

from harness import function
from test_hud_button_style import run_c

ROOT = Path(__file__).resolve().parents[1]


def test_local_kill_feed_routing(tmp_path):
    game = (ROOT / "source/game/game_engine.c").read_text()
    run_c(tmp_path, r'''
#include <assert.h>
#include <string.h>
#include <wchar.h>
#define NONE -1
#define NUMBEROF(a) (sizeof(a)/sizeof((a)[0]))
#define HUD_MESSAGE_TEXT_CAPACITY 63
typedef int boolean;
typedef unsigned int pixel32;
enum { _game_engine_message_killed_by_unknown, _game_engine_message_killed_by_biped,
       _game_engine_message_killed_by_player, _game_engine_message_killed_by_self };
static int game_engine=1, display, allowed=1, biped, tinted, format_ok=1, formatted, seen[4], kind;
struct player_datum { short local_player_index; };
static struct player_datum roster[]={{0},{NONE},{1},{2},{3}};
struct data_iterator { long datum_index; };
#define player_data roster
static void data_iterator_new(struct data_iterator *i,struct player_datum *p){i->datum_index=NONE;}
static struct player_datum *data_iterator_next(struct data_iterator *i){
 return ++i->datum_index<5?roster+i->datum_index:NULL;
}
static int config_boolean(char const *s){assert(!strcmp(s,"display.kill_feed"));return display;}
static int network_kill_feed_allowed(void){return allowed;}
static int network_distributed_player_killed_by_biped(long dead){assert(dead==2);return biped;}
static int multiplayer_message_internal(long dead,long message,long killer,wchar_t *text,long length){
 assert(dead==2 && length>=8);
 assert(killer==(message==_game_engine_message_killed_by_player?0:
                 message==_game_engine_message_killed_by_self?2:NONE));
 formatted++;kind=message;wcscpy(text,L"Death");return format_ok;
}
static int feed_name_tints(long dead,long killer,wchar_t *text,pixel32 *tints){
 assert(dead==2&&!wcscmp(text,L"Death"));tints[0]=123;return tinted;
}
static void hud_print_kill_feed_message(short local,wchar_t const *text,pixel32 const *colors){
 assert(local>=0&&local<4&&!wcscmp(text,L"Death"));
 assert(tinted?(colors&&colors[0]==123):colors==NULL);seen[local]++;
}
''' + function(game, "game_engine_kill_feed_enabled") + "\n" + function(game, "game_engine_kill_feed_show") + r'''
int main(void){
 game_engine_kill_feed_show(0,2,_game_engine_message_killed_by_player);
 display=1;allowed=0;game_engine_kill_feed_show(0,2,_game_engine_message_killed_by_player);
 allowed=1;game_engine=0;game_engine_kill_feed_show(0,2,_game_engine_message_killed_by_player);
 assert(!formatted);
 game_engine=1;tinted=1;game_engine_kill_feed_show(0,2,_game_engine_message_killed_by_player);
 assert(formatted==1&&!seen[0]&&!seen[1]&&seen[2]==1&&seen[3]==1);
 tinted=0;biped=1;game_engine_kill_feed_show(NONE,2,_game_engine_message_killed_by_unknown);
 assert(kind==_game_engine_message_killed_by_biped&&seen[0]==1&&!seen[1]&&seen[2]==2&&seen[3]==2);
 game_engine_kill_feed_show(2,2,_game_engine_message_killed_by_self);
 assert(kind==_game_engine_message_killed_by_self&&seen[0]==2&&!seen[1]&&seen[2]==3&&seen[3]==3);
 format_ok=0;game_engine_kill_feed_show(0,2,_game_engine_message_killed_by_player);
 assert(formatted==4&&seen[2]==3&&seen[3]==3);
 return 0;
}
''')
