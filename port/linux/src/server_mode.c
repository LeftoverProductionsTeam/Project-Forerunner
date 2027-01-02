/*
SERVER_MODE.C

A dedicated server (server_mode.h; docs/dedicated_server.md): the game run
with no window, sound or player of its own (port_config.c forces those
settings for the run), hosting one game after another
(port/linux/game/server_director.c). This file is its start, before the
game's: the command line's other answers (--version, --keygen...), its
signals, its game data and settings checked before anything is bound (a
panel sees a server that cannot run stop at once, with its exit code,
rather than one that looks healthy and hosts nothing), its frames' pace
without a display to wait for, and its exits.
*/

#include "platform.h"
#include "port_config.h"
#include "posix.h"
#include "server_mode.h"
#include "gametype_folder.h"

#if HALO_SERVER_BUILD

#include "posix_server.h"
#include "server_console.h"
#include "server_http.h"
#include "server_log.h"
#include "server_master.h"
#include "server_netlist.h"
#include "server_rotation.h"
#include "server_json.h"
#if defined(HALO_GAME_BROWSER) && !defined(HALO_CONSOLE_NO_NETWORK_TEST)
#include "server_config.h"
#include "server_gametype_variant.h"
#endif
#include "build_identity.h"
#include "delta.h"
#include "halo_port_features.h"
#include "halo_spark_map_features.h"
#if defined(_WIN64) && defined(HALO_GAME_BROWSER) && !defined(HALO_SERVER)
#include "medal_icons.h"
#endif
#if defined(_WIN64) && HALO_MCC && defined(HALO_CUSTOM_EDITION) && defined(HALO_GAME_BROWSER) && !defined(HALO_SERVER)
#define SPARK_PAIR_CHECK
#include "ark_component.h"
#ifdef HALO_HALO2
#include "halo2_files.h"
#include "launcher.h"
#endif
#include "steam_workshop.h"
#include "mcc_manifest.h"
extern int ui_map_list_validate_spark_pair(char const *path);
extern int pathtrace_provider_has_mask_binding(void);
extern int pathtrace_provider_has_tint_binding(void);
extern int pathtrace_provider_has_layer_gloss_binding(void);
#endif
#include "../game/mcc_cache_format.h"
#include "../game/titles/cache_file_formats.h"
#if defined(_WIN64) && HALO_MCC && defined(HALO_GAME_BROWSER) && !defined(HALO_SERVER)
extern char const *mcc_skull_name(short skull);
#endif
#include "scenario/scenario_limits.h"

#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef SPARK_PAIR_CHECK
/* Read-only inventory of installed games and transitional Ark packages.
 * The native capability query must work without the legacy menu. */
#include "playlist_manifest.h"
#define PATH_SIZE 1024
#include "ark_inventory.inl"
#undef PATH_SIZE
#endif

#ifndef HALO_BUILD_NUMBER
#define HALO_BUILD_NUMBER 0
#endif

/* the game side's check of a rotation entry's gametype
(port/linux/game/server_gametypes.c) */
void server_gametype_check_entry(struct server_entry *entry);

enum
{
	/* frames a second while no other machine is connected */
	SERVER_IDLE_FRAME_RATE = 10,
	/* a frame this late resynchronises the pace (a map loaded) */
	SERVER_RESYNCHRONISE_NANOSECONDS = 250 * 1000 * 1000,
	SERVER_MAXIMUM_EXIT_HOOKS = 8,
};

static struct
{
	int checked;
	int active;
	Uint64 started;
	/* (and in seconds since 1970) */
	unsigned long started_unix;
	/* the pace: the next frame's deadline, and whether the server is idle */
	Uint64 deadline;
	int idle;
	/* the frames' work this minute and the last: the longest and the sum */
	Uint64 frame_began;
	Uint64 minute_began;
	double minute_longest, minute_sum;
	long minute_frames;
	double last_longest, last_mean;
	void (*exit_hooks[SERVER_MAXIMUM_EXIT_HOOKS])(void);
	int exit_hook_count;
	int exiting;
} server_mode;

int halo_server_mode(void)
{
	if (!server_mode.checked)
	{
		server_mode.checked = 1;
		server_mode.active = config_server_mode_enabled();
	}
	return server_mode.active;
}

int halo_server_debug_echo(void)
{
	static int echo = -1;

	if (echo < 0)
		echo = config_boolean("server.log_debug_echo") != 0;
	return echo;
}

const char *server_mode_build(void)
{
	static char build[32];

	if (!build[0])
		snprintf(build, sizeof(build), "build-%d", (int)HALO_BUILD_NUMBER);
	return build;
}

double server_mode_uptime(void)
{
	return server_mode.started ? (double)(SDL_GetTicksNS() - server_mode.started) / 1e9 : 0.0;
}

unsigned long server_mode_started(void)
{
	return server_mode.started_unix;
}

unsigned long server_mode_process_id(void)
{
	return (unsigned long)posix_process_id();
}

/* ---------- exits */

void server_mode_at_exit(void (*hook)(void))
{
	if (server_mode.exit_hook_count < SERVER_MAXIMUM_EXIT_HOOKS)
		server_mode.exit_hooks[server_mode.exit_hook_count++] = hook;
}

void server_mode_exit(int code)
{
	if (!server_mode.exiting)
	{
		server_mode.exiting = 1;
		while (server_mode.exit_hook_count > 0)
			server_mode.exit_hooks[--server_mode.exit_hook_count]();
	}
	fflush(NULL);
	exit(code);
}

void server_mode_fatal(const char *text)
{
	static int fatal;
	const char *line = text ? text : "";

	if (fatal++)
		return;
	/* (the listings' withdrawal and the other exit hooks given a few
	seconds: a stuck one ends the process with the code all the same) */
	posix_server_quit_deadline(5, SERVER_EXIT_FATAL);
	/* (each line of it: the last ones are the error's) */
	while (*line)
	{
		const char *end = strchr(line, '\n');
		int length = end ? (int)(end - line) : (int)strlen(line);

		if (length > 0)
			server_log(_server_log_error, "server", "fatal: %.*s", length, line);
		line += length + (end != NULL);
	}
	server_log(_server_log_error, "server", "stopping after a fatal error (exit code %d)", SERVER_EXIT_FATAL);
	server_mode_exit(SERVER_EXIT_FATAL);
}

/* ---------- the command line */

static void print_help(void)
{
	fprintf(stdout,
		"halo [--server] [--config <file>] [--keygen] [--sign <text>] [--probe [<invite>]] [--version] [--help]\n"
		"  --server         a dedicated server (docs/dedicated_server.md)\n"
		"  --probe [<invite>]  prints the invite's game (or the LAN's first) as one line of JSON\n"
		"  --config <file>  the settings file (else config.toml beside the executable)\n"
		"  --keygen         writes a publisher key for the master servers and prints its public key\n"
		"  --sign <text>    prints the publisher key's signature of the text (an application's proof)\n"
		"  --version        prints the build and its network version\n"
#ifdef SPARK_PAIR_CHECK
#ifdef _WIN64
		"  --halo3-check-map <file> check Halo 3 or ODST scenario and BSP references\n"
		"  --halo2-check-map <file> check Halo 2 map or Xbox ISO levels and BSPs\n"
#endif
		"  --spark-check-campaign <folder>  check Spark Halo 1 campaign order and chapter headers\n"
		"  --spark-check-map <map>  validate the matching Spark mode receipt without launching\n"
		"  --spark-authoring 1  print native map functions and build settings as JSON\n"
#endif
		"  --spark-capabilities 1  prints read-only Spark runtime discovery as JSON\n");
}

