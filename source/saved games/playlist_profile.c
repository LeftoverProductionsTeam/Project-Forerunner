/*
PLAYLIST_PROFILE.C

symbols in this file:
001B1890 0020:
	_playlist_profiles_initialize (0000)
001B18B0 0060:
	_playlist_profiles_dispose (0000)
001B1910 0150:
	_playlist_profile_new (0000)
001B1A60 0030:
	_playlist_profile_delete (0000)
001B1A90 0130:
	_playlist_profile_get_from_path (0000)
001B1BC0 0040:
	_playlist_profile_get_display_name (0000)
001B1C00 0010:
	_playlist_profile_number_of_default_profiles_on_disk (0000)
001B1C10 01c0:
	_playlist_profile_create_default_profiles_on_disk (0000)
001B1DD0 0270:
	_playlist_profile_read (0000)
001B2040 0160:
	_playlist_profile_write_thread_proc@4 (0000)
001B21A0 0040:
	_playlist_profiles_enumerate_available_to_local_player_index (0000)
001B21E0 0060:
	_playlist_profile_get (0000)
001B2240 00a0:
	_playlist_profile_write (0000)
001B22E0 0050:
	_playlist_profile_save (0000)
002A89E8 003e:
	??_C@_0DO@CHOMLMPM@waiting?5for?5asynchronous?5playlis@ (0000)
002A8A28 002e:
	??_C@_0CO@NLNDKCIB@failed?5to?5open?5newly?5created?5pla@ (0000)
002A8A58 0034:
	??_C@_0DE@JJMPHFIN@failed?5to?5initialize?5newly?5creat@ (0000)
002A8A8C 0039:
	??_C@_0DJ@GIOFGNJD@playlist_profile_delete?$CI?$CJ?5failed@ (0000)
002A8AC8 0025:
	??_C@_0CF@JENNJBDB@failed?5to?5open?5playlist?5profile?5@ (0000)
002A8AF0 0020:
	??_C@_0CA@JIHEDGDA@failed?5to?5read?5playlist?5profile?$AA@ (0000)
002A8B10 0029:
	??_C@_0CJ@LCMCPKBB@checksum?5failed?5on?5playlist?5prof@ (0000)
002A8B3C 0015:
	??_C@_0BF@BJMJPDMI@full_path?5?$CG?$CG?5variant?$AA@ (0000)
002A8B54 002e:
	??_C@_0CO@ELJJEBEK@c?3?2halo?2SOURCE?2saved?5games?2playl@ (0000)
002A8B88 0064:
	??_C@_0GE@NLKIPHIJ@failed?5to?5load?5localized?5default@ (0000)
002A8BEC 003c:
	??_C@_0DM@KFHPCEIC@failed?5to?5create?5default?5playlis@ (0000)
002A8C28 000a:
	??_C@_09MBMCAFGJ@?2blam?4lst?$AA@ (0000)
002A8C34 0029:
	??_C@_0CJ@HEDEFBDK@z?3?2saved?2playlists?2default_playl@ (0000)
002A8C60 002a:
	??_C@_0CK@KIMIIBCE@failed?5to?5read?5playlist?5profile?5@ (0000)
002A8C90 0050:
	??_C@_0FA@GBEOJFIM@checksum?5failed?5on?5playlist?5prof@ (0000)
002A8CE0 003a:
	??_C@_0DK@BHBCOKFG@waiting?5for?5asynchronous?5playlis@ (0000)
002A8D1C 001b:
	??_C@_0BL@BLFKNELG@end?5playlist?5profile?5write?$AA@ (0000)
002A8D38 0029:
	??_C@_0CJ@EKFPEBOB@failed?5to?5write?5playlist?5profile@ (0000)
002A8D64 001d:
	??_C@_0BN@IJDOMGDA@begin?5playlist?5profile?5write?$AA@ (0000)
003168C8 0069:
	_playlist_profile_default_data (0000)
004D2858 0074:
	_playlist_profile_globals (0000)
*/

/* ---------- headers */

#include "cseries/cseries.h"
#include "saved games/playlist_profile.h"
#include "bungie_net/common/thread.h"
#include "cseries/errors.h"
#include "text/unicode.h"
#include "saved games/saved_game_files.h"
#include "tag_files/files.h"
#include "game/game_engine_playlist.h"
#include "shadowrun_mode.h"
#include "game_modes.h" /* port: port/linux/game/game_modes.c */
#include "text/text_group.h"
#include "tag_files/tag_groups.h"
#ifdef HALO_GAME_BROWSER
#include "gametype_files.h" /* port: port/common/content/game/gametype_files.c */
#include "game/game_modes.h" /* port: the game modes layer's built-ins and further options */
#endif
#include "../../port/linux/game/network_rules.h" /* port: the further options' defaults (every build's) */
/* the saved game file checksum is an XDK content signature. */
#include <xtl.h>

/* ---------- constants */

enum
{
	PLAYLIST_PROFILE_CHECKSUM_DATA_SIZE = 104,
	/* port: the PC options (struct game_variant_options) after the
	signature: a header (magic, version, size), the options, their own
	signature. Builds before them write zeros (or the stack's bytes) here,
	which do not pass. */
	PLAYLIST_PROFILE_OPTIONS_OFFSET = 0x100,
	PLAYLIST_PROFILE_OPTIONS_MAGIC = 0x4F565047, /* 'GPVO' little-endian */
	/* port: version 2 adds OpenCE's gametypes' options (game_engine.h's
	struct game_variant_options from mode on); version 1's are read too */
	PLAYLIST_PROFILE_OPTIONS_VERSION = 2,
	PLAYLIST_PROFILE_OPTIONS_VERSION_FIRST = 1,
	PLAYLIST_PROFILE_MODE_OPTIONS_SIZE = 16,
	MAXIMUM_GAME_VARIANT_NAME_LENGTH = 12,
	NUMBER_OF_DEFAULT_PLAYLIST_PROFILES = 26,
};

enum
{
	_game_variant_is_system_default_bit = 0
};

