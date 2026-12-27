/*
GAMETYPE_FILES.C

The player's game type files and the game's saved gametypes, kept as one
(gametype_files.h). A file is the dedicated server's (server/docs/
playlists.md, Game type files): its base, a built-in game type, and the
settings it changes, read and written by the server's own code
(server/src/server_config.c) and played as the server plays it
(server/src/server_gametype_variant.c). So a game type made in the game's
editors plays the same on a dedicated server whose admin/gametypes it is
copied to, and one from a server plays the same hosted here.

The game's gametype lists are its saved gametypes (playlist_profile.c), so
each file has one of the same name: a saved gametype written (any of the
menus' editors) writes its file, and one deleted deletes it; the files that
have none, or were changed by hand, become saved gametypes as the menus'
map loads. A file wins over its saved gametype only when they differ in
what a file holds.
*/

#ifdef HALO_GAME_BROWSER

#include "cseries.h"
#include "game/game_engine.h"
#include "saved games/playlist_profile.h"
#include "saved games/saved_game_files.h"
#include "text/unicode.h"

#include "../../../server/src/server_config.h"
#include "../../../server/src/server_gametype_variant.h"
#include "../src/gametype_folder.h"
#include "../src/port_folders.h"
#include "gametype_files.h"
#include "../src/server_mode.h"
#if HALO_SERVER_BUILD
#include "server_gametypes.h"
#endif

#include <stdio.h>
#include <string.h>
#include <xtl.h>

const char *platform_folder(enum port_folder folder);
void platform_log(char const *format, ...);

/* ---------- constants */

enum
{
	/* the saved gametypes and files looked at, at most (the menus' lists') */
	MAXIMUM_GAMETYPES = 100,
	/* (a saved gametype's index: a built-in's, which is never written) */
	READ_ONLY_BIT = 0x40000000,
};

/* ---------- globals */

/* (a saved gametype written from a file: its file is not written back) */
static boolean gametype_files_importing;

/* File-only modes share the menu's bounded import pass. Keep the host
 * picker independent of playlist IDs and the profile editor's serializer. */
static struct
{
	char stem[GAMETYPE_FOLDER_NAME_SIZE];
	char title[SERVER_GAMETYPE_TITLE_SIZE];
	struct game_variant variant;
	struct game_variant_options options;
} opence_files[MAXIMUM_GAMETYPES];
static long opence_count;

/* ---------- private code */

static char const *folder(
	void)
{
	return platform_folder(_port_folder_gametypes);
}

/* a saved gametype's name as a file's (printable ASCII, 11 characters) */
static boolean profile_title(
	long profile_index,
	char *title)
{
	wchar_t name[MAX_GAMENAME];
	long index;

	title[0] = 0;
	if (profile_index == NONE || !playlist_profile_get_display_name(profile_index, name))
		return FALSE;
	/* A truncated or lossy display name could match a different preset. */
	for (index = 0; index < SERVER_GAMETYPE_TITLE_SIZE - 1 && name[index]; index++)
	{
		if (name[index] < 0x20 || name[index] > 0x7E)
			return FALSE;
		title[index] = (char)name[index];
	}
	title[index] = 0;
	return title[0] != 0 && !name[index];
}

static boolean titles_match(
	char const *a,
	char const *b)
{
	for (; *a && *b; a++, b++)
	{
		char x = *a >= 'A' && *a <= 'Z' ? (char)(*a - 'A' + 'a') : *a;
		char y = *b >= 'A' && *b <= 'Z' ? (char)(*b - 'A' + 'a') : *b;

		if (x != y)
			return FALSE;
	}
	return !*a && !*b;
}

/* a game type's name in the game: its file's, else the file's name (as
much of it as fits) */
static void file_title(
	struct server_gametype const *gametype,
	char const *name,
	char *title)
{
	snprintf(title, SERVER_GAMETYPE_TITLE_SIZE, "%s", gametype->set[SERVER_GAMETYPE_NAME] ? gametype->title : name);
}

/* whether two game types are the same in what a file holds (their names
aside) */
static boolean gametypes_same(
	struct server_gametype const *a,
	struct server_gametype const *b)
{
	short field;

	for (field = SERVER_GAMETYPE_BASE; field < SERVER_GAMETYPE_FIELDS; field++)
	{
		if (!a->set[field] != !b->set[field] || (a->set[field] && a->values[field] != b->values[field]))
			return FALSE;
	}
	return TRUE;
}

