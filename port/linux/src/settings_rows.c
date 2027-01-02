/*
SETTINGS_ROWS.C

The settings rows shared by the setup screen's Settings and the Guide's
SETTINGS (settings_rows.h). Each row is a config.toml key: its values are
the ones port_config.c checks the file against (config_setting_word) or a
list of its own, and a change is written with config_write, a reset with
config_reset (the key follows the version's default again). The
Performance row is a preset: Potato sets the heavy display settings low,
Default puts them back.
*/

#include "halo_console_features.h"
#include "halo_port_features.h"
#include "launcher.h"

#if defined(HALO_GUIDE) || defined(HALO_LAUNCHER)

#include "settings_rows.h"
#include "steam_client_bridge.h"
#include "workshop_decisions.h"
#include "port_config.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef HALO_LAUNCHER
/* (sdl_platform.c's and dsound_sdl.c's: the desktop's) */
int platform_display_resolutions(long *widths, long *heights, int maximum);
int platform_window_sizes(long *widths, long *heights, int maximum);
int platform_audio_device_names(const char **names, int maximum);
void platform_display_apply(void);
#endif

enum
{
	/* on or off */
	_kind_toggle,
	/* the words config.toml takes (config_setting_word) */
	_kind_words,
	/* the row's own list */
	_kind_choices,
	/* "native", then the display's resolutions */
	_kind_resolutions,
	/* the window's sizes ("" is display.window_scale's) */
	_kind_window_sizes,
	/* "default", then the system's outputs */
	_kind_audio_devices,
	/* the Performance preset */
	_kind_preset,
	/* Steam's link (steam_link_*): the Steam name, or NOT LINKED; a change
	opens the Guide's Workshop on its link row (LINK's QR, UNLINK) */
	_kind_steam_link,
	/* a folder: shown, changed in config.toml ("" the data folder's own) */
	_kind_folder,
};

enum
{
	/* (a row in more than one group) */
	_in_display = 1 << SETTINGS_GROUP_DISPLAY,
	_in_audio = 1 << SETTINGS_GROUP_AUDIO,
	_in_network = 1 << SETTINGS_GROUP_NETWORK,
	_in_updates = 1 << SETTINGS_GROUP_UPDATES,
	_in_guide = 1 << SETTINGS_GROUP_GUIDE,
};

struct settings_row
{
	unsigned groups;
	const char *label;
	const char *key;
	int kind;
	/* _kind_choices': the values, NULL ended, and their names (NULL: the
	value in capitals) */
	const char *const *choices;
	const char *const *names;
	/* a change shows after a restart */
	int restart;
	/* a change shows at once on the window (platform_display_apply) */
	int window;
};

#ifdef HALO_BGFX
#ifdef __APPLE__
static const char *const renderer_choices[] = { "gl", "bgfx", NULL };
static const char *const renderer_names[] = { "OPENGL", "METAL", NULL };
#elif defined(_WIN32)
/* ("d3d11": bgfx on Direct3D 11, for testing; each falls back to
OpenGL) */
static const char *const renderer_choices[] = { "gl", "bgfx", "d3d11", NULL };
static const char *const renderer_names[] = { "OPENGL", "VULKAN", "DIRECT3D 11", NULL };
#else
static const char *const renderer_choices[] = { "gl", "bgfx", NULL };
static const char *const renderer_names[] = { "OPENGL", "VULKAN", NULL };
#endif
#endif
static const char *const menus_choices[] = { "xbox", "gearbox", "chupathingy", NULL };
/* display.title_font's (hud_hires.c, menu_files.c, ui_overlay.c) */
static const char *const title_font_choices[] = { "classic", "cyborg", "halo", NULL };
static const char *const channels_choices[] = { "auto", "stereo", "5.1", "7.1", NULL };
static const char *const hrtf_choices[] = { "on", "off", "auto", "xbox", NULL };
static const char *const buffer_choices[] = { "256", "512", "1024", "2048", "4096", NULL };
/* port: Milenko, ChupathingyCE PR #4091, GPL-3.0-or-later
https://github.com/ChupathingyCE/chupathingyce/pull/4091
https://github.com/ChupathingyCE/chupathingyce/commit/f947f184b9e85591f6cf3a7ebd4dd888ba5b1221 */
static const char *const lobby_timeout_choices[] = { "0", "15", "30", "60", "120", "300", "600", NULL };
static const char *const lobby_timeout_names[] = { "OFF", "15 S", "30 S", "60 S", "120 S", "300 S", "600 S", NULL };
/* controls.delta's: the F keys the game leaves free (F1 is Back, F2 Start,
F11 full screen, F12 the mouse) */
/* (F9 takes a screenshot and F10 a clip: capture.c) */
#ifdef __APPLE__
/* (a Mac's: F3 is Mission Control unless fn is held, so the backslash key
too, the default) */
static const char *const guide_key_choices[] = { "F3, Backslash", "Backslash", "F3", "F4", "F5", "F6", "F7", "F8", NULL };
#else
static const char *const guide_key_choices[] = { "F3", "F4", "F5", "F6", "F7", "F8", NULL };
#endif
/* display.theme's: the Guide's and the setup screen's colors (ui_style_theme) */
/* (in the order the row shows them; the words, not the order, are saved) */
static const char *const theme_choices[] = { "blue", "green", "orange", "live", "red", NULL };
/* delta.guide_background's: what the Guide draws behind its panel (auto:
the cellwall with Dashboard Green, the shade with the others) */
static const char *const background_choices[] = { "auto", "plain", "cellwall", NULL };
static const char *const background_names[] = { "AUTO", "PLAIN", "CELLWALL", NULL };
/* Milenko, ChupathingyCE #4152. Include the darker half of the range. */
static const char *const brightness_choices[] = { "0.5", "0.6", "0.7", "0.8", "0.9", "1", "1.1", "1.2",
	"1.3", "1.4", "1.5", "1.6", "1.7", "1.8", "1.9", "2", NULL };