/* ---------- macros */

/* ---------- structures */

#ifdef HALO_64BIT
/* host-only: January packed it to match its .data layout, which would
misalign the function pointers on a 64-bit host */
#else
#pragma pack(push, 1)
#endif
struct playlist_profile_data
{
	struct game_variant *(*default_variant_building_functions[
		NUMBER_OF_DEFAULT_PLAYLIST_PROFILES])(
		struct game_variant *variant);
	boolean first_time;
};
#ifndef HALO_64BIT
#pragma pack(pop)

typedef char verify_playlist_profile_building_functions_size[
	sizeof(((struct playlist_profile_data *)0)->
		default_variant_building_functions) == 0x68 ? 1 : -1];
typedef char verify_playlist_profile_first_time_offset[
	offsetof(struct playlist_profile_data, first_time) == 0x68 ? 1 : -1];
typedef char verify_playlist_profile_data_size[
	sizeof(struct playlist_profile_data) == 0x69 ? 1 : -1];
#endif

/* port: OpenCE's gametypes follow the Xbox's (game_modes.h) */
typedef char verify_game_modes_first_default_playlist_profile[
	GAME_MODES_FIRST_DEFAULT_PLAYLIST_PROFILE == NUMBER_OF_DEFAULT_PLAYLIST_PROFILES ? 1 : -1];

struct playlist_profile_write_request
{
	long playlist_profile_index;
	struct game_variant variant;
};

typedef char verify_playlist_profile_request_variant_offset[
	offsetof(struct playlist_profile_write_request, variant) == 0x4 ? 1 : -1];
typedef char verify_playlist_profile_request_size[
	sizeof(struct playlist_profile_write_request) == 0x6C ? 1 : -1];

struct playlist_profile_runtime_globals_prefix
{
	struct playlist_profile_write_request thread_input;
	struct thread_reference *thread;
	word number_of_default_profiles;
	boolean initialized;
	byte pad;
};
#ifndef HALO_64BIT

typedef char verify_playlist_profile_thread_offset[
	offsetof(struct playlist_profile_runtime_globals_prefix, thread) == 0x6C ? 1 : -1];
typedef char verify_playlist_profile_default_count_offset[
	offsetof(
		struct playlist_profile_runtime_globals_prefix,
		number_of_default_profiles) == 0x70 ? 1 : -1];
typedef char verify_playlist_profile_initialized_offset[
	offsetof(
		struct playlist_profile_runtime_globals_prefix,
		initialized) == 0x72 ? 1 : -1];
typedef char verify_playlist_profile_globals_size[
	sizeof(struct playlist_profile_runtime_globals_prefix) == 0x74 ? 1 : -1];
#endif

/* ---------- prototypes */

static void playlist_profile_create_default_profiles_on_disk(
	void);
static boolean playlist_profile_read(
	long playlist_profile_index,
	struct game_variant *variant,
	struct game_variant_options *options);
static unsigned long __stdcall playlist_profile_write_thread_proc(
	void *input);
static boolean playlist_profile_write(
	long playlist_profile_index,
	struct game_variant *variant);
static boolean playlist_profile_read_block(
	long playlist_profile_index,
	byte *block);
static boolean playlist_profile_options_from_block(
	byte const *block,
	struct game_variant_options *options,
	byte *modes);
static void playlist_profile_options_to_block(
	byte *block,
	struct game_variant_options const *options,
	byte const *modes);

/* ---------- globals */

/* port: the options the asynchronous write writes (playlist_profile_write),
the file's own when the saver gave none; and the further options with them */
static struct game_variant_options playlist_profile_write_options;
static byte playlist_profile_write_modes[PLAYLIST_PROFILE_MODE_OPTIONS_SIZE];

static struct playlist_profile_runtime_globals_prefix playlist_profile_globals = { 0 };
static struct playlist_profile_data playlist_profile_default_data =
{
	{
		build_game_variant_slayer,
		build_game_variant_slayer_pro,
		build_game_variant_elimination,
		build_game_variant_phantoms,
		build_game_variant_endurance,
		build_game_variant_rockets,
		build_game_variant_snipers,
		build_game_variant_oddball,
		build_game_variant_reverse_tag,
		build_game_variant_accumulation,
		build_game_variant_juggernaut,
		build_game_variant_stalker,
		build_game_variant_king,
		build_game_variant_king_pro,
		build_game_variant_crazy_king,
		build_game_variant_race,
		build_game_variant_rally,
		build_game_variant_ctf,
		build_game_variant_invasion,
		build_game_variant_iron_ctf,
		build_game_variant_ctf_pro,
		build_game_variant_team_race,
		build_game_variant_team_rally,
		build_game_variant_team_oddball,
		build_game_variant_team_king,
		build_game_variant_team_slayer,
	},
	TRUE
};

#ifdef HALO_GAME_BROWSER
/* port: the port's own built-in gametypes, after the map's 26 and OpenCE's
(game_modes.c; their names are the port's: the map's string list has none) */
struct playlist_profile_port_default
{
	struct game_variant *(*build)(struct game_variant *variant);
	wchar_t const *name;
	/* (the game modes layer's built-ins: game_mode_builtin's index, whose
	PC options and further options the file holds; NONE for the others) */
	long mode_builtin;
};

static struct playlist_profile_port_default const playlist_profile_port_defaults_list[] =
{
	{ build_game_variant_bomb, L"Bomb", NONE },
	{ build_game_variant_grifball, L"Grifball", NONE },
	{ build_game_variant_grifball_open_pitch, L"Open Pitch", NONE },
	{ build_game_variant_headhunter, L"Headhunter", 5 },
	{ build_game_variant_team_headhunter, L"Team Hunter", 6 },
};
#define NUMBER_OF_PORT_DEFAULT_PLAYLIST_PROFILES \
	(short)(sizeof(playlist_profile_port_defaults_list) / sizeof(playlist_profile_port_defaults_list[0]))