/* The display name can differ from the file stem. Keep this menu's
 * bindings only. A changed file or two files with the same title require
 * the owner to resolve the conflict before saving or deleting a preset. */
static struct
{
	char title[SERVER_GAMETYPE_TITLE_SIZE];
	char stem[GAMETYPE_FOLDER_NAME_SIZE];
	unsigned long stamp;
	boolean ambiguous;
} gametype_sources[MAXIMUM_GAMETYPES];

static unsigned long rules_stamp(const unsigned char *data, int length)
{
	unsigned long hash = 2166136261ul;
	int i;

	for (i = 0; i < length; ++i)
		hash = ((hash ^ data[i]) * 16777619ul) & 0xFFFFFFFFul;
	return hash;
}

static int source_slot(const char *title)
{
	int i, free_slot = NONE;

	for (i = 0; i < MAXIMUM_GAMETYPES; ++i)
	{
		if (!gametype_sources[i].stem[0])
			free_slot = i;
		else if (titles_match(gametype_sources[i].title, title))
			return i;
	}
	return free_slot;
}

static void source_remember(const char *title, const char *stem, const char *text, int length)
{
	int i = source_slot(title);

	if (i == NONE)
		return;
	if (gametype_sources[i].stem[0] && strcmp(gametype_sources[i].stem, stem))
	{
		gametype_sources[i].ambiguous = TRUE;
		return;
	}
	snprintf(gametype_sources[i].title, sizeof(gametype_sources[i].title), "%s", title);
	snprintf(gametype_sources[i].stem, sizeof(gametype_sources[i].stem), "%s", stem);
	gametype_sources[i].stamp = rules_stamp((const unsigned char *)text, length);
}

static boolean source_name(const char *title, char *name)
{
	int i = source_slot(title);

	if (i != NONE && gametype_sources[i].stem[0])
	{
		static char text[GAMETYPE_FOLDER_TEXT_SIZE];
		int length = gametype_folder_read(folder(), gametype_sources[i].stem, text, sizeof(text));

		if (gametype_sources[i].ambiguous || length < 0 ||
			rules_stamp((const unsigned char *)text, length) != gametype_sources[i].stamp)
		{
			platform_log("game types: preserving changed or ambiguous source for %s", title);
			return FALSE;
		}
		snprintf(name, GAMETYPE_FOLDER_NAME_SIZE, "%s", gametype_sources[i].stem);
		return TRUE;
	}
	gametype_files_name(title, name, GAMETYPE_FOLDER_NAME_SIZE);
	return TRUE;
}

static enum gametype_save_result file_write(
	struct server_gametype const *gametype,
	char const *name,
	const char *legacy)
{
	static char text[SERVER_GAMETYPE_TEXT_SIZE];
	static struct server_gametype check;
	char error[SERVER_CONFIG_ERROR_SIZE];

	char previous[SERVER_GAMETYPE_TITLE_SIZE], requested[SERVER_GAMETYPE_TITLE_SIZE];
	int absent;
	int length = gametype_folder_read_checked(folder(), name, text, sizeof(text), &absent);

	/* Different titles can normalize to the same stem. Preserve unreadable
	 * files too, including hand-edited rules with a syntax error. */
	if (!absent)
	{
		if (legacy)
			return GAMETYPE_SAVE_CONFLICT;
		if (length < 0 || !server_gametype_parse(text, (size_t)length, &check, error, sizeof(error)))
		{
			platform_log("game types: preserving unreadable %s.toml", name);
			return GAMETYPE_SAVE_FAILED;
		}
		file_title(&check, name, previous);
		file_title(gametype, name, requested);
		if (!titles_match(previous, requested))
		{
			platform_log("game types: %s.toml belongs to %s", name, previous);
			return GAMETYPE_SAVE_CONFLICT;
		}
	}
	if (server_gametype_format(gametype, name, text, sizeof(text)) < 0 ||
		!server_gametype_parse(text, strlen(text), &check, error, sizeof(error)))
	{
		platform_log("game types: %s does not make a file the server reads", name);
		return GAMETYPE_SAVE_FAILED;
	}
	if (!(legacy ? gametype_folder_create(folder(), name, text) : gametype_folder_write(folder(), name, text)))
	{
		platform_log("game types: could not write %s/%s.toml", folder(), name);
		return GAMETYPE_SAVE_FAILED;
	}
	if (legacy && !gametype_folder_blam_mark(folder(), legacy))
	{
		/* Roll back only the exclusive creation and only if no other
		 * writer has touched it since. A later load can retry safely. */
		static char current[GAMETYPE_FOLDER_TEXT_SIZE];
		int read = gametype_folder_read(folder(), name, current, sizeof(current));

		if (read == (int)strlen(text) && !memcmp(current, text, (size_t)read))
			gametype_folder_remove(folder(), name);
		platform_log("game types: could not record import of %s in blam_imported.txt", name);
		return GAMETYPE_SAVE_FAILED;
	}
	file_title(gametype, name, requested);
	source_remember(requested, name, text, (int)strlen(text));
	platform_log("game types: saved %s.toml", name);
	return GAMETYPE_SAVE_OK;
}

