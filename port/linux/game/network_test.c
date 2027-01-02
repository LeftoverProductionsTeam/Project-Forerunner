/*
NETWORK_TEST.C

Automated system link sessions for testing the netcode without the menus
(debug.network_test in config.toml, HALO_NETWORK_TEST):

- "host:<map>[:<variant>[,<variant>...]]" hosts a game on that
  multiplayer map (bloodgulch, ...) with one of the built-in game variants
  (slayer by default; game_engine_get_variant_by_name), or "file:<name>"
  for gametypes/<name>.toml under the save root, as the pregame
  screen's fast setup does, and starts it debug.network_test_start seconds
  later; with more variants, once a game is over (debug.network_test_score
  makes it short) the next, as the host's button on the scores does. A map
  with a path is that level (custom_maps\a30, a Custom Edition map's), and
  the variant "coop" makes the game network co-op on it, at normal
  difficulty, as the Map screen does for a campaign level; a Halo PC map
  may also be named as the menus name it (putput@ce). Maps joined by
  "+" (bloodgulch+putput@ce) are the games' maps in turn, the
  last for the games past them, as a dedicated server's playlist moves its
  players to the next map; a map that isn't installed here is skipped, as
  the playlist skips it, and with none installed the test ends with exit
  code 2; a map the menus refuse a hosted game (one on
  Chupathingy maps' blacklist) ends the test with exit code 2;
- "local:<map>[:<variant>...]" the same with a local (split screen) game of
  one player, as Multiplayer > Split Screen of the Xbox's menus sets one up
  (no other machine joins it: the bots' games, bots.count);
- "join" searches for games and joins the first it finds, as picking it in
  the system link list does;
- "direct:<127.x.x.x>:<port>" searches for one loopback host through Direct
  Link on Windows, then uses the normal join session. No clipboard or DNS;
- "browse" joins the game with the most players that the server browser
  lists after five seconds (internet play's public games: a host's with
  debug.network_test_public), co-op ones last, as picking it there does,
  and then as "join". It logs what it lists;
- "watch" (a dedicated server's) logs the game each second and plays the
  scripted bomb carry (debug.network_test_bomb), setting nothing up;
- "download:<name>[:<checksum>]" downloads the Custom Edition map <name>
  from the community map repositories once the main menu is up, as the
  Online Games screen does when a game needs it (map_download.c; the host's
  checksum, in hex, when given, is the version it must be), logs the result
  ("network test: map download ..."), and quits;
- "find:<name>" looks for the Custom Edition map <name> as a game on it
  does (map_family_find: a hashed name's map by its base name too), logs
  the file found ("network test: find ...") once the main menu is up, and
  quits;
- "offer:<name>[:<checksum>]" shows the Online Games screen's offer of that
  map over the main menu, as a join left for want of it does
  (browser_screen_map_missing), for its panel to be seen and driven;
- "fetch:<host>" is the map bot's fetch (map_share_client.c): it joins the
  game of the host at that system link address (a.b.c.d[:port]) or of that
  internet invite as a machine with no player, asks the host for its
  current Custom Edition map, downloads it, writes it and a result
  (debug.map_fetch_*), leaves and quits;
- "browse" opens the Online Games screen once the main menu is up, as the
  Multiplayer menu's ONLINE GAMES does, and logs each listed game's ping
  every few seconds (measured or estimated, never an address) with its
  invite's first digits (as the host's log has them), whether it
  came from the game list or was heard directly (the brokers), whether it
  has a password, and the list's state, for the pings before joining and a
  list outage to be seen, and each game as the screen shows it (its map's
  name and tag, and what stops a join); "browse:join" then joins the first
  game listed, as A on it does;
- "log" hosts and joins nothing: the game that runs (map_name, in init.txt,
  plays one without the menus) is logged, as below.
- "probe" (halo --probe [<invite>]: a list site's look at a server) searches
  as "join" does, joins nothing, and prints the first game it finds (with
  an invite, only its host's, over its tunnel; without, one on the LAN) on
  the standard output as one line of JSON, then exits (1, with ok false, if
  none is found in PROBE_SECONDS).

Once the game runs, every second each machine logs where every player's
unit is, so the machines' views of the game can be compared, and the host
how far its own run of each client's player came from the client's
(network_distributed_divergence): tools/net_compare.py compares two builds
so (port/linux/NETCODE.md, "Comparing two builds", has the line's format).

Scripted play for the netcode's parts the bots' wandering does not reach:
debug.network_test_kill (the host kills the last player every so often),
debug.network_test_shoot (every so often each machine's player hits the
next with their weapon's projectile: a client's through its report to the
host, which, not aimed, a host refuses as silent aim unless its
network.fair_play is "log": network_fairplay.c) and debug.network_test_vehicle (the host seats the last player as a
vehicle's driver that many seconds in, takes them out 15 seconds on, and 5
seconds later stands them at a vehicle's driver's entrance, where a joining
machine's player holds the action button, as getting in does)
and debug.network_test_pickup (the last player stands on a weapon lying
about that many seconds in, and a joining machine's player holds the action
button a second later, to pick it up; debug.network_test_pickup_every
repeats it), and debug.network_test_items (every machine logs every weapon,
equipment and vehicle it has every that many seconds, and the host the
map's item spawns, for tools/item_sync_check.py to compare), and
debug.network_test_bomb (in a
Bomb game, the last player stands on the bomb that many seconds in, and
three seconds later in the goal its team attacks, which scores; again each
time that long after: every machine logs the teams' scores and the round
each second, "network test: bomb ..."), and debug.network_test_fall (the
last player lifted 10 world units, for a landing that kills, each time
that many seconds pass); debug.network_test_bomb_in_goal has the host lay
the bomb in that goal first, so the pickup is the score, and
debug.network_test_bomb_throw has the joining machine's player hold the
trigger through each try's first four seconds (picking the bomb up with the
trigger down, throwing it down and picking it up again), and
debug.network_test_bomb_keep leaves the carrier where it picked the bomb
up (with debug.network_test_melee: blows at a carrier), and
debug.network_test_bomb_save has the host stand a defender on the bomb
planted in its goal as it arms, which saves it.
debug.network_test_team_change has each machine's player ask to change
teams every so often (team_change.c). debug.network_test_moderate has the
host take that action of its Moderation screen ("Kick", "Ban forever", ...:
moderation_screen.c) on its first other player,
debug.network_test_moderate_time seconds in, confirmed as a player confirms
it, with a reason ("network test: moderation ...").

debug.network_test_cues: console lines the host (or a game of one machine)
runs at their ticks, counted from the first tick every player of
debug.network_test_cue_players has a unit (tools/stagekit's scenarios).

Called from the main loop every frame (main.c).
*/

/* port: none of this in a console's build (halo_port_features.h) but
network_test_update, which does nothing there */
#ifndef HALO_CONSOLE_NO_NETWORK_TEST

#include "cseries.h"
#include "game_modes.h"
#ifdef HALO_GAME_BROWSER
#include "gametype_files.h"
#endif
#include "main/main.h"
#include "bink/bink_playback.h"
#include "interface/player_ui.h"
#include "saved games/player_profile.h"
#include "saved games/game_state.h"
#include "interface/ui_widget.h"
#include "interface/ui_widget_definitions.h"
#include "networking/network_game_globals.h"
#if defined(_WIN64) && defined(HALO_CUSTOM_EDITION)
#include "networking/network_game_manager.h"
#include "networking/network_server_manager_internal.h"
#endif
#include "networking/network_client_manager.h"
#include "networking/network_server_manager.h"
#include "game/game.h"
#include "game/game_engine.h"
#include "game/players.h"
#include "devices/devices.h"
#include "objects/objects.h"
#include "units/units.h"
#include "units/vehicles.h"
#include "units/unit_definitions.h"
#include "items/weapons.h"
#include "items/weapon_definitions.h"
#include "items/projectile_definitions.h"
#include "items/items.h"
#include "objects/damage.h"
#include "physics/collisions.h"
#include "physics/collision_usage.h"
#include "scenario/scenario.h"
#include "scenario/scenario_definitions.h"
#include "tag_files/tag_files.h"
#include "camera/observer.h"
#include "camera/director.h"
#include "cache/cache_files.h"
#include "halo_map_families.h"
#include "../src/map_download.h"
#if defined(_WIN64) && defined(HALO_GAME_BROWSER) && !defined(HALO_SERVER)
#include "../src/direct_address.h"
#define NETWORK_TEST_DIRECT 1
#include "vehicle_hijack.h"
int menu_network_test_direct_join(struct direct_address const *target, boolean start);

static boolean network_test_direct_address(char const *text, struct direct_address *target)
{
	return !strncmp(text, "127.", 4) && direct_address_parse(text, target) == _direct_address_ok &&
		target->kind == _direct_address_ipv4 && (target->ipv4 >> 24) == 127 && target->port != 0;
}
#endif
#ifdef HALO_GAME_BROWSER
#include "map_share.h"
#endif
#ifdef HALO_GAME_BROWSER
#include "../src/browser.h"
#endif
#include "hs/hs.h"
#include "network_coop.h"
#include "halo_ui_map_list.h"
#include "game/game_allegiance.h"

#include "../src/p2p.h" /* port: port/linux/src/p2p.c, p2p_lobby.c */
#ifdef HALO_GAME_BROWSER
/* (this fork: debug.network_test_watch) */
#include "../src/delta_moderation.h"
#include "sightjack.h"
#endif
#include "network_chat.h"
#include "network_voice.h"
#include "halo_keyboard.h"
#include "mcc_cache.h"
#include "mcc_network_messages.h"
#include "mcc_ui_network.h"

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>

/* players.c's (not in players.h) */
boolean player_handle_powerup(long player_index, short powerup_type, short duration);
#include <string.h>

/* the platform layer's (port/linux/src/port_config.c) */
const char *config_string(char const *name);
int config_boolean(char const *name);
double config_real(char const *name);
long config_integer(char const *name);
int config_write(char const *name, char const *value);
boolean game_engine_king_test_sample(short zone, char *text, long capacity);
void platform_log(char const *format, ...);
#if defined(_WIN32) && defined(HALO_64BIT)
void platform_log_batch_begin(void);
void platform_log_batch_end(void);
#endif
/* damage.c's */
void damage_kill_object_for_player(long object_index, long player_index);
/* network_distributed.c's */
void network_distributed_statistics(long *sent, long *received, long *corrections);
boolean network_distributed_remote_position(long player_index, short *bsp, real_point3d *position);
void network_distributed_divergence(long *samples, long *apart, real *mean, real *largest);
long distributed_latest_host_time(void);
void network_distributed_item_statistics(long *creates, long *deletes, long *failures, long *removed);
void network_damage_statistics(long *sent_reports, long *dealt_reports, long *rejected_reports, long *replayed_events);
long network_damage_line_of_sight_refusals(void);
/* network_actors.c's native actor readback, also declared in network_distributed.h */
void network_actors_log_units(void);
/* xinput_sdl.c's */
void test_input_hold_action(int hold);
void test_input_hold_melee(int hold);
void test_input_hold_fire(int hold);
void test_input_press(unsigned long buttons);
/* menu_functions.c's: whether the client's advertised game at the index is
an internet play peer's (over the tunnel), not the LAN's */
boolean menu_advertised_game_from_peer(long index);

enum
{
	/* how long a probe looks for a game (halo --probe), and the client's
	advertised games (network_client_manager.c's) */
	PROBE_SECONDS = 30,
	PROBE_MAXIMUM_GAMES = 9,
};

enum
{
	_network_test_off,
	_network_test_host,
	_network_test_join,
	_network_test_browse,
	_network_test_download,
	_network_test_offer,
	_network_test_find,
	/* a host the test doesn't set up (the dedicated server): it only logs,
	and plays the scripted parts that need no host's menus (the bomb's) */
	_network_test_watch,
	_network_test_log,
	_network_test_probe,
	/* the map bot's fetch (map_share_client.c) */
	_network_test_fetch,
};

static struct
{
	boolean checked;
	short mode;
#ifdef NETWORK_TEST_DIRECT
	struct direct_address direct;
#endif
	char map_name[64]; /* find, offer and download */
	boolean menu_request;
	boolean request_local;
#ifdef HALO_HALO2
	char request_rotation[192];
#endif
	char const *map_list;
	char const *variant_name;
	short map_count;
	/* "local:": a local (split screen) game, not a system link one */
	boolean local;
	/* ... the variant of this game, of variant_name's list; and the seconds
	the last game's scores have been shown */
	short variant_index;
	/* ... and the map of this game, of map_list (a map that isn't
	installed skipped: network_test_playable_map) */
	short map_entry;
	real postgame_seconds;
	boolean game_over;
	real start_delay;
	real menu_seconds;
	boolean set_up;
	/* (the hosted game's whole invite logged, for the test that joins it:
	the game's own lines give its first digits only, since players post
	their logs. This is debug.network_test's host alone, a test's machine,
	whose log nobody posts) */
	boolean invite_logged;
	real setup_seconds;
	boolean started;
	boolean joined;
	boolean map_set;
	/* debug.network_test_lobby_map: the map a host changes to once another
	machine is in its lobby (an MCC map's game at 43, or back), and whether
	it has */
	char lobby_map[128];
	boolean lobby_map_set;
	real lobby_seconds;
	boolean player_added;
	real player_request_seconds;
	/* debug.network_test_local_players: the host's players on this machine
	(2 or more: split screen), and how many it has added */
	short local_players;
	short local_players_added;
	/* a game has run (a held start is asked again only before the first) */
	boolean played;
	real joined_seconds;
	boolean team_set;
	real kill_interval;
	real shoot_interval;
	/* (this fork) debug.network_test_aim, and debug.network_test_watch: signed
	in, and watching */
	boolean aim;
	boolean aim_ai;
	long aim_ai_tick;
	/* (this fork) debug.network_test_cheat: "teleport" or "fly" */
	char cheat[16];
	real cheat_height;
	long cheat_time;
	boolean watch;
	boolean watch_signed_in;
	boolean watch_started;
	boolean shoot_walls;
	real vehicle_time;
	boolean boarding_leave;
	short boarding_tank;
	real pickup_time;
	/* debug.network_test_pickup_every, debug.network_test_items; and the
	game time the host's item spawns were logged at */
	real pickup_every;
	real items_interval;
	/* debug.network_test_shots */
	boolean shots;
	real actors_interval;
	long actors_logged_time;
	long spawns_logged_time;
	real bomb_interval;
	boolean bomb_in_goal;
	boolean bomb_throw;
	/* debug.network_test_mcc_request: the joining machine asks the host for
	its MCC map package once (OpenCE's 103), to see it declined */
	boolean mcc_request;
	boolean mcc_requested;
	boolean bomb_keep;
	boolean bomb_save;
	real fall_interval;
	real melee_interval;
	real team_change_interval;
	/* debug.network_test_pause: the pause menu opened then, once */
	real pause_time;
	boolean paused;
	/* debug.network_test_moderate: the host's action, then, once */
	char moderate[32];
	real moderate_time;
	boolean moderated;
	char pickup_weapon[64];
	/* debug.network_test_chat's, and the lines said this game */
	real chat_time;
	short chat_lines_said;
	long score_to_win;
	long logged_time;
	boolean public_game;
	boolean browsing;
	boolean browse_listed;
	float browse_seconds;
	/* download: the host's checksum, and the download started */
	unsigned long download_version;
	boolean download_started;
	float probe_seconds;
	/* debug.network_test_cues: each line and its tick from the cues' start,
	the first tick every player of cue_players has a unit (NONE until then) */
	struct
	{
		long tick;
		char line[256];
	} cues[32];
	short cue_count;
	short next_cue;
	long cue_players;
	long cues_start;
	/* browse:join: the first listed game joined (browse_joined: once) */
	boolean browse_join;
	boolean browse_joined;
	/* debug.network_test_password: the host's set; debug.network_test_invite_file:
	the host's invite written */
	boolean password_set;
	boolean invite_written;
} network_test;

#ifdef NETWORK_TEST_DIRECT
/* Match the exact number requested by network_test_join_players. */
int network_test_join_player_count(void)
{
	return network_test.checked && network_test.mode == _network_test_join ? network_test.local_players : 0;
}

/* Use the already parsed private test session. Direct clients have passed
 * network_test_direct_address's loopback and port checks. */
int network_test_boarding_offer(int hosting)
{
	if (!network_test.checked || network_test.public_game || !config_boolean("game.vehicle_hijack"))
		return 0;
	if (hosting)
		return network_test.mode == _network_test_host && !network_test.local &&
			!strcmp(network_test.variant_name, "coop");
	return network_test.mode == _network_test_join && network_test.direct.ipv4 != 0;
}
#endif

/* Keep the complete lists in the immutable config string. config_set_from_text
 * retains it across settings edits. Validate every entry before the host
 * publishes the first lobby, so a long name never selects a different file. */
static boolean network_test_rotation(char const *maps)
{
	char const *p = maps, *variants;
	int count = 0, game = 0;

	for (;;)
	{
		size_t length = strcspn(p, "+:");
		/* network_game_server_change_map_name takes a 128-byte path.
		 * Bare multiplayer names expand to levels\test\<name>\<name>. */
		++count;
		if (!length || length >= 128 || count > SHRT_MAX ||
			(!memchr(p, '\\', length) && !memchr(p, '@', length) &&
			sizeof("levels\\test\\\\") + 2 * length > 128))
		{
			platform_log("network test: invalid map at rotation entry %d (empty or path too long)", count);
			return FALSE;
		}
		p += length;
		if (*p != '+')
			break;
		++p;
	}
	variants = *p ? p + 1 : "slayer";
	p = variants;
	for (;;)
	{
		size_t length = strcspn(p, ",");
		++game;
		if (!length || length >= 64 || game > SHRT_MAX)
		{
			platform_log("network test: invalid game type at rotation entry %d (empty or too long)", game);
			return FALSE;
		}
		p += length;
		if (!*p)
			break;
		++p;
	}
	network_test.map_list = maps;
	network_test.map_count = (short)count;
	network_test.variant_name = variants;
	return TRUE;
}

/* Hold the last map for subsequent variants. Stop before the rules
 * delimiter, including when a saved rules file itself contains '+'. */
static void network_test_map(
	short index,
	char *name,
	size_t size)
{
	char const *map = network_test.map_list;
	size_t length = strcspn(map, "+:");

	while (index-- > 0 && map[length] == '+')
	{
		map += length + 1;
		length = strcspn(map, "+:");
	}
	snprintf(name, size, "%.*s", (int)length, map);
}

/* a map of the list as the game loads it (copied to path): a level of its
own path, else a multiplayer map's name */
static void network_test_map_path(
	short index,
	char *path,
	size_t size)
{
	char map[128];

	network_test_map(index, map, sizeof(map));
	if (strchr(map, '\\') || strchr(map, '@'))
		snprintf(path, size, "%s", map);
	else
		snprintf(path, size, "levels\\test\\%s\\%s", map, map);
}

/* the map of this game (network_test.map_entry, copied to path), past maps
that aren't installed here, each said: the list goes on with its next, and
past its last holds on its last installed one, as the games past the list
play its last map. A host that set a game on a map it lacks would leave its
own game (#1106). FALSE if none of the list's maps is installed */
static boolean network_test_playable_map(
	char *path,
	size_t size)
{
	short count = network_test.map_count;
	short entry;

	for (entry = network_test.map_entry; entry < count; entry++)
	{
		network_test_map_path(entry, path, size);
		if (cache_files_map_installed(path))
		{
			network_test.map_entry = entry;
			return TRUE;
		}
		platform_log("network test: game %d: %s isn't installed here; skipping it", network_test.variant_index + 1,
			path);
	}
	for (entry = network_test.map_entry - 1; entry >= 0; entry--)
	{
		network_test_map_path(entry, path, size);
		if (cache_files_map_installed(path))
		{
			network_test.map_entry = entry;
			return TRUE;
		}
	}
	return FALSE;
}

/* the variant at the index of the list (copied to name), FALSE past its end */
static boolean network_test_variant(
	short index,
	char *name,
	size_t size)
{
	char const *variant = network_test.variant_name;

	for (; index > 0 && variant; index--)
	{
		variant = strchr(variant, ',');
		if (variant)
			variant++;
	}
	if (!variant || !*variant)
		return FALSE;
	if (name)
	{
		size_t length = strcspn(variant, ",");

		if (length >= size)
			return FALSE;
		snprintf(name, size, "%.*s", (int)length, variant);
	}
	return TRUE;
}