static const char *const brightness_names[] = { "0.5", "0.6", "0.7", "0.8", "0.9", "1.0 (ORIGINAL)", "1.1",
	"1.2", "1.3", "1.4", "1.5", "1.6", "1.7", "1.8", "1.9", "2.0", NULL };
/* display.light_effects' (port/linux/game/lighting_config.c) */
static const char *const light_effects_choices[] = { "auto", "high", "low", "off", "custom", NULL };
static const char *const theme_names[] = { "HALO BLUE", "DASHBOARD GREEN", "VISOR ORANGE", "LIVE ORANGE", "CHUPATHINGY RED", NULL };

#if HALO_MPBOTS
/* the multiplayer bots' (port/linux/game/mpbots.c): a split screen game's
count, and a hosted game's */
static const char *const mpbots_count_choices[] = { "0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12",
	"13", "14", "15", NULL };
static const char *const mpbots_count_names[] = { "OFF", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12",
	"13", "14", "15", NULL };
#endif
static const char *const lighting_choices[] = { "xbox", "enhanced", "max", NULL };
static const char *const button_style_choices[] = { "auto", "duke", "xbox", "xbox_360", "xbox_slim", "playstation",
	"switch", NULL };
static const char *const button_look_choices[] = { "gem", "flat", "dark_gems", NULL };
static const char *const field_of_view_choices[] = { "0", "60", "65", "70", "75", "80", "85", "90", "95", "100", "105",
	"110", "120", NULL };
static const char *const field_of_view_names[] = { "STOCK", "60", "65", "70", "75", "80", "85", "90", "95", "100", "105",
	"110", "120", NULL };

