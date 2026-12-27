/* Adapted from chestahh, OpenCE PR #964, AGPL-3.0-or-later
https://github.com/OpenCommunityEdition/OpenCE/pull/964
https://github.com/OpenCommunityEdition/OpenCE/commit/0597c7d0527b1dff4bf65402ecd756aecd2654d3 */
#include "harness.h"

static const char *scenario;
#define IS(name) (!strcmp(scenario, (name)))
static struct
{
    boolean won_map, want_to_be_at_main_menu, saving_map, main_menu_scenario_loaded;
    boolean allow_persistent_storage, defer_map_change;
    short connection, switch_to_structure_bsp_index;
    char soloplayer_map_name[64];
} main_globals;
static char main_script_next_level[64], main_map_name_before_change[64];
static boolean main_menu_credits_pending, playing, pending_read;
static int menus, precaches, movies, lookups, waits, stops, wins, completions;
static const char *movie;
enum { _game_connection_local, _game_connection_network_server, NUMBER_OF_SINGLE_PLAYER_LEVELS = 10 };
static struct network_game { struct { const char *name; } map; } completed_game = {{"d40"}};
#define player_spawn_count 1
#define NUMBEROF(a) (sizeof(a) / sizeof((a)[0]))
#define csstrncpy strncpy
#define error(...) ((void)0)
#define game_in_editor() FALSE
#define game_in_progress() TRUE
#define game_connection() main_globals.connection
#define main_server_mode() (IS("dedicated") || IS("dedicated-scripted"))
#define extraction_owns_map() FALSE
#define coop_enemies_firefight_active() FALSE
#define coop_enemies_authored_round() FALSE
#define network_coop_active() TRUE
#define network_game_get_game() (&completed_game)
#define main_credit_coop_campaign_players(level) (++completions)
#define main_coop_campaign_completion_code(level) ((level) + 1)
#define mcc_main_campaign_won(name) IS("playlist")
#define mcc_cache_tags_loaded() IS("mcc")
#define stubbs_mode_active() FALSE
#define stubbs_campaign_level_won(name,count) NULL
#define player_profile_save_level_completed(i) (++completions)
#define main_get_solo_level_from_name(name) (!strcmp(name,"d40") ? 9 : !strcmp(name,"d20") ? 8 : NONE)
#define main_get_solo_level_name(level) ((level) == 0 ? "a10" : (level) == 9 ? "d40" : "wrong")
#define main_load_ui_scenario(precache) (main_globals.main_menu_scenario_loaded = TRUE)
#define main_menu_precache_resources() (++precaches)
#define update_server_delete() ((void)0)
#define update_server_new() ((void)0)
#define update_server_start() ((void)0)
#define game_time_dispose_from_old_map() ((void)0)
#define game_time_initialize_for_new_map() ((void)0)
#define game_time_start() ((void)0)
#define hs_runtime_dispose_from_old_map() ((void)0)
#define hs_runtime_initialize_for_new_map() ((void)0)
#define bink_playback_active() playing
#define ui_stop_main_menu_music() (++stops)
#define sound_stop_all() (++stops)
#define _bink_outro_movie 4

static void network_game_server_port_cooperative_won(const char *next, short code)
{
    CHECK(code == 10, "wrong finale credit");
    if (main_server_mode())
        CHECK(!next, "announced a map outside the director's rotation");
    else
        CHECK(next && !strcmp(next, IS("coop-scripted") ? "d20" : "a10"), "wrong listen host handoff");
    wins++;
}

static void main_screen_shell_load(void)
{
    CHECK(main_globals.main_menu_scenario_loaded, "no UI scenario");
    pending_read = TRUE;
    if (++menus == 1 && IS("intro")) playing = TRUE;
}

static const char *attract_mode_get_localized_movie_path(short index)
{
    CHECK(index == _bink_outro_movie && menus > 0, "movie lookup before shell selection");
    lookups++;
    return movie;
}

static void cache_file_block_until_not_busy(void)
{
    CHECK(pending_read, "unexpected drain");
    pending_read = FALSE;
    waits++;
}

static void bink_playback_start(const char *path, unsigned long flags)
{
    CHECK(path == movie && path[0] && flags == 0x2e, "missing or changed outro");
    CHECK(!playing && !pending_read && !precaches, "movie overlapped playback or texture writes");
    movies++;
    playing = !IS("decoder-failure");
}

#include "under_test.inc"

int main(int argc, char **argv)
{
    scenario = argv[1];
    movie = IS("pack") ? "custom/credits.bik" :
        IS("credits") || IS("decoder-failure") || IS("intro") ? "credits.bik" : "";
    strcpy(main_globals.soloplayer_map_name, IS("advance") ? "d20" :
        IS("ce") || IS("pack") || IS("scripted") ? "mission@ce" : "d40");
    if (IS("scripted")) strcpy(main_script_next_level, "sequel@ce");
    if (IS("coop-scripted") || IS("dedicated-scripted")) strcpy(main_script_next_level, "d20");
    if (IS("coop") || IS("coop-scripted") || main_server_mode())
        main_globals.connection = _game_connection_network_server;
    main_globals.won_map = TRUE;
    main_won_map_private();
    CHECK(!main_globals.won_map && !menus && !lookups && !movies, "synchronous campaign exit");
    if (IS("advance") || IS("scripted"))
    {
        CHECK(!strcmp(main_globals.soloplayer_map_name, IS("advance") ? "d40" : "sequel@ce"), "lost destination");
        CHECK(!main_globals.want_to_be_at_main_menu && !main_globals.allow_persistent_storage, "wrong transition");
        CHECK(completions == IS("advance"), "wrong profile progression");
        return 0;
    }
    if (game_connection() == _game_connection_network_server || IS("playlist"))
    {
        CHECK(!main_globals.want_to_be_at_main_menu && !main_menu_credits_pending, "stole campaign transition");
        CHECK(!main_script_next_level[0], "stale destination");
        CHECK(wins == !IS("playlist") && completions == !IS("playlist"), "wrong network result");
        return 0;
    }
    CHECK(main_globals.want_to_be_at_main_menu && completions == 1, "lost return or progression");
    if (IS("replaced"))
    {
        main_set_map_name("a10");
        CHECK(!main_globals.want_to_be_at_main_menu && !main_menu_credits_pending, "stale outro on new map");
        return 0;
    }
    main_menu_load();
    if (IS("intro"))
    {
        CHECK(playing && !lookups && !precaches, "interrupted first intro");
        playing = FALSE;
        main_menu_load(); /* Native movie-end callback. */
    }
    if (movie[0] && !IS("decoder-failure"))
    {
        CHECK(playing && !precaches, "credits skipped or overlapped menu precache");
        playing = FALSE;
        main_menu_load();
    }
    CHECK(!playing && !main_menu_credits_pending && !main_globals.want_to_be_at_main_menu, "stuck return");
    CHECK(precaches == 1 && lookups == !IS("mcc"), "wrong menu or movie lookup count");
    CHECK(movies == !!movie[0] && waits == movies && stops == movies * 2, "wrong playback or cache drain count");
    return 0;
}
