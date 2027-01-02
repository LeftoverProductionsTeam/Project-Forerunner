/*
GAMETYPE_FOLDER.C

The player's game type files (gametype_folder.h).
*/

#include "../../../linux/src/gametype_folder.h"
#include "../../../linux/src/posix.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define EXTENSION ".toml"

/* a file's path in the folder: 0 if it does not fit or the name is not one */
static int file_path(const char *folder, const char *name, const char *suffix, char *path, size_t size)
{
	int length;

	if (!folder || !*folder || !gametype_folder_name_valid(name))
		return 0;
	length = snprintf(path, size, "%s/%s%s%s", folder, name, EXTENSION, suffix);
	return length > 0 && (size_t)length < size;
}

#ifdef _WIN32
int gametype_folder_lock(const char *folder)
{
	char path[1024];
	int length;
	if (!folder || !*folder)
		return -1;
	length = snprintf(path, sizeof(path), "%s/.presets.lock", folder);
	return length > 0 && (size_t)length < sizeof(path) ? posix_gear_lock(path) : -1;
}

void gametype_folder_unlock(int lock)
{
	posix_gear_unlock(lock);
}
#endif

static int compare_names(const void *a, const void *b)
{
	return strcmp((const char *)a, (const char *)b);
}

int gametype_folder_name_valid(const char *name)
{
	size_t index;

	if (!name || !*name || strlen(name) >= GAMETYPE_FOLDER_NAME_SIZE)
		return 0;
	for (index = 0; name[index]; index++)
	{
		char character = name[index];
		int alphanumeric = (character >= 'a' && character <= 'z') || (character >= '0' && character <= '9');

		if (!alphanumeric && (!index || (character != '_' && character != '-')))
			return 0;
	}
	return 1;
}

int gametype_folder_list(const char *folder, char names[][GAMETYPE_FOLDER_NAME_SIZE], int maximum)
{
	void *directory;
	char entry[256];
	int count = 0;

	if (!folder || !*folder || maximum <= 0)
		return 0;
	directory = posix_directory_open(folder);
	if (!directory)
		return 0;
	while (count < maximum && posix_directory_next(directory, entry, sizeof(entry)))
	{
		size_t length = strlen(entry);

		if (length <= strlen(EXTENSION) || strcmp(entry + length - strlen(EXTENSION), EXTENSION))
			continue;
		entry[length - strlen(EXTENSION)] = 0;
		if (!gametype_folder_name_valid(entry))
			continue;
		snprintf(names[count++], GAMETYPE_FOLDER_NAME_SIZE, "%s", entry);
	}
	posix_directory_close(directory);
	qsort(names, (size_t)count, GAMETYPE_FOLDER_NAME_SIZE, compare_names);
	return count;
}

int gametype_folder_read(const char *folder, const char *name, char *text, int size)
{
	return gametype_folder_read_checked(folder, name, text, size, NULL);
}

static int read_text(const char *path, char *text, int size, int *absent)
{
	FILE *file;
	size_t count;

	if (absent)
		*absent = 0;
	if (size <= 0)
		return -1;
	text[0] = 0;
	if (!path)
		return -1;
	file = fopen(path, "rb");
	if (!file)
	{
		if (absent)
			*absent = errno == ENOENT;
		return -1;
	}
	count = fread(text, 1, (size_t)size, file);
	if (ferror(file) || count >= (size_t)size)
	{
		fclose(file);
		text[0] = 0;
		return -1;
	}
	fclose(file);
	text[count] = 0;
	return (int)count;
}

int gametype_folder_read_checked(const char *folder, const char *name, char *text, int size, int *absent)
{
	char path[1024];

	return read_text(file_path(folder, name, "", path, sizeof(path)) ? path : NULL, text, size, absent);
}

static char lower_ascii(char c)
{
	return c >= 'A' && c <= 'Z' ? (char)(c - 'A' + 'a') : c;
}