static const struct settings_row settings_rows[] =
{
#ifdef HALO_BGFX
	{ _in_display, "RENDERER", "display.renderer", _kind_choices, renderer_choices, renderer_names, 1, 0 },
#endif
	{ _in_display, "DISPLAY MODE", "display.mode", _kind_words, NULL, NULL, 0, 1 },
#ifdef HALO_LAUNCHER
	{ _in_display, "RESOLUTION", "display.resolution", _kind_resolutions, NULL, NULL, 0, 1 },
	{ _in_display, "WINDOW SIZE", "display.window_size", _kind_window_sizes, NULL, NULL, 0, 1 },
#endif
	{ _in_display, "V-SYNC", "display.vsync", _kind_toggle, NULL, NULL, 0, 1 },
	{ _in_display, "VARIABLE REFRESH", "display.vrr", _kind_words, NULL, NULL, 0, 1 },
	{ _in_display, "ANTI-ALIASING", "display.anti_aliasing", _kind_words, NULL, NULL, 0, 0 },
	{ _in_display, "MENU STYLE", "display.menus", _kind_choices, menus_choices, NULL, 0, 0 },
#ifdef HALO_TITLE_CHOICE
	{ _in_display, "TITLE FONT", "display.title_font", _kind_choices, title_font_choices, NULL, 0, 0 },
#endif
	{ _in_display | _in_guide, "BUTTON STYLE", "input.button_style", _kind_choices, button_style_choices, NULL, 0, 0 },
	{ _in_display | _in_guide, "MENU BUTTONS", "input.button_look", _kind_choices, button_look_choices, NULL, 0, 0 },
	{ _in_display | _in_guide, "LIGHTING", "display.lighting", _kind_choices, lighting_choices, NULL, 0, 0 },
	{ _in_guide, "FIELD OF VIEW", "display.fov", _kind_choices, field_of_view_choices, field_of_view_names, 0, 0 },
	{ _in_display, "PERFORMANCE", "display.particle_limit", _kind_preset, NULL, NULL, 0, 0 },
#if !defined(HALO_CONSOLE) && !defined(HALO_GL_ES) && !defined(HALO_BROWSER)
	{ _in_display, "BRIGHTNESS", "display.gamma", _kind_choices, brightness_choices, brightness_names, 0, 0 },
#endif
	{ _in_display, "LIGHT EFFECTS", "display.light_effects", _kind_choices, light_effects_choices, NULL, 0, 0 },

#ifdef HALO_LAUNCHER
	{ _in_audio, "OUTPUT", "audio.device", _kind_audio_devices, NULL, NULL, 1, 0 },
#endif
	{ _in_audio, "SPEAKERS", "audio.channels", _kind_choices, channels_choices, NULL, 1, 0 },
	{ _in_audio, "HEADPHONE 3D", "audio.hrtf", _kind_choices, hrtf_choices, NULL, 0, 0 },
	{ _in_audio, "REVERB", "audio.reverb", _kind_toggle, NULL, NULL, 0, 0 },
	{ _in_audio | _in_guide, "HIT SOUNDS", "audio.hit_sounds", _kind_toggle, NULL, NULL, 0, 0 },
	{ _in_audio, "DOPPLER", "audio.doppler", _kind_toggle, NULL, NULL, 0, 0 },
	{ _in_audio, "BUFFER SIZE", "audio.buffer_frames", _kind_choices, buffer_choices, NULL, 1, 0 },
	{ _in_audio, "RESAMPLER", "audio.resampler", _kind_words, NULL, NULL, 0, 0 },

#ifdef _WIN64
	/* Milenko, ChupathingyCE #2489. Same setting as in Network Setup. */
	{ _in_network, "INTERNET PLAY", "network.online", _kind_toggle, NULL, NULL, 0, 0 },
	{ _in_network, "ONLINE GAMES VIEW", "display.online_games_view", _kind_words, NULL, NULL, 0, 0 },
	{ _in_network, "PUBLIC DIRECT IP", "network.direct_ip_host", _kind_toggle, NULL, NULL, 0, 0 },
#endif
	{ _in_network, "UPNP PORT FORWARDING", "network.allow_upnp", _kind_toggle, NULL, NULL, 0, 0 },
	{ _in_network, "PROTOCOL", "network.protocol", _kind_words, NULL, NULL, 0, 0 },
	{ _in_network, "LOBBY TIMEOUT", "network.lobby_timeout", _kind_choices, lobby_timeout_choices, lobby_timeout_names, 0, 0 },
	{ _in_network, "MAP DOWNLOADS", "network.map_downloads", _kind_words, NULL, NULL, 0, 0 },
	/* (the setup screen's help line for it is the disclaimer: launcher.c) */
	{ _in_network, "MAPS FROM HOSTS", "network.map_downloads_from_host", _kind_words, NULL, NULL, 0, 0 },
	{ _in_network, "LIST MY GAMES", "network.list_hosted_games", _kind_toggle, NULL, NULL, 0, 0 },
	{ _in_network, "HOSTED GAME STATS", "network.report_hosted_games", _kind_toggle, NULL, NULL, 0, 0 },
	{ _in_network, "JOINED GAME STATS", "network.report_joined_games", _kind_toggle, NULL, NULL, 0, 0 },
	{ _in_network, "DELTA STATS", "network.report_events", _kind_toggle, NULL, NULL, 0, 0 },
#if HALO_MPBOTS
	/* (the multiplayer bots: mpbots.c, mpbots_lobby.c) */
	{ _in_network | _in_guide, "BOTS", "mpbots.count", _kind_choices, mpbots_count_choices, mpbots_count_names,
	  0, 0 },
	{ _in_network | _in_guide, "BOTS IN PUBLIC GAMES", "mpbots.public", _kind_toggle, NULL, NULL, 0, 0 },
	{ _in_network | _in_guide, "BOT SKILL", "mpbots.skill", _kind_words, NULL, NULL, 0, 0 },
	{ _in_network | _in_guide, "BOT TEAMS", "mpbots.teams", _kind_words, NULL, NULL, 0, 0 },
	{ _in_network | _in_guide, "BOT VEHICLES", "mpbots.vehicles", _kind_toggle, NULL, NULL, 0, 0 },
	{ _in_network | _in_guide, "BOT ROUTES", "mpbots.routes", _kind_words, NULL, NULL, 0, 0 },
#endif
	{ _in_guide, "FORGE", "game.forge", _kind_toggle, NULL, NULL, 0, 0 },
	/* (the Guide's own, then the one it shares with Network) */
	{ _in_guide, "OPEN KEY", "controls.delta", _kind_choices, guide_key_choices, NULL, 0, 0 },
	/* (the Workshop's: Steam's link, where items go, a join's missing map) */
	{ _in_network | _in_guide, "STEAM ACCOUNT", "game.workshop_steam", _kind_steam_link, NULL, NULL, 0, 0 },
	{ _in_guide, "WORKSHOP FOLDER", "paths.steam_downloads", _kind_folder, NULL, NULL, 0, 0 },
	/* (the Workshop's maps in the map lists: with the Workshop's own items
	always listed (workshop_decisions.h), only the maps in Steam's own MCC
	folders, and named so: settings_row_label) */
	{ _in_guide, "WORKSHOP MAPS", "game.workshop_maps", _kind_toggle, NULL, NULL, 0, 0 },
	{ _in_network | _in_guide, "WORKSHOP ON JOIN", "network.workshop_downloads", _kind_words, NULL, NULL, 0, 0 },
	{ _in_guide, "MISSION ORDER", "game.mcc_campaigns", _kind_toggle, NULL, NULL, 0, 0 },
	{ _in_guide, "GUIDE BUTTON", "controls.delta_button", _kind_toggle, NULL, NULL, 0, 0 },
#ifdef HALO_HALO2
	{ _in_guide, "RUMBLE", "delta.rumble", _kind_toggle, NULL, NULL, 0, 0 },
	{ _in_guide, "CONFIRM BUTTON", "delta.confirm_button", _kind_words, NULL, NULL, 0, 0 },
#endif
	{ _in_guide, "SHOW IN MENUS", "delta.menu_item", _kind_toggle, NULL, NULL, 0, 0 },
	{ _in_guide, "NOTIFICATIONS IN GAME", "delta.notify_in_game", _kind_toggle, NULL, NULL, 0, 0 },
	{ _in_guide, "FRIEND ONLINE ALERTS", "delta.notify_online", _kind_toggle, NULL, NULL, 0, 0 },
	{ _in_network | _in_guide, "SHOW WHEN I'M PLAYING", "network.share_presence", _kind_toggle, NULL, NULL, 0, 0 },
	{ _in_display | _in_guide, "SCOREBOARD ICONS", "display.scoreboard_icons", _kind_toggle, NULL, NULL, 0, 0 },
	{ _in_display | _in_guide, "THEME", "display.theme", _kind_choices, theme_choices, theme_names, 0, 0 },
	{ _in_guide, "BACKGROUND", "delta.guide_background", _kind_choices, background_choices, background_names, 0, 0 },
	{ _in_network, "DISCORD", "discord.presence", _kind_words, NULL, NULL, 0, 0 },
	{ _in_network, "CRASH REPORTS", "crash_reports.upload", _kind_words, NULL, NULL, 0, 0 },

	{ _in_updates, "CHECK FOR UPDATES", "update.auto", _kind_toggle, NULL, NULL, 0, 0 },
	{ _in_updates, "CHANNEL", "update.channel", _kind_words, NULL, NULL, 0, 0 },

};