/* a game type's variant and PC options, its name its own */
static void gametype_title(struct game_variant *variant, char const *title)
{
	long index;

	for (index = 0; index < (long)NUMBEROF(variant->human_readable_game_description) - 1 && title[index]; index++)
		variant->human_readable_game_description[index] = (wchar_t)(unsigned char)title[index];
	for (; index < (long)NUMBEROF(variant->human_readable_game_description); index++)
		variant->human_readable_game_description[index] = 0;
}

static void gametype_build(
	struct server_gametype const *gametype,
	char const *title,
	struct game_variant *variant,
	struct game_variant_options *options)
{
	server_gametype_variant_build(gametype, variant, options);
	gametype_title(variant, title);
}

/* a saved gametype made or written from a game type: its index, else NONE */
static long profile_write(
	struct server_gametype const *gametype,
	char const *title)
{
	struct game_variant variant;
	struct game_variant_options options;
	long profile_index = gametype_files_profile_find(title);

	gametype_build(gametype, title, &variant, &options);
	if (profile_index == NONE)
	{
		wchar_t name[SERVER_GAMETYPE_TITLE_SIZE];
		long index;

		for (index = 0; title[index] && index < SERVER_GAMETYPE_TITLE_SIZE - 1; index++)
			name[index] = (wchar_t)(unsigned char)title[index];
		name[index] = 0;
		profile_index = playlist_profile_new(0, name);
		if (profile_index == NONE)
		{
			platform_log("game types: could not make a saved gametype named %s (another saved game has the name?)",
				title);
			return NONE;
		}
	}
	gametype_files_importing = TRUE;
	playlist_profile_save_with_options(profile_index, &variant, &options);
	gametype_files_importing = FALSE;
	return profile_index;
}

/* ---------- public code */

void gametype_files_name(
	char const *title,
	char *name,
	long size)
{
	long length = 0;
	boolean separator = FALSE;

	if (size <= 0)
		return;
	for (; title && *title && length < size - 1 && length < GAMETYPE_FOLDER_NAME_SIZE - 1; title++)
	{
		char character = *title >= 'A' && *title <= 'Z' ? (char)(*title - 'A' + 'a') : *title;

		if ((character >= 'a' && character <= 'z') || (character >= '0' && character <= '9'))
		{
			if (separator && length)
				name[length++] = '_';
			separator = FALSE;
			if (length < size - 1)
				name[length++] = character;
		}
		else
			separator = TRUE;
	}
	name[length] = 0;
	if (!length)
		snprintf(name, (size_t)size, "gametype");
	/* (a server plays a built-in of the name in a file's place) */
	if (server_builtin_find(name) >= 0 && strlen(name) + 7 < (size_t)size)
		strcat(name, "_custom");
}

long gametype_files_profile_find(
	char const *title)
{
	long indices[MAXIMUM_GAMETYPES];
	word count = MAXIMUM_GAMETYPES;
	word index;

	if (!title || !*title)
		return NONE;
	playlist_profiles_enumerate_available_to_local_player_index(0, &count, indices);
	for (index = 0; index < count; index++)
	{
		char name[SERVER_GAMETYPE_TITLE_SIZE];

		if (!((unsigned long)indices[index] & READ_ONLY_BIT) && profile_title(indices[index], name) &&
			titles_match(name, title))
		{
			return indices[index];
		}
	}
	return NONE;
}

enum gametype_save_result gametype_files_save(struct server_gametype const *gametype)
{
	char file_name[GAMETYPE_FOLDER_NAME_SIZE];
	char title[SERVER_GAMETYPE_TITLE_SIZE];
	enum gametype_save_result result;