static void network_test_read_settings(
	void)
{
	char const *setting = config_string("debug.network_test");

	network_test.checked = TRUE;
	if (!strncmp(setting, "host:", 5) || !strncmp(setting, "local:", 6))
	{
		if (!network_test_rotation(strchr(setting, ':') + 1))
			exit(2);
		network_test.mode = _network_test_host;
		network_test.local = setting[0] == 'l';
	}
#ifdef NETWORK_TEST_DIRECT
	else if (!strncmp(setting, "direct:", 7) || !strcmp(setting, "direct"))
	{
		if (!setting[6] || !network_test_direct_address(setting + 7, &network_test.direct))
		{
			platform_log("network test: direct requires loopback IPv4 and an explicit port");
			exit(2);
		}
		network_test.mode = _network_test_join;
	}
#endif
	else if (!strcmp(setting, "join"))
	{
		network_test.mode = _network_test_join;
	}
	/* (a copy started again for another title's game it picked, which joins
	that game itself: it watches, launcher.c's launcher_switch_title) */
	else if ((!strcmp(setting, "browse") || !strcmp(setting, "browse:join")) && getenv("HALO_TITLE_RETURN") &&
		getenv("HALO_TITLE_RETURN")[0])
	{
		network_test.mode = _network_test_watch;
	}
	else if (!strcmp(setting, "browse") || !strcmp(setting, "browse:join"))
	{
		network_test.mode = _network_test_browse;
		/* (a copy back from another title's game: it lists, and joins nothing) */
		network_test.browse_join = setting[6] != 0 && !getenv("HALO_TITLE_RETURNED");
	}
	else if (!strcmp(setting, "watch"))
	{
		network_test.mode = _network_test_watch;
	}
#ifdef HALO_GAME_BROWSER
	else if (!strncmp(setting, "fetch:", 6) && setting[6])
	{
		network_test.mode = _network_test_fetch;
	}
#endif
	else if (!strncmp(setting, "find:", 5) && setting[5])
	{
		network_test.mode = _network_test_find;
		snprintf(network_test.map_name, sizeof(network_test.map_name), "%s", setting + 5);
	}
	else if ((!strncmp(setting, "download:", 9) && setting[9]) || (!strncmp(setting, "offer:", 6) && setting[6]))
	{
		char *colon;

		network_test.mode = setting[0] == 'd' ? _network_test_download : _network_test_offer;
		snprintf(network_test.map_name, sizeof(network_test.map_name), "%s", strchr(setting, ':') + 1);
		colon = strchr(network_test.map_name, ':');
		if (colon)
		{
			*colon = 0;
			network_test.download_version = strtoul(colon + 1, NULL, 16);
		}
	}
	else if (!strcmp(setting, "log"))
	{
		network_test.mode = _network_test_log;
	}
	else if (!strcmp(setting, "probe"))
	{
		network_test.mode = _network_test_probe;
	}
	network_test.public_game = config_boolean("debug.network_test_public") != 0;
	network_test.start_delay = (real)config_real("debug.network_test_start");
	network_test.kill_interval = (real)config_real("debug.network_test_kill");
	network_test.shoot_interval = (real)config_real("debug.network_test_shoot");
	network_test.aim_ai = config_boolean("debug.network_test_aim_ai") != 0;
	network_test.aim_ai_tick = network_test.aim_ai ? config_integer("debug.network_test_aim_ai_tick") : 0;
	network_test.aim = network_test.aim_ai || config_boolean("debug.network_test_aim") != 0;
	network_test.watch = config_boolean("debug.network_test_watch") != 0;
	snprintf(network_test.cheat, sizeof(network_test.cheat), "%s", config_string("debug.network_test_cheat"));
	network_test.shoot_walls = config_boolean("debug.network_test_shoot_walls") != 0;
	network_test.vehicle_time = (real)config_real("debug.network_test_vehicle");
	network_test.boarding_tank = (short)PIN(config_integer("debug.network_test_boarding_tank"), 0, 2);
	network_test.boarding_leave = config_boolean("debug.network_test_boarding_leave");
	network_test.pickup_time = (real)config_real("debug.network_test_pickup");
	network_test.pickup_every = (real)config_real("debug.network_test_pickup_every");
	network_test.items_interval = (real)config_real("debug.network_test_items");
	network_test.shots = config_boolean("debug.network_test_shots") != 0;
	network_test.actors_interval = (real)config_real("debug.network_test_actors");
	network_test.actors_logged_time = NONE;
	network_test.spawns_logged_time = NONE;
	network_test.bomb_interval = (real)config_real("debug.network_test_bomb");
	network_test.bomb_in_goal = config_boolean("debug.network_test_bomb_in_goal");
	network_test.bomb_throw = config_boolean("debug.network_test_bomb_throw");
	network_test.mcc_request = config_boolean("debug.network_test_mcc_request");
	network_test.bomb_keep = config_boolean("debug.network_test_bomb_keep");
	network_test.bomb_save = config_boolean("debug.network_test_bomb_save");
	network_test.fall_interval = (real)config_real("debug.network_test_fall");
	network_test.melee_interval = (real)config_real("debug.network_test_melee");
	network_test.local_players = (short)PIN(config_integer("debug.network_test_local_players"), 1, 4);
	network_test.team_change_interval = (real)config_real("debug.network_test_team_change");
	network_test.pause_time = (real)config_real("debug.network_test_pause");
	network_test.chat_time = (real)config_real("debug.network_test_chat");
	snprintf(network_test.moderate, sizeof(network_test.moderate), "%s", config_string("debug.network_test_moderate"));
	network_test.moderate_time = (real)config_real("debug.network_test_moderate_time");
	snprintf(network_test.pickup_weapon, sizeof(network_test.pickup_weapon), "%s",
		config_string("debug.network_test_pickup_weapon"));
	network_test.score_to_win = (long)config_integer("debug.network_test_score");
	network_test.cue_players = MAX(1, config_integer("debug.network_test_cue_players"));
	network_test.cues_start = NONE;
#ifndef HALO_WEB
	/* (not on the web, where a link's ?set= would have it run what it says) */
	{
		char const *cue = config_string("debug.network_test_cues");

		while (*cue)
		{
			char const *end = strchr(cue, '|');
			int length = end ? (int)(end - cue) : (int)strlen(cue);
			char *line;
			double second = strtod(cue, &line);
			short index;

			if (!(second >= 0.0 && second < 86400.0) || line == cue || line >= cue + length ||
				cue + length - line >= (int)sizeof(network_test.cues[0].line))
			{
				platform_log("network test: cue \"%.*s\" is not \"<second> <line>\" of %d characters at most: left out",
					length, cue, (int)sizeof(network_test.cues[0].line) - 1);
			}
			else if (network_test.cue_count >= (short)NUMBEROF(network_test.cues))
			{
				platform_log("network test: cues past %d left out", (int)NUMBEROF(network_test.cues));
			}
			else
			{
				/* (in the order they run) */
				long tick = (long)(second * TICKS_PER_SECOND + 0.5);

				for (index = network_test.cue_count; index > 0 && network_test.cues[index - 1].tick > tick; index--)
					network_test.cues[index] = network_test.cues[index - 1];
				network_test.cues[index].tick = tick;
				snprintf(network_test.cues[index].line, sizeof(network_test.cues[index].line), "%.*s",
					(int)(cue + length - line), line);
				network_test.cue_count++;
			}
			cue += length + (end != NULL);
		}
	}
#endif
	snprintf(network_test.lobby_map, sizeof(network_test.lobby_map), "%s", config_string("debug.network_test_lobby_map"));
	if (network_test.mode != _network_test_off)
		platform_log("network test: %s", setting);
}

/* download: the map downloaded once the main menu is up, the result logged,
and the game quit */
static void network_test_download(
	boolean main_menu_loaded)
{
	struct map_download_progress progress;

	if (!main_menu_loaded)
		return;
	if (!network_test.download_started)
	{
		network_test.download_started = TRUE;
		if (!map_download_start(network_test.map_name, (unsigned int)network_test.download_version))
		{
			platform_log("network test: map download %s could not start", network_test.map_name);
			exit(1);
		}
		return;
	}
	map_download_get(&progress);
	if (progress.state == MAP_DOWNLOAD_RUNNING)
		return;
	if (progress.state == MAP_DOWNLOAD_DONE)
	{
		char path[256], map_name[80];

		snprintf(map_name, sizeof(map_name), "%s@ce", network_test.map_name);
		platform_log("network test: map download %s done; found in its family's folders: %s; downloaded: %s",
			network_test.map_name, map_family_find(_map_family_custom_edition, network_test.map_name, path,
			sizeof(path)) ? path : "no", map_is_downloaded(map_name) ? "yes" : "no");
		exit(0);
	}
	platform_log("network test: map download %s failed: %s", network_test.map_name, progress.message);
	exit(1);
}

/* appends to a line, cut short when it is full */
static void network_test_append(
	char *line,
	int size,
	int *length,
	char const *format,
	...)
{
	va_list arguments;
	int written;

	if (*length >= size - 1)
		return;
	va_start(arguments, format);
	written = vsnprintf(line + *length, (size_t)(size - *length), format, arguments);
	va_end(arguments);
	if (written > 0)
		*length = MIN(*length + written, size - 1);
}

/* Opt-in aircraft diagnosis from the same native geometry used by interaction.
   Read-only: never position a player, evict a pilot or enter a seat here. */
static void network_test_log_boarding(long player_index, long unit_index)
{
	struct unit_datum *unit = unit_get(unit_index);
	struct object_iterator iterator;
	struct unit_datum *vehicle;
	if (unit->object.parent_object_index != NONE)
		platform_log("network test: seated %ld %ld %08lx seat %d",
			game_time_get(), (long)DATUM_INDEX_TO_ABSOLUTE_INDEX(player_index),
			(unsigned long)unit->object.parent_object_index, (int)unit->unit.parent_seat_index);
	object_iterator_new(&iterator, _object_mask_vehicle, 0);
	while ((vehicle = object_iterator_next(&iterator)) != NULL)
	{
		short seat_index, closest = NONE;
		real distance = REAL_MAX;
		real_point3d entrance, seat, best_entrance = {0}, best_seat = {0};
		struct unit_definition *definition;
		if (vehicle_is_human_plane(iterator.index))
			platform_log("network test: aircraft %ld %ld ground %d rest %d landed %d up %.3f motion %.4f spin %.4f throttle %.3f facing %.3f %.3f %.3f origin %.3f %.3f %.3f center %.3f %.3f %.3f scale %.3f forward %.3f %.3f %.3f bsp %d",
					game_time_get(), DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.index),
					TEST_FLAG(vehicle->object.flags, _object_on_ground_bit),
					TEST_FLAG(vehicle->object.flags, _object_at_rest_bit), vehicle_is_landed(iterator.index), vehicle->object.up.k,
					magnitude3d(&vehicle->object.translational_velocity), magnitude3d(&vehicle->object.angular_velocity),
					vehicle->unit.throttle.i, vehicle->unit.desired_facing_vector.i,
					vehicle->unit.desired_facing_vector.j, vehicle->unit.desired_facing_vector.k,
					vehicle->object.position.x, vehicle->object.position.y, vehicle->object.position.z,
					vehicle->object.bounding_sphere_center.x, vehicle->object.bounding_sphere_center.y,
					vehicle->object.bounding_sphere_center.z, vehicle->object.scale,
					vehicle->object.forward.i, vehicle->object.forward.j, vehicle->object.forward.k,
					(int)object_get_regional_bsp(iterator.index));
		if (distance_squared3d(&unit->object.bounding_sphere_center, &vehicle->object.bounding_sphere_center) > 100.0f)
			continue;
		definition = unit_definition_get(vehicle->definition_index);
		for (seat_index = 0; seat_index < MIN(definition->unit.seats.count, SHORT_MAX); seat_index++)
			if (unit_can_enter_seat(unit_index, iterator.index, seat_index, NULL) && unit_get_seat_entrance_point(
				unit_index, iterator.index, seat_index, &entrance, &seat, NULL))
			{
				real candidate = MIN(distance3d(&entrance, &unit->object.bounding_sphere_center),
					distance3d(&seat, &unit->object.bounding_sphere_center));
				if (candidate < distance)
				{
					distance = candidate; closest = seat_index; best_entrance = entrance; best_seat = seat;
				}
			}
		platform_log("network test: boarding %ld %ld %08lx seat %d distance %.3f entrance %.3f %.3f %.3f target %.3f %.3f %.3f speed %.3f turning %.3f up %.3f locked %d action %d health %.3f damage %08lx",
			game_time_get(), (long)DATUM_INDEX_TO_ABSOLUTE_INDEX(player_index), (unsigned long)iterator.index,
			(int)closest, distance, best_entrance.x, best_entrance.y, best_entrance.z, best_seat.x, best_seat.y, best_seat.z,
			magnitude3d(&unit->object.translational_velocity), magnitude3d(&vehicle->object.angular_velocity), vehicle->object.up.k,
			TEST_FLAG(vehicle->unit.flags, _unit_not_enterable_by_player_bit) ? 1 : 0, (int)player_get(player_index)->action_result,
			vehicle->object.body_vitality, (unsigned long)vehicle->object.damage_flags);
	}
}

/* every player's unit, as this machine sees it */
static void network_test_log_players(
	boolean log_items)
{
	struct data_iterator iterator;
	struct player_datum *player;
	char line[4096];
	int length = 0;

	line[0] = 0;
#ifdef NETWORK_TEST_DIRECT
	/* Observe the effective rule even on a non-advertising late peer.
	 * Keep this separate from staging, which requires two opted-in peers. */
	if (network_test.vehicle_time < 0.0f && network_coop_active())
	{
		long roster = 0;
		data_iterator_new(&iterator, player_data);
		while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
			if (!player->quit_out_of_game)
				roster++;
		platform_log("network test: FHJ1 room %ld players %ld enabled %d",
			game_time_get(), roster, (int)vehicle_hijack_enabled());
		if (network_test.mode == _network_test_host && roster == 1)
		{
			struct object_iterator vehicles;
			object_iterator_new(&vehicles, _object_mask_vehicle, 0);
			while (object_iterator_next(&vehicles))
			{
				long driver = unit_get(vehicles.index)->unit.driver_object_index;
				if (driver != NONE)
					platform_log("network test: FHJ1 retained %ld vehicle %08lx driver %08lx",
						game_time_get(), vehicles.index, driver);
			}
		}
	}
#endif
	/* (each player's name, once a game: for tests that name a player, such
	as the host's ban command) */
	{
		static wchar_t named[HALO_PORT_MAXIMUM_NETWORK_PLAYERS][12];

		if (game_time_get() < 2 * TICKS_PER_SECOND)
			csmemset(named, 0, sizeof(named));
		data_iterator_new(&iterator, player_data);
		while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
		{
			long absolute_index = DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index);
			char name[13];
			short index;

			if (absolute_index >= HALO_PORT_MAXIMUM_NETWORK_PLAYERS ||
				!csmemcmp(named[absolute_index], player->name, sizeof(named[absolute_index])))
			{
				continue;
			}
			csmemcpy(named[absolute_index], player->name, sizeof(named[absolute_index]));
			for (index = 0; index < 12 && player->name[index]; index++)
				name[index] = player->name[index] >= 32 && player->name[index] < 127 ? (char)player->name[index] : '?';
			name[index] = 0;
			platform_log("network test: player %ld is named %s", absolute_index, name);
		}
	}
	data_iterator_new(&iterator, player_data);
	while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
	{
		if (player->unit_index != NONE)
		{
			struct object_datum *object = object_get(player->unit_index);
			struct unit_datum *unit = unit_get(player->unit_index);
			short slot;

			/* (riding: where its vehicle is) */
			struct object_datum *placed = object->object.parent_object_index != NONE ?
				object_get(object->object.parent_object_index) : object;

			if (network_test.actors_interval > 0.0f)
			{
				platform_log("network test: allegiance %ld %ld %08lx %ld %d",
					game_time_get(), (long)DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index),
					(unsigned long)player->unit_index, player->team_index, (int)unit->object.owner_team_index);
				platform_log("network test: body %ld %ld %08lx %08lx %s",
					game_time_get(), (long)DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index),
					(unsigned long)player->unit_index, (unsigned long)unit->definition_index,
					tag_get_name(unit->definition_index));
				network_test_log_boarding(iterator.datum_index, player->unit_index);
			}
			network_test_append(line, (int)sizeof(line), &length, " player %ld: (%.3f %.3f %.3f) h%.2f/%.2f%s%s g%d/%d w",
				(long)DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index), placed->object.position.x,
				placed->object.position.y, placed->object.position.z, object->object.body_vitality,
				object->object.shield_vitality, placed != object ? " riding" : "",
				TEST_FLAG(unit->unit.flags, _unit_active_camouflaged_bit) ? " camo" : "",
				unit->unit.grenade_counts[0], unit->unit.grenade_counts[1]);
			/* where it aims (yaw and pitch, degrees), its animation state and
			how hard it is moving */
			network_test_append(line, (int)sizeof(line), &length, " a%.0f/%.0f f%.0f l%.0f/%.0f as%d/%d st%d thr%.2f",
				atan2(unit->unit.aiming_vector.j, unit->unit.aiming_vector.i) * 57.29578,
				asin(PIN(unit->unit.aiming_vector.k, -1.0f, 1.0f)) * 57.29578,
				atan2(object->object.forward.j, object->object.forward.i) * 57.29578,
				atan2(unit->unit.looking_vector.j, unit->unit.looking_vector.i) * 57.29578,
				asin(PIN(unit->unit.looking_vector.k, -1.0f, 1.0f)) * 57.29578,
				(int)unit->unit.animation.aiming_screen_index, (int)unit->unit.animation.looking_screen_index,
				(int)unit->unit.animation.state,
				sqrt(unit->unit.throttle.i * unit->unit.throttle.i + unit->unit.throttle.j * unit->unit.throttle.j));
			for (slot = 0; slot < MAXIMUM_WEAPONS_PER_UNIT; slot++)
			{
				long weapon_index = unit->unit.weapon_object_indices[slot];

				if (weapon_index != NONE)
				{
					struct weapon_datum *weapon = weapon_get(weapon_index);

					/* Keep the aggregate tick format stable. A replacement can
					 * have the same definition but a different object and reserve. */
					if (log_items)
						platform_log("network test: magazine %ld player %ld local %d slot %d unit %08lx weapon %08lx definition %08lx loaded %d reserve %d state %d fired %ld age %.4f",
							game_time_get(), (long)DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index),
							(int)player->local_player_index, (int)slot, (unsigned long)player->unit_index,
							(unsigned long)weapon_index, (unsigned long)weapon->definition_index,
							(int)weapon->weapon.magazines[0].rounds_loaded, (int)weapon->weapon.magazines[0].rounds_total,
							(int)weapon->weapon.magazines[0].state, (long)weapon->weapon.game_time_last_fired,
							(double)weapon->weapon.age);
					network_test_append(line, (int)sizeof(line), &length, " %lx:%d",
						(unsigned long)weapon->definition_index & 0xFFFF, weapon->weapon.magazines[0].rounds_total +
						weapon->weapon.magazines[0].rounds_loaded);
				}
			}
		}
		else
		{
			short bsp;
			real_point3d remote;
			if (network_distributed_remote_position(iterator.datum_index, &bsp, &remote))
				network_test_append(line, (int)sizeof(line), &length, " player %ld: remote bsp%d (%.3f %.3f %.3f)",
					(long)DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index), bsp, remote.x, remote.y, remote.z);
			else if (player->local_player_index == NONE && game_connection() == _game_connection_network_client &&
				network_regional_independent_bsp_ready())
				network_test_append(line, (int)sizeof(line), &length, " player %ld: no-unit",
					(long)DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index));
			else
				network_test_append(line, (int)sizeof(line), &length, " player %ld: dead",
					(long)DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index));
		}
		if (network_test.actors_interval > 0.0f && player->unit_index == NONE &&
			player->local_player_index >= 0 && player->local_player_index < MAXIMUM_NUMBER_OF_LOCAL_PLAYERS)
		{
			/* Observe the actual director, without evaluating spectator input. */
			platform_log("network test: spectator %ld %ld target %08lx", game_time_get(),
				(long)DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index),
				(unsigned long)director_get_followed_unit(player->local_player_index));
		}
		/* the game type's score and the kills and deaths */
		network_test_append(line, (int)sizeof(line), &length, " s%ld k%d d%d f%d t%ld m%d",
			game_engine && game_engine->get_player_score ?
				game_engine->get_player_score(iterator.datum_index, _get_score_individual) : -1L,
			player->statistics.kills[0], player->statistics.deaths, player->statistics.friendly_fire_kills, (long)player->team_index,
			(int)player->network_player_data.machine_index);
	}
	{
		long sent, received, corrections;
		struct object_iterator objects;
		long ground_items = 0;
		long creates, deletes, failures, removed;
		long sent_reports, dealt_reports, rejected_reports, replayed_events;
		/* this machine's player and where its camera is (a player that never
		spawns leaves it where it began) */
		long local_player_index = local_player_get_player_index(0);
		struct observer_result const *camera = observer_get_camera(0);
		long divergence_samples, divergence_apart;
		real divergence_mean, divergence_largest;

		object_iterator_new(&objects, _object_mask_weapon | _object_mask_equipment, 0);
		while (object_iterator_next(&objects))
		{
			struct item_datum *item = item_get(objects.index);

			if (item->object.parent_object_index == NONE &&
				TEST_FLAG(item->object.flags, _object_connected_to_map_bit) &&
				!TEST_FLAG(item->item.flags, _item_attached_to_unit_bit))
			{
				ground_items++;
			}
		}
		network_distributed_statistics(&sent, &received, &corrections);
		network_distributed_item_statistics(&creates, &deletes, &failures, &removed);
		network_damage_statistics(&sent_reports, &dealt_reports, &rejected_reports, &replayed_events);
		network_distributed_divergence(&divergence_samples, &divergence_apart, &divergence_mean, &divergence_largest);

		if (game_engine && game_engine->type == game_engine_king)
		{
			short zone;
			char sample[256];
			for (zone = 0; game_engine_king_test_sample(zone, sample, sizeof(sample)); zone++)
				platform_log("network test: conquest tick=%ld %s", game_time_get(), sample);
		}
		if (game_time_get() / TICKS_PER_SECOND == 1 && game_engine_running())
		{
			/* Read the loaded cache and active rules on each peer, not the
			 * host's requested playlist. A skipped map may change the pairing. */
			struct game_variant const *active = game_engine_get_variant();
			char const *map = cache_file_loaded_map_name();
			char title[NUMBEROF(active->human_readable_game_description) + 1];
			size_t i;
			for (i = 0; i + 1 < sizeof(title) && active->human_readable_game_description[i]; ++i)
			{
				wchar_t c = active->human_readable_game_description[i];
				title[i] = c >= 32 && c < 127 ? (char)c : '?';
			}
			title[i] = 0;
			platform_log("network test: active game map=%.127s engine=%ld score=%ld title=%s",
				map ? map : "", active->game_engine_index,
				(long)active->universal_variant.score_to_win, title);
		}
		if (game_time_get() == 30)
			platform_log("network test: enemy vehicle entry at tick 30: %s",
				network_game_port_enemy_vehicle_entry() ? "enabled" : "disabled");
		platform_log("network test: tick %ld%s | items %ld (+%ld -%ld !%ld x%ld) | %s to %ld | sent %ld received %ld corrected %ld"
			" | hits %ld dealt %ld rejected %ld replayed %ld | local %ld camera (%.1f %.1f %.1f) respawn %ld | sight %ld"
			" | drift %ld %ld %.6f %.6f | host_tick %ld",
			game_time_get(), line, ground_items, creates, deletes, failures, removed,
			game_engine_can_score() ? "playing" : "game over",
			game_engine_running() ? (long)game_engine_get_variant()->universal_variant.score_to_win : 0L,
			sent, received, corrections,
			sent_reports, dealt_reports, rejected_reports, replayed_events,
			local_player_index == NONE ? -1L : (long)DATUM_INDEX_TO_ABSOLUTE_INDEX(local_player_index),
			camera ? camera->position.x : 0.0f, camera ? camera->position.y : 0.0f, camera ? camera->position.z : 0.0f,
			local_player_index == NONE ? 0L : (long)player_get(local_player_index)->respawn_timer,
			network_damage_line_of_sight_refusals(),
			divergence_samples, divergence_apart, divergence_mean, divergence_largest, distributed_latest_host_time());
	}
}