#define NUMBER_OF_SETTINGS_ROWS ((int)(sizeof(settings_rows) / sizeof(settings_rows[0])))

/* the Potato preset: the display's heaviest work turned down */
static const struct
{
	const char *key;
	const char *value;
} potato[] =
{
	{ "display.particle_limit", "1024" },
	{ "display.particle_ticks", "true" },
	{ "display.dynamic_light_limit", "8" },
	{ "display.specular_light_limit", "2" },
	{ "display.shadow_resolution", "128" },
	{ "display.anisotropic_filtering", "0" },
	{ "display.anti_aliasing", "off" },
	{ "display.per_pixel_lighting", "false" },
	{ "display.light_effects", "off" },
	{ "display.resolution_scaling", "original" },
};

#define NUMBER_OF_POTATO_SETTINGS ((int)(sizeof(potato) / sizeof(potato[0])))

enum
{
	_preset_default,
	_preset_potato,
	_preset_custom,
};

/* ---------- words */

/* a value as a row shows it: in capitals, "_" a space */
static void shown(const char *value, char *text, int size)
{
	int index;

	for (index = 0; value[index] && index + 1 < size; index++)
		text[index] = value[index] == '_' ? ' ' : (char)toupper((unsigned char)value[index]);
	if (size > 0)
		text[index < size ? index : size - 1] = '\0';
}

static int same(const char *a, const char *b)
{
	for (; *a && *b; a++, b++)
	{
		if (tolower((unsigned char)*a) != tolower((unsigned char)*b))
			return 0;
	}
	return *a == *b;
}

static void current(const char *key, char *text, int size)
{
	if (!strcmp(key, "display.lighting"))
	{
		const char *level = config_lighting_shown();
		snprintf(text, (size_t)size, "%s", level ? level : "custom");
		return;
	}
	if (!config_text(key, text, (size_t)size))
		text[0] = '\0';
}

/* ---------- a row's values: the count, and the one at index (value and
name), from its kind */

