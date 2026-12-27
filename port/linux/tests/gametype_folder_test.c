/*
GAMETYPE_FOLDER_TEST.C

Tests of the player's game type files (port/linux/src/gametype_folder.c):
their names, the list of a folder's, and files written whole, read and
deleted. Built and run by tools/test_gametype_folder.py with a scratch
folder as its argument; exits nonzero on a failure. Everything it writes
is under that folder.
*/

#include "../src/gametype_folder.h"

#ifdef _WIN32
#include <windows.h>
#endif
#include <stdio.h>
#include <string.h>

static int failures;

#define CHECK(condition) \
	do \
	{ \
		if (!(condition)) \
		{ \
			printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition); \
			failures++; \
		} \
	} while (0)

static void write_raw(const char *folder, const char *name, const char *text)
{
	char path[1024];
	FILE *file;

	snprintf(path, sizeof(path), "%s/%s", folder, name);
	file = fopen(path, "wb");
	if (file)
	{
		fputs(text, file);
		fclose(file);
	}
}

int main(int argc, char **argv)
{
	char folder[1024];
	char names[8][GAMETYPE_FOLDER_NAME_SIZE];
	char text[64];
	char big[GAMETYPE_FOLDER_TEXT_SIZE + 2];

	if (argc < 2)
		return 2;
	/* the names a server's game type takes */
	CHECK(gametype_folder_name_valid("ctf_pro"));
	CHECK(gametype_folder_name_valid("oddball50"));
	CHECK(gametype_folder_name_valid("9-lives"));
	CHECK(!gametype_folder_name_valid(""));
	CHECK(!gametype_folder_name_valid("_x"));
	CHECK(!gametype_folder_name_valid("CTF"));
	CHECK(!gametype_folder_name_valid("../x"));
	CHECK(!gametype_folder_name_valid("a b"));
	CHECK(!gametype_folder_name_valid("abcdefghijklmnopqrstuvwxyz0123456"));
	CHECK(gametype_folder_name_valid("abcdefghijklmnopqrstuvwxyz01234"));
	/* (the folder is made by the first write) */
	snprintf(folder, sizeof(folder), "%s/gametypes", argv[1]);
	CHECK(gametype_folder_list(folder, names, 8) == 0);
	CHECK(gametype_folder_read(folder, "ctf_pro", text, sizeof(text)) == -1);
	CHECK(gametype_folder_write(folder, "ctf_pro", "base = \"ctf\"\n"));
	CHECK(gametype_folder_read(folder, "ctf_pro", text, sizeof(text)) == 13 && !strcmp(text, "base = \"ctf\"\n"));
	{
		int absent;
		CHECK(gametype_folder_read_checked(folder, "missing", text, sizeof(text), &absent) == -1 && absent);
		CHECK(gametype_folder_read_checked(folder, "ctf_pro", text, 4, &absent) == -1 && !absent);
		CHECK(gametype_folder_read_checked(folder, "../bad", text, sizeof(text), &absent) == -1 && !absent);
	}
	/* written whole over the old one, nothing left beside it */
	CHECK(gametype_folder_write(folder, "ctf_pro", "base = \"slayer\"\n"));
	CHECK(gametype_folder_read(folder, "ctf_pro", text, sizeof(text)) == 16);
#ifdef _WIN32
	/* No delete sharing. A failed replacement must preserve both the
	 * saved gametype and an unrelated, interrupted legacy .new file. */
	{
		char path[1100];
		HANDLE lock;
		FILE *old;

		write_raw(folder, "ctf_pro.toml.new", "kept");
		snprintf(path, sizeof(path), "%s/ctf_pro.toml", folder);
		lock = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
		CHECK(lock != INVALID_HANDLE_VALUE);
		CHECK(!gametype_folder_write(folder, "ctf_pro", "replacement"));
		if (lock != INVALID_HANDLE_VALUE)
			CloseHandle(lock);
		CHECK(gametype_folder_read(folder, "ctf_pro", text, sizeof(text)) == 16 && !strcmp(text, "base = \"slayer\"\n"));
		CHECK(gametype_folder_write(folder, "ctf_pro", "replacement"));
		CHECK(gametype_folder_read(folder, "ctf_pro", text, sizeof(text)) == 11 && !strcmp(text, "replacement"));
		snprintf(path, sizeof(path), "%s/ctf_pro.toml.new", folder);
		old = fopen(path, "rb");
		CHECK(old && fread(text, 1, sizeof(text), old) == 4 && !memcmp(text, "kept", 4));
		if (old)
			fclose(old);
	}
#endif
	CHECK(gametype_folder_write(folder, "alpha", "base = \"race\"\n"));
	/* the list: valid names only, sorted; others' files left out */
	write_raw(folder, "Upper.toml", "x");
	write_raw(folder, "notes.txt", "x");
	write_raw(folder, ".toml", "x");
	CHECK(gametype_folder_list(folder, names, 8) == 2 && !strcmp(names[0], "alpha") && !strcmp(names[1], "ctf_pro"));
	CHECK(gametype_folder_list(folder, names, 1) == 1);
	/* The file: selector accepts ASCII case variants without making an
	 * uppercase stem a valid save or changing the catalog. */
	{
		char canonical[GAMETYPE_FOLDER_NAME_SIZE], path[1100];
		const char *bad[] = { "", "../Riders", "A\\B", "C:Bad", "Riders.toml", "A B", "-R", "_A", "R\351",
			"01234567890123456789012345678901" };
		FILE *second;

		write_raw(folder, "RiDeRs.ToMl", "base = \"ctf\"\n");
		CHECK(gametype_folder_read_for_play(folder, "Riders", canonical, text, sizeof(text)) == 13);
		CHECK(!strcmp(canonical, "riders") && !strcmp(text, "base = \"ctf\"\n"));
		CHECK(gametype_folder_read_for_play(folder, "riders", canonical, text, sizeof(text)) == 13);
		CHECK(gametype_folder_read_for_play(folder, "Alpha", canonical, text, sizeof(text)) == 14);
		CHECK(!strcmp(canonical, "alpha") && !strcmp(text, "base = \"race\"\n"));
		CHECK(gametype_folder_read_for_play(folder, "RIDERS", canonical, text, 4) == -1 && !text[0]);
		CHECK(gametype_folder_read_for_play(folder, "rider", canonical, text, sizeof(text)) == -1);
		CHECK(!gametype_folder_write(folder, "Riders", "x") && !gametype_folder_remove(folder, "Riders"));
		for (size_t i = 0; i < sizeof(bad) / sizeof(bad[0]); i++)
			CHECK(gametype_folder_read_for_play(folder, bad[i], canonical, text, sizeof(text)) == GAMETYPE_FOLDER_INVALID);
		/* A volume accepting both spellings must reject even an exact hit. */
		snprintf(path, sizeof(path), "%s/riders.toml", folder);
		second = fopen(path, "wbx");
		if (second)
		{
			fclose(second);
			CHECK(gametype_folder_read_for_play(folder, "riders", canonical, text, sizeof(text)) == GAMETYPE_FOLDER_AMBIGUOUS);
			CHECK(!text[0]);
		}
	}
	/* refused: a name that is not one, a file too large to read */
	CHECK(!gametype_folder_write(folder, "../escape", "x"));
	CHECK(gametype_folder_read(folder, "../escape", text, sizeof(text)) == -1);
	memset(big, 'a', sizeof(big) - 1);
	big[sizeof(big) - 1] = 0;
	CHECK(gametype_folder_write(folder, "big", big));
	CHECK(gametype_folder_read(folder, "big", big, GAMETYPE_FOLDER_TEXT_SIZE) == -1);
	/* deleted */
	CHECK(gametype_folder_remove(folder, "alpha"));
	CHECK(!gametype_folder_remove(folder, "alpha"));
	CHECK(gametype_folder_read(folder, "alpha", text, sizeof(text)) == -1);
	if (failures)
		printf("%d failed\n", failures);
	return failures ? 1 : 0;
}