/* Read-only Spark discovery. These are compiled entrypoints, not a claim
that a gameplay or live-editing acceptance gate has passed. */
static void print_spark_capabilities(void)
{
	struct server_json json;
	int failed;

	server_json_begin(&json);
	server_json_object_begin(&json, NULL);
	server_json_string(&json, "schema", "spark-forerunner.runtime-capabilities");
	server_json_integer(&json, "contract_version", 1);
	server_json_string(&json, "engine", "Forerunner");
	server_json_object_begin(&json, "build");
	server_json_string(&json, "upstream_version", build_identity_version());
	server_json_string(&json, "commit", build_identity_commit());
	server_json_string(&json, "platform", build_identity_platform());
	server_json_string(&json, "architecture", build_identity_architecture());
	server_json_object_end(&json);
	server_json_integer(&json, "simulation_hz", 30);
	server_json_object_begin(&json, "network");
	server_json_integer(&json, "advertised_version", HALO_PORT_NETWORK_VERSION);
	server_json_integer(&json, "native_layout_version", DELTA_NATIVE_LAYOUT_NEWEST);
	server_json_object_end(&json);
	server_json_array_begin(&json, "operations");
	server_json_string(&json, NULL, "runtime.discover");
	server_json_array_end(&json);
#if defined(_WIN64) && defined(SPARK_PAIR_CHECK)
	/* A reader does not imply a compiler, simulation or network adapter. */
	server_json_array_begin(&json, "game_runtimes");
	server_json_object_begin(&json, NULL);
	server_json_string(&json, "id", "halo1");
	server_json_string(&json, "support", "native");
	server_json_string(&json, "check_map", "--spark-check-map");
	server_json_object_end(&json);
	server_json_object_begin(&json, NULL);
	server_json_string(&json, "id", "halo2");
	server_json_string(&json, "support", "inspection_only");
#if defined(HALO_HALO2) && defined(HALO_LAUNCHER)
	server_json_string(&json, "native_mode", HALO2_FILES_MODE_ID_MCC);
#endif
	server_json_string(&json, "check_map", "--halo2-check-map");
	server_json_object_end(&json);
	server_json_object_begin(&json, NULL);
	server_json_string(&json, "id", "halo3");
	server_json_string(&json, "support", "inspection_only");
#if defined(HALO_HALO2) && defined(HALO_LAUNCHER)
	server_json_string(&json, "native_mode", HALO3_FILES_MODE_ID_MCC);
#endif
	server_json_string(&json, "check_map", "--halo3-check-map");
	server_json_object_end(&json);
	server_json_object_begin(&json, NULL);
	server_json_string(&json, "id", "halo3odst");
	server_json_string(&json, "support", "inspection_only");
#if defined(HALO_HALO2) && defined(HALO_LAUNCHER)
	server_json_string(&json, "native_mode", HALO3ODST_FILES_MODE_ID);
#endif
	server_json_string(&json, "check_map", "--halo3-check-map");
	server_json_object_end(&json);
	server_json_object_begin(&json, NULL);
	server_json_string(&json, "id", "stubbs");
	server_json_string(&json, "support", "experimental_pack");
	const char *stubbs_problem = platform_stubbs_discovery_problem();
	server_json_boolean(&json, "ui_header_supported", !stubbs_problem);
	if (stubbs_problem)
		server_json_string(&json, "file_problem", stubbs_problem);
	server_json_object_end(&json);
	server_json_object_begin(&json, NULL);
	server_json_string(&json, "id", "reach");
	server_json_string(&json, "support", "reserved");
	server_json_string(&json, "mcc_marker", STEAM_REACH_MARKER);
	server_json_boolean(&json, "mcc_marker_present", steam_workshop_reach_detected());
	server_json_object_end(&json);
	server_json_array_end(&json);
	/* A companion is not a native compiler or a CE network endpoint. */
	const char *ark_base = SDL_GetBasePath();
	int legacy;
	const char *package_error = ark_check_nightly(ark_base, &legacy);
	const char *companion_error = package_error ? package_error : ark_package_problem(ark_base, 1);
	/* An incomplete companion blocks ODST. Only an absent executable
	 * permits its Nightly fallback. Map assets are checked separately. */
	int stable_present = ark_stable_present(ark_base, 0);
	int stable_verified = !package_error && stable_present && ark_stable_present(ark_base, 1);
	int odst_companion = !package_error && ark_companion_present(ark_base);
	int odst_ready = !package_error && (!odst_companion || !companion_error);
	server_json_array_begin(&json, "compatibility_components");
	for (int game = 0; game < ARK_GAME_COUNT; ++game)
	{
		server_json_object_begin(&json, NULL);
		struct ark_mcc_inventory inventory = {0};
		int is_odst = !strcmp(ark_games[game].mode, "halo3odst");
		if (is_odst || !strcmp(ark_games[game].mode, "halo3"))
			ark_mcc_inventory_read(ark_base, is_odst, &inventory);
		server_json_boolean(&json, "package_verified", !package_error);
		if (package_error)
			server_json_string(&json, "package_problem", package_error);
		server_json_string(&json, "title", ark_games[game].title);
		server_json_string(&json, "mode", ark_games[game].mode);
		server_json_string(&json, "formats", ark_games[game].formats);
		if (!strcmp(ark_games[game].mode, "s"))
		{
			const char *marker = ark_shadowrun_marker(ark_base);
			server_json_boolean(&json, "ui_cache_present", marker != NULL);
			if (marker)
				server_json_string(&json, "ui_cache_path", marker);
			else
				server_json_string(&json, "file_problem", "Add prototype maps including ui.map under Ark/assets_shadowrun/maps.");
		}
		if (ark_games[game].disc)
		{
			server_json_string(&json, "mode_mcc", ark_games[game].mcc);
			server_json_string(&json, "mode_disc", ark_games[game].disc);
			server_json_string(&json, "disc_setup", "--setup");
			/* Optional use of the same verified multi-title executable as ODST.
			 * Never advertise it as the default or as a CE simulation. */
			int h2 = !strcmp(ark_games[game].mode, "halo2");
			if (h2)
			{
				server_json_object_begin(&json, "campaign_menu");
				server_json_string(&json, "mode", "halo2_mcc");
				server_json_string(&json, "action", "HALO 2 MCC CAMPAIGN");
				server_json_string(&json, "resume_action", "RESUME");
				server_json_string(&json, "save_validation", "Selected Halo 2 profile. Falls back to Campaign Options if unavailable.");
				server_json_string(&json, "mission_selector_route", "stable_component");
				server_json_string(&json, "mission_selector_setting", "launcher.halo2_all_levels");
				server_json_string(&json, "mission_confirmation", "Halo 2 difficulty menu");
				server_json_array_begin(&json, "mission_choices");
				for (int m = 1; m < (int)(sizeof(h2_levels) / sizeof(h2_levels[0])); ++m)
				{
					server_json_object_begin(&json, NULL);
					server_json_string(&json, "scenario", h2_levels[m].scenario);
					server_json_string(&json, "title", h2_levels[m].title);
					int match = ark_h2_steam_scenario_matches(m);
					if (match >= 0)
						server_json_boolean(&json, "steam_header_matches", match);
					server_json_object_end(&json);
				}
				server_json_array_end(&json);
				server_json_boolean(&json, "direct_mission", FALSE);
				server_json_boolean(&json, "live_edit", FALSE);
				server_json_object_end(&json);
				server_json_object_begin(&json, "stable_component");
				server_json_boolean(&json, "package_verified", stable_verified);
				server_json_string(&json, "setting", "launcher.halo2_stable");
				server_json_string(&json, "path", "Ark/" ARK_STABLE_EXE);
				server_json_string(&json, "revision", ARK_STABLE_REVISION);
				server_json_string(&json, "sha256", ARK_STABLE_SHA256);
				server_json_string(&json, "notices", "Ark/" ARK_STABLE_NOTICES);
				server_json_string(&json, "notices_sha256", ARK_STABLE_NOTICES_SHA256);
				server_json_string(&json, "profile", "Ark/stable");
				server_json_integer(&json, "build_stamp", 4);
				server_json_object_end(&json);
			}
			server_json_object_begin(&json, "preview_component");
			server_json_boolean(&json, "package_verified", !companion_error);
			if (companion_error)
				server_json_string(&json, "package_problem", companion_error);
			server_json_string(&json, "setting", "launcher.ark_preview");
			server_json_boolean(&json, "default", 0);
			server_json_string(&json, "path", "Ark/" ARK_ODST_EXE);
			server_json_string(&json, "revision", ARK_ODST_REVISION);
			server_json_integer(&json, "patch_level", ARK_ODST_PATCH_LEVEL);
			server_json_string(&json, "sha256", ARK_ODST_SHA256);
			server_json_string(&json, "notices", "Ark/odst/THIRD-PARTY-NOTICES.txt");
			server_json_string(&json, "notices_sha256", ARK_ODST_NOTICES_SHA256);
			server_json_string(&json, "profile", h2 ? "Ark/preview/halo2" : "Ark/preview/halo3");
			server_json_string(&json, "validation", h2 ?
				"Match Preview builds. Xbox and MCC map files can mix only on the listed Halo 2 multiplayer maps. Both peers need local files. Different gameplay digests prevent joining." :
				"Use the same Halo 3 map edition and Preview build as the host.");
			server_json_integer(&json, "network_build_stamp", ARK_ODST_NETWORK_STAMP);
			if (ARK_ODST_PATCH_LEVEL >= 58)
			{
				/* Milenko, ChupathingyCE #4367. Process policy, never a property of a map. */
				server_json_object_begin(&json, "dedicated_rendering");
				server_json_string(&json, "scope", "dedicated_server");
				server_json_string(&json, "environment", "HALO_H2_HEADLESS");
				server_json_boolean(&json, "default", 1);
				server_json_boolean(&json, "live_edit", 0);
				if (!h2 && ARK_ODST_PATCH_LEVEL >= 66)
				{
					/* Milenko, ChupathingyCE #4389. Alpha can determine the encoded layout. */
					server_json_string(&json, "model_textures",
						"Skip unused model pixels on dedicated servers. Keep full reads when pixels determine the format or multipurpose maps require encoding. Clients retain full textures.");
				}
				server_json_string(&json, "reload", "Restart the dedicated server. No map rebuild.");
				server_json_string(&json, "validation", "Use 1 to skip unused texture work or 0 to load full textures. Match the map and Preview build on all peers.");
				server_json_string(&json, "readback", "Check the server load mode and compare the level tag fingerprint with a same-edition client.");
				server_json_object_end(&json);
			}
			if (h2)
			{
				/* Ark 0053, Milenko #4372. Keep the host admission list authoritative. */
				static char const *const maps[] = {
					"ascension", "beavercreek", "burial_mounds", "coagulation", "colossus", "cyclotron",
					"foundation", "headlong", "lockout", "midship", "waterworks", "zanzibar"
				};
				server_json_array_begin(&json, "xbox_mcc_multiplayer_maps");
				for (size_t index = 0; index < sizeof(maps) / sizeof(maps[0]); ++index)
					server_json_string(&json, NULL, maps[index]);
				server_json_array_end(&json);
			}
			server_json_string(&json, "reload", "Launcher boolean. Next play, campaign or join. Disc setup always uses Nightly. No map change.");
			server_json_string(&json, "readback", "Play > Select Game > Halo 2 + 3 Build. Check the launch revision in debug.txt and the title profile.");
			server_json_boolean(&json, "live_edit", 0);
			server_json_object_begin(&json, h2 ? "vehicle_physics" : "menus");
			server_json_string(&json, "setting", h2 ? "launcher.halo2_rukus" : "launcher.halo3_basic_menus");
			server_json_string(&json, "environment", h2 ? "HALO_H2_PHYSICS_ENGINE" : "HALO_H3_MENUS");
			server_json_boolean(&json, "default", 0);
			server_json_string(&json, "off", h2 ? "classic" : "xbox360");
			server_json_string(&json, "on", h2 ? "rukus" : "mcc");
			server_json_string(&json, "scope", h2 ?
				"Host controls rigid ground and hover vehicle hulls. Full Halo 2 menus on Preview." :
				"Local only. Auto uses the original menus if available. Compact selects MCC menus without changing file sets.");
			server_json_object_end(&json);
			server_json_object_begin(&json, "host_rules");
			server_json_string(&json, "authority", "Ark Preview host only. Use the selected title profile, not CE or Spark map fields.");
			server_json_string(&json, "serialization", "Preview profile config.toml under [network]. Quit the title before editing.");
			server_json_string(&json, "reload", "Next Preview host session. No recompilation.");
			server_json_boolean(&json, "live_edit", 0);
			server_json_string(&json, "readback", "Preview network settings and host profile. Connect matching title and map editions.");
			server_json_object_begin(&json, "lobby_timeout");
			server_json_integer(&json, "default", 30);
			server_json_integer(&json, "min", 0);
			server_json_integer(&json, "max", 3600);
			server_json_string(&json, "validation", "Integer seconds for silent machines in the lobby after map acquisition. Zero disables the timeout.");
			server_json_object_end(&json);
			if (h2)
			{
				server_json_object_begin(&json, "hit_line_of_sight_halo2");
				server_json_boolean(&json, "default", 0);
				server_json_string(&json, "validation", "Boolean. Refuse client hits through walls only when hosting Halo 2. Independent of hit_line_of_sight.");
				server_json_object_end(&json);
			}
			server_json_object_end(&json);
			server_json_object_end(&json);
		}
		if (ark_games[game].join_label)
		{
			/* Setup always runs Nightly. Play and Join never silently fall back. */
			int preview = config_boolean("launcher.ark_preview");
			int stable = !preview && stable_present && !strcmp(ark_games[game].mode, "halo2") && config_boolean("launcher.halo2_stable");
			server_json_string(&json, "selected_route", stable ? "stable_component" : preview ? "preview_component" : "nightly");
			server_json_boolean(&json, "route_verified", stable ? stable_verified : preview ? !companion_error : !package_error);
			server_json_string(&json, "experimental_join_action", ark_games[game].join_label);
			server_json_string(&json, "join_input", "clipboard_ipv4_or_hostname_with_port");
		}
		if (!strcmp(ark_games[game].mode, "halo3odst"))
		{
			server_json_string(&json, "offline_lives_setting", "launcher.odst_firefight_lives");
			server_json_object_begin(&json, "offline_component");
			server_json_boolean(&json, "package_verified", !companion_error);
			if (companion_error)
				server_json_string(&json, "package_problem", companion_error);
			server_json_string(&json, "path", "Ark/" ARK_ODST_EXE);
			server_json_string(&json, "revision", ARK_ODST_REVISION);
			server_json_integer(&json, "patch_level", ARK_ODST_PATCH_LEVEL);
			server_json_string(&json, "sha256", ARK_ODST_SHA256);
			server_json_string(&json, "notices", "Ark/odst/THIRD-PARTY-NOTICES.txt");
			server_json_string(&json, "notices_sha256", ARK_ODST_NOTICES_SHA256);
			server_json_string(&json, "sdl_sha256", ARK_SDL_SHA256);
			server_json_boolean(&json, "network", 0);
			server_json_object_end(&json);
			if (ARK_ODST_PATCH_LEVEL >= 10)
			{
				server_json_object_begin(&json, "offline_firefight");
				server_json_integer(&json, "patch_level", ARK_ODST_PATCH_LEVEL);
				server_json_boolean(&json, "requires_offline_component", 1);
				server_json_boolean(&json, "network", 0);
				server_json_boolean(&json, "live_edit", 0);
				server_json_string(&json, "arena_source", "offline_firefight_arenas");
				server_json_string(&json, "mission_environment", "HALO_H3_START_MISSION");
				server_json_string(&json, "insertion_environment", "HALO_H3_INSERTION");
				server_json_string(&json, "insertion_field", "start_insertion");
				server_json_string(&json, "activation", "HALO_H3_SURVIVAL=1");
				server_json_string(&json, "lives_environment", "HALO_H3_SURVIVAL_LIVES");
				server_json_integer(&json, "lives_min", 0);
				server_json_integer(&json, "lives_max", 10);
				server_json_integer(&json, "lives_default", 7);
				server_json_string(&json, "validation", "Offline MCC only. Match companion hashes, scenario, insertion and required mapinfo. No variant file or CE sidecar.");
				server_json_string(&json, "reload", "Next solo arena launch. Wave membership resets with the scenario.");
				server_json_string(&json, "readback", "HALO_H3_SURVIVAL_LOG=1 logs credited kills. Check wave placement, score and living reinforcements in debug.txt.");
				server_json_object_end(&json);
			}
			server_json_object_begin(&json, "offline_campaign_lobby");
			server_json_boolean(&json, "requires_offline_component", 1);
			server_json_string(&json, "formats", "Installed ODST MCC campaign maps and matching mission data.");
			server_json_string(&json, "entry", "Select Game > Halo 3: ODST > Campaign. The separate direct picker defaults to solo.");
			server_json_string(&json, "join", "On the mission list, players 2-4 press A or Start to join and B to leave.");
			server_json_integer(&json, "max_local_players", 4);
			server_json_boolean(&json, "network", 0);
			server_json_boolean(&json, "live_edit", 0);
			server_json_string(&json, "scope", "Experimental local split screen. Session only. No map or sidecar fields.");
			server_json_string(&json, "readback", "Check the local count before launch and each player's viewport and HUD in play.");
			server_json_object_end(&json);
			server_json_array_begin(&json, "offline_firefight_arenas");
			for (size_t a = 0; a < sizeof(ark_odst_arenas) / sizeof(ark_odst_arenas[0]); ++a)
			{
				server_json_object_begin(&json, NULL);
				server_json_string(&json, "scenario", ark_odst_arenas[a].id);
				server_json_string(&json, "title", ark_odst_arenas[a].title);
				server_json_integer(&json, "insertion", ark_odst_arenas[a].insertion);
				server_json_integer(&json, "start_insertion", ark_odst_arenas[a].start);
				server_json_boolean(&json, "package_allows_start", odst_ready &&
					(odst_companion || !ark_alpha_site((int)a)));
				server_json_boolean(&json, "files_verified", !inventory.arenas[a]);
				if (inventory.arenas[a])
					server_json_string(&json, "file_problem", inventory.arenas[a]);
				if (ark_alpha_site((int)a))
				{
					server_json_boolean(&json, "requires_offline_component", 1);
					server_json_string(&json, "required_mapinfo", ARK_ALPHA_SITE_INFO);
				}
				server_json_object_end(&json);
			}
			server_json_array_end(&json);
		}
		if (!strcmp(ark_games[game].mode, "halo3") || !strcmp(ark_games[game].mode, "halo3odst"))
		{
			int odst = !strcmp(ark_games[game].mode, "halo3odst");
			const struct ark_mission *missions = odst ? ark_odst_missions : ark_h3_missions;
			int count = odst ? ARK_ODST_MISSION_COUNT : ARK_H3_MISSION_COUNT;
			int use_companion = odst ? odst_companion : config_boolean("launcher.ark_preview");
			int route_ready = odst ? odst_ready : (use_companion ? !companion_error : !package_error);

			server_json_object_begin(&json, "direct_mcc_files");
			server_json_boolean(&json, "shared_verified", !inventory.shared_problem);
			server_json_boolean(&json, "level_verified", inventory.level_verified);
			server_json_boolean(&json, "campaign_verified", inventory.campaign_verified);
			if (inventory.selected_root)
			{
				server_json_string(&json, "selected_root", inventory.selected_root);
				server_json_boolean(&json, "nested_maps", inventory.nested_maps);
			}
			if (inventory.shared_problem)
				server_json_string(&json, "shared_problem", inventory.shared_problem);
			server_json_array_begin(&json, "ark_relative_roots");
			for (const char *const *dir = ark_mcc_roots(odst); *dir; ++dir)
				server_json_string(&json, NULL, *dir);
			server_json_array_end(&json);
#if HALO_MCC
			server_json_string(&json, "steam_fallback", ark_mcc_steam_maps(odst));
#endif
			server_json_string(&json, "selection", "Check each root then its maps subfolder. First MCC shared cache with a recognized level wins. Never combine roots.");
			server_json_string(&json, "validation", "Menu and join need a complete level in the selected folder. Direct missions and arenas require complete MCC shared.map, campaign.map and <scenario>.map in that folder. Match the internal cache name to the file stem ignoring case and verify the declared size.");
			if (odst)
				server_json_string(&json, "alpha_site_info", ARK_ALPHA_SITE_INFO);
			server_json_object_end(&json);

			server_json_object_begin(&json, "frame_lighting");
			server_json_string(&json, "picture_setting", "launcher.halo3_picture");
			server_json_string(&json, "picture_default", "classic");
			server_json_string(&json, "picture_values", "classic|native|super");
			server_json_string(&json, "bloom_setting", "launcher.halo3_bloom");
			server_json_string(&json, "bloom_default", "original");
			server_json_string(&json, "bloom_values", "original|half|off");
			server_json_string(&json, "exposure_setting", "launcher.halo3_exposure");
			server_json_string(&json, "exposure_default", "auto");
			server_json_string(&json, "exposure_values", "auto|level");
			server_json_string(&json, "scope", "Local Ark frame only. Shared by Halo 3 and ODST. No map or network changes.");
			server_json_string(&json, "reload", "Read launcher profile strings on next Select Game launch. No LiveLink write.");
			server_json_object_end(&json);
			server_json_object_begin(&json, "reticle");
			server_json_string(&json, "setting", odst ? "launcher.odst_flat_visor" : "launcher.halo3_center_reticle");
			if (odst)
				server_json_string(&json, "visor_environment", "HALO_H3_HUD_WARP");
			server_json_boolean(&json, "default", FALSE);
			server_json_string(&json, "environment", "HALO_H3_RETICLE");
			server_json_string(&json, "scope", odst ?
				"Flat visor for this session with centered unzoomed aim on foot. Original keeps the curved visor and native drop." :
				"Local unzoomed first person on foot. Centered aligns camera and HUD. Original uses the companion's native drop.");
			server_json_string(&json, "validation", odst ?
				"TOML boolean. Original clears both overrides. Flat + Center sets warp and pitch to 0." :
				"TOML boolean. The launcher clears the child override for Original and sets it to 0 for Centered.");
			server_json_string(&json, "reload", "Next Select Game launch. No map edit or LiveLink write. Independent of shared graphics preferences.");
			server_json_object_end(&json);
			server_json_string(&json, "mission_environment", "HALO_H3_START_MISSION");
			const char *players = config_string("launcher.ark_campaign_players");
			server_json_object_begin(&json, "direct_campaign_players");
			server_json_string(&json, "selected_players", players ? players : "1");
			server_json_string(&json, "setting", "launcher.ark_campaign_players");
			server_json_string(&json, "entry", "Play > Select Game > MCC Campaign Players");
			server_json_string(&json, "environment", "HALO_H3_COOP_PLAYERS");
			server_json_string(&json, "component", odst ? "offline_component" : "preview_component");
			server_json_string(&json, "selected_route", use_companion ?
				(odst ? "offline_component" : "preview_component") : "nightly");
			server_json_boolean(&json, "route_verified", route_ready);
			server_json_boolean(&json, "package_allows_split_screen", route_ready && use_companion);
			server_json_string(&json, "serialization", "Launcher TOML string from 1 to 4. No cache or sidecar fields.");
			server_json_integer(&json, "default", 1);
			server_json_integer(&json, "max_local_players", 4);
			server_json_boolean(&json, "live_edit", 0);
			server_json_boolean(&json, "network", 0);
			server_json_string(&json, "validation", "MCC campaign only. Above 1 requires matching companion and notices, a playable level and local controllers. Check the mission limit.");
			server_json_string(&json, "scope", "Experimental local split screen. No effect on title lobbies, joins or Firefight.");
			server_json_string(&json, "reload", "Next direct mission launch. No map rebuild.");
			server_json_string(&json, "readback", "Check h3 coop local count in the child debug.txt and the individual HUDs in gameplay.");
			server_json_object_end(&json);
			if (ARK_ODST_PATCH_LEVEL >= 8)
			{
				server_json_object_begin(&json, "local_difficulty");
				server_json_string(&json, "component", odst ? "offline_component" : "preview_component");
			server_json_string(&json, "selected_route", use_companion ?
				(odst ? "offline_component" : "preview_component") : "nightly");
			server_json_boolean(&json, "route_verified", route_ready);
				server_json_boolean(&json, "package_allows_difficulty", route_ready && use_companion);
				server_json_string(&json, "setting", "launcher.ark_local_difficulty");
				server_json_string(&json, "default", "normal");
				server_json_string(&json, "values", "easy|normal|heroic|legendary");
				server_json_string(&json, "environment", "HALO_H3_LOCAL_DIFFICULTY");
				server_json_string(&json, "revision", ARK_ODST_REVISION);
				server_json_string(&json, "validation", "Require matching executable and notices. Playable MCC missions only. Excludes Nightly, custom games and joins.");
				server_json_string(&json, "readback", "Check h3 local level in child debug.txt for loaded difficulty, survival and co-op. Restart Solo uses saved difficulty.");
				server_json_boolean(&json, "solo_firefight", odst);
				server_json_object_begin(&json, "environment_values");
				server_json_string(&json, "easy", "0");
				server_json_string(&json, "normal", "1");
				server_json_string(&json, "heroic", "2");
				server_json_string(&json, "legendary", "3");
				server_json_object_end(&json);
				server_json_string(&json, "scope", odst ? "Offline campaign and solo Firefight. Left or right changes each menu separately." : "Direct playable MCC campaign missions only.");
				server_json_string(&json, "reload", "Next local launch. No map edit. Restart Solo keeps its saved difficulty.");
				server_json_boolean(&json, "live_edit", 0);
				server_json_boolean(&json, "network", 0);
				server_json_object_end(&json);
			}
			server_json_object_begin(&json, "solo_restart");
			server_json_string(&json, "component", odst ? "offline_component" : "preview_component");
			server_json_string(&json, "selected_route", use_companion ?
				(odst ? "offline_component" : "preview_component") : "nightly");
			server_json_boolean(&json, "route_verified", route_ready);
			server_json_boolean(&json, "package_allows_restart", route_ready && use_companion);
			server_json_string(&json, "revision", ARK_ODST_REVISION);
			server_json_string(&json, "entry", "Title basic menu > Restart Solo");
			server_json_string(&json, "formats", "Installed MCC story levels in this title's campaign list. Excludes cinematics.");
			server_json_string(&json, "validation", "Use a matching companion with notices. Start a solo mission. Reselect the same profile and title.");
			server_json_string(&json, "authority", "Local profile. Co-op, Firefight and multiplayer cannot update the solo selection.");
			server_json_string(&json, "serialization", "Native halo3_profile.txt solo <scenario> <difficulty 0-3>. No map or sidecar field.");
			server_json_string(&json, "readback", "Restart Solo shows scenario and difficulty. Child debug.txt logs RESTART SOLO on selection.");
			server_json_string(&json, "reload", "Starts the selected mission from the beginning. No saved checkpoint or rebuild.");
			server_json_boolean(&json, "live_edit", 0);
			server_json_boolean(&json, "checkpoint", 0);
			server_json_object_end(&json);
			server_json_array_begin(&json, "mcc_campaign");
			for (int m = 0; m < count; ++m)
			{
				server_json_object_begin(&json, NULL);
				server_json_string(&json, "scenario", missions[m].id);
				server_json_string(&json, "title", missions[m].title);
				server_json_boolean(&json, "files_verified", !inventory.missions[m]);
				if (inventory.missions[m])
					server_json_string(&json, "file_problem", inventory.missions[m]);
				int limit = ark_mission_local_limit(&missions[m]);
				int requires_companion = odst && ark_mission_requires_companion(&missions[m]);
				server_json_integer(&json, "max_local_players", limit);
				server_json_integer(&json, "package_player_limit", !route_ready ? 0 :
					use_companion ? limit : requires_companion ? 0 : 1);
				const char *issue = ark_campaign_selection_problem(&missions[m], players, odst,
					use_companion, use_companion && route_ready);
				if (!route_ready)
					issue = use_companion ? companion_error : package_error;
				else if (!issue)
					issue = inventory.missions[m];
				server_json_boolean(&json, "selection_ready", !issue);
				if (issue)
					server_json_string(&json, "selection_problem", issue);
				server_json_boolean(&json, "playable", ark_mission_playable(&missions[m]));
				if (requires_companion)
					server_json_boolean(&json, "requires_offline_component", 1);
				server_json_object_end(&json);
			}
			server_json_array_end(&json);
		}
		if (!strcmp(ark_games[game].mode, "halo2"))
		{
			const char *support_issue = ark_halo2_steam_problem();
			server_json_boolean(&json, "steam_mcc_support_files_present", !support_issue);
			if (support_issue)
				server_json_string(&json, "steam_mcc_support_problem", support_issue);
			server_json_string(&json, "experimental_menu_setting", "launcher.halo2_extended_menu");
			server_json_string(&json, "campaign_levels_setting", "launcher.halo2_all_levels");
			server_json_string(&json, "campaign_levels_environment", "HALO_H2_ALL_LEVELS");
			server_json_object_begin(&json, "graphics_overrides");
			server_json_string(&json, "launcher.halo2_shadows", "HALO_H2_SHADOWS");
			server_json_string(&json, "launcher.halo2_materials", "HALO_H2_MATERIALS");
			server_json_object_end(&json);
		}
		server_json_object_begin(&json, "renderer");
		server_json_string(&json, "setting", "launcher.ark_renderer");
		server_json_string(&json, "default", ark_renderers[0].choice);
		server_json_string(&json, "environment", "HALO_RENDERER");
		server_json_object_begin(&json, "backends");
		for (int i = 1; i < ARK_RENDERER_COUNT; ++i)
			server_json_string(&json, ark_renderers[i].choice, ark_renderers[i].backend);
		server_json_object_end(&json);
		server_json_boolean(&json, "live_edit", 0);
		server_json_string(&json, "scope", "Local graphics only. Does not affect CE, multiplayer rules or disc setup.");
		server_json_string(&json, "validation", "Use the default or one backend key. A process override wins. Forerunner translates vulkan to bgfx.");
		server_json_string(&json, "reload", "Next Ark game launch or join. No content rebuild.");
		server_json_string(&json, "readback", "Ark may fall back. Check renderer= and bgfx: in the child debug.txt.");
		server_json_object_end(&json);
		server_json_string(&json, "share_setting", "launcher.share_ark_settings");
		server_json_string(&json, "session_preference_rules", "Off by default. Explicit choices on next play or join. "
			"Existing environment overrides win. audio.hrtf transfers on, off or auto only. No profile edits.");
		server_json_array_begin(&json, "session_preferences");
		for (size_t i = 0; i < sizeof(ark_preferences) / sizeof(ark_preferences[0]); ++i)
			server_json_string(&json, NULL, ark_preferences[i].key);
		server_json_array_end(&json);
		server_json_string(&json, "support", "experimental_external");
		server_json_string(&json, "provider", "ChupathingyCE");
		server_json_string(&json, "revision", legacy ? ARK_LEGACY_REVISION : ARK_REVISION);
		if (!legacy) server_json_string(&json, "legacy_revision", ARK_LEGACY_REVISION);
		server_json_string(&json, "path", "Ark/chupathingy.exe");
		server_json_string(&json, "sha256", legacy ? ARK_LEGACY_EXE_SHA256 : ARK_EXE_SHA256);
		if (!legacy) server_json_string(&json, "legacy_sha256", ARK_LEGACY_EXE_SHA256);
		server_json_string(&json, "license_sha256", ARK_LICENSE_SHA256);
		server_json_string(&json, "notices_sha256", legacy ? ARK_LEGACY_NOTICES_SHA256 : ARK_NOTICES_SHA256);
		if (!legacy) server_json_string(&json, "legacy_notices_sha256", ARK_LEGACY_NOTICES_SHA256);
		server_json_string(&json, "sdl_sha256", ARK_SDL_SHA256);
		server_json_boolean(&json, "live_edit", 0);
		server_json_boolean(&json, "native_compile", 0);
		server_json_object_end(&json);
	}
	server_json_array_end(&json);
#endif
	server_json_array_begin(&json, "process_entrypoints");
	server_json_string(&json, NULL, "--version");
	server_json_string(&json, NULL, "--help");
	server_json_string(&json, NULL, "--config");
	server_json_string(&json, NULL, "--server");
	server_json_string(&json, NULL, "--probe");
#ifdef SPARK_PAIR_CHECK
#ifdef _WIN64
#if defined(HALO_HALO2) && defined(HALO_LAUNCHER)
	/* v1 readers require inspection_only for check_map. The native
	 * selector is independent of inspection and component availability. */
	server_json_string(&json, NULL, "--mode");
#endif
	server_json_string(&json, NULL, "--halo2-check-map");
	server_json_string(&json, NULL, "--halo3-check-map");
#endif
	server_json_string(&json, NULL, "--spark-check-map");
	server_json_string(&json, NULL, "--spark-check-campaign");
	server_json_string(&json, NULL, "--spark-authoring");
#endif
	server_json_array_end(&json);
#if defined(HALO_CUSTOM_EDITION) && !defined(HALO_SERVER) && !defined(HALO_ANDROID) && !defined(HALO_WEB) && !defined(HALO_BROWSER)
#if !defined(HALO_CONSOLE)
	/* Optional native gameplay contract, not a live RPC or platform acceptance. */
	server_json_array_begin(&json, "native_features");
	{
		size_t index;
		for (index = 0; index < sizeof(spark_map_features) / sizeof(spark_map_features[0]); index++)
			server_json_string(&json, NULL, spark_map_features[index].name);
	}
	server_json_string(&json, NULL, "forge.hmv_base_placements.v1");
#if HALO_MCC && defined(HALO_64BIT)
	server_json_string(&json, NULL, MCC_CACHE_EXPANDED_TAG_SPACE_FEATURE);
	server_json_string(&json, NULL, MCC_CACHE_EXTENDED_SKY_SLOTS_FEATURE);
	server_json_string(&json, NULL, MCC_CACHE_SHARED_SOUND_FEATURE);
	server_json_string(&json, NULL, MCC_CACHE_INHERITED_BANKS_FEATURE);
	server_json_string(&json, NULL, "extraction.megaworld.v1");
	server_json_string(&json, NULL, "extraction.regional_pools.v1");
	server_json_string(&json, NULL, "extraction.regional_pools.v2");
	server_json_string(&json, NULL, "extraction.supply.v1");
	server_json_string(&json, NULL, "extraction.passenger_fares.v1");
	server_json_string(&json, NULL, "playtest.regional_transition_log.v1");
	server_json_string(&json, NULL, "playtest.regional_positions.v1");
#endif
#if defined(_WIN32) || defined(__linux__) || defined(__APPLE__)
	server_json_string(&json, NULL, "forge.hmv_local_devices.v1");
	server_json_string(&json, NULL, "forge.hmv_local_physics.v1");
	server_json_string(&json, NULL, "forge.hmv_live_fixed_scenery.v1");
#ifdef HALO_GAME_BROWSER
	server_json_string(&json, NULL, "forge.hmv_host_physics.v1");
	server_json_string(&json, NULL, "forge.hmv_live_fixed_network_objects.v1");
	server_json_string(&json, NULL, "forge.hmv_live_campaign_scenery.v1");
	server_json_string(&json, NULL, "forge.guest_rotate.v1");
	server_json_string(&json, NULL, "forge.guest_placements.v1");
	server_json_string(&json, NULL, "forge.live_physics.v1");
#if defined(_WIN64) && !defined(HALO_SERVER)
	server_json_string(&json, NULL, "machinima.hrec_private_camera.v1");
#endif
#endif
#endif
	server_json_array_end(&json);
#endif
	/* Additive discovery metadata. CE609 remains the default compiler target. */
	server_json_array_begin(&json, "map_targets");
	server_json_object_begin(&json, NULL);
	server_json_integer(&json, "cache_version", 609);
	server_json_integer(&json, "tag_space_bytes", PLATFORM_CE_TAG_CACHE_SIZE);
	server_json_integer(&json, "max_sky_references", 8);
	server_json_integer(&json, "max_scenario_bsps", MAXIMUM_STRUCTURE_BSPS_PER_SCENARIO);
	server_json_integer(&json, "bsp_membership_bits", SCENARIO_PLACEMENT_BSP_MEMBERSHIP_BITS);
	server_json_string(&json, "invader_engine", "gbx-custom");
	server_json_boolean(&json, "default", TRUE);
	server_json_object_end(&json);
#if HALO_MCC && defined(HALO_64BIT)
	server_json_object_begin(&json, NULL);
	server_json_integer(&json, "cache_version", CACHE_FILE_VERSION_MCC_CEA);
	server_json_integer(&json, "tag_space_bytes", MCC_CACHE_TAG_CAPACITY);
	server_json_integer(&json, "max_player_starts", MCC_SCENARIO_PLAYER_STARTS_MAXIMUM);
	server_json_integer(&json, "max_netgame_equipment", MCC_SCENARIO_NETGAME_EQUIPMENT_MAXIMUM);
	server_json_integer(&json, "max_netgame_flags", MCC_SCENARIO_NETGAME_FLAGS_MAXIMUM);
	server_json_integer(&json, "max_sky_references", MCC_SCENARIO_SKIES_MAXIMUM);
	server_json_integer(&json, "max_scenario_bsps", MAXIMUM_STRUCTURE_BSPS_PER_SCENARIO);
	server_json_integer(&json, "bsp_membership_bits", SCENARIO_PLACEMENT_BSP_MEMBERSHIP_BITS);
	server_json_string(&json, "invader_engine", "mcc-cea");
	server_json_string(&json, "required_feature", MCC_CACHE_EXPANDED_TAG_SPACE_FEATURE);
	server_json_boolean(&json, "default", FALSE);
	server_json_object_end(&json);
#endif
	server_json_array_end(&json);

	/* Optional local startup metadata, not a gameplay or editing operation. */
	server_json_object_begin(&json, "startup_map");
	server_json_string(&json, "setting", "game.start_map");
	server_json_string(&json, "environment", "HALO_START_MAP");
	server_json_string(&json, "selector", "basename@ce");
	server_json_integer(&json, "cache_version", 609);
	server_json_string(&json, "scenario_type", "solo");
	server_json_string(&json, "profile", "native-menu-create-or-existing");
	server_json_boolean(&json, "fresh_start", 1);
	server_json_boolean(&json, "network_host", 0);
#if defined(HALO_CUSTOM_EDITION) && defined(_WIN32) && defined(HALO_64BIT) && defined(HALO_GAME_BROWSER) && !defined(HALO_SERVER)
	server_json_string(&json, "ready_log", "spark-playtest-ready-v1");
#endif
	server_json_object_end(&json);
#endif
	server_json_array_begin(&json, "upstream_projects");
	server_json_string(&json, NULL, "OpenCE");
	server_json_string(&json, NULL, "ChupathingyCE");
	server_json_string(&json, NULL, "FractumSeraph/OpenCE");
	server_json_array_end(&json);
	server_json_object_end(&json);
	failed = json.failed;
	if (!failed && puts(server_json_text(&json)) == EOF)
		failed = 1;
	server_json_free(&json);
	exit(failed ? EXIT_FAILURE : EXIT_SUCCESS);
}