/* port: the Shadowrun prototype's own after its map's list (ShadowRun, the
2004 build's rules, then Halo's 26): Assault, the 2005 build's rules
(game_engine_shadowrun.c) */
static struct playlist_profile_port_default const playlist_profile_shadowrun_defaults[] =
{
	{ build_game_variant_shadowrun_assault, L"Assault", NONE },
	/* (Shadowrun, as HCH's 2005 menus name the reversed game) */
	{ build_game_variant_shadowrun_reversed, L"Shadowrun", NONE },
};

#define playlist_profile_port_defaults \
	(shadowrun_mode_active() ? playlist_profile_shadowrun_defaults : playlist_profile_port_defaults_list)
#else
#define NUMBER_OF_PORT_DEFAULT_PLAYLIST_PROFILES 0
#endif
/* port: the default gametypes: the Xbox's 26, OpenCE's (game_modes.c), then
the port's own */
static long playlist_profile_map_default_count(
	void)
{
	return NUMBER_OF_DEFAULT_PLAYLIST_PROFILES + (shadowrun_mode_active() ? 1 : 0);
}

/* port: the port's own built-ins after them (in Shadowrun mode its own
one, Assault: Bomb's slot is its game type's) */
static long playlist_profile_port_default_count(
	void)
{
#ifdef HALO_GAME_BROWSER
	return shadowrun_mode_active() ? (long)NUMBEROF(playlist_profile_shadowrun_defaults) : NUMBER_OF_PORT_DEFAULT_PLAYLIST_PROFILES;
#else
	return shadowrun_mode_active() ? 0 : NUMBER_OF_PORT_DEFAULT_PLAYLIST_PROFILES;
#endif
}

/* port: the map's default profile_index, built */
static struct game_variant *playlist_profile_map_default_build(
	long profile_index,
	struct game_variant *variant)
{
	if (shadowrun_mode_active())
	{
		if (profile_index == 0)
			return build_game_variant_shadowrun(variant);
		profile_index--;
	}
	return playlist_profile_default_data.default_variant_building_functions[profile_index](variant);
}

#define FIRST_PORT_DEFAULT_PLAYLIST_PROFILE (playlist_profile_map_default_count() + (shadowrun_mode_active() ? 0 : game_modes_gametype_count()))

/* port: whether a default gametype is one of OpenCE's */
static boolean playlist_profile_default_is_game_mode(
	long profile_index)
{
	return profile_index >= playlist_profile_map_default_count() && profile_index < FIRST_PORT_DEFAULT_PLAYLIST_PROFILE;
}

/* port: a default gametype's name: the map's string list's, else OpenCE's
or the port's own (NULL for none) */
wchar_t const *playlist_profile_default_name(
	short profile_index,
	long string_list_index)
{
	if (playlist_profile_default_is_game_mode(profile_index))
		return game_modes_gametype_name((short)(profile_index - NUMBER_OF_DEFAULT_PLAYLIST_PROFILES));
#ifdef HALO_GAME_BROWSER
	if (profile_index >= FIRST_PORT_DEFAULT_PLAYLIST_PROFILE &&
		profile_index < FIRST_PORT_DEFAULT_PLAYLIST_PROFILE + playlist_profile_port_default_count())
	{
		return playlist_profile_port_defaults[profile_index - FIRST_PORT_DEFAULT_PLAYLIST_PROFILE].name;
	}
#endif
	if (profile_index < 0 || profile_index >= playlist_profile_map_default_count() || string_list_index == NONE)
		return NULL;
	/* port: the map's first in Shadowrun mode is the 2004 build's rules,
	named apart from the 2005 menus' Shadowrun */
	if (shadowrun_mode_active() && profile_index == 0)
		return L"ShadowRun 2004";
	return unicode_string_list_get_string(string_list_index, profile_index);
}

/* ---------- public code */

void playlist_profiles_initialize(
	void)
{
	csmemset(
		&playlist_profile_globals,
		0,
		sizeof(playlist_profile_globals));
	playlist_profile_globals.initialized = TRUE;

	return;
}

void playlist_profiles_dispose(
	void)
{
	if (playlist_profile_globals.thread)
	{
		error(
			_error_silent,
			"waiting for asynchronous playlist profile writes to finish...");
		while (!thread_has_exited(playlist_profile_globals.thread))
		{
		}
		dispose_thread(playlist_profile_globals.thread);
		playlist_profile_globals.thread = NULL;
	}

	csmemset(
		&playlist_profile_globals,
		0,
		sizeof(playlist_profile_globals));

	return;
}

boolean playlist_profile_delete(
	long playlist_profile_index)
{
	if (!TEST_FLAG(playlist_profile_index, _saved_game_file_index_valid_bit) ||
		TEST_FLAG(playlist_profile_index, _saved_game_file_index_read_only_bit) ||
		saved_game_file_get_type(playlist_profile_index) != _saved_game_file_type_game_variant)
		return FALSE;
#ifdef HALO_GAME_BROWSER
	return gametype_files_profile_delete(playlist_profile_index);
#else
	return delete_enumerated_saved_game_file(playlist_profile_index);
#endif
}

word playlist_profile_number_of_default_profiles_on_disk(
	void)
{
	return playlist_profile_globals.number_of_default_profiles;
}

void playlist_profiles_enumerate_available_to_local_player_index(
	short local_player_index,
	word *number_of_profiles,
	long *playlist_profile_indices)
{
	if (playlist_profile_default_data.first_time == TRUE)
	{
		playlist_profile_create_default_profiles_on_disk();
		playlist_profile_default_data.first_time = FALSE;
	}

	saved_game_files_enumerate_available_to_local_player_index(
		local_player_index,
		_saved_game_file_type_game_variant,
		number_of_profiles,
		playlist_profile_indices,
		TRUE);

	return;
}

