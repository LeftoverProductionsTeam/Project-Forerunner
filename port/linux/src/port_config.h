/*
PORT_CONFIG.H

The native ports' settings, read from config.toml (port_config.c): next to
the executable on the desktop, in the data folder (the one holding maps/)
on Android, beside default.xbe (D:\) on the original Xbox. A missing file
is written with the defaults, commented out, so that a setting the player
has not chosen follows the version's default (a file from before that is
updated once). Each setting can also be set for one run with its HALO_*
environment variable, which wins over the file (the tools and the Android
app pass settings that way; the console has none).

Settings are named "section.key", as in the file: "display.vsync".
*/

#ifndef PORT_CONFIG_H
#define PORT_CONFIG_H

#include <stddef.h>

int config_boolean(const char *name);
/* whether config.toml has been read (the settings above read it first) */
int config_loaded_yet(void);
long config_integer(const char *name);
double config_real(const char *name);
/* never NULL; "" when unset */
const char *config_string(const char *name);
/* (Halo 2 and Halo 3 modes) the setting whose keys are in force for one of
[controls]' actions in a game (0 Halo, 2 Halo 2, 3 Halo 3): the game's own
table's ("controls_halo2.jump" for "controls.jump") when it names any, else
[controls]' own */
const char *config_game_binding(int game, const char *setting);
/* sets a setting from its value as text ("true", "60", "1.5", "all"), and
writes it into config.toml (only its line changes); 1 on success */
int config_write(const char *name, const char *value);
int config_write_boolean(const char *name, int value);
/* sets a setting for this run only, as its environment variable does
(config.toml is not changed); 1 on success */
int config_set(const char *name, const char *value);
/* a setting's value as text ("true", "60", "1.5", "all"); 0 if there is no
such setting */
int config_text(const char *name, char *text, size_t size);
/* the folder config.toml is in, with its separator */
void config_folder(char *path, size_t size);
/* a whole file (a UTF-8 path), NUL terminated, or NULL; free() it (the Android
guest has no SDL_LoadFile) */
char *config_file_read(const char *path, size_t *size);
/* whether config.toml (as a value, not commented out) or the environment
gives a setting its value, rather than its default */
int config_chosen(const char *name);
/* The active choice, including edits and resets since startup. */
/* Effective MAP DOWNLOADS policy for a verified playlist. */
const char *config_playlist_downloads(void);
int config_setting_set(const char *name);
const char *config_section_name(int index);

/* whether the setup screen asks each time */
int config_launcher_mode_asks(void);
/* the mode to start in without asking, as written ("" for none: the pack
whose menus game.pack_menus names, else vanilla): launcher.mode's, or
while it asks, an older file's launcher.default_mode, which Steam Deck
Game Mode plays and Play shows first */
const char *config_launcher_mode_named(void);
/* whether the player answered how to start (launcher.mode set, or an
older file's launcher.mode_choice) */
int config_launcher_mode_answered(void);
/* whether the player chose "ask each time" (launcher.mode written "ask"),
not only left it at its default */
int config_launcher_mode_asks_chosen(void);
/* a choice made ("ask", or a mode's id): launcher.mode written, and an
older file's launcher.mode_choice commented out where it is (nothing
added); and with a mode, its launcher.default_mode too. Whether it was
written */
int config_launcher_mode_choose(const char *mode);
/* a setting's default, as text; 0 if there is no such setting */
int config_default(const char *name, char *text, size_t size);
/* in a packaged install (platform_packaged), where update.auto is off: the
value config.toml or HALO_UPDATE_AUTO gave it, whether the game still looks
for a new version to say so (updater.c) */
int config_packaged_update_check(void);
/* The settings an existing config.toml has that a new version's defaults
would change (display.anti_aliasing, display.shadow_resolution,
display.menus, audio.buffer_frames on Android), until the player is asked:
the count, and in text one line a change, in words. They keep their old
values meanwhile, and the file is left as it is. A new file has the new
defaults and none pending; so has the dedicated server. */
int config_new_defaults_pending(char *text, size_t size);
/* the player's answer, once: 1 to follow the new defaults (a value an older
version wrote beside the commented one is taken out), 0 to keep the old
values, written into config.toml so that they stay. Either way
game.defaults_answered is written, so the question does not come again */
void config_new_defaults_answer(int use_new);
/* how many times config_write has changed a setting: what keeps one reads
it again when this moves */
unsigned long config_changes(void);
/* (the tests') the first setting or environment variable named twice: 1
and its name, else 0 */
int config_duplicate_setting(char *name, size_t size);

/* ---------- every setting, for the setup screen's Settings (launcher.c) */

enum
{
	CONFIG_KIND_BOOLEAN,
	CONFIG_KIND_INTEGER,
	CONFIG_KIND_REAL,
	CONFIG_KIND_STRING,
};

/* the table's setting at index, in its order: NULL past the end, "" for one
that is not this build's */
const char *config_setting_name(int index);
/* a setting's kind (CONFIG_KIND_*), -1 for none of this build's */
int config_setting_kind(const char *name);
/* the words a setting takes (display.mode's "windowed", ...), as config.toml
is checked against them: the one at index, NULL past the last or for a
setting that takes any text */
const char *config_setting_word(const char *name, int index);
/* a setting back to its default: its line in config.toml commented out, so
that it follows the version's default again; 1 on success */
int config_reset(const char *name);

/* ---------- the console's setting command (source/main/console.c) */

/* what a line the command says is: plain output, a note, a refusal */
enum
{
	CONFIG_SAY_OUTPUT,
	CONFIG_SAY_NOTE,
	CONFIG_SAY_ERROR,
};

/* "setting <key> [<value>]", arguments being what follows the word: with
a value, the setting set as config.toml would set it and written there,
then said; without one, said with its default; with nothing, or a key's
start, the settings whose names start so listed. A key that is none is
refused in a plain line. network_game: a network game is on, whose holds
the command says of a setting it holds. Each line goes to say */
void config_console_command(const char *arguments, int network_game, void (*say)(int kind, const char *text));
int config_override(const char *name, const char *value, const char *note);
void config_override_clear(const char *name);
const char *config_override_note(const char *name);
int config_setting_retired(const char *name);
const char *config_lighting_shown(void);
int config_lighting_choose(const char *level);
const char *config_lighting_knob(int index);

/* whether this is a dedicated server (server.enabled, --server,
HALO_SERVER: port/linux/src/server_mode.c), whose settings the file holds */
int config_server_mode_enabled(void);

/* a setting, for a list of them (a dedicated server's Settings page): the
one at index; 0 past the last */
struct config_setting_info
{
	const char *name;
	/* "boolean", "integer", "real" or "string" */
	const char *type;
	/* NULL: none */
	const char *environment;
	const char *comment;
	/* as text, a string's without its quotes */
	char default_text[300];
	/* its environment variable sets it for this run */
	int pinned;
	/* this build writes it into config.toml */
	int written;
};
int config_setting_info(int index, struct config_setting_info *info);

/* the settings whose names begin with prefix ("server.") read from
config.toml again, but for those their environment variables set; 1 on
success (a file that cannot be read leaves them as they were) */
int config_reload(const char *prefix);

#endif