	if (!source_name(gametype->title, file_name))
		return GAMETYPE_SAVE_CONFLICT;
	result = file_write(gametype, file_name, NULL);
	if (result != GAMETYPE_SAVE_OK)
		return result;
	/* A committed file can be imported again if the profile list is full. */
	file_title(gametype, file_name, title);
	return profile_write(gametype, title) == NONE ? GAMETYPE_SAVE_FILE_ONLY : GAMETYPE_SAVE_OK;
}

void gametype_files_profile_saved(
	long profile_index,
	struct game_variant const *variant,
	struct game_variant_options const *options)
{
	struct server_gametype gametype;
	char title[SERVER_GAMETYPE_TITLE_SIZE];
	char name[GAMETYPE_FOLDER_NAME_SIZE];

	if (gametype_files_importing || ((unsigned long)profile_index & READ_ONLY_BIT) ||
		!profile_title(profile_index, title))
	{
		return;
	}
	server_gametype_variant_capture(variant, options, title, &gametype);
	if (source_name(title, name))
		file_write(&gametype, name, NULL);
}

void gametype_files_profile_deleted(
	long profile_index)
{
	static char text[GAMETYPE_FOLDER_TEXT_SIZE];
	struct server_gametype gametype;
	char title[SERVER_GAMETYPE_TITLE_SIZE];
	char shown[SERVER_GAMETYPE_TITLE_SIZE];
	char name[GAMETYPE_FOLDER_NAME_SIZE];
	char error[SERVER_CONFIG_ERROR_SIZE];
	int length;

	if (((unsigned long)profile_index & READ_ONLY_BIT) || !profile_title(profile_index, title))
		return;
	if (!source_name(title, name))
		return;
	length = gametype_folder_read(folder(), name, text, sizeof(text));
	/* (only the file of this gametype: another name can make the same
	file's) */
	if (length < 0 || !server_gametype_parse(text, (size_t)length, &gametype, error, sizeof(error)))
		return;
	file_title(&gametype, name, shown);
	if (titles_match(shown, title) && gametype_folder_remove(folder(), name))
	{
		int i = source_slot(title);

		if (i != NONE)
			memset(&gametype_sources[i], 0, sizeof(gametype_sources[i]));
		platform_log("game types: deleted %s.toml", name);
	}
}

/* Legacy game type files adapted from ChupathingyCE d2c55e9ea6 (Milenko). */
/* (server_gametype_from_blam's note of a name cut short) */
#define BLAM_NAME_CUT "the name cut to 11 characters"

/* A legacy folder can contain bytes that are invalid in a rules title.
 * Keep the decoded title if possible, otherwise use a safe base name. */
static const char *blam_folder_title(const char *directory, boolean named)
{
	size_t i;

	for (i = 0; directory[i]; ++i)
		if ((unsigned char)directory[i] < 0x20 || (unsigned char)directory[i] > 0x7E)
			return named ? NULL : "Imported";
	if (i == strspn(directory, " "))
		return named ? NULL : "Imported";
	return named && i >= SERVER_GAMETYPE_TITLE_SIZE ? NULL : directory;
}

/* a title for a game type from a blam.lst no other game type has (not a
file's, not a saved gametype's): its own, else with " 2" to " 9" in its last
characters. TRUE, with its file's name */
static boolean blam_title(
	char *title,
	char *name,
	long name_size)
{
	static char text[GAMETYPE_FOLDER_TEXT_SIZE];
	char base[SERVER_GAMETYPE_TITLE_SIZE];
	int number, absent;

	snprintf(base, sizeof(base), "%s", title);
	for (number = 1; number <= 9; number++)
	{
		if (number > 1)
			snprintf(title, SERVER_GAMETYPE_TITLE_SIZE, "%.*s %d", SERVER_GAMETYPE_TITLE_SIZE - 3, base, number);
		gametype_files_name(title, name, name_size);
		gametype_folder_read_checked(folder(), name, text, sizeof(text), &absent);
		if (absent && gametype_files_profile_find(title) == NONE)
		{
			/* Player profiles and playlists share the U: namespace. */
			wchar_t display[SERVER_GAMETYPE_TITLE_SIZE];
			int i;

			for (i = 0; title[i]; ++i)
				display[i] = (wchar_t)(unsigned char)title[i];
			display[i] = 0;
			if (saved_game_file_name_unique(display))
				return TRUE;
		}
	}
	return FALSE;
}