/* each of this machine's players hits the next player with their weapon's
projectile, as its impact would, when it is within the projectile's reach
(as a real shot is: the host checks it) */
static void network_test_shoot(
	void)
{
	struct data_iterator iterator;
	struct player_datum *player;

	data_iterator_new(&iterator, player_data);
	while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
	{
		struct data_iterator targets;
		struct player_datum *target = NULL;
		struct player_datum *candidate;
		struct unit_datum *unit;
		long weapon_index;
		struct weapon_definition *weapon;
		struct weapon_trigger_definition *trigger;
		long damage_index = NONE;
		real reach = 0.0f;
		boolean melee;
		struct damage_data damage;
		struct object_datum *target_object;
		real_vector3d direction;
		boolean in_sight;

		if (player->local_player_index == NONE || player->unit_index == NONE)
			continue;
		data_iterator_new(&targets, player_data);
		while ((candidate = (struct player_datum *)data_iterator_next(&targets)) != NULL)
		{
			if (candidate != player && candidate->unit_index != NONE)
			{
				target = candidate;
				break;
			}
		}
		unit = unit_get(player->unit_index);
		if (!target || unit->unit.current_weapon_index == NONE ||
			TEST_FLAG(object_get(target->unit_index)->object.damage_flags, _object_dead_bit))
		{
			continue;
		}
		weapon_index = unit->unit.weapon_object_indices[unit->unit.current_weapon_index];
		if (weapon_index == NONE)
			continue;
		weapon = weapon_definition_get(object_get(weapon_index)->definition_index);
		if (weapon->weapon.triggers.count > 0)
		{
			trigger = TAG_BLOCK_GET_ELEMENT(&weapon->weapon.triggers, 0, struct weapon_trigger_definition);
			struct projectile_definition *projectile = projectile_definition_try_get(trigger->projectile.index);
			if (projectile)
			{
				damage_index = projectile->projectile.impact_damage.index;
				/* (how far it flies: its range, or at its speed for as long as
				its timer runs; none for no bound, network_damage.c) */
				if (projectile->projectile.maximum_range > 0.0f)
					reach = projectile->projectile.maximum_range;
				else if (projectile->projectile.detonation_timer_starts == 0)
				{
					reach = projectile->projectile.timer_upper_bound * TICKS_PER_SECOND *
						MAX(projectile->projectile.initial_velocity, projectile->projectile.final_velocity);
				}
			}
		}
		/* (else its melee: a blow's epicenter is its striker's, as
		unit_cause_player_melee_damage has it) */
		melee = damage_index == NONE;
		if (melee)
			damage_index = weapon->weapon.melee_attack_damage.index;
		if (damage_index == NONE)
			continue;
		target_object = object_get(target->unit_index);
		/* (a blow reaches only a target at hand, as the host checks) */
		if (melee)
		{
			real dx = target_object->object.position.x - unit->object.position.x;
			real dy = target_object->object.position.y - unit->object.position.y;
			real dz = target_object->object.position.z - unit->object.position.z;

			if (dx * dx + dy * dy + dz * dz > 1.5f * 1.5f)
				continue;
		}
		/* (a shot reaches no further than its projectile flies, with a margin
		for how far the target is from where the shot started) */
		else if (reach > 0.0f)
		{
			real dx = target_object->object.position.x - unit->object.position.x;
			real dy = target_object->object.position.y - unit->object.position.y;
			real dz = target_object->object.position.z - unit->object.position.z;

			if (dx * dx + dy * dy + dz * dz > 0.9f * reach * 0.9f * reach)
				continue;
		}
		/* (a shot only with a clear line from the shooter's camera to the
		target, as a player's is; with debug.network_test_shoot_walls through
		what is between too, which the host refuses: network.hit_line_of_sight) */
		in_sight = TRUE;
		if (!melee && global_current_collision_user_depth < MAXIMUM_COLLISION_USER_STACK_DEPTH)
		{
			struct collision_result collision;
			real_point3d camera;

			unit_get_camera_position(player->unit_index, &camera);
			global_current_collision_users[global_current_collision_user_depth++] = _collision_user_debugging;
			in_sight = !collision_test_line(_collision_test_for_line_of_sight_flags, &camera,
				&target_object->object.bounding_sphere_center, object_get_ultimate_parent(player->unit_index), &collision);
			--global_current_collision_user_depth;
		}
		if (!in_sight && !network_test.shoot_walls)
			continue;
		damage_data_new(&damage, damage_index);
		damage.owner_player_index = iterator.datum_index;
		damage.owner_object_index = player->unit_index;
		damage.owner_team_index = unit->object.owner_team_index;
		/* (this fork: aimed, at the body's centre, where the aim is) */
		damage.origin = melee ? unit->object.bounding_sphere_center : network_test.aim ?
			target_object->object.bounding_sphere_center : target_object->object.position;
		damage.epicenter = damage.origin;
		direction.i = target_object->object.position.x - unit->object.position.x;
		direction.j = target_object->object.position.y - unit->object.position.y;
		direction.k = target_object->object.position.z - unit->object.position.z;
		normalize3d(&direction);
		damage.direction = direction;
		damage.scale = 1.0f;
		scenario_location_from_point(&damage.location, &damage.epicenter);
		object_cause_damage(&damage, target->unit_index, NONE, NONE, NONE, NULL);
		platform_log("network test: player %ld shoots player %ld%s",
			(long)DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index), (long)(target - (struct player_datum *)xbox_pointer(player_data->data)),
			in_sight ? "" : " through a wall");
	}
}

/* (this fork) debug.network_test_aim: each of this machine's players aims
at a visible hostile AI in solo/co-op, otherwise the next living player
(from their eyes at their body's centre, where
network_test_shoot's hit then lands) and holds the trigger, as a player
shooting them does: their hits, scripted or fired, aimed, which a host's
fair play checks (network_fairplay.c) must deal */
static void network_test_aim(
	void)
{
	struct data_iterator iterator;
	struct player_datum *player;
	boolean firing = FALSE;
	boolean encounter = network_test.aim_ai || network_coop_active() || (game_connection() == _game_connection_local &&
		global_scenario && global_scenario->type == _scenario_type_solo);

	data_iterator_new(&iterator, player_data);
	while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
	{
		struct data_iterator targets;
		struct player_datum *candidate;
		struct player_datum *target = NULL;
		long target_unit = NONE;
		real_point3d eye;
		real_vector3d direction;

		if (player->local_player_index == NONE || player->unit_index == NONE)
			continue;
		data_iterator_new(&targets, player_data);
		while ((candidate = (struct player_datum *)data_iterator_next(&targets)) != NULL)
		{
			if (candidate != player && candidate->unit_index != NONE)
			{
				target = candidate;
				break;
			}
		}
		if (encounter)
		{
			struct object_iterator units;
			real nearest = 0.0f;

			unit_get_camera_position(player->unit_index, &eye);
			object_iterator_new(&units, _object_mask_biped, 0);
			while (object_iterator_next(&units))
			{
				struct unit_datum *unit = unit_get(units.index);
				struct collision_result collision;
				boolean blocked;
				real distance;

				if (unit->unit.player_index != NONE || TEST_FLAG(unit->object.damage_flags, _object_dead_bit) ||
					!game_team_is_enemy(network_test.aim_ai ? player->team_index : _game_team_player, unit->object.owner_team_index))
					continue;
				if (global_current_collision_user_depth >= MAXIMUM_COLLISION_USER_STACK_DEPTH)
					continue;
				global_current_collision_users[global_current_collision_user_depth++] = _collision_user_debugging;
				blocked = collision_test_line(_collision_test_for_line_of_sight_flags, &eye,
					&unit->object.bounding_sphere_center, object_get_ultimate_parent(player->unit_index), &collision);
				--global_current_collision_user_depth;
				if (blocked)
					continue;
				distance = distance_squared3d(&object_get(player->unit_index)->object.position, &unit->object.position);
				if (target_unit == NONE || distance < nearest)
				{
					target_unit = units.index;
					nearest = distance;
				}
			}
		}
		else if (target)
			target_unit = target->unit_index;
		if (target_unit == NONE)
			continue;
		unit_get_camera_position(player->unit_index, &eye);
		vector_from_points3d(&eye, &object_get(target_unit)->object.bounding_sphere_center, &direction);
		if (normalize3d(&direction) == 0.0f)
			continue;
		player_control_set_facing(player->local_player_index, &direction);
		firing = TRUE;
	}
	/* Drive only input. Magazine writes here used to bypass reloading
	 * and prevent the host from replacing an exhausted Gun Game weapon.
	 * Pulse the trigger for semi-automatic stages as in AI encounters. */
	test_input_hold_fire(firing && ((!network_test.aim_ai && game_modes_mode() != _game_mode_gun_game) ||
		game_time_get() % 6 < 4));
}

/* (this fork) debug.network_test_watch: this machine's player signs in to
the host's moderation (once it offers it), and once the host gives their key
a role, watches the first other player (sightjack.c), as the Moderation
screen's Watch does: nothing the host does not allow */
static void network_test_watch(
	void)
{
#ifdef HALO_GAME_BROWSER
	struct delta_peer_game_moderation moderation;
	struct data_iterator iterator;
	struct player_datum *player;

	if (network_test.watch_started)
		return;
	delta_peer_game_client_moderation(&moderation);
	if (!moderation.available)
		return;
	if (!moderation.signed_in && !network_test.watch_signed_in)
	{
		network_test.watch_signed_in = delta_peer_game_moderation_sign_in() != 0;
		if (network_test.watch_signed_in)
			platform_log("network test: signed in to the host's moderation");
		return;
	}
	if (!sightjack_allowed())
		return;
	data_iterator_new(&iterator, player_data);
	while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
	{
		if (player->local_player_index == NONE)
		{
			sightjack_watch(player->network_player_data.machine_index);
			network_test.watch_started = TRUE;
			platform_log("network test: watching player %ld", (long)DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index));
			return;
		}
	}
#endif
}

/* (this fork) debug.network_test_cheat: this machine's player moves as a
cheat's game would have it, for the host's fair play checks to see
(network_fairplay.c): "teleport", 6 world units ahead every 5 seconds;
"fly", 3 above where it was for 4 seconds of every 10, neither rising nor
falling. The host refuses their game's word on both (network_distributed.c) */
static void network_test_cheat(
	void)
{
	struct data_iterator iterator;
	struct player_datum *player;
	long now = game_time_get();

	/* (once a tick: a frame is drawn more often) */
	if (now == network_test.cheat_time)
		return;
	network_test.cheat_time = now;
	data_iterator_new(&iterator, player_data);
	while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
	{
		struct object_datum *unit;
		real_point3d position;

		if (player->local_player_index == NONE || player->unit_index == NONE)
			continue;
		unit = object_get(player->unit_index);
		if (unit->object.parent_object_index != NONE)
			continue;
		position = unit->object.position;
		if (!strcmp(network_test.cheat, "teleport") && now % (5 * TICKS_PER_SECOND) == 0)
		{
			position.x += 6.0f * unit->object.forward.i;
			position.y += 6.0f * unit->object.forward.j;
			object_set_position(player->unit_index, &position, NULL, NULL);
			platform_log("network test: cheat: teleport");
		}
		else if (!strcmp(network_test.cheat, "fly"))
		{
			long phase = now % (10 * TICKS_PER_SECOND);

			/* (from where it stands, up: the next 4 seconds held there) */
			if (phase == 0)
			{
				network_test.cheat_height = position.z + 3.0f;
				platform_log("network test: cheat: fly");
			}
			if (phase < 4 * TICKS_PER_SECOND && network_test.cheat_height != 0.0f)
			{
				position.z = network_test.cheat_height;
				unit->object.translational_velocity.i = 0.0f;
				unit->object.translational_velocity.j = 0.0f;
				unit->object.translational_velocity.k = 0.0f;
				object_set_position(player->unit_index, &position, NULL, NULL);
			}
		}
	}
}

/* the host seats the last player as the nearest vehicle's driver, or out */
/* the host brings the players far from the first (on foot) near it, so
that they are within their weapons' reach (network_test_shoot shoots only
so near, as a player does); the host moving a client's player, as a
teleporter does */
static void network_test_gather(
	boolean leave_last)
{
	struct data_iterator iterator;
	struct player_datum *player;
	struct player_datum *first = NULL;
	struct player_datum *last = NULL;
	short count = 0;

	data_iterator_new(&iterator, player_data);
	while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
	{
		if (!first)
			first = player;
		last = player;
	}
	if (!first || first->unit_index == NONE)
		return;
	data_iterator_new(&iterator, player_data);
	while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
	{
		struct object_datum const *center = object_get(first->unit_index);
		struct object_datum *unit;
		real_point3d position;
		real dx, dy, dz;

		if (player == first || player->unit_index == NONE || (leave_last && player == last))
			continue;
		count++;
		unit = object_get(player->unit_index);
		if (unit->object.parent_object_index != NONE || TEST_FLAG(unit->object.damage_flags, _object_dead_bit))
			continue;
		dx = unit->object.position.x - center->object.position.x;
		dy = unit->object.position.y - center->object.position.y;
		dz = unit->object.position.z - center->object.position.z;
		if (dx * dx + dy * dy + dz * dz <= 20.0f * 20.0f)
			continue;
		/* (beside it, where the map is open: at its feet and its head) */
		{
			static real const offsets[][2] = { { 1.5f, 0.0f }, { -1.5f, 0.0f }, { 0.0f, 1.5f }, { 0.0f, -1.5f },
				{ 1.5f, 1.5f }, { -1.5f, -1.5f }, { 1.5f, -1.5f }, { -1.5f, 1.5f } };
			short try_index;

			for (try_index = 0; try_index < (short)NUMBEROF(offsets); try_index++)
			{
				short index = (short)((count + try_index) % (short)NUMBEROF(offsets));
				struct location feet, head;
				real_point3d above;

				position = center->object.position;
				position.x += offsets[index][0];
				position.y += offsets[index][1];
				position.z += 0.2f;
				above = position;
				above.z += 0.7f;
				scenario_location_from_point(&feet, &position);
				scenario_location_from_point(&head, &above);
				if (feet.cluster_index != NONE && head.cluster_index != NONE)
					break;
			}
			if (try_index >= (short)NUMBEROF(offsets))
				continue;
		}
		object_set_position(player->unit_index, &position, NULL, NULL);
		platform_log("network test: the host brings player %ld near the first",
			(long)(player - (struct player_datum *)xbox_pointer(player_data->data)));
	}
}

static void network_test_vehicle(
	boolean enter)
{
	struct data_iterator iterator;
	struct player_datum *player;
	struct player_datum *last = NULL;

	data_iterator_new(&iterator, player_data);
	while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
		last = player;
	if (!last || last->unit_index == NONE)
		return;
	if (!enter)
	{
		if (object_get(last->unit_index)->object.parent_object_index != NONE)
		{
			unit_exit_seat_end(last->unit_index);
			platform_log("network test: the last player leaves the vehicle");
		}
		return;
	}
	{
		struct object_iterator vehicles;
		long nearest_index = NONE;
		real nearest_distance = 0.0f;
		real_point3d const *position = &object_get(last->unit_index)->object.position;
		short seat_index;

		object_iterator_new(&vehicles, _object_mask_vehicle, 0);
		while (object_iterator_next(&vehicles))
		{
			real_point3d const *vehicle_position = &object_get(vehicles.index)->object.position;
			real distance = distance_squared3d(position, vehicle_position);

			if (nearest_index == NONE || distance < nearest_distance)
			{
				nearest_index = vehicles.index;
				nearest_distance = distance;
			}
		}
		if (nearest_index == NONE)
		{
			platform_log("network test: no vehicle");
			return;
		}
		for (seat_index = 0; seat_index < unit_definition_get(object_get(nearest_index)->definition_index)->unit.seats.count; seat_index++)
		{
			if (unit_seat_is_driver(nearest_index, seat_index) &&
				unit_enter_seat(last->unit_index, nearest_index, seat_index))
			{
				platform_log("network test: the last player drives vehicle %lx", nearest_index);
				return;
			}
		}
		platform_log("network test: the last player cannot drive vehicle %lx", nearest_index);
	}
}

#ifdef _WIN64
#ifdef _WIN64
/* Match Game Setup before the first player joins. A failed explicit
 * Continue must not fall through to a fresh game on the same profile. */
static boolean network_test_continue_host(struct network_game_server *server)
{
	struct network_game const *selected = server ? network_game_server_get_game(server) : NULL;
	char saved_map[256];
	unsigned long identity;
	short difficulty;
	char const *ce_map = NULL;

	if (!selected || selected->variant.game_engine_index || mcc_level_name(selected->map.name))
		return FALSE;
#ifdef HALO_CUSTOM_EDITION
	if (map_family_parse(selected->map.name, NULL, 0) == _map_family_custom_edition)
		ce_map = selected->map.name;
#endif
	if (!game_state_port_coop_saved_game(saved_map, &difficulty, ce_map, TRUE, &identity))
		return FALSE;
	if (!ce_map)
	{
		short level = main_get_solo_level_from_name(selected->map.name);
		if (level == NONE || level != main_get_solo_level_from_name(saved_map))
			return FALSE;
	}
	if (selected->difficulty != difficulty)
		network_game_server_port_set_cooperative(server, difficulty);
	if (selected->difficulty != difficulty)
		return FALSE;
	main_set_difficulty(difficulty);
	platform_log("network test: host Continue on %s difficulty %d", saved_map, difficulty);
	network_coop_host_selected(TRUE, TRUE, identity);
	return TRUE;
}
#endif