enum
{
	MAXIMUM_VALUES = 48,
	VALUE_SIZE = 96,
};

struct values
{
	int count;
	char value[MAXIMUM_VALUES][VALUE_SIZE];
	char name[MAXIMUM_VALUES][VALUE_SIZE];
};

static void values_add(struct values *values, const char *value, const char *name)
{
	if (values->count >= MAXIMUM_VALUES)
		return;
	snprintf(values->value[values->count], VALUE_SIZE, "%s", value);
	if (name)
		snprintf(values->name[values->count], VALUE_SIZE, "%s", name);
	else
		shown(value, values->name[values->count], VALUE_SIZE);
	values->count++;
}

static void values_of(const struct settings_row *row, struct values *values)
{
	int index;

	values->count = 0;
	switch (row->kind)
	{
	case _kind_toggle:
		values_add(values, "false", "OFF");
		values_add(values, "true", "ON");
		break;
	case _kind_words:
	{
		const char *word;

		for (index = 0; (word = config_setting_word(row->key, index)) != NULL; index++)
		{
			/* (display.mode's empty word follows display.fullscreen: not
			one to pick) */
			if (word[0])
				values_add(values, word, NULL);
		}
		break;
	}
	case _kind_choices:
		for (index = 0; row->choices[index]; index++)
			values_add(values, row->choices[index], row->names ? row->names[index] : NULL);
		break;
#ifdef HALO_LAUNCHER
	case _kind_resolutions:
	case _kind_window_sizes:
	{
		long widths[MAXIMUM_VALUES], heights[MAXIMUM_VALUES];
		int count = row->kind == _kind_resolutions ?
			platform_display_resolutions(widths, heights, MAXIMUM_VALUES - 1) :
			platform_window_sizes(widths, heights, MAXIMUM_VALUES - 1);
		char size[32];

		if (row->kind == _kind_resolutions)
			values_add(values, "native", "NATIVE");
		for (index = 0; index < count; index++)
		{
			snprintf(size, sizeof(size), "%ldx%ld", widths[index], heights[index]);
			values_add(values, size, size);
		}
		break;
	}
	case _kind_audio_devices:
	{
		const char *names[MAXIMUM_VALUES];
		int count = platform_audio_device_names(names, MAXIMUM_VALUES - 1);

		values_add(values, "default", "SYSTEM DEFAULT");
		for (index = 0; index < count; index++)
			values_add(values, names[index], names[index]);
		break;
	}
#endif
	default:
		break;
	}
}

/* ---------- the preset */

static int preset_now(void)
{
	char value[VALUE_SIZE], fallback[VALUE_SIZE];
	int index, potato_all = 1, defaults_all = 1;

	for (index = 0; index < NUMBER_OF_POTATO_SETTINGS; index++)
	{
		if (config_setting_kind(potato[index].key) < 0)
			continue;
		current(potato[index].key, value, sizeof(value));
		if (!same(value, potato[index].value))
			potato_all = 0;
		if (!config_default(potato[index].key, fallback, sizeof(fallback)) || !same(value, fallback))
			defaults_all = 0;
	}
	return defaults_all ? _preset_default : potato_all ? _preset_potato : _preset_custom;
}

static void preset_set(int preset)
{
	int index;

	for (index = 0; index < NUMBER_OF_POTATO_SETTINGS; index++)
	{
		if (config_setting_kind(potato[index].key) < 0)
			continue;
		if (preset == _preset_potato)
			config_write(potato[index].key, potato[index].value);
		else
			config_reset(potato[index].key);
	}
}

/* ---------- public code */

static void (*steam_link_action)(void);
static int workshop_offered;

void settings_rows_set_steam_link_action(void (*action)(void))
{
	steam_link_action = action;
}

void settings_rows_set_workshop_offered(int offered)
{
	workshop_offered = offered;
}

/* Adapted from ChupathingyCE 64242cf701 (Milenko). In this port
   config_setting_kind only depends on the compiled platform. The two
   offers below are the only variable inputs to membership. Values and
   labels are still read live. */
static struct
{
	int ready, steam, workshop;
	short counts[NUMBER_OF_SETTINGS_GROUPS];
	short indices[NUMBER_OF_SETTINGS_GROUPS][NUMBER_OF_SETTINGS_ROWS];
} shown_rows;