#ifdef SPARK_PAIR_CHECK
/* Use the same order and header probe as the campaign menu. This checks
 * the flat layout written by Spark, without starting the game or saving. */
static int spark_check_campaign(char const *folder)
{
	static struct mcc_manifest manifest;
	struct server_json json;
	char reason[128];
	int i, ok;
	if (mcc_manifest_load(folder, &manifest, reason) != 1 || !manifest.count)
	{
		fprintf(stderr, "%s Check ModInfo.json, CampaignInfo.json and mission metadata.\n",
			reason[0] ? reason : "No campaign found.");
		return 0;
	}
	server_json_begin(&json);
	server_json_object_begin(&json, NULL);
	server_json_string(&json, "mode", "campaign");
	server_json_integer(&json, "cacheVersion", CACHE_FILE_VERSION_MCC_CEA);
	server_json_integer(&json, "scenarioType", 0);
	server_json_array_begin(&json, "chapters");
	for (i = 0; i < manifest.count; ++i)
	{
		char const *name = manifest.missions[i].name;
		char path[1024];
		unsigned char header[MCC_CACHE_HEADER_BYTES];
		struct mcc_cache_identity identity;
		struct posix_file_information info;
		FILE *file;
		if (!name[0] || strlen(name) > 31 || strspn(name,
			"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_-") != strlen(name) ||
			snprintf(path, sizeof(path), "%s/%s.map", folder, name) >= (int)sizeof(path) ||
			posix_is_link(path) || posix_stat(path, &info) || info.size_high ||
			(info.flags & _posix_file_is_directory) || !(file = fopen(path, "rb")))
		{
			fprintf(stderr, "Chapter %d: missing or unsupported Spark cache %s.map.\n", i + 1, name);
			server_json_free(&json);
			return 0;
		}
		ok = fread(header, 1, sizeof(header), file) == sizeof(header) &&
			mcc_cache_identify(header, sizeof(header), info.size_low, &identity) == MCC_CACHE_OK &&
			identity.scenario_type == 0;
		fclose(file);
		if (!ok)
		{
			fprintf(stderr, "Chapter %d: %s.map must be a valid MCC13 solo cache.\n", i + 1, name);
			server_json_free(&json);
			return 0;
		}
		server_json_string(&json, NULL, name);
	}
	server_json_array_end(&json);
	server_json_object_end(&json);
	ok = !json.failed && puts(server_json_text(&json)) != EOF;
	server_json_free(&json);
	return ok;
}

