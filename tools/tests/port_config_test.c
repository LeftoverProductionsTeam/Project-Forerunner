/*
PORT_CONFIG_TEST.C

Runs port/linux/src/port_config.c on its own, for tools/test_port_config.py:
the folder in PORT_CONFIG_TEST_FOLDER stands for the executable's, where
config.toml is read and written. SDL's few functions are stood in for with
the C library (the test's SDL3/SDL.h and platform.h declare them).

	port_config_test get <setting>...        prints "<setting>=<value>" each
	port_config_test write <setting> <value> config_write, then as get
	port_config_test playlist [word|reset]   show map, playlist, peer and Workshop policies
	port_config_test pending                 prints "pending=<count>" and the
	                                         changes the player would be asked about
	port_config_test answer <new|keep>       config_new_defaults_answer
	port_config_test duplicates              a setting or environment variable
	                                         named twice ("duplicates=none")
	port_config_test reset <setting>         config_reset, then as get
	port_config_test tuning                  prints "tuning_summary=<summary>"
	                                         (config_tuning_summary), the
	                                         "tuning: at=map" line, and the
	                                         Performance preset's knobs
	port_config_test setting [--network] <line>  the console's setting command
	                                         (config_console_command) on the
	                                         words after it, each line it says
	                                         as "say<kind>: <text>"
	port_config_test preset [word]           chooses the preset (with a
	                                         word), then prints
	                                         "preset_shown=<word or custom>"
	                                         and each "preset_setting=<key>"
	                                         ("potato.<setting>=<value>")
	port_config_test rows <command>...       built with settings_rows.c
	                                         (SETTINGS_ROWS_TEST): its rows,
	                                         tools/tests/settings_rows_test.c
	port_config_test window                  prints "display_mode=<word>" and
	                                         "window_size=<size>"
	                                         (config_display_mode,
	                                         config_window_size)
	port_config_test opensauce               prints "opensauce_effects=<0|1>"
	                                         (config_opensauce_effects)
	port_config_test hdr [level]             chooses the HDR row's level
	                                         (with a word), then prints
	                                         "hdr_shown=<level>"
	port_config_test frame [rate|reset]      FRAME RATE picked
	                                         (config_frame_rate_choose) or
	                                         reset (config_frame_rate_reset),
	                                         then prints "interpolation=<0|1>"
	                                         (config_interpolation)
	port_config_test vsync [level]           chooses the V-SYNC row's level
	                                         (with a word), then prints
	                                         "vsync_shown=<level>"
	port_config_test playlist [word|reset]   MAP DOWNLOADS chosen
	                                         (config_map_downloads_choose) or
	                                         reset (config_map_downloads_reset),
	                                         then prints "playlist_downloads=<word>"
	                                         (config_playlist_downloads)
	port_config_test spatial [word|reset]    3D AUDIO picked (config_audio_spatial_choose)
	                                         or reset, then prints "audio_hrtf=",
	                                         "audio_reverb=" and "audio_spatial=" (the
	                                         row's word, config_audio_spatial_word)
	port_config_test launcher [mode]         how the game starts chosen (with a
	                                         mode or "ask",
	                                         config_launcher_mode_choose), then
	                                         prints "launcher_asks=<0|1>",
	                                         "launcher_named=<mode>" and
	                                         "launcher_answered=<0|1>"
*/

#include "platform.h"
#include "port_config.h"

#include <SDL3/SDL.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#ifdef _WIN32
#include <direct.h>
#include <io.h>
#define mkdir(path, mode) _mkdir(path)
#define fsync _commit
#endif

/* (port_config.c, built with HALO_PORT_CONFIG_TEST for this test) */
int config_duplicate_setting(char *name, size_t size);

void platform_log(const char *format, ...)
{
	va_list arguments;

	va_start(arguments, format);
	fputs("log: ", stdout);
	vprintf(format, arguments);
	fputc('\n', stdout);
	va_end(arguments);
}