static void shown_rows_check(void)
{
	int steam = steam_link_action && steam_link_available();
	int group, row;

	if (shown_rows.ready && shown_rows.steam == steam && shown_rows.workshop == workshop_offered)
		return;
	memset(shown_rows.counts, 0, sizeof(shown_rows.counts));
	for (row = 0; row < NUMBER_OF_SETTINGS_ROWS; row++)
	{
		const struct settings_row *item = &settings_rows[row];
		if (config_setting_kind(item->key) < 0)
			continue;
		if (!steam && (item->kind == _kind_steam_link || item->kind == _kind_folder))
			continue;
		if (!workshop_offered && !strcmp(item->key, "game.workshop_maps"))
			continue;
		for (group = 0; group < NUMBER_OF_SETTINGS_GROUPS; group++)
			if (item->groups & (1u << group))
				shown_rows.indices[group][shown_rows.counts[group]++] = (short)row;
	}
	shown_rows.steam = steam;
	shown_rows.workshop = workshop_offered;
	shown_rows.ready = 1;
}

int settings_row_count(int group)
{
	if (group < 0 || group >= NUMBER_OF_SETTINGS_GROUPS)
		return 0;
	shown_rows_check();
	return shown_rows.counts[group];
}

const struct settings_row *settings_row_at(int group, int index)
{
	if (index < 0 || index >= settings_row_count(group))
		return NULL;
	return &settings_rows[shown_rows.indices[group][index]];
}

const char *settings_row_label(const struct settings_row *row)
{
	if (WORKSHOP_OWN_ITEMS_ALWAYS_LISTED && !strcmp(row->key, "game.workshop_maps"))
		return "STEAM'S MCC MAPS";
	return row->label;
}

int settings_row_arrows(const struct settings_row *row)
{
	/* (STEAM ACCOUNT and WORKSHOP FOLDER open something: no values to step through) */
	return row->kind != _kind_steam_link && row->kind != _kind_folder;
}

static void (*folder_action)(void);

void settings_rows_set_folder_action(void (*action)(void))
{
	folder_action = action;
}

const char *settings_row_key(const struct settings_row *row)
{
	return row->key;
}

int settings_row_restart(const struct settings_row *row)
{
	return row->restart;
}

void settings_row_value(const struct settings_row *row, char *text, int size)
{
	static const char *const preset_names[] = { "DEFAULT", "POTATO", "CUSTOM" };
	static struct values values;
	char value[VALUE_SIZE];
	int index;

	if (row->kind == _kind_preset)
	{
		snprintf(text, (size_t)size, "%s", preset_names[preset_now()]);
		return;
	}
	if (row->kind == _kind_steam_link)
	{
		char persona[64];

		char error[24];
		int link = steam_link_poll(NULL, 0, error, sizeof(error));

		/* (a word for where it stands, never an error's: the sign-in window
		says what went wrong) */
		if (link == STEAM_LINK_STARTING || link == STEAM_LINK_WAITING || link == STEAM_LINK_SCANNED)
			snprintf(text, (size_t)size, "LINKING");
		else if (!steam_link_linked(persona, sizeof(persona)))
			snprintf(text, (size_t)size, "NOT LINKED");
		else if (persona[0])
			snprintf(text, (size_t)size, "LINKED (%s)", persona);
		else
			snprintf(text, (size_t)size, "LINKED");
		return;
	}
	if (row->kind == _kind_folder)
	{
		const char *folder = config_string(row->key);

		snprintf(text, (size_t)size, "%s", folder && folder[0] ? folder : "DATA FOLDER");
		return;
	}
	current(row->key, value, sizeof(value));
	/* (empty: what the setting does without a value) */
	if (!value[0] && !strcmp(row->key, "display.mode"))
		snprintf(value, sizeof(value), "%s", config_boolean("display.fullscreen") ? "borderless" : "windowed");
	if (!value[0] && !strcmp(row->key, "display.window_size"))
	{
		long scale = config_integer("display.window_scale");

		scale = scale < 1 ? 1 : scale;
		snprintf(value, sizeof(value), "%ldx%ld", 640 * scale, 480 * scale);
	}
	values_of(row, &values);
	for (index = 0; index < values.count; index++)
	{
		if (same(values.value[index], value))
		{
			snprintf(text, (size_t)size, "%s", values.name[index]);
			return;
		}
	}
	/* (display.menus' older "pc" is Gearbox's) */
	if (!strcmp(row->key, "display.menus") && same(value, "pc"))
	{
		snprintf(text, (size_t)size, "GEARBOX");
		return;
	}
	shown(value, text, size);
}

void settings_row_change(const struct settings_row *row, int step)
{
	static struct values values;
	char value[VALUE_SIZE];
	int index, found = -1;

	if (row->kind == _kind_steam_link)
	{
		if (steam_link_action)
			steam_link_action();
		return;
	}
	if (row->kind == _kind_folder)
	{
		if (folder_action)
			folder_action();
		return;
	}
	if (row->kind == _kind_preset)
	{
		/* (Default and Potato: from Custom, a step goes to one of them) */
		int preset = preset_now();

		preset_set(preset == _preset_potato ? _preset_default : _preset_potato);
		return;
	}
	values_of(row, &values);
	if (!values.count)
		return;
	current(row->key, value, sizeof(value));
	if (!strcmp(row->key, "display.menus") && same(value, "pc"))
		snprintf(value, sizeof(value), "gearbox");
	for (index = 0; index < values.count; index++)
	{
		if (same(values.value[index], value))
			found = index;
	}
	if (found < 0)
		found = step > 0 ? -1 : 0;
	index = ((found + step) % values.count + values.count) % values.count;
	if (!strcmp(row->key, "display.lighting"))
		config_lighting_choose(values.value[index]);
	else
		config_write(row->key, values.value[index]);
#ifdef HALO_LAUNCHER
	if (row->window)
		platform_display_apply();
#endif
}

