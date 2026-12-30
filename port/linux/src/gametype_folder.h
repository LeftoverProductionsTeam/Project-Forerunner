/*
GAMETYPE_FOLDER.H

The player's game type files: <save root>/gametypes/<name>.toml, in the
dedicated server's format (server/docs/playlists.md, Game type files), so
that one can be copied to a server's admin/gametypes and back. The files'
text only: the game reads and writes them with the server's parser
(server/src/server_config.c) and plays them as the server does
(server/src/server_gametype_variant.c, port/linux/game/gametype_files.c).

Each function takes the folder, so the tests (port/linux/tests/
gametype_folder_test.c) run them on a scratch folder; the game passes
platform_folder(_port_folder_gametypes). No SDL or game dependency.
*/

#ifndef __HALO_GAMETYPE_FOLDER_H
#define __HALO_GAMETYPE_FOLDER_H

enum
{
	/* a file's name without .toml, with its end: 1 to 31 of a-z, 0-9, _
	and -, the first a letter or digit (the server's game type names) */
	GAMETYPE_FOLDER_NAME_SIZE = 32,
	/* a file's text, at most (the server's SERVER_GAMETYPE_TEXT_SIZE) */
	GAMETYPE_FOLDER_TEXT_SIZE = 4096,
	/* a Halo PC, Custom Edition or Mac game type's folder's name, at most
	(with its end), and its blam.lst, at most (Halo PC's are 8192 bytes,
	the record at the start) */
	GAMETYPE_FOLDER_BLAM_NAME_SIZE = 128,
	GAMETYPE_FOLDER_BLAM_SIZE = 8192,
};

/* whether name is a game type file's name */
#ifdef _WIN32
/* Nonblocking, shared by desktop preset editors. */
int gametype_folder_lock(const char *folder);
void gametype_folder_unlock(int lock);
#endif

int gametype_folder_name_valid(const char *name);

/* the names of the folder's game type files (those with a valid name),
sorted, at most maximum: their count */
int gametype_folder_list(const char *folder, char names[][GAMETYPE_FOLDER_NAME_SIZE], int maximum);

/* a file's text into text (size bytes, ended): its length, or -1 if there
is no such file or it is larger than size - 1 bytes */
int gametype_folder_read(const char *folder, const char *name, char *text, int size);
/* Only a missing file is safe to create after a failed read. */
int gametype_folder_read_checked(const char *folder, const char *name, char *text, int size, int *absent);

/* A file:<stem> launch may spell the stem with ASCII capitals. Resolve one
 * exact file, returning its lowercase game ID separately from its text.
 * A case collision is never resolved by directory enumeration order. */
enum { GAMETYPE_FOLDER_AMBIGUOUS = -2, GAMETYPE_FOLDER_INVALID = -3 };
int gametype_folder_read_for_play(const char *folder, const char *name, char canonical[GAMETYPE_FOLDER_NAME_SIZE],
	char *text, int size);

/* a file written whole (a new file beside it, renamed over it), the folder
made if it is not there: 1, else 0 (nothing changed) */
int gametype_folder_write(const char *folder, const char *name, const char *text);

/* a file deleted: 1, else 0 (there was none) */
int gametype_folder_remove(const char *folder, const char *name);

/* Halo PC's, Custom Edition's and the Mac's game type files: each a
folder of its own that holds a blam.lst, as those games keep them, put in
the folder as it is. Their folders' names, sorted, at most maximum: their
count */
int gametype_folder_list_blam(const char *folder, char names[][GAMETYPE_FOLDER_BLAM_NAME_SIZE], int maximum);

/* such a folder's blam.lst (name: the folder's) into bytes, at most size:
its length, or -1 if there is none or it is larger. Only read */
int gametype_folder_read_blam(const char *folder, const char *name, unsigned char *bytes, int size);

/* the blam.lst files made game type files already, a line each (a folder's
name and its file's hash, as the caller makes it) in the folder's
blam_imported.txt: so one is made a file once, and a game type deleted or
changed in the game stays so. Lookup returns 1 for present, 0 for absent,
-1 on access error. Appending returns 1 on success */
int gametype_folder_blam_done(const char *folder, const char *line);
int gametype_folder_blam_mark(const char *folder, const char *line);

/* Import only. Refuse a file created by a concurrent editor or game. */
int gametype_folder_create(const char *folder, const char *name, const char *text);

#endif