/* Unattended sessions skip join4_open. Use its remembered profile only
 * for an explicitly opted-in, unnamed player with separate test saves. */
static boolean network_test_use_saved_profile(void)
{
	return config_boolean("debug.network_test_profile") &&
		config_string("paths.saves")[0] && !config_string("debug.network_test_name")[0];
}

static void network_test_select_profile(char const *role)
{
	if (player_ui_get_active_player_profile_index(0) == NONE)
	{
		long last = player_ui_get_player1_last_used_profile_index();
		struct player_profile profile;
		/* Like campaign_profile, consult the finished enumeration if
		 * lastprof was queried before the mapfile was ready. Never
		 * guess between multiple profiles in an unattended session. */
		if (last == NONE)
		{
			long available[2] = { NONE, NONE };
			word count = NUMBEROF(available);
			player_profiles_enumerate_available_to_local_player_index(NONE, &count, available, FALSE);
			if (count == 1)
				last = available[0];
			else
				platform_log("network test: expected a single saved profile, found %u or more", (unsigned)count);
		}
		if (last != NONE && player_profile_get(last, &profile))
			player_ui_set_active_player_profile(0, last, &profile);
	}
	platform_log("network test: %s profile %s", role,
		player_ui_get_active_player_profile_index(0) == NONE ? "unavailable" : "selected");
}
#endif

/* debug.network_test_name: the name the machine's first player takes (its
profile's, which it joins with), in ASCII */
static void network_test_set_name(
	void)
{
	char const *name = config_string("debug.network_test_name");
	struct player_profile profile;
	short index;

	if (!name || !name[0])
		return;
	player_ui_get_active_player_profile(0, &profile);
	for (index = 0; name[index] && index < MAXIMUM_PLAYER_PROFILE_NAME_LENGTH - 1; index++)
		profile.player_name[index] = (wchar_t)(unsigned char)name[index];
	profile.player_name[index] = 0;
	player_ui_set_active_player_profile(0, player_ui_get_active_player_profile_index(0), &profile);
	platform_log("network test: this machine's player is named %s", name);
}

/* debug.network_test_chat: the host seats the last two players in one
vehicle, the nearest to the first of them with seats for both (any, a map's
own), for the vehicle chat (two joining machines' players, of one team: they
start near each other) */
static void network_test_seat_together(
	void)
{
	struct data_iterator iterator;
	struct player_datum *player;
	struct object_iterator vehicles;
	long units[2];
	long best_index = NONE;
	real best_distance = 0.0f;
	short count = 0;
	short index;

	data_iterator_new(&iterator, player_data);
	while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
	{
		if (player->unit_index == NONE)
			continue;
		units[0] = count ? units[1] : NONE;
		units[1] = player->unit_index;
		count++;
	}
	if (count < 2)
		return;
	object_iterator_new(&vehicles, _object_mask_vehicle, 0);
	while (object_iterator_next(&vehicles))
	{
		real distance;

		if (unit_definition_get(object_get(vehicles.index)->definition_index)->unit.seats.count < 2)
			continue;
		distance = distance_squared3d(&object_get(units[0])->object.position, &object_get(vehicles.index)->object.position);
		if (best_index == NONE || distance < best_distance)
		{
			best_index = vehicles.index;
			best_distance = distance;
		}
	}
	if (best_index == NONE)
	{
		platform_log("network test: no vehicle with two seats");
		return;
	}
	for (index = 0; index < (short)NUMBEROF(units); index++)
	{
		short seat_index;

		for (seat_index = 0;
			seat_index < unit_definition_get(object_get(best_index)->definition_index)->unit.seats.count; seat_index++)
		{
			if (!unit_seat_filled(best_index, seat_index) && unit_enter_seat(units[index], best_index, seat_index))
				break;
		}
	}
	platform_log("network test: the last two players ride vehicle %lx: %s, %s", best_index,
		object_get(units[0])->object.parent_object_index == best_index ? "in" : "out",
		object_get(units[1])->object.parent_object_index == best_index ? "in" : "out");
}

/* debug.network_test_chat: a line typed on the text chat's on-screen
keyboard with the controller's buttons, ticks since it began: each held
for two frames and let go for two, whatever the frame rate (a press of two
ticks falls between two frames of a machine drawing slowly) (the keyboard
opens on the first key, 'q': "gg ez", then D-pad Down to the team, then
Start) */
static void network_test_keyboard_line(
	long ticks)
{
	enum { STEP_FRAMES = 4 };
	static long frames;
	static long last_ticks = -1;
	static unsigned long const steps[] =
	{
		1UL << HALO_CHAT_PAD_UP,
		1UL << HALO_CHAT_PAD_STICK_DOWN,
		1UL << HALO_CHAT_PAD_STICK_RIGHT, 1UL << HALO_CHAT_PAD_STICK_RIGHT, 1UL << HALO_CHAT_PAD_STICK_RIGHT,
		1UL << HALO_CHAT_PAD_STICK_RIGHT,
		1UL << HALO_CHAT_PAD_A, 1UL << HALO_CHAT_PAD_A,
		1UL << HALO_CHAT_PAD_STICK_DOWN, 1UL << HALO_CHAT_PAD_STICK_DOWN,
		1UL << HALO_CHAT_PAD_A,
		1UL << HALO_CHAT_PAD_STICK_UP, 1UL << HALO_CHAT_PAD_STICK_UP, 1UL << HALO_CHAT_PAD_STICK_UP,
		1UL << HALO_CHAT_PAD_STICK_LEFT, 1UL << HALO_CHAT_PAD_STICK_LEFT,
		1UL << HALO_CHAT_PAD_A,
		1UL << HALO_CHAT_PAD_STICK_DOWN, 1UL << HALO_CHAT_PAD_STICK_DOWN,
		1UL << HALO_CHAT_PAD_STICK_LEFT, 1UL << HALO_CHAT_PAD_STICK_LEFT,
		1UL << HALO_CHAT_PAD_A,
		1UL << HALO_CHAT_PAD_DOWN,
		1UL << HALO_CHAT_PAD_START,
	};
	long step;

	/* (frames since it began: again for the next game's line) */
	if (ticks < last_ticks)
		frames = 0;
	last_ticks = ticks;
	step = frames / STEP_FRAMES;
	frames++;
	if (step >= (long)NUMBEROF(steps))
	{
		/* (after the line, let go: a held key would move nothing more) */
		if (step == (long)NUMBEROF(steps))
			test_input_press(0);
		return;
	}
	test_input_press((frames - 1) % STEP_FRAMES < STEP_FRAMES / 2 ? steps[step] : 0);
}

/* debug.network_test_chat: the last player (absolute index; NONE), whom the
host mutes; whether it is this machine's; and the first player's machine
(the network's index: the host's), which the last player's mutes */
static short network_test_last_player_index(
	void)
{
	struct data_iterator iterator;
	short last = NONE;

	data_iterator_new(&iterator, player_data);
	while (data_iterator_next(&iterator) != NULL)
		last = (short)DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index);
	return last;
}

static boolean network_test_last_player_local(
	void)
{
	struct data_iterator iterator;
	struct player_datum *player;
	struct player_datum *last = NULL;

	data_iterator_new(&iterator, player_data);
	while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
		last = player;
	return last && last->local_player_index != NONE;
}

static long network_test_first_player_machine(
	void)
{
	struct data_iterator iterator;
	struct player_datum *player;

	data_iterator_new(&iterator, player_data);
	player = (struct player_datum *)data_iterator_next(&iterator);
	return player ? player->network_player_data.machine_index : NONE;
}

/* debug.network_test_chat: the last player's name, in ASCII (the host
mutes it) */
static void network_test_last_player_name(
	char *name,
	short size)
{
	struct data_iterator iterator;
	struct player_datum *player;
	struct player_datum *last = NULL;
	short index;

	data_iterator_new(&iterator, player_data);
	while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
		last = player;
	for (index = 0; last && index < size - 1 && index < (short)NUMBEROF(last->name) && last->name[index]; index++)
		name[index] = player_name_character_ascii(last->name[index]);
	name[index] = 0;
}

#ifdef NETWORK_TEST_DIRECT
/* Private, loopback campaign fixture. Seat an existing hostile on the
 * host only. Both peers wait for that rider, then use the real entrance,
 * guest input, host decision and replicated seat. Never grant the guest
 * a seat or call the hijack entry point from this fixture. */
static void network_test_hostile_driver(long elapsed)
{
	struct data_iterator it;
	struct player_datum *p, *guest = NULL;
	struct object_iterator vehicles;
	long count = 0, index = NONE;
	boolean host = network_test.mode == _network_test_host;
	if (!network_test_boarding_offer(host) || !network_coop_active())
		return;
	if (game_connection() != (host ? _game_connection_network_server : _game_connection_network_client) ||
		(elapsed < 0 && !(host && elapsed == -2 * TICKS_PER_SECOND)) || elapsed > (network_test.boarding_tank == 2 ? 13 : 5) * TICKS_PER_SECOND)
		return;
	if (!host && network_test.boarding_tank && elapsed >= 2 * TICKS_PER_SECOND)
	{
		test_input_hold_action(FALSE);
		if (network_test.boarding_tank == 2)
		{
			long slot = local_player_get_player_index(0);
			long unit = slot == NONE ? NONE : player_get(slot)->unit_index;
			test_input_hold_melee(unit != NONE && vehicle_hijack_unit_held(unit) &&
				elapsed % (2 * TICKS_PER_SECOND) == 0);
		}
		else
		{
			test_input_hold_melee(elapsed == 2 * TICKS_PER_SECOND);
			test_input_press(elapsed == 4 * TICKS_PER_SECOND ? 1UL << HALO_CHAT_PAD_A : 0);
		}
		return;
	}
	if (!vehicle_hijack_enabled() || elapsed >= 4 * TICKS_PER_SECOND)
	{
		if (!host)
			test_input_hold_action(FALSE);
		return;
	}
	data_iterator_new(&it, player_data);
	while ((p = (struct player_datum *)data_iterator_next(&it)) != NULL)
	{
		if (p->quit_out_of_game)
			continue;
		/* Player order can reverse between sessions. Identify the same
		 * remote guest on the host and local guest on the client. */
		if ((p->local_player_index == NONE) == host)
		{
			guest = p;
			index = it.datum_index;
		}
		count++;
	}
	if (!host)
		test_input_hold_action(count == 2 && guest != NULL);
	if (count != 2 || !guest || guest->unit_index == NONE ||
		object_get(guest->unit_index)->object.parent_object_index != NONE)
		return;
	object_iterator_new(&vehicles, _object_mask_vehicle, 0);
	while (object_iterator_next(&vehicles))
	{
		struct unit_datum *v = unit_get(vehicles.index);
		short kind = vehicle_hijack_vehicle_kind(vehicles.index);
		if ((network_test.boarding_tank ? kind != _vehicle_hijack_kind_tank :
			(kind != _vehicle_hijack_kind_jeep && kind != _vehicle_hijack_kind_scout)) ||
			TEST_FLAG(v->object.damage_flags, _object_dead_bit) || TEST_FLAG(v->unit.flags, _unit_not_enterable_by_player_bit))
			continue;
		for (short s = 0; s < unit_definition_get(v->definition_index)->unit.seats.count; ++s)
		{
			real_point3d entrance, seat;
			if (!unit_seat_is_driver(vehicles.index, s) ||
				!unit_get_seat_entrance_point(guest->unit_index, vehicles.index, s, &entrance, &seat, NULL))
				continue;
			if (elapsed < 0)
			{
				/* The stock B30 wreck is overturned. Its turret is a child
				 * object, so check seats for occupants, not the child list. */
				if (v->object.parent_object_index != NONE)
					continue;
				for (short i = 0; i < unit_definition_get(v->definition_index)->unit.seats.count; ++i)
					if (unit_seat_filled(vehicles.index, i))
						return;
				real_point3d pos = object_get(guest->unit_index)->object.position;
				pos.x += 2.0f;
				pos.z += 0.5f;
				v->object.translational_velocity = *global_zero_vector3d;
				v->object.angular_velocity = *global_zero_vector3d;
				SET_FLAG(v->object.flags, _object_at_rest_bit, FALSE);
				object_set_position(vehicles.index, &pos, global_forward3d, global_up3d);
				object_activate(vehicles.index);
				platform_log("network test: FHJ1 setup %08lx up %.3f", vehicles.index, v->object.up.k);
				return;
			}
			if (elapsed == 0)
				platform_log("network test: FHJ1 up %.3f driver %08lx filled %d", v->object.up.k,
					v->unit.driver_object_index, (int)unit_seat_filled(vehicles.index, s));
			if (host && !elapsed && v->object.up.k > 0 && !unit_seat_filled(vehicles.index, s))
			{
				struct object_iterator actors;
				object_iterator_new(&actors, _object_mask_biped, 0);
				while (object_iterator_next(&actors))
				{
					struct unit_datum *r = unit_get(actors.index);
					if (r->unit.player_index == NONE && r->object.parent_object_index == NONE &&
						!TEST_FLAG(r->object.damage_flags, _object_dead_bit) &&
						game_team_is_enemy(_game_team_player, r->object.owner_team_index) &&
						unit_enter_seat(actors.index, vehicles.index, s))
					{
						platform_log("network test: FHJ1 staged driver %08lx vehicle %08lx seat %d",
							actors.index, vehicles.index, (int)s);
						return;
					}
				}
			}
			if (v->unit.driver_object_index == NONE ||
				!game_team_is_enemy(_game_team_player, unit_get(v->unit.driver_object_index)->object.owner_team_index))
				continue;
			if (elapsed == TICKS_PER_SECOND && !vehicle_hijack_unit_held(guest->unit_index))
				object_set_position(guest->unit_index, &entrance, NULL, NULL);
			if (elapsed >= TICKS_PER_SECOND)
				platform_log("network test: FHJ1 guest %ld tick %ld offer %d action %d",
					(long)DATUM_INDEX_TO_ABSOLUTE_INDEX(index), game_time_get(),
					(int)vehicle_hijack_seat_offered(index, vehicles.index), (int)guest->action_result);
			return;
		}
	}
}
#endif

/* both machines stand the last player at the driver's entrance of the
nearest vehicle no one rides (a joining machine's player then holds the
action button, as a player getting in does) */
static void network_test_vehicle_approach(
	void)
{
	struct data_iterator iterator;
	struct player_datum *player;
	struct player_datum *last = NULL;
	struct object_iterator vehicles;
	long nearest_index = NONE;
	real nearest_distance = 0.0f;

	data_iterator_new(&iterator, player_data);
	while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
		last = player;
	if (!last || last->unit_index == NONE || object_get(last->unit_index)->object.parent_object_index != NONE)
		return;
	object_iterator_new(&vehicles, _object_mask_vehicle, 0);
	while (object_iterator_next(&vehicles))
	{
		struct unit_datum *vehicle = unit_get(vehicles.index);
		/* (the same vehicle on every machine: the lowest index) */
		real distance = (real)DATUM_INDEX_TO_ABSOLUTE_INDEX(vehicles.index);

		if (vehicle->unit.driver_object_index != NONE || TEST_FLAG(vehicle->object.damage_flags, _object_dead_bit))
			continue;
		if (nearest_index == NONE || distance < nearest_distance)
		{
			nearest_index = vehicles.index;
			nearest_distance = distance;
		}
	}
	if (nearest_index != NONE)
	{
		short seat_index;

		for (seat_index = 0; seat_index < unit_definition_get(object_get(nearest_index)->definition_index)->unit.seats.count;
			seat_index++)
		{
			real_point3d entrance;
			real_point3d seat;

			if (unit_seat_is_driver(nearest_index, seat_index) &&
				unit_get_seat_entrance_point(last->unit_index, nearest_index, seat_index, &entrance, &seat, NULL))
			{
				object_set_position(last->unit_index, &entrance, NULL, NULL);
				platform_log("network test: the last player stands at vehicle %lx's driver's entrance (%.2f %.2f %.2f)",
					nearest_index, entrance.x, entrance.y, entrance.z);
				return;
			}
		}
	}
	platform_log("network test: no vehicle to get into");
}

/* the host gives the last player a second weapon, lying about */
static void network_test_second_weapon(
	void)
{
	struct data_iterator iterator;
	struct player_datum *player;
	struct player_datum *last = NULL;
	struct object_iterator weapons;

	data_iterator_new(&iterator, player_data);
	while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
		last = player;
	if (!last || last->unit_index == NONE)
		return;
	object_iterator_new(&weapons, _object_mask_weapon, 0);
	while (object_iterator_next(&weapons))
	{
		struct object_datum *weapon = object_get(weapons.index);
		struct unit_datum *unit = unit_get(last->unit_index);
		long current_index = unit->unit.weapon_object_indices[0];

		if (weapon->object.parent_object_index == NONE && TEST_FLAG(weapon->object.flags, _object_connected_to_map_bit) &&
			(current_index == NONE || object_get(current_index)->definition_index != weapon->definition_index) &&
			unit_add_weapon_to_inventory(last->unit_index, weapons.index, TRUE))
		{
			platform_log("network test: the last player takes a second weapon (%lx)", weapon->definition_index);
			/* (and camouflage, as a powerup gives) */
			player_handle_powerup(DATUM_INDEX_NEW(last - (struct player_datum *)xbox_pointer(player_data->data), last->identifier),
				_player_powerup_active_camouflage, 10 * TICKS_PER_SECOND);
			return;
		}
	}
}

/* debug.network_test_cues: from the first tick every player waited for has a
unit (logged, cues or not: where a test's seconds start), each line at its
tick (the host's, or a game of one machine: a client runs none) */
static void network_test_run_cues(
	void)
{
	if (network_test.mode != _network_test_host && network_test.mode != _network_test_log)
		return;
	if (network_test.cues_start == NONE)
	{
		struct data_iterator iterator;
		struct player_datum *player;
		long players = 0;

		data_iterator_new(&iterator, player_data);
		while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
			players += player->unit_index != NONE;
		if (players < network_test.cue_players)
			return;
		network_test.cues_start = game_time_get();
		platform_log("network test: cues from tick %ld", network_test.cues_start);
	}
	while (network_test.next_cue < network_test.cue_count &&
		game_time_get() >= network_test.cues_start + network_test.cues[network_test.next_cue].tick)
	{
		platform_log("network test: cue at tick %ld: %s", game_time_get(), network_test.cues[network_test.next_cue].line);
		hs_compile_and_evaluate(network_test.cues[network_test.next_cue].line);
		network_test.next_cue++;
	}
}

/* Observe each stock Use gate without adding an interaction offer. */
static void network_test_log_device_offers(long now, long player_index, struct player_datum const *player)
{
	struct scenario const *scenario = global_scenario_try_and_get();
	struct unit_datum const *unit = unit_try_and_get(player->unit_index);
	struct object_iterator controls;
	long candidates[16];
	short bsp, count;
	real_point3d camera;

	if (!unit || unit->object.parent_object_index != NONE) return;
	bsp = object_get_regional_bsp(player->unit_index);
	unit_get_camera_position(player->unit_index, &camera);
	count = player_get_nearby_interactions(player->unit_index, candidates, NUMBEROF(candidates));
	object_iterator_new(&controls, _object_mask_control, 0);
	while (object_iterator_next(&controls))
	{
		struct object_datum const *object = object_get(controls.index);
		boolean nearby = FALSE, region = TRUE;
		short index;
		if (object_get_regional_bsp(controls.index) != bsp ||
			distance_squared3d(&camera, &object->object.bounding_sphere_center) > 9.f) continue;
		for (index = 0; index < count; index++)
			if (candidates[index] == controls.index) nearby = TRUE;
		if (scenario && scenario_uses_regional_gameplay(scenario))
			region = !TEST_FLAG(object->object.flags, _object_outside_of_map_bit) &&
				!game_engine_object_parked_for_unit(controls.index, object->object.type, player->unit_index);
		platform_log("network test: device offer tick=%ld player=%ld object=%ld tag=%s bsp=%d "
			"nearby=%d region=%d aim=%d front=%d power=%d candidates=%d",
			now, DATUM_INDEX_TO_ABSOLUTE_INDEX(player_index), DATUM_INDEX_TO_ABSOLUTE_INDEX(controls.index),
			tag_get_name(object->definition_index), bsp, nearby, region,
			fast_vector_intersects_sphere(&camera, &unit->unit.aiming_vector, &object->object.bounding_sphere_center,
				object->object.bounding_sphere_radius),
			device_frontfacing(controls.index, &camera, &unit->unit.aiming_vector),
			device_can_change_position(controls.index), count);
	}
}

