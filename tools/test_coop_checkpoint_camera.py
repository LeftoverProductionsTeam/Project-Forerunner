"""Restore the guest camera when a skip or revert changes the checkpoint epoch.

Adapted from Milenko, ChupathingyCE b19dac9529 (GPL-3.0-or-later).
"""
from harness import function, read
from test_hud_button_style import run_c


def test_checkpoint_epoch_releases_guest_camera_once(tmp_path):
    source = read("port/linux/game/network_coop.c")
    actual = "\n".join(function(source, name) for name in (
        "client_host_camera_set", "client_cinematic_end", "network_coop_clear_structure_bsp_acknowledgments",
        "network_coop_checkpoint_reset"))
    run_c(tmp_path, r"""
#include <assert.h>
#include <string.h>
typedef int boolean;
#define TRUE 1
#define FALSE 0
#define NONE -1
#define csmemset memset
enum { _game_connection_network_client = 2 };
static int connection = _game_connection_network_client;
static int game_connection(void) { return connection; }
static boolean coop_client(void) { return connection == _game_connection_network_client; }
static int scripted, director_calls, cinematic;
static void director_script_camera(boolean enabled) { scripted = enabled; director_calls++; }
static void cinematic_stop(void) { cinematic = FALSE; }
static void client_stop_script_sounds(void) {}
static void checkpoint_scripted_loops(boolean host) { assert(!host); }
static void client_clear_nav_points(void) {}
static int spectator_resets;
static void coop_spectate_reset(void) { spectator_resets++; }
static void skip_vote_clear(void) {}
static struct { boolean cinematic_started, host_camera, cutscene_subject_set; } coop_presentation;
static struct { int any; } coop_events, client_devices, host_resend;
static char client_names_differing[4];
static short host_player_structure_bsps[4],host_player_bsp_pending[4];
static struct { boolean offered; short voters; } skip_vote;
""" + actual + r"""
int main(void)
{
    /* The host skips an active cinematic. The next presentation requests
       the guest's own view and must not have to repair the director. */
    coop_presentation.cinematic_started = cinematic = TRUE;
    client_host_camera_set(TRUE);
    host_player_bsp_pending[2]=TRUE;
    network_coop_checkpoint_reset();
    assert(!host_player_bsp_pending[2] && host_player_structure_bsps[2]==NONE);
    assert(!scripted && !cinematic && director_calls == 2 && spectator_resets == 1);
    client_host_camera_set(FALSE);
    assert(!scripted && director_calls == 2);

    /* A second epoch during a scripted shot without a cinematic. */
    client_host_camera_set(TRUE);
    network_coop_checkpoint_reset();
    assert(!scripted && director_calls == 4);
    network_coop_checkpoint_reset();
    assert(!scripted && director_calls == 4);

    connection = 0;
    client_host_camera_set(TRUE);
    network_coop_checkpoint_reset();
    assert(scripted && coop_presentation.host_camera && director_calls == 5 && spectator_resets == 3);
    return 0;
}
""")


def test_first_host_frame_after_join_or_restore(tmp_path):
    source = read("port/linux/game/network_coop.c")
    assert "client_apply_presentation_fade(presentation);" in function(source, "client_presentation_apply")
    assert "network_coop_presentation_pending()" in function(
        read("source/effects/player_effects.c"), "player_effect_get_screen_flash")
    actual = "\n".join(function(source, name) for name in (
        "network_coop_presentation_pending", "network_coop_handle_presentation",
        "client_apply_presentation_fade", "client_play_presentation"))
    run_c(tmp_path, r"""
#include <assert.h>
#include <string.h>
#include <limits.h>
typedef int boolean;
enum { FALSE=0, TRUE=1, NONE=-1, TICKS_PER_SECOND=30, PRESENTATION_SILENCE_TICKS=60,
       PRESENTATION_DELAY_TICKS=2, PRESENTATION_BUFFER_COUNT=8, _presentation_fading_out_bit=0 };
#define TEST_FLAG(f,b) ((f)&(1U<<(b)))
typedef struct { float red,green,blue; } real_rgb_color;
struct distributed_coop_presentation {
    long fade_start_time;
    short fade_ticks, fade_elapsed;
    unsigned char flags,fade_color[3];
};
static struct {
    boolean waiting_for_frame, wait_expired, fade_known, heard_any, playing;
    unsigned long wait_started;
    long heard_time, newest_time, played_time, fade_start_time;
    struct distributed_coop_presentation buffered[PRESENTATION_BUFFER_COUNT];
    boolean buffered_valid[PRESENTATION_BUFFER_COUNT];
    long buffered_times[PRESENTATION_BUFFER_COUNT];
} coop_presentation;
static unsigned long clock_ms;
static long game_tick, applied, started;
static int client, changes;
static unsigned long system_milliseconds(void){return clock_ms;}
static long game_time_get(void){return game_tick;}
static int coop_client(void){return client;}
static void player_effect_port_screen_fade_set(real_rgb_color *c,short ticks,int out,long start) {
    assert(c->red==1 && c->green==0 && c->blue==0 && ticks==12 && out);
    started=start;
    changes++;
}
static void client_presentation_apply(struct distributed_coop_presentation const *p);
""" + actual + r"""
static void client_presentation_apply(struct distributed_coop_presentation const *p) {
    applied++;
    client_apply_presentation_fade(p);
}
int main(void) {
    struct distributed_coop_presentation first={0,12,2,1,{255,0,0}}, next=first;
    assert(!network_coop_presentation_pending());
    client=1;
    game_tick=55;
    assert(network_coop_presentation_pending());
    network_coop_handle_presentation(&first,2);
    client_play_presentation();
    assert(!applied && network_coop_presentation_pending()); /* no phantom frame zero */
    client_play_presentation();
    assert(!applied && network_coop_presentation_pending());
    client_play_presentation();
    assert(applied==1 && changes==1 && started==53 && !network_coop_presentation_pending());
    network_coop_handle_presentation(&first,3);
    client_play_presentation();
    assert(applied==2 && changes==1);
    next.fade_start_time=4;
    network_coop_handle_presentation(&next,4);
    client_play_presentation();
    assert(applied==3 && changes==2);
    memset(&coop_presentation,0,sizeof(coop_presentation));
    clock_ms=ULONG_MAX-350;
    assert(network_coop_presentation_pending());
    clock_ms+=1999;
    assert(network_coop_presentation_pending());
    clock_ms++;
    assert(!network_coop_presentation_pending());
    network_coop_handle_presentation(&first,0);
    client_play_presentation();
    client_play_presentation();
    client_play_presentation();
    assert(applied==4 && changes==3 && !network_coop_presentation_pending());
    memset(&coop_presentation,0,sizeof(coop_presentation));
    network_coop_handle_presentation(&next,8);
    network_coop_handle_presentation(&first,0);
    client_play_presentation();
    client_play_presentation();
    client_play_presentation();
    assert(applied==5 && coop_presentation.fade_start_time==4);
    return 0;
}
""")