extern void hs_spark_map_functions(struct server_json *json);

/* Keep the large catalog out of the bounded version-one discovery reply.
 * Report compiled defaults only, never local settings or credentials. */
static void spark_requirement(struct server_json *json, const char *name, const char *scope)
{
	server_json_object_begin(json, NULL);
	server_json_string(json, "name", name);
	server_json_string(json, "scope", scope);
	server_json_object_end(json);
}

#if defined(HALO_GAME_BROWSER) && !defined(HALO_CONSOLE_NO_NETWORK_TEST)
void server_status_gametypes(struct server_json *json);

static void spark_host_presets(struct server_json *json)
{
	int base;
	short field;
	server_json_object_begin(json, "host_presets");
	server_json_string(json, "game", "Halo CE multiplayer");
	server_json_string(json, "authority", "Host at match setup. Restart the match after changing rules.");
	server_json_string(json, "format", "TOML under gametypes. Use base at the root and rule keys in their named tables.");
	server_json_string(json, "readback", "Check the host game types: loaded log and the active game engine.");
	server_json_boolean(json, "live_edit", FALSE);
	server_json_integer(json, "desktop_file_max_bytes", GAMETYPE_FOLDER_TEXT_SIZE - 1);
	server_json_string(json, "dedicated_file_rules", "Use [universal], [options] and a matching engine table. Do not mix with profile-only keys. Profile syntax is tried first.");
	server_json_object_begin(json, "dedicated");
	server_json_integer(json, "max_rules", SERVER_RULES_MAXIMUM);
	server_json_string(json, "defaults", "Omit unset fields to inherit the selected base.");
	server_status_gametypes(json);
	server_json_object_end(json);
	server_json_array_begin(json, "bases");
	for (base = 0; base < server_builtin_count; base++)
	{
		int fixed = server_builtin_teams(base);
		server_json_object_begin(json, NULL);
		server_json_string(json, "name", server_builtins[base].name);
		server_json_string(json, "engine", server_engine_name(server_builtins[base].engine));
		server_json_boolean(json, "teams", server_builtins[base].default_teams);
		server_json_boolean(json, "fixed_teams", fixed >= 0);
		server_json_boolean(json, "score_from_weapon_ladder", !strcmp(server_builtins[base].name, "gun_game"));
		server_json_boolean(json, "external_opence", server_builtins[base].opence);
		server_json_boolean(json, "dedicated_file", server_builtins[base].engine != SERVER_ENGINE_BOMB);
		server_json_boolean(json, "requires_delta_bomb", server_builtins[base].engine == SERVER_ENGINE_BOMB);
		server_json_object_end(json);
	}
	server_json_array_end(json);
	server_json_array_begin(json, "profile_fields");
	for (field = SERVER_GAMETYPE_SCORE_LIMIT; field < SERVER_GAMETYPE_FIELDS; field++)
	{
		const struct server_gametype_field *spec = &server_gametype_fields[field];
		int team_rule = field == SERVER_GAMETYPE_FORCE_TEAM_SPAWNS;
		int specialized = field >= SERVER_GAMETYPE_INFECTION_INITIAL_ZOMBIES;
		long value = 0;
		if (field == SERVER_GAMETYPE_INFECTION_INITIAL_ZOMBIES)
		{
			/* Preserve the original mode-specific rules array for existing consumers. */
			server_json_array_end(json);
			server_json_array_begin(json, "rules");
		}
		if (specialized)
		{
			for (base = 0; base < server_builtin_count; base++)
				if (server_mode_field_allowed(base, field) && (!team_rule || server_builtins[base].default_teams))
					break;
			if (base == server_builtin_count)
				continue;
			value = server_gametype_rule_default(base, field);
		}
		server_json_object_begin(json, NULL);
		server_json_string(json, "key", spec->key);
		server_json_string(json, "label", spec->label);
		if (!specialized)
		{
			server_json_string(json, "engine", spec->engine ? server_engine_name(spec->engine) : "all");
			server_json_null(json, "default");
		}
		else if (team_rule)
			server_json_boolean(json, "requires_teams", TRUE);
		else
			server_json_string(json, "base", server_builtins[base].name);
		if (spec->unit)
			server_json_string(json, "unit", spec->unit);
		if (spec->kind == SERVER_FIELD_CHOICE)
		{
			int choice;
			server_json_string(json, "type", "choice");
			server_json_array_begin(json, "choices");
			for (choice = 0; choice < spec->choice_count; choice++)
				server_json_string(json, NULL, spec->choices[choice].name);
			server_json_array_end(json);
			for (choice = 0; specialized && choice < spec->choice_count; choice++)
				if (spec->choices[choice].value == value)
					server_json_string(json, "default", spec->choices[choice].name);
		}
		else if (spec->kind == SERVER_FIELD_BOOLEAN)
		{
			server_json_string(json, "type", "boolean");
			if (specialized)
				server_json_boolean(json, "default", value != 0);
		}
		else
		{
			server_json_string(json, "type", "integer");
			server_json_integer(json, "minimum", spec->minimum);
			server_json_integer(json, "maximum", spec->maximum);
			if (specialized)
				server_json_integer(json, "default", value);
		}
		server_json_object_end(json);
	}
	server_json_array_end(json);
	server_json_object_end(json);
}
#endif