const char *SDL_GetBasePath(void)
{
	static char base[1024];

	snprintf(base, sizeof(base), "%s/", getenv("PORT_CONFIG_TEST_FOLDER"));
	return base;
}

bool SDL_CreateDirectory(const char *path)
{
	/* (every missing folder along it, as SDL makes them: a packaged
	install's folder in the save root's place) */
	char partial[1024];
	size_t index;

	snprintf(partial, sizeof(partial), "%s", path);
	for (index = 1; partial[index]; index++)
	{
		if (partial[index] == '/')
		{
			partial[index] = 0;
			mkdir(partial, 0755);
			partial[index] = '/';
		}
	}
	mkdir(partial, 0755);
	return true;
}

void *SDL_LoadFile(const char *path, size_t *size)
{
	FILE *file = fopen(path, "rb");
	char *data;
	long length;

	if (!file)
		return NULL;
	fseek(file, 0, SEEK_END);
	length = ftell(file);
	fseek(file, 0, SEEK_SET);
	data = malloc((size_t)length + 1);
	if (fread(data, 1, (size_t)length, file) != (size_t)length)
		length = 0;
	fclose(file);
	*size = (size_t)length;
	return data;
}

SDL_IOStream *SDL_IOFromFile(const char *file, const char *mode)
{
	return (SDL_IOStream *)fopen(file, mode);
}

size_t SDL_WriteIO(SDL_IOStream *context, const void *data, size_t size)
{
	return fwrite(data, 1, size, (FILE *)context);
}

bool SDL_FlushIO(SDL_IOStream *context)
{
	return fflush((FILE *)context) == 0 && fsync(fileno((FILE *)context)) == 0;
}

bool SDL_CloseIO(SDL_IOStream *context)
{
	return fclose((FILE *)context) == 0;
}

bool SDL_RenamePath(const char *old_path, const char *new_path)
{
	return rename(old_path, new_path) == 0;
}

bool SDL_RemovePath(const char *path)
{
	return remove(path) == 0;
}

bool SDL_SaveFile(const char *path, const void *data, size_t size)
{
	FILE *file = fopen(path, "wb");
	int written;

	if (!file)
		return false;
	written = fwrite(data, 1, size, file) == size;
	return fclose(file) == 0 && written;
}

bool SDL_GetPathInfo(const char *path, SDL_PathInfo *info)
{
	struct stat status;

	if (stat(path, &status) != 0)
		return false;
	if (info)
	{
		info->type = S_ISDIR(status.st_mode) ? SDL_PATHTYPE_DIRECTORY : S_ISREG(status.st_mode) ? SDL_PATHTYPE_FILE :
			SDL_PATHTYPE_OTHER;
		info->size = status.st_size;
		info->modify_time = status.st_mtime;
	}
	return true;
}

int SDL_strncasecmp(const char *first, const char *second, size_t length)
{
	return strncasecmp(first, second, length);
}

void SDL_free(void *memory)
{
	free(memory);
}

int test_argc;
char **test_argv;