/* Halo PC's, Custom Edition's and the Mac's game types put in the folder
(each a folder that holds a blam.lst, as those games keep them): a game
type file made from each one that was not made one before, with what did
not carry over logged. The blam.lst is only read */
static void blam_import(
	void)
{
	static char names[MAXIMUM_GAMETYPES][GAMETYPE_FOLDER_BLAM_NAME_SIZE];
	static unsigned char bytes[GAMETYPE_FOLDER_BLAM_SIZE];
	int count = gametype_folder_list_blam(folder(), names, MAXIMUM_GAMETYPES);
	int index;

	for (index = 0; index < count; index++)
	{
		struct server_gametype gametype;
		char notes[SERVER_CONFIG_ERROR_SIZE * 2];
		char error[SERVER_CONFIG_ERROR_SIZE];
		char line[GAMETYPE_FOLDER_BLAM_NAME_SIZE + 16];
		char name[GAMETYPE_FOLDER_NAME_SIZE];
		unsigned long hash;
		int length = gametype_folder_read_blam(folder(), names[index], bytes, sizeof(bytes));
		int imported;
		boolean cut;
		const char *fallback;

		if (length < 0)
		{
			platform_log("game types: %s/blam.lst is unreadable or too large", names[index]);
			continue;
		}
		hash = rules_stamp(bytes, length);
		snprintf(line, sizeof(line), "%s|%08lx", names[index], hash);
		imported = gametype_folder_blam_done(folder(), line);
		if (imported < 0)
		{
			platform_log("game types: cannot access blam_imported.txt, skipping legacy import");
			return;
		}
		if (imported)
			continue;
		if (!server_gametype_from_blam(bytes, (size_t)length, &gametype, notes, sizeof(notes), error, sizeof(error)))
		{
			platform_log("game types: %s/blam.lst is not read: %s", names[index], error);
			continue;
		}
		/* (no name, or one too long to keep whole: its folder's, if it fits,
		and the reading's note of the cut, its first, gone) */
		cut = !strncmp(notes, BLAM_NAME_CUT, strlen(BLAM_NAME_CUT));
		fallback = cut || !gametype.set[SERVER_GAMETYPE_NAME] ?
			blam_folder_title(names[index], gametype.set[SERVER_GAMETYPE_NAME]) : NULL;
		if (fallback)
		{
			snprintf(gametype.title, sizeof(gametype.title), "%s", fallback);
			gametype.set[SERVER_GAMETYPE_NAME] = 1;
			if (cut)
			{
				char const *rest = notes + strlen(BLAM_NAME_CUT);

				if (!strncmp(rest, "; ", 2))
					rest += 2;
				memmove(notes, rest, strlen(rest) + 1);
			}
		}
		if (!blam_title(gametype.title, name, sizeof(name)))
		{
			platform_log("game types: %s/blam.lst is not read: nine game types have its name", names[index]);
			continue;
		}
		if (file_write(&gametype, name, line) != GAMETYPE_SAVE_OK)
			continue;
		profile_write(&gametype, gametype.title);
		platform_log("game types: %s/blam.lst is %s.toml (%s)%s%s", names[index], name, gametype.title,
			notes[0] ? ": " : "", notes);
	}
}