static void print_spark_authoring(void)
{
	struct server_json json;
	struct config_setting_info info;
	int index, failed;
	size_t feature;

	server_json_begin(&json);
	server_json_object_begin(&json, NULL);
	server_json_string(&json, "schema", "spark-forerunner.authoring");
	server_json_integer(&json, "contract_version", 1);
	server_json_string(&json, "commit", build_identity_commit());
	server_json_array_begin(&json, "map_requirements");
	for (feature = 0; feature < sizeof(spark_map_features) / sizeof(spark_map_features[0]); feature++)
	{
		spark_requirement(&json, spark_map_features[feature].name,
			!strcmp(spark_map_features[feature].name, SPARK_INFECTION_OBJECTIVES) ? "multiplayer_infection" :
			!strcmp(spark_map_features[feature].name, SPARK_SURVIVAL_SCORE) ? "multiplayer_slayer" :
			(!strcmp(spark_map_features[feature].name, SPARK_CONQUEST_AWARDS) ||
			 !strcmp(spark_map_features[feature].name, SPARK_CONQUEST_LOCKS) ||
			 !strcmp(spark_map_features[feature].name, SPARK_CONQUEST_OUTPUTS) ||
			 !strcmp(spark_map_features[feature].name, SPARK_CONQUEST_PROGRESS)) ? "multiplayer" :
			spark_map_features[feature].extraction_only ? "extraction" :
			spark_map_features[feature].campaign_only ? "campaign" : "all");
	}
	spark_requirement(&json, MCC_CACHE_EXPANDED_TAG_SPACE_FEATURE, "mcc13");
	spark_requirement(&json, MCC_CACHE_EXTENDED_SKY_SLOTS_FEATURE, "mcc13");
	spark_requirement(&json, MCC_CACHE_SHARED_SOUND_FEATURE, "mcc13");
	spark_requirement(&json, MCC_CACHE_INHERITED_BANKS_FEATURE, "mcc13");
	spark_requirement(&json, "extraction.megaworld.v1", "regional_extraction");
	spark_requirement(&json, "extraction.regional_pools.v1", "regional_extraction");
	spark_requirement(&json, "extraction.regional_pools.v2", "regional_extraction");
	spark_requirement(&json, "extraction.supply.v1", "regional_extraction");
	spark_requirement(&json, "extraction.passenger_fares.v1", "regional_extraction");
	server_json_array_end(&json);
	#if HALO_MCC && defined(HALO_64BIT)
	server_json_object_begin(&json, "mcc_inherited_banks");
	server_json_string(&json, "requires", MCC_CACHE_INHERITED_BANKS_FEATURE);
	server_json_string(&json, "source", "Halo CE MCC13 packages with partial companion bitmaps.map or sounds.map. Keep game resources local. Reload after edits.");
	server_json_string(&json, "validation", "Host and guest must match each used shared bank as well as the map and its companions. Install the same MCC content on both PCs.");
	server_json_string(&json, "readback", "The runtime log lists shared files supplying omitted members. Not a LiveLink edit.");
	server_json_object_end(&json);
	server_json_object_begin(&json, "mcc_shared_sounds");
	server_json_string(&json, "requires", MCC_CACHE_SHARED_SOUND_FEATURE);
	server_json_string(&json, "source", "Halo CE MCC13. Keep native sound definitions and external samples. No cache rewrite or live edit.");
	server_json_string(&json, "validation", "On load each peer checks its selected shared sounds.map. Grouped samples require matching tag, range, permutation, format and size. Local package banks retain precedence.");
	server_json_string(&json, "readback", "Check the selected sounds.map in the runtime log and the loaded map identity. A capability flag alone does not prove local files are present.");
	server_json_object_end(&json);
	server_json_object_begin(&json, "extractionPassengerFares");
	server_json_string(&json, "requires", "extraction.passenger_fares.v1");
	server_json_string(&json, "rows", "Optional array. One per unsc or cov. price 1..1000000 whole credits, destination 1..31 label for the faction field zone.");
	server_json_string(&json, "route", "Named passenger craft with home and field volumes, boarding and landing groups. Book in Field Kit after Deploy. Charge once at occupied arrival. Omit for free travel. Emergency return is free.");
	server_json_object_end(&json);
	server_json_object_begin(&json, "regional_positions");
	server_json_string(&json, "requires", "playtest.regional_positions.v1");
	server_json_string(&json, "activation", "Independent regional room v1, acknowledged BSP and receiver FRP1. Automatic, no map flag.");
	server_json_string(&json, "limits", "Host position every six ticks, expires after 18 ticks. Friendly indicators only for rendered neighbors. No foreign physics or hit authority.");
	server_json_object_end(&json);
#endif
#if defined(HALO_CUSTOM_EDITION) && defined(HALO_GAME_BROWSER) && !defined(HALO_BROWSER)
	server_json_object_begin(&json, "multiplayer_map_preview");
	server_json_string(&json, "game", "halo1");
	server_json_string(&json, "sidecar", "<map-basename>.bmp beside the local CE, HaloMD or Halo PC map");
	server_json_string(&json, "format", "Windows BMP, uncompressed BGR24 or BGRX32. Center crop to 140:114. No map rebuild.");
	server_json_integer(&json, "max_dimension", 8192);
	server_json_integer(&json, "max_bytes", 67108864);
	server_json_boolean(&json, "live_edit", FALSE);
	server_json_string(&json, "readback", "Restart after changing local art. Check Online Games, PC lobby and the selected voting row. Missing art may fall back to a cached preview or placeholder.");
	server_json_string(&json, "authority", "Artwork is local. The dedicated host controls server.rotation and server.map_vote (default off), 2-8 choices (4), 5-120 seconds (20).");
	server_json_string(&json, "wire", "Native 45 vote status. Qualified map names must fit 31 printable ASCII bytes or the host sends the legacy leaf. No image transfer.");
	server_json_object_end(&json);
#endif
#if defined(HALO_GAME_BROWSER) && !defined(HALO_BROWSER)
	server_json_object_begin(&json, "infection_forms");
	server_json_string(&json, "game", "halo1");
	server_json_string(&json, "mode", "infection");
	server_json_string(&json, "display", "display.infection_forms");
	server_json_string(&json, "environment", "HALO_INFECTION_FORMS");
	server_json_string(&json, "default", "classic");
	server_json_string(&json, "values", "classic|human|elite");
	server_json_string(&json, "human", "characters\\floodcombat_human\\floodcombat_human");
	server_json_string(&json, "elite", "characters\\floodcombat elite\\floodcombat elite");
	server_json_string(&json, "formats", "CE multiplayer cache with mode or mod2 and antr. A biped using the same model may reference a renamed graph.");
	server_json_string(&json, "validation", "Match node counts and nonzero checksums. Include a base idle clip. Missing forms fall back to the other compatible form, then classic.");
	server_json_string(&json, "authority", "Local display only. Host assigns Infection roles. No sidecar or network override.");
	server_json_boolean(&json, "live_edit", FALSE);
	server_json_string(&json, "reload", "Rebuild changed model or animation tags into the map. Apply display changes next match.");
	server_json_string(&json, "readback", "Video Setup > Camera & Viewmodels > Infection Look. For nonclassic requests check the infection: requested log and inspect a living infected player on foot.");
	server_json_object_end(&json);
#endif
	server_json_object_begin(&json, "shield_look");
	server_json_string(&json, "game", "halo1");
	server_json_string(&json, "formats", "Native player bipeds with the stock shield, hands and noise volume. Custom shaders and replacement textures keep their authored effects.");
	server_json_string(&json, "display", "display.shield_look");
	server_json_string(&json, "default", "classic");
	server_json_string(&json, "enhanced", "classic_with_sprinkles");
	server_json_string(&json, "arms", "display.viewmodel_shield");
	server_json_string(&json, "host", "network.allow_shield_look");
	server_json_boolean(&json, "host_default", FALSE);
	server_json_string(&json, "authority", "Local and cooperative players choose independently. Competitive games require host permission.");
	server_json_string(&json, "validation", "TOML string for Shield Look, booleans for host permission and first-person shields. No change to damage, recharge timing or map data.");
	server_json_string(&json, "wire", "Native 45, optional reliable host policy 113. Competitive clients without permission use Classic.");
	server_json_string(&json, "readback", "Video Setup > Extra Effects > Shield Look. Host Rules or sv_set network.allow_shield_look. Inspect a depleted and recharging shield.");
	server_json_string(&json, "reload", "In-game setting or host sv_set. No rebuild. No LiveLink map property.");
	server_json_object_end(&json);
#ifdef SPARK_PAIR_CHECK
	server_json_object_begin(&json, "world_tracing");
	server_json_string(&json, "game", "halo1");
	server_json_string(&json, "formats", "Native shader_environment (senv) on supported BSP surfaces. Win64 Vulkan preview with OpenRemix.");
	server_json_string(&json, "setting", "display.world_tracing");
	server_json_string(&json, "environment", "HALO_WORLD_TRACING");
	server_json_string(&json, "default", "off");
	server_json_string(&json, "values", "off|ray|path");
	server_json_boolean(&json, "rgb_mask_binding_compiled", pathtrace_provider_has_mask_binding());
	server_json_boolean(&json, "specular_tint_binding_compiled", pathtrace_provider_has_tint_binding());
	server_json_boolean(&json, "layer_gloss_binding_compiled", pathtrace_provider_has_layer_gloss_binding());
	server_json_string(&json, "layer_gloss", "Keep native senv type and detail alpha. On cutouts, types 0 and 1 use detail gloss while base alpha stays coverage. Type 2 skips cutout gloss. Requires a matching provider and roughness below 0.85.");
	server_json_string(&json, "validation", "Bump map is specular mask requires a bitmap with RGB weights and finite U/V repeats from 0.0001 to 1024. Do not supply a normal in that slot. Use positive finite specular brightness and nonnegative finite perpendicular and parallel RGB colors for tinted highlights.");
	server_json_string(&json, "serialization", "Use the existing environment flags, bump map reference and scale. Keep cutout alpha, native lightmap and detail textures.");
	server_json_string(&json, "authority", "Local display only. No change to simulation or multiplayer.");
	server_json_boolean(&json, "live_edit", FALSE);
	server_json_string(&json, "reload", "Rebuild the map after tag edits. Select Lighting > World Tracing before private Play.");
	server_json_string(&json, "readback", "A compiled binding still requires provider support. If the log reports layer gloss unavailable, detail colors remain active. Compare native RGB reflection masks uploaded/requested with the BSP, inspect native specular tints for view dependent or scalar fallback and check for traced composition before the HUD or raster fallback.");
	server_json_object_end(&json);
#endif
	server_json_object_begin(&json, "desktop_picture");
	server_json_string(&json, "game", "halo1");
	server_json_string(&json, "formats", "All supported CE maps on desktop Vulkan, D3D11 and OpenGL.");
	server_json_object_begin(&json, "dithering");
	server_json_string(&json, "setting", "display.dithering");
	server_json_string(&json, "environment", "HALO_DITHERING");
	server_json_boolean(&json, "default", FALSE);
	server_json_string(&json, "backend", "Desktop OpenGL, fixed-point 8 or 10 bit output only. No scRGB, Vulkan, D3D11 or headset pass.");
	server_json_string(&json, "behavior", "Local stationary grain after gamma. Uses a 16-bit per channel SDR color target. No changes to authored lighting.");
	server_json_string(&json, "readback", "Video Setup > Extra Effects > Dithering. Confirm active steps in the display log.");
	server_json_object_end(&json);
	server_json_string(&json, "setting", "display.gamma");
	server_json_string(&json, "environment", "HALO_GAMMA");
	server_json_real(&json, "default", 1.0);
	server_json_real(&json, "min", 0.5);
	server_json_real(&json, "max", 2.0);
	server_json_string(&json, "serialization", "Finite number in config.toml [display]. Validate before launch.");
	server_json_string(&json, "authority", "Local player display only. The host does not override it.");
	server_json_string(&json, "behavior", "Picture and HUD raised to 1/gamma. Original at 1. Does not change map lightmaps or headset views.");
	server_json_string(&json, "reload", "Apply in settings, or pass to private Play before launch. No content rebuild.");
	server_json_boolean(&json, "live_edit", FALSE);
	server_json_object_end(&json);
	{
		static const char *const difficulties[] = { SERVER_COOP_DIFFICULTIES, NULL };
#if (defined(_WIN32) || defined(__linux__) || defined(__APPLE__)) && !defined(HALO_SERVER) && \
	!defined(HALO_ANDROID) && !defined(HALO_BROWSER) && !defined(HALO_CONSOLE) && !defined(HALO_WEB)
		server_json_object_begin(&json, "host_coop_continue");
		server_json_string(&json, "game", "halo1");
#ifdef HALO_CUSTOM_EDITION
		server_json_string(&json, "formats", "Stock Xbox-format campaigns and Custom Edition campaign caches on PC. No MCC, Stubbs or authored rounds.");
		server_json_object_begin(&json, "custom_edition");
		server_json_string(&json, "map", "basename@ce");
		server_json_string(&json, "entry", "Select the same CE campaign > Game Setup > Difficulty > Continue Checkpoint > Start Game.");
		server_json_string(&json, "serialization", "One private coop-ce.bin per host profile, separate from stock. A new CE checkpoint replaces the previous CE checkpoint.");
		server_json_string(&json, "excludes", "Dedicated server, local split screen, Forge, Extraction, Firefight and authored rounds.");
		server_json_boolean(&json, "experimental", TRUE);
		server_json_boolean(&json, "live_edit", FALSE);
		server_json_object_end(&json);
#else
		server_json_string(&json, "formats", "Stock Xbox-format CE campaign missions on PC. No MCC, Stubbs or authored modes.");
#endif
		server_json_string(&json, "entry", "Chupathingy: Select Map > saved mission > Game Setup > Difficulty > Continue Checkpoint > Start Game. Gearbox: Host Co-op > Singleplayer > Continue > Server Setup > Start.");
		server_json_string(&json, "authority", "Listen host, player one profile. Guests use normal checkpoint synchronization.");
		server_json_string(&json, "default", "Choose a mission for a fresh start. Continue uses the saved mission and difficulty.");
		server_json_string(&json, "serialization", "One local coop-host.bin per host profile for stock missions. Contains a native checkpoint, vehicle homes and guidance. Private, never distributed or authored.");
		server_json_string(&json, "validation", "Same profile, loaded scenario, map checksum, difficulty, spawn count, native layout and intact record. Reconcile the current session roster.");
		server_json_string(&json, "reload", "Choose Continue before starting the next lobby. No LiveLink writes or cache rebuild.");
		server_json_string(&json, "readback", "Mission and difficulty in the host picker. Host debug.txt reports saved and continued ticks or rejection.");
		server_json_boolean(&json, "live_edit", 0);
		server_json_object_end(&json);
#endif
		server_json_object_begin(&json, "dedicated_coop_rotation");
		server_json_string(&json, "game", "halo1");
		server_json_string(&json, "formats", "Installed Xbox, Custom Edition and MCC campaign caches. Use the full level from GET /api/maps campaigns.");
		server_json_string(&json, "entry", "Dedicated server > Rotation > Gametype > Co-op");
		server_json_string(&json, "authority", "Dedicated host. Only operators with rotation permission can change the schedule.");
		server_json_string(&json, "setting", "server.rotation");
		server_json_string(&json, "completion", "A scripted campaign win follows the scheduled entry on dedicated hosts. Listen hosts keep normal campaign order.");
		server_json_string(&json, "environment", "HALO_SERVER_ROTATION");
		server_json_string(&json, "default_setting", "server.coop_difficulty");
		server_json_string(&json, "default", "normal");
		server_json_array_begin(&json, "difficulty");
		for (int i = 0; difficulties[i]; ++i)
			server_json_string(&json, NULL, difficulties[i]);
		server_json_array_end(&json);
		server_json_string(&json, "serialization", "Comma-separated server.rotation entries. <level>:coop[+difficulty=name][+riding=true|false]. Use TOML literal strings for paths.");
		server_json_string(&json, "validation", "Campaign only. A difficulty name or 0..3 overrides this entry only. Omit difficulty or riding to inherit the server setting.");
		server_json_string(&json, "reload", "Save the rotation in the panel or load server settings on startup. Applies when a new lobby selects the entry. No map rebuild.");
		server_json_string(&json, "readback", "GET /api/rotation entries[].coop_difficulty gives the resolved name. rules.difficulty is present only on explicit overrides.");
		server_json_boolean(&json, "live_edit", 0);
		server_json_object_end(&json);
	}
	server_json_object_begin(&json, "network_session");
	server_json_string(&json, "game", "halo1");
	server_json_string(&json, "formats", "Native CE runtime multiplayer and co-op maps, including System Link. No map or mode field.");
	server_json_string(&json, "serialization", "Profile config.toml [network]. Apply before launching each process. No map rebuild.");
	server_json_string(&json, "readback", "Launcher > Settings > Network. Dedicated hosts use their own profile and network log.");
	server_json_boolean(&json, "live_edit", 0);
	server_json_object_begin(&json, "online");
	server_json_string(&json, "setting", "network.online");
	server_json_string(&json, "environment", "HALO_NET_ONLINE");
	server_json_boolean(&json, "default", 1);
	server_json_string(&json, "authority", "Local machine. Boolean. Off pauses automatic internet requests. System Link, Direct IP, loopback and requested updates remain available.");
	server_json_object_end(&json);
	server_json_object_begin(&json, "lobby_timeout");
	server_json_string(&json, "setting", "network.lobby_timeout");
	server_json_string(&json, "environment", "HALO_NET_LOBBY_TIMEOUT");
	server_json_integer(&json, "default", 30);
	server_json_integer(&json, "min", 0);
	server_json_integer(&json, "max", 3600);
	server_json_string(&json, "authority", "Host only. Integer seconds of silence after a guest has the map. Zero disables. Active transfers and loading after countdown use separate rules.");
	server_json_object_end(&json);
	server_json_object_end(&json);
	server_json_object_begin(&json, "internet_host_listing");
	server_json_string(&json, "game", "halo1");
	server_json_string(&json, "formats", "Campaign co-op and competitive maps supported by Create Game > Internet.");
	server_json_string(&json, "coop", "network.coop_public");
	server_json_boolean(&json, "coop_default", 0);
	server_json_string(&json, "competitive", "network.host_public");
	server_json_boolean(&json, "competitive_default", 1);
	server_json_string(&json, "scope", "Host only. Public listing is independent of join permissions. No map or sidecar fields.");
	server_json_string(&json, "serialization", "Boolean in config.toml. Changing the co-op listing saves that choice. Competitive changes apply to this session.");
	server_json_string(&json, "readback", "Create Game > Internet > Server Setup > Listing after map selection. Reopen setup to verify the next game's default.");
	server_json_boolean(&json, "live_edit", 0);
	server_json_object_end(&json);
	server_json_object_begin(&json, "weapon_inspect");
	server_json_string(&json, "game", "halo1");
	server_json_string(&json, "binding", "controls.inspect");
	server_json_string(&json, "default", "I");
	server_json_string(&json, "formats", "Native Halo CE first-person animation graphs.");
	server_json_string(&json, "scope", "Local keyboard player on foot in first person. Excludes tracked hands and spectator views.");
	server_json_string(&json, "validation", "The weapon needs a posing animation. Combat and zoom take priority.");
	server_json_string(&json, "readback", "Controls Setup > Camera > Inspect Weapon. Saved with the keyboard profile.");
	server_json_boolean(&json, "live_edit", 0);
	server_json_object_end(&json);
	server_json_object_begin(&json, "multiplayer_hud");
	server_json_string(&json, "game", "halo1");
	server_json_string(&json, "formats", "Native multiplayer maps, including CE. Uses existing localized game messages.");
	server_json_object_begin(&json, "teammate_names");
	server_json_string(&json, "binding", "controls.teammate_names");
	server_json_string(&json, "default", "Alt+H");
	server_json_string(&json, "filter", "display.player_names");
	server_json_string(&json, "host", "network.allow_player_names");
	server_json_string(&json, "scope", "Toggle permitted allied overhead names locally for this session. Enemy names and ally markers are unchanged.");
	server_json_string(&json, "validation", "Use a keyboard or mouse binding from Controls Setup > Actions. Host permission and the player-name filter still apply.");
	server_json_string(&json, "reload", "Key bindings persist in the profile. Visibility resets on restart. No map rebuild, LiveLink property or network message.");
	server_json_object_end(&json);
	server_json_string(&json, "display", "display.kill_feed");
	server_json_boolean(&json, "display_default", FALSE);
	server_json_string(&json, "host", "network.kill_feed");
	server_json_boolean(&json, "host_default", TRUE);
	server_json_string(&json, "authority", "A host may suppress the optional bystander feed. Each client chooses locally. Personal messages and scores are unchanged.");
	server_json_string(&json, "validation", "Boolean TOML settings. No map or mode changes. No kill history or extra scoring event.");
	server_json_string(&json, "readback", "Pause > Network Setup > Multiplayer HUD. Host Rules or sv_set network.kill_feed. Verify on a bystander with a free HUD slot.");
	server_json_string(&json, "wire", "Native 45, optional reliable host policy 114. Older clients may ignore the setting.");
	server_json_string(&json, "reload", "In-game display toggle or live host sv_set. No rebuild. No LiveLink map property.");
	server_json_object_end(&json);
	server_json_object_begin(&json, "custom_mode");
	server_json_string(&json, "requires", "mode.identity.v1");
	server_json_string(&json, "mode", "^[A-Za-z0-9][A-Za-z0-9._-]{0,62}$");
	server_json_array_begin(&json, "runtimeMode");
	server_json_string(&json, NULL, "campaign");
	server_json_string(&json, NULL, "multiplayer");
	server_json_string(&json, NULL, "firefight");
	server_json_string(&json, NULL, "zombieSurvival");
	server_json_string(&json, NULL, "extraction");
	server_json_array_end(&json);
	server_json_string(&json, "rules", "Compile events, conditions and actions into scenario HaloScript");
	server_json_string(&json, "team_spawns", "Teamplay Options > Force Team Spawns or +force_team_spawns=true. Provide red and blue CTF starts in each active region. Otherwise normal starts apply.");
	server_json_object_begin(&json, "enemy_vehicle_entry");
	server_json_string(&json, "game", "Halo CE multiplayer");
	server_json_string(&json, "property", "enemy_vehicle_entry");
	server_json_boolean(&json, "default", FALSE);
	server_json_string(&json, "type", "boolean");
	server_json_string(&json, "gametype", "gametypes/<name>.toml [vehicles] enemy_vehicle_entry");
	server_json_string(&json, "rotation", "[universal] enemy_vehicle_entry or +enemy_vehicle_entry=true");
	server_json_string(&json, "override", "Dedicated [server] enemy_vehicle_entry only when enemy_vehicle_entry_override_gametype is true.");
	server_json_string(&json, "behavior", "Allow an open seat in a vehicle occupied by opponents. Standard seat checks still apply. No hijacking.");
	server_json_string(&json, "authority", "Local or host at match start. Network play requires compatible peers when enabled.");
	server_json_string(&json, "readback", "network test: enemy vehicle entry at tick 30");
	server_json_boolean(&json, "live_edit", FALSE);
	server_json_object_end(&json);
	server_json_string(&json, "server_rules", "Dedicated /api/gametypes lists valid values. Use [options] force_team_spawns and [slayer] infection_* or gun_game_* with the corresponding base.");
#if defined(HALO_GAME_BROWSER) && !defined(HALO_CONSOLE_NO_NETWORK_TEST)
	spark_host_presets(&json);
	server_json_string(&json, "gametype_file", "CE multiplayer. HALO_NETWORK_TEST=local:<map>:file:<name> or host:<map>:file:<name>. Host reads gametypes/<name>.toml under HALO_SAVE_ROOT at game setup. Write lowercase stems matching [a-z0-9][a-z0-9_-]{0,30}. Direct file: lookup ignores ASCII case and rejects ambiguous filenames. Use server_rules format. Restart match to apply. Invalid rules exit 2.");
	server_json_object_begin(&json, "gametype_rotation");
	server_json_string(&json, "game", "Halo CE multiplayer");
	server_json_string(&json, "launch", "HALO_NETWORK_TEST=host:<map>+<map>:file:<name>,file:<name>");
	server_json_string(&json, "rules", "One round per variant. Read gametype_file on the host at each setup. Leave HALO_NETWORK_TEST_SCORE unset for authored scores.");
	server_json_string(&json, "maps", "Use installed maps only. Missing entries are skipped. Reuse the last installed map for additional rounds.");
	server_json_integer(&json, "path_bytes", 127);
	server_json_integer(&json, "stem_bytes", 31);
	server_json_string(&json, "validation", "No empty entries. Check expanded map paths and each TOML file before launch. Exit 2 on invalid selection.");
	server_json_boolean(&json, "live_edit", FALSE);
	server_json_string(&json, "readback", "Match each network test: game line to the loaded TOML, active engine, score and map on both peers.");
	server_json_object_end(&json);
#if HALO_SERVER_BUILD
	server_json_string(&json, "opence_file_bases", "swat|infection|gun_game|hardcore|hardcore_ctf|hardcore_oddball|hardcore_king");
	server_json_string(&json, "opence_file_limits", "Direct play and Create Game. PC Custom list or Game Setup game type arrows. No legacy profile conversion. Use Infection with teams and Gun Game without teams. Look for game types: loaded in the host log.");
#endif
	server_json_object_begin(&json, "legacy_gametype_import");
	server_json_string(&json, "source", "HALO_SAVE_ROOT/gametypes/<folder>/blam.lst");
	server_json_boolean(&json, "source_read_only", TRUE);
	server_json_integer(&json, "max_bytes", GAMETYPE_FOLDER_BLAM_SIZE);
	server_json_string(&json, "validation", "Halo PC, Custom Edition or Mac checksum. CTF, Slayer, Oddball, King or Race. See game types in debug.txt for conversion notes.");
	server_json_string(&json, "activation", "Load the main menu, then Create Game. Each changed source imports once. Existing files keep their names.");
	server_json_string(&json, "output", "HALO_SAVE_ROOT/gametypes/<name>.toml");
	server_json_string(&json, "hosting", "Use the generated file stem in gametype_file on the host. Guests do not need the file.");
	server_json_object_end(&json);
#endif
	server_json_object_begin(&json, "infection_objectives");
	server_json_string(&json, "requires", SPARK_INFECTION_OBJECTIVES);
	server_json_string(&json, "activation", "Host Infection. Unique optional device groups, initial 0. gs_inf_last_human is 1 while one human remains in play. Set gs_inf_survivors_safe >=0.5 for a human win. Elimination takes precedence.");
	server_json_object_end(&json);
	server_json_object_begin(&json, "survival_score");
	server_json_string(&json, "requires", SPARK_SURVIVAL_SCORE);
	server_json_string(&json, "activation", "Multiplayer or zombieSurvival, Slayer without kill-in-order. Include gs_survival_score script to credit hostile AI biped kills to the lethal player. Do not award these kills again in script.");
	server_json_string(&json, "recovery", "Same round only. AI points earned with a host-bound Delta account follow that account after departure. Anonymous slots start fresh. Team totals are retained.");
	server_json_object_end(&json);
	server_json_object_begin(&json, "conquest_outputs");
	server_json_string(&json, "requires", SPARK_CONQUEST_OUTPUTS);
	server_json_string(&json, "progress_requires", SPARK_CONQUEST_PROGRESS);
	server_json_string(&json, "lock_requires", SPARK_CONQUEST_LOCKS);
	server_json_string(&json, "award_requires", SPARK_CONQUEST_AWARDS);
	server_json_string(&json, "award_input", "Optional gs_score_red and gs_score_blue groups, default 0. A host transition to >=0.5 costs the opponent one ticket. Reset below 0.5 for a scoring tick to rearm.");
	server_json_string(&json, "lock_input", "Optional unique gs_hill_<id>_locked device group, default 0. Host reads >=0.5 to freeze capture and exclude this hill from ticket bleed. Ownership and contest signals remain live.");
	server_json_string(&json, "progress_groups", "gs_hill_<id>_red_progress, gs_hill_<id>_blue_progress (current phase fraction, frozen on contest, reset on neutralization or capture)");
	server_json_string(&json, "activation", "Team King, gs_conquest, 2-5 polygon hills");
	server_json_string(&json, "groups", "gs_hill_<id>_red, gs_hill_<id>_blue, gs_hill_<id>_contested (0/1), gs_tickets_red, gs_tickets_blue (remaining fraction)");
	server_json_string(&json, "usage", "Unique optional output groups. Read with device_group_get. Initialize tickets at 1, hills at 0.");
	server_json_object_end(&json);
	server_json_string(&json, "requiredMapFunctions", "Optional array of map_functions names for native and custom modes");
	server_json_object_end(&json);
#if defined(_WIN64) && defined(HALO_GAME_BROWSER) && !defined(HALO_SERVER)
	/* Desktop workflows are discovery metadata, never map requirements.
	 * Advertise the file formats without reporting live profile values. */
	server_json_object_begin(&json, "medal_icons");
	server_json_string(&json, "game", "halo1");
	server_json_integer(&json, "version", 1);
	server_json_string(&json, "source", "mods/<folder>/assets/medals/<key>.png");
	server_json_string(&json, "manifest", "mod.toml");
	server_json_integer(&json, "max_side", 4096);
	server_json_integer(&json, "max_bytes", 16777216);
	server_json_string(&json, "scope", "Local presentation only. No map edits, scoring changes or replication.");
	server_json_string(&json, "reload", "Enable the folder in Mods and restart. No LiveLink.");
	server_json_string(&json, "readback", "Check the runtime log and the medal HUD with display.medals enabled.");
	server_json_array_begin(&json, "keys");
	{
		int medal;
		for (medal = 0; medal < MEDAL_ICON_COUNT; ++medal)
			server_json_string(&json, NULL, medal_icon(medal)->key);
	}
	server_json_array_end(&json);
	server_json_object_end(&json);
	server_json_object_begin(&json, "sound_variations");
	server_json_string(&json, "game", "halo1");
	server_json_integer(&json, "max_permutations_per_range", 256);
	server_json_string(&json, "source", "Native CE sound tags and compatible loose sound mods. Linked starts must be between one and the total number of permutations.");
	server_json_string(&json, "selection", "Track eligible variations past 32. Skip fractions and forced choices still apply. Under allocation pressure fall back to 32.");
	server_json_string(&json, "reload", "Reload the map on each peer. No LiveLink or shared playback sequence.");
	server_json_object_end(&json);
	server_json_object_begin(&json, "campaign_coop");
	server_json_string(&json, "scope", "PC campaign profile and host settings. These keys are not mode sidecar overrides.");
	server_json_string(&json, "network.coop_team_wipe", "auto (default), revert, respawn or regroup. Regroup brings campaign allies together without rewinding. Revert requires a saved checkpoint with matching players and machines. Auto favors respawn in public games.");
	server_json_string(&json, "game.revive", "Off by default. Enable before starting. Requires compatible co-op and object sync on every peer. One rescue per body. Matching campaign checkpoints preserve spent rescues. Restored critical bodies die.");
	server_json_string(&json, "game.revive_seconds", "1 to 30 seconds, default 5. Hold Action near an incapacitated ally.");
	server_json_string(&json, "game.revive_bleed_seconds", "5 to 180 seconds, default 30.");
	server_json_string(&json, "display.death_camera", "Local presentation only. xbox (default), body or coop_eyes. After death, coop_eyes follows an eligible on-foot co-op teammate. Seated allies use the existing external view.");
	server_json_string(&json, "ally_weapon_poses", "Native pose first, then a compatible AI weapon class in the same seat. Requires a usable pose and a non-depleted weapon.");
	server_json_string(&json, "network.coop_allied_weapon_exchange", "Off by default. Enable on each peer for matching prompts. Face an armed ally on foot and hold Action. Host decides.");
	server_json_string(&json, "network.coop_script_adaptations", "CE co-op host, default true. AI-only waits allow one arrival without moving teammates. Gates gather and verify all arrivals. False preserves native script semantics. Set before map load.");
	server_json_string(&json, "network.coop_vehicle_rescue", "CE campaign host only, default false. Keep Vehicles tries to move the occupied vehicle during stranded rescue and BSP gathers. Fallback on foot. Excludes Extraction and AI-driven or recorded vehicles.");
	server_json_string(&json, "network.coop_vehicles", "none (default), per_player or multiplier. Uses native placements.");
	server_json_string(&json, "network.coop_pickups", "none (default), per_player or multiplier. Uses native placements.");
	server_json_string(&json, "display.on_foot_third_person", "Off by default. Local camera toggle defaults to Alt+V.");
	server_json_string(&json, "display.passenger_third_person", "Off by default. Local passenger camera.");
	server_json_string(&json, "campaign.bigger_battles", "Local CE campaign only, solo or split screen. off (default), 2x, 3x at level start. Legendary halves extras rounded up. Checkpoints retain the choice. Excludes Extraction and scripted Firefight. Online uses network.coop_enemies_mode.");
	server_json_string(&json, "game.vehicle_emp", "Boolean, default false. Local CE campaign only, excludes Extraction. Native damage effect EMP side effect on hull or rider cuts drive power for four seconds. Each hit refreshes. No network rule or live tag edit.");
	server_json_string(&json, "game.vehicle_hijack", "Boolean, default false. Local CE campaign only, excludes Extraction. Hold Action near an enemy seat. Melee a tank hatch or jump off. No network rule.");
	server_json_string(&json, "game.ragdolls", "Off by default. Local presentation.");
	server_json_object_end(&json);
#if HALO_MCC
#ifdef SPARK_PAIR_CHECK
	server_json_object_begin(&json, "scripted_nav_points");
	server_json_string(&json, "requires", SPARK_SCRIPTED_NAV_POINTS);
	server_json_integer(&json, "per_viewer", 64);
	server_json_integer(&json, "coop_replay_per_tick", 8);
	server_json_string(&json, "scope", "Halo CE native HUD scripts. Team and unit markers share the viewer limit. MCC breadcrumbs and revival guidance are separate.");
	server_json_string(&json, "activation", "activate_nav_point_flag/object or activate_team_nav_point_flag/object. Supply a HUD arrow name, viewer unit or team, valid cutscene flag or object, and vertical offset in world units.");
	server_json_string(&json, "lifetime", "Starts empty. A repeated target updates its marker. Use the matching deactivate command to release it. Compile and reload the map. No live edit.");
	server_json_string(&json, "authority", "Host scripts. Use matching builds for more than four. Check the local HUD and each late joiner's HUD after replay.");
	server_json_object_end(&json);
#endif
	server_json_object_begin(&json, "campaign_skulls");
	server_json_string(&json, "scope", "MCC campaign only for script globals. Configure game.mcc_skulls at start or set the boolean globals on the host. game.solo_skulls is local solo only.");
	server_json_string(&json, "prefix", "debug_ice_cream_flavor_status_");
	server_json_array_begin(&json, "names");
	for (short skull = 0; ; skull++)
	{
		char const *name = mcc_skull_name(skull);
		if (!name[0]) break;
		if (strcmp(name, "force_coop")) server_json_string(&json, NULL, name);
	}
	server_json_array_end(&json);
	server_json_object_end(&json);
#endif
	server_json_object_begin(&json, "firefight_host");
#if defined(_WIN64) && HALO_MCC && defined(HALO_GAME_BROWSER) && !defined(HALO_SERVER)
	server_json_object_begin(&json, "airlift");
	server_json_string(&json, "requires", SPARK_FIREFIGHT_AIRLIFT);
	server_json_string(&json, "menu", "Firefight > Enemy Settings > Airlift");
	server_json_string(&json, "setting", "network.firefight_require_airlift");
	server_json_string(&json, "policy", "Co-op host, Runtime Waves only. Auto (false, default) allows ground arrival if no craft is named. Required (true) needs a route for each faction that can spawn, including leaders. Scripted waves retain control.");
	server_json_string(&json, "unsc", "ff_pelican");
	server_json_string(&json, "covenant", "ff_spirit");
	server_json_string(&json, "placement", "Dedicated not-initially-placed hover-capable vehicle with compatible passenger seats. Crew seats do not count.");
	server_json_string(&json, "recordings", "Unique native <vehicle>_in and <vehicle>_out recordings. End inbound airborne with up.k >= 0.95 and safe exit clearance. End outbound out of sight.");
	server_json_string(&json, "flood", "Ground spawn at least four world units from each living player. Blocked placements retry without consuming quota.");
	server_json_object_end(&json);
#endif
	server_json_string(&json, "objectives_require", SPARK_FIREFIGHT_OBJECTIVES);
	server_json_string(&json, "objectives_scope", "Campaign cache on co-op host with Runtime Waves enabled. Script-owned waves retain control. Use unique optional device groups initialized to 0.");
	server_json_string(&json, "inputs", "gs_ff_generator_lost >=0.5 ends the defense in defeat. gs_ff_hold >=0.5 delays the next wave start.");
	server_json_string(&json, "outputs", "gs_ff_wave_live, gs_ff_wave_clear, gs_ff_round_clear, gs_ff_set_clear, gs_ff_victory, gs_ff_defeat (0/1 host levels)");
	server_json_string(&json, "menu", "Firefight > Wave Settings / Enemy Settings > Runtime Waves");
	server_json_string(&json, "scope", "Co-op host configuration at map start. Authored controllers retain wave ownership. These are not runtimeSettings overrides.");
	server_json_string(&json, "prefix", "network.firefight_");
	server_json_string(&json, "scripted_extras", "Default false preserves authored wave counts. True applies co-op Extra Enemies. Neither enables director spawning on scripted rounds.");
	server_json_string(&json, "waves", "wave_limit 0 endless or 1-999 (3), waves_per_round and rounds_per_set 0-32 (0 off)");
	server_json_string(&json, "population", "initial_enemies 1-32 (2), wave_growth 0-32 (0), active_limit 1-32 (32), spawn_interval 0-60 seconds (0). Carrier children share 32 slots and may exceed active_limit.");
	server_json_string(&json, "selection", "mix 0 default, 1 mixed, 2 Covenant, 3 Flood, 4 Grunts, 5 Elites, 6 Jackals, 7 Hunters, 8 hostile UNSC. Hostile actors within 20 units only. leader_every 0-999 (0 off) uses available Hunters or Elites.");
	server_json_string(&json, "placement", "origin 0 default, 1 per variant, 2 farthest. Explicit actor and optional spawn_encounter override local selection.");
	server_json_string(&json, "team", "points_per_kill 0-10000 (100), lives 0-99 (7), resupply and gear false by default");
	server_json_object_end(&json);
	server_json_object_begin(&json, "player_armor");
	server_json_string(&json, "runtime", "halo1");
	server_json_string(&json, "scope", "Local profile only. No host override or replication. Settings > Gameplay.");
	server_json_string(&json, "finish", "display.armor_finish selects stock cyborg channel C or other model channel A outside team games and co-op.");
	server_json_object_begin(&json, "regions");
	server_json_string(&json, "display.armor_helmet", "fr_helmet");
	server_json_string(&json, "display.armor_shoulders", "fr_shoulders");
	server_json_string(&json, "display.armor_chest", "fr_chest");
	server_json_object_end(&json);
	server_json_string(&json, "permutations", "Use exact region names in slots 0-7. Base permutation at 0. Stock cyborg helmet kits apply only without fr_helmet. Name optional nonrandom variants scout, recon or commando. Active nonzero permutations take priority.");
	server_json_string(&json, "unlock", "Scout, Recon and Commando require 10, 40 and 100 hostile Covenant kills or 3, 10 and 25 recorded multiplayer kills. Locked or absent parts keep their original presentation.");
	server_json_object_end(&json);
	server_json_object_begin(&json, "forge_editor");
	server_json_string(&json, "requires", "forge.hmv_base_placements.v1");
	server_json_string(&json, "palette", "Host or local. Search a category with Tab. Filters the map catalog before limiting results.");
	server_json_string(&json, "placement_preview", "Object name, valid pivot coordinates or blocked status. Revalidated on click.");
	server_json_string(&json, "placement_grid", "New host palette placements only, world XY in map units. Off by default, 0.05, 0.25 or 0.50.");
	server_json_integer(&json, "search_bytes", 20);
	server_json_integer(&json, "result_limit", 256);
	server_json_string(&json, "turn_axis", "World Z on a selected unused copy, subject to clearance and host authority");
	server_json_array_begin(&json, "host_yaw_steps_degrees");
	server_json_integer(&json, NULL, 5);
	server_json_integer(&json, NULL, 15);
	server_json_integer(&json, NULL, 45);
	server_json_integer(&json, NULL, 90);
	server_json_array_end(&json);
	server_json_integer(&json, "guest_yaw_step_degrees", 90);
	server_json_string(&json, "guest_rotation", "forge.guest_rotate.v1");
	server_json_string(&json, "guest_placements", "forge.guest_placements.v1");
	server_json_string(&json, "physics", "forge.live_physics.v1");
	server_json_object_end(&json);
	server_json_object_begin(&json, "live_link");
	server_json_string(&json, "format", "HMV");
	server_json_string(&json, "session_variable", "HALO_SPARK_FORGE_LIVE");
	server_json_string(&json, "token_pattern", "^[0-9a-f]{32}$");
	server_json_string(&json, "request", "spark-<token>-in.hmv");
	server_json_string(&json, "readback", "spark-<token>-out.hmv");
	server_json_string(&json, "revision", "Copy the latest Spark Live <revision> description. Wait for a new revision and verify the accepted position.");
	server_json_string(&json, "operation", "Position only, one record and one tag path. Preserve map checksum, tag, team, rotation and fixed physics. Destination must be clear.");
	server_json_string(&json, "local_forge", "forge.hmv_live_fixed_scenery.v1");
	server_json_string(&json, "private_lan_forge", "forge.hmv_live_fixed_network_objects.v1");
	server_json_string(&json, "campaign", "forge.hmv_live_campaign_scenery.v1");
	server_json_string(&json, "campaign_variable", "HALO_SPARK_CAMPAIGN_SCENERY");
	server_json_string(&json, "campaign_limits", "Private co-op host, one named unanimated scenery object, outside cinematics, regional gameplay and Firefight.");
	server_json_object_end(&json);
	server_json_object_begin(&json, "camera_recording");
	server_json_string(&json, "requires", "machinima.hrec_private_camera.v1");
	server_json_string(&json, "setting", "network.record_my_games");
	server_json_string(&json, "player_view_setting", "network.record_player_view");
	server_json_string(&json, "scope", "Personal HREC only, local operator 0. Host Machinima camera by default. Optional rendered player view in solo campaign, on hosts and clients. Never public.");
	server_json_string(&json, "solo_campaign", "Record My Games with Player View or detached Machinima. A checkpoint rewind or BSP change starts a separate take. Review in the same mission and BSP.");
	server_json_string(&json, "private_segments", "Private host, guest and solo recordings split automatically at Camera Review limits. Open each HREC separately on the matching map. Server archives are unchanged.");
	server_json_string(&json, "format", "HREC v2 little-endian");
	server_json_string(&json, "recovery", "Solo Camera Review can read complete blocks of interrupted private takes. Recovered playback is read-only and does not finalize an HREC for import.");
	server_json_integer(&json, "pose_record", 20);
	server_json_integer(&json, "pose_bytes", 44);
	server_json_integer(&json, "cut_bytes", 4);
	server_json_string(&json, "layout", "u32 tick, f32 position[3], forward[3], up[3], vertical FOV in radians. A cut contains only the tick.");
	server_json_string(&json, "cut_navigation", "Alt+[ and Alt+] pause at the previous or next shot boundary, including regional cuts.");
	server_json_integer(&json, "objects_record", 10);
	server_json_integer(&json, "object_bytes", 32);
	server_json_integer(&json, "removed_record", 11);
	server_json_integer(&json, "player_pose_record", 12);
	server_json_integer(&json, "player_pose_bytes", 28);
	server_json_integer(&json, "actor_record", 22);
	server_json_integer(&json, "loose_weapon_record", 24);
	server_json_integer(&json, "projectile_record", 25);
	server_json_string(&json, "actor_setting", "network.record_actor_poses");
	server_json_string(&json, "actor_scope", "Optional private Camera Review snapshots of animated units, held and loose weapons every three ticks and on cuts. Modeled projectiles on camera ticks.");
	server_json_string(&json, "take_export", "Camera Review > Export take");
	server_json_string(&json, "take_folder", "recordings/exports");
	server_json_string(&json, "take_scope", "HREC v2 camera and map identity, optional BSPs, actor poses and game audio. Excludes player, chat and match telemetry. Reopen on the matching map from recordings.");
	server_json_integer(&json, "audio_record", 23);
	server_json_string(&json, "audio_setting", "network.record_game_audio");
	server_json_string(&json, "audio_scope", "Optional private PC game mix before chat. Tick u32 followed by 1-6000 stereo PCM16LE frames at 24000 Hz ending at the camera sample.");
	server_json_integer(&json, "region_record", 21);
	server_json_integer(&json, "region_bytes", 6);
	server_json_string(&json, "region_binding", "Optional u32 tick, u16 BSP. Match the preceding pose tick once, validate the BSP against the map, cut on BSP change.");
	server_json_object_end(&json);
#endif
	hs_spark_map_functions(&json);
	server_json_array_begin(&json, "runtime_settings");
	for (index = 0; config_setting_info(index, &info); index++)
	{
		if (!info.written)
			continue;
#if !defined(ARK_ODST_PATCH_LEVEL) || ARK_ODST_PATCH_LEVEL < 8
		if (!strcmp(info.name, "launcher.ark_local_difficulty"))
			continue;
#endif
		server_json_object_begin(&json, NULL);
		server_json_string(&json, "name", info.name);
		server_json_string(&json, "type", info.type);
		server_json_string(&json, "default_text", info.default_text);
		if (config_setting_word(info.name, 0))
		{
			int choice;
			const char *word;
			server_json_array_begin(&json, "choices");
			for (choice = 0; (word = config_setting_word(info.name, choice)) != NULL; choice++)
				server_json_string(&json, NULL, word);
			server_json_array_end(&json);
		}
		if (info.comment)
			server_json_string(&json, "help", info.comment);
		server_json_object_end(&json);
	}
	server_json_array_end(&json);
	server_json_object_end(&json);
	failed = json.failed || puts(server_json_text(&json)) == EOF;
	server_json_free(&json);
	exit(failed ? EXIT_FAILURE : EXIT_SUCCESS);
}
#endif