void settings_row_reset(const struct settings_row *row)
{
	if (row->kind == _kind_steam_link)
		return;
	if (row->kind == _kind_preset)
		preset_set(_preset_default);
	else if (!strcmp(row->key, "display.lighting"))
	{
		int index;
		const char *name;

		if (!config_reset(row->key))
			return;
		for (index = 0; (name = config_lighting_knob(index)) != NULL; index++)
			if (*name)
				config_reset(name);
	}
	else
		config_reset(row->key);
#ifdef HALO_LAUNCHER
	if (row->window)
		platform_display_apply();
#endif
}

void settings_key_value(const char *key, char *text, int size)
{
	char value[VALUE_SIZE];

	current(key, value, sizeof(value));
	if (config_setting_kind(key) == CONFIG_KIND_BOOLEAN)
		snprintf(text, (size_t)size, "%s", config_boolean(key) ? "ON" : "OFF");
	else if (config_setting_kind(key) == CONFIG_KIND_STRING && !config_setting_word(key, 0))
		snprintf(text, (size_t)size, "%s", value);
	else
		shown(value, text, size);
}

int settings_key_change(const char *key, int step)
{
	char value[VALUE_SIZE];
	const char *word;
	int index, count, found = -1;

	switch (config_setting_kind(key))
	{
	case CONFIG_KIND_BOOLEAN:
		return config_write_boolean(key, !config_boolean(key));
	case CONFIG_KIND_INTEGER:
		snprintf(value, sizeof(value), "%ld", config_integer(key) + step);
		return config_write(key, value);
	case CONFIG_KIND_REAL:
	{
		char fallback[VALUE_SIZE];
		double base = config_default(key, fallback, sizeof(fallback)) ? strtod(fallback, NULL) : 0.0;
		double amount = base >= -2.0 && base <= 2.0 ? 0.05 : 1.0;
		double next = config_real(key) + amount * step;

		/* (no -0.00 from the steps adding up) */
		if (next > -amount * 0.5 && next < amount * 0.5)
			next = 0.0;
		snprintf(value, sizeof(value), "%.2f", next);
		return config_write(key, value);
	}
	case CONFIG_KIND_STRING:
		current(key, value, sizeof(value));
		for (count = 0; (word = config_setting_word(key, count)) != NULL; count++)
		{
			if (same(word, value))
				found = count;
		}
		if (!count)
			return 0;
		index = ((found + step) % count + count) % count;
		if (!strcmp(key, "display.lighting"))
			return config_lighting_choose(config_setting_word(key, index));
		return config_write(key, config_setting_word(key, index));
	default:
		return 0;
	}
}

#endif

#ifdef HALO_HALO2
/* ---------- the Guide's SETTINGS pages (settings_rows.h) */

static const char *const page_names[NUMBER_OF_SETTINGS_PAGES] =
{
	"DISPLAY", "SOUND", "GAME", "MODS", "GUIDE",
#ifdef SETTINGS_ALL_IN_GUIDE
	"ALL",
#endif
#ifdef HALO_STEAM_DECK
	"STEAM DECK",
#endif
#if defined(HALO_ANDROID)
	"HANDHELD",
#endif
	"ABOUT",
};