long playlist_profile_new(
	short local_player_index,
	wchar_t *name)
{
	struct game_variant temporary;
	struct file_reference file;
	long playlist_profile_index = create_enumerated_saved_game_file(
		_saved_game_file_type_game_variant,
		local_player_index,
		name);

	if (playlist_profile_index != NONE)
	{
		if (saved_game_file_open(&file, playlist_profile_index))
		{
			byte block[SAVED_GAME_FILE_BLOCK_SIZE] = {0};
			struct game_variant variant = *build_game_variant_slayer(&temporary);

			csmemcpy(
				block,
				&variant,
				sizeof(struct game_variant));
			SET_FLAG(
				((struct game_variant *)block)->flags,
				_game_variant_is_system_default_bit,
				FALSE);
			game_engine_variant_cleanup((struct game_variant *)block);
			ustrncpy(
				(wchar_t *)block,
				name,
				MAXIMUM_GAME_VARIANT_NAME_LENGTH - 1);
			((struct game_variant *)block)->human_readable_game_description[MAXIMUM_GAME_VARIANT_NAME_LENGTH - 1] = 0;
			saved_game_file_generate_checksum(
				block,
				PLAYLIST_PROFILE_CHECKSUM_DATA_SIZE,
				(XCALCSIG_SIGNATURE *)(block + PLAYLIST_PROFILE_CHECKSUM_DATA_SIZE));

			/* Close with the original index before rolling back the placeholder,
			 * including when seeking or writing failed. */
			boolean initialized = file_set_position(&file, 0) &&
				file_write(&file, sizeof(block), block);
			if (!saved_game_file_close(&file, playlist_profile_index) || !initialized)
			{
				error(
					_error_silent,
					"failed to initialize newly created playlist profile");
				if (!delete_enumerated_saved_game_file(playlist_profile_index))
					error(_error_silent, "failed to remove incomplete playlist profile");
				playlist_profile_index = NONE;
			}
		}
		else
		{
			error(
				_error_silent,
				"failed to open newly created playlist profile");
			delete_enumerated_saved_game_file(playlist_profile_index);
			playlist_profile_index = NONE;
		}
	}

	return playlist_profile_index;
}

/* port: a game variant as a file holds it, its name ended within it (a
file whose checksum is right may come from anyone: a name of twelve
characters all set ran on into the fields after it, wherever it was read as
text before the game engine cleaned it) */
static void playlist_profile_loaded(
	struct game_variant *variant)
{
	variant->human_readable_game_description[MAXIMUM_GAME_VARIANT_NAME_LENGTH - 1] = 0;
}

boolean playlist_profile_get_from_path(
	char *full_path,
	struct game_variant *variant)
{
	byte block[SAVED_GAME_FILE_BLOCK_SIZE];
	struct file_reference file;
	XCALCSIG_SIGNATURE checksum;
	boolean success = FALSE;

	match_assert(
		"c:\\halo\\SOURCE\\saved games\\playlist_profile.c",
		243,
		full_path && variant);

	if (file_reference_create_from_path(&file, full_path, FALSE) &&
		file_open(&file, FLAG(_permission_read_bit)))
	{
		if (file_read(&file, sizeof(block), block))
		{
			saved_game_file_generate_checksum(
				block,
				PLAYLIST_PROFILE_CHECKSUM_DATA_SIZE,
				&checksum);

			if (!csmemcmp(
				&checksum,
				block + PLAYLIST_PROFILE_CHECKSUM_DATA_SIZE,
				sizeof(checksum)))
			{
				csmemcpy(
					variant,
					block,
					sizeof(struct game_variant));
				playlist_profile_loaded(variant);
				success = TRUE;
			}
			else
			{
				error(
					_error_silent,
					"checksum failed on playlist profile file");
			}
		}
		else
		{
			error(
				_error_silent,
				"failed to read playlist profile");
		}

		file_close(&file);
	}
	else
	{
		error(
			_error_silent,
			"failed to open playlist profile file");
	}

	return success;
}

/* port: a saved gametype's file, read whole already, its PC options too
(the Xbox's defaults for one saved without them): a dedicated server's
file=<name> rotation entries, read from its gametypes folder by the
platform layer (port/linux/game/server_gametypes.c) */
boolean playlist_profile_get_from_data_with_options(
	byte const *data,
	unsigned long size,
	struct game_variant *variant,
	struct game_variant_options *options)
{
	XCALCSIG_SIGNATURE checksum;

	if (!data || size < SAVED_GAME_FILE_BLOCK_SIZE)
		return FALSE;
	saved_game_file_generate_checksum(data, PLAYLIST_PROFILE_CHECKSUM_DATA_SIZE, &checksum);
	if (csmemcmp(&checksum, data + PLAYLIST_PROFILE_CHECKSUM_DATA_SIZE, sizeof(checksum)))
		return FALSE;
	csmemcpy(variant, data, sizeof(struct game_variant));
	if (!playlist_profile_options_from_block(data, options, NULL))
		game_variant_options_default(variant, options);
	return TRUE;
}

boolean playlist_profile_get_display_name(
	long playlist_profile_index,
	wchar_t *display_name)
{
	wchar_t *name = saved_game_file_get_display_name(playlist_profile_index);

	if (name)
	{
		ustrncpy(display_name, name, MAX_GAMENAME - 1);
		display_name[MAX_GAMENAME - 1] = 0;

		return TRUE;
	}

	return FALSE;
}

boolean playlist_profile_get(
	long playlist_profile_index,
	struct game_variant *variant)
{
	return playlist_profile_get_with_options(playlist_profile_index, variant, NULL);
}

boolean playlist_profile_get_with_options(
	long playlist_profile_index,
	struct game_variant *variant,
	struct game_variant_options *options)
{
	boolean success = FALSE;

	match_assert(
		"c:\\halo\\SOURCE\\saved games\\playlist_profile.c",
		217,
		variant);

	if (playlist_profile_index == NONE)
	{
		game_engine_playlist_next(0, 0, 4);
	}
	else
	{
		success = playlist_profile_read(playlist_profile_index, variant, options);
	}

	return success;
}

void playlist_profile_save(
	long playlist_profile_index,
	struct game_variant *variant)
{
	struct game_variant_options options;
	byte modes[PLAYLIST_PROFILE_MODE_OPTIONS_SIZE];