/* Sample once at the requested interval, including after a checkpoint rewinds. */
static void network_test_log_actors(
	void)
{
	long now = game_time_get();
	long interval;

	if (!(network_test.actors_interval > 0.0f))
		return;
	interval = MAX(1, (long)(PIN(network_test.actors_interval, 0.0f, 3600.0f) * TICKS_PER_SECOND));
	/* Keep shared tick boundaries after a delayed frame; record the actual
	 * observed tick rather than shifting every later sample by that delay. */
	if (network_test.actors_logged_time != NONE && now >= network_test.actors_logged_time &&
		now / interval == network_test.actors_logged_time / interval)
	{
		return;
	}
	network_test.actors_logged_time = now;
#if defined(_WIN32) && defined(HALO_64BIT)
	platform_log_batch_begin();
#endif
	network_actors_log_units();
	/* Authored terminal failures need the same native-state evidence as AI.
	 * This remains behind the existing actors diagnostic, with no new mode. */
	{
		struct object_iterator objects;
		struct data_iterator players;
		struct player_datum *player;
		object_iterator_new(&objects, _object_mask_control, 0);
		while (object_iterator_next(&objects))
		{
			struct object_datum *object = object_get(objects.index);
			platform_log("network test: control %ld %ld name %d at %.3f %.3f %.3f radius %.3f usable %d",
				now, DATUM_INDEX_TO_ABSOLUTE_INDEX(objects.index), object->object.name_index,
				object->object.bounding_sphere_center.x, object->object.bounding_sphere_center.y,
				object->object.bounding_sphere_center.z, object->object.bounding_sphere_radius,
				device_can_change_position(objects.index));
		}
		data_iterator_new(&players, player_data);
		while ((player = data_iterator_next(&players)) != NULL)
		{
			platform_log("network test: interaction %ld player %ld local %d action %d object %ld",
				now, DATUM_INDEX_TO_ABSOLUTE_INDEX(players.datum_index), player->local_player_index,
				player->action_result, player->action_object_index == NONE ? -1L :
				DATUM_INDEX_TO_ABSOLUTE_INDEX(player->action_object_index));
			network_test_log_device_offers(now, players.datum_index, player);
		}
	}
#if defined(_WIN32) && defined(HALO_64BIT)
	platform_log_batch_end();
#endif
}

/* Native holstered weapons are in an inventory without a scene parent.
 * Report their unique actual carrier; their stored position is not a world
 * position. Readied weapons still need their scene attachment. Ground items
 * and stale/ambiguous inventory claims stay unheld. */
static long network_test_item_holder(long object_index)
{
	struct object_datum *object = object_get(object_index);
	struct weapon_datum *weapon;
	struct object_iterator iterator;
	long holder = object->object.parent_object_index;

	if (holder != NONE || object->object.type != _object_type_weapon)
		return holder;
	weapon = weapon_get(object_index);
	if (!TEST_FLAG(weapon->item.flags, _item_attached_to_unit_bit) ||
		TEST_FLAG(object->object.flags, _object_connected_to_map_bit))
		return NONE;
	object_iterator_new(&iterator, _object_mask_unit, 0);
	while (object_iterator_next(&iterator))
	{
		struct unit_datum *unit = unit_get(iterator.index);
		short slot;

		if (unit->unit.player_index != NONE &&
			(!TEST_FLAG(weapon->item.flags, _item_belongs_to_player_bit) ||
			 object->object.owner_player_index != unit->unit.player_index))
			continue;
		for (slot = 0; slot < MAXIMUM_WEAPONS_PER_UNIT; slot++)
		{
			if (slot == unit->unit.current_weapon_index || unit->unit.weapon_object_indices[slot] != object_index)
				continue;
			if (holder != NONE && holder != iterator.index)
				return NONE;
			holder = iterator.index;
		}
	}
	return holder;
}

/* debug.network_test_shots: each round this machine fires, as the shots'
spread drew it (network_distributed.c: "network test: shot <firing unit's
datum index> <host's tick, -1 unknown> <shot of the tick> <projectile>
<forward i j k>"), and where its projectile ended, as it was deleted
("network test: impact <the same four> <x> <y> <z>"), for tools/shot_sync_check.py to compare the
machines' */
static struct
{
	long unit_index;
	long tick;
	short shots;
	short projectile_index;
	long projectile_object_index;
} network_test_projectiles[256], network_test_last_shot;

void network_test_note_shot(
	long unit_index,
	long tick,
	short shots,
	short projectile_index,
	real_vector3d const *forward)
{
	if (!network_test.shots)
		return;
	network_test_last_shot.unit_index = unit_index;
	network_test_last_shot.tick = tick;
	network_test_last_shot.shots = shots;
	network_test_last_shot.projectile_index = projectile_index;
	platform_log("network test: shot %08lx %ld %d %d %.5f %.5f %.5f", (unsigned long)unit_index, tick, (int)shots,
		(int)projectile_index, (double)forward->i, (double)forward->j, (double)forward->k);
}

void network_test_note_projectile(
	long projectile_object_index)
{
	if (!network_test.shots || projectile_object_index == NONE)
		return;
	network_test_last_shot.projectile_object_index = projectile_object_index;
	network_test_projectiles[DATUM_INDEX_TO_ABSOLUTE_INDEX(projectile_object_index) & 255] = network_test_last_shot;
}

void network_test_note_detonation(
	long projectile_object_index,
	real_point3d const *position)
{
	short slot;

	if (!network_test.shots || projectile_object_index == NONE)
		return;
	slot = (short)(DATUM_INDEX_TO_ABSOLUTE_INDEX(projectile_object_index) & 255);
	if (network_test_projectiles[slot].projectile_object_index != projectile_object_index)
		return;
	network_test_projectiles[slot].projectile_object_index = NONE;
	platform_log("network test: impact %08lx %ld %d %d %.3f %.3f %.3f",
		(unsigned long)network_test_projectiles[slot].unit_index, network_test_projectiles[slot].tick,
		(int)network_test_projectiles[slot].shots, (int)network_test_projectiles[slot].projectile_index,
		(double)position->x, (double)position->y, (double)position->z);
}

/* debug.network_test_items: every weapon, equipment and vehicle this
machine has ("network test: item <game time> <absolute index> <x> <y> <z>
<holder's absolute index or -1> <at rest> <tag>"), and the host's the
map's item spawns once a game ("network test: spawn <index> <flags> <game
types> <spawn time> <x> <y> <z> <game type now> <item collection>"), for
tools/item_sync_check.py to compare the machines' */
static void network_test_log_collision_pressure(long tick, struct cluster_partition const *partition)
{
	struct data_array const *clusters = partition->cluster_reference_data;
	struct data_array const *references = partition->data_reference_data;

	if (!clusters || !references || !clusters->valid || !references->valid)
		return;
	platform_log("network test: collision references %ld %s current %d/%d %d/%d peak %d %d reused %lu allocation failures %lu",
		tick, clusters->name, clusters->actual_count, clusters->maximum_count,
		references->actual_count, references->maximum_count,
		partition->regional_cluster_peak, partition->regional_data_peak,
		partition->regional_reference_reuses, partition->regional_reference_failures);
}

/* Observe a real projectile release, independently of the inventory
 * snapshot that may have arrived before the relayed button. */
void network_test_grenade_released(long unit_index, short type, long projectile, boolean premature)
{
	if (network_test.items_interval > 0.0f)
		platform_log("network test: grenade %ld unit %08lx type %d projectile %08lx premature %d",
			game_time_get(), (unsigned long)unit_index, (int)type, (unsigned long)projectile, (int)premature);
}

/* Observe the resolved projectile response without firing a second ray.
 * The impact damage pass may override the collision surface material. */
void network_test_scenery_impact(long projectile_index, struct collision_result const *collision,
	short material, short response, long effect)
{
	struct object_datum const *object;
	char const *path;
	if (!(network_test.items_interval > 0.0f))
		return;
	path = config_string("debug.network_test_scenery");
	if (!path || !path[0])
		return;
	object = object_try_and_get_and_verify_type(collision->object_index, _object_mask_scenery);
	if (!object || strcmp(tag_get_name(object->definition_index), path))
		return;
	platform_log("network test: scenery-impact %ld %08lx projectile=%08lx point=%.5f,%.5f,%.5f surface=%ld material=%d resolved=%d response=%d effect=%08lx %s",
		game_time_get(), (unsigned long)collision->object_index, (unsigned long)projectile_index,
		collision->point.x, collision->point.y, collision->point.z, collision->surface_index,
		collision->material_type, material, response, (unsigned long)effect, path);
	/* Surface numbers are local to a model BSP. Preserve the original
	 * impact line for existing Spark readers. */
	platform_log("network test: scenery-partition %ld %08lx projectile=%08lx node=%d bsp=%d surface=%ld material_index=%d",
		game_time_get(), (unsigned long)collision->object_index, (unsigned long)projectile_index,
		collision->node_index, collision->bsp_index, collision->surface_index, collision->material_index);
}

/* Keep scenery separate from the pickup stream. A blocked or missed
 * center ray says nothing about collision on the rest of the mesh. */
static void network_test_log_scenery(long time, char const *path)
{
	struct object_iterator objects;
	struct data_iterator players;
	struct player_datum *player;
	real_point3d eye;
	struct unit_datum const *viewer = NULL;
	long ignore = NONE;
	long count = 0;

	if (!path || !path[0])
		return;
	data_iterator_new(&players, player_data);
	while ((player = (struct player_datum *)data_iterator_next(&players)) != NULL)
	{
		if (player->local_player_index != NONE && player->unit_index != NONE)
		{
			viewer = unit_try_and_get(player->unit_index);
			if (!viewer) continue;
			unit_get_camera_position(player->unit_index, &eye);
			ignore = object_get_ultimate_parent(player->unit_index);
			break;
		}
	}
	object_iterator_new(&objects, _object_mask_scenery, 0);
	while (object_iterator_next(&objects))
	{
		struct object_datum const *object = object_get(objects.index);
		char const *hit = "untested";
		if (strcmp(tag_get_name(object->definition_index), path))
			continue;
		if (ignore != NONE && global_current_collision_user_depth < MAXIMUM_COLLISION_USER_STACK_DEPTH)
		{
			struct collision_result collision;
			boolean blocked;
			global_current_collision_users[global_current_collision_user_depth++] = _collision_user_debugging;
			blocked = collision_test_line(_collision_test_for_line_of_sight_flags, &eye,
				&object->object.bounding_sphere_center, ignore, &collision);
			--global_current_collision_user_depth;
			hit = blocked ? "occluded" : "clear";
			if (blocked && collision.type == _collision_result_object && collision.object_index == objects.index)
			{
				hit = "target";
				platform_log("network test: scenery-hit %ld %08lx point=%.5f,%.5f,%.5f normal=%.5f,%.5f,%.5f material=%d surface=%ld",
					time, (unsigned long)objects.index, collision.point.x, collision.point.y, collision.point.z,
					collision.plane.n.i, collision.plane.n.j, collision.plane.n.k, collision.material_type, collision.surface_index);
			}
			/* Probe the actual sightline independently of the bounds center.
			 * A single mesh can expose several collision materials. */
			if (viewer && fast_vector_intersects_sphere(&eye, &viewer->unit.aiming_vector,
				&object->object.bounding_sphere_center, object->object.bounding_sphere_radius))
			{
				real_point3d end;
				real reach = distance3d(&eye, &object->object.bounding_sphere_center)
					+ object->object.bounding_sphere_radius;
				point_from_line3d(&eye, &viewer->unit.aiming_vector, reach, &end);
				global_current_collision_users[global_current_collision_user_depth++] = _collision_user_debugging;
				blocked = collision_test_line(_collision_test_for_line_of_sight_flags, &eye, &end, ignore, &collision);
				--global_current_collision_user_depth;
				if (blocked && collision.type == _collision_result_object && collision.object_index == objects.index)
				{
					platform_log("network test: scenery-aim %ld %08lx point=%.5f,%.5f,%.5f normal=%.5f,%.5f,%.5f material=%d surface=%ld",
						time, (unsigned long)objects.index, collision.point.x, collision.point.y, collision.point.z,
						collision.plane.n.i, collision.plane.n.j, collision.plane.n.k, collision.material_type, collision.surface_index);
				}
			}
		}
		/* Preserve the existing position record for Spark's line reader. */
		platform_log("network test: scenery-pose %ld %08lx forward=%.5f,%.5f,%.5f up=%.5f,%.5f,%.5f scale=%.5f",
			time, (unsigned long)objects.index, object->object.forward.i, object->object.forward.j, object->object.forward.k,
			object->object.up.i, object->object.up.j, object->object.up.k, object->object.scale);
		platform_log("network test: scenery %ld %08lx %.5f %.5f %.5f ray=%s %s", time,
			(unsigned long)objects.index, (double)object->object.position.x, (double)object->object.position.y,
			(double)object->object.position.z, hit, path);
		count++;
	}
	platform_log("network test: scenery count %ld %ld %s", time, count, path);
}

static void network_test_log_items(
	void)
{
	struct object_iterator iterator;
	long time = game_time_get();
	long count = 0;

	if (network_test.mode != _network_test_join &&
		(network_test.spawns_logged_time == NONE || time < network_test.spawns_logged_time))
	{
		struct scenario *scenario = global_scenario_get();
		long index;

		network_test.spawns_logged_time = time;
		for (index = 0; index < scenario->netgame_equipment.count; index++)
		{
			struct scenario_netgame_equipment *equipment = TAG_BLOCK_GET_ELEMENT(&scenario->netgame_equipment,
				index, struct scenario_netgame_equipment);

			platform_log("network test: spawn %ld %lx %d,%d,%d,%d %d %.2f %.2f %.2f %d %s", index,
				(unsigned long)equipment->flags, equipment->game_type[0], equipment->game_type[1],
				equipment->game_type[2], equipment->game_type[3], equipment->spawn_time,
				(double)equipment->position.x, (double)equipment->position.y, (double)equipment->position.z,
				game_engine ? (int)game_engine->type : -1,
				equipment->item_collection.index != NONE ? tag_get_name(equipment->item_collection.index) : "none");
		}
	}
	object_iterator_new(&iterator, _object_mask_weapon | _object_mask_equipment | _object_mask_vehicle, 0);
	while (object_iterator_next(&iterator))
	{
		struct object_datum *object = object_get(iterator.index);
		long parent = network_test_item_holder(iterator.index);

		if (object->object.type == _object_type_vehicle && TEST_FLAG(object->object.damage_flags, _object_dead_bit))
			platform_log("network test: wreck %ld unit %08lx regions %04x %s", time, (unsigned long)iterator.index,
				(unsigned)object->object.regions_destroyed_flags, tag_get_name(object->definition_index));

		platform_log("network test: item %ld %ld %.2f %.2f %.2f %ld %d %s", time,
			(long)DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.index), (double)object->object.position.x,
			(double)object->object.position.y, (double)object->object.position.z,
			parent != NONE ? (long)DATUM_INDEX_TO_ABSOLUTE_INDEX(parent) : -1L,
			TEST_FLAG(object->object.flags, _object_at_rest_bit) ? 1 : 0, tag_get_name(object->definition_index));
		count++;
	}
	platform_log("network test: items %ld %ld", time, count);
}

/* both machines stand the last player on the first weapon lying about that
it does not carry (the same object on both: a client's own player is where
it has it, within a tolerance) */
static void network_test_pickup(
	void)
{
	struct data_iterator iterator;
	struct player_datum *player;
	struct player_datum *last = NULL;
	struct object_iterator weapons;
	long nearest_index = NONE;
	real nearest_distance = 0.0f;
	struct unit_datum *unit;

	data_iterator_new(&iterator, player_data);
	while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
		last = player;
	if (!last || last->unit_index == NONE)
		return;
	unit = unit_get(last->unit_index);
	object_iterator_new(&weapons, _object_mask_weapon, 0);
	while (object_iterator_next(&weapons))
	{
		struct object_datum *weapon = object_get(weapons.index);
		short slot;
		boolean carried = FALSE;
		real distance;

		if (weapon->object.parent_object_index != NONE ||
			!TEST_FLAG(weapon->object.flags, _object_connected_to_map_bit))
		{
			continue;
		}
		for (slot = 0; slot < MAXIMUM_WEAPONS_PER_UNIT; slot++)
		{
			long carried_index = unit->unit.weapon_object_indices[slot];

			carried |= carried_index != NONE && object_get(carried_index)->definition_index == weapon->definition_index;
		}
		if (network_test.pickup_weapon[0] && !strstr(tag_get_name(weapon->definition_index), network_test.pickup_weapon))
			continue;
		distance = (real)DATUM_INDEX_TO_ABSOLUTE_INDEX(weapons.index);
		if (!carried && (nearest_index == NONE || distance < nearest_distance))
		{
			nearest_index = weapons.index;
			nearest_distance = distance;
		}
	}
	if (nearest_index != NONE)
	{
		real_point3d position = object_get(nearest_index)->object.position;

		position.z += 0.1f;
		object_set_position(last->unit_index, &position, NULL, NULL);
		platform_log("network test: the last player stands on weapon %lx (%lx)", nearest_index,
			object_get(nearest_index)->definition_index);
	}
}

#ifdef HALO_GAME_BROWSER
/* debug.network_test_bomb: both machines stand the last player on the bomb
(the host's object: the same on both; a client's own player is where it
has it), and three seconds later in the goal its team attacks, where the
host scores it */
static void network_test_bomb(
	boolean to_goal)
{
	struct data_iterator iterator;
	struct player_datum *player;
	struct player_datum *last = NULL;
	long bomb_index = game_engine_bomb_weapon();
	real_point3d position;

	data_iterator_new(&iterator, player_data);
	while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
		last = player;
	if (!last || last->unit_index == NONE || bomb_index == NONE)
		return;
	if (to_goal)
	{
		if (!unit_has_weapon(last->unit_index, bomb_index) ||
			!game_engine_bomb_goal((last->team_index + 1) % 2, &position))
		{
			platform_log("network test: bomb: the last player has no bomb to carry");
			return;
		}
		position.z += 0.1f;
		object_set_position(last->unit_index, &position, NULL, NULL);
		platform_log("network test: bomb: the last player carries it into the goal of team %ld (weapon in hand: %s)",
			(long)((last->team_index + 1) % 2),
			unit_inventory_get_weapon(last->unit_index, unit_get(last->unit_index)->unit.current_weapon_index) == bomb_index ?
				"the bomb" : "another");
		return;
	}
	if (object_get(bomb_index)->object.parent_object_index != NONE)
	{
		platform_log("network test: bomb: someone carries it already");
		return;
	}
	/* (debug.network_test_bomb_in_goal: the host's bomb first lying in the
	goal the player's team attacks, as one thrown down there and picked up
	again: the pickup scores, while the player still holds its own weapon) */
	if (network_test.bomb_in_goal && network_test.mode == _network_test_host &&
		game_engine_bomb_goal((last->team_index + 1) % 2, &position))
	{
		game_engine_flag_reset(bomb_index, &position);
		platform_log("network test: bomb: the bomb lies in the goal of team %ld", (long)((last->team_index + 1) % 2));
	}
	position = object_get(bomb_index)->object.position;
	position.z += 0.1f;
	object_set_position(last->unit_index, &position, NULL, NULL);
	platform_log("network test: bomb: the last player stands on it (%.2f %.2f %.2f)", position.x, position.y,
		position.z);
}

/* debug.network_test_bomb_save: the host stands a living player of the
goal's team on the bomb planted there, arming */
static void network_test_bomb_save(
	void)
{
	struct data_iterator iterator;
	struct player_datum *player;
	long goal_team = game_engine_bomb_planted_goal();
	long bomb_index = game_engine_bomb_weapon();
	real_point3d position;

	if (goal_team == NONE || bomb_index == NONE)
		return;
	data_iterator_new(&iterator, player_data);
	while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
	{
		if (player->team_index != goal_team || player->unit_index == NONE)
			continue;
		position = object_get(bomb_index)->object.position;
		position.z += 0.1f;
		object_set_position(player->unit_index, &position, NULL, NULL);
		platform_log("network test: bomb: a player of team %ld stands on the planted bomb", goal_team);
		return;
	}
}
#endif

/* debug.network_test_fall: both machines lift the last player this high
over where it stands (as the bomb's test moves it: a client's own player is
where it has it), for a fall a landing's damage kills (Blood Gulch's
globals: 6 world units and more), short of falling for too long (16.5) */
#define NETWORK_TEST_FALL_HEIGHT 10.0f