static const char *const display_lines[] =
{
	"#MENUS", "display.menus", "display.menus_engine", "halo2.menus", "halo3.menus", "display.theme",
	"delta.guide_background",
	"#BUTTONS", "input.button_style", "input.button_look", "input.hud_buttons",
#ifdef HALO_STEAM_DECK
	/* (FRAME RATE on the STEAM DECK page) */
	"#VIEW", "display.fov",
#else
	"#VIEW", "display.fov", "display.max_fps",
#endif
	/* (Apple's Metal HUD, the frame rate's and frame time's: macOS with
	Metal only, row_shown; NEEDS A RESTART, as it is read at the start, #2746) */
	"display.metal_hud",
	"#HUD", "display.reticle_scale", "display.crosshair_position", "display.ping_meter", "display.net_info",
	"display.scoreboard_icons", "display.kill_feed",
	"#EFFECTS", "display.first_person_weapon", "display.first_person_legs", "display.camo_weapon_fix", "display.plasma_sparks",
	"display.shield_look", "display.ragdolls",
	"display.developer_flames",
	/* (LIGHTING; ray tracing's rows are parked, row_shown) */
	"#LIGHTING", "display.lighting", "halo2.shadows", "display.ray_tracing", "display.ray_tracing_quality",
	NULL
};
static const char *const sound_lines[] =
{
	"audio.hit_sounds",
	"#VOICE", "audio.voice_chat", "audio.voice_channel", "audio.voice_positional", "display.voice_speakers",
	"#VOLUME", "audio.voice_volume", "audio.voice_volume_party", "audio.voice_volume_team",
	"audio.voice_volume_proximity", "audio.voice_volume_everyone",
	NULL
};
static const char *const game_lines[] =
{
	"game.forge",
	"#MOUSE", "input.mouse_sensitivity",
#ifndef HALO_ANDROID
	/* (the back paddles: Android's are on its HANDHELD page) */
	"#PADDLES", "input.paddle_1", "input.paddle_2", "input.paddle_3", "input.paddle_4",
#endif
	"#CAPTURE", "clips.enabled", "clips.seconds",
	/* (IMPORT MAPS: Android's, the Guide's own row, guide.c) */
	"#MAPS", "@import_maps",
	"#WORKSHOP", "game.workshop_steam", "paths.steam_downloads", "game.workshop_maps", "network.workshop_downloads",
	"game.mcc_campaigns",
#if HALO_MPBOTS
	/* (the multiplayer bots: mpbots.c) */
	"#BOTS", "mpbots.count", "mpbots.public", "mpbots.skill", "mpbots.teams", "mpbots.vehicles", "mpbots.routes",
#endif
	NULL
};
/* (every switch for mods in one place: Chimera's scripts and the mods
folder, then OpenSauce's looks, which only its maps draw) */
static const char *const mods_lines[] =
{
	"lua.scripts", "game.mods",
	"#OPENSAUCE", "display.opensauce_effects", "display.opensauce_motion_blur", "display.opensauce_motion_blur_amount",
	"display.opensauce_weapon_forward", "display.opensauce_weapon_right",
	"display.opensauce_weapon_up",
	NULL
};
static const char *const guide_lines[] =
{
	"#OPENING", "controls.delta", "controls.delta_button", "delta.menu_item",
	"#CONTROLLER", "delta.confirm_button", "delta.rumble",
	"#NOTIFICATIONS", "delta.notify_in_game", "delta.notify_online",
	"#PRIVACY", "network.share_presence",
	"#DEVICES", "@devices", "@link",
	NULL
};
#ifdef HALO_STEAM_DECK
/* (the Steam Deck build's settings for the Deck in one place: the frame
rates of its refresh slider, the battery's, the OLED Deck's HDR. FRAME
RATE is here instead of DISPLAY's #VIEW: a setting has one home) */
static const char *const steam_deck_lines[] =
{
	"#FRAME RATE", "display.max_fps", "display.vsync", "tuning.menu_fps", "tuning.frame_wait",
	"#PICTURE", "display.preset", "display.hdr",
	NULL
};
#endif
#if defined(HALO_ANDROID)
/* (the app's settings for phones and handhelds in one place: the heat's
and the speed's, android64_handheld.c) */
static const char *const handheld_lines[] =
{
	"#SCREENS", "display.second_screen",
	"#HEAT", "tuning.heat_resolution", "tuning.sustained_performance",
	"#CONTROLLER", "input.swap_ab", "input.paddle_1", "input.paddle_2", "input.paddle_3", "input.paddle_4",
	NULL
};
#endif
static const char *const about_lines[] =
{
	"#CHUPATHINGY", "=version", "=platform", "@setup", "@about",
	"#LOGS", "@logs0", "@logs1",
	NULL
};
/* (the Shadowrun prototype's mode's, shown only with it loaded:
settings_page_count) */

#ifdef SETTINGS_ALL_IN_GUIDE
/* (ALL's rows are the Guide's own: settings_all_*) */
static const char *const all_lines[] = { NULL };
#endif
static const char *const *const page_lines[NUMBER_OF_SETTINGS_PAGES] =
{
	display_lines, sound_lines, game_lines, mods_lines, guide_lines,
#ifdef SETTINGS_ALL_IN_GUIDE
	all_lines,
#endif
#ifdef HALO_STEAM_DECK
	steam_deck_lines,
#endif
#if defined(HALO_ANDROID)
	handheld_lines,
#endif
	about_lines,
};


int settings_page_count(void) { return NUMBER_OF_SETTINGS_PAGES; }
const char *const *settings_page_names(void)
{
	return page_names;
}
const char *const *settings_page_lines(int page)
{
	return page >= 0 && page < NUMBER_OF_SETTINGS_PAGES ? page_lines[page] : NULL;
}
#endif