def test_guest_effects_stay_in_the_foreground_bsp(tmp_path):
    source = read("source/game/players.c")
    actual = "\n".join(function(source, name) for name in (
        "players_local_pvs_every_player", "players_compute_combined_pvs"))
    run_c(tmp_path, r"""
#include <assert.h>
#include <string.h>
typedef int boolean;
enum { FALSE=0, TRUE=1, NONE=-1, _game_connection_network_client=2 };
struct player_datum { int local_player_index, quit_out_of_game, unit_index, cluster_index; };
struct data_iterator { int n; };
struct object_datum { struct {struct {int cluster_index;} location;} object; };
struct structure_bsp { struct {int count;} clusters; };
struct structure_leaf { int cluster_index; };
struct scenario { int active; };
static struct player_datum players[]={{0,0,0,0},{NONE,0,1,1},{NONE,0,2,2}};
static struct object_datum objects[3];
static struct structure_bsp bsp={{3}};
static struct scenario fixture_scenario={1};
static int connection=2, coop=1, cinematic, independent=1;
#define game_connection() connection
#define network_coop_active() coop
#define cinematic_in_progress() cinematic
#define data_iterator_new(i,d) ((i)->n=0)
#define data_iterator_next(i) ((i)->n<3 ? &players[(i)->n++] : NULL)
#define global_scenario_try_and_get() (&fixture_scenario)
#define scenario_uses_regional_gameplay(s) 1
#define network_regional_independent_bsp_ready() independent
#define global_structure_bsp_index_get() 0
#define global_structure_bsp_get() (&bsp)
#define csmemset memset
#define game_in_editor() 0
#define objects_get_activating_cluster_index() NONE
#define object_get_ultimate_parent(n) (n)
#define object_get(n) (&objects[n])
#define object_get_regional_bsp(n) ((n)==2 ? 1 : 0)
#define VALID_INDEX(i,n) ((unsigned)(i)<(unsigned)(n))
#define bit_vector_or(n,a,b,c) (*(c)=*(a)|(b))
#define structure_bsp_get_cluster_pvs(s,i) (1UL<<(i))
#define stubbs_mode_active() 0
#define stubbs_functions_activation_pvs(x) ((void)0)
#define scenario_leaf_index_from_point(p) NONE
#define TAG_BLOCK_GET_ELEMENT(b,i,t) ((t *)0)
""" + actual + r"""
static unsigned long visible(void) {
    unsigned long mask[16];
    players_compute_combined_pvs(mask,TRUE);
    return mask[0];
}
int main(void) {
    int i;
    for(i=0;i<3;i++) objects[i].object.location.cluster_index=i;
    assert(visible()==1);
    cinematic=1;
    assert(visible()==3);
    independent=0;
    assert(visible()==3);
    connection=1;
    assert(visible()==1);
    connection=2; coop=0;
    assert(visible()==1);
    coop=1; cinematic=0; players[0].unit_index=NONE;
    assert(visible()==3);
    players[0].quit_out_of_game=1;
    assert(visible()==1);
    return 0;
}
""")