static void network_test_fall(
	void)
{
	struct data_iterator iterator;
	struct player_datum *player;
	struct player_datum *last = NULL;
	real_point3d position;

	data_iterator_new(&iterator, player_data);
	while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
		last = player;
	if (!last || last->unit_index == NONE || object_get(last->unit_index)->object.parent_object_index != NONE)
		return;
	position = object_get(last->unit_index)->object.position;
	position.z += NETWORK_TEST_FALL_HEIGHT;
	object_set_position(last->unit_index, &position, NULL, NULL);
	platform_log("network test: fall: the last player lifted to (%.2f %.2f %.2f)", position.x, position.y, position.z);
}


/* debug.network_test_melee: in each interval's first second the host brings
its last player a step in front of its first; from its second to its fifth
the striking machine's player (the host's in even intervals, the joining
machine's in odd ones) faces the other and holds the melee button, as a
player does */
static void network_test_melee(
	void)
{
	long interval = MAX(TICKS_PER_SECOND * 6, (long)(network_test.melee_interval * TICKS_PER_SECOND));
	long phase = game_time_get() % interval;
	boolean host_strikes = (game_time_get() / interval) % 2 == 0;
	boolean window = phase >= 2 * TICKS_PER_SECOND && phase < 5 * TICKS_PER_SECOND;
	boolean striking = window && host_strikes == (network_test.mode == _network_test_host);
	long local_player_index = local_player_get_player_index(0);
	struct data_iterator iterator;
	struct player_datum *player;
	struct player_datum *first = NULL;
	struct player_datum *last = NULL;
	struct player_datum *target = NULL;
	static boolean logged;

	data_iterator_new(&iterator, player_data);
	while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
	{
		if (!first)
			first = player;
		last = player;
		if (iterator.datum_index != local_player_index && player->unit_index != NONE && !target)
			target = player;
	}
	if (network_test.mode == _network_test_host && phase < TICKS_PER_SECOND && first && last != first &&
		first->unit_index != NONE && last->unit_index != NONE)
	{
		struct object_datum *center = object_get(first->unit_index);
		real_point3d position = center->object.position;

		position.x += center->object.forward.i * 0.8f;
		position.y += center->object.forward.j * 0.8f;
		position.z += 0.1f;
		object_set_position(last->unit_index, &position, NULL, NULL);
	}
	/* (the struck player faces the blow too) */
	if (window && target && local_player_index != NONE && player_get(local_player_index)->unit_index != NONE)
	{
		struct object_datum *unit = object_get(player_get(local_player_index)->unit_index);
		struct object_datum *target_object = object_get(target->unit_index);
		real_vector3d direction;

		direction.i = target_object->object.bounding_sphere_center.x - unit->object.bounding_sphere_center.x;
		direction.j = target_object->object.bounding_sphere_center.y - unit->object.bounding_sphere_center.y;
		direction.k = target_object->object.bounding_sphere_center.z - unit->object.bounding_sphere_center.z;
		if (normalize3d(&direction) > 0.0f)
			player_control_set_facing(0, &direction);
		if (!striking)
		{
			logged = FALSE;
			test_input_hold_melee(FALSE);
			return;
		}
		if (!logged)
			platform_log("network test: melee: player %ld strikes player %ld",
				(long)DATUM_INDEX_TO_ABSOLUTE_INDEX(local_player_index),
				(long)(target - (struct player_datum *)xbox_pointer(player_data->data)));
		logged = TRUE;
		test_input_hold_melee(TRUE);
	}
	else
	{
		logged = FALSE;
		test_input_hold_melee(FALSE);
	}
}

/* (a probe: halo --probe) the first game found, printed as JSON on the
standard output, and the end; when given_up, that none was. With an
invite (p2p.c joins the command line's), the invite's host's game alone:
the tunnel's peers are its host only, and a game on the LAN is another */
static void network_test_probe_answer(
	boolean given_up)
{
	static char const *const engines[] = { "none", "ctf", "slayer", "oddball", "king", "race" };
	struct network_advertised_game_summary game;
	long index;
	int stage;
	boolean invited = p2p_join_progress(&stage, NULL, 0) != P2P_JOIN_NONE;

	for (index = 0; index < PROBE_MAXIMUM_GAMES; index++)
	{
		char name[2 * NUMBEROF(game.name) + 1];
		char map[2 * sizeof(game.map_name) + 1];
		char const *last;
		long character, length = 0;

		if (!network_game_client_port_advertised_game_summary(index, &game) ||
			(invited && !menu_advertised_game_from_peer(index)))
		{
			continue;
		}
		/* (printable ASCII, quotes and backslashes escaped) */
		for (character = 0; character < (long)NUMBEROF(game.name) && game.name[character]; character++)
		{
			char ascii = game.name[character] >= 0x20 && game.name[character] < 0x7F ? (char)game.name[character] : '?';

			if (ascii == '"' || ascii == '\\')
				name[length++] = '\\';
			name[length++] = ascii;
		}
		name[length] = 0;
		/* (the map's name, the last part of its path) */
		last = strrchr(game.map_name, '\\');
		last = last ? last + 1 : game.map_name;
		for (length = 0, character = 0; last[character]; character++)
		{
			char ascii = (unsigned char)last[character] >= 0x20 && (unsigned char)last[character] < 0x7F ?
				last[character] : '?';

			if (ascii == '"' || ascii == '\\')
				map[length++] = '\\';
			map[length++] = ascii;
		}
		map[length] = 0;
		printf("{\"ok\":true,\"name\":\"%s\",\"map\":\"%s\",\"gametype\":\"%s\",\"players\":%d,"
			"\"max_players\":%d,\"teams\":%s,\"in_progress\":%s,\"open\":%s,\"dedicated\":%s,"
			"\"network_version\":%u,\"kind\":%u}\n", name, map,
			game.engine_type >= 0 && game.engine_type < (short)NUMBEROF(engines) ? engines[game.engine_type] : "none",
			game.player_count, game.maximum_player_count, game.has_teams ? "true" : "false",
			game.in_progress ? "true" : "false", game.open ? "true" : "false", game.dedicated ? "true" : "false",
			(unsigned)game.version, (unsigned)game.kind);
		fflush(stdout);
		exit(0);
	}
	if (given_up)
	{
		printf("{\"ok\":false,\"error\":\"no game answered in %d seconds%s\"}\n", PROBE_SECONDS,
			invited ? " from the invite's host" : "");
		fflush(stdout);
		exit(1);
	}
}

#ifdef HALO_GAME_BROWSER
/* debug.network_test_password: the host's game's password, as Server Setup's
PASSWORD sets it (its invite link a locked one); a joining machine's, typed
as the password dialog would once its locked invite asks for it
(invite_prompt.c; a wrong one is refused, and the invite left).
debug.network_test_invite_file: the host's invite link written there once it
has one, for the joining machine's command line */
static void network_test_password(
	void)
{
	int p2p_invite_link(char *link, int size);
	void p2p_set_hosting_password(char const *password);
	int p2p_locked_invite_waiting(void);
	int p2p_locked_invite_unlock(char const *password);
	void p2p_locked_invite_cancel(void);
	char const *password = config_string("debug.network_test_password");
	char const *file = config_string("debug.network_test_invite_file");

	if (network_test.mode == _network_test_host)
	{
		char link[160];

		if (!network_test.password_set && password[0])
		{
			network_test.password_set = TRUE;
			p2p_set_hosting_password(password);
			platform_log("network test: the game has a password");
		}
		if (file[0] && !network_test.invite_written && p2p_invite_link(link, sizeof(link)))
		{
			FILE *out = fopen(file, "w");

			network_test.invite_written = TRUE;
			if (out)
			{
				fprintf(out, "%s\n", link);
				fclose(out);
			}
			platform_log("network test: invite written%s", out ? "" : " (the file could not be opened)");
		}
	}
	else if (network_test.mode == _network_test_join && password[0] && p2p_locked_invite_waiting())
	{
		boolean opened = (boolean)p2p_locked_invite_unlock(password);

		platform_log("network test: the password was %s", opened ? "taken" : "refused");
		if (!opened)
			p2p_locked_invite_cancel();
	}
}
#endif

/* The pregame widget stops asking once the map starts loading. Drive the
same client API until the host acknowledges each controller, including a
join that reaches the game before the widget's first request. */
static void network_test_join_players(
	real seconds)
{
	struct network_game_client *client;
	short state;
	short controller;
	boolean all_added = TRUE;
	boolean add_menu_players = FALSE;

#ifdef HALO_REGIONAL_EXTRACTION_PREVIEW
	/* Exercise the ordinary receipt-checked, offline Extraction lobby. Its
	 * first profile and the Start Game action still belong to the menu. */
	add_menu_players = network_test.mode == _network_test_log && network_test.local_players > 1 &&
		!config_boolean("network.online") && ui_map_list_hosting_regional_extraction();
#endif
	if ((!add_menu_players && (network_test.mode != _network_test_join || !network_test.set_up)) ||
		filesystem_check_thread_is_active())
		return;
	client = global_network_game_client_get();
	if (!client)
		return;
	state = network_game_client_get_state(client, NULL);
	if (state != 2 && state != 3)
		return;
	if (add_menu_players && (state != 2 || !network_game_client_has_local_player(client, 0)))
		return;
	for (controller = 0; controller < network_test.local_players; controller++)
	{
		if (!network_game_client_has_local_player(client, controller))
			all_added = FALSE;
	}
	network_test.player_added = all_added;
	if (all_added)
	{
		if (add_menu_players && !network_test.team_set)
			network_test.team_set = network_game_client_split_teams();
		return;
	}
	network_test.player_request_seconds += seconds;
	if (network_test.player_request_seconds < 0.5f)
		return;
	network_test.player_request_seconds = 0.0f;
	for (controller = 0; controller < network_test.local_players; controller++)
	{
		if (!network_game_client_has_local_player(client, controller))
			network_game_client_add_player(client, controller);
	}
}

static boolean network_test_host_local_players_ready(void)
{
	short controller;
	struct network_game_client *client = global_network_game_client_get();

	for (controller = 0; controller < network_test.local_players; ++controller)
		if (!network_game_client_has_local_player(client, controller))
			return FALSE;
	return TRUE;
}

/* Automated tests fail the process. A menu host must instead return
   to the front end without leaving a joinable default lobby behind. */
static void network_test_host_failed(void)
{
	if (!network_test.menu_request)
		exit(2);
	network_test.mode = _network_test_off;
	network_test.menu_request = FALSE;
	network_game_accept_remote_connections(FALSE);
	dispose_global_network_game_server();
	dispose_global_network_game_client();
	game_connection_set(_game_connection_local);
}

/* Populate the authoritative game before the split-screen widgets or
 * joining peers read it. Later rotations select again after the reset. */
static void network_test_select_game(char const *path)
{
	char variant_name[64];
	struct game_variant variant;

	if (!network_test_variant(network_test.variant_index, variant_name, sizeof(variant_name)))
	{
		platform_log("network test: no rules for game %d", network_test.variant_index + 1);
		goto failed;
	}
	if (!strcmp(variant_name, "coop"))
	{
		/* (the Map screen's co-op: menu_functions.c) */
		extern boolean ui_widget_port_cooperative_level_choose(char const *map_name, short difficulty);
		extern boolean ui_widget_port_mcc_cooperative_level_choose(char const *map_name, short difficulty);

		short difficulty = !config_boolean("network.online") && config_boolean("debug.network_test_coop_heroic") ?
			_game_difficulty_level_hard : _game_difficulty_level_normal;

		/* Exercise the same independent MCC route as its campaign menu. */
		if (!(mcc_level_name(path) ?
			ui_widget_port_mcc_cooperative_level_choose(path, difficulty) :
			ui_widget_port_cooperative_level_choose(path, difficulty)))
		{
			platform_log("network test: cannot start co-op on %s", path);
			goto failed;
		}
#ifdef HALO_GAME_BROWSER
		/* Match Server Setup and the dedicated server's co-op entries. */
		{
			extern void ui_widget_port_cooperative_settings_apply(void);
			ui_widget_port_cooperative_settings_apply();
		}
#endif
		platform_log("network test: game %d, co-op", network_test.variant_index + 1);
	}
	else
	{
		struct game_variant_options options;
		boolean has_options;

		/* ChupathingyCE 965a7792c4. Resolve before changing the
		 * map and do not silently fall back to a built-in on error. */
		if (!strncmp(variant_name, "file:", 5))
		{
#ifdef HALO_GAME_BROWSER
			if (!gametype_files_read_game(variant_name + 5, &variant, &options))
				goto failed;
			has_options = TRUE;
#else
			platform_log("network test: this build cannot load game type files");
			goto failed;
#endif
		}
		else
			has_options = game_modes_gametype_by_name(variant_name, &variant, &options);

		/* (a map the menus refuse a hosted game, one on Chupathingy
		maps' blacklist: said, and the game quit, as the menus' list
		would stay) */
		{
			extern boolean cache_files_map_host_refused(char const *map_name, char *message, long size);
			extern void map_repo_game_refresh_wait(int milliseconds);
			char refused[320];

			/* (the repository's answer in, or ten seconds given it) */
			map_repo_game_refresh_wait(10000);
			if (cache_files_map_host_refused(path, refused, sizeof(refused)))
			{
				platform_log("network test: not hosted: %s", refused);
				goto failed;
			}
		}
		if (!has_options)
			variant = *game_engine_get_variant_by_name(&variant, variant_name);
		if (variant.game_engine_index == game_engine_none)
		{
			platform_log("network test: unknown game type '%s'. Use file:<name> for saved rules.", variant_name);
			goto failed;
		}
		if (!network_game_server_change_map_name(global_network_game_server_get(), path))
		{
			platform_log("network test: server refused map %s", path);
			goto failed;
		}
		platform_log("network test: game %d, %s", network_test.variant_index + 1, variant_name);
		/* debug.network_test_score: a short game, to test the next */
		if (network_test.score_to_win > 0)
		{
			long authored = variant.universal_variant.score_to_win;
			variant.universal_variant.score_to_win = network_test.score_to_win;
			platform_log("network test: game %d score override %ld -> %ld", network_test.variant_index + 1,
				authored, (long)variant.universal_variant.score_to_win);
		}
		player_ui_set_game_variant(&variant);
		if (has_options)
			player_ui_set_game_variant_options(&options);
		network_game_server_change_game_variant(global_network_game_server_get(), &variant);
	}
	network_test.map_set = TRUE;
	return;

failed:
	network_test_host_failed();
}

/* the server and client the fast setup makes (player_ui.c), without the
lobby screen it opens first: for menus that have none */
static boolean network_test_server_without_lobby(
	void)
{
	ui_widgets_close_all();
	dispose_global_network_game_server();
	dispose_global_network_game_client();
	game_connection_set(_game_connection_local);
	game_engine_playlist_initialize();
#ifdef HALO_HALO2
	/* (Halo 2's menu's Split Screen: this machine's players alone) */
	network_game_accept_remote_connections(!network_test.request_local);
#else
	network_game_accept_remote_connections(TRUE);
#endif
	if (create_global_network_game_server() && create_global_network_game_client())
	{
		game_engine_playlist_begin();
		game_connection_set(_game_connection_network_server);
		return TRUE;
	}
	dispose_global_network_game_server();
	dispose_global_network_game_client();
	network_game_accept_remote_connections(FALSE);
	return FALSE;
}

static void network_test_setup_host(char const *map)
{
	if (tag_loaded(UI_WIDGET_DEFINITION_TAG,
		"ui\\shell\\main_menu\\multiplayer_type_select\\connected\\pregame\\connected_pregame_screen") != NONE)
	{
		player_ui_fast_setup_network_server();
#ifdef HALO_HALO2
		/* (Halo 2's menu's Split Screen: this machine's players
		alone, as the server made without the lobby) */
		if (network_test.request_local)
			network_game_accept_remote_connections(FALSE);
#endif
	}
	else if (network_test_server_without_lobby())
	{
		platform_log("network test: these menus have no lobby screen; hosted without one");
	}
	if (!global_network_game_server_get() || !global_network_game_client_get())
	{
		platform_log("network test: could not initialize the network lobby");
		network_test_host_failed();
		return;
	}
	/* Fast setup seeds Slayer. Apply the requested rules before the next
	 * network idle can answer a search or send settings to a joining peer.
	 * MCC still uses its deferred package admission in the running lobby. */
	if (!mcc_level_name(map))
		network_test_select_game(map);
	if (network_test.mode == _network_test_off)
		return;
	platform_log("network test: hosting %s", map);
	if (network_test.public_game)
		p2p_set_hosting_public(TRUE);
}

/* debug.network_test_start owns this test's start. The ordinary lobby's
automatic countdown must not start it before the configured setup time. */
static void network_test_start_host_if_ready(
	void)
{
	struct network_game_server *server = global_network_game_server_get();
	struct network_game_client *client = global_network_game_client_get();

	if (!server || network_game_server_port_start_sent(server))
		return;
	/* A local lobby can reach pregame before controller zero is added.
	 * Starting then skips the add-player branch on every later frame.
	 * Wait for the real roster even with one local player. Keep the
	 * existing single-controller LAN start and split-screen gates. */
	if (network_test.setup_seconds >= network_test.start_delay && network_test.map_set &&
		client && network_game_client_get_state(client, NULL) == 2 &&
		(!network_test.lobby_map[0] || network_test.lobby_map_set) &&
		((!network_test.local && network_test.local_players <= 1) || network_test_host_local_players_ready()))
	{
		network_test.started = TRUE;
		network_test.setup_seconds = 0.0f;
		network_game_server_pause_countdown(server, FALSE);
		network_game_client_request_immediate_start();
		platform_log("network test: starting the game");
	}
	else
	{
		network_game_server_pause_countdown(server, TRUE);
	}
}