/* the command line's arguments that are answered and end the process */
static void answer_command_line(void)
{
	char argument[1024];
	int index;

	for (index = 1; posix_command_line_argument(index, argument, sizeof(argument)); index++)
	{
#ifdef SPARK_PAIR_CHECK
#ifdef _WIN64
		if (!strcmp(argument, "--mode") || !strncmp(argument, "--mode=", 7))
		{
			char next[1024];
			char const *id = argument[6] == '=' ? argument + 7 :
				(posix_command_line_argument(index + 1, next, sizeof(next)) ? next : "");
			if (!_stricmp(id, "reach") || !_stricmp(id, "haloreach") ||
				!_stricmp(id, "maps_reach") || !_stricmp(id, "maps_haloreach"))
			{
				fprintf(stderr, "Halo Reach content detection only. No playable runtime is available.\n");
				exit(SERVER_EXIT_CONFIGURATION);
			}
#ifdef HALO_HALO2
			/* The native title selector validates the requested file set.
			 * Leave external-only modes to the component check below. */
			if (halo2_files_pick(id, NULL) || !_stricmp(id, HALO3ODST_FILES_MODE_ID) ||
				!_stricmp(id, HALO3ODST_FILES_FOLDER))
				continue;
#endif
			for (int game = 0; game < ARK_GAME_COUNT; ++game)
			{
				if (!_stricmp(id, "ark") || !_stricmp(id, ark_games[game].mode) ||
					(ark_games[game].disc && (!_stricmp(id, ark_games[game].disc) || !_stricmp(id, ark_games[game].mcc))))
				{
					fprintf(stderr, "Mode %s requires the separate Ark component. Open Select Game with --setup.\n", id);
					exit(SERVER_EXIT_CONFIGURATION);
				}
			}
		}
		if (!strcmp(argument, "--halo3-check-map"))
		{
			extern int halo3_check_map(char const *path);
			char path[1024];
			if (!posix_command_line_argument(index + 1, path, sizeof(path)) || !path[0])
			{
				fprintf(stderr, "--halo3-check-map requires a Halo 3 or ODST .map path.\n");
				exit(SERVER_EXIT_CONFIGURATION);
			}
			exit(halo3_check_map(path) ? EXIT_SUCCESS : SERVER_EXIT_CONFIGURATION);
		}
		if (!strcmp(argument, "--halo2-check-map"))
		{
			extern int halo2_check_map(char const *path, char *summary, size_t capacity);
			char path[1024];
			if (!posix_command_line_argument(index + 1, path, sizeof(path)))
			{
				fprintf(stderr, "--halo2-check-map requires a Halo 2 .map, .iso or .xiso path.\n");
				exit(SERVER_EXIT_CONFIGURATION);
			}
			exit(halo2_check_map(path, NULL, 0) ? EXIT_SUCCESS : SERVER_EXIT_CONFIGURATION);
		}
#endif
		if (!strcmp(argument, "--spark-authoring"))
		{
			char version[32];
			if (!posix_command_line_argument(index + 1, version, sizeof(version)) || strcmp(version, "1"))
			{
				fprintf(stderr, "--spark-authoring: supported Spark contract version is 1\n");
				exit(SERVER_EXIT_CONFIGURATION);
			}
			print_spark_authoring();
		}
		if (!strcmp(argument, "--spark-check-campaign"))
		{
			char folder[1024];
			if (!posix_command_line_argument(index + 1, folder, sizeof(folder)) || !folder[0])
			{
				fprintf(stderr, "--spark-check-campaign requires a Spark campaign folder.\n");
				exit(SERVER_EXIT_CONFIGURATION);
			}
			exit(spark_check_campaign(folder) ? EXIT_SUCCESS : SERVER_EXIT_CONFIGURATION);
		}
		if (!strcmp(argument, "--spark-check-map"))
		{
			char path[512];
#ifdef _WIN32
			extern int win32_spark_map_argument(int index, char *path, int size);
			if (!win32_spark_map_argument(index + 1, path, sizeof(path)))
#else
			if (!posix_command_line_argument(index + 1, path, sizeof(path)))
#endif
			{
				fprintf(stderr, "--spark-check-map requires a .map path.\n");
				exit(SERVER_EXIT_CONFIGURATION);
			}
			exit(ui_map_list_validate_spark_pair(path) ? EXIT_SUCCESS : SERVER_EXIT_CONFIGURATION);
		}
#endif
		if (!strcmp(argument, "--spark-capabilities"))
		{
			char version[32];

			if (!posix_command_line_argument(index + 1, version, sizeof(version)) || strcmp(version, "1"))
			{
				fprintf(stderr, "--spark-capabilities: supported Spark contract version is 1\n");
				exit(SERVER_EXIT_CONFIGURATION);
			}
			print_spark_capabilities();
		}
		if (!strcmp(argument, "--version") || !strcmp(argument, "-v"))
		{
			fprintf(stdout, "OpenCE %s (network version %d)\n", server_mode_build(), HALO_PORT_NETWORK_VERSION);
			exit(EXIT_SUCCESS);
		}
		if (!strcmp(argument, "--help") || !strcmp(argument, "-h"))
		{
			print_help();
			exit(EXIT_SUCCESS);
		}
		if (!strcmp(argument, "--keygen"))
			exit(server_master_keygen() ? EXIT_SUCCESS : SERVER_EXIT_CONFIGURATION);
		if (!strcmp(argument, "--sign"))
		{
			char text[1024];

			if (!posix_command_line_argument(index + 1, text, sizeof(text)))
			{
				fprintf(stderr, "--sign: give the text to sign\n");
				exit(SERVER_EXIT_CONFIGURATION);
			}
			exit(server_master_sign_text(text) ? EXIT_SUCCESS : SERVER_EXIT_CONFIGURATION);
		}
	}
}