/* Forerunner extension to Milenko's ChupathingyCE file: lookup (965a7792c4).
 * Scan only on explicit launch. The ordinary menu's list, saves and deletes
 * still require canonical stems. A first-match filesystem lookup cannot
 * distinguish e.g. Riders.toml and riders.toml on case-sensitive volumes. */
int gametype_folder_read_for_play(const char *folder, const char *name, char canonical[GAMETYPE_FOLDER_NAME_SIZE],
	char *text, int size)
{
	char wanted[GAMETYPE_FOLDER_NAME_SIZE + sizeof(EXTENSION)], entry[256], path[1024];
	void *directory;
	size_t index;
	int found = 0;

	if (size <= 0)
		return -1;
	text[0] = 0;
	if (!name || strlen(name) >= GAMETYPE_FOLDER_NAME_SIZE)
		return GAMETYPE_FOLDER_INVALID;
	for (index = 0; name[index]; index++)
		canonical[index] = lower_ascii(name[index]);
	canonical[index] = 0;
	if (!gametype_folder_name_valid(canonical))
		return GAMETYPE_FOLDER_INVALID;
	if (!folder || !*folder || !(directory = posix_directory_open(folder)))
		return -1;
	snprintf(wanted, sizeof(wanted), "%s%s", canonical, EXTENSION);
	while (posix_directory_next(directory, entry, sizeof(entry)))
	{
		for (index = 0; wanted[index] && wanted[index] == lower_ascii(entry[index]); index++)
			;
		if (wanted[index] || entry[index])
			continue;
		if (found)
		{
			posix_directory_close(directory);
			return GAMETYPE_FOLDER_AMBIGUOUS;
		}
		found = snprintf(path, sizeof(path), "%s/%s", folder, entry);
		if (found <= 0 || (size_t)found >= sizeof(path))
		{
			posix_directory_close(directory);
			return -1;
		}
	}
	posix_directory_close(directory);
	return found ? read_text(path, text, size, NULL) : -1;
}

int gametype_folder_write(const char *folder, const char *name, const char *text)
{
	char path[1024];
	size_t length = strlen(text);
#ifdef _WIN32
	if (!file_path(folder, name, "", path, sizeof(path)) || length > 0xffffffffUL)
		return 0;
	posix_make_directory(folder);
	return posix_cache_publish(path, text, (posix_ulong)length);
#else
	char temporary[1024];
	FILE *file;

	if (!file_path(folder, name, "", path, sizeof(path)) || !file_path(folder, name, ".new", temporary,
		sizeof(temporary)))
	{
		return 0;
	}
	posix_make_directory(folder);
	file = fopen(temporary, "wb");
	if (!file)
		return 0;
	if (fwrite(text, 1, length, file) != length || fflush(file))
	{
		fclose(file);
		remove(temporary);
		return 0;
	}
	if (fclose(file))
	{
		remove(temporary);
		return 0;
	}
	if (rename(temporary, path))
	{
		remove(temporary);
		return 0;
	}
	return 1;
#endif
}

int gametype_folder_remove(const char *folder, const char *name)
{
	char path[1024];

	return file_path(folder, name, "", path, sizeof(path)) && !remove(path);
}

/* Legacy game type discovery adapted from ChupathingyCE d2c55e9ea6 (Milenko). */

/* a game type folder's blam.lst's path (its name as the folder has it):
0 if there is none */
static int blam_path(const char *folder, const char *name, char *path, size_t size)
{
	char directory[1024], entry[64];
	int length;

	size_t index;

	if (!folder || !*folder || !name || !*name || name[0] == '.')
		return 0;
	/* (and none a line of blam_imported.txt can't hold) */
	for (index = 0; name[index]; index++)
	{
		if ((unsigned char)name[index] < 0x20 || name[index] == '/' || name[index] == '\\' || name[index] == '|' || name[index] == ':')
			return 0;
	}
	length = snprintf(directory, sizeof(directory), "%s/%s", folder, name);
	if (length <= 0 || (size_t)length >= sizeof(directory) ||
		!posix_find_entry_case_insensitive(directory, "blam.lst", entry, sizeof(entry)))
	{
		return 0;
	}
	length = snprintf(path, size, "%s/%s", directory, entry);
	return length > 0 && (size_t)length < size;
}