void network_test_update(
	boolean main_menu_loaded,
	real seconds)
{
	if (!network_test.checked)
		network_test_read_settings();
	if (network_test.mode == _network_test_off)
		return;
	network_test_join_players(seconds);
#ifdef HALO_GAME_BROWSER
	network_test_password();
#endif
	/* (the host's reachability, as its menus show it, logged as it changes) */
	if (network_test.mode == _network_test_host)
	{
		int p2p_hosting_status(char *text, int size);
		static char shown[192];
		char status[192];

		if (p2p_hosting_status(status, sizeof(status)) && strcmp(status, shown))
		{
			snprintf(shown, sizeof(shown), "%s", status);
			platform_log("network test: host status: %s", status);
		}
	}
	if (network_test.mode == _network_test_download)
	{
		network_test_download(main_menu_loaded);
		return;
	}
#ifdef HALO_GAME_BROWSER
	if (network_test.mode == _network_test_fetch)
	{
		/* (the intro movie skipped first, as a button press does) */
		if (bink_playback_in_progress())
		{
			bink_playback_stop();
			return;
		}
		map_share_fetch_update(main_menu_loaded, seconds);
		return;
	}
#endif
	if (network_test.mode == _network_test_find)
	{
		if (main_menu_loaded)
		{
			char path[256], map_name[80];

			snprintf(map_name, sizeof(map_name), "%s@ce", network_test.map_name);
			platform_log("network test: find %s: %s (version %08lx)", network_test.map_name,
				map_family_find(_map_family_custom_edition, network_test.map_name, path, sizeof(path)) ? path : "no",
				cache_files_map_version(map_name));
			exit(0);
		}
		return;
	}
	if (network_test.mode == _network_test_browse)
	{
#ifdef HALO_GAME_BROWSER
		if (main_menu_loaded)
		{
			void browser_screen_open(void);
			boolean browser_screen_active(void);

			network_test.menu_seconds += seconds;
			if (!network_test.download_started && network_test.menu_seconds > 3.0f)
			{
				network_test.download_started = TRUE;
				browser_screen_open();
				platform_log("network test: browse: Online Games open");
			}
			/* (each game's ping, every 5 seconds: its name and number only) */
			else if (network_test.download_started && browser_screen_active() &&
				(long)(network_test.menu_seconds / 5.0f) != (long)((network_test.menu_seconds - seconds) / 5.0f))
			{
				static char const *const states[] = { "answered", "waiting", "offline", "none" };
				static struct browser_game games[BROWSER_MAXIMUM_GAMES];
				int count = browser_get_games(games, BROWSER_MAXIMUM_GAMES);
				int status = browser_list_status();
				int index;

				platform_log("network test: browse: list %s, %d games",
					status >= 0 && status < (int)NUMBEROF(states) ? states[status] : "?", count);
				for (index = 0; index < count; index++)
				{
					char name[BROWSER_NAME_LENGTH + 1];
					int character;

					for (character = 0; character < BROWSER_NAME_LENGTH && games[index].name[character]; character++)
						name[character] = games[index].name[character] < 127 ? (char)games[index].name[character] : '?';
					name[character] = 0;
					/* (the invite's first digits, as the host's own log shows them) */
					platform_log("network test: browse: %s (%.8s...) ping %s%d (%s%s)", name, games[index].invite,
						games[index].ping_estimated ? "~" : "", games[index].ping, games[index].direct ? "direct" : "list",
						games[index].locked ? ", password" : "");
				}
				{
					boolean browser_screen_debug_game(long index, char *text, long size);
					void browser_screen_debug_join(long index);
					char line[384];

					/* (as the screen shows each: its map's name and tag, and
					what stops a join) */
					for (index = 0; browser_screen_debug_game(index, line, sizeof(line)); index++)
						platform_log("network test: browse: game %d: %s", index, line);
					if (network_test.browse_join && !network_test.browse_joined && index > 0)
					{
						network_test.browse_joined = TRUE;
						platform_log("network test: browse: joining game 0");
						browser_screen_debug_join(0);
					}
				}
			}
		}
#endif
		return;
	}
	if (network_test.mode == _network_test_offer)
	{
		/* (once, a few seconds after the main menu is up) */
#ifdef HALO_GAME_BROWSER
		if (main_menu_loaded && !network_test.download_started)
		{
			network_test.menu_seconds += seconds;
			if (network_test.menu_seconds > 3.0f)
			{
				void browser_screen_map_missing(char const *file, unsigned long version);
				boolean browser_screen_open_map_offer(void);

				network_test.download_started = TRUE;
				browser_screen_map_missing(network_test.map_name, network_test.download_version);
				platform_log("network test: offer %s: %s", network_test.map_name,
					browser_screen_open_map_offer() ? "shown" : "not shown");
			}
		}
#endif
		return;
	}

	/* debug.network_test_chat: each client's player types "gg ez" on the
	text chat's on-screen keyboard 32 seconds on, as a controller does, and
	sends it to the team (each frame, not each second, as the rest) */
	if (network_test.chat_time > 0.0f && network_test.mode != _network_test_host && game_in_progress() &&
		!main_menu_loaded &&
		game_time_get() >= (long)(network_test.chat_time * TICKS_PER_SECOND) + 32 * TICKS_PER_SECOND)
	{
		network_test_keyboard_line(game_time_get() - (long)(network_test.chat_time * TICKS_PER_SECOND) -
			32 * TICKS_PER_SECOND);
	}
	/* the game running: report (from the start of each game, or a revert to
	a checkpoint: the time starts over, and the cues with it) */
	if (game_engine_running() && !main_menu_loaded)
		network_test.played = TRUE;
	if (game_in_progress() && game_time_get() < network_test.logged_time)
	{
		network_test.logged_time = 0;
		network_test.cues_start = NONE;
		network_test.next_cue = 0;
	}
	if (game_in_progress() && !main_menu_loaded)
		network_test_log_actors();
	if (game_in_progress() && !main_menu_loaded)
		network_test_run_cues();
#ifdef NETWORK_TEST_DIRECT
	/* The vault is shorter than the once-per-second fixture sample. */
	if (network_test.boarding_leave && network_test.vehicle_time < 0.0f && game_in_progress() &&
		!main_menu_loaded && network_test_boarding_offer(FALSE) && network_coop_active() &&
		game_connection() == _game_connection_network_client)
	{
		long index = local_player_get_player_index(0);
		long unit = index == NONE ? NONE : player_get(index)->unit_index;
		if (unit != NONE && vehicle_hijack_unit_held(unit))
		{
			network_test.boarding_leave = FALSE;
			platform_log("network test: FHJ1 leave during vault %ld unit %08lx", game_time_get(), unit);
			network_game_client_local_player_quit(0);
		}
	}
#endif
	/* (this fork) */
	if (network_test.aim && game_in_progress() && !main_menu_loaded)
	{
		if (network_test.aim_ai_tick > 0 && game_time_get() < network_test.aim_ai_tick)
			test_input_hold_fire(FALSE);
		else
			network_test_aim();
	}
	if (network_test.watch && game_in_progress() && !main_menu_loaded)
		network_test_watch();
	if (network_test.cheat[0] && game_in_progress() && !main_menu_loaded)
		network_test_cheat();
#ifdef HALO_GAME_BROWSER
	/* (each frame: the planted bomb arms for a second) */
	if (network_test.bomb_save && network_test.mode == _network_test_host && game_in_progress() && !main_menu_loaded)
		network_test_bomb_save();
#endif
	if (network_test.melee_interval > 0.0f && game_in_progress() && !main_menu_loaded)
		network_test_melee(); HALO2(if (game_in_progress() && !main_menu_loaded) { void h3_hitreg_test_update(boolean host); /* port (HALO_NETWORK_TEST_DUEL: player 0 shoots player 1, halo3/h3_hitreg.c) */ h3_hitreg_test_update(network_test.mode == _network_test_host || network_test.mode == _network_test_watch); })
	/* Sample the first frame of each native second. A slow first render must
	   not leave every later sample permanently offset from the other peer. */
	if (game_in_progress() && !main_menu_loaded &&
		game_time_get() / TICKS_PER_SECOND > network_test.logged_time / TICKS_PER_SECOND)
	{
		boolean log_items = network_test.items_interval > 0.0f &&
			game_time_get() % MAX(1, (long)(network_test.items_interval * TICKS_PER_SECOND)) < TICKS_PER_SECOND;
		network_test.logged_time = game_time_get();
		network_test_log_players(log_items);
		if (network_test.logged_time % (5 * TICKS_PER_SECOND) < TICKS_PER_SECOND &&
			global_scenario_try_and_get() && scenario_uses_regional_gameplay(global_scenario_get()))
		{
			mcc_cache_log_bsp_pressure(network_test.logged_time);
			network_test_log_collision_pressure(network_test.logged_time, &collideable_object_cluster_partition);
			network_test_log_collision_pressure(network_test.logged_time, &noncollideable_object_cluster_partition);
		}
		if (network_test.shoot_interval > 0.0f &&
			game_time_get() % MAX(1, (long)(network_test.shoot_interval * TICKS_PER_SECOND)) < TICKS_PER_SECOND)
		{
			network_test_shoot();
		}
		/* (the host brings the players near a second before they shoot;
		not the last while the vehicle test has it) */
		if (network_test.mode == _network_test_host && network_test.shoot_interval > 0.0f &&
			(game_time_get() + TICKS_PER_SECOND) % MAX(1, (long)(network_test.shoot_interval * TICKS_PER_SECOND)) <
				TICKS_PER_SECOND)
		{
			long vehicle_time = (long)(network_test.vehicle_time * TICKS_PER_SECOND);

			network_test_gather(network_test.vehicle_time > 0.0f && game_time_get() >= vehicle_time - 2 * TICKS_PER_SECOND);
		}
		if (log_items)
		{
			network_test_log_items();
			network_test_log_scenery(game_time_get(), config_string("debug.network_test_scenery"));
		}
		if (network_test.pickup_time > 0.0f)
		{
			long pickup_time = (long)(network_test.pickup_time * TICKS_PER_SECOND);
			long every = (long)(network_test.pickup_every * TICKS_PER_SECOND);

			/* (debug.network_test_pickup_every: the last of the pickups so far) */
			if (every > 0 && game_time_get() > pickup_time)
				pickup_time += (game_time_get() - pickup_time) / every * every;

			/* (two weapons first: picking up a third swaps) */
			if (network_test.mode == _network_test_host && game_time_get() >= pickup_time - 3 * TICKS_PER_SECOND &&
				game_time_get() - (pickup_time - 3 * TICKS_PER_SECOND) < TICKS_PER_SECOND)
			{
				network_test_second_weapon();
			}

			if (game_time_get() >= pickup_time && game_time_get() - pickup_time < TICKS_PER_SECOND)
			{
				network_test_pickup();
			}
			/* (standing there for four seconds, the button held from a second
			on) */
			if (network_test.mode == _network_test_join)
			{
				boolean hold = game_time_get() >= pickup_time &&
					game_time_get() < pickup_time + 4 * TICKS_PER_SECOND;

				test_input_hold_action(hold);
			}
		}
#ifdef HALO_GAME_BROWSER
		/* (the teams' scores in a Bomb game, as each machine has them) */
		if (game_engine_bomb_round() > 0)
		{
			long bomb_index = game_engine_bomb_weapon();
			long carrier = NONE;
			struct data_iterator iterator;
			struct player_datum *player;

			data_iterator_new(&iterator, player_data);
			while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
			{
				if (bomb_index != NONE && player->unit_index != NONE && unit_has_weapon(player->unit_index, bomb_index))
					carrier = DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index);
			}
			platform_log("network test: bomb: tick %ld red %ld blue %ld round %ld carrier %ld", game_time_get(),
				game_engine_bomb_team_score(0), game_engine_bomb_team_score(1), game_engine_bomb_round(), carrier);
		}
		/* (debug.network_test_shots: a joining machine's player holds the
		trigger a second in every three, so that its own rounds are fired as
		often as the others') */
		if (network_test.shots && network_test.mode == _network_test_join)
			test_input_hold_fire(game_time_get() % (3 * TICKS_PER_SECOND) < TICKS_PER_SECOND);
		/* (debug.network_test_bomb_throw: the joining machine's player, the
		last, holds the trigger through each interval's first four seconds:
		the bomb it stands on is picked up with the trigger down, thrown
		down, picked up again) */
		if (network_test.bomb_throw && network_test.bomb_interval > 0.0f && network_test.mode == _network_test_join)
		{
			long interval = MAX(TICKS_PER_SECOND * 5, (long)(network_test.bomb_interval * TICKS_PER_SECOND));
			long phase = game_time_get() % interval;
			boolean hold = game_time_get() >= interval && phase < 4 * TICKS_PER_SECOND;

			test_input_hold_fire(hold);
			if (hold)
				platform_log("network test: bomb: the last player holds the trigger");
		}
		if (network_test.bomb_interval > 0.0f && game_engine_bomb_round() > 0)
		{
			long interval = MAX(TICKS_PER_SECOND * 5, (long)(network_test.bomb_interval * TICKS_PER_SECOND));
			long phase = game_time_get() % interval;

			if (game_time_get() >= interval && phase < TICKS_PER_SECOND)
				network_test_bomb(FALSE);
			if (!network_test.bomb_keep && game_time_get() >= interval && phase >= 3 * TICKS_PER_SECOND &&
				phase < 4 * TICKS_PER_SECOND)
			{
				network_test_bomb(TRUE);
			}
		}
#endif
		if (network_test.fall_interval > 0.0f)
		{
			long interval = MAX(TICKS_PER_SECOND * 5, (long)(network_test.fall_interval * TICKS_PER_SECOND));

			if (game_time_get() >= interval && game_time_get() % interval < TICKS_PER_SECOND)
				network_test_fall();
		}
		/* debug.network_test_chat: each machine's player says a line to
		everyone that many seconds in, one to the team two seconds on, and
		one to the vehicle two more on, the host having seated the last two
		players in one vehicle (the others in none) three seconds before;
		then the host mutes the last player for a minute (a client's /mute
		of the host refused), each says a line to everyone (the last
		player's going no further than the host), the host unmutes it, and
		each says another; then each says a line with a link (refused, as
		network.text_chat "on" refuses links), the host turns the text chat
		off (network.text_chat "off"), and each says a line (refused); then
		the host mutes the last player for everyone, as its scoreboard does,
		and each says a line, and the last player's machine mutes the host's
		for itself, as a client's scoreboard does, and each says another */
		if (network_test.chat_time > 0.0f)
		{
			long chat_time = (long)(network_test.chat_time * TICKS_PER_SECOND);
			char const *machine = network_test.mode == _network_test_host ? "the host" : "a client";
			char text[64];

			if (game_time_get() < chat_time - 3 * TICKS_PER_SECOND)
				network_test.chat_lines_said = 0;
			if (network_test.mode == _network_test_host && network_test.chat_lines_said == 0 &&
				game_time_get() >= chat_time - 3 * TICKS_PER_SECOND)
			{
				network_test_seat_together();
				network_test.chat_lines_said = -1;
			}
			if (network_test.chat_lines_said <= 0 && game_time_get() >= chat_time)
			{
				/* (long enough to wrap in the chat's column) */
				snprintf(text, sizeof(text), "hello everyone from %s, long enough to wrap the column", machine);
				network_chat_say(_chat_channel_everyone, text);
				network_test.chat_lines_said = 1;
			}
			if (network_test.chat_lines_said == 1 && game_time_get() >= chat_time + 2 * TICKS_PER_SECOND)
			{
				snprintf(text, sizeof(text), "hello team from %s", machine);
				network_chat_say(_chat_channel_team, text);
				network_test.chat_lines_said++;
			}
			if (network_test.chat_lines_said == 2 && game_time_get() >= chat_time + 4 * TICKS_PER_SECOND)
			{
				snprintf(text, sizeof(text), "hello vehicle from %s", machine);
				network_chat_say(_chat_channel_vehicle, text);
				network_test.chat_lines_said++;
			}
			if (network_test.chat_lines_said == 3 && game_time_get() >= chat_time + 6 * TICKS_PER_SECOND)
			{
				char name[16];

				network_test_last_player_name(name, sizeof(name));
				if (network_test.mode == _network_test_host)
					snprintf(text, sizeof(text), "/mute %s 1", name);
				else
					snprintf(text, sizeof(text), "/mute host");
				network_chat_say(_chat_channel_everyone, text);
				network_test.chat_lines_said++;
			}
			if (network_test.chat_lines_said == 4 && game_time_get() >= chat_time + 8 * TICKS_PER_SECOND)
			{
				snprintf(text, sizeof(text), "while muted from %s", machine);
				network_chat_say(_chat_channel_everyone, text);
				network_test.chat_lines_said++;
			}
			if (network_test.chat_lines_said == 5 && game_time_get() >= chat_time + 10 * TICKS_PER_SECOND)
			{
				char name[16];

				network_test_last_player_name(name, sizeof(name));
				if (network_test.mode == _network_test_host)
				{
					snprintf(text, sizeof(text), "/unmute %s", name);
					network_chat_say(_chat_channel_everyone, text);
				}
				network_test.chat_lines_said++;
			}
			if (network_test.chat_lines_said == 6 && game_time_get() >= chat_time + 12 * TICKS_PER_SECOND)
			{
				snprintf(text, sizeof(text), "after unmute from %s", machine);
				network_chat_say(_chat_channel_everyone, text);
				network_test.chat_lines_said++;
			}
			if (network_test.chat_lines_said == 7 && game_time_get() >= chat_time + 14 * TICKS_PER_SECOND)
			{
				/* (a client's sent past its own check, for the host to refuse) */
				snprintf(text, sizeof(text), "join us at discord(dot)gg/halo from %s", machine);
				if (network_test.mode == _network_test_host)
					network_chat_say(_chat_channel_everyone, text);
				else
					network_chat_say_unchecked(_chat_channel_everyone, text);
				network_test.chat_lines_said++;
			}
			if (network_test.chat_lines_said == 8 && game_time_get() >= chat_time + 16 * TICKS_PER_SECOND)
			{
				if (network_test.mode == _network_test_host && !config_write("network.text_chat", "off"))
					platform_log("network test: could not turn the text chat off");
				network_test.chat_lines_said++;
			}
			if (network_test.chat_lines_said == 9 && game_time_get() >= chat_time + 18 * TICKS_PER_SECOND)
			{
				snprintf(text, sizeof(text), "with the chat off from %s", machine);
				if (network_test.mode == _network_test_host)
					network_chat_say(_chat_channel_everyone, text);
				else
					network_chat_say_unchecked(_chat_channel_everyone, text);
				network_test.chat_lines_said++;
			}
			/* (and on again: config.toml is the executable's folder's, which
			every test of it shares) */
			if (network_test.chat_lines_said == 10 && game_time_get() >= chat_time + 20 * TICKS_PER_SECOND)
			{
				if (network_test.mode == _network_test_host && !config_write("network.text_chat", "on"))
					platform_log("network test: could not turn the text chat on");
				network_test.chat_lines_said++;
			}
			/* (the scoreboard's mutes: the host's of the last player for
			everyone, their lines and voice, then the last player's machine's
			own mute of the host's machine, here alone) */
			if (network_test.chat_lines_said == 11 && game_time_get() >= chat_time + 22 * TICKS_PER_SECOND)
			{
				if (network_test.mode == _network_test_host)
					network_chat_host_mute(network_test_last_player_index(), TRUE);
				network_test.chat_lines_said++;
			}
			if (network_test.chat_lines_said == 12 && game_time_get() >= chat_time + 24 * TICKS_PER_SECOND)
			{
				snprintf(text, sizeof(text), "after the scoreboard mute from %s", machine);
				network_chat_say(_chat_channel_everyone, text);
				network_test.chat_lines_said++;
			}
			if (network_test.chat_lines_said == 13 && game_time_get() >= chat_time + 28 * TICKS_PER_SECOND)
			{
				if (network_test.mode == _network_test_host)
					network_chat_host_mute(network_test_last_player_index(), FALSE);
				else if (network_test_last_player_local())
					network_voice_mute_machine(network_test_first_player_machine(), TRUE);
				network_test.chat_lines_said++;
			}
			if (network_test.chat_lines_said == 14 && game_time_get() >= chat_time + 30 * TICKS_PER_SECOND)
			{
				snprintf(text, sizeof(text), "after the local mute from %s", machine);
				network_chat_say(_chat_channel_everyone, text);
				network_test.chat_lines_said++;
			}
		}
#ifdef NETWORK_TEST_DIRECT
		if (network_test.vehicle_time < 0.0f && network_test.vehicle_time >= -600.0f)
			network_test_hostile_driver((game_time_get() / TICKS_PER_SECOND - (long)-network_test.vehicle_time) * TICKS_PER_SECOND);
#endif
		if (network_test.mode == _network_test_host && network_test.vehicle_time > 0.0f)
		{
			long enter_time = (long)(network_test.vehicle_time * TICKS_PER_SECOND);

			if (game_time_get() >= enter_time && game_time_get() - enter_time < TICKS_PER_SECOND)
				network_test_vehicle(TRUE);
			if (game_time_get() >= enter_time + 15 * TICKS_PER_SECOND &&
				game_time_get() - enter_time - 15 * TICKS_PER_SECOND < TICKS_PER_SECOND)
			{
				network_test_vehicle(FALSE);
			}
		}
		/* ... and 20 seconds on, the last player getting in as a player does:
		at the entrance, the button held for three seconds */
		if (network_test.vehicle_time > 0.0f)
		{
			long approach_time = (long)(network_test.vehicle_time * TICKS_PER_SECOND) + 20 * TICKS_PER_SECOND;

			if (game_time_get() >= approach_time && game_time_get() - approach_time < TICKS_PER_SECOND)
				network_test_vehicle_approach();
			if (network_test.mode == _network_test_join && network_test.pickup_time <= 0.0f)
			{
				test_input_hold_action(game_time_get() >= approach_time + TICKS_PER_SECOND &&
					game_time_get() < approach_time + 4 * TICKS_PER_SECOND);
			}
		}
		/* debug.network_test_pause: the first player's pause menu opened
		that many seconds in, as START opens it (to see it) */
		if (network_test.pause_time > 0.0f && !network_test.paused &&
			game_time_get() >= (long)(network_test.pause_time * TICKS_PER_SECOND))
		{
			network_test.paused = TRUE;
			platform_log("network test: the pause menu opens");
			ui_widget_load_by_name_or_tag(network_test.local_players > 1 ?
				"ui\\shell\\multiplayer_game\\pause_game\\2p_pause_game" :
				"ui\\shell\\multiplayer_game\\pause_game\\1p_pause_game", NONE, NULL, 0, NONE, NONE, NONE);
		}
#ifdef HALO_GAME_BROWSER
		/* debug.network_test_moderate: the host's Moderation action on its
		first other player, as the pause menu's MODERATION takes it */
		if (network_test.mode == _network_test_host && network_test.moderate[0] && !network_test.moderated &&
			game_time_get() >= (long)(network_test.moderate_time * TICKS_PER_SECOND))
		{
			extern boolean moderation_screen_test_act(char const *action, char *status, long status_size);
			char status[128];

			network_test.moderated = TRUE;
			if (moderation_screen_test_act(network_test.moderate, status, sizeof(status)))
				platform_log("network test: moderation %s: %s", network_test.moderate, status);
			else
				platform_log("network test: moderation %s: not taken", network_test.moderate);
		}
#endif
		/* debug.network_test_team_change: every so often a player of each
		machine asks to change teams, as the pause menu's CHANGE TEAMS does
		(team_change.c); the joining machine's half an interval later */
		if (network_test.team_change_interval > 0.0f && game_engine_can_score())
		{
			static long asked_period = 0;
			long interval = MAX(1, (long)(network_test.team_change_interval * TICKS_PER_SECOND));
			long offset = network_test.mode == _network_test_join ? interval / 2 : 0;
			long period = MAX(0, game_time_get() - offset) / interval;

			if (period < asked_period)
				asked_period = period;
			if (period > asked_period)
			{
				asked_period = period;
				extern boolean team_change_ask(short local_player_index);

				/* (split screen: each player in turn) */
				platform_log("network test: player %d asks to change teams",
					(int)(period % network_test.local_players) + 1);
				team_change_ask((short)(period % network_test.local_players));
			}
		}
		/* debug.network_test_kill: the host kills the last player every so
		often, to test deaths and respawns reaching the clients */
		if (network_test.mode == _network_test_host && network_test.kill_interval > 0.0f &&
			game_time_get() % MAX(1, (long)(network_test.kill_interval * TICKS_PER_SECOND)) < TICKS_PER_SECOND)
		{
			struct data_iterator iterator;
			struct player_datum *player;
			struct player_datum *last = NULL;

			struct player_datum *first = NULL;
			long first_index = NONE;

			data_iterator_new(&iterator, player_data);
			while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
			{
				if (!first)
				{
					first = player;
					first_index = iterator.datum_index;
				}
				last = player;
			}
			if (last && last != first && last->unit_index != NONE && first->unit_index != NONE)
			{
				/* killed by the first player: a kill that scores */
				platform_log("network test: the first player kills the last");
				damage_kill_object_for_player(last->unit_index, first_index);
				/* and picks up a weapon lying about, and two grenades of each kind */
				{
					struct object_iterator objects;
					struct unit_datum *unit = unit_get(first->unit_index);
					long held_index = unit->unit.weapon_object_indices[0];
					long held_definition_index = held_index != NONE ? weapon_get(held_index)->definition_index : NONE;

					object_iterator_new(&objects, _object_mask_weapon, 0);
					while (object_iterator_next(&objects))
					{
						struct weapon_datum *weapon = weapon_get(objects.index);

						if (weapon->object.parent_object_index == NONE &&
							weapon->definition_index != held_definition_index)
						{
							if (unit_add_weapon_to_inventory(first->unit_index, objects.index, TRUE))
								platform_log("network test: the first player picks up a weapon");
							break;
						}
					}
					unit->unit.grenade_counts[0] = 2;
					unit->unit.grenade_counts[1] = 2;
				}
			}
		}
	}

	/* the next game of the list: once the scores have been shown a while,
	the host's button (the bots may press it first) */
	if (network_test.mode == _network_test_host && network_test.started && game_engine_running() &&
		!main_menu_loaded && !game_engine_can_score())
	{
		network_test.game_over = TRUE;
		if (game_engine_showing_postgame() && global_network_game_server_get())
		{
			network_test.postgame_seconds += seconds;
			if (network_test.postgame_seconds >= 3.0f && network_test_variant(network_test.variant_index + 1, NULL, 0))
			{
				network_test.postgame_seconds = 0.0f;
				network_game_server_reset_to_pregame(global_network_game_server_get());
			}
		}
	}
	/* Co-op has no multiplayer scoreboard. Remember an actual running
	 * co-op round so its normal lobby return advances the same variant list. */
	if ((network_test.mode == _network_test_host || network_test.mode == _network_test_join) &&
		!main_menu_loaded && network_coop_active())
		network_test.game_over = TRUE;
	/* (a joining machine's player: the other team again in the next game's
	lobby, whose variant may have teams where the last had none) */
	if (network_test.mode == _network_test_join && network_test.team_set && game_engine_running() &&
		!main_menu_loaded && !game_engine_can_score())
	{
		network_test.game_over = TRUE;
	}
	if (network_test.mode == _network_test_join && network_test.game_over && main_menu_loaded)
	{
		network_test.game_over = FALSE;
		network_test.team_set = FALSE;
		network_test.joined_seconds = 0.0f;
	}
	/* ... back in the lobby, set up as the first was */
	if (network_test.mode == _network_test_host && network_test.game_over && main_menu_loaded)
	{
		network_test.game_over = FALSE;
		network_test.postgame_seconds = 0.0f;
		if (network_test_variant(network_test.variant_index + 1, NULL, 0))
		{
			network_test.variant_index++;
			/* (the list's next map; its last for the games past them) */
			if (network_test.map_entry + 1 < network_test.map_count)
				network_test.map_entry++;
			network_test.started = FALSE;
			network_test.played = FALSE; /* Retry the next lobby too (ChupathingyCE 35f118ec3f). */
			network_test.map_set = FALSE;
			network_test.setup_seconds = 0.0f;
			network_test.menu_seconds = 0.0f;
			/* (as picking the next game's map does: the scores' map choice
			holds the countdown) */
			if (global_network_game_server_get())
				network_game_server_pause_countdown(global_network_game_server_get(), TRUE);
			/* a join that arrived as the last game ended would refuse every
			later one, the server holding it behind the queued player */
			network_game_server_port_clear_queued_players(global_network_game_server_get());
			platform_log("network test: the next game");
		}
	}

	/* The real menu waits for profile enumeration before accepting input.
	Starting a lobby sooner can block its join on the profile mutex. */
	if (!main_menu_loaded || filesystem_check_thread_is_active())
		return;
	/* the intro movie skipped first, as a button press does: the movie
	holds the texture cache's spare memory, which starting the map
	takes too (texture_cache_steal_memory's assertion) */
	if (bink_playback_in_progress())
	{
		bink_playback_stop();
		network_test.menu_seconds = 0.0f;
		platform_log("network test: skipped the movie");
		return;
	}
	network_test.menu_seconds += seconds;
	/* (the main menu settling first) */
	if (network_test.menu_seconds < 2.0f)
		return;

	switch (network_test.mode)
	{
	case _network_test_browse:
	{
		struct p2p_listing listed[8], games[8];
		int listed_count, count = 0, pass, index;

		if (!network_test.browsing)
		{
			network_test.browsing = TRUE;
			p2p_lobby_browse(TRUE);
			platform_log("network test: browsing the public games");
		}
		/* (listings arriving meanwhile from every broker) */
		network_test.browse_seconds += seconds;
		listed_count = p2p_lobby_games(listed, NUMBEROF(listed));
		if (!listed_count || network_test.browse_seconds < 5.0f)
			break;
		/* those that can be joined (no password, not failed): the list has
		the most players first; co-op, the game with no game engine, last */
		for (pass = 0; pass < 2; pass++)
		{
			for (index = 0; index < listed_count; index++)
			{
				if (listed[index].invite[0] && !listed[index].failed && !listed[index].engine_type == pass)
					games[count++] = listed[index];
			}
		}
		if (!network_test.browse_listed)
		{
			network_test.browse_listed = TRUE;
			for (index = 0; index < listed_count; index++)
			{
				platform_log("network test: listed %s's game (%s, %s) %d/%d players%s%s", listed[index].name,
					listed[index].map, listed[index].gametype, listed[index].player_count,
					listed[index].maximum_player_count, listed[index].engine_type ? "" : ", co-op",
					listed[index].invite[0] ? "" : ", locked");
			}
		}
		if (count > 0 && p2p_join_listing(&games[0]))
		{
			p2p_lobby_browse(FALSE);
			platform_log("network test: joining %s's game (%s) from the server browser", games[0].name, games[0].map);
			network_test.mode = _network_test_join;
		}
		break;
	}
	case _network_test_host:
		/* Deferred MCC validation can restore the lobby's stock map. Do
		 * not benchmark that fallback as the requested game. A separate
		 * lobby-map test intentionally exercises rejection and recovery. */
		if (network_test.map_set && !network_test.played && !network_test.lobby_map[0])
		{
			char refused[64], reason[320];
			if (mcc_ui_network_map_refused(refused, sizeof(refused), reason, sizeof(reason)))
			{
				platform_log("network test: not hosted: %s: %s", refused, reason);
				exit(2);
			}
		}
		if (network_test.set_up && !network_test.local && !network_test.invite_logged)
		{
			char invite[256];

			if (p2p_invite_link(invite, sizeof(invite)))
			{
				network_test.invite_logged = TRUE;
				platform_log("network test: invite %s", invite);
			}
		}
		if (!network_test.set_up)
		{
			char map[128];

			network_test.set_up = TRUE;
			network_test.map_entry = 0;
			/* (a rotation with no map installed here isn't started) */
			if (!network_test_playable_map(map, sizeof(map)))
			{
				platform_log("network test: not hosted: none of the maps %.*s is installed here", (int)strcspn(network_test.map_list, ":"), network_test.map_list);
				network_test_host_failed();
				return;
			}
			main_set_multiplayer_map_name(map);
			if (network_test.local)
			{
				/* as Multiplayer > Split Screen does (split_screen_game_initialize) */
				ui_widgets_close_all();
				dispose_global_network_game_server();
				dispose_global_network_game_client();
				network_game_accept_remote_connections(FALSE);
				game_engine_playlist_initialize();
				if (create_global_network_game_server())
				{
					game_engine_playlist_begin();
					game_connection_set(_game_connection_network_server);
				}
				if (!global_network_game_server_get() ||
					(!global_network_game_client_get() && !create_global_network_game_client()))
				{
					platform_log("network test: could not initialize the local lobby");
					exit(2);
				}
				network_test_select_game(map);
				ui_widget_load_by_name_or_tag(
					"ui\\shell\\main_menu\\multiplayer_type_select\\split_screen\\pregame\\splitscreen_pregame_wrapper_normal",
					NONE, NULL, NONE, NONE, NONE, NONE);
				platform_log("network test: a local game on %s", map);
			}
			else
				network_test_setup_host(map);
			network_test_start_host_if_ready();
		}
		else if (!network_test.started)
		{
			network_test.setup_seconds += seconds;
			/* Initial MCC admission and later rotations use the running lobby. */
			if (!network_test.map_set && (network_test.menu_request || network_test.setup_seconds >= 1.0f) && global_network_game_server_get())
			{
				char path[128];

				/* (a level of its own path, else a multiplayer map's name;
				one not installed here skipped) */
				if (!network_test_playable_map(path, sizeof(path)))
				{
					platform_log("network test: not hosted: none of the maps %.*s is installed here", (int)strcspn(network_test.map_list, ":"), network_test.map_list);
					network_test_host_failed();
					return;
				}
				network_test_select_game(path);
				if (network_test.mode == _network_test_off)
					return;
			}
			if (!network_test.player_added && (network_test.menu_request ? network_test.map_set : network_test.setup_seconds >= 2.0f) && global_network_game_client_get())
			{
#ifdef _WIN64
				if ((network_test.local || !config_boolean("network.online")) && network_test_use_saved_profile())
				{
					network_test_select_profile("host");
					if (config_boolean("debug.network_test_coop_continue") && !config_boolean("network.online"))
					{
						if (!network_test_continue_host(global_network_game_server_get()))
						{
							platform_log("network test: host has no readable co-op checkpoint for the selected mission");
							exit(2);
						}
					}
				}
#endif
				network_test_set_name();
				network_test.player_added = network_game_client_add_player(global_network_game_client_get(), 0);
				if (network_test.player_added)
					network_test.local_players_added = 1;
			}
			/* (split screen: the other controllers' players, a second on in
			turn, as pressing A on each does) */
			if (network_test.player_added && network_test.local_players_added < network_test.local_players &&
				network_test.setup_seconds >= 2.0f + network_test.local_players_added &&
				global_network_game_client_get() &&
				network_game_client_add_player(global_network_game_client_get(), network_test.local_players_added))
			{
				platform_log("network test: split screen player %d added", network_test.local_players_added + 1);
				network_test.local_players_added++;
			}
			/* (a split screen: its players on both teams, for a team game) */
			if (network_test.local_players > 1 && network_test.local_players_added == network_test.local_players &&
				network_test.setup_seconds >= network_test.start_delay - 1.0f && !network_test.team_set &&
				network_test_host_local_players_ready())
			{
				network_test.team_set = network_game_client_split_teams();
			}
			/* (debug.network_test_lobby_map: the host's second map, picked once
			another machine is in the lobby; the start waits its delay again) */
			if (network_test.map_set && network_test.lobby_map[0] && !network_test.lobby_map_set &&
				global_network_game_server_get() &&
				network_game_server_machine_count(global_network_game_server_get()) >= 2 &&
				(network_test.lobby_seconds += seconds) >= 10.0f)
			{
				network_test.lobby_map_set = TRUE;
				main_set_multiplayer_map_name(network_test.lobby_map);
				network_game_server_change_map_name(global_network_game_server_get(), network_test.lobby_map);
				platform_log("network test: the lobby's map changed to %s", network_test.lobby_map);
				network_test.setup_seconds = 0.0f;
			}
			network_test_start_host_if_ready();
		}
		/* (a start the lobby held, as a Bomb game's does while a machine's
		Delta handshake is under way, is asked again, as a player would
		press it again) */
		else if (!network_test.played && global_network_game_server_get())
		{
			network_test.setup_seconds += seconds;
			if (network_test.setup_seconds >= 5.0f)
			{
				extern boolean server_needs_more_teams(struct network_game_server *server);
				network_test.setup_seconds = 0.0f;
				if (server_needs_more_teams(global_network_game_server_get()) && network_game_client_set_team(NONE))
					platform_log("network test: host changed team to fill the empty side");
				network_game_client_request_immediate_start();
				platform_log("network test: starting the game again");
			}
		}
		break;
	case _network_test_probe:
		if (!network_test.set_up)
		{
			network_test.set_up = TRUE;
			dispose_global_network_game_client();
			dispose_global_network_game_server();
			if (create_global_network_game_client())
				game_connection_set(_game_connection_network_client);
		}
		else
		{
			network_test.probe_seconds += seconds;
			network_test_probe_answer(network_test.probe_seconds >= PROBE_SECONDS);
		}
		break;
	case _network_test_join:
		if (!network_test.set_up)
		{
			network_test.set_up = TRUE;
			dispose_global_network_game_client();
			dispose_global_network_game_server();
#ifdef _WIN64
			if (network_test_use_saved_profile() && !config_boolean("network.online") &&
				!strcmp(config_string("debug.network_test"), "join") &&
				!strncmp(config_string("network.address"), "127.", 4) &&
				!strncmp(config_string("network.broadcast"), "127.", 4))
				network_test_select_profile("guest");
#endif
			network_test_set_name();
			if (create_global_network_game_client())
			{
				game_connection_set(_game_connection_network_client);
				/* (the player joined to multiplayer first, as a player picking
				their profile: the pregame screen then asks for them every
				frame until they are in the settings) */
				{
					short controller;

					for (controller = 0; controller < network_test.local_players; controller++)
						player_ui_local_player_joined_multiplayer_game(controller);
				}
#ifdef NETWORK_TEST_DIRECT
				if (network_test.direct.ipv4)
				{
					menu_network_test_direct_join(&network_test.direct, TRUE);
					platform_log("network test: searching for direct target");
					break;
				}
#endif
				platform_log("network test: searching for games");
			}
#ifdef NETWORK_TEST_DIRECT
			else if (network_test.direct.ipv4)
			{
				platform_log("network test: direct client creation failed");
				exit(1);
			}
#endif
		}
#ifdef NETWORK_TEST_DIRECT
		else if (!network_test.joined && network_test.direct.ipv4)
		{
			int result = menu_network_test_direct_join(&network_test.direct, FALSE);

			if (result < 0)
			{
				platform_log("network test: direct target unavailable or join refused");
				exit(1);
			}
			if (result > 0)
			{
				network_test.joined = TRUE;
				platform_log("network test: direct join initiated");
			}
		}
#endif
		else if (!network_test.joined && network_game_client_join_first_available_game())
		{
			network_test.joined = TRUE;
			ui_widgets_close_all();
			ui_widget_load_by_name_or_tag(
				pc_menus_screen("ui\\shell\\main_menu\\multiplayer_type_select\\connected\\pregame\\connected_pregame_screen"),
				NONE, NULL, NONE, NONE, NONE, NONE);
			platform_log("network test: joining");
		}
		else if (network_test.joined)
		{
			network_test.joined_seconds += seconds;
			if (network_test.joined_seconds >= 3.0f && global_network_game_client_get())
			{
				if (!network_test.player_added)
				{
					network_test.player_added = TRUE;
					/* (a map pack's own menus, SPV3's, have no pregame screen to
					ask for the players: they are added as it adds them) */
					if (tag_loaded(UI_WIDGET_DEFINITION_TAG,
						"ui\\shell\\main_menu\\multiplayer_type_select\\connected\\pregame\\connected_pregame_screen") == NONE)
					{
						short controller;

						for (controller = 0; controller < network_test.local_players; controller++)
						{
							if (network_game_client_add_player(global_network_game_client_get(), controller))
								network_test.local_players_added++;
						}
						platform_log("network test: these menus have no lobby screen; %d player(s) added without one",
							network_test.local_players_added);
					}
				}
				/* (the probe: as OpenCE's client asks for a package it lacks,
				in the lobby; the host's answer is in its log and ours) */
				if (network_test.mcc_request && !network_test.mcc_requested)
				{
					network_test.mcc_requested = TRUE;
					if (!network_distributed_mcc_share_request("mcc_maps\\probe\\probe"))
						platform_log("network test: the MCC package request was not sent (no MCC messages at this number)");
				}
			}
			/* (the other team from the host's player: a team game needs both) */
			if (network_test.player_added && !network_test.team_set && network_test.joined_seconds >= 5.0f)
				network_test.team_set = network_game_client_set_team(NONE);
		}
		break;
	}
}