/* ---------- the checks before anything runs */

/* the game data: the Xbox's main menu map, which the game cannot start
without, and (server_mode_check_rotation) the rotation's maps */
static void check_game_data(void)
{
	char path[1024];
	long version, type;

	platform_translate_path("d:\\maps\\ui.map", path, sizeof(path));
	if (!server_map_header(path, &version, &type) || version != 5)
	{
		server_log(_server_log_error, "server", "no usable maps in %s (looked for ui.map%s, bloodgulch.map); exiting",
			platform_data_root(), version ? " of the Xbox's" : "");
		server_log(_server_log_error, "server",
			"put the Xbox maps of your Halo: Combat Evolved disc image in %s/maps (paths.data, HALO_DATA_ROOT)",
			platform_data_root());
		server_mode_exit(SERVER_EXIT_NO_GAME_DATA);
	}
}

static void check_rotation(void)
{
	static struct server_rotation rotation;
	int index, missing = 0;

	server_rotation_parse(config_string("server.rotation"), &rotation);
	for (index = 0; index < rotation.count; index++)
	{
		struct server_entry *entry = &rotation.entries[index];

		server_rotation_resolve(entry);
		server_gametype_check_entry(entry);
		if (entry->rejected[0])
		{
			server_log(_server_log_warning, "server", "rotation entry %d (%s) left out: %s", index + 1, entry->text,
				entry->rejected);
			missing += entry->map_missing;
		}
	}
	if (rotation.truncated)
	{
		server_log(_server_log_warning, "server", "the rotation has more than %d entries or %d characters: the rest left out",
			SERVER_ROTATION_MAXIMUM_ENTRIES, SERVER_ROTATION_MAXIMUM_TEXT);
	}
	if (server_rotation_playable(&rotation))
		return;
	if (rotation.count && missing == rotation.count)
	{
		server_log(_server_log_error, "server", "no usable maps in %s for the rotation (server.rotation); exiting",
			platform_data_root());
		server_mode_exit(SERVER_EXIT_NO_GAME_DATA);
	}
	if (config_boolean("server.rotation_fallback"))
	{
		server_log(_server_log_warning, "server", "the rotation has nothing playable: bloodgulch:slayer instead "
			"(server.rotation_fallback)");
		return;
	}
	server_log(_server_log_error, "server", "the rotation (server.rotation) has nothing playable; exiting");
	server_mode_exit(SERVER_EXIT_CONFIGURATION);
}

