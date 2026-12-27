/* Adapted from Guven, OpenCE 8ea7a71ad6 (AGPL-3.0-or-later). Exercise
 * real Alt chord dispatch and drawing for the player, an ally and an enemy. */
#include "harness.h"
#include "halo_keyboard.h"

typedef int BOOL;
typedef int SDL_Scancode;
enum { SDL_SCANCODE_UNKNOWN, SDL_SCANCODE_LALT, SDL_SCANCODE_RALT, KEY_H, KEY_J, SDL_SCANCODE_COUNT };
#define PLATFORM_MOUSE_BUTTON_COUNT 8
#define INPUT_MOUSE SDL_SCANCODE_COUNT
#define INPUT_WHEEL (INPUT_MOUSE + PLATFORM_MOUSE_BUTTON_COUNT)
#define INPUT_WHEEL_UP (INPUT_WHEEL + 1)
#define INPUT_ALT 0x4000
#define MAXIMUM_BINDINGS 2
#define csstrcmp strcmp
#define SDL_GetTicks() 1
#define platform_log(...) ((void)0)
static const struct { const char *name; int input; } named_inputs[] = { { "Mouse Left", INPUT_MOUSE + 1 } };
static int SDL_GetScancodeFromName(const char *key)
{
	return !strcmp(key, "H") ? KEY_H : !strcmp(key, "J") ? KEY_J : SDL_SCANCODE_UNKNOWN;
}
static struct platform_input_state
{
	int keys[SDL_SCANCODE_COUNT], mouse_buttons[PLATFORM_MOUSE_BUTTON_COUNT], mouse_released;
} input;
static int bindings[NUMBER_OF_HALO_KEYBOARD_ACTIONS][MAXIMUM_BINDINGS], wheel_direction, wheel_press_until_ms;
static unsigned long bindings_read_at = (unsigned long)-1, revision;
static const char *setting = "all", *binding = "Alt+H";
static boolean host_allows = TRUE;
static unsigned long config_changes(void) { return revision; }
static boolean host_rules_player_names(void) { return host_allows; }
static const char *config_string(const char *key)
{
	if (!strcmp(key, "display.player_names")) return setting;
	if (!strcmp(key, "controls.teammate_names")) return binding;
	if (!strcmp(key, "controls.jump")) return "H";
	return "";
}

struct player_datum { long team_index, unit_index; };
struct data_iterator { long datum_index, next; };
static struct player_datum players[] = { { 0, 10 }, { 0, 11 }, { 1, 12 } };
static struct { short local_player_index; } render;
static void *player_data;
static int allies, enemies;
static long watched = NONE;
static long director_spectator_eyes(short local) { return local == 0 ? watched : NONE; }
static long local_player_get_player_index(short index) { (void)index; return 0; }
static struct player_datum *player_get(long index) { return &players[index]; }
static boolean game_engine_display_team_indicators(void) { return TRUE; }
static boolean game_engine_running(void) { return TRUE; }
static real hud_player_name_enemy_range(void) { return 25.0f; }
static void game_engine_motion_sensor_viewer(short index) { (void)index; }
static boolean game_engine_draw_object_in_motion_sensor(long index) { (void)index; return TRUE; }
static void data_iterator_new(struct data_iterator *iter, void *data) { (void)data; iter->next = 0; }
static void *data_iterator_next(struct data_iterator *iter)
{
	if (iter->next >= 3) return NULL;
	iter->datum_index = iter->next++;
	return &players[iter->datum_index];
}
static void hud_draw_player_name(long index, boolean ally, boolean indicator, real range)
{
	(void)index; (void)range;
	CHECK(indicator == ally, "team indicators changed");
	if (ally) allies++;
	else enemies++;
}

#include "under_test.inc"

static void frame(int key, boolean alt, boolean gameplay, int expected_allies, int expected_enemies)
{
	int eye;

	memset(&input, 0, sizeof(input));
	if (key) input.keys[key] = TRUE;
	input.keys[SDL_SCANCODE_LALT] = alt;
	hud_teammate_names_input(keyboard_action_down(&input, HALO_KEYBOARD_TEAMMATE_NAMES), gameplay);
	for (eye = 0; eye < 2; eye++)
	{
		allies = enemies = 0;
		hud_draw_player_names();
		CHECK(allies == expected_allies && enemies == expected_enemies, "unexpected ally or enemy name count");
	}
}

int main(int argc, char **argv)
{
	const char *case_name = argc > 1 ? argv[1] : "";
	int index;

	CASE("spectator")
	{
		watched = 11;
		frame(0, FALSE, TRUE, 0, 1);
		render.local_player_index = 1;
		frame(0, FALSE, TRUE, 1, 1);
		render.local_player_index = 0;
		watched = NONE;
		frame(0, FALSE, TRUE, 1, 1);
		return 0;
	}
	CASE("toggle")
	{
		frame(0, FALSE, TRUE, 1, 1);
		frame(KEY_H, TRUE, FALSE, 1, 1); /* menu, chat or guide consumed this press */
		frame(KEY_H, TRUE, TRUE, 1, 1);
		frame(0, FALSE, TRUE, 1, 1);
		for (index = 0; index < 50; index++) frame(KEY_H, TRUE, TRUE, 0, 1);
		frame(0, FALSE, TRUE, 0, 1);
		frame(KEY_H, TRUE, TRUE, 1, 1);
		return 0;
	}
	CASE("settings")
	{
		host_allows = FALSE;
		frame(0, FALSE, TRUE, 0, 0);
		host_allows = TRUE;
		setting = "enemies"; revision++;
		frame(KEY_H, TRUE, TRUE, 0, 1);
		setting = "allies"; revision++;
		frame(0, FALSE, TRUE, 0, 0);
		frame(KEY_H, TRUE, TRUE, 1, 0);
		setting = "none"; revision++;
		frame(0, FALSE, TRUE, 0, 0);
		return 0;
	}
	CASE("rebind")
	{
		CHECK(NUMBER_OF_HALO_KEYBOARD_FLAGS == 32 && HALO_KEYBOARD_TEAMMATE_NAMES == 32, "existing action bits moved");
		frame(KEY_H, FALSE, TRUE, 1, 1);
		CHECK(keyboard_bound_actions(&input) == (1UL << HALO_KEYBOARD_JUMP), "unmodified key lost");
		frame(KEY_H, TRUE, TRUE, 0, 1);
		CHECK(!keyboard_bound_actions(&input), "Alt chord leaked into other controls");
		binding = "J"; revision++;
		frame(KEY_H, TRUE, TRUE, 0, 1);
		frame(KEY_J, FALSE, TRUE, 1, 1);
		binding = "Alt+H"; revision++;
		frame(KEY_J, FALSE, TRUE, 1, 1);
		frame(KEY_H, TRUE, TRUE, 0, 1);
		return 0;
	}
	return 2;
}