int main(int argc, char **argv)
{
	int index = 2;
	char text[4097]; /* Full server.rotation and terminator. */
	test_argc = argc;
	test_argv = argv;

	if (argc == 3 && !strcmp(argv[1], "reset"))
	{
		if (!config_reset(argv[2]))
			return 1;
	}
	else if (argc >= 4 && !strcmp(argv[1], "write"))
	{
		if (!config_write(argv[2], argv[3]))
			printf("write failed\n");
		index = 2;
		argc = 3;
	}
	else if (argc >= 2 && !strcmp(argv[1], "playlist"))
	{
		if (argc >= 3 && (!strcmp(argv[2], "reset") ?
			!config_reset("network.map_downloads") : !config_write("network.map_downloads", argv[2])))
			return 1;
		printf("maps=%s playlist=%s share=%d seed=%d workshop=%s\n", config_string("network.map_downloads"),
			config_playlist_downloads(), config_boolean("network.map_share"), config_boolean("network.map_seed"),
			config_string("network.workshop_downloads"));
		return 0;
	}
	else if (argc >= 2 && !strcmp(argv[1], "pending"))
	{
		char changes[1024];
		int count = config_new_defaults_pending(changes, sizeof(changes));

		printf("pending=%d\n", count);
		if (count)
			printf("changes=%s\n", changes);
		return 0;
	}
	else if (argc >= 3 && !strcmp(argv[1], "bench"))
	{
		/* config_changes called as the menus' glyph checks call it */
		unsigned long calls = strtoul(argv[2], NULL, 10), call, sum = 0;
		struct timespec begin, end;

		config_text("audio.effects_volume", text, sizeof(text));
		clock_gettime(CLOCK_MONOTONIC, &begin);
		for (call = 0; call < calls; call++)
			sum += config_changes();
		clock_gettime(CLOCK_MONOTONIC, &end);
		printf("bench_ns_per_call=%.2f sum=%lu\n", ((end.tv_sec - begin.tv_sec) * 1e9 + (end.tv_nsec - begin.tv_nsec)) / calls, sum);
		return 0;
	}
	else if (argc >= 3 && !strcmp(argv[1], "follow"))
	{
		/* config.toml edited while config_changes is called in a loop (as
		the draw code calls it): how long until it moves, in milliseconds */
		struct timespec begin, now;
		unsigned long first;
		double wait;
		FILE *file;

		config_text("audio.effects_volume", text, sizeof(text));
		first = config_changes();
		file = fopen(argv[2], "w");
		if (!file)
			return 2;
		fputs("[audio]\neffects_volume = 0.123\n", file);
		fclose(file);
		clock_gettime(CLOCK_MONOTONIC, &begin);
		do
		{
			usleep(1000);
			clock_gettime(CLOCK_MONOTONIC, &now);
			wait = (now.tv_sec - begin.tv_sec) * 1e3 + (now.tv_nsec - begin.tv_nsec) / 1e6;
		} while (config_changes() == first && wait < 5000.0);
		printf("follow_ms=%.0f moved=%d\n", wait, config_changes() != first);
		return 0;
	}
	else if (argc >= 2 && !strcmp(argv[1], "duplicates"))
	{
		char name[128];

		if (config_duplicate_setting(name, sizeof(name)))
			printf("duplicate=%s\n", name);
		else
			printf("duplicates=none\n");
		return 0;
	}
#ifdef HALO_HALO2
	else if (argc >= 4 && !strcmp(argv[1], "binding"))
	{
		/* ("binding <game> <setting>...": the setting whose keys are in
		force for each in the game, and its keys) */
		int index;

		for (index = 3; index < argc; index++)
		{
			const char *name = config_game_binding(atoi(argv[2]), argv[index]);

			printf("binding %s=%s \"%s\"\n", argv[index], name, config_string(name));
		}
		return 0;
	}
#endif
	else if (argc >= 3 && !strcmp(argv[1], "renderer"))
	{
		/* (the RENDERER row's value on a card that is NVIDIA's, or not, and
		with a pick written first: config_renderer_shown) */
		test_nvidia = !strcmp(argv[2], "nvidia");
		config_renderer_nvidia = test_renderer_nvidia;
		if (argc >= 4 && !config_write("display.renderer", argv[3]))
			printf("write failed\n");
		printf("display.renderer_shown=%s\n", config_renderer_shown());
		printf("display.renderer_chosen=%d\n", config_chosen("display.renderer"));
		return 0;
	}
	else if (argc >= 3 && !strcmp(argv[1], "answer"))
	{
		config_new_defaults_answer(!strcmp(argv[2], "new"));
		return 0;
	}
	else if (argc < 2 || strcmp(argv[1], "get"))
	{
		fprintf(stderr, "usage: port_config_test get <setting>... | write <setting> <value> | pending | answer <new|keep>\n");
		return 2;
	}
	for (; index < argc; index++)
	{
		if (config_text(argv[index], text, sizeof(text)))
			printf("%s=%s\n", argv[index], text);
		else
			printf("%s: no such setting\n", argv[index]);
	}
	return 0;
}