void gametype_files_import(
	void)
{
	static char names[MAXIMUM_GAMETYPES][GAMETYPE_FOLDER_NAME_SIZE];
	static char text[GAMETYPE_FOLDER_TEXT_SIZE];
	int count = gametype_folder_list(folder(), names, MAXIMUM_GAMETYPES);
	int index;

	opence_count = 0;
	memset(gametype_sources, 0, sizeof(gametype_sources));
	for (index = 0; index < count; index++)
	{
		struct server_gametype gametype;
		char error[SERVER_CONFIG_ERROR_SIZE];
		char title[SERVER_GAMETYPE_TITLE_SIZE];
		int length = gametype_folder_read(folder(), names[index], text, sizeof(text));
		long profile_index;

		if (length < 0 || !server_gametype_parse(text, (size_t)length, &gametype, error, sizeof(error)))
		{
#if HALO_SERVER_BUILD
			/* Legacy playlist serialization loses OpenCE-only rules. Keep the
			 * authored file intact and leave matching saved profiles alone. */
			if (length >= 0)
			{
				struct game_variant variant;
				struct game_variant_options options;
				char why[SERVER_CONFIG_ERROR_SIZE];
				snprintf(title, sizeof(title), "%s", names[index]);
				if (server_gametype_opence_text(text, length, &variant, &options, title, sizeof(title), why, sizeof(why)))
				{
					/* At most one entry per file in the MAXIMUM_GAMETYPES list. */
					gametype_title(&variant, title);
					snprintf(opence_files[opence_count].stem, GAMETYPE_FOLDER_NAME_SIZE, "%s", names[index]);
					snprintf(opence_files[opence_count].title, SERVER_GAMETYPE_TITLE_SIZE, "%s", title);
					opence_files[opence_count].variant = variant;
					opence_files[opence_count].options = options;
					opence_count++;
					platform_log("game types: %s.toml available as file:%s (OpenCE rules, file only)",
						names[index], names[index]);
					continue;
				}
			}
#endif
			platform_log("game types: %s.toml is not read: %s", names[index], length < 0 ? "too large" : error);
			continue;
		}
		file_title(&gametype, names[index], title);
		source_remember(title, names[index], text, length);
		profile_index = gametype_files_profile_find(title);
		if (profile_index != NONE)
		{
			struct game_variant variant;
			struct game_variant_options options;
			struct server_gametype saved, filed;

			/* (the same game: left as it is. Both as a file of the game
			they make holds them: a file may give a setting its base's
			value) */
			if (!playlist_profile_get(profile_index, &variant))
				continue;
			playlist_profile_get_options(profile_index, &options);
			server_gametype_variant_capture(&variant, &options, title, &saved);
			gametype_build(&gametype, title, &variant, &options);
			server_gametype_variant_capture(&variant, &options, title, &filed);
			if (gametypes_same(&saved, &filed))
				continue;
		}
		if (profile_write(&gametype, title) != NONE)
			platform_log("game types: %s.toml is the saved gametype %s", names[index], title);
	}
	/* Reserve the titles of existing TOML files before assigning new names.
	 * Older profiles are never exported or migrated by this importer. */
	blam_import();
}

long gametype_files_opence_count(void)
{
	return opence_count;
}

char const *gametype_files_opence_stem(long index)
{
	return VALID_INDEX(index, opence_count) ? opence_files[index].stem : NULL;
}

char const *gametype_files_opence_title(long index)
{
	return VALID_INDEX(index, opence_count) ? opence_files[index].title : NULL;
}

boolean gametype_files_opence_preview(long index, struct game_variant *variant, struct game_variant_options *options)
{
	if (!VALID_INDEX(index, opence_count))
		return FALSE;
	if (variant)
		*variant = opence_files[index].variant;
	if (options)
		*options = opence_files[index].options;
	return TRUE;
}

/* Milenko, ChupathingyCE 965a7792c4b0655b46e7e77a25ec538fb4efbf31.
 * Only the canonical stem or the authored title identifies the variant. */
boolean gametype_files_read_game(
	char const *name,
	struct game_variant *variant,
	struct game_variant_options *options)
{
	static char text[GAMETYPE_FOLDER_TEXT_SIZE];
	struct server_gametype gametype;
	char error[SERVER_CONFIG_ERROR_SIZE];
	char title[SERVER_GAMETYPE_TITLE_SIZE];
	char canonical[GAMETYPE_FOLDER_NAME_SIZE];
	int length = gametype_folder_read_for_play(folder(), name, canonical, text, sizeof(text));

	if (length < 0)
	{
		platform_log("game types: cannot load file:%s: %s", name ? name : "",
			length == GAMETYPE_FOLDER_AMBIGUOUS ? "rename conflicting TOML files that differ only by case" :
			length == GAMETYPE_FOLDER_INVALID ? "use a 1-31 character game type stem without a path or extension" :
			"missing, unreadable or too large");
		return FALSE;
	}
	if (!server_gametype_parse(text, (size_t)length, &gametype, error, sizeof(error)))
	{
#if HALO_SERVER_BUILD
		char why[SERVER_CONFIG_ERROR_SIZE];
		snprintf(title, sizeof(title), "%s", canonical);
		if (!server_gametype_opence_text(text, length, variant, options, title, sizeof(title), why, sizeof(why)))
		{
			platform_log("game types: %s.toml is not read: %s (OpenCE: %s)", canonical, error, why);
			return FALSE;
		}
		gametype_title(variant, title);
#else
		platform_log("game types: %s.toml is not read: %s", canonical, error);
		return FALSE;
#endif
	}
	else
	{
		file_title(&gametype, canonical, title);
		gametype_build(&gametype, title, variant, options);
	}
	platform_log("game types: loaded %s.toml as %s (engine %d, score %d)", canonical, title,
		(int)variant->game_engine_index, (int)variant->universal_variant.score_to_win);
	return TRUE;
}

#endif