static int compare_blam_names(const void *a, const void *b)
{
	return strcmp((const char *)a, (const char *)b);
}

int gametype_folder_list_blam(const char *folder, char names[][GAMETYPE_FOLDER_BLAM_NAME_SIZE], int maximum)
{
	void *directory;
	char entry[GAMETYPE_FOLDER_BLAM_NAME_SIZE];
	char path[1200];
	int count = 0;

	if (!folder || !*folder || maximum <= 0)
		return 0;
	directory = posix_directory_open(folder);
	if (!directory)
		return 0;
	while (count < maximum && posix_directory_next(directory, entry, sizeof(entry)))
	{
		if (blam_path(folder, entry, path, sizeof(path)))
			snprintf(names[count++], GAMETYPE_FOLDER_BLAM_NAME_SIZE, "%s", entry);
	}
	posix_directory_close(directory);
	qsort(names, (size_t)count, GAMETYPE_FOLDER_BLAM_NAME_SIZE, compare_blam_names);
	return count;
}

int gametype_folder_read_blam(const char *folder, const char *name, unsigned char *bytes, int size)
{
	char path[1200];
	FILE *file;
	size_t count;

	if (size <= 0 || !blam_path(folder, name, path, sizeof(path)))
		return -1;
	file = fopen(path, "rb");
	if (!file)
		return -1;
	count = fread(bytes, 1, (size_t)size, file);
	/* (larger than size: not one) */
	if ((count == (size_t)size && fgetc(file) != EOF) || ferror(file))
		count = (size_t)-1;
	fclose(file);
	return count == (size_t)-1 ? -1 : (int)count;
}

#define BLAM_IMPORTED "blam_imported.txt"

int gametype_folder_blam_done(const char *folder, const char *line)
{
	char path[1024], read[GAMETYPE_FOLDER_BLAM_NAME_SIZE + 32];
	FILE *file;
	int found = 0;
	int length = snprintf(path, sizeof(path), "%s/%s", folder ? folder : "", BLAM_IMPORTED);

	if (!folder || !*folder || length <= 0 || (size_t)length >= sizeof(path))
		return -1;
	/* A read-only import history could make a duplicate on every menu
	 * load. Check write access before creating any game type. */
	file = fopen(path, "r+");
	if (!file)
		return errno == ENOENT ? 0 : -1;
	while (!found && fgets(read, sizeof(read), file))
	{
		read[strcspn(read, "\r\n")] = 0;
		found = !strcmp(read, line);
	}
	if (ferror(file))
		found = -1;
	fclose(file);
	return found;
}

int gametype_folder_blam_mark(const char *folder, const char *line)
{
	char path[1024];
	FILE *file;
	int ok;
	int length = snprintf(path, sizeof(path), "%s/%s", folder ? folder : "", BLAM_IMPORTED);

	if (!folder || !*folder || length <= 0 || (size_t)length >= sizeof(path))
		return 0;
	file = fopen(path, "a");
	if (!file)
		return 0;
	ok = fprintf(file, "%s\n", line) > 0;
	return fclose(file) == 0 && ok;
}

int gametype_folder_create(const char *folder, const char *name, const char *text)
{
	char path[1024];
	size_t length = strlen(text);

	if (!file_path(folder, name, "", path, sizeof(path)))
		return 0;
#ifdef _WIN32
	/* Use the same narrow path as reads and edits. Publish only after
	 * flushing the entire preset, without replacing a concurrent save. */
	return length <= 0xffffffffUL && posix_cache_create(path, text, (posix_ulong)length);
#else
	FILE *file;
	int ok;
	/* C11 exclusive creation keeps the narrow path used by folder reads. */
	file = fopen(path, "wbx");
	if (!file)
		return 0;
	ok = fwrite(text, 1, length, file) == length;
	if (fclose(file) || !ok)
	{
		remove(path);
		return 0;
	}
	return 1;
#endif
}