	/* port: the file's PC options kept, and its further options */
	if (playlist_profile_index != NONE)
	{
		playlist_profile_get_options(playlist_profile_index, &options);
		playlist_profile_get_mode_options(playlist_profile_index, modes);
		playlist_profile_save_with_modes(playlist_profile_index, variant, &options, modes);
	}

	return;
}

/* port: a gametype's PC options: the file's, else the defaults of its
variant (game_variant_options_default) */
boolean playlist_profile_get_options(
	long playlist_profile_index,
	struct game_variant_options *options)
{
	byte block[SAVED_GAME_FILE_BLOCK_SIZE];

	if (playlist_profile_index != NONE &&
		TEST_FLAG(playlist_profile_index, _saved_game_file_index_valid_bit) &&
		playlist_profile_read_block(playlist_profile_index, block))
	{
		if (!playlist_profile_options_from_block(block, options, NULL))
			game_variant_options_default((struct game_variant *)block, options);
		return TRUE;
	}
	game_variant_options_default(NULL, options);
	return FALSE;
}

boolean playlist_profile_get_mode_options(
	long playlist_profile_index,
	byte *modes)
{
	byte block[SAVED_GAME_FILE_BLOCK_SIZE];
	struct game_variant_options options;

	if (playlist_profile_index != NONE &&
		TEST_FLAG(playlist_profile_index, _saved_game_file_index_valid_bit) &&
		playlist_profile_read_block(playlist_profile_index, block))
	{
		if (playlist_profile_options_from_block(block, &options, modes))
			return TRUE;
	}
	network_rules_extended_options_default(modes);
	return FALSE;
}


/* port: a gametype saved with its PC options */
boolean playlist_profile_save_with_options(
	long playlist_profile_index,
	struct game_variant *variant,
	struct game_variant_options const *options)
{
	return playlist_profile_save_with_modes(playlist_profile_index, variant, options, NULL);
}

/* port: a gametype saved with its PC options and further options (NULL:
the defaults) */
boolean playlist_profile_save_with_modes(
	long playlist_profile_index,
	struct game_variant *variant,
	struct game_variant_options const *options,
	byte const *modes)
{
	match_assert(
		"c:\\halo\\SOURCE\\saved games\\playlist_profile.c",
		305,
		variant);

	if (playlist_profile_index != NONE)
	{
		game_engine_variant_cleanup(variant);
		/* (a write still running reads the options it was given: it ends
		first) */
		if (playlist_profile_globals.thread)
		{
			while (!thread_has_exited(playlist_profile_globals.thread))
			{
			}
			dispose_thread(playlist_profile_globals.thread);
			playlist_profile_globals.thread = NULL;
		}
#ifdef HALO_GAME_BROWSER
		if (!gametype_files_profile_writable(playlist_profile_index))
			return FALSE;
#endif
		playlist_profile_write_options = *options;
		if (modes)
			csmemcpy(playlist_profile_write_modes, modes, sizeof(playlist_profile_write_modes));
		else
		{
			network_rules_extended_options_default(playlist_profile_write_modes);
		}
		return playlist_profile_write(playlist_profile_index, variant);
	}

	return FALSE;
}

long playlist_profile_create_with_options(
	struct game_variant *variant,
	struct game_variant_options const *options)
{
	return playlist_profile_create_with_modes(variant, options, NULL);
}

long playlist_profile_create_with_modes(
	struct game_variant *variant,
	struct game_variant_options const *options, byte const *modes)
{
	long index = playlist_profile_new(0, variant->human_readable_game_description);
	if (index != NONE && !playlist_profile_save_with_modes(index, variant, options, modes))
	{
		/* Only the CREATE_NEW placeholder belongs to this attempt. Do not
		 * use playlist_profile_delete: the imported TOML belongs to the user. */
		if (!delete_enumerated_saved_game_file(index))
			error(_error_silent, "could not remove incomplete new gametype");
		return NONE;
	}
	return index;
}

/* ---------- private code */

/* port: whether the file at path already holds exactly block; the default
variants are written only when one is missing or different, rather than
rewritten every start (slow on SD cards) */
static boolean playlist_profile_default_file_matches(
	char const *path,
	byte const *block)
{
	byte existing[SAVED_GAME_FILE_BLOCK_SIZE];
	struct file_reference file;
	boolean matches = FALSE;

	if (file_reference_create_from_path(&file, path, FALSE) &&
		file_exists(&file) &&
		file_open(&file, FLAG(_permission_read_bit)))
	{
		matches =
			file_get_eof(&file) == SAVED_GAME_FILE_BLOCK_SIZE &&
			file_read(&file, SAVED_GAME_FILE_BLOCK_SIZE, existing) &&
			!csmemcmp(existing, block, SAVED_GAME_FILE_BLOCK_SIZE);
		file_close(&file);
	}

	return matches;
}

