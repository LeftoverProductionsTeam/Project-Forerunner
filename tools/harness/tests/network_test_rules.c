/* Host setup with only the native engine and menu boundaries substituted. */
#include "harness.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#define HALO_GAME_BROWSER
enum { game_engine_none, game_engine_ctf, game_engine_slayer, game_engine_oddball, _game_difficulty_level_normal };
struct game_variant { int game_engine_index; struct { int score_to_win; } universal_variant; };
struct game_variant_options { int health; };
static struct { char variant_name[64]; short variant_index, score_to_win; boolean map_set, public_game; } network_test;
static int maps, variants, coop, health, score, engine;
static boolean reject, setup, public, server = TRUE, client = TRUE;
static void player_ui_fast_setup_network_server(void)
{
	setup = TRUE;
	engine = game_engine_slayer;
}
static void p2p_set_hosting_public(boolean value)
{
	CHECK(setup && network_test.map_set && variants == 1 && engine == game_engine_oddball,
		"published fast-setup rules");
	public = value;
}
static void platform_log(const char *format, ...) { puts(format); }
static int global_network_game_server_get(void) { return server; }
static int global_network_game_client_get(void) { return client; }
static boolean mcc_level_name(const char *path) { return !strcmp(path, "mcc"); }
boolean ui_widget_port_mcc_cooperative_level_choose(const char *path, short difficulty)
{
	CHECK(mcc_level_name(path), "wrong campaign adapter");
	return !reject;
}
boolean ui_widget_port_cooperative_level_choose(const char *path, short difficulty)
{
	CHECK(!mcc_level_name(path), "MCC passed to classic chooser");
	return !reject;
}
void ui_widget_port_cooperative_settings_apply(void) { coop++; }
static boolean gametype_files_read_game(const char *name, struct game_variant *v, struct game_variant_options *o)
{
	if (strcmp(name, "custom")) return FALSE;
	v->game_engine_index = game_engine_oddball;
	v->universal_variant.score_to_win = 50;
	o->health = 150;
	return TRUE;
}
static boolean game_modes_gametype_by_name(const char *name, struct game_variant *v, struct game_variant_options *o)
{
	return FALSE;
}
static struct game_variant *game_engine_get_variant_by_name(struct game_variant *v, const char *name)
{
	v->game_engine_index = !strcmp(name, "slayer") ? game_engine_slayer : game_engine_none;
	v->universal_variant.score_to_win = 25;
	return v;
}
void map_repo_game_refresh_wait(int ms) {}
boolean cache_files_map_host_refused(const char *path, char *message, long size) { return FALSE; }
static boolean network_game_server_change_map_name(int server, const char *path)
{
	maps++;
	return !reject;
}
static void player_ui_set_game_variant(struct game_variant *v) { engine = v->game_engine_index; }
static void player_ui_set_game_variant_options(struct game_variant_options *o) { health = o->health; }
static void network_game_server_change_game_variant(int server, struct game_variant *v)
{
	CHECK(engine == v->game_engine_index && maps && !reject, "invalid publish order");
	score = v->universal_variant.score_to_win;
	variants++;
}

#include "under_test.inc"

int main(int argc, char **argv)
{
	const char *name = argv[1];
	reject = !strncmp(name, "reject", 6);
	strcpy(network_test.variant_name, "slayer,file:custom");
	if (!strncmp(name, "lan-", 4))
	{
		strcpy(network_test.variant_name, "file:custom");
		server = strcmp(name, "lan-no-server") != 0;
		client = strcmp(name, "lan-no-client") != 0;
		network_test.public_game = !strcmp(name, "lan-public");
		if (!strcmp(name, "lan-mcc"))
		{
			network_test_setup_host("mcc");
			CHECK(setup && !network_test.map_set && !maps && !variants, "bypassed MCC admission");
			return 0;
		}
		network_test_setup_host("bloodgulch");
		CHECK(setup && network_test.map_set && maps == 1 && variants == 1 && public == network_test.public_game &&
			engine == game_engine_oddball && score == 50 && health == 150, "first LAN snapshot has stale rules");
	}
	else if (!strcmp(name, "rotate"))
	{
		network_test_select_game("bloodgulch");
		CHECK(network_test.map_set && engine == game_engine_slayer && score == 25 && !health, "bad base");
		network_test.map_set = FALSE;
		network_test.variant_index++;
		network_test_select_game("bloodgulch");
		CHECK(variants == 2 && engine == game_engine_oddball && score == 50 && health == 150, "lost file rules");
	}
	else
	{
		if (!strcmp(name, "missing")) strcpy(network_test.variant_name, "file:missing");
		else if (!strcmp(name, "invalid")) strcpy(network_test.variant_name, "bad");
		else if (strcmp(name, "reject-map")) strcpy(network_test.variant_name, "coop");
		network_test_select_game(name);
		CHECK(coop == 1 && !variants && !maps, "incorrect co-op settings");
	}
	CHECK(network_test.map_set, "not ready");
	return 0;
}