/* the game's time in seconds while a game runs, -1 otherwise: the scripted
player's clock (xinput_sdl.c, debug.test_input) */
double network_test_game_seconds(
	void)
{
	return game_time_initialized() && game_in_progress() ? (double)game_time_get() / TICKS_PER_SECOND : -1.0;
}

#ifdef HALO_HALO2
/* ---------- Halo 2 mode's own front end (port/linux/game/halo2/h2_menu.c)

Last in the file, so that a build without the mode compiles it line for
line as before. Halo 2's menu starts its games through this test's host:
a game on `map` with `variant` hosted at once, its lobby left to the
player - Halo 2's lobby drawn over this engine's, its START GAME starting
it, none before. Split screen and system link games both host one here
(Halo 2 mode plays offline: no game is joined from elsewhere) */
void network_test_request(char const *map, char const *variant, int local)
{
	int count;
	if (!map || !map[0] || strpbrk(map, "+:") || (variant && strchr(variant, ',')))
		return;
	count = snprintf(network_test.request_rotation, sizeof(network_test.request_rotation), "%s:%s",
		map, variant && variant[0] ? variant : "slayer");
	if (count < 0 || count >= (int)sizeof(network_test.request_rotation) ||
		!network_test_rotation(network_test.request_rotation))
	{
		network_test.mode = _network_test_off;
		return;
	}
	network_test.local = FALSE;
	network_test.local_players_added = 0;
	network_test.invite_logged = TRUE; /* never log a player's private invite */
	network_test.checked = TRUE;
	network_test.mode = _network_test_host;
	network_test.set_up = FALSE;
	network_test.menu_seconds = 0.0f;
	network_test.setup_seconds = 0.0f;
	network_test.started = FALSE;
	network_test.map_set = FALSE;
	network_test.player_added = FALSE;
	network_test.game_over = FALSE;
	network_test.start_delay = 1.0e9f;
	network_test.menu_request = TRUE;
	network_test.request_local = local != 0;
	network_test.variant_index = 0;
	network_test.map_entry = 0;
	if (network_test.local_players < 1)
		network_test.local_players = 1;
}

void network_test_request_cancel(void)
{
	network_test.mode = _network_test_off;
	platform_log("network test: Halo 2's menu gave up its game");
}
#endif

#else

#include "cseries.h"

/* (debug.network_test_shots' log: none here) */
void network_test_note_shot(long unit_index, long tick, short shots, short projectile_index,
	real_vector3d const *forward)
{
	return;
}

void network_test_note_projectile(long projectile_object_index)
{
	return;
}

void network_test_note_detonation(long projectile_object_index, real_point3d const *position)
{
	return;
}

/* (the main loop's call, answered with nothing) */
void network_test_update(
	boolean main_menu_loaded,
	real seconds)
{
	return;
}

/* (the scripted player's clock: no game here) */
double network_test_game_seconds(
	void)
{
	return -1.0;
}

#endif /* HALO_CONSOLE_NO_NETWORK_TEST */