static void playlist_profile_create_default_profiles_on_disk(
	void)
{
	struct game_variant temporary;
	byte block[SAVED_GAME_FILE_BLOCK_SIZE];
	struct game_variant variant;
	struct file_reference file;
	char path[MAXIMUM_FILENAME_LENGTH+1];
	long string_list_index = tag_loaded(
		UNICODE_STRING_LIST_TAG,
		"ui\\default_multiplayer_game_setting_names");

	if (string_list_index != NONE)
	{
		long profile_index;

		/* port: then OpenCE's gametypes (game_modes.c), with their options,
		and the port's own */
		for (profile_index = 0;
			profile_index < FIRST_PORT_DEFAULT_PLAYLIST_PROFILE + playlist_profile_port_default_count();
			profile_index++)
		{
			wchar_t const *display_name;
			boolean file_written = FALSE;
			struct game_variant_options options;

			if (profile_index < playlist_profile_map_default_count())
			{
				variant = *playlist_profile_map_default_build(profile_index, &temporary);
			}
			else if (playlist_profile_default_is_game_mode(profile_index))
			{
				game_modes_gametype((short)(profile_index - NUMBER_OF_DEFAULT_PLAYLIST_PROFILES), &variant,
					&options);
			}
#ifdef HALO_GAME_BROWSER
			else
			{
				variant = *playlist_profile_port_defaults[profile_index - FIRST_PORT_DEFAULT_PLAYLIST_PROFILE].build(
					&temporary);
			}
#endif

			display_name = playlist_profile_default_name((short)profile_index, string_list_index);

			/* port: cleared, so the bytes past the checksum are the same
			every start (they were stack leftovers; the options' place, unless
			written below) */
			csmemset(block, 0, sizeof(block));
			csmemcpy(
				block,
				&variant,
				sizeof(struct game_variant));
			/* port: (OpenCE's have their own short names: game_modes.c) */
			if (!playlist_profile_default_is_game_mode(profile_index))
			{
				ustrncpy(
					(wchar_t *)block,
					display_name,
					MAXIMUM_GAME_VARIANT_NAME_LENGTH - 1);
			}
			((struct game_variant *)block)->human_readable_game_description[MAXIMUM_GAME_VARIANT_NAME_LENGTH - 1] = 0;
			((struct game_variant *)block)->flags |= (short)(profile_index << 8);
			saved_game_file_generate_checksum(
				block,
				PLAYLIST_PROFILE_CHECKSUM_DATA_SIZE,
				(XCALCSIG_SIGNATURE *)(block + PLAYLIST_PROFILE_CHECKSUM_DATA_SIZE));
			if (playlist_profile_default_is_game_mode(profile_index))
			{
				byte modes[PLAYLIST_PROFILE_MODE_OPTIONS_SIZE];
				int mode = NETWORK_RULES_MODE_NONE;
				switch (options.mode)
				{
				case _game_mode_swat: mode = NETWORK_RULES_MODE_SWAT; break;
				case _game_mode_infection: mode = NETWORK_RULES_MODE_INFECTION; break;
				case _game_mode_gun_game: mode = NETWORK_RULES_MODE_GUN_GAME; break;
				}
				network_rules_mode_options_builtin(mode, options.hardcore, modes);
				playlist_profile_options_to_block(block, &options, modes);
			}
#ifdef HALO_GAME_BROWSER
			/* port: a game modes layer built-in's PC options and further
			options (SWAT's loadout, Hardcore's flag: game_modes.c), after
			the checksum as a saved gametype's are */
			if (profile_index >= FIRST_PORT_DEFAULT_PLAYLIST_PROFILE &&
				playlist_profile_port_defaults[profile_index - FIRST_PORT_DEFAULT_PLAYLIST_PROFILE].mode_builtin != NONE)
			{
				struct game_variant_options options;
				byte modes[PLAYLIST_PROFILE_MODE_OPTIONS_SIZE];

				game_mode_builtin_options(
					playlist_profile_port_defaults[profile_index - FIRST_PORT_DEFAULT_PLAYLIST_PROFILE].mode_builtin,
					&variant, &options, modes);
				playlist_profile_options_to_block(block, &options, modes);
			}
#endif


			_snprintf(path, MAXIMUM_FILENAME_LENGTH, "z:\\saved\\playlists\\default_playlist\\%02d\\blam.lst", profile_index);
			path[MAXIMUM_FILENAME_LENGTH] = 0;
			if (playlist_profile_default_file_matches(path, block))
			{
				file_written = TRUE;
			}
			else
			{
				_snprintf(path, MAXIMUM_FILENAME_LENGTH, "z:\\saved\\playlists\\default_playlist\\%02d", profile_index);
				path[MAXIMUM_FILENAME_LENGTH] = 0;
				directory_create_or_delete_contents(path);
				csstrncat(path, "\\blam.lst", MAXIMUM_FILENAME_LENGTH);
				path[MAXIMUM_FILENAME_LENGTH] = 0;
			}

			if (!file_written &&
				file_reference_create_from_path(&file, path, FALSE) &&
				file_create(&file) &&
				file_open(&file, FLAG(_permission_write_bit)) &&
				file_set_position(&file, 0))
			{
				file_written = file_write(&file, sizeof(block), block);
				file_close(&file);
			}

			if (file_written == TRUE)
			{
				playlist_profile_globals.number_of_default_profiles++;
			}
			else
			{
				error(
					_error_silent,
					"failed to create default playlist profile file '%s' on disk",
					path);
			}
		}

		saved_game_files_notify_memory_units_changed();
	}
	else
	{
		HALO2(/* port: Halo 2 mode's menus load Halo 2's mainmenu.map, which has no Halo 1 ui tags: Halo 1's default variants are not there to list (Halo 2's are its own) */ if (!HALO2_MODE()))
		error(
			_error_silent,
			"failed to load localized default variant names string list tag; no default game variants enumerated");
	}

	return;
}

static boolean playlist_profile_read(
	long playlist_profile_index,
	struct game_variant *variant,
	struct game_variant_options *options)
{
	byte block[SAVED_GAME_FILE_BLOCK_SIZE];
	struct file_reference file;
	struct game_variant temporary;
	struct game_variant default_variant;
	boolean options_loaded = FALSE;
	XCALCSIG_SIGNATURE checksum;
	boolean success = FALSE;

	match_assert(
		"c:\\halo\\SOURCE\\saved games\\playlist_profile.c",
		396,
		variant);

	if (playlist_profile_globals.thread)
	{
		error(
			_error_silent,
			"waiting for asynchronous playlist profile io to finish...");
		while (!thread_has_exited(playlist_profile_globals.thread))
		{
		}
		dispose_thread(playlist_profile_globals.thread);
		playlist_profile_globals.thread = NULL;
	}