/* a web password that is set: 8 characters at least with the web port
bound beyond this machine (else the server stops), a warning if shorter */
static void check_web_password(const char *setting, int loopback)
{
	const char *password = config_string(setting);

	if (!password[0] || strlen(password) >= 8)
		return;
	if (!loopback)
	{
		server_log(_server_log_error, "server", "%s is shorter than 8 characters, with the web port bound beyond "
			"this machine (%s); exiting", setting, config_string("server.web_bind"));
		server_mode_exit(SERVER_EXIT_CONFIGURATION);
	}
	server_log(_server_log_warning, "server", "%s is shorter than 8 characters", setting);
}

/* the web port's settings: a password beyond loopback, and one made for
it if there is none */
static void check_web_settings(void)
{
	const char *bind = config_string("server.web_bind");
	const char *password = config_string("server.web_password");
	int loopback = !strcmp(bind, "127.0.0.1") || !strcmp(bind, "localhost") || !strncmp(bind, "127.", 4);

	if (config_integer("server.web_port") <= 0)
		return;
	if (config_integer("server.web_port") > 65535)
	{
		server_log(_server_log_error, "server", "server.web_port %ld is no port; exiting", config_integer("server.web_port"));
		server_mode_exit(SERVER_EXIT_CONFIGURATION);
	}
	if (!password[0])
	{
		static const char alphabet[] = "abcdefghijkmnpqrstuvwxyzABCDEFGHJKLMNPQRSTUVWXYZ23456789";
		unsigned char random[20];
		char made[24];
		int index;

		posix_random_bytes(random, sizeof(random));
		for (index = 0; index < (int)sizeof(random); index++)
			made[index] = alphabet[random[index] % (sizeof(alphabet) - 1)];
		made[sizeof(random)] = 0;
		if (config_write("server.web_password", made))
		{
			server_log(_server_log_info, "server", "the web page's admin password was made for this server (in "
				"config.toml as server.web_password); it is on the standard output alone");
			server_log_private(_server_log_info, "server", "the web page's admin password: %s", made);
		}
		else
		{
			server_log(_server_log_warning, "server", "config.toml cannot be written: the web page's admin password "
				"for this run is on the standard output alone (set server.web_password)");
			server_log_private(_server_log_warning, "server", "the web page's admin password for this run: %s", made);
		}
	}
	/* (the made one is long enough; the moderator's and the viewer's are
	checked as the admin's) */
	check_web_password("server.web_password", loopback);
	check_web_password("server.web_moderator_password", loopback);
	check_web_password("server.web_viewer_password", loopback);
	/* (the owner's, which stops the server and runs the game's console:
	never short, wherever the port is bound) */
	if (config_string("server.web_owner_password")[0] && strlen(config_string("server.web_owner_password")) < 8)
	{
		server_log(_server_log_error, "server", "server.web_owner_password is shorter than 8 characters; exiting");
		server_mode_exit(SERVER_EXIT_CONFIGURATION);
	}
}

/* the tunnel's UDP port, for internet play: taken by another program, the
server would host only on the LAN */
static void check_tunnel_port(void)
{
	long port = config_integer("network.tunnel_port");
	unsigned char address[16];
	int socket;

	if (!config_boolean("network.online") || port <= 0 || port > 65535)
		return;
	memset(address, 0, sizeof(address));
	/* (a sockaddr_in: AF_INET, the port, any address) */
	address[0] = 2;
	address[2] = (unsigned char)(port >> 8);
	address[3] = (unsigned char)port;
	socket = posix_socket(2, 2, 17);
	if (socket < 0)
		return;
	if (posix_socket_bind(socket, address, sizeof(address)) != 0)
	{
		posix_socket_close(socket);
		server_log(_server_log_error, "server", "the UDP port %ld (network.tunnel_port, HALO_NET_TUNNEL_PORT) is taken "
			"by another program; exiting", port);
		server_mode_exit(SERVER_EXIT_PORT_IN_USE);
	}
	posix_socket_close(socket);
}

void server_mode_start(void)
{
	char config[1024];

	answer_command_line();
	if (!halo_server_mode())
		return;
	server_mode.started = SDL_GetTicksNS();
	server_mode.started_unix = posix_server_unix_seconds();
	posix_server_stdout_line_buffered();
	posix_server_signals_install();
	/* (SDL's own would turn SIGINT and SIGTERM into a quit event, which the
	server's signals do better) */
	SDL_SetHint(SDL_HINT_NO_SIGNAL_HANDLERS, "1");
	server_log_set_json(!strcmp(config_string("server.log_format"), "json"));
	config_folder(config, sizeof(config));
	server_log(_server_log_info, "server", "OpenCE %s, network version %d, dedicated server; data root %s, saves %s, "
		"settings in %s", server_mode_build(), HALO_PORT_NETWORK_VERSION, platform_data_root(), platform_save_root(),
		config[0] ? config : "./");
	check_game_data();
	check_rotation();
	check_web_settings();
	check_tunnel_port();
	server_console_start();
	if (!server_http_start())
		server_mode_exit(SERVER_EXIT_PORT_IN_USE);
	server_master_start();
	/* (the netlists of the masters it publishes to: its VPN policy) */
	server_netlist_start();
}

int server_mode_signals(int *quit_signal)
{
	return posix_server_signals_take(quit_signal);
}

/* ---------- the frames' pace */

void server_mode_set_idle(int idle)
{
	server_mode.idle = idle;
}

void server_mode_pace_frame(void)
{
	long rate = server_mode.idle ? SERVER_IDLE_FRAME_RATE : config_integer("server.frame_rate");
	Uint64 now = SDL_GetTicksNS();
	Uint64 period;
	double work;

	if (rate < 30)
		rate = 30;
	if (rate > 120)
		rate = 120;
	if (server_mode.idle)
		rate = SERVER_IDLE_FRAME_RATE;
	period = 1000000000ULL / (Uint64)rate;
	/* (the frame's work: from the end of the last wait to now) */
	if (server_mode.frame_began)
	{
		work = (double)(now - server_mode.frame_began) / 1e6;
		if (work > server_mode.minute_longest)
			server_mode.minute_longest = work;
		server_mode.minute_sum += work;
		server_mode.minute_frames++;
	}
	if (!server_mode.minute_began)
		server_mode.minute_began = now;
	if (now - server_mode.minute_began >= 60ULL * 1000000000ULL)
	{
		server_mode.last_longest = server_mode.minute_longest;
		server_mode.last_mean = server_mode.minute_frames ? server_mode.minute_sum / server_mode.minute_frames : 0.0;
		server_mode.minute_longest = server_mode.minute_sum = 0.0;
		server_mode.minute_frames = 0;
		server_mode.minute_began = now;
	}
	if (!server_mode.deadline)
		server_mode.deadline = now;
	server_mode.deadline += period;
	if (now > server_mode.deadline + SERVER_RESYNCHRONISE_NANOSECONDS)
		server_mode.deadline = now;
	else if (server_mode.deadline > now)
		SDL_DelayPrecise(server_mode.deadline - now);
	server_mode.frame_began = SDL_GetTicksNS();
}

void server_mode_frame_times(double *longest, double *mean)
{
	/* (this minute's until a whole one has gone by) */
	if (server_mode.last_longest > 0.0 || server_mode.last_mean > 0.0)
	{
		*longest = server_mode.last_longest > server_mode.minute_longest ? server_mode.last_longest :
			server_mode.minute_longest;
		*mean = server_mode.last_mean;
	}
	else
	{
		*longest = server_mode.minute_longest;
		*mean = server_mode.minute_frames ? server_mode.minute_sum / server_mode.minute_frames : 0.0;
	}
}

#else

int halo_server_mode(void)
{
	return 0;
}

int halo_server_debug_echo(void)
{
	return 0;
}

void server_mode_start(void)
{
}

int server_mode_signals(int *quit_signal)
{
	*quit_signal = 0;
	return 0;
}

void server_mode_pace_frame(void)
{
}

void server_mode_set_idle(int idle)
{
	(void)idle;
}

void server_mode_frame_times(double *longest, double *mean)
{
	*longest = *mean = 0.0;
}

void server_mode_fatal(const char *text)
{
	(void)text;
}

void server_mode_exit(int code)
{
	exit(code);
}

void server_mode_at_exit(void (*hook)(void))
{
	(void)hook;
}

const char *server_mode_build(void)
{
	return "build-0";
}

double server_mode_uptime(void)
{
	return 0.0;
}

unsigned long server_mode_started(void)
{
	return 0;
}

unsigned long server_mode_process_id(void)
{
	return 0;
}

#endif