	if (TEST_FLAG(playlist_profile_index, _saved_game_file_index_valid_bit))
	{
		if (saved_game_files_take_mutex())
		{
			if (saved_game_file_open(&file, playlist_profile_index))
			{
				if (file_read(&file, sizeof(block), block))
				{
					saved_game_file_generate_checksum(
						block,
						PLAYLIST_PROFILE_CHECKSUM_DATA_SIZE,
						&checksum);

					if (!csmemcmp(
						&checksum,
						block + PLAYLIST_PROFILE_CHECKSUM_DATA_SIZE,
						sizeof(checksum)))
					{
						csmemcpy(
							variant,
							block,
							sizeof(struct game_variant));
						playlist_profile_loaded(variant);
						if (options)
							options_loaded = playlist_profile_options_from_block(block, options, NULL);
					}
					else
					{
						default_variant = *build_game_variant_slayer(&temporary);
						error(
							_error_silent,
							"checksum failed on playlist profile file, sanitizing memory resident version...");
						default_variant.flags = 0;
						ustrncpy(
							(wchar_t *)&default_variant,
							saved_game_file_get_display_name(playlist_profile_index),
							MAXIMUM_GAME_VARIANT_NAME_LENGTH - 1);
						default_variant.human_readable_game_description[MAXIMUM_GAME_VARIANT_NAME_LENGTH - 1] = 0;
						csmemcpy(
							variant,
							&default_variant,
							sizeof(struct game_variant));
					}

					success = TRUE;
				}
				else
				{
					error(
						_error_silent,
						"failed to read playlist profile from file");
				}

				saved_game_file_close(&file, playlist_profile_index);
			}
			else
			{
				error(
					_error_silent,
					"failed to open playlist profile file");
			}

			saved_game_files_release_mutex();
		}
		else
		{
			error(
				_error_silent,
				"failed to get saved game files mutex; perhaps another operation is in progress?");
		}
	}
	else
	{
		default_variant = *build_game_variant_slayer(&temporary);
		error(
			_error_silent,
			"checksum failed on playlist profile file, sanitizing memory resident version...");
		default_variant.flags = 0;
		ustrncpy(
			(wchar_t *)&default_variant,
			saved_game_file_get_display_name(playlist_profile_index),
			MAXIMUM_GAME_VARIANT_NAME_LENGTH - 1);
		default_variant.human_readable_game_description[MAXIMUM_GAME_VARIANT_NAME_LENGTH - 1] = 0;
		csmemcpy(
			variant,
			&default_variant,
			sizeof(struct game_variant));
		success = TRUE;
	}

	/* Legacy and recovered profiles inherit the variant actually returned. */
	if (success && options && !options_loaded)
		game_variant_options_default(variant, options);
	return success;
}

#ifdef HALO_GAME_BROWSER
static boolean playlist_profile_publish(void *input)
{
	struct playlist_profile_write_request *request = input;
	wchar_t previous[MAX_GAMENAME];
	wchar_t *name = request->variant.human_readable_game_description;
	long index = request->playlist_profile_index;

	/* The native block is still locked. Never export a failed rename
	 * under the prior title. A rejected companion also rolls back the name. */
	if (!name[0] || !playlist_profile_get_display_name(index, previous)) return FALSE;
	if (ustrcmp(previous, name) && !synchronize_metadata_display_name_with_profile_name(index, name))
		return FALSE;
	if (gametype_files_profile_saved(index, previous, &request->variant, &playlist_profile_write_options, playlist_profile_write_modes))
		return TRUE;
	if (ustrcmp(previous, name) && !synchronize_metadata_display_name_with_profile_name(index, previous))
		error(_error_silent, "failed to restore playlist title after companion rejection");
	return FALSE;
}
#endif

static unsigned long __stdcall playlist_profile_write_thread_proc(
	void *input)
{
	struct playlist_profile_write_request *request = input;
	boolean written = FALSE;
	byte block[SAVED_GAME_FILE_BLOCK_SIZE];

	match_assert(
		"c:\\halo\\SOURCE\\saved games\\playlist_profile.c",
		514,
		input);

	error(
		_error_silent,
		"begin playlist profile write");

	if (saved_game_files_take_mutex())
	{
		long playlist_profile_index = request->playlist_profile_index;
		struct game_variant *variant = &request->variant;

		/* port: the block cleared (the Xbox game wrote its stack's bytes
		after the signature), and the PC options after it */
		csmemset(block, 0, sizeof(block));
		csmemcpy(
			block,
			variant,
			sizeof(struct game_variant));
		saved_game_file_generate_checksum(
			block,
			sizeof(struct game_variant),
			(struct _XCALCSIG_SIGNATURE *)(block + sizeof(struct game_variant)));
		playlist_profile_options_to_block(block, &playlist_profile_write_options, playlist_profile_write_modes);

		boolean (*publish)(void *) = NULL;
#ifdef HALO_GAME_BROWSER
		publish = playlist_profile_publish;
#endif
		written = saved_game_file_write_playlist(playlist_profile_index, block, publish, request);
		if (!written)
			error(_error_silent, "failed to save playlist profile");
		else if (!publish)
			written = synchronize_metadata_display_name_with_profile_name(
				playlist_profile_index, (wchar_t *)variant);

		saved_game_files_release_mutex();
	}
	else
	{
		error(
			_error_silent,
			"failed to get saved game files mutex; perhaps another operation is in progress?");
	}

	error(
		_error_silent,
		"end playlist profile write");

	return written ? 0 : 1;
}

static boolean playlist_profile_write(
	long playlist_profile_index,
	struct game_variant *variant)
{
	match_assert(
		"c:\\halo\\SOURCE\\saved games\\playlist_profile.c",
		490,
		variant);

	if (playlist_profile_globals.thread)
	{
		error(
			_error_silent,
			"waiting for asynchronous playlist profile io to finish...");
		while (!thread_has_exited(playlist_profile_globals.thread))
		{
		}
		dispose_thread(playlist_profile_globals.thread);
		playlist_profile_globals.thread = NULL;
	}

	playlist_profile_globals.thread_input.playlist_profile_index = playlist_profile_index;
	csmemcpy(
		&playlist_profile_globals.thread_input.variant,
		variant,
		sizeof(struct game_variant));

#ifdef HALO_GAME_BROWSER
	/* The desktop UI and TOML importer need the actual save result before
	 * publishing the companion or remembering this profile as selected. */
	return playlist_profile_write_thread_proc(&playlist_profile_globals.thread_input) == 0;
#else
	return create_thread(
		0,
		playlist_profile_write_thread_proc,
		&playlist_profile_globals.thread_input,
		&playlist_profile_globals.thread);
#endif
}

/* port: a gametype file's block, read whole */
static boolean playlist_profile_read_block(
	long playlist_profile_index,
	byte *block)
{
	struct file_reference file;
	boolean success = FALSE;

	if (playlist_profile_globals.thread)
	{
		while (!thread_has_exited(playlist_profile_globals.thread))
		{
		}
		dispose_thread(playlist_profile_globals.thread);
		playlist_profile_globals.thread = NULL;
	}
	if (saved_game_files_take_mutex())
	{
		if (saved_game_file_open(&file, playlist_profile_index))
		{
			success = file_read(&file, SAVED_GAME_FILE_BLOCK_SIZE, block);
			saved_game_file_close(&file, playlist_profile_index);
		}
		saved_game_files_release_mutex();
	}
	return success;
}

struct playlist_profile_options_header
{
	unsigned long magic;
	word version;
	word size;
};

static boolean playlist_profile_options_from_block(
	byte const *block,
	struct game_variant_options *options,
	byte *modes)
{
	struct playlist_profile_options_header header;
	byte const *data = block + PLAYLIST_PROFILE_OPTIONS_OFFSET;
	unsigned long size;
	XCALCSIG_SIGNATURE checksum;

	csmemcpy(&header, data, sizeof(header));
	if (header.magic != PLAYLIST_PROFILE_OPTIONS_MAGIC ||
		!((header.version == PLAYLIST_PROFILE_OPTIONS_VERSION_FIRST &&
			(header.size == GAME_VARIANT_OPTIONS_V1_SIZE || header.size == sizeof(*options))) ||
		  (header.version == PLAYLIST_PROFILE_OPTIONS_VERSION &&
			(header.size == sizeof(*options) || header.size == sizeof(*options) + PLAYLIST_PROFILE_MODE_OPTIONS_SIZE))))
	{
		return FALSE;
	}
	size = sizeof(header) + header.size;
	saved_game_file_generate_checksum((byte *)data, size, &checksum);
	if (csmemcmp(&checksum, data + size, sizeof(checksum)))
		return FALSE;
	/* (version 1's: none of OpenCE's gametypes, their options the defaults) */
	game_modes_options_default(options);
	csmemcpy(options, data + sizeof(header), MIN(header.size, sizeof(*options)));
	if (modes)
	{
		if (header.size > sizeof(*options))
		{
			csmemcpy(modes, data + sizeof(header) + sizeof(*options), PLAYLIST_PROFILE_MODE_OPTIONS_SIZE);
			network_rules_extended_options_sanitize(modes);
		}
		else
			network_rules_extended_options_default(modes);
	}
	game_modes_options_sanitize(options);
	options->friendly_fire = (short)PIN(options->friendly_fire, 0, NUMBER_OF_FRIENDLY_FIRE_MODES - 1);
	options->radar_players = (byte)PIN(options->radar_players, 0, NUMBER_OF_RADAR_PLAYERS - 1);
	options->loadout = (byte)PIN(options->loadout, 0, NUMBER_OF_LOADOUTS - 1);
	options->no_map_weapons = options->no_map_weapons != FALSE;
	/* (the gravity rifle, a cut weapon, and the flamethrower, once loadout
	weapons: rocket launchers, as the game makes them) */
	if (options->primary_weapon >= NUMBER_OF_LOADOUT_WEAPONS)
		options->primary_weapon = _loadout_weapon_rocket_launcher;
	if (options->secondary_weapon >= NUMBER_OF_LOADOUT_WEAPONS)
		options->secondary_weapon = _loadout_weapon_rocket_launcher;
	return TRUE;
}

static void playlist_profile_options_to_block(
	byte *block,
	struct game_variant_options const *options,
	byte const *modes)
{
	struct playlist_profile_options_header header;
	byte *data = block + PLAYLIST_PROFILE_OPTIONS_OFFSET;
	byte defaults[PLAYLIST_PROFILE_MODE_OPTIONS_SIZE];
	unsigned long size;

	/* (version 1, the PC options alone, when the further options are the
	defaults: builds before the modes read only that, and would lose the PC
	options of a version 2 block) */
	network_rules_extended_options_default(defaults);
	header.magic = PLAYLIST_PROFILE_OPTIONS_MAGIC;
	if (!modes || !csmemcmp(modes, defaults, sizeof(defaults)))
	{
		header.version = PLAYLIST_PROFILE_OPTIONS_VERSION_FIRST;
		header.size = sizeof(*options);
	}
	else
	{
		header.version = PLAYLIST_PROFILE_OPTIONS_VERSION;
		header.size = sizeof(*options) + PLAYLIST_PROFILE_MODE_OPTIONS_SIZE;
	}
	size = sizeof(header) + header.size;
	csmemcpy(data, &header, sizeof(header));
	csmemcpy(data + sizeof(header), options, sizeof(*options));
	if (header.version == PLAYLIST_PROFILE_OPTIONS_VERSION)
		csmemcpy(data + sizeof(header) + sizeof(*options), modes, PLAYLIST_PROFILE_MODE_OPTIONS_SIZE);
	saved_game_file_generate_checksum(data, size, (XCALCSIG_SIGNATURE *)(data + size));
}

typedef char verify_playlist_profile_options_fit[
	PLAYLIST_PROFILE_OPTIONS_OFFSET + sizeof(struct playlist_profile_options_header) +
		sizeof(struct game_variant_options) + PLAYLIST_PROFILE_MODE_OPTIONS_SIZE + sizeof(XCALCSIG_SIGNATURE) <=
		SAVED_GAME_FILE_BLOCK_SIZE ? 1 : -1];
