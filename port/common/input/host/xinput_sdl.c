/*
XINPUT_SDL.C

Xbox controllers and the debug keyboard for the Linux build.

Port 0 is always connected: it is the keyboard and mouse, merged with the
first SDL gamepad when one is present. Further SDL gamepads take ports 1-3;
while one person plays the game (no menu up), they also drive port 0.

In the game the keyboard and mouse are a control scheme of their own
(port/linux/include/halo_keyboard.h): config.toml's [controls] bind each of
the player's actions to up to two keys, mouse buttons or wheel turns
(Settings > Controls Setup changes them), and the game takes the actions
held (halo_keyboard_actions) with the controller's. They press none of its
buttons, but for the pause menu's and the scoreboard's (Start and Back).

In the menus the keys drive the controller, to move about them:
	arrows           D-pad               W A S D          left stick
	space, enter     A                   escape, backspace B
	delete, E        X                   tab              Y
	F1               back                C                black (RB)
(keys held as the game and the menus switch count only once let go of), the
on-screen keyboard takes what is typed, and the mouse is free and drives a
pointer
(port/linux/include/halo_ui_pointer.h, source/interface/ui_widget.c).
The screenshot key (controls.screenshot, F10) saves a PNG, in the menus
too. F11 switches between fullscreen and the window, and F12 releases or
recaptures the mouse, always.

Mouse aim does not go through the right stick: the game's look code asks
halo_linux_mouse_look for the motion since its last call and adds it to the
stick's facing change, so aiming is direct rather than rate based.

The game's debug keyboard exists only for the console. Backquote (which
opens it) always reaches the keystroke queue, everything else only while
the console is open, since the game also polls a few keys directly (escape
returns to the main menu). While the console is open the keyboard does not
drive the controller.
*/

#include "platform.h"
#include "sdl_platform.h"
#include "port_config.h"
#include "touch_input.h"
#include "controller_layout.h"
#include "halo_keyboard.h"
#ifdef HALO_GUIDE
#include "guide_input.h"
#include "delta_input_rules.h"
#endif
#ifdef HALO_CAPTURE
#include "capture.h"
#endif
#include "../game/network_rules.h"
#include "keyboard_prompts.h"
#include "controller_buttons.h"
#include "controller_remap.h"
#ifdef HALO_OPENXR
#include "vr_openxr.h"
#endif

#include <SDL3/SDL.h>
#if defined(SDL_PLATFORM_LINUX) && !defined(HALO_ANDROID)
#include "halo_xbox_pad_buttons.h"
#endif
#define HALO_PROMPT_SCHEME_FUNCTIONS
#include "halo_prompt_schemes.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PORT_COUNT 4
#define VK_OEM_3_BACKQUOTE 0xc0

void hud_toggle_combat_readouts(void);
#ifndef HALO_CONSOLE_NO_PLAYER_NAMES
void hud_teammate_names_input(int down, int gameplay);
#endif

/* ---------- game hooks */

/* main/console.c */
extern unsigned char console_is_active(void);
#if defined(HALO_GAME_BROWSER) && !defined(HALO_WEB)
/* camera/director.c: free flight owns the wheel, parked camera does not. */
extern unsigned char director_machinima_flying(void);
extern unsigned char director_third_person_adjustable(void);
#endif
/* the host's policy on the mouse's aiming assist (network_distributed.c) */
extern unsigned char network_aim_assist_blocked(void);
/* port/linux/game/network_chat.c: a chat line is typed, which takes the
keyboard as the console does */
extern unsigned char network_chat_typing(void);
/* ... and its on-screen keyboard is up, which takes the first controller
and the touch controls' stick and look */
extern unsigned char network_chat_keyboard_open(void);
/* port/linux/game/network_votekick.c: the D-pad's left and right vote now */
extern unsigned char network_vote_pad_open(void);
/* port/linux/game/menu_functions.c: two or more players on this machine
(co-op, or split screen in a network game) */
extern unsigned char pc_menu_split_players(void);
/* port/linux/game/network_test.c: the game's time in seconds while one runs,
else -1 */
extern double network_test_game_seconds(void);

/* ---------- device tables */

XPP_DEVICE_TYPE XDEVICE_TYPE_GAMEPAD_TABLE;
XPP_DEVICE_TYPE XDEVICE_TYPE_MEMORY_UNIT_TABLE;
XPP_DEVICE_TYPE XDEVICE_TYPE_DEBUG_KEYBOARD_TABLE;

struct controller
{
	BOOL open;
	DWORD packet_number;
	XINPUT_GAMEPAD previous;
};

static struct controller controllers[PORT_COUNT];
static struct controller keyboard_device;
static DWORD reported_gamepads = 0;
static BOOL reported_keyboard = FALSE;
/* the 4-way join screen's SPACE (menu_functions.c's join4): the keyboard
plays player 1 alone, and the gamepad that shared port 0 with it takes the
first port no gamepad has (port_gamepad), asked for and in effect */
static BOOL keyboard_alone_wanted, keyboard_alone;
/* the keyboard's SPACE held, as the menus read it (keyboard_gamepad); the
test script's SPACE and Enter (virtual_gamepads_update) */
static BOOL keyboard_join_down, virtual_keyboard_join, virtual_keyboard_done;

/* ---------- mouse */

static pthread_mutex_t mouse_lock = PTHREAD_MUTEX_INITIALIZER;
static float mouse_pending_x, mouse_pending_y;
static unsigned long mouse_polls_unconsumed = 0;
static float mouse_wheel_accumulated = 0.0f;
/* the wheel's turn for the console's scrollback (halo_console_wheel_steps),
whether the mouse is captured or not */
static float console_wheel_accumulated = 0.0f;
/* the wheel's notches turned while a chat line is typed, not yet taken
(halo_chat_wheel_steps) */
static int chat_wheel_steps = 0;
/* the wheel's switch (wheel_update): when the wheel last moved, until when
Y is held, and whether a scroll is under way */
static Uint64 wheel_moved_ms = 0;
static Uint64 wheel_press_until_ms = 0;
static BOOL wheel_scrolling = FALSE;
/* the way the scroll under way turns: 1 up (away), -1 down */
static int wheel_direction = 0;
/* when port 0's aim last moved, by the mouse, by the right stick, and by
the touch controls (their swipe, gyroscope or stick: halo_linux_mouse_aiming,
halo_linux_touch_aiming) */
static Uint64 mouse_aimed_ms = 0;
static Uint64 stick_aimed_ms = 0;
/* (and when a touch screen last looked: Android) */
static Uint64 touch_aimed_ms = 0;
/* when the first player last pressed a gamepad's button or moved its
sticks, and a key or mouse button of theirs (halo_gamepad_last_used) */
static Uint64 pad_used_ms = 0;
static Uint64 keyboard_used_ms = 0;

/* the right stick's deflection that counts as aiming with it, clear of a
worn stick's drift */
#define STICK_AIMING_DEFLECTION 8000

/* (input.mouse_vertical_sensitivity, read with it) */
static float vertical_sensitivity = 1.0f;

static float mouse_sensitivity(void)
{
	static float sensitivity;
	static unsigned long read_at = (unsigned long)-1;

	if (read_at != config_changes())
	{
		read_at = config_changes();
		sensitivity = (float)config_real("input.mouse_sensitivity");
		if (sensitivity <= 0.0f)
			sensitivity = 1.0f;
		vertical_sensitivity = (float)config_real("input.mouse_vertical_sensitivity");
		if (vertical_sensitivity <= 0.0f)
			vertical_sensitivity = sensitivity;
	}
	return sensitivity;
}

/* the game's own dead zone of each stick, of 32767 (source/input/input_xbox.c) */
#define STICK_DEAD_RANGE 9000
/* the most a stick's dead zone setting takes, in percent */
#define STICK_DEAD_ZONE_MAXIMUM 50

/* the deflection a stick reads as none, of 32767, for the game's sticks
(stick 0 the left, 1 the right): input.left_stick_dead_zone and
input.right_stick_dead_zone as a percentage, else the game's own */
short halo_stick_dead_range(short stick)
{
	static const char *const settings[2] = { "input.left_stick_dead_zone", "input.right_stick_dead_zone" };
	static short ranges[2] = { STICK_DEAD_RANGE, STICK_DEAD_RANGE };
	static unsigned long read_at = (unsigned long)-1;
	int index;

	if (read_at != config_changes())
	{
		read_at = config_changes();
		for (index = 0; index < 2; index++)
		{
			long percent = config_integer(settings[index]);

			ranges[index] = percent < 0 || percent > STICK_DEAD_ZONE_MAXIMUM
				? STICK_DEAD_RANGE : (short)(percent * 32767 / 100);
		}
	}
	return ranges[stick ? 1 : 0];
}

/* radians of yaw and pitch for the mouse motion since the last call; the
game adds these to the facing change of the player on gamepad 0 */
void halo_mouse_angles(float x, float y, float *yaw, float *pitch)
{
	/* radians per pixel of relative motion at sensitivity 1 */
	const float scale = 0.0022f;
	static int invert;
	static unsigned long read_at = (unsigned long)-1;
	if (read_at != config_changes())
	{
		read_at = config_changes();
		invert = config_boolean("input.invert_mouse");
	}
	*yaw = -x * scale * mouse_sensitivity();
	*pitch = (invert ? y : -y) * scale * vertical_sensitivity;
}

int halo_linux_mouse_look(short gamepad_index, float *yaw, float *pitch)
{
	float x, y;

	*yaw = 0.0f;
	*pitch = 0.0f;
	if (gamepad_index != 0)
		return FALSE;
	pthread_mutex_lock(&mouse_lock);
	x = mouse_pending_x;
	y = mouse_pending_y;
	mouse_pending_x = 0.0f;
	mouse_pending_y = 0.0f;
	mouse_polls_unconsumed = 0;
	pthread_mutex_unlock(&mouse_lock);
	if (x == 0.0f && y == 0.0f)
		return FALSE;
	halo_mouse_angles(x,y,yaw,pitch);
	return TRUE;
}

#if defined(HALO_ANDROID) || defined(HALO_WEB)
/* the touch controls moved the player or the aim (halo_linux_touch_aiming) */
static void touch_used(void)
{
	pthread_mutex_lock(&mouse_lock);
	touch_aimed_ms = SDL_GetTicks();
	pthread_mutex_unlock(&mouse_lock);
}
#endif

/* ---------- the text chat's on-screen keyboard (halo_keyboard.h) */

/* Each controller's buttons, before the on-screen keyboard consumes them. */
static unsigned long chat_pad[PORT_COUNT], chat_physical_pad[PORT_COUNT];

static void chat_pad_record(short port, const XINPUT_GAMEPAD *pad)
{
	/* (an analog button pressed half way; the stick most of the way) */
	enum { PRESSED = 0x80, PUSHED = 22000 };
	unsigned long buttons = 0;

	if (pad->wButtons & XINPUT_GAMEPAD_DPAD_UP) buttons |= 1UL << HALO_CHAT_PAD_UP;
	if (pad->wButtons & XINPUT_GAMEPAD_DPAD_DOWN) buttons |= 1UL << HALO_CHAT_PAD_DOWN;
	if (pad->wButtons & XINPUT_GAMEPAD_DPAD_LEFT) buttons |= 1UL << HALO_CHAT_PAD_LEFT;
	if (pad->wButtons & XINPUT_GAMEPAD_DPAD_RIGHT) buttons |= 1UL << HALO_CHAT_PAD_RIGHT;
	if (pad->wButtons & XINPUT_GAMEPAD_START) buttons |= 1UL << HALO_CHAT_PAD_START;
	if (pad->bAnalogButtons[XINPUT_GAMEPAD_A] >= PRESSED) buttons |= 1UL << HALO_CHAT_PAD_A;
	if (pad->bAnalogButtons[XINPUT_GAMEPAD_B] >= PRESSED) buttons |= 1UL << HALO_CHAT_PAD_B;
	if (pad->bAnalogButtons[XINPUT_GAMEPAD_X] >= PRESSED) buttons |= 1UL << HALO_CHAT_PAD_X;
	if (pad->bAnalogButtons[XINPUT_GAMEPAD_Y] >= PRESSED) buttons |= 1UL << HALO_CHAT_PAD_Y;
	if (pad->sThumbLY > PUSHED) buttons |= 1UL << HALO_CHAT_PAD_STICK_UP;
	if (pad->sThumbLY < -PUSHED) buttons |= 1UL << HALO_CHAT_PAD_STICK_DOWN;
	if (pad->sThumbLX < -PUSHED) buttons |= 1UL << HALO_CHAT_PAD_STICK_LEFT;
	if (pad->sThumbLX > PUSHED) buttons |= 1UL << HALO_CHAT_PAD_STICK_RIGHT;
	chat_pad[port] = buttons;
}

extern short network_chat_controller(void);
unsigned long halo_chat_pad_buttons_for_port(short port)
{
	return port >= 0 && port < PORT_COUNT ? chat_physical_pad[port] : 0;
}

unsigned long halo_chat_pad_buttons(void)
{
	short port = network_chat_controller();
	return chat_pad[port >= 0 && port < PORT_COUNT ? port : 0];
}

int halo_chat_taps(float *x, float *y)
{
	return touch_input_chat_taps(x, y);
}

int halo_chat_wheel_steps(void)
{
	int steps;

	pthread_mutex_lock(&mouse_lock);
	steps = chat_wheel_steps;
	chat_wheel_steps = 0;
	pthread_mutex_unlock(&mouse_lock);
	return steps;
}

int halo_chat_touch_layout(void)
{
#if defined(HALO_ANDROID)
	return TRUE;
#elif defined(HALO_WEB)
	int used;

	pthread_mutex_lock(&mouse_lock);
	used = touch_aimed_ms != 0;
	pthread_mutex_unlock(&mouse_lock);
	return used;
#else
	return FALSE;
#endif
}

/* the first controller's buttons held as the on-screen keyboard closed (the
B that closed it, the Start or the A that sent the line), which the game
gets none of till each is let go: it would see a new press of it, a pause
menu opened, a melee, a jump (the triggers are analog buttons too) */
static WORD chat_held_buttons[PORT_COUNT];
static unsigned char chat_held_analog[PORT_COUNT];

static void chat_pad_hold_over(short port, XINPUT_GAMEPAD *pad)
{
	int index;

	if (network_chat_controller() == port)
	{
		chat_held_buttons[port] = pad->wButtons;
		chat_held_analog[port] = 0;
		for (index = 0; index < 8; index++)
		{
			if (pad->bAnalogButtons[index])
				chat_held_analog[port] |= (unsigned char)(1 << index);
		}
		memset(pad, 0, sizeof(*pad));
		return;
	}
	chat_held_buttons[port] &= pad->wButtons;
	pad->wButtons &= (WORD)~chat_held_buttons[port];
	for (index = 0; index < 8; index++)
	{
		if (!(chat_held_analog[port] & (1 << index)))
			continue;
		if (pad->bAnalogButtons[index])
			pad->bAnalogButtons[index] = 0;
		else
			chat_held_analog[port] &= (unsigned char)~(1 << index);
	}
}

/* the first controller's D-pad left and right held as a vote took them,
which the game gets none of till each is let go: else a vote's end would
hand it a press (the Fishsticks layout switches grenades with left) */
static WORD vote_held_buttons;

static void vote_pad_hold_over(XINPUT_GAMEPAD *pad)
{
	const WORD sides = XINPUT_GAMEPAD_DPAD_LEFT | XINPUT_GAMEPAD_DPAD_RIGHT;

	if (network_vote_pad_open())
		vote_held_buttons |= (WORD)(pad->wButtons & sides);
	else
		vote_held_buttons &= pad->wButtons;
	if (network_vote_pad_open())
		pad->wButtons &= (WORD)~sides;
	else
		pad->wButtons &= (WORD)~vote_held_buttons;
}

int halo_gamepad_last_used(void)
{
	Uint64 pad, keyboard;

	pthread_mutex_lock(&mouse_lock);
	pad = pad_used_ms > stick_aimed_ms ? pad_used_ms : stick_aimed_ms;
	keyboard = keyboard_used_ms > mouse_aimed_ms ? keyboard_used_ms : mouse_aimed_ms;
	pthread_mutex_unlock(&mouse_lock);
	return pad != 0 && pad > keyboard;
}

/* the touch controls' stick as the player's movement (input_abstraction.c's
keyboard_controls_update), forward and strafe -1..1, whatever the
profile's sticks do; nonzero while it is pushed. Nothing but on Android and
the web (port/web/site/touch.js). */
int halo_linux_touch_move(short controller_index, float *forward, float *strafe)
{
	*forward = 0.0f;
	*strafe = 0.0f;
	if (controller_index != 0)
		return FALSE;
#if defined(HALO_ANDROID) || defined(HALO_WEB)
	if (!touch_input_move(forward, strafe) || network_chat_controller() == 0)
	{
		*forward = 0.0f;
		*strafe = 0.0f;
		return FALSE;
	}
	touch_used();
	return TRUE;
#else
	return FALSE;
#endif
}

/* the touch controls' swipe and gyroscope since the last call, in radians at
the mouse's rate per pixel (the view applies its own sensitivity), each
apart: player_control.c inverts the swipe as the profile inverts the stick,
not the gyroscope, which turns as the phone does, and makes them the
stick's rate before the magnetism. Nothing but on Android and the web. */
int halo_linux_touch_look(short gamepad_index, float *yaw, float *pitch, float *gyro_yaw, float *gyro_pitch)
{
	*yaw = 0.0f;
	*pitch = 0.0f;
	*gyro_yaw = 0.0f;
	*gyro_pitch = 0.0f;
	if (gamepad_index != 0)
		return FALSE;
#if defined(HALO_ANDROID) || defined(HALO_WEB)
	touch_input_look(0.0022f, yaw, pitch, gyro_yaw, gyro_pitch);
	/* (none while the chat's on-screen keyboard is up: what was swiped is
	dropped, not saved for after) */
	if (network_chat_keyboard_open() && network_chat_controller() == 0)
	{
		*yaw = 0.0f;
		*pitch = 0.0f;
		*gyro_yaw = 0.0f;
		*gyro_pitch = 0.0f;
	}
	if (*yaw == 0.0f && *pitch == 0.0f && *gyro_yaw == 0.0f && *gyro_pitch == 0.0f)
		return FALSE;
	touch_used();
	return TRUE;
#else
	return FALSE;
#endif
}

/* whether port 0's player aims with the touch controls without their aim
assist (input.touch_aim_assist false): no magnetism, as for the mouse
(player_control.c), until a stick moves the aim again */
int halo_linux_touch_aiming(short gamepad_index)
{
#if defined(HALO_ANDROID) || defined(HALO_WEB)
	int aiming;

	if (gamepad_index != 0 || touch_input_aim_assist())
		return FALSE;
	pthread_mutex_lock(&mouse_lock);
	aiming = touch_aimed_ms != 0 && touch_aimed_ms >= stick_aimed_ms;
	pthread_mutex_unlock(&mouse_lock);
	return aiming;
#else
	(void)gamepad_index;
	return FALSE;
#endif
}

/* whether the player on the gamepad aims with the mouse (it moved after the
right stick last did) and input.mouse_aim_assist is off: then the view's
magnetism leaves them be (player_control.c); the bullets' autoaim stays */
int halo_linux_mouse_aiming(short gamepad_index)
{
	static int aim_assist;
	static unsigned long read_at = (unsigned long)-1;
	int aiming;

	if (gamepad_index != 0)
		return FALSE;
	if (read_at != config_changes())
	{
		read_at = config_changes();
		aim_assist = config_boolean("input.mouse_aim_assist");
	}
	/* the host's policy (network.block_mouse_aim_assist, network_distributed.c)
	turns the magnetism off for whoever aims with the mouse, whatever their
	own setting: the mouse aims unless the right stick (or a touch) did last,
	and no stick aiming at all is the mouse's, except before anything aimed
	with a controller connected (a pad player yet to touch the right stick) */
	if (network_aim_assist_blocked())
	{
		int gamepad_connected = SDL_HasGamepad() ? 1 : 0;

		pthread_mutex_lock(&mouse_lock);
		aiming = network_rules_mouse_is_aim_device(mouse_aimed_ms, stick_aimed_ms, touch_aimed_ms,
			gamepad_connected);
		pthread_mutex_unlock(&mouse_lock);
		return aiming;
	}
	if (aim_assist)
		return FALSE;
	pthread_mutex_lock(&mouse_lock);
	aiming = mouse_aimed_ms != 0 && mouse_aimed_ms >= stick_aimed_ms;
	pthread_mutex_unlock(&mouse_lock);
	return aiming;
}

#ifdef HALO_BROWSER
#include <emscripten/emscripten.h>

/* Touch aiming (port/web/assets/touch/touch-controls.js): a finger dragged
across the screen turns the view exactly as the mouse does, in pixels of
relative motion (mouse_poll's accumulation, and it counts as aiming with the
mouse for halo_linux_mouse_aiming). Called on the page's main thread. */
EMSCRIPTEN_KEEPALIVE void platform_web_touch_look(float dx, float dy)
{
	pthread_mutex_lock(&mouse_lock);
	mouse_pending_x += dx;
	mouse_pending_y += dy;
	if (dx != 0.0f || dy != 0.0f)
		mouse_aimed_ms = SDL_GetTicks();
	pthread_mutex_unlock(&mouse_lock);
}

/* Text chat from the touch controls' text box (touch-controls.js), for a
phone with no keyboard: the page puts the line's characters one by one, then
says it to everyone or the team; port/linux/game/chat.c takes it on the
game's thread (platform_chat_take_line) and says it as a typed line. Only
printable ASCII is kept, as the keyboard types. Called on the page's main
thread. */
enum
{
	WEB_CHAT_LINE_SIZE = 81
};

static pthread_mutex_t web_chat_lock = PTHREAD_MUTEX_INITIALIZER;
static char web_chat_typed[WEB_CHAT_LINE_SIZE];
static int web_chat_typed_length;
static char web_chat_line[WEB_CHAT_LINE_SIZE];
static int web_chat_team;
static BOOL web_chat_pending;

EMSCRIPTEN_KEEPALIVE void platform_web_chat_put(int character)
{
	pthread_mutex_lock(&web_chat_lock);
	if (character >= ' ' && character <= '~' && web_chat_typed_length < WEB_CHAT_LINE_SIZE - 1)
		web_chat_typed[web_chat_typed_length++] = (char)character;
	pthread_mutex_unlock(&web_chat_lock);
}

EMSCRIPTEN_KEEPALIVE void platform_web_chat_say(int team)
{
	pthread_mutex_lock(&web_chat_lock);
	memcpy(web_chat_line, web_chat_typed, (size_t)web_chat_typed_length);
	web_chat_line[web_chat_typed_length] = 0;
	web_chat_team = team != 0;
	web_chat_pending = web_chat_typed_length > 0;
	web_chat_typed_length = 0;
	pthread_mutex_unlock(&web_chat_lock);
}

int platform_chat_take_line(int *team, char *text, int size)
{
	int taken;

	if (size <= 0)
		return 0;
	pthread_mutex_lock(&web_chat_lock);
	taken = web_chat_pending;
	if (taken)
	{
		snprintf(text, (size_t)size, "%s", web_chat_line);
		*team = web_chat_team;
		web_chat_pending = FALSE;
	}
	pthread_mutex_unlock(&web_chat_lock);
	return taken;
}
#endif
/* the device the player last used (Controls Setup's page, and the button
prompts: platform_prompt_scheme): halo_prompt_schemes.h's, 0 the keyboard
(or mouse), 1 an Xbox-like pad, 2 a PlayStation pad, 3 a Nintendo pad, 4 a
Steam Deck, 6 a Steam Controller */
#ifdef HALO_HALO2
/* split screen (halo_keyboard_prompts_player): the first player's own
devices are the keyboard, the mouse and the first port's pad; which of them
he used last (-1: none yet), whatever the other players' pads do. The port
sdl_gamepad_state is reading, and the first port's pad (NULL none) */
static int first_player_scheme = -1;
static int gamepad_state_port;
static SDL_Gamepad *first_port_pad;
/* the pad he may have used last, and its scheme: a pad's port can change
after it is used (the launcher's screen, platform_input_scheme_used, has no
ports; one pad is the first port's until a second player joins, and its A
can still be down from the launcher as the game starts), so it counts for
the first player only while it is the first port's pad, at the time his
prompts are asked for (halo_keyboard_prompts_player) */
static SDL_Gamepad *first_player_pad_pending;
static int first_player_pad_pending_scheme;
#define FIRST_PLAYER_USED(scheme) (first_player_scheme = (scheme), first_player_pad_pending = NULL)
#define FIRST_PLAYER_PAD_USED(pad, scheme) (first_player_pad_pending = (pad), first_player_pad_pending_scheme = (scheme))
#else
#define FIRST_PLAYER_USED(scheme) ((void)0)
#endif

static int last_input_scheme = 1;
static BOOL last_input_seen = FALSE;
/* (the kind of pad used last, for prompts that never show keys) */
static int last_pad_scheme = 1;

int platform_input_scheme(void)
{
	/* (before any input: a pad if one is connected, else the keyboard; on
	Android the controller's, whose buttons its touch controls are drawn
	as) */
	if (!last_input_seen)
	{
#ifdef HALO_ANDROID
		return 1;
#else
		return SDL_HasGamepad() ? 1 : 0;
#endif
	}
	return last_input_scheme;
}

/* the device every button prompt is drawn for: the menus' (the Chupathingy
menus' and the code-drawn screens', ui_overlay.c; the Xbox and Gearbox
menus' pictures, menu_tags.c) and the HUD's (halo_keyboard_prompts). The
device used last, but with input.keyboard_prompts set to false (in
config.toml alone: the menus no longer have it) never the keyboard: the
controller's buttons always, as that setting's false was */
int platform_prompt_scheme(void)
{
	static int forced = -2;
	int scheme;

	/* (debug.prompt_device: one device's prompts whatever is used, for
	screenshots and tests) */
	if (forced == -2 && config_loaded_yet())
		forced = prompt_scheme_named(config_string("debug.prompt_device"));
	if (forced >= 0)
		return forced;
	scheme = platform_input_scheme();

	if (scheme == 0 && !config_boolean("input.keyboard_prompts"))
		return last_pad_scheme;
	return scheme;
}

/* a pad's scheme: by its type, but the Steam Deck's and the Steam
Controller's by Valve's numbers (halo_prompt_schemes.h) */
static int scheme_of(SDL_Gamepad *gamepad)
{
	int by_type;
	const char *steam_deck = SDL_getenv("SteamDeck");

	switch (SDL_GetGamepadType(gamepad))
	{
	case SDL_GAMEPAD_TYPE_PS3:
	case SDL_GAMEPAD_TYPE_PS4:
	case SDL_GAMEPAD_TYPE_PS5:
		by_type = PROMPT_SCHEME_PLAYSTATION;
		break;
	case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_PRO:
	case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_LEFT:
	case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT:
	case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_PAIR:
		by_type = PROMPT_SCHEME_NINTENDO;
		break;
	default:
		by_type = PROMPT_SCHEME_XBOX;
		break;
	}
	return prompt_scheme_of_pad(by_type, SDL_GetGamepadVendor(gamepad), SDL_GetGamepadProduct(gamepad),
		steam_deck && !strcmp(steam_deck, "1"));
}

void platform_input_scheme_used(void *gamepad)
{
	if (gamepad)
	{
		last_pad_scheme = scheme_of((SDL_Gamepad *)gamepad);
		last_input_scheme = last_pad_scheme;
	}
	else
	{
		last_input_scheme = 0;
	}
	last_input_seen = TRUE;
#ifdef HALO_HALO2
	if (gamepad)
		FIRST_PLAYER_PAD_USED((SDL_Gamepad *)gamepad, last_input_scheme);
	else
#endif
		FIRST_PLAYER_USED(last_input_scheme);
}

/* collects the motion the game has not asked for yet; motion that nobody
consumes for a few polls (menus, cutscenes) is dropped so it cannot jerk
the view later */
static void mouse_poll(const struct platform_input_state *input)
{
	pthread_mutex_lock(&mouse_lock);
	if (++mouse_polls_unconsumed > 4)
	{
		mouse_pending_x = 0.0f;
		mouse_pending_y = 0.0f;
	}
	console_wheel_accumulated += input->mouse_wheel;
	if (!input->mouse_released)
	{
		int button;

		mouse_pending_x += input->mouse_dx;
		mouse_pending_y += input->mouse_dy;
		if (input->mouse_dx != 0.0f || input->mouse_dy != 0.0f)
			mouse_aimed_ms = SDL_GetTicks();
		/* (the mouse used, not nudged: the prompts show the keyboard's) */
		for (button = 1; button < PLATFORM_MOUSE_BUTTON_COUNT && !input->mouse_buttons[button]; button++)
			;
		if (button < PLATFORM_MOUSE_BUTTON_COUNT || input->mouse_wheel != 0.0f ||
			fabsf(input->mouse_dx) + fabsf(input->mouse_dy) > 8.0f)
		{
			last_input_scheme = 0;
			last_input_seen = TRUE;
			FIRST_PLAYER_USED(0);
		}
		mouse_wheel_accumulated += input->mouse_wheel;
		if (input->mouse_wheel != 0.0f)
			wheel_moved_ms = SDL_GetTicks();
	}
	pthread_mutex_unlock(&mouse_lock);
}

/* ---------- keyboard and mouse as a controller */

static BYTE analog(BOOL down)
{
	return down ? 0xff : 0x00;
}

/* the game's on-screen keyboard is up (platform_text_typing): the keys type
into it (XInputDebugGetKeystroke passes them to the game), but for the
arrows, which move about it, enter (Done, once let go of since it came up)
and escape (cancel) */
static BOOL text_typing;
static BOOL text_typing_enter_armed;
static BOOL text_typing_enter_blocked;
/* (the on-screen keyboard's, and a menu's text field's: menu_functions.c) */
static BOOL text_typing_keyboard, text_typing_field;

static void text_typing_update(void)
{
	BOOL typing = text_typing_keyboard || text_typing_field;

	if (typing && !text_typing)
		text_typing_enter_armed = FALSE;
	if (!typing && text_typing)
		text_typing_enter_blocked = TRUE;
	text_typing = typing;
}

void platform_text_typing(int typing)
{
	text_typing_keyboard = typing != 0;
	text_typing_update();
#ifdef HALO_ANDROID
	/* (on a touchscreen: Android's on-screen keyboard as well, sdl_platform.c) */
	platform_screen_keyboard(text_typing_keyboard, FALSE);
#endif
}

void platform_text_field(int typing, int password)
{
	text_typing_field = typing != 0;
	text_typing_update();
	/* (with no keyboard: Steam's on-screen one, or Android's, sdl_platform.c) */
	platform_screen_keyboard(text_typing_field, typing && password);
}

static void typing_gamepad(const struct platform_input_state *input, XINPUT_GAMEPAD *pad)
{
	const unsigned char *k = input->keys;
	BOOL enter = k[SDL_SCANCODE_RETURN] || k[SDL_SCANCODE_KP_ENTER];

	if (k[SDL_SCANCODE_UP]) pad->wButtons |= XINPUT_GAMEPAD_DPAD_UP;
	if (k[SDL_SCANCODE_DOWN]) pad->wButtons |= XINPUT_GAMEPAD_DPAD_DOWN;
	if (k[SDL_SCANCODE_LEFT]) pad->wButtons |= XINPUT_GAMEPAD_DPAD_LEFT;
	if (k[SDL_SCANCODE_RIGHT]) pad->wButtons |= XINPUT_GAMEPAD_DPAD_RIGHT;
	if (!enter)
		text_typing_enter_armed = TRUE;
	else if (text_typing_enter_armed)
		pad->wButtons |= XINPUT_GAMEPAD_START;
	pad->bAnalogButtons[XINPUT_GAMEPAD_B] |= analog(k[SDL_SCANCODE_ESCAPE]);
}

#ifdef HALO_CAPTURE
static int capture_key(int clip);
#endif

/* whether a key is one that takes a screenshot or a clip (Print Screen,
controls.screenshot's, controls.clip's): pressing one is not using the
keyboard, so the prompts stay the controller's */
static BOOL capture_scancode(int scancode)
{
#ifdef HALO_CAPTURE
	return scancode == SDL_SCANCODE_PRINTSCREEN || scancode == capture_key(0) || scancode == capture_key(1);
#else
	(void)scancode;
	return FALSE;
#endif
}

static void keyboard_gamepad(const struct platform_input_state *input, XINPUT_GAMEPAD *pad)
{
	const unsigned char *k = input->keys;
	BOOL mouse = !input->mouse_released;
	const unsigned char *m = input->mouse_buttons;
	int x = 0, y = 0;
	BOOL enter = k[SDL_SCANCODE_RETURN] || k[SDL_SCANCODE_KP_ENTER];

	/* The Enter that finished typing must be released before it can
	   activate the menu underneath the keyboard. */
	if (!enter)
		text_typing_enter_blocked = FALSE;

	{
		int scancode;

		/* (not a system shortcut: Command held, as a screenshot's; not the
		screenshot's and clip's keys; and the modifiers alone do not count) */
		for (scancode = SDL_SCANCODE_A; scancode < SDL_SCANCODE_LCTRL && !k[SDL_SCANCODE_LGUI] &&
			!k[SDL_SCANCODE_RGUI]; scancode++)
		{
			if (k[scancode] && !capture_scancode(scancode))
			{
				last_input_scheme = 0;
				last_input_seen = TRUE;
				FIRST_PLAYER_USED(0);
				break;
			}
		}
	}
	if (text_typing)
	{
		typing_gamepad(input, pad);
		return;
	}

	if (k[SDL_SCANCODE_D]) x++;
	if (k[SDL_SCANCODE_A]) x--;
	if (k[SDL_SCANCODE_W]) y++;
	if (k[SDL_SCANCODE_S]) y--;
	if (x || y)
	{
		/* full deflection, diagonals on the unit circle */
		float length = (x && y) ? 0.70710678f : 1.0f;

		pad->sThumbLX = (SHORT)(x * 32767 * length);
		pad->sThumbLY = (SHORT)(y * 32767 * length);
	}

	if (k[SDL_SCANCODE_UP]) pad->wButtons |= XINPUT_GAMEPAD_DPAD_UP;
	if (k[SDL_SCANCODE_DOWN]) pad->wButtons |= XINPUT_GAMEPAD_DPAD_DOWN;
	if (k[SDL_SCANCODE_LEFT]) pad->wButtons |= XINPUT_GAMEPAD_DPAD_LEFT;
	if (k[SDL_SCANCODE_RIGHT]) pad->wButtons |= XINPUT_GAMEPAD_DPAD_RIGHT;
	if (k[SDL_SCANCODE_F1]) pad->wButtons |= XINPUT_GAMEPAD_BACK;
	/* (and F2 Start, beside it as the pad's two are: Online Games' My
	Profile; escape is B) */
	if (k[SDL_SCANCODE_F2]) pad->wButtons |= XINPUT_GAMEPAD_START;

	/* (escape backs out, as backspace does: the pause menu's B resumes the
	game, the main menu's asks to quit; Start would choose, as A does) */
	keyboard_join_down = k[SDL_SCANCODE_SPACE] || virtual_keyboard_join;
	pad->bAnalogButtons[XINPUT_GAMEPAD_A] |= analog(keyboard_join_down ||
		(enter && !text_typing_enter_blocked) || virtual_keyboard_done);
	pad->bAnalogButtons[XINPUT_GAMEPAD_B] |= analog(k[SDL_SCANCODE_ESCAPE] || k[SDL_SCANCODE_BACKSPACE] ||
		(mouse && m[SDL_BUTTON_X1]));
	#if defined(HALO_ANDROID) && !defined(HALO_BROWSER)
	/* the system back key (gesture or button) backs out of menus */
	pad->bAnalogButtons[XINPUT_GAMEPAD_B] |= analog(k[SDL_SCANCODE_AC_BACK]);
#endif
	pad->bAnalogButtons[XINPUT_GAMEPAD_X] |= analog(k[SDL_SCANCODE_DELETE] || k[SDL_SCANCODE_E]);
	pad->bAnalogButtons[XINPUT_GAMEPAD_Y] |= analog(k[SDL_SCANCODE_TAB]);
	/* (Online Games' Link Profile: browser_screen.c) */
	pad->bAnalogButtons[XINPUT_GAMEPAD_BLACK] |= analog(k[SDL_SCANCODE_C]);
	/* (and Q, the left bumper's: the game type editor's pages, with C) */
	pad->bAnalogButtons[XINPUT_GAMEPAD_WHITE] |= analog(k[SDL_SCANCODE_Q]);
	/* (X, the right trigger's: Online Games' next sort, ui_overlay.c's key
	cap for it) */
	pad->bAnalogButtons[XINPUT_GAMEPAD_RIGHT_TRIGGER] |= analog(k[SDL_SCANCODE_X]);
}

static BOOL chat_typing;

#ifdef HALO_GUIDE
/* ---------- the Guide's input (guide_input.h): while it is open, the
first player's keyboard and controllers drive it alone */

static BOOL guide_capture;
static unsigned int guide_held;
/* the buttons held as it closed (XINPUT_GAMEPAD_* masks, and a bit for
each analog button), up for the game until let go of */
static WORD guide_released_buttons;
static unsigned int guide_released_analog;

static BOOL guide_confirm_swap;

void platform_guide_confirm_swap(int swap)
{
	guide_confirm_swap = swap != 0;
}

void platform_guide_capture(int capture)
{
	guide_confirm_swap = FALSE;
	guide_capture = capture != 0;
	if (!guide_capture)
		guide_held = 0;
}

unsigned int platform_guide_held(void)
{
	return guide_capture ? guide_held : 0;
}

/* the asks to open or close it (platform_guide_toggles) */
static int guide_toggles;

int platform_guide_toggles(void)
{
	int toggles = guide_toggles;

	guide_toggles = 0;
	return toggles;
}

/* controls.delta's keys, read again when config.toml changes: whether one
of them is down now */
static BOOL guide_key_down(const struct platform_input_state *input)
{
	static unsigned long read_at = (unsigned long)-1;
	static int keys[DELTA_KEYS_MOST], key_count;
	int index;

	if (read_at != config_changes())
	{
		char names[DELTA_KEYS_MOST][DELTA_KEY_NAME_SIZE];
		int count = delta_keys_split(config_string("controls.delta"), names, DELTA_KEYS_MOST);

		read_at = config_changes();
		key_count = 0;
		for (index = 0; index < count; index++)
		{
			int key = halo_input_from_name(names[index]);

			/* (a key alone, not a mouse button; never the console's `) */
			if (key >= 0 && key < SDL_SCANCODE_COUNT && key != SDL_SCANCODE_GRAVE)
				keys[key_count++] = key;
		}
	}
	for (index = 0; index < key_count; index++)
	{
		if (input->keys[keys[index]])
			return TRUE;
	}
	return FALSE;
}

/* the asks to open or close the Guide this poll: its key and the Guide
button pressed, Back held in the menus with delta.hold_back (pad: port 0's,
everything merged). The Guide is the first player's: only their gamepads
(port 0's, and those sharing its player) ask, never split screen's others,
and nothing opens it over chat's or a field's typing */
#ifdef HALO_CAPTURE
/* capture_asks': the capture buttons' Back and a stick held, taken from the
menus (and from DELTA's hold of Back) */
static BOOL capture_combination;
#endif

static void guide_asks(const struct platform_input_state *input, SDL_Gamepad *gamepads[], int count,
	XINPUT_GAMEPAD *pad)
{
	static BOOL key_was, button_was;
	static struct delta_back_hold back_hold;
	int index, back;
	BOOL typing_free = guide_capture || (!chat_typing && !text_typing);
	BOOL key_down = !console_is_active() && typing_free && guide_key_down(input);
	BOOL button_down = FALSE;

	if (key_down && !key_was)
		guide_toggles++;
	key_was = key_down;
	if (config_boolean("controls.delta_button") && typing_free && !console_is_active())
	{
		for (index = 0; index < count; index++)
			button_down = button_down || (gamepads[index] && SDL_GetGamepadButton(gamepads[index], SDL_GAMEPAD_BUTTON_GUIDE));
	}
	if (button_down && !button_was)
		guide_toggles++;
	button_was = button_down;
	/* (Back held in the menus, once a hold; never in a game, where Back is
	the scoreboard. While it is down the menus don't get it: a tap reaches
	them once let go, a hold never, so the main menu's Back doesn't quit
	under DELTA) */
#ifdef HALO_CAPTURE
	/* (Back taken by the capture buttons: their press is no hold and no tap,
	cleared from the pad before this read it) */
	if (capture_combination)
		delta_back_hold_cancel(&back_hold);
#endif
	back = delta_back_hold_step(&back_hold, (pad->wButtons & XINPUT_GAMEPAD_BACK) != 0,
		!guide_capture && input->menus && config_boolean("delta.hold_back"), (unsigned long)SDL_GetTicks());
	if (back & DELTA_BACK_OPEN)
		guide_toggles++;
	if (back & DELTA_BACK_PASS)
		pad->wButtons |= XINPUT_GAMEPAD_BACK;
	else
		pad->wButtons &= (WORD)~XINPUT_GAMEPAD_BACK;
}

#ifdef HALO_CAPTURE
/* controls.screenshot's and controls.clip's keys, read again when
config.toml changes (-1: none) */
static int capture_key(int clip)
{
	static unsigned long read_at = (unsigned long)-1;
	static int keys[2] = { -1, -1 };

	if (read_at != config_changes())
	{
		int index;

		read_at = config_changes();
		for (index = 0; index < 2; index++)
		{
			keys[index] = halo_input_from_name(config_string(index ? "controls.clip" : "controls.screenshot"));
			if (keys[index] < 0 || keys[index] >= SDL_SCANCODE_COUNT)
				keys[index] = -1;
		}
	}
	return keys[clip ? 1 : 0];
}

/* a screenshot or a clip asked for this poll: Print Screen or
controls.screenshot's key, controls.clip's (neither while typing, should it
be a letter's), or with controls.capture_buttons the first player's Share
button or Back with the right stick pressed, and Back with the left stick
for a clip. Back and the sticks' clicks of those, until Back is let go,
are the capture's alone: the menus and DELTA's hold of Back do not get
them (pad) */
static void capture_asks(const struct platform_input_state *input, SDL_Gamepad *gamepads[], int count,
	XINPUT_GAMEPAD *pad)
{
	static BOOL shot_was, clip_was;
	BOOL combination = capture_combination;
	BOOL back_held = FALSE;
	int shot_key = capture_key(0), clip_key = capture_key(1), index;
	BOOL typing = chat_typing || text_typing || console_is_active();
	BOOL shot_down = input->keys[SDL_SCANCODE_PRINTSCREEN] || (shot_key >= 0 && input->keys[shot_key] && !typing);
	BOOL clip_down = clip_key >= 0 && input->keys[clip_key] && !typing;

	if (config_boolean("controls.capture_buttons"))
	{
		for (index = 0; index < count; index++)
		{
			SDL_Gamepad *gamepad = gamepads[index];
			BOOL back = gamepad && SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_BACK);

			if (gamepad && (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_MISC1) ||
				(back && SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_RIGHT_STICK))))
			{
				shot_down = TRUE;
			}
			if (back && SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_LEFT_STICK))
				clip_down = TRUE;
			if (back && (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_LEFT_STICK) ||
				SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_RIGHT_STICK)))
			{
				combination = TRUE;
			}
			back_held = back_held || back;
		}
	}
	if (!back_held)
		combination = FALSE;
	capture_combination = combination;
	if (combination)
		pad->wButtons &= (WORD)~(XINPUT_GAMEPAD_BACK | XINPUT_GAMEPAD_LEFT_THUMB | XINPUT_GAMEPAD_RIGHT_THUMB);
	if (shot_down && !shot_was)
		capture_request_screenshot();
	shot_was = shot_down;
	if (clip_down && !clip_was)
		capture_request_clip();
	clip_was = clip_down;
}

#endif
/* the keyboard, as the Guide reads it */
static BYTE guide_key_a, guide_key_b;

static void guide_keyboard(const struct platform_input_state *input, XINPUT_GAMEPAD *pad)
{
	const unsigned char *k = input->keys;

	/* (a text box of the Guide's: the letters type, so only the arrows,
	enter and escape are the Guide's) */
	if (text_typing)
	{
		if (k[SDL_SCANCODE_UP]) pad->wButtons |= XINPUT_GAMEPAD_DPAD_UP;
		if (k[SDL_SCANCODE_DOWN]) pad->wButtons |= XINPUT_GAMEPAD_DPAD_DOWN;
		pad->bAnalogButtons[XINPUT_GAMEPAD_A] |= analog(k[SDL_SCANCODE_RETURN] || k[SDL_SCANCODE_KP_ENTER]);
		pad->bAnalogButtons[XINPUT_GAMEPAD_B] |= analog(k[SDL_SCANCODE_ESCAPE]);
		return;
	}

	if (k[SDL_SCANCODE_UP] || k[SDL_SCANCODE_W]) pad->wButtons |= XINPUT_GAMEPAD_DPAD_UP;
	if (k[SDL_SCANCODE_DOWN] || k[SDL_SCANCODE_S]) pad->wButtons |= XINPUT_GAMEPAD_DPAD_DOWN;
	if (k[SDL_SCANCODE_LEFT] || k[SDL_SCANCODE_A]) pad->wButtons |= XINPUT_GAMEPAD_DPAD_LEFT;
	if (k[SDL_SCANCODE_RIGHT] || k[SDL_SCANCODE_D]) pad->wButtons |= XINPUT_GAMEPAD_DPAD_RIGHT;
	pad->bAnalogButtons[XINPUT_GAMEPAD_A] |= analog(k[SDL_SCANCODE_RETURN] || k[SDL_SCANCODE_KP_ENTER] ||
		k[SDL_SCANCODE_SPACE]);
	pad->bAnalogButtons[XINPUT_GAMEPAD_B] |= analog(k[SDL_SCANCODE_ESCAPE] || k[SDL_SCANCODE_BACKSPACE]);
#ifdef HALO_ANDROID
	pad->bAnalogButtons[XINPUT_GAMEPAD_B] |= analog(k[SDL_SCANCODE_AC_BACK]);
#endif
	pad->bAnalogButtons[XINPUT_GAMEPAD_X] |= analog(k[SDL_SCANCODE_M]);
	pad->bAnalogButtons[XINPUT_GAMEPAD_Y] |= analog(k[SDL_SCANCODE_TAB]);
	pad->bAnalogButtons[XINPUT_GAMEPAD_WHITE] |= analog(k[SDL_SCANCODE_Q]);
	pad->bAnalogButtons[XINPUT_GAMEPAD_BLACK] |= analog(k[SDL_SCANCODE_E]);
	pad->bAnalogButtons[XINPUT_GAMEPAD_LEFT_TRIGGER] |= analog(k[SDL_SCANCODE_PAGEUP]);
	pad->bAnalogButtons[XINPUT_GAMEPAD_RIGHT_TRIGGER] |= analog(k[SDL_SCANCODE_PAGEDOWN]);
}

/* (an analog button counts as held past a third of its travel) */
#define GUIDE_ANALOG_HELD 0x50

/* port 0's state, after everything is merged into it: the Guide's while it
is open (the game gets a controller at rest), and what was held as it
closed kept up until let go of */
static void guide_take(XINPUT_GAMEPAD *pad)
{
	static BOOL was_capturing;
	int index;

	if (guide_capture)
	{
		unsigned int held = 0;

		if ((pad->wButtons & XINPUT_GAMEPAD_DPAD_UP) || pad->sThumbLY > 16000) held |= GUIDE_INPUT_UP;
		if ((pad->wButtons & XINPUT_GAMEPAD_DPAD_DOWN) || pad->sThumbLY < -16000) held |= GUIDE_INPUT_DOWN;
		if ((pad->wButtons & XINPUT_GAMEPAD_DPAD_LEFT) || pad->sThumbLX < -16000) held |= GUIDE_INPUT_LEFT;
		if ((pad->wButtons & XINPUT_GAMEPAD_DPAD_RIGHT) || pad->sThumbLX > 16000) held |= GUIDE_INPUT_RIGHT;
		if (pad->wButtons & XINPUT_GAMEPAD_START) held |= GUIDE_INPUT_START;
		if (pad->wButtons & XINPUT_GAMEPAD_BACK) held |= GUIDE_INPUT_BACK;
		if (pad->bAnalogButtons[XINPUT_GAMEPAD_A] > GUIDE_ANALOG_HELD) held |= GUIDE_INPUT_A;
		if (pad->bAnalogButtons[XINPUT_GAMEPAD_B] > GUIDE_ANALOG_HELD) held |= GUIDE_INPUT_B;
		if (pad->bAnalogButtons[XINPUT_GAMEPAD_X] > GUIDE_ANALOG_HELD) held |= GUIDE_INPUT_X;
		if (pad->bAnalogButtons[XINPUT_GAMEPAD_Y] > GUIDE_ANALOG_HELD) held |= GUIDE_INPUT_Y;
		if (pad->bAnalogButtons[XINPUT_GAMEPAD_WHITE] > GUIDE_ANALOG_HELD) held |= GUIDE_INPUT_LEFT_BUMPER;
		if (pad->bAnalogButtons[XINPUT_GAMEPAD_BLACK] > GUIDE_ANALOG_HELD) held |= GUIDE_INPUT_RIGHT_BUMPER;
		if (pad->bAnalogButtons[XINPUT_GAMEPAD_LEFT_TRIGGER] > GUIDE_ANALOG_HELD) held |= GUIDE_INPUT_LEFT_TRIGGER;
		if (pad->bAnalogButtons[XINPUT_GAMEPAD_RIGHT_TRIGGER] > GUIDE_ANALOG_HELD) held |= GUIDE_INPUT_RIGHT_TRIGGER;
		guide_held = held;
		/* (and what is held as it closes, up afterwards) */
		guide_released_buttons = pad->wButtons;
		guide_released_analog = 0;
		for (index = 0; index < 8; index++)
		{
			if (pad->bAnalogButtons[index] > 8)
				guide_released_analog |= 1u << index;
		}
		memset(pad, 0, sizeof(*pad));
		was_capturing = TRUE;
		return;
	}
	if (!was_capturing)
		return;
	guide_released_buttons &= pad->wButtons;
	pad->wButtons &= (WORD)~guide_released_buttons;
	for (index = 0; index < 8; index++)
	{
		if (!(guide_released_analog & (1u << index)))
			continue;
		if (pad->bAnalogButtons[index] > 8)
			pad->bAnalogButtons[index] = 0;
		else
			guide_released_analog &= ~(1u << index);
	}
	if (!guide_released_buttons && !guide_released_analog)
		was_capturing = FALSE;
}
#endif

/* the keys held when the game, the menus or the console switch, or text
chat's line or log opens or closes, count as up until let go of: the escape
that opens the pause menu does not also back out of it, nor the one that
closes it (or the console, or the chat's line) pause the game again, nor the
enter that sends a line press anything */
static void keys_held_over_switch(struct platform_input_state *input)
{
	static unsigned char held[SDL_SCANCODE_COUNT];
	static int context = -1;
	int next_context = (input->menus != FALSE) | (text_typing ? 2 : 0) | (console_is_active() ? 4 : 0) |
		(network_chat_typing() ? 8 : 0) | (chat_typing ? 16 : 0);
	int scancode;
	int now = (input->menus != FALSE) | (chat_typing ? 2 : 0);

#ifdef HALO_GUIDE
	/* (the Guide opening or closing too) */
	next_context |= guide_capture ? 32 : 0;
#endif

	if (context != next_context)
	{
		context = next_context;
		memcpy(held, input->keys, sizeof(held));
	}
	for (scancode = 0; scancode < SDL_SCANCODE_COUNT; scancode++)
	{
		if (!input->keys[scancode])
			held[scancode] = 0;
		else if (held[scancode])
			input->keys[scancode] = 0;
	}
}

/* ---------- the keyboard and mouse's own controls */

#define MAXIMUM_BINDINGS 2

static const char *const binding_settings[NUMBER_OF_HALO_KEYBOARD_ACTIONS] =
{
	"controls.move_forward", "controls.move_backward", "controls.strafe_left", "controls.strafe_right",
	"controls.jump", "controls.crouch", "controls.fire", "controls.throw_grenade", "controls.melee",
	"controls.reload", "controls.zoom", "controls.switch_weapon", "controls.switch_grenade", "controls.action",
	"controls.flashlight", "controls.scoreboard", "controls.pause",
	/* (OpenCE's: the screenshot key, and voice chat's push to talk, which the
	game itself does not read: halo_push_to_talk_held; then text chat's:
	chat.c reads them; then OpenCE's text chat's, network_chat.c's; and the votes',
	network_votekick.c's) */
	"controls.screenshot", "controls.push_to_talk", "controls.chat_all", "controls.chat_team",
	"controls.chat_log", "controls.chat", "controls.team_chat", "controls.vote_yes", "controls.vote_no", "controls.voice_channel",
	"controls.toggle_hud", "controls.use_equipment",
	"controls.third_person", "controls.free_camera", "controls.theater_controls",
	"controls.teammate_names", "controls.inspect",
	"controls.vehicle_secondary_fire", "controls.walk",
};

static const struct
{
	const char *name;
	int input;
} named_inputs[] =
{
	/* (SDL's names are "," and "Keypad ,", which a list of bindings, split
	at commas, cannot hold) */
	{ "Comma", SDL_SCANCODE_COMMA },
	{ "Keypad Comma", SDL_SCANCODE_KP_COMMA },
	/* (SDL's is "\\", which a TOML string holds only escaped: controls.delta's
	Mac default names it) */
	{ "Backslash", SDL_SCANCODE_BACKSLASH },
	{ "Backquote", SDL_SCANCODE_GRAVE },
	{ "Mouse Left", INPUT_MOUSE + SDL_BUTTON_LEFT },
	{ "Mouse Right", INPUT_MOUSE + SDL_BUTTON_RIGHT },
	{ "Mouse Middle", INPUT_MOUSE + SDL_BUTTON_MIDDLE },
	{ "Mouse 4", INPUT_MOUSE + SDL_BUTTON_X1 },
	{ "Mouse 5", INPUT_MOUSE + SDL_BUTTON_X2 },
	{ "Wheel", INPUT_WHEEL },
	{ "Wheel Up", INPUT_WHEEL_UP },
	{ "Wheel Down", INPUT_WHEEL_DOWN },
};

/* the bindings, read again when config.toml changes; -1 for none */
static int bindings[NUMBER_OF_HALO_KEYBOARD_ACTIONS][MAXIMUM_BINDINGS];
static unsigned long bindings_read_at = (unsigned long)-1;
static unsigned long keyboard_actions_held;

/* (the C library's case: SDL's string functions are not the Android
guest's) */
static int same_name(const char *a, const char *b)
{
	for (; *a && *b; a++, b++)
	{
		if ((*a >= 'a' && *a <= 'z' ? *a - 32 : *a) != (*b >= 'a' && *b <= 'z' ? *b - 32 : *b))
			return FALSE;
	}
	return *a == *b;
}

int halo_input_from_name(const char *name)
{
	SDL_Scancode scancode;
	size_t index;
	BOOL alt = !strncmp(name, "Alt+", 4);

	if (alt)
	{
		int key = halo_input_from_name(name + 4);
		return key >= 0 && key < SDL_SCANCODE_COUNT ? key | INPUT_ALT : -1;
	}
	for (index = 0; index < sizeof(named_inputs) / sizeof(named_inputs[0]); index++)
	{
		if (same_name(name, named_inputs[index].name))
			return named_inputs[index].input;
	}
	/* (the other mouse buttons, as halo_input_name names them) */
	if (!strncmp(name, "Mouse ", 6) && name[6] >= '1' && name[6] <= '9' && !name[7] &&
		name[6] - '0' < PLATFORM_MOUSE_BUTTON_COUNT)
	{
		return INPUT_MOUSE + (name[6] - '0');
	}
	scancode = SDL_GetScancodeFromName(name);
	return scancode != SDL_SCANCODE_UNKNOWN ? (int)scancode : -1;
}

void halo_input_name(int input, char *name, size_t size)
{
	size_t index;

	if (input >= 0 && (input & INPUT_ALT))
	{
		char key_name[64];

		halo_input_name(input & ~INPUT_ALT, key_name, sizeof(key_name));
		snprintf(name, size, "Alt+%s", key_name);
		return;
	}
	for (index = 0; index < sizeof(named_inputs) / sizeof(named_inputs[0]); index++)
	{
		if (named_inputs[index].input == input)
		{
			snprintf(name, size, "%s", named_inputs[index].name);
			return;
		}
	}
	if (input >= 0 && input < SDL_SCANCODE_COUNT && *SDL_GetScancodeName((SDL_Scancode)input))
		snprintf(name, size, "%s", SDL_GetScancodeName((SDL_Scancode)input));
	else if (input >= INPUT_MOUSE && input < INPUT_WHEEL)
		snprintf(name, size, "Mouse %d", input - INPUT_MOUSE);
	else
		snprintf(name, size, "%s", "");
}

/* a binding's name as the keyboard's layout labels the key: config.toml
names a key by where it sits (its scancode, named as on a US keyboard), so
WASD stays under the fingers on any layout, as Halo PC's DirectInput keys
did, but the menus show what is printed on it: the zoom key "Z" (the key
right of the left Shift) shows as Y on a German keyboard. A key with no
character of its own (Space, Left Shift, the keypad's) keeps its name, as
does one whose character the menus' font has not (beyond Latin-1). */
void halo_input_shown_name(const char *binding, char *shown, size_t size)
{
	int input = halo_input_from_name(binding);
	SDL_Keycode key;

	if (input >= 0 && (input & INPUT_ALT))
	{
		char key_name[64];

		halo_input_shown_name(binding + 4, key_name, sizeof(key_name));
		snprintf(shown, size, "Alt+%s", key_name);
		return;
	}
	snprintf(shown, size, "%s", binding);
#ifdef HALO_ANDROID
	/* (the Android guest's SDL has no keyboard layouts to ask: the US
	names, which match a hardware keyboard's usual labels there) */
	(void)input;
	(void)key;
	return;
#else
	if (input < 0 || input >= SDL_SCANCODE_COUNT)
		return;
	/* (as in key events: the French number row shows its numbers, and a
	non-Latin layout's letters the US ones) */
	key = SDL_GetKeyFromScancode((SDL_Scancode)input, SDL_KMOD_NONE, true);
	if (key == ',')
		snprintf(shown, size, "%s", "Comma");
	else if (key > ' ' && key < 0x7f)
		snprintf(shown, size, "%c", key >= 'a' && key <= 'z' ? (char)(key - 'a' + 'A') : (char)key);
	else if (key >= 0xa1 && key <= 0xff && size >= 2)
	{
		/* (Latin-1, a byte the menus take as its character; the small
		letters made capitals but for sharp s and y with diaeresis) */
		if (key >= 0xe0 && key <= 0xfe && key != 0xf7)
			key -= 0x20;
		shown[0] = (char)key;
		shown[1] = 0;
	}
#endif
}

/* the key of an action, as the menus show it (halo_input_shown_name): its
first binding; 0 for an action with none */
static const char *keyboard_setting(int action)
{
#ifdef HALO_HALO2
	extern int halo2_mode_game(void);
	int game = halo2_mode_game();
	switch (action)
	{
	case HALO_KEYBOARD_DUAL_WIELD:
		return game == 3 ? "controls_halo3.dual_wield" : game ? "controls_halo2.dual_wield" : NULL;
	case HALO_KEYBOARD_FIRE_LEFT:
		return game == 3 ? "controls_halo3.fire_left" : game ? "controls_halo2.fire_left" : NULL;
	case HALO_KEYBOARD_EQUIPMENT:
		return game == 3 ? "controls_halo3.equipment" : NULL;
	case HALO_KEYBOARD_RELOAD_LEFT:
		return game == 3 ? "controls_halo3.reload_left" : game ? "controls_halo2.reload_left" : NULL;
	}
#ifndef HALO_CONSOLE_NO_CONTROLS
	return config_game_binding(game, binding_settings[action]);
#endif
#endif
	return binding_settings[action];
}

static const char *keyboard_setting_text(int action)
{
	const char *name = keyboard_setting(action);
	return name ? config_string(name) : "";
}

int halo_keyboard_action_shown(int action, char *shown, unsigned long size)
{
	char binding[64];
	const char *text;
	size_t length;

	if (action < 0 || action >= NUMBER_OF_HALO_KEYBOARD_ACTIONS || !size)
		return 0;
	text = keyboard_setting_text(action);
	text += strspn(text, " ");
	length = strcspn(text, ",");
	while (length && text[length - 1] == ' ')
		length--;
	if (!length || length >= sizeof(binding))
		return 0;
	memcpy(binding, text, length);
	binding[length] = 0;
	halo_input_shown_name(binding, shown, size);
	return shown[0] != 0;
}

/* the game's button prompts show the keyboard's keys (Halo PC's) in place
of the controller's buttons while the keyboard or mouse was used last (or,
before any input, on the desktop with no controller connected):
platform_prompt_scheme's. Android's touch controls are drawn as the
controller's buttons, and touches leave the prompts the controller's; a
keyboard or mouse used there shows its keys too. */
int halo_keyboard_prompts(void)
{
	return platform_prompt_scheme() == 0;
}

#ifdef HALO_HALO2
/* the same for one player of a split screen game (Halo 2 and Halo 3 modes'
prompts): the first player's show the keys while the keyboard or mouse is
the one of his own devices he used last - another player's controller does
not turn his prompts into buttons, nor his keyboard theirs into keys -, and
the other players' are their controllers' always. One player: as
halo_keyboard_prompts. HALO_PROMPTS_PER_PLAYER=0: the device used last by
anyone, as before. HALO_TEST_PROMPT_PAD=<port>: tests, that port's
controller counts as used at every reading. HALO_CONTROLS_LOG=1: a line
when the first player's answer changes */
int halo_keyboard_prompts_player(int local_player_index)
{
	extern short local_player_count(void);
	static int per_player = -1, logged = -1;
	int scheme, keys;

	if (local_player_count() <= 1)
		return local_player_index <= 0 && halo_keyboard_prompts();
	if (local_player_index != 0)
		return 0;
	if (per_player < 0)
		per_player = !(SDL_getenv("HALO_PROMPTS_PER_PLAYER") && !atoi(SDL_getenv("HALO_PROMPTS_PER_PLAYER")));
	if (!per_player || prompt_scheme_named(config_string("debug.prompt_device")) >= 0 || !config_boolean("input.keyboard_prompts"))
		return halo_keyboard_prompts();
	scheme = first_player_pad_pending && first_player_pad_pending == first_port_pad ? first_player_pad_pending_scheme :
		first_player_scheme >= 0 ? first_player_scheme : first_port_pad ? 1 : 0;
	keys = scheme == 0;
	if (logged != (keys | (halo_keyboard_prompts() ? 2 : 0)) && SDL_getenv("HALO_CONTROLS_LOG"))
	{
		logged = keys | (halo_keyboard_prompts() ? 2 : 0);
		platform_log("prompts: split screen, the first player's show %s (the device used last by anyone: %s)",
			keys ? "the keyboard's keys" : "his controller's buttons", halo_keyboard_prompts() ? "the keyboard" : "a controller");
	}
	return keys;
}
#endif

/* Forge's monitor's keys (halo_keyboard.h's halo_forge_key), read as the
actions' are */
static const char *const forge_binding_settings[NUMBER_OF_HALO_FORGE_KEYS] =
{
	"controls.forge_up", "controls.forge_down", "controls.forge_fast", "controls.forge_grab", "controls.forge_rotate",
	"controls.forge_nearer", "controls.forge_farther", "controls.forge_copy", "controls.forge_delete",
	"controls.forge_upright", "controls.forge_speed", "controls.forge_nudge", "controls.forge_menu",
	"controls.forge_monitor",
};
static int forge_bindings[NUMBER_OF_HALO_FORGE_KEYS][MAXIMUM_BINDINGS];
static unsigned long forge_keys_held;
static unsigned long number_keys_held, game_menu_keys_held, menu_letters_held;

static void bindings_read(void)
{
	int action;

#ifdef HALO_HALO2
	extern int halo2_mode_game(void);
	static int previous_game = -1;
	int game = halo2_mode_game();
	if (game != previous_game)
	{
		previous_game = game;
		bindings_read_at = -1;
	}
#endif
	if (bindings_read_at == config_changes())
		return;
	bindings_read_at = config_changes();
	for (action = 0; action < NUMBER_OF_HALO_KEYBOARD_ACTIONS + NUMBER_OF_HALO_FORGE_KEYS; action++)
	{
		int forge = action - NUMBER_OF_HALO_KEYBOARD_ACTIONS;
		const char *setting = forge < 0 ? keyboard_setting(action) : forge_binding_settings[forge];
		const char *text = forge < 0 ? keyboard_setting_text(action) : config_string(setting);
		int *keys = forge < 0 ? bindings[action] : forge_bindings[forge];
		int slot;

		for (slot = 0; slot < MAXIMUM_BINDINGS; slot++)
		{
			char name[64];
			size_t length;

			keys[slot] = -1;
			while (*text == ' ' || *text == ',')
				text++;
			length = strcspn(text, ",");
			if (!length)
				continue;
			snprintf(name, sizeof(name), "%.*s", (int)length, text);
			while (*name && name[strlen(name) - 1] == ' ')
				name[strlen(name) - 1] = 0;
			keys[slot] = halo_input_from_name(name);
			if (keys[slot] < 0)
				platform_log("controls: %s has no key or button named \"%s\"", setting, name);
			text += length;
		}
	}
}

/* Prompt readers use the same parsed bindings and refresh generation as play.
 * No parallel setting table: a rebind is visible on the next lookup. */
int halo_keyboard_binding_label(int action, int slot, char *shown, unsigned int size)
{
	char name[64];
	if (!shown || !size) return 0;
	shown[0] = 0;
	if (action < 0 || action >= NUMBER_OF_HALO_KEYBOARD_ACTIONS || slot < 0 || slot >= MAXIMUM_BINDINGS)
		return 0;
	bindings_read();
	if (bindings[action][slot] < 0) return 0;
	halo_input_name(bindings[action][slot], name, sizeof(name));
	halo_input_shown_name(name, shown, size);
	return shown[0] != 0;
}

static BOOL keyboard_alt_down(const struct platform_input_state *input)
{
	return input->keys[SDL_SCANCODE_LALT] || input->keys[SDL_SCANCODE_RALT];
}

static BOOL input_held(const struct platform_input_state *input, int code)
{
	BOOL wheel = SDL_GetTicks() < wheel_press_until_ms;

	if (code < 0)
		return FALSE;
	if (code & INPUT_ALT)
		return keyboard_alt_down(input) && input->keys[code & ~INPUT_ALT] != 0;
	if (code < SDL_SCANCODE_COUNT)
		return input->keys[code] != 0;
	if (code < INPUT_WHEEL)
		return !input->mouse_released && input->mouse_buttons[code - INPUT_MOUSE];
	if (code == INPUT_WHEEL)
		return wheel;
	return wheel && wheel_direction == (code == INPUT_WHEEL_UP ? 1 : -1);
}

/* A configured Alt chord takes precedence over the same key on its own. */
static BOOL binding_held(const struct platform_input_state *input, int code)
{
	int action, slot;

	if (!input_held(input, code))
		return FALSE;
	if (code < SDL_SCANCODE_COUNT && keyboard_alt_down(input))
	{
		for (action = 0; action < NUMBER_OF_HALO_KEYBOARD_ACTIONS; action++)
			for (slot = 0; slot < MAXIMUM_BINDINGS; slot++)
				if (bindings[action][slot] == (INPUT_ALT | code))
					return FALSE;
	}
	return TRUE;
}

static BOOL keyboard_action_down(const struct platform_input_state *input, int action)
{
	int slot;

	bindings_read();
	for (slot = 0; slot < MAXIMUM_BINDINGS; slot++)
		if (binding_held(input, bindings[action][slot]))
			return TRUE;
	return FALSE;
}

/* Weapon inspect from Paul Hontz, OpenH1/goath1 859a7825c5.
 * Retain the key level through UI capture to prevent a held key from
 * triggering when play resumes. No extra bit in the 32-bit action mask. */
static int inspect_pending, inspect_down;

static void weapon_inspect_input_update(int down, int gameplay)
{
	pthread_mutex_lock(&mouse_lock);
	if (!gameplay)
		inspect_pending = 0;
	else if (down && !inspect_down)
		inspect_pending = 1;
	inspect_down = down;
	pthread_mutex_unlock(&mouse_lock);
}

int halo_weapon_inspect_consume(short local)
{
	int pressed;
	if (local != 0)
		return 0;
	pthread_mutex_lock(&mouse_lock);
	pressed = inspect_pending;
	inspect_pending = 0;
	pthread_mutex_unlock(&mouse_lock);
	return pressed;
}

/* the actions whose bindings are held (the game's, and the screenshot key's
in the menus too) */
/* Additional bindings stay outside the existing Win64 32-bit mask. */
static unsigned long long title_keys;
#ifdef HALO_HALO2
extern unsigned long long halo2_test_keys;
#endif

unsigned long long halo_keyboard_title_actions(short controller_index)
{
	if (controller_index != 0)
		return 0;
#ifdef HALO_HALO2
	return title_keys | halo2_test_keys;
#else
	return title_keys;
#endif
}

int halo_keyboard_action_bound(int action)
{
	int slot;

	if (action < 0 || action >= NUMBER_OF_HALO_KEYBOARD_ACTIONS)
		return FALSE;
	bindings_read();
	for (slot = 0; slot < MAXIMUM_BINDINGS; slot++)
	{
		if (bindings[action][slot] >= 0)
			return TRUE;
	}
	return FALSE;
}

/* whether Forge is on (game.forge): its monitor's keys are read only then */
static BOOL forge_keys_wanted(void)
{
#ifdef HALO_CONSOLE_NO_FORGE
	return FALSE;
#else
	static BOOL on;
	static unsigned long read_at = (unsigned long)-1;

	if (read_at != config_changes())
	{
		read_at = config_changes();
		on = config_boolean("game.forge") != 0;
	}
	return on;
#endif
}

unsigned long halo_forge_keys(void)
{
	return forge_keys_held;
}

int halo_forge_key_shown(int key, char *shown, unsigned long size)
{
	char binding[64];
	const char *text;
	size_t length;

	if (key < 0 || key >= NUMBER_OF_HALO_FORGE_KEYS || !size)
		return 0;
	text = config_string(forge_binding_settings[key]);
	text += strspn(text, " ");
	length = strcspn(text, ",");
	while (length && text[length - 1] == ' ')
		length--;
	if (!length || length >= sizeof(binding))
	{
		shown[0] = 0;
		return 0;
	}
	memcpy(binding, text, length);
	binding[length] = 0;
	halo_input_shown_name(binding, shown, size);
	return shown[0] != 0;
}

unsigned long halo_keyboard_number_keys(void)
{
	return number_keys_held;
}

unsigned long halo_keyboard_game_menu_keys(void)
{
	return game_menu_keys_held;
}

unsigned long halo_keyboard_menu_letters(void)
{
	return menu_letters_held;
}

/* (the letters down, while the menus drive the controller with the
keyboard and no text box takes them) */
static unsigned long menu_letters(const struct platform_input_state *input)
{
	unsigned long letters = 0;
	int letter;

	if (text_typing)
		return 0;
	for (letter = 0; letter < 26; letter++)
	{
		if (input->keys[SDL_SCANCODE_A + letter])
			letters |= 1UL << letter;
	}
	return letters;
}


static void keyboard_mode_actions(const struct platform_input_state *input, BOOL camera_flying)
{
	int action, slot;
	unsigned long held;
	{
		int key;

		number_keys_held = 0;
		for (key = 0; key < 9; key++)
		{
			if (!camera_flying && input->keys[SDL_SCANCODE_1 + key])
				number_keys_held |= 1UL << key;
		}
		game_menu_keys_held = 0;
		if (!camera_flying && input->keys[SDL_SCANCODE_B])
			game_menu_keys_held |= HALO_KEYBOARD_GAME_MENU_B;
		if (!camera_flying && (input->keys[SDL_SCANCODE_ESCAPE] || input->keys[SDL_SCANCODE_BACKSPACE]))
			game_menu_keys_held |= HALO_KEYBOARD_GAME_MENU_BACK;
	}
	/* (Forge's keys: the monitor's, which only Forge reads, and only while
	Forge is on) */
	held = 0;
	if (forge_keys_wanted())
	{
		for (action = 0; action < NUMBER_OF_HALO_FORGE_KEYS; action++)
		{
			for (slot = 0; slot < MAXIMUM_BINDINGS; slot++)
			{
				if (binding_held(input, forge_bindings[action][slot]))
					held |= 1UL << action;
			}
		}
	}
	forge_keys_held = held;
}

static unsigned long keyboard_bound_actions(const struct platform_input_state *input)
{
	unsigned long held = 0;
	int action, slot;

	bindings_read();
	for (action = 0; action < NUMBER_OF_HALO_KEYBOARD_FLAGS; action++)
	{
		for (slot = 0; slot < MAXIMUM_BINDINGS; slot++)
		{
			if (binding_held(input, bindings[action][slot]))
				held |= 1UL << action;
		}
	}
	return held;
}

/* one capture per press of the screenshot key, however long it is held
(written at the next presentation: d3d8_gl.c) */
static void keyboard_screenshot(unsigned long held)
{
	static BOOL was_down;
	BOOL down = (held & (1UL << HALO_KEYBOARD_SCREENSHOT)) != 0;

	if (down && !was_down)
		platform_screenshot_request();
	was_down = down;
}

/* in the game: the actions held, and the controller's Start and Back for
the pause menu and the scoreboard */
static void keyboard_controls(unsigned long held, XINPUT_GAMEPAD *pad)
{
	if (held & (1UL << HALO_KEYBOARD_PAUSE))
		pad->wButtons |= XINPUT_GAMEPAD_START;
	if (held & (1UL << HALO_KEYBOARD_SCOREBOARD))
		pad->wButtons |= XINPUT_GAMEPAD_BACK;
	keyboard_actions_held = held;
}

/* text chat's typing (platform_chat_typing: chat_typing, above), and escape
pressed while it types (platform_chat_escape) */
static BOOL chat_escape_held, chat_escape_pressed;

void platform_chat_typing(int typing)
{
	chat_typing = typing != 0;
	chat_escape_pressed = FALSE;
}

int platform_chat_escape(void)
{
	BOOL pressed = chat_escape_pressed;

	chat_escape_pressed = FALSE;
	return pressed;
}

/* (escape, seen as the key itself rather than as a keystroke) */
static void chat_escape_update(const struct platform_input_state *input)
{
	BOOL held = input->keys[SDL_SCANCODE_ESCAPE] != 0;

	if (chat_typing && held && !chat_escape_held)
		chat_escape_pressed = TRUE;
	chat_escape_held = held;
}

unsigned long halo_keyboard_actions(short controller_index)
{
#ifdef HALO_HALO2
	if (controller_index == 0)
		return keyboard_actions_held | (unsigned long)halo2_test_keys;
#endif
	return controller_index == 0 ? keyboard_actions_held : 0;
}

int halo_push_to_talk_held(void)
{
	struct platform_input_state input;

	/* (the window losing the focus lets every key go: sdl_platform.c) */
	platform_input_read(&input, FALSE);
	return keyboard_action_down(&input, HALO_KEYBOARD_PUSH_TO_TALK) || controller_remap_talk();
}

/* A scroll of the wheel switches weapons once: it holds Y for WHEEL_PRESS_MS
once the wheel has turned a notch, and the scroll lasts until the wheel has
been still for WHEEL_SCROLL_GAP_MS. One notch often arrives as several events
over a few tens of milliseconds (high-resolution and smooth-scrolling
wheels), and one flick turns several notches; switching for each would bring
the same weapon straight back. Timed in milliseconds, not polls: polls come
once a frame, at the display's refresh rate. */
#define WHEEL_PRESS_MS 50
#define WHEEL_SCROLL_GAP_MS 200
/* how far the wheel turns before it switches: a notch. A browser's notch is
pixels, which SDL counts as a notch per 100, and some send fewer for one
(about half), so in the web build half of SDL's notch is one */
#ifdef HALO_WEB
#define WHEEL_NOTCH 0.5f
#else
#define WHEEL_NOTCH 1.0f
#endif

/* debug.test_input "bot:<seed>": a scripted player for the automated
network tests (port/linux/game/network_test.c), different for each seed:
it walks and strafes in circles, turns, fires every few seconds, jumps now
and then and throws a grenade every seven seconds; "look:<seed>" stands
still, only turning and looking up and down (where remote players aim and
whether they stand) */
static int test_input_holding_action;
static double test_input_holding_action_since;

/* the scripted player's clock: the game's time while one runs (the main
menu's too), so that it plays alike at any speed and tick for tick
(debug.fixed_step), else real time */
static double test_input_seconds(void)
{
	double seconds = network_test_game_seconds();

	return seconds >= 0.0 ? seconds : (double)SDL_GetTicks() / 1000.0;
}

/* the automated tests (port/linux/game/network_test.c): the scripted player
stands still, holding the action button (X: picking up, swapping weapons)
after a second */
void test_input_hold_action(int hold)
{
	if (hold && !test_input_holding_action)
		test_input_holding_action_since = test_input_seconds();
	test_input_holding_action = hold;
}

/* ... and the melee button (B) held, the player standing still */
static int test_input_holding_melee;

void test_input_hold_melee(int hold)
{
	test_input_holding_melee = hold;
}

/* ... and the trigger (right), the player standing still: a flag or ball
in hand is thrown down */
static int test_input_holding_fire;

void test_input_hold_fire(int hold)
{
	test_input_holding_fire = hold;
}

/* debug.test_input "menu:<buttons>": the buttons pressed one a second, from
the first poll, for testing the menus: a, b, x, y, lb, rb (white and black),
up, down, left, right, start, back, rs (the right stick's click),
key:<a key's name> (a key of the
keyboard, as SDL names it: key:C; key:W+C holds both; hold:W keeps a key
down all its second), the mouse's (move,
click, rclick, wheel, below), shot, fire (the trigger held all its second),
fireshot (fire, and a shot 600 ms in) or wait (none), separated by spaces or
commas */
static char test_input_menu[4096];
static Uint64 test_input_menu_since;

/* debug.test_input "follow:<file>": the same buttons, read from a file as
another program writes them there; each line that appears is played as a
menu: script from that moment (for a test that answers what the game shows,
such as a dance-off's steps) */
static char test_input_follow_path[256];
static long test_input_follow_offset;

static void test_input_follow_poll(void)
{
	FILE *file;
	char text[sizeof(test_input_menu)];
	size_t length;

	if (!test_input_follow_path[0] || !(file = fopen(test_input_follow_path, "rb")))
		return;
	if (!fseek(file, test_input_follow_offset, SEEK_SET) &&
		(length = fread(text, 1, sizeof(text) - 1, file)) > 0)
	{
		char *end;

		text[length] = 0;
		/* (whole lines only: the rest waits for its newline) */
		if ((end = strrchr(text, '\n')) != NULL)
		{
			*end = 0;
			test_input_follow_offset += (long)(end - text) + 1;
			for (end = text; *end; end++)
			{
				if (*end == '\n' || *end == '\r')
					*end = ' ';
			}
			snprintf(test_input_menu, sizeof(test_input_menu), "%s", text);
			test_input_menu_since = SDL_GetTicks();
		}
	}
	fclose(file);
}

/* the token of this second, held or not (NULL for none) */
static const char *test_input_menu_current(size_t *length)
{
	Uint64 step = (SDL_GetTicks() - test_input_menu_since) / 1000;
	const char *token = test_input_menu;

	for (;;)
	{
		token += strspn(token, " ,\t\r\n");
		*length = strcspn(token, " ,\t\r\n");
		if (!*length)
			return NULL;
		if (!step)
			return token;
		step--;
		token += *length;
	}
}

/* the button or key pressed now (NULL for none) */
static const char *test_input_menu_token(size_t *length)
{
	Uint64 elapsed = SDL_GetTicks() - test_input_menu_since;
	Uint64 step = elapsed / 1000;
	const char *token = test_input_menu;

	/* (pressed for the first 150 ms of its second) */
	if (!test_input_menu[0] || elapsed % 1000 >= 150)
		return NULL;
	for (;;)
	{
		token += strspn(token, " ,\t\r\n");
		*length = strcspn(token, " ,\t\r\n");
		if (!*length)
			return NULL;
		if (!step)
			return token;
		step--;
		token += *length;
	}
}

#ifndef HALO_ANDROID
BOOL halo_ui_point_to_window(short x, short y, float *window_x, float *window_y);
void halo_test_screenshot(void);

/* the mouse's tokens of debug.test_input "menu:": move:<x>:<y>,
click:<x>:<y>, rclick:<x>:<y> and wheel:<notches> (positive away from the
user), at a point of the menus' 640x480 (the middle 640 of a wide screen);
a click moves there first and clicks 300 ms later. aim:<dx>:<dy> supplies
relative mouse movement in play. shot saves the window to
debug.screenshot_directory. midshot holds the middle mouse button and
captures 600 ms into the second. */
static void test_input_menu_pointer(struct platform_input_state *input)
{
	static Uint64 step_done = (Uint64)-1;
	static Uint64 click_step = (Uint64)-1;
	static Uint64 script_since = (Uint64)-1;
	Uint64 elapsed;
	Uint64 step;
	const char *token = test_input_menu;
	size_t length;
	char text[64];
	int x = 0, y = 0, wheel = 0;
	float window_x, window_y;

	if (!test_input_menu[0])
		return;
	/* A new followed/file script starts its step numbers over. Once-only
	 * actions belong to that script, not the preceding script's last step. */
	if (script_since != test_input_menu_since)
	{
		script_since = test_input_menu_since;
		step_done = click_step = (Uint64)-1;
	}
	elapsed = SDL_GetTicks() - test_input_menu_since;
	step = elapsed / 1000;
	for (;;)
	{
		token += strspn(token, " ,\t\r\n");
		length = strcspn(token, " ,\t\r\n");
		if (!length)
			return;
		if (!step)
			break;
		step--;
		token += length;
	}
	step = elapsed / 1000;
	if (length >= sizeof(text))
		return;
	memcpy(text, token, length);
	text[length] = 0;
#ifdef HALO_CAPTURE
	/* (and capture, a player's screenshot, and clip, a clip) */
	if (!strcmp(text, "capture"))
	{
		if (step_done != step)
			capture_request_screenshot();
		step_done = step;
		return;
	}
	if (!strcmp(text, "clip"))
	{
		if (step_done != step)
			capture_request_clip();
		step_done = step;
		return;
	}
#endif
	if (!strcmp(text, "shot"))
	{
		if (step_done != step)
			halo_test_screenshot();
		step_done = step;
		return;
	}
	/* (fireshot: the trigger held all of its second, test_input_menu_gamepad,
	and the window saved 600 ms in, the weapon firing: the Light effects'
	pictures, tools/light_effects_check.py) */
	if (!strcmp(text, "fireshot"))
	{
		if (step_done != step && elapsed % 1000 >= 600)
		{
			halo_test_screenshot();
			step_done = step;
		}
		return;
	}
	/* Use the same held middle-button state as an SDL mouse. */
	if (!strcmp(text, "midshot"))
	{
		input->mouse_buttons[SDL_BUTTON_MIDDLE] = 1;
		if (step_done != step && elapsed % 1000 >= 600)
		{
			halo_test_screenshot();
			step_done = step;
		}
		return;
	}
	if (sscanf(text, "altwheel:%d", &wheel) == 1)
	{
		input->keys[SDL_SCANCODE_LALT] = 1;
		if (step_done != step)
			input->mouse_wheel += (float)wheel;
		step_done = step;
		return;
	}
	if (sscanf(text, "wheel:%d", &wheel) == 1)
	{
		if (step_done != step)
			platform_test_pointer_event(0.0f, 0.0f, 0, wheel);
		step_done = step;
		return;
	}
	if (sscanf(text, "aim:%6d:%6d", &x, &y) == 2)
	{
		if (step_done != step && !input->menus && !input->mouse_released)
		{
			input->mouse_dx += (float)x;
			input->mouse_dy += (float)y;
		}
		step_done = step;
		return;
	}
	if (sscanf(text, "move:%d:%d", &x, &y) != 2 && sscanf(text, "click:%d:%d", &x, &y) != 2 &&
		sscanf(text, "rclick:%d:%d", &x, &y) != 2)
	{
		return;
	}
	if (!halo_ui_point_to_window((short)x, (short)y, &window_x, &window_y))
		return;
	if (step_done != step)
	{
		step_done = step;
		platform_test_pointer_event(window_x, window_y, 0, 0);
		platform_log("test input: %s at window %.1f,%.1f", text, window_x, window_y);
	}
	if (text[0] != 'm' && click_step != step && elapsed % 1000 >= 300)
	{
		click_step = step;
		platform_test_pointer_event(window_x, window_y, text[0] == 'r' ? SDL_BUTTON_RIGHT : SDL_BUTTON_LEFT, 0);
	}
}
#endif

/* (a key goes in with the keyboard's, as if typed, before the keys drive
the controller; key:W+C holds both) */
static void test_input_menu_keys(struct platform_input_state *input)
{
	size_t length;
	const char *token;
	char names[64];
	char *name, *next;

	/* (hold:<keys> keeps them down all of the token's second, for a walk or
	a climb a test drives; key:<keys> taps them) */
	token = test_input_menu_current(&length);
	if (token && length > 5 && length - 5 < sizeof(names) && !strncmp(token, "hold:", 5))
	{
		memcpy(names, token + 5, length - 5);
		names[length - 5] = 0;
	}
	else
	{
		token = test_input_menu_token(&length);
		if (!token || length <= 4 || length - 4 >= sizeof(names) || strncmp(token, "key:", 4))
			return;
		memcpy(names, token + 4, length - 4);
		names[length - 4] = 0;
	}
	for (name = names; name; name = next)
	{
		SDL_Scancode scancode;

		next = strchr(name, '+');
		if (next)
			*next++ = 0;
		/* Use compact names for modifiers in whitespace-separated scripts. */
		if (!strcmp(name, "LAlt"))
			scancode = SDL_SCANCODE_LALT;
		else if (!strcmp(name, "LShift"))
			scancode = SDL_SCANCODE_LSHIFT;
		else
			scancode = SDL_GetScancodeFromName(name);
		if (scancode != SDL_SCANCODE_UNKNOWN)
			input->keys[scancode] = 1;
	}
}

static void test_input_menu_gamepad(XINPUT_GAMEPAD *pad)
{
	static const struct
	{
		const char *name;
		int analog;
		WORD digital;
	} buttons[] =
	{
		{ "a", XINPUT_GAMEPAD_A, 0 },
		{ "b", XINPUT_GAMEPAD_B, 0 },
		{ "x", XINPUT_GAMEPAD_X, 0 },
		{ "y", XINPUT_GAMEPAD_Y, 0 },
		{ "lb", XINPUT_GAMEPAD_WHITE, 0 },
		{ "rb", XINPUT_GAMEPAD_BLACK, 0 },
		{ "up", -1, XINPUT_GAMEPAD_DPAD_UP },
		{ "down", -1, XINPUT_GAMEPAD_DPAD_DOWN },
		{ "left", -1, XINPUT_GAMEPAD_DPAD_LEFT },
		{ "right", -1, XINPUT_GAMEPAD_DPAD_RIGHT },
		{ "start", -1, XINPUT_GAMEPAD_START },
		{ "back", -1, XINPUT_GAMEPAD_BACK },
	};
	size_t length;
	const char *token = test_input_menu_current(&length);
	unsigned int index;

	/* (fire and fireshot: the trigger held all of the second) */
	if (token && ((length == 4 && !strncmp(token, "fire", 4)) || (length == 8 && !strncmp(token, "fireshot", 8))))
	{
		pad->bAnalogButtons[XINPUT_GAMEPAD_RIGHT_TRIGGER] = 255;
		return;
	}
	token = test_input_menu_token(&length);
	if (!token)
		return;
	for (index = 0; index < sizeof(buttons) / sizeof(buttons[0]); index++)
	{
		if (strlen(buttons[index].name) == length && !strncmp(token, buttons[index].name, length))
		{
			if (buttons[index].analog >= 0)
				pad->bAnalogButtons[buttons[index].analog] = 255;
			else
				pad->wButtons |= buttons[index].digital;
			return;
		}
	}
}

/* the automated tests (port/linux/game/network_test.c): the controller's
buttons (halo_chat_pad_button bits) held for the reads to come, as a player
types on the text chat's on-screen keyboard; the scripted player does
nothing else while that keyboard is up */
static unsigned long test_input_pressed;

void test_input_press(unsigned long buttons)
{
	test_input_pressed = buttons;
}

#if !defined(HALO_ANDROID) && !defined(HALO_CONSOLE_NO_TEST_GAMEPADS)
/* debug.test_gamepads: that many virtual gamepads (SDL's), attached at the
first poll, for tests of more than one controller (split screen). The menu
script's pad<n>:<button> (pad2:a) presses a button of virtual gamepad n (from
1) through SDL, as a real one would, for its 150 ms: a, b, x, y, lb, rb, up,
down, left, right, start, back, a stick pushed all the way (ls_up, rs_left
and so on) or a trigger pulled (lt, rt); pad<n>:unplug and pad<n>:plug take
it out and put it back (as a new controller, as SDL sees a real one) */
static int test_virtual_pad_count;
static SDL_JoystickID test_virtual_pads[PORT_COUNT];

static void test_virtual_pad_plug(int index)
{
	static char names[PORT_COUNT][32];
	SDL_VirtualJoystickDesc desc;

	SDL_INIT_INTERFACE(&desc);
	snprintf(names[index], sizeof(names[index]), "Test Gamepad %d", index + 1);
	desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
	desc.naxes = SDL_GAMEPAD_AXIS_COUNT;
	desc.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
	desc.name = names[index];
	test_virtual_pads[index] = SDL_AttachVirtualJoystick(&desc);
	if (!test_virtual_pads[index])
	{
		platform_log("test gamepads: %s", SDL_GetError());
		return;
	}
	/* (opened now, not at its event: this poll already sees it) */
	SDL_OpenGamepad(test_virtual_pads[index]);
	platform_log("test gamepads: %d plugged in", index + 1);
}

static void test_virtual_pads_attach(void)
{
	static int attached;
	int count, index;

	if (attached)
		return;
	attached = 1;
	count = config_integer("debug.test_gamepads");
	if (count > PORT_COUNT)
		count = PORT_COUNT;
	/* (a test's window need not have the focus) */
	if (count > 0)
		SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
	for (index = 0; index < count; index++)
		test_virtual_pad_plug(index);
	test_virtual_pad_count = count > 0 ? count : 0;
}

/* the menu script's pad<n>:<button> now pressed on its virtual pad, every
other button of the virtual pads let go */
static void test_virtual_pads_update(void)
{
	static const struct
	{
		const char *name;
		SDL_GamepadButton button;
	} buttons[] =
	{
		{ "a", SDL_GAMEPAD_BUTTON_SOUTH },
		{ "b", SDL_GAMEPAD_BUTTON_EAST },
		{ "x", SDL_GAMEPAD_BUTTON_WEST },
		{ "y", SDL_GAMEPAD_BUTTON_NORTH },
		{ "lb", SDL_GAMEPAD_BUTTON_LEFT_SHOULDER },
		{ "rb", SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER },
		{ "up", SDL_GAMEPAD_BUTTON_DPAD_UP },
		{ "down", SDL_GAMEPAD_BUTTON_DPAD_DOWN },
		{ "left", SDL_GAMEPAD_BUTTON_DPAD_LEFT },
		{ "right", SDL_GAMEPAD_BUTTON_DPAD_RIGHT },
		{ "start", SDL_GAMEPAD_BUTTON_START },
		{ "back", SDL_GAMEPAD_BUTTON_BACK },
	};
	static const struct
	{
		const char *name;
		SDL_GamepadAxis axis;
		Sint16 value;
	} sticks[] =
	{
		{ "ls_up", SDL_GAMEPAD_AXIS_LEFTY, -32767 },
		{ "ls_down", SDL_GAMEPAD_AXIS_LEFTY, 32767 },
		{ "ls_left", SDL_GAMEPAD_AXIS_LEFTX, -32767 },
		{ "ls_right", SDL_GAMEPAD_AXIS_LEFTX, 32767 },
		{ "rs_up", SDL_GAMEPAD_AXIS_RIGHTY, -32767 },
		{ "rs_down", SDL_GAMEPAD_AXIS_RIGHTY, 32767 },
		{ "rs_left", SDL_GAMEPAD_AXIS_RIGHTX, -32767 },
		{ "rs_right", SDL_GAMEPAD_AXIS_RIGHTX, 32767 },
		{ "rt", SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 32767 },
		{ "lt", SDL_GAMEPAD_AXIS_LEFT_TRIGGER, 32767 },
	};
	size_t length = 0;
	const char *token;
	const char *action = "";
	size_t action_length = 0;
	int pad = 0, index;
	BOOL pressed[SDL_GAMEPAD_BUTTON_COUNT] = { 0 };
	int stick = -1;

	test_virtual_pads_attach();
	if (!test_virtual_pad_count)
		return;
	token = test_input_menu_token(&length);
	if (token && length > 5 && !strncmp(token, "pad", 3) && token[3] >= '1' &&
		token[3] < '1' + test_virtual_pad_count && token[4] == ':')
	{
		pad = token[3] - '0';
		action = token + 5;
		action_length = length - 5;
		/* Native combinations, such as Flashlight + Use, share this existing
		 * virtual pad. A malformed combination presses no buttons. */
		{
			size_t offset = 0;
			do
			{
				size_t part = 0;
				BOOL found = FALSE;
				while (offset + part < action_length && action[offset + part] != '+') part++;
				for (index = 0; index < (int)(sizeof(buttons) / sizeof(buttons[0])); index++)
					if (strlen(buttons[index].name) == part && !strncmp(action + offset, buttons[index].name, part))
					{
						pressed[buttons[index].button] = TRUE;
						found = TRUE;
					}
				if (!found) { memset(pressed, 0, sizeof(pressed)); break; }
				offset += part + 1;
			} while (offset <= action_length);
		}
		for (index = 0; index < (int)(sizeof(sticks) / sizeof(sticks[0])); index++)
		{
			if (strlen(sticks[index].name) == action_length && !strncmp(action, sticks[index].name, action_length))
				stick = index;
		}
		if (action_length == 6 && !strncmp(action, "unplug", 6) && test_virtual_pads[pad - 1])
		{
			SDL_DetachVirtualJoystick(test_virtual_pads[pad - 1]);
			test_virtual_pads[pad - 1] = 0;
			platform_log("test gamepads: %d unplugged", pad);
		}
		else if (action_length == 4 && !strncmp(action, "plug", 4) && !test_virtual_pads[pad - 1])
			test_virtual_pad_plug(pad - 1);
	}
	for (index = 0; index < test_virtual_pad_count; index++)
	{
		SDL_Joystick *joystick = test_virtual_pads[index] ? SDL_GetJoystickFromID(test_virtual_pads[index]) : NULL;
		int button;

		if (!joystick)
			continue;
		for (button = 0; button < SDL_GAMEPAD_BUTTON_COUNT; button++)
		{
			SDL_SetJoystickVirtualButton(joystick, button,
				index + 1 == pad && pressed[button]);
		}
		for (button = 0; button < SDL_GAMEPAD_AXIS_COUNT; button++)
		{
			SDL_SetJoystickVirtualAxis(joystick, button,
				index + 1 == pad && stick >= 0 && (int)sticks[stick].axis == button ? sticks[stick].value :
				(button == SDL_GAMEPAD_AXIS_LEFT_TRIGGER || button == SDL_GAMEPAD_AXIS_RIGHT_TRIGGER ? -32768 : 0));
		}
	}
	/* (in force for this poll's read) */
	SDL_UpdateJoysticks();
}
#endif

static void test_input_gamepad(XINPUT_GAMEPAD *pad)
{
	static const WORD digital[] =
	{
		XINPUT_GAMEPAD_DPAD_UP, XINPUT_GAMEPAD_DPAD_DOWN, XINPUT_GAMEPAD_DPAD_LEFT, XINPUT_GAMEPAD_DPAD_RIGHT,
	};
	static const int analog[] = { XINPUT_GAMEPAD_A, XINPUT_GAMEPAD_B, XINPUT_GAMEPAD_X, XINPUT_GAMEPAD_Y };
	static int checked;
	static int seed = -1;
	static int looking;
	double t;
	int index;

	for (index = 0; index < 4; index++)
	{
		if (test_input_pressed & (1UL << (HALO_CHAT_PAD_UP + index)))
			pad->wButtons |= digital[index];
		if (test_input_pressed & (1UL << (HALO_CHAT_PAD_A + index)))
			pad->bAnalogButtons[analog[index]] = 255;
	}
	if (test_input_pressed & (1UL << HALO_CHAT_PAD_START))
		pad->wButtons |= XINPUT_GAMEPAD_START;
	if (test_input_pressed & (1UL << HALO_CHAT_PAD_STICK_UP))
		pad->sThumbLY = 32000;
	if (test_input_pressed & (1UL << HALO_CHAT_PAD_STICK_DOWN))
		pad->sThumbLY = -32000;
	if (test_input_pressed & (1UL << HALO_CHAT_PAD_STICK_LEFT))
		pad->sThumbLX = -32000;
	if (test_input_pressed & (1UL << HALO_CHAT_PAD_STICK_RIGHT))
		pad->sThumbLX = 32000;
	if (network_chat_keyboard_open() && network_chat_controller() == 0)
		return;

	if (!checked)
	{
		const char *setting = config_string("debug.test_input");

		checked = 1;
		if (!strncmp(setting, "menu:", 5))
		{
			snprintf(test_input_menu, sizeof(test_input_menu), "%s", setting + 5);
			test_input_menu_since = SDL_GetTicks();
		}
		else if (!strncmp(setting, "follow:", 7))
			snprintf(test_input_follow_path, sizeof(test_input_follow_path), "%s", setting + 7);
		else if (!strncmp(setting, "bot:", 4))
			seed = atoi(setting + 4);
		else if (!strcmp(setting, "bot"))
			seed = 0;
		else if (!strncmp(setting, "look:", 5))
		{
			seed = atoi(setting + 5);
			looking = 1;
		}
	}
	test_input_follow_poll();
	/* (HALO_TEST_INPUT_FILE: a file whose text, when it appears, is a new
	"menu:" script from now, for tests that wait on the game between steps;
	the file is emptied once read) */
	{
		static const char *file_name;
		static Uint64 file_checked;
		static int file_known;

		if (!file_known)
		{
			file_name = getenv("HALO_TEST_INPUT_FILE");
			file_known = 1;
		}
		if (file_name && *file_name && SDL_GetTicks() - file_checked >= 250)
		{
			FILE *file = fopen(file_name, "rb");

			file_checked = SDL_GetTicks();
			if (file)
			{
				char text[sizeof(test_input_menu)];
				size_t length = fread(text, 1, sizeof(text) - 1, file);

				fclose(file);
				text[length] = 0;
				if (length)
				{
					snprintf(test_input_menu, sizeof(test_input_menu), "%s", text);
					test_input_menu_since = SDL_GetTicks();
					file = fopen(file_name, "wb");
					if (file)
						fclose(file);
				}
			}
		}
	}
	if (test_input_menu[0])
	{
		test_input_menu_gamepad(pad);
		return;
	}
	if (test_input_holding_melee)
	{
		pad->bAnalogButtons[XINPUT_GAMEPAD_B] = 255;
		return;
	}
	if (test_input_holding_fire)
	{
		pad->bAnalogButtons[XINPUT_GAMEPAD_RIGHT_TRIGGER] = 255;
		return;
	}
	if (seed < 0)
		return;
	if (test_input_holding_action)
	{
		/* (standing still, the button held from a second on) */
		if (test_input_seconds() - test_input_holding_action_since >= 1.0)
			pad->bAnalogButtons[XINPUT_GAMEPAD_X] = 255;
		return;
	}
	/* ChupathingyCE: random test movement must not activate menu rows
	   while waiting to join. Explicit scripted input above still works. */
	{
		extern unsigned char main_menu_is_active(void);
		if (main_menu_is_active())
			return;
	}
	t = test_input_seconds() + seed * 1.7;
	if (looking)
	{
		pad->sThumbRX = (SHORT)(sin(t * 0.5) * 14000.0);
		pad->sThumbRY = (SHORT)(sin(t * 0.3) * 32000.0);
		return;
	}
	pad->sThumbLY = (SHORT)(sin(t * 0.9) * 32000.0);
	pad->sThumbLX = (SHORT)(cos(t * 0.6 + seed) * 20000.0);
	pad->sThumbRX = (SHORT)(sin(t * 0.4) * 14000.0);
	if (fmod(t, 3.0) < 0.3)
		pad->bAnalogButtons[XINPUT_GAMEPAD_RIGHT_TRIGGER] = 255;
	if (fmod(t, 5.0) < 0.1)
		pad->bAnalogButtons[XINPUT_GAMEPAD_A] = 255;
	if (fmod(t, 7.0) < 0.2)
		pad->bAnalogButtons[XINPUT_GAMEPAD_LEFT_TRIGGER] = 255;
}

#if defined(HALO_GAME_BROWSER) && !defined(HALO_WEB)
/* Match the existing camera spinners. Keep held-key repeats independent
 * of frame rate, and only persist changed settings when Alt is released. */
static BOOL third_person_framing(struct platform_input_state *input, BOOL available)
{
	static const char *const settings[] = {
		"display.third_person_distance", "display.third_person_horizontal", "display.third_person_vertical"
	};
	static unsigned int changed;
	static float notches;
	static int previous[2];
	static Uint64 repeat[2];
	int steps[3], axis;
	Uint64 now = SDL_GetTicks();
	char text[32];

	if (!available || !keyboard_alt_down(input) || !director_third_person_adjustable())
	{
		for (axis = 0; axis < 3; axis++)
			if (changed & (1u << axis))
			{
				snprintf(text, sizeof(text), "%.3f", config_real(settings[axis]));
				config_write(settings[axis], text);
			}
		changed = 0;
		previous[0] = previous[1] = 0;
		notches = 0;
		return FALSE;
	}

	notches += input->mouse_wheel;
	steps[0] = -(int)notches;
	notches += steps[0];
	input->mouse_wheel = 0;
	steps[1] = !!input->keys[SDL_SCANCODE_RIGHT] - !!input->keys[SDL_SCANCODE_LEFT];
	steps[2] = !!input->keys[SDL_SCANCODE_UP] - !!input->keys[SDL_SCANCODE_DOWN];
	input->keys[SDL_SCANCODE_RIGHT] = input->keys[SDL_SCANCODE_LEFT] = 0;
	input->keys[SDL_SCANCODE_UP] = input->keys[SDL_SCANCODE_DOWN] = 0;

	for (axis = 0; axis < 3; axis++)
	{
		int direction = steps[axis] > 0 ? 1 : -1;
		int value, before;
		if (axis)
		{
			int i = axis - 1;
			if (previous[i] != steps[axis])
			{
				previous[i] = steps[axis];
				repeat[i] = now + 250;
			}
			else if (now < repeat[i])
				continue;
			else
				repeat[i] = now + 75;
		}
		if (!steps[axis])
			continue;
		before = value = (int)round(config_real(settings[axis]) * 1000.0);
		if (!axis)
		{
			/* Distance ticks widen past 1.5 and 2.5, with a final 4.2 stop. */
			while (steps[0])
			{
				int upper = value + (direction > 0);
				int step = upper <= 1500 ? 50 : upper <= 2500 ? 100 : 250;
				if ((direction < 0 && value <= 450) || (direction > 0 && value >= 4200))
					break;
				value = direction > 0 ? (value / step + 1) * step : (value - 1) / step * step;
				if (value > 4200) value = 4200;
				if (value < 450) value = 450;
				steps[0] -= direction;
			}
		}
		else
		{
			int low = axis == 1 ? -900 : -500, high = axis == 1 ? 900 : 1000;
			value += direction * (axis == 1 ? 75 : 50);
			if (value < low) value = low;
			if (value > high) value = high;
		}
		if (value != before)
		{
			snprintf(text, sizeof(text), "%.3f", value / 1000.0);
			if (config_set(settings[axis], text))
				changed |= 1u << axis;
		}
	}
	return TRUE;
}
#endif

static void wheel_update(BOOL camera_owns_wheel)
{
	Uint64 now = SDL_GetTicks();

	pthread_mutex_lock(&mouse_lock);
	if (camera_owns_wheel)
	{
		mouse_wheel_accumulated = 0.0f;
		wheel_scrolling = FALSE;
		wheel_press_until_ms = 0;
		pthread_mutex_unlock(&mouse_lock);
		return;
	}
	/* (a chat line typed: the wheel scrolls its lines, network_chat.c) */
	if (network_chat_typing())
	{
		while (mouse_wheel_accumulated >= WHEEL_NOTCH)
		{
			chat_wheel_steps++;
			mouse_wheel_accumulated -= WHEEL_NOTCH;
		}
		while (mouse_wheel_accumulated <= -WHEEL_NOTCH)
		{
			chat_wheel_steps--;
			mouse_wheel_accumulated += WHEEL_NOTCH;
		}
		wheel_scrolling = FALSE;
		pthread_mutex_unlock(&mouse_lock);
		return;
	}
	if (!wheel_scrolling)
	{
		if (fabsf(mouse_wheel_accumulated) >= WHEEL_NOTCH)
		{
			wheel_scrolling = TRUE;
			wheel_direction = mouse_wheel_accumulated > 0.0f ? 1 : -1;
			wheel_press_until_ms = now + WHEEL_PRESS_MS;
		}
	}
	else if (now >= wheel_press_until_ms && now - wheel_moved_ms >= WHEEL_SCROLL_GAP_MS)
	{
		wheel_scrolling = FALSE;
		mouse_wheel_accumulated = 0.0f;
	}
	pthread_mutex_unlock(&mouse_lock);
}

/* ---------- gamepad ports (tools/test_split_screen_input.py compiles this
part on its own, from here to the next part) */

/* the gamepads' ports (their SDL ids, 0 for none): while two or more people
play here (pc_menu_split_players), a controller keeps its port when another
is plugged in or out, so that no player takes over another's view, and the
port of one unplugged is kept for the next controller plugged in; else the
ports follow the order the controllers were connected in */
static SDL_JoystickID port_gamepad_ids[PORT_COUNT];
/* the ports kept for controllers unplugged while people play */
static BOOL port_gamepad_kept[PORT_COUNT];

/* the gamepad made player 1's (platform_gamepad_make_first; 0 none), or the
keyboard: the first port's while one person plays, kept once others join.
Asked for, it waits for the gamepads to be at rest (sdl_gamepads): a
button held as a gamepad changes port is pressed again on the new one */
static SDL_JoystickID first_gamepad_id;
static BOOL first_keyboard;
static BOOL first_asked;
static SDL_JoystickID first_asked_id;
static BOOL first_asked_keyboard;

/* the controller of the port made player 1's (-1: the keyboard and mouse,
no gamepad on the first port then): whoever led the way to adding players
(lobby_screen.c's ADD PLAYERS) is player 1 and the top-left quarter,
whichever controller was connected first */
void platform_gamepad_make_first(int port)
{
	if (port < 0)
	{
		first_asked_keyboard = TRUE;
		first_asked_id = 0;
		first_asked = TRUE;
	}
	else if (port < PORT_COUNT && port_gamepad_ids[port])
	{
		first_asked_keyboard = FALSE;
		first_asked_id = port_gamepad_ids[port];
		first_asked = TRUE;
	}
}

/* the ports in connection order again, as before ADD PLAYERS (its preview
backed out of, or the game it joined over): waits for the gamepads to be
at rest, as platform_gamepad_make_first does */
void platform_gamepad_first_reset(void)
{
	if (!first_gamepad_id && !first_keyboard && !first_asked)
		return;
	first_asked_keyboard = FALSE;
	first_asked_id = 0;
	first_asked = TRUE;
}

/* each listed gamepad's port (port_of; -1 for none), the gamepads listed in
connection order; returns the number of ports in use: one past the last with
a gamepad, or kept for one */
static int gamepad_ports_assign(const SDL_JoystickID *listed, int count, BOOL keep, int *port_of)
{
	BOOL taken[PORT_COUNT] = { FALSE };
	int index, port, ports = 0;

	for (index = 0; index < count; index++)
		port_of[index] = -1;
	if (!keep)
	{
		/* (one person: the ports in connection order, none kept, but for
		the gamepad made first, on the first port, or none there when the
		keyboard was) */
		int order[PORT_COUNT];
		int ordered = 0, start = first_keyboard ? 1 : 0;

		for (index = 0; index < count && index < PORT_COUNT; index++)
		{
			if (first_gamepad_id && listed[index] == first_gamepad_id)
				order[ordered++] = index;
		}
		for (index = 0; index < count && index < PORT_COUNT; index++)
		{
			if (!first_gamepad_id || listed[index] != first_gamepad_id)
				order[ordered++] = index;
		}
		for (port = 0; port < PORT_COUNT; port++)
		{
			port_gamepad_ids[port] = 0;
			port_gamepad_kept[port] = FALSE;
		}
		for (index = 0; index < ordered && index + start < PORT_COUNT; index++)
		{
			port_gamepad_ids[index + start] = listed[order[index]];
			port_of[order[index]] = index + start;
			ports = index + start + 1;
		}
		return ports;
	}
	/* the controllers still connected keep their ports; an unplugged one's
	port is kept for the next */
	for (port = 0; port < PORT_COUNT; port++)
	{
		if (!port_gamepad_ids[port])
			continue;
		for (index = 0; index < count && !taken[port]; index++)
		{
			if (port_of[index] < 0 && listed[index] == port_gamepad_ids[port])
			{
				port_of[index] = port;
				taken[port] = TRUE;
			}
		}
		if (!taken[port])
		{
			port_gamepad_ids[port] = 0;
			port_gamepad_kept[port] = TRUE;
		}
	}
	/* a controller plugged in takes a kept port first, then a free one */
	for (index = 0; index < count; index++)
	{
		int free_port = -1;

		if (port_of[index] >= 0)
			continue;
		for (port = 0; port < PORT_COUNT && free_port < 0; port++)
		{
			if (!taken[port] && port_gamepad_kept[port])
				free_port = port;
		}
		for (port = 0; port < PORT_COUNT && free_port < 0; port++)
		{
			if (!taken[port])
				free_port = port;
		}
		if (free_port < 0)
			break;
		port_gamepad_ids[free_port] = listed[index];
		port_gamepad_kept[free_port] = FALSE;
		port_of[index] = free_port;
		taken[free_port] = TRUE;
	}
	for (port = 0; port < PORT_COUNT; port++)
	{
		if (taken[port] || port_gamepad_kept[port])
			ports = port + 1;
	}
	return ports;
}

/* the ports 1-3 whose gamepads also drive port 0 (gamepad_shares_first_port) */
static BOOL port_gamepad_shared[PORT_COUNT];

/* whether the gamepad on a port from 1 also drives port 0 now: while one
person plays the game (sharing: no menu up, nobody else playing here), any
gamepad drives their player, as any gamepad drives their menus (ui_widget.c,
widget_takes_any_controller). Windows can list another device as a gamepad
before the one in hand (a receiver's, a driver's virtual pad), and port 0
had only the first. A gamepad joins at rest: a button held as a menu closes
is not pressed again in the game */
static BOOL gamepad_shares_first_port(int port, BOOL sharing, BOOL present, BOOL idle)
{
	if (port <= 0 || port >= PORT_COUNT)
		return FALSE;
	if (!sharing || !present)
		port_gamepad_shared[port] = FALSE;
	else if (idle)
		port_gamepad_shared[port] = TRUE;
	return port_gamepad_shared[port];
}

/* ---------- SDL gamepads */

static BOOL gamepad_idle(SDL_Gamepad *gamepad);

/* more gamepads listed than there are ports (a receiver's or a driver's
virtual pads, Steam Input's, some keyboards, listed before the one in
hand): the ones that had a button pressed, which a device nobody holds
never has, while they stay connected */
enum
{
	MAXIMUM_LISTED_GAMEPADS = 32,
};
static SDL_JoystickID used_gamepad_ids[MAXIMUM_LISTED_GAMEPADS];

static BOOL gamepad_used(SDL_JoystickID id)
{
	int index;

	for (index = 0; index < MAXIMUM_LISTED_GAMEPADS; index++)
	{
		if (id && used_gamepad_ids[index] == id)
			return TRUE;
	}
	return FALSE;
}

/* the used gamepads kept in step with the ones listed: pressed[index] for
one with a button down now; one no longer listed is forgotten */
static void gamepads_used_update(const SDL_JoystickID *listed, const BOOL *pressed, int count)
{
	int index, slot;

	for (slot = 0; slot < MAXIMUM_LISTED_GAMEPADS; slot++)
	{
		for (index = 0; index < count && listed[index] != used_gamepad_ids[slot]; index++)
			;
		if (index >= count)
			used_gamepad_ids[slot] = 0;
	}
	for (index = 0; index < count; index++)
	{
		if (!pressed[index] || gamepad_used(listed[index]))
			continue;
		for (slot = 0; slot < MAXIMUM_LISTED_GAMEPADS && used_gamepad_ids[slot]; slot++)
			;
		if (slot < MAXIMUM_LISTED_GAMEPADS)
			used_gamepad_ids[slot] = listed[index];
	}
}

/* which of the listed gamepads are given to the ports (chosen: their places
in the list, in the list's order; returns how many, PORT_COUNT at most).
All of them when they fit. With more than fit: while people play here
(keep), first the ones that hold a port, so that nobody loses theirs to a
device listed before it; then player 1's own, then the ones used, each in
the list's order; then, while one person plays, the rest (while people play
here a port left free waits for a gamepad someone presses a button on, not
for a device nobody holds) */
static int gamepads_choose(const SDL_JoystickID *listed, int count, BOOL keep, int *chosen)
{
	BOOL picked[MAXIMUM_LISTED_GAMEPADS] = { FALSE };
	int index, pass, port, found = 0, total = 0;

	if (count > MAXIMUM_LISTED_GAMEPADS)
		count = MAXIMUM_LISTED_GAMEPADS;
	if (count <= PORT_COUNT)
	{
		for (index = 0; index < count; index++)
			chosen[index] = index;
		return count;
	}
	for (pass = 0; pass < (keep ? 3 : 4) && found < PORT_COUNT; pass++)
	{
		for (index = 0; index < count && found < PORT_COUNT; index++)
		{
			BOOL wanted = FALSE;

			if (picked[index])
				continue;
			switch (pass)
			{
			case 0:
				for (port = 0; keep && port < PORT_COUNT && !wanted; port++)
					wanted = port_gamepad_ids[port] == listed[index];
				break;
			case 1:
				wanted = first_gamepad_id && listed[index] == first_gamepad_id;
				break;
			case 2:
				wanted = gamepad_used(listed[index]);
				break;
			default:
				wanted = TRUE;
				break;
			}
			if (wanted)
			{
				picked[index] = TRUE;
				found++;
			}
		}
	}
	for (index = 0; index < count; index++)
	{
		if (picked[index])
			chosen[total++] = index;
	}
	return total;
}

static BOOL gamepad_any_button_down(SDL_Gamepad *gamepad)
{
	int index;

	for (index = 0; index < SDL_GAMEPAD_BUTTON_COUNT; index++)
	{
		if (SDL_GetGamepadButton(gamepad, (SDL_GamepadButton)index))
			return TRUE;
	}
	return FALSE;
}

/* the SDL gamepads by port (NULL for a port with none: gamepad_ports_assign);
returns the number of ports in use */
/* a determinism run (debug.determinism, determinism_check.c): its player is
the scripted one (debug.test_input) or the recording's, so no real device -
a key, the mouse, a controller that isn't a test's virtual one - is read:
one pressed while the map loaded was taken into the recording's first tick */
static int real_devices_ignored(void)
{
	static int known, ignored;

	if (!known)
	{
		const char *setting = config_string("debug.determinism");

		known = 1;
		/* Only a manual campaign capture takes live input. */
		if (setting && !strncmp(setting, "record:", 7) && config_boolean("debug.campaign_checkpoint"))
			return 0;
		ignored = setting && setting[0];
	}
	return ignored;
}

static int sdl_gamepads(SDL_Gamepad *gamepads[PORT_COUNT])
{
	SDL_JoystickID *ids;
	SDL_JoystickID all_ids[MAXIMUM_LISTED_GAMEPADS];
	SDL_Gamepad *all[MAXIMUM_LISTED_GAMEPADS];
	SDL_JoystickID listed_ids[PORT_COUNT];
	SDL_Gamepad *listed[PORT_COUNT];
	int chosen[PORT_COUNT];
	int port_of[PORT_COUNT];
	int count = 0, index, found = 0, ports, every = 0;

	memset(gamepads, 0, sizeof(SDL_Gamepad *) * PORT_COUNT);
	ids = SDL_GetGamepads(&count);
#if defined(HALO_ANDROID) && !defined(HALO_BROWSER)
	{
		/* Android can list input devices with a few gamepad buttons (the
		emulator's keyboard, some phones' key devices) as generic gamepads:
		recognised controllers take the first ports */
		int pass;

		for (pass = 0; pass < 2 && ids; pass++)
		{
			for (index = 0; index < count && every < MAXIMUM_LISTED_GAMEPADS; index++)
			{
				SDL_Gamepad *gamepad = SDL_GetGamepadFromID(ids[index]);
				SDL_GamepadType type;
				BOOL recognised;

				if (!gamepad)
					continue;
				type = SDL_GetGamepadType(gamepad);
				recognised = type != SDL_GAMEPAD_TYPE_UNKNOWN && type != SDL_GAMEPAD_TYPE_STANDARD;
				if (recognised == (pass == 0))
				{
					all_ids[every] = ids[index];
					all[every++] = gamepad;
				}
			}
		}
	}
#else
	for (index = 0; ids && index < count && every < MAXIMUM_LISTED_GAMEPADS; index++)
	{
		SDL_Gamepad *gamepad = SDL_GetGamepadFromID(ids[index]);

		if (gamepad && !(real_devices_ignored() && !SDL_IsJoystickVirtual(ids[index])))
		{
			all_ids[every] = ids[index];
			all[every++] = gamepad;
		}
	}
#endif
	/* (every one listed is looked at, not the first four: with more than
	fit, the ones in use get the ports: gamepads_choose) */
	if (every > PORT_COUNT)
	{
		BOOL pressed[MAXIMUM_LISTED_GAMEPADS];

		for (index = 0; index < every; index++)
			pressed[index] = gamepad_any_button_down(all[index]);
		gamepads_used_update(all_ids, pressed, every);
	}
	found = gamepads_choose(all_ids, every, pc_menu_split_players() != 0, chosen);
	for (index = 0; index < found; index++)
	{
		listed_ids[index] = all_ids[chosen[index]];
		listed[index] = all[chosen[index]];
	}
	SDL_free(ids);
	/* (player 1's gamepad, asked for, once every gamepad is at rest) */
	if (first_asked)
	{
		BOOL idle = TRUE;

		for (index = 0; index < found && idle; index++)
			idle = gamepad_idle(listed[index]);
		if (idle)
		{
			first_gamepad_id = first_asked_id;
			first_keyboard = first_asked_keyboard;
			first_asked = FALSE;
			platform_log("gamepads: player 1 is %s now", first_keyboard ? "the keyboard and mouse" :
				first_gamepad_id ? "the gamepad that led the way" : "port 1's, in connection order");
		}
	}
	ports = gamepad_ports_assign(listed_ids, found, pc_menu_split_players() != 0, port_of);
	for (index = 0; index < found; index++)
	{
		if (port_of[index] >= 0)
			gamepads[port_of[index]] = listed[index];
	}
	return ports;
}
/* the gamepad last used (its SDL id; 0 none yet), which the Controls screen
names first (Android has no SDL_GetGamepadID: the first) */
#ifndef HALO_ANDROID
static SDL_JoystickID last_used_gamepad;
#endif

int platform_gamepad_count(void)
{
	SDL_Gamepad *gamepads[PORT_COUNT];
	int ports = sdl_gamepads(gamepads), port, count = 0;

	for (port = 0; port < ports; port++)
	{
		if (gamepads[port])
			count++;
	}
	return count;
}

/* a gamepad's name (as it names itself, else its kind's) and its kind
(controller_layout.h's CONTROLLER_KIND_*): index -1 is the one last used,
else the first; -1 if there is none */
int platform_gamepad_describe(int index, char *name, size_t size)
{
	SDL_Gamepad *gamepads[PORT_COUNT];
	SDL_Gamepad *gamepad = NULL;
	int ports = sdl_gamepads(gamepads), count = 0, type, kind, each;
	const char *own;

	if (size)
		name[0] = 0;
	/* (the connected ones in port order, none between) */
	for (each = 0; each < ports; each++)
	{
		if (gamepads[each])
			gamepads[count++] = gamepads[each];
	}
	if (index < 0)
	{
#ifndef HALO_ANDROID
		for (each = 0; each < count && !gamepad; each++)
		{
			if (last_used_gamepad && SDL_GetGamepadID(gamepads[each]) == last_used_gamepad)
				gamepad = gamepads[each];
		}
#else
		(void)each;
#endif
		index = 0;
	}
	if (!gamepad && index < count)
		gamepad = gamepads[index];
	if (!gamepad)
		return -1;
	switch (SDL_GetGamepadType(gamepad))
	{
	case SDL_GAMEPAD_TYPE_XBOX360: type = 1; break;
	case SDL_GAMEPAD_TYPE_XBOXONE: type = 2; break;
	case SDL_GAMEPAD_TYPE_PS3: type = 3; break;
	case SDL_GAMEPAD_TYPE_PS4: type = 4; break;
	case SDL_GAMEPAD_TYPE_PS5: type = 5; break;
	case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_PRO:
	case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_LEFT:
	case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT:
	case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_PAIR: type = 6; break;
	default: type = 0; break;
	}
#ifdef HALO_ANDROID
	/* (the guest reaches SDL only through host_imports.list, which has no
	SDL_GetGamepadName or SDL_GetGamepadID: the kind's name, the first pad) */
	own = NULL;
#else
	own = SDL_GetGamepadName(gamepad);
#endif
	kind = controller_layout_kind(type, own);
	if (size)
		snprintf(name, size, "%s", own && *own ? own : controller_layout_kind_title(kind));
	return kind;
}

/* whether one gamepad is port 1's (port_gamepad) */
static BOOL lone_gamepad_split;
/* pc_menu_split_players, as the game's thread last read it (XInputGetState):
port_gamepad also runs on the input thread's rumble (XInputSetState), which
must not read the game's state while the game's thread has it */
static BOOL split_players;

/* no button of the gamepad held, its sticks and triggers at rest */
static BOOL gamepad_idle(SDL_Gamepad *gamepad)
{
	int index;

	for (index = 0; index < SDL_GAMEPAD_BUTTON_COUNT; index++)
	{
		if (SDL_GetGamepadButton(gamepad, (SDL_GamepadButton)index))
			return FALSE;
	}
	for (index = 0; index < SDL_GAMEPAD_AXIS_COUNT; index++)
	{
		if (abs(SDL_GetGamepadAxis(gamepad, (SDL_GamepadAxis)index)) > 8000)
			return FALSE;
	}
	return TRUE;
}

/* the gamepad of a port: the first shares port 0 with the keyboard, but for
two or more players with one gamepad (co-op, split screen), port 1 has it
(the keyboard's player is 1, the gamepad's 2). It changes port only at rest:
a button held across the change would be pressed again on the other port
(the B that leaves a profile screen leaving the game as player 1's) */
static SDL_Gamepad *port_gamepad(SDL_Gamepad *gamepads[PORT_COUNT], int count, int port)
{
	if (first_keyboard || first_gamepad_id)
		return port < count ? gamepads[port] : NULL;
	if (count == 1 && gamepads[0])
	{
		BOOL split = split_players;

		if (split != lone_gamepad_split && gamepad_idle(gamepads[0]))
			lone_gamepad_split = split;
		if (lone_gamepad_split)
			return port == 1 ? gamepads[0] : NULL;
	}
	/* (back to one player: the keyboard shares port 0 again) */
	if (!split_players)
		keyboard_alone_wanted = FALSE;
	if (keyboard_alone != keyboard_alone_wanted && count > 1 && gamepad_idle(gamepads[0]))
		keyboard_alone = keyboard_alone_wanted;
	if (keyboard_alone && count > 1 && count < PORT_COUNT)
		return port == 0 ? NULL : port == count ? gamepads[0] : port < count ? gamepads[port] : NULL;
	return port < count ? gamepads[port] : NULL;
}

unsigned char halo_keyboard_join_held(void)
{
	return keyboard_join_down || virtual_keyboard_join;
}



void halo_keyboard_alone_set(unsigned char alone)
{
	keyboard_alone_wanted = alone != 0;
}

/* whether port 0 (player 1) is the keyboard's and a gamepad's */
unsigned char halo_keyboard_shares_gamepad(void)
{
	SDL_Gamepad *gamepads[PORT_COUNT];
	int count = sdl_gamepads(gamepads);

	return port_gamepad(gamepads, count, 0) != NULL;
}

int halo_gamepad_count(void)
{
	SDL_Gamepad *gamepads[PORT_COUNT];

	return sdl_gamepads(gamepads);
}

static SHORT stick(Sint16 value, BOOL flip)
{
	int result = flip ? -(int)value - 1 : value;

	if (result < -32768) result = -32768;
	if (result > 32767) result = 32767;
	return (SHORT)result;
}

static void merge_button(XINPUT_GAMEPAD *pad, int analog_index, BOOL down)
{
	if (down)
		pad->bAnalogButtons[analog_index] = 0xff;
}

#ifdef HALO_OPENXR
/* Adapted from OpenH1/goath1 vr.c's halo_vr_gamepad/halo_vr_rumble,
   baed77571d53abe32b27434b4ba869f11db00fe9 (AGPL-3.0-or-later).
   The existing Xbox input path remains the gameplay owner. UNVERIFIED. */
/* Guide capture also owns the Forge browser and Extraction panels.
 * These overlays need a flat XR canvas even with no native widget. */
int vr_openxr_menu_active(int native_menu)
{
#ifdef HALO_GUIDE
	return native_menu || guide_capture;
#else
	return native_menu;
#endif
}

/* Session-only handover. The input thread writes, aim and rumble read.
 * Leave the configured dominant hand intact across restarts. */
static SDL_AtomicInt openxr_exchanged;
static SDL_AtomicInt openxr_driver_tick;
static SDL_AtomicInt openxr_sidearm_grip;

void vr_openxr_reserve_sidearm_grip(int available)
{
	SDL_SetAtomicInt(&openxr_sidearm_grip, available);
}


void vr_openxr_reserve_driver_grips(int driving)
{
	SDL_SetAtomicInt(&openxr_driver_tick, driving ? (int)SDL_GetTicks() : 0);
}
static BOOL openxr_swap_armed;

/* One action per physical button. Keep the raw OpenXR snapshot intact for
 * menu navigation and the neutral check after a settings change. */
unsigned int vr_openxr_face_bindings(struct vr_openxr_frame const *frame, unsigned int *assigned, unsigned int *pressed)
{
	static char const *const keys[] = {
		"vr.left_primary", "vr.left_secondary", "vr.right_primary", "vr.right_secondary",
		"vr.left_click", "vr.right_click"
	};
	static char const *const actions[] = {
		"jump", "switch", "use", "reload", "melee", "zoom", "crouch", "flashlight", "grenade_type", "toggle_hud", "set_height"
	};
	unsigned int result = 0;
	if (assigned) *assigned = 0;
	if (pressed) *pressed = 0;
	for (int i = 0; i < 6; ++i)
	{
		int side = i < 4 ? i / 2 : i - 4;
		char const *binding = assigned ? config_string(keys[i]) : NULL;
		if (assigned && !strcmp(binding, "reload")) *assigned |= 1u << side;
		if (i < 4)
		{
			if (!(frame->hand[i / 2].buttons & (i % 2 ? _vr_button_secondary : _vr_button_primary))) continue;
		}
		else
		{
			int hand = i - 4;
			if (!(frame->hand[hand].buttons & _vr_button_stick)) continue;
			/* The same raw sample also feeds native switch and physical reload.
			   Reserve pause and voice here, before either can claim the click. */
			if ((frame->hand[1-hand].buttons & _vr_button_stick) ||
				((frame->hand[0].buttons | frame->hand[1].buttons) & _vr_button_menu) ||
				(!strcmp(config_string("audio.voice_chat"), "push_to_talk") &&
				 !strcmp(config_string("vr.push_to_talk"), hand ? "right_stick" : "left_stick"))) continue;
		}
		char const *value = binding ? binding : config_string(keys[i]);
		if (pressed && !strcmp(value, "reload")) *pressed |= 1u << side;
		unsigned int action = 0;
		if (!strcmp(value, "off")) continue;
		while (action < sizeof(actions) / sizeof(actions[0]) && strcmp(value, actions[action])) ++action;
		if (action == sizeof(actions) / sizeof(actions[0]) && i >= 4)
			result |= i - 4 == vr_openxr_turn_hand() ? _vr_face_zoom : _vr_face_crouch;
		else
			result |= 1u << (action == sizeof(actions) / sizeof(actions[0]) ? i : action);
	}
	return result;
}

unsigned int vr_openxr_face_actions(struct vr_openxr_frame const *frame)
{
	return vr_openxr_face_bindings(frame, NULL, NULL);
}

int vr_openxr_controller_mode(void)
{
	char const *mode = config_string("vr.aim");
	if (!strcmp(mode, "controller")) return _vr_hand_aim;
	if (!strcmp(mode, "controller_3dof")) return _vr_direction_aim;
	return _vr_stick_aim;
}

static int openxr_weapon_hand(BOOL controller)
{
	if (!controller) return 1;
	return (strcmp(config_string("vr.dominant_hand"), "left") != 0) ^
		(config_boolean("vr.hand_swap") && SDL_GetAtomicInt(&openxr_exchanged));
}

int vr_openxr_weapon_hand(void)
{
	return openxr_weapon_hand(vr_openxr_controller_mode() != _vr_stick_aim);
}

/* Keep ray selection and trigger consumption on the same physical hand.
 * Missing the panel is not tracking loss and must not steal focus. */
int vr_openxr_pointer_hand(const struct vr_openxr_frame *frame)
{
	int hand = vr_openxr_weapon_hand();
	return !frame->hand[hand].aim.valid && frame->hand[1 - hand].aim.valid ? 1 - hand : hand;
}

static void openxr_handover(struct vr_openxr_frame const *frame, BOOL menus, BOOL controller)
{
	float squared = 0.f;
	if (!controller || !config_boolean("vr.hand_swap"))
	{
		SDL_SetAtomicInt(&openxr_exchanged, 0);
		openxr_swap_armed = FALSE;
		return;
	}
	if (menus || !frame->hand[0].grip.valid || !frame->hand[1].grip.valid ||
		!frame->hand[0].aim.valid || !frame->hand[1].aim.valid ||
		!(frame->hand[0].trigger < .1f && frame->hand[1].trigger < .1f))
	{
		openxr_swap_armed = FALSE;
		return;
	}
	if (!((frame->hand[0].buttons | frame->hand[1].buttons) & _vr_button_stick))
	{
		openxr_swap_armed = TRUE;
		return;
	}
	if (!openxr_swap_armed) return;
	openxr_swap_armed = FALSE;
	int support = 1 - openxr_weapon_hand(controller);
	if (frame->hand[1 - support].buttons || frame->hand[support].buttons != _vr_button_stick ||
		!(frame->hand[support].squeeze > .6f)) return;
	if (!strcmp(config_string("audio.voice_chat"), "push_to_talk"))
	{
		char const *talk = config_string("vr.push_to_talk");
		if (!strcmp(talk, support ? "right_grip" : "left_grip") ||
			!strcmp(talk, support ? "right_stick" : "left_stick")) return;
	}
	for (int axis = 0; axis < 3; axis++)
	{
		float d = frame->hand[0].grip.position[axis] - frame->hand[1].grip.position[axis];
		squared += d * d;
	}
	float distance = (float)config_real("vr.swap_distance");
	if (!(distance >= .10f && distance <= .40f)) distance = .20f;
	if (squared < distance * distance)
		SDL_SetAtomicInt(&openxr_exchanged, !SDL_GetAtomicInt(&openxr_exchanged));
}

static int openxr_turn_hand(BOOL controller, int weapon_hand)
{
	if (!controller) return 1;
	char const *swap = config_string("vr.swap_sticks");
	return !strcmp(swap, "yes") || (weapon_hand == 0 && strcmp(swap, "no")) ? 0 : 1;
}

int vr_openxr_turn_hand(void)
{
	BOOL controller = vr_openxr_controller_mode() != _vr_stick_aim;
	return openxr_turn_hand(controller, openxr_weapon_hand(controller));
}

static SHORT openxr_stick(float value)
{
	if (value > 1.0f) value = 1.0f;
	if (value < -1.0f) value = -1.0f;
	if (!(value >= -1.0f && value <= 1.0f)) return 0;
	return (SHORT)(value * 32767.0f);
}

static BYTE openxr_trigger(float value)
{
	if (!(value > 0.0f)) return 0;
	return value >= 1.0f ? 255 : (BYTE)(value * 255.0f);
}

/* The existing PTT action owns transmission. Never synthesize D-pad right:
   it also owns vote responses. No microphone or voice transport lives here. */
static BOOL openxr_talk_armed, openxr_talk_held;
static BOOL openxr_hud_pressed;
static int openxr_talk_binding;
static unsigned int openxr_talk_reference;
static BOOL openxr_layout_known, openxr_layout_wait;
static int openxr_layout_weapon, openxr_layout_turn, openxr_layout_grab, openxr_layout_support;
static unsigned int openxr_layout_reference;

static BOOL openxr_gamepad_read(XINPUT_GAMEPAD *pad, BOOL menus)
{
	struct vr_openxr_frame frame;
	XINPUT_GAMEPAD xr;
	unsigned int left, right;
	unsigned long buttons;
	BOOL pause_combo, moved, left_grip, right_grip, talk_down = FALSE, talk_valid = FALSE;
	char const *talk = config_string("vr.push_to_talk");
	int index, talk_binding = 0, weapon_hand, turn_hand, grab, support;

	static BOOL hud_armed;
	BOOL was_armed = hud_armed;
	/* Only a fresh gameplay press may hide the readouts. All early exits
	 * (including loss of focus) require a release before rearming. */
	hud_armed = openxr_hud_pressed = FALSE;
	memset(pad, 0, sizeof(*pad));
	openxr_talk_held = FALSE;
	if (!vr_openxr_input_read(&frame))
	{
		openxr_talk_armed = FALSE;
		openxr_layout_known = FALSE;
		openxr_layout_wait = TRUE;
		return FALSE;
	}
	if (!frame.focused || (!menus && !frame.should_render))
	{
		openxr_talk_armed = FALSE;
		openxr_layout_wait = TRUE;
		return TRUE;
	}
	BOOL controller = vr_openxr_controller_mode() != _vr_stick_aim;
	unsigned int driver = SDL_GetAtomicInt(&openxr_driver_tick);
	BOOL driving = !menus && driver && (unsigned int)SDL_GetTicks() - driver <= 100;
	memset(&xr, 0, sizeof(xr));
	left = frame.hand[0].buttons;
	right = frame.hand[1].buttons;
	if (driving || !openxr_layout_known || openxr_layout_wait || openxr_layout_reference != frame.reference_serial)
		openxr_swap_armed = FALSE;
	else
		openxr_handover(&frame, menus, controller);
	weapon_hand = menus ? 1 : openxr_weapon_hand(controller);
	turn_hand = menus ? 1 : openxr_turn_hand(controller, weapon_hand);
	grab = !menus && controller &&
		(config_boolean("vr.weapon_grab") || config_boolean("vr.holsters") || config_boolean("vr.world_grip"));
	support = !menus && controller &&
		(config_boolean("vr.two_handed") || config_boolean("vr.manual_reload") ||
		 SDL_GetAtomicInt(&openxr_sidearm_grip));
	/* A two-grip driver must not press the grenade-cycle or light button.
	 * The layout transition below waits for neutral on either boundary. */
	if (driving) grab = support = TRUE;
	if (!menus)
	{
		if (openxr_layout_known && (weapon_hand != openxr_layout_weapon || turn_hand != openxr_layout_turn ||
			grab != openxr_layout_grab || support != openxr_layout_support ||
			frame.reference_serial != openxr_layout_reference))
		{
			openxr_layout_wait = TRUE;
			openxr_talk_armed = FALSE;
		}
		openxr_layout_known = TRUE;
		openxr_layout_weapon = weapon_hand;
		openxr_layout_turn = turn_hand;
		openxr_layout_grab = grab;
		openxr_layout_support = support;
		openxr_layout_reference = frame.reference_serial;
		if (openxr_layout_wait)
		{
			/* Rebinding or returning from menus/focus loss cannot turn a
			   held control into fire, movement, pickup or microphone input. */
			BOOL neutral = !(left | right);
			for (index = 0; index < 2; index++)
				neutral = neutral && frame.hand[index].trigger >= 0.f && frame.hand[index].trigger < 0.1f &&
					frame.hand[index].squeeze >= 0.f && frame.hand[index].squeeze < 0.1f &&
					frame.hand[index].stick[0] > -0.25f && frame.hand[index].stick[0] < 0.25f &&
					frame.hand[index].stick[1] > -0.25f && frame.hand[index].stick[1] < 0.25f;
			if (!neutral)
			{
				if (((left | right) & _vr_button_menu) ||
					((left & _vr_button_stick) && (right & _vr_button_stick))) pad->wButtons = XINPUT_GAMEPAD_START;
				return TRUE;
			}
			openxr_layout_wait = FALSE;
		}
	}
	else
	{
		/* Menu buttons remain usable, but gameplay requires a release. */
		openxr_layout_wait = TRUE;
		openxr_talk_armed = FALSE;
	}
	/* Index has no application menu button in the standard profile. Both
	   stick clicks open Halo's pause/menu without binding reserved System. */
	pause_combo = (left & _vr_button_stick) && (right & _vr_button_stick);
	if (pause_combo || ((left | right) & _vr_button_menu))
		xr.wButtons |= XINPUT_GAMEPAD_START;
	left_grip = frame.hand[0].squeeze > 0.75f;
	right_grip = frame.hand[1].squeeze > 0.75f;
	if (!menus && frame.should_render && !strcmp(config_string("audio.voice_chat"), "push_to_talk"))
	{
		if (!strcmp(talk, "left_grip")) talk_binding = 1;
		else if (!strcmp(talk, "right_grip")) talk_binding = 2;
		else if (!strcmp(talk, "left_stick")) talk_binding = 3;
		else if (!strcmp(talk, "right_stick")) talk_binding = 4;
		if (talk_binding)
			talk_valid = frame.hand[(talk_binding == 1 || talk_binding == 3) ? 0 : 1].grip.valid &&
				!pause_combo && !((left | right) & _vr_button_menu);
		if ((talk_binding == 1 && !(frame.hand[0].squeeze >= 0.f && frame.hand[0].squeeze <= 1.f)) ||
			(talk_binding == 2 && !(frame.hand[1].squeeze >= 0.f && frame.hand[1].squeeze <= 1.f)))
			talk_valid = FALSE;
	}
	if (talk_binding != openxr_talk_binding || frame.reference_serial != openxr_talk_reference)
		openxr_talk_armed = FALSE;
	openxr_talk_binding = talk_binding;
	openxr_talk_reference = frame.reference_serial;
	if (talk_binding == 1) { talk_down = left_grip; left_grip = FALSE; }
	else if (talk_binding == 2) { talk_down = right_grip; right_grip = FALSE; }
	else if (talk_binding == 3) { talk_down = (left & _vr_button_stick) != 0; left &= ~_vr_button_stick; }
	else if (talk_binding == 4) { talk_down = (right & _vr_button_stick) != 0; right &= ~_vr_button_stick; }
	/* Physical pickup or holstering reserves this squeeze; it must not also toggle the
	 * native grip button. PTT remains its owner when assigned above. */
	if (grab) { if (weapon_hand) right_grip = FALSE; else left_grip = FALSE; }
	/* Tracked bracing or reload owns the support squeeze. */
	if (support) { if (weapon_hand) left_grip = FALSE; else right_grip = FALSE; }
	/* Keep the assigned button reserved during a tracking gap; it must not
	   become a grenade/zoom action while its voice input is unavailable. */
	if (!talk_binding || !talk_valid)
		openxr_talk_armed = FALSE;
	else
	{
		if (!talk_down) openxr_talk_armed = TRUE;
		openxr_talk_held = openxr_talk_armed && talk_down;
	}
	if (!pause_combo && (menus || frame.should_render))
	{
		if (!menus && controller)
		{
			unsigned int actions = vr_openxr_face_actions(&frame);
			if (!(xr.wButtons & XINPUT_GAMEPAD_START))
			{
				openxr_hud_pressed = was_armed && (actions & _vr_face_toggle_hud);
				hud_armed = !(actions & _vr_face_toggle_hud);
			}
			merge_button(&xr, XINPUT_GAMEPAD_A, actions & _vr_face_jump);
			merge_button(&xr, XINPUT_GAMEPAD_X, actions & _vr_face_use);
			merge_button(&xr, XINPUT_GAMEPAD_Y, actions & _vr_face_switch);
			merge_button(&xr, XINPUT_GAMEPAD_B, actions & _vr_face_melee);
			if (actions & _vr_face_zoom) xr.wButtons |= XINPUT_GAMEPAD_RIGHT_THUMB;
			if (actions & _vr_face_crouch) xr.wButtons |= XINPUT_GAMEPAD_LEFT_THUMB;
			merge_button(&xr, XINPUT_GAMEPAD_WHITE, actions & _vr_face_flashlight);
			merge_button(&xr, XINPUT_GAMEPAD_BLACK, actions & _vr_face_grenade_type);
		}
		else
		{
			merge_button(&xr, XINPUT_GAMEPAD_A, right & _vr_button_primary);
			if ((turn_hand ? left : right) & _vr_button_stick) xr.wButtons |= XINPUT_GAMEPAD_LEFT_THUMB;
			if ((turn_hand ? right : left) & _vr_button_stick) xr.wButtons |= XINPUT_GAMEPAD_RIGHT_THUMB;
			merge_button(&xr, XINPUT_GAMEPAD_B, right & _vr_button_secondary);
			merge_button(&xr, XINPUT_GAMEPAD_X, left & _vr_button_primary);
			merge_button(&xr, XINPUT_GAMEPAD_Y, left & _vr_button_secondary);
		}
		merge_button(&xr, XINPUT_GAMEPAD_WHITE, weapon_hand ? left_grip : right_grip);
		merge_button(&xr, XINPUT_GAMEPAD_BLACK, weapon_hand ? right_grip : left_grip);
		xr.bAnalogButtons[XINPUT_GAMEPAD_LEFT_TRIGGER] = openxr_trigger(frame.hand[1 - weapon_hand].trigger);
		xr.bAnalogButtons[XINPUT_GAMEPAD_RIGHT_TRIGGER] = openxr_trigger(frame.hand[weapon_hand].trigger);
		if (menus && config_boolean("vr.menu_pointer"))
			xr.bAnalogButtons[vr_openxr_pointer_hand(&frame) ? XINPUT_GAMEPAD_RIGHT_TRIGGER : XINPUT_GAMEPAD_LEFT_TRIGGER] = 0;

		xr.sThumbLX = openxr_stick(frame.hand[1 - turn_hand].stick[0]);
		xr.sThumbLY = openxr_stick(frame.hand[1 - turn_hand].stick[1]);
		xr.sThumbRX = openxr_stick(frame.hand[turn_hand].stick[0]);
		xr.sThumbRY = openxr_stick(frame.hand[turn_hand].stick[1]);
	}
	*pad = xr;
	buttons = xr.wButtons;
	for (index = 0; index < 8; index++)
		if (xr.bAnalogButtons[index] > 30) buttons |= 1UL << (16 + index);
	moved = abs(xr.sThumbLX) > 8000 || abs(xr.sThumbLY) > 8000 ||
		abs(xr.sThumbRX) > 8000 || abs(xr.sThumbRY) > 8000;
	if (buttons || moved || openxr_talk_held)
	{
		pthread_mutex_lock(&mouse_lock);
		pad_used_ms = SDL_GetTicks();
		pthread_mutex_unlock(&mouse_lock);
	}
	return TRUE;
}
#endif

#ifdef HALO_PORT_GYRO_AIM
/* ---------- gyro aiming

The controller's gyroscope turns the view as well as the stick, each local
player from their own pad, as player_control.c adds the mouse's turn: the
turn since the last call, in radians (halo_linux_gyro_look). Whether it
aims is input.gyro_aim (true always, zoom only while zoomed in:
halo_linux_gyro_zoom_only); its sensitivity and invert are its own, apart
from the stick's (gyro_aim.h).

With SDL's sensors (HALO_PORT_GYRO_SDL) a pad's gyroscope and accelerometer
are turned on the first time its player's turn is asked for while gyro aim
is on, and off again when it is turned off. Each gyroscope sample goes
through the pad's filter (Lord BirchWood's: gyro_aim.c) as SDL's events
bring it (platform_gamepad_sensor). On the Switch the host reads the sensor
(port/switch/host/host_sdl2.c, host_sdl_gamepad_gyro) and gives the turn
already added up, with its own filter. */
#include "gyro_aim.h"

static struct
{
	struct gyro_aim_settings settings;
	unsigned long read_at;
} gyro = { { 0 }, (unsigned long)-1 };

/* (read again when the settings change) */
static void gyro_settings_read(void)
{
	if (gyro.read_at == config_changes())
		return;
	gyro.read_at = config_changes();
	gyro_aim_settings_parse(&gyro.settings, config_string("input.gyro_aim"),
#ifdef HALO_PORT_GYRO_SDL
		config_string("input.gyro_horizontal_axis"),
#else
		NULL,
#endif
		config_real("input.gyro_sensitivity_horizontal"), config_real("input.gyro_sensitivity_vertical"),
		config_boolean("input.gyro_invert_horizontal"), config_boolean("input.gyro_invert_vertical"),
#ifdef HALO_PORT_GYRO_SDL
		config_real("input.gyro_deadzone")
#else
		GYRO_AIM_DEADZONE_DEFAULT
#endif
		);
}

/* whether the gyroscope aims only while the player is zoomed in
(input.gyro_aim = "zoom"): player_control.c drops its turn otherwise */
int halo_linux_gyro_zoom_only(void)
{
	gyro_settings_read();
	return gyro.settings.zoom_only;
}

#ifdef HALO_PORT_GYRO_SDL
/* the pads whose sensors are on, or that have none */
#define GYRO_PADS 8
/* a turn the game has not taken for this long is dropped: the view does not
jump when play comes back from the menus or a pause */
#define GYRO_STALE_MS 200

enum
{
	_gyro_pad_free,
	_gyro_pad_on,
	_gyro_pad_no_sensor,
	/* (SDL listed a gyroscope but would not turn it on: not asked again
	until gyro aim is turned off and on, so the log says it once) */
	_gyro_pad_failed,
};

struct gyro_pad
{
	SDL_JoystickID id;
	int state;
	struct gyro_filter filter;
	/* the latest accelerometer reading (g), if the pad has one */
	int has_accel;
	float accel[3];
	/* the previous gyroscope sample's time (nanoseconds), 0 for none */
	Uint64 sample_ns;
	/* the turn not yet taken, and when it last was */
	float angle[3];
	Uint64 taken_ms;
};

/* (SDL's events arrive on the thread that pumps them, the turn is taken
on the game's) */
static pthread_mutex_t gyro_lock = PTHREAD_MUTEX_INITIALIZER;
static struct gyro_pad gyro_pads[GYRO_PADS];
static float gyro_deadzone;
static int gyro_sensors_wanted;

static struct gyro_pad *gyro_pad_find(SDL_JoystickID id)
{
	int index;

	for (index = 0; index < GYRO_PADS; index++)
		if (gyro_pads[index].state != _gyro_pad_free && gyro_pads[index].id == id)
			return &gyro_pads[index];
	return NULL;
}

/* a pad's place: a free one, else the one asked for the longest ago (a
controller gone: SDL never gives an ID twice) */
static struct gyro_pad *gyro_pad_add(SDL_JoystickID id)
{
	struct gyro_pad *pad = NULL;
	int index;

	for (index = 0; index < GYRO_PADS && !pad; index++)
		if (gyro_pads[index].state == _gyro_pad_free)
			pad = &gyro_pads[index];
	if (!pad)
	{
		pad = &gyro_pads[0];
		for (index = 1; index < GYRO_PADS; index++)
			if (gyro_pads[index].taken_ms < pad->taken_ms)
				pad = &gyro_pads[index];
	}
	memset(pad, 0, sizeof(*pad));
	pad->id = id;
	gyro_filter_reset(&pad->filter);
	return pad;
}

/* gyro aim turned off or on: every pad's sensors off, as the game
started, and every pad forgotten, so that one found with no gyroscope is
asked again */
static void gyro_sensors_off(void)
{
	SDL_JoystickID ids[GYRO_PADS];
	int index, count = 0;

	pthread_mutex_lock(&gyro_lock);
	for (index = 0; index < GYRO_PADS; index++)
	{
		if (gyro_pads[index].state == _gyro_pad_on)
			ids[count++] = gyro_pads[index].id;
		gyro_pads[index].state = _gyro_pad_free;
	}
	pthread_mutex_unlock(&gyro_lock);
	for (index = 0; index < count; index++)
	{
		SDL_Gamepad *gamepad = SDL_GetGamepadFromID(ids[index]);

		if (gamepad)
		{
			SDL_SetGamepadSensorEnabled(gamepad, SDL_SENSOR_GYRO, false);
			SDL_SetGamepadSensorEnabled(gamepad, SDL_SENSOR_ACCEL, false);
		}
	}
}

/* the sensors follow input.gyro_aim, in the menus too (XInputGetState,
each frame): turned off, every pad's go off at once */
static void gyro_sensors_follow(void)
{
	gyro_settings_read();
	if (gyro.settings.enabled == gyro_sensors_wanted)
		return;
	gyro_sensors_wanted = gyro.settings.enabled;
	gyro_sensors_off();
}

/* a pad's sensors on, the first time its turn is asked for; FALSE for a
pad with no gyroscope. A pad found with none is asked again each time
(cheap: SDL keeps the answer), so a sensor SDL finds later is used; a
controller plugged in again is a new ID to SDL, asked anew */
static BOOL gyro_sensors_on(SDL_Gamepad *gamepad, SDL_JoystickID id)
{
	struct gyro_pad *pad;
	BOOL on, listed;

	pthread_mutex_lock(&gyro_lock);
	pad = gyro_pad_find(id);
	if (pad)
	{
		on = pad->state == _gyro_pad_on;
		pthread_mutex_unlock(&gyro_lock);
		if (on || pad->state == _gyro_pad_failed || !SDL_GamepadHasSensor(gamepad, SDL_SENSOR_GYRO))
			return on;
		pthread_mutex_lock(&gyro_lock);
		/* (it has one now: asked again below) */
		pad = gyro_pad_find(id);
		if (pad)
			pad->state = _gyro_pad_free;
	}
	pthread_mutex_unlock(&gyro_lock);
	listed = SDL_GamepadHasSensor(gamepad, SDL_SENSOR_GYRO);
	on = listed && SDL_SetGamepadSensorEnabled(gamepad, SDL_SENSOR_GYRO, true);
	if (on && SDL_GamepadHasSensor(gamepad, SDL_SENSOR_ACCEL))
		SDL_SetGamepadSensorEnabled(gamepad, SDL_SENSOR_ACCEL, true);
	{
		const char *name = SDL_GetGamepadName(gamepad);

		platform_log("gyro aim: %s %s", name ? name : "(unnamed)",
			on ? "aims with its gyroscope" : "has no gyroscope SDL can read");
	}
	pthread_mutex_lock(&gyro_lock);
	pad = gyro_pad_add(id);
	pad->state = on ? _gyro_pad_on : listed ? _gyro_pad_failed : _gyro_pad_no_sensor;
	pad->taken_ms = SDL_GetTicks();
	pthread_mutex_unlock(&gyro_lock);
	return on;
}

/* a sensor's reading, from SDL's events (sdl_platform.c): data is the
gyroscope's radians a second or the accelerometer's metres a second
squared, on SDL's axes (gyro_aim.h's); timestamp_ns the reading's time */
void platform_gamepad_sensor(Uint32 id, int sensor, const float *data, Uint64 timestamp_ns)
{
	struct gyro_pad *pad;

	pthread_mutex_lock(&gyro_lock);
	pad = gyro_pad_find((SDL_JoystickID)id);
	if (pad && pad->state == _gyro_pad_on)
	{
		if (sensor == SDL_SENSOR_ACCEL)
		{
			pad->has_accel = TRUE;
			pad->accel[0] = data[0] / SDL_STANDARD_GRAVITY;
			pad->accel[1] = data[1] / SDL_STANDARD_GRAVITY;
			pad->accel[2] = data[2] / SDL_STANDARD_GRAVITY;
		}
		else if (sensor == SDL_SENSOR_GYRO)
		{
			float dt = pad->sample_ns && timestamp_ns > pad->sample_ns ?
				(float)(timestamp_ns - pad->sample_ns) * 1.0e-9f : 0.0f;

			pad->sample_ns = timestamp_ns;
			/* (the bias is learnt all the same) */
			if (SDL_GetTicks() - pad->taken_ms > GYRO_STALE_MS)
				pad->angle[0] = pad->angle[1] = pad->angle[2] = 0.0f;
			gyro_filter_sample(&pad->filter, data, pad->has_accel ? pad->accel : NULL, dt, gyro_deadzone,
				pad->angle);
		}
	}
	pthread_mutex_unlock(&gyro_lock);
}
#elif defined(HALO_SWITCH_CONSOLE)
void host_sdl_gamepad_gyro(unsigned int gamepad, float *yaw, float *pitch);
#endif

/* radians of yaw and pitch the pad on port gamepad_index turned since the
last call, with the settings' axis, sensitivity and invert; FALSE for
nothing */
int halo_linux_gyro_look(short gamepad_index, float *yaw, float *pitch)
{
#if defined(HALO_PORT_GYRO_SDL) || defined(HALO_SWITCH_CONSOLE)
	SDL_Gamepad *gamepads[PORT_COUNT];
	SDL_Gamepad *gamepad;
	int count;
#endif

	*yaw = 0.0f;
	*pitch = 0.0f;
	gyro_settings_read();
#ifdef HALO_PORT_GYRO_SDL
	gyro_sensors_follow();
#endif
	if (!gyro.settings.enabled || gamepad_index < 0)
		return FALSE;
#if defined(HALO_PORT_GYRO_SDL) || defined(HALO_SWITCH_CONSOLE)
	count = sdl_gamepads(gamepads);
	gamepad = port_gamepad(gamepads, count, gamepad_index);
	if (!gamepad)
		return FALSE;
#endif
#ifdef HALO_PORT_GYRO_SDL
	{
		SDL_JoystickID id = SDL_GetGamepadID(gamepad);
		struct gyro_pad *pad;
		float angle[3] = { 0.0f, 0.0f, 0.0f };

		if (!gyro_sensors_on(gamepad, id))
			return FALSE;
		pthread_mutex_lock(&gyro_lock);
		gyro_deadzone = gyro.settings.deadzone;
		pad = gyro_pad_find(id);
		if (pad)
		{
			if (SDL_GetTicks() - pad->taken_ms <= GYRO_STALE_MS)
				memcpy(angle, pad->angle, sizeof(angle));
			memset(pad->angle, 0, sizeof(pad->angle));
			pad->taken_ms = SDL_GetTicks();
		}
		pthread_mutex_unlock(&gyro_lock);
		gyro_aim_look(&gyro.settings, angle, yaw, pitch);
	}
#elif defined(HALO_SWITCH_CONSOLE)
	{
		float turn_yaw, turn_pitch;

		host_sdl_gamepad_gyro((unsigned int)(uintptr_t)gamepad, &turn_yaw, &turn_pitch);
		gyro_aim_turn(&gyro.settings, turn_yaw, turn_pitch, yaw, pitch);
	}
#endif
	return *yaw != 0.0f || *pitch != 0.0f;
}
#endif

/* a gamepad's buttons pressed and triggers pulled since its last reading
(platform_gamepad_presses_take): a tap let go of before the reading. From the
OpenH1 team's fix (g0atbutt, OpenH1 0473c477) */
struct gamepad_taps
{
	Uint32 buttons;
	unsigned int triggers;
};

/* the gamepad's taps, taken: once a reading */
static void gamepad_taps_take(SDL_Gamepad *gamepad, struct gamepad_taps *taps)
{
	taps->buttons = 0;
	taps->triggers = 0;
	/* The Android guest does not import SDL_GetGamepadID. */
#if !defined(HALO_ANDROID) || defined(HALO_64BIT)
	if (gamepad)
		platform_gamepad_presses_take((Uint32)SDL_GetGamepadID(gamepad), &taps->buttons, &taps->triggers);
#else
	(void)gamepad;
#endif
}

/* a button held, or pressed and let go of since the last reading */
static BOOL gamepad_button_down(SDL_Gamepad *gamepad, const struct gamepad_taps *taps, SDL_GamepadButton button)
{
	return SDL_GetGamepadButton(gamepad, button) || (taps && (taps->buttons & (1u << button)) != 0);
}

/* a trigger as 0 to 255; one pulled and let go of since the last reading
fully pulled */
static int gamepad_trigger(SDL_Gamepad *gamepad, const struct gamepad_taps *taps, SDL_GamepadAxis axis,
	unsigned int bit)
{
	int value = SDL_GetGamepadAxis(gamepad, axis);

	if (taps && (taps->triggers & bit) && value < PLATFORM_GAMEPAD_TRIGGER_PRESSED)
		return 255;
	return value * 255 / 32767;
}

static void sdl_gamepad_state(SDL_Gamepad *gamepad, XINPUT_GAMEPAD *pad)
{
	struct gamepad_taps tapped;
	struct gamepad_taps const *taps = &tapped;
	static const struct
	{
		SDL_GamepadButton button;
		WORD mask;
	} digital[] =
	{
		{ SDL_GAMEPAD_BUTTON_DPAD_UP, XINPUT_GAMEPAD_DPAD_UP },
		{ SDL_GAMEPAD_BUTTON_DPAD_DOWN, XINPUT_GAMEPAD_DPAD_DOWN },
		{ SDL_GAMEPAD_BUTTON_DPAD_LEFT, XINPUT_GAMEPAD_DPAD_LEFT },
		{ SDL_GAMEPAD_BUTTON_DPAD_RIGHT, XINPUT_GAMEPAD_DPAD_RIGHT },
		{ SDL_GAMEPAD_BUTTON_START, XINPUT_GAMEPAD_START },
		{ SDL_GAMEPAD_BUTTON_BACK, XINPUT_GAMEPAD_BACK },
		{ SDL_GAMEPAD_BUTTON_LEFT_STICK, XINPUT_GAMEPAD_LEFT_THUMB },
		{ SDL_GAMEPAD_BUTTON_RIGHT_STICK, XINPUT_GAMEPAD_RIGHT_THUMB },
	};
	int index;
	int left_trigger, right_trigger;
	SHORT value;

	/* (what was pressed and let go of since the last reading counts once) */
	gamepad_taps_take(gamepad, &tapped);
	for (index = 0; index < (int)(sizeof(digital) / sizeof(digital[0])); index++)
	{
		if (gamepad_button_down(gamepad, taps, digital[index].button))
			pad->wButtons |= digital[index].mask;
	}
	merge_button(pad, XINPUT_GAMEPAD_A, gamepad_button_down(gamepad, taps, SDL_GAMEPAD_BUTTON_SOUTH));
	merge_button(pad, XINPUT_GAMEPAD_B, gamepad_button_down(gamepad, taps, SDL_GAMEPAD_BUTTON_EAST));
	merge_button(pad, XINPUT_GAMEPAD_X, gamepad_button_down(gamepad, taps, SDL_GAMEPAD_BUTTON_WEST));
	merge_button(pad, XINPUT_GAMEPAD_Y, gamepad_button_down(gamepad, taps, SDL_GAMEPAD_BUTTON_NORTH));
	/* the Duke's white and black buttons sit where later pads have shoulders */
	merge_button(pad, XINPUT_GAMEPAD_WHITE, gamepad_button_down(gamepad, taps, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER));
	merge_button(pad, XINPUT_GAMEPAD_BLACK, gamepad_button_down(gamepad, taps, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER));
#if defined(SDL_PLATFORM_LINUX) && !defined(HALO_ANDROID)
	/* an original Xbox pad's black and white are BTN_C and BTN_Z (halo_xbox_pad_buttons.h) */
	if (xbox_pad_has_black_white_buttons(SDL_GetGamepadVendor(gamepad), SDL_GetGamepadProduct(gamepad)))
	{
		SDL_Joystick *joystick = SDL_GetGamepadJoystick(gamepad);

		if (joystick && SDL_GetNumJoystickButtons(joystick) >= XBOX_PAD_MINIMUM_JOYSTICK_BUTTONS)
		{
			merge_button(pad, XINPUT_GAMEPAD_BLACK, SDL_GetJoystickButton(joystick, XBOX_PAD_BLACK_JOYSTICK_BUTTON));
			merge_button(pad, XINPUT_GAMEPAD_WHITE, SDL_GetJoystickButton(joystick, XBOX_PAD_WHITE_JOYSTICK_BUTTON));
		}
	}
#endif

	left_trigger = gamepad_trigger(gamepad, taps, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, 1);
	right_trigger = gamepad_trigger(gamepad, taps, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 2);
	if (left_trigger > pad->bAnalogButtons[XINPUT_GAMEPAD_LEFT_TRIGGER])
		pad->bAnalogButtons[XINPUT_GAMEPAD_LEFT_TRIGGER] = (BYTE)left_trigger;
	if (right_trigger > pad->bAnalogButtons[XINPUT_GAMEPAD_RIGHT_TRIGGER])
		pad->bAnalogButtons[XINPUT_GAMEPAD_RIGHT_TRIGGER] = (BYTE)right_trigger;

	/* (a button pressed, a trigger pulled or a stick pushed: this pad) */
	{
		int button;
		BOOL used = left_trigger > 64 || right_trigger > 64 ||
			abs(SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFTX)) > 16000 ||
			abs(SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFTY)) > 16000;

		for (button = 0; button < SDL_GAMEPAD_BUTTON_COUNT && !used; button++)
			used = gamepad_button_down(gamepad, taps, (SDL_GamepadButton)button);
		if (used)
		{
			last_input_scheme = scheme_of(gamepad);
			last_pad_scheme = last_input_scheme;
			last_input_seen = TRUE;
#ifdef HALO_HALO2
			if (gamepad_state_port == 0)
				FIRST_PLAYER_PAD_USED(gamepad, last_input_scheme);
#endif
#ifndef HALO_ANDROID
			last_used_gamepad = SDL_GetGamepadID(gamepad);
#endif
		}
	}
	/* a stick only overrides the keyboard when it is pushed further */
	value = stick(SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFTX), FALSE);
	if (abs(value) > abs(pad->sThumbLX)) pad->sThumbLX = value;
	value = stick(SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFTY), TRUE);
	if (abs(value) > abs(pad->sThumbLY)) pad->sThumbLY = value;
	value = stick(SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_RIGHTX), FALSE);
	if (abs(value) > abs(pad->sThumbRX)) pad->sThumbRX = value;
	value = stick(SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_RIGHTY), TRUE);
	if (abs(value) > abs(pad->sThumbRY)) pad->sThumbRY = value;
}

/* ---------- virtual gamepads (tests)

debug.virtual_gamepads attaches that many SDL virtual gamepads (1 to 4),
which the game takes for gamepads plugged in, after any real ones; and
debug.virtual_gamepad_script drives them: entries "<seconds> <pad> <what>"
separated by semicolons, the seconds from when the network lobby first
opens (the game loads at its own pace before), the pad 1 to 4 in the order
attached (0: the keyboard, whose a is SPACE and start Enter), and what one
of a, b, x, y, start, back, up, down, left, right, lb, rb, lt or rt (pressed
for 150 ms and until the game has read it), "walk" (the sticks moving and
turning from then on, each pad its own way) or "still". For testing split
screen without four controllers. */

#define VIRTUAL_PRESS_MS 150

static SDL_Joystick *virtual_pads[PORT_COUNT];
static int virtual_pad_count = -1;
static Uint64 virtual_pads_since;
static BOOL virtual_pad_walking[PORT_COUNT];
/* how many polls each of the script's first entries has been pressed for
(a press lasts until 8 polls, two frames or so, have seen it, however slow
the frames) */
#define VIRTUAL_ENTRIES 64
static int virtual_entry_polls[VIRTUAL_ENTRIES];

/* (menu_functions.c: the network lobby opening) the script's clock starts,
the first time */
void halo_virtual_gamepads_start(void)
{
	if (!virtual_pads_since && virtual_pad_count > 0)
		virtual_pads_since = SDL_GetTicks();
}

static void virtual_gamepads_attach(void)
{
#if defined(HALO_ANDROID) || defined(HALO_CONSOLE_NO_TEST_GAMEPADS)
	/* (the Android host's SDL has no virtual joysticks for the guest: the
	automated test's gamepads are the desktop's; nor a console's, as
	debug.test_gamepads: halo_port_features.h) */
	virtual_pad_count = 0;
#else
	long wanted = config_integer("debug.virtual_gamepads");
	int index;

	virtual_pad_count = 0;
	if (wanted <= 0)
		return;
	/* (the test runs while other windows have the focus) */
	SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
	if (wanted > PORT_COUNT)
		wanted = PORT_COUNT;
	for (index = 0; index < wanted; index++)
	{
		/* (SDL keeps the name's pointer) */
		static char names[PORT_COUNT][32];
		SDL_VirtualJoystickDesc desc;
		SDL_JoystickID id;
		char *name = names[index];

		SDL_INIT_INTERFACE(&desc);
		snprintf(name, sizeof(names[index]), "OpenCE virtual gamepad %d", index + 1);
		desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
		desc.naxes = SDL_GAMEPAD_AXIS_COUNT;
		desc.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
		desc.axis_mask = (1u << SDL_GAMEPAD_AXIS_COUNT) - 1;
		desc.button_mask = (1u << SDL_GAMEPAD_BUTTON_COUNT) - 1;
		desc.name = name;
		id = SDL_AttachVirtualJoystick(&desc);
		if (!id || !(virtual_pads[virtual_pad_count] = SDL_OpenJoystick(id)))
		{
			platform_log("virtual gamepads: %s", SDL_GetError());
			break;
		}
		virtual_pad_count++;
	}
	platform_log("virtual gamepads: %d attached", virtual_pad_count);
#endif
}

static int virtual_button(const char *what, size_t length)
{
	static const struct
	{
		const char *name;
		int button;
	} buttons[] =
	{
		{ "a", SDL_GAMEPAD_BUTTON_SOUTH }, { "b", SDL_GAMEPAD_BUTTON_EAST },
		{ "x", SDL_GAMEPAD_BUTTON_WEST }, { "y", SDL_GAMEPAD_BUTTON_NORTH },
		{ "start", SDL_GAMEPAD_BUTTON_START }, { "back", SDL_GAMEPAD_BUTTON_BACK },
		{ "up", SDL_GAMEPAD_BUTTON_DPAD_UP }, { "down", SDL_GAMEPAD_BUTTON_DPAD_DOWN },
		{ "left", SDL_GAMEPAD_BUTTON_DPAD_LEFT }, { "right", SDL_GAMEPAD_BUTTON_DPAD_RIGHT },
		{ "lb", SDL_GAMEPAD_BUTTON_LEFT_SHOULDER }, { "rb", SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER },
	};
	unsigned int index;

	for (index = 0; index < sizeof(buttons) / sizeof(buttons[0]); index++)
	{
		if (strlen(buttons[index].name) == length && !strncmp(what, buttons[index].name, length))
			return buttons[index].button;
	}
	return -1;
}

/* the script's state at this moment, set on the pads */
static void virtual_gamepads_update(void)
{
#if !defined(HALO_ANDROID) && !defined(HALO_CONSOLE_NO_TEST_GAMEPADS)
	BOOL pressed[PORT_COUNT][SDL_GAMEPAD_BUTTON_COUNT];
	int triggers[PORT_COUNT][2];
	BOOL keyboard_pressed = FALSE, keyboard_enter = FALSE;
	const char *entry;
	int entry_index;
	double now;
	int pad, index;

	if (virtual_pad_count < 0)
		virtual_gamepads_attach();
	if (!virtual_pad_count)
		return;
	entry = config_string("debug.virtual_gamepad_script");
	/* (nothing pressed until the lobby opens: halo_virtual_gamepads_start) */
	now = virtual_pads_since ? (double)(SDL_GetTicks() - virtual_pads_since) / 1000.0 : -1.0;
	memset(pressed, 0, sizeof(pressed));
	memset(triggers, 0, sizeof(triggers));
	for (entry_index = 0; *entry; entry_index++)
	{
		double at = 0.0;
		int number = 0, consumed = 0;
		char what[16];
		BOOL held;

		entry += strspn(entry, " ;");
		if (!*entry)
			break;
		held = FALSE;
		if (sscanf(entry, "%lf %d %15[a-z]%n", &at, &number, what, &consumed) == 3)
		{
			held = now >= at && entry_index < VIRTUAL_ENTRIES &&
				(now < at + VIRTUAL_PRESS_MS / 1000.0 || virtual_entry_polls[entry_index] < 8);
			if (held && strcmp(what, "walk") && strcmp(what, "still"))
				virtual_entry_polls[entry_index]++;
		}
		if (sscanf(entry, "%lf %d %15[a-z]%n", &at, &number, what, &consumed) == 3 && number == 0 && held)
		{
			/* (the keyboard: a is SPACE, start Enter) */
			if (!strcmp(what, "a"))
				keyboard_pressed = TRUE;
			else if (!strcmp(what, "start"))
				keyboard_enter = TRUE;
		}
		else if (sscanf(entry, "%lf %d %15[a-z]%n", &at, &number, what, &consumed) == 3 && number >= 1 &&
			number <= virtual_pad_count && now >= at)
		{
			int button = virtual_button(what, strlen(what));

			pad = number - 1;
			if (!strcmp(what, "walk"))
				virtual_pad_walking[pad] = TRUE;
			else if (!strcmp(what, "still"))
				virtual_pad_walking[pad] = FALSE;
			else if (held)
			{
				if (button >= 0)
					pressed[pad][button] = TRUE;
				else if (!strcmp(what, "lt"))
					triggers[pad][0] = 32767;
				else if (!strcmp(what, "rt"))
					triggers[pad][1] = 32767;
			}
		}
		entry += strcspn(entry, ";");
	}
	virtual_keyboard_join = keyboard_pressed;
	virtual_keyboard_done = keyboard_enter;
	for (pad = 0; pad < virtual_pad_count; pad++)
	{
		double t = now + pad * 2.3;
		BOOL walking = virtual_pad_walking[pad];

		for (index = 0; index < SDL_GAMEPAD_BUTTON_COUNT; index++)
			SDL_SetJoystickVirtualButton(virtual_pads[pad], index, pressed[pad][index]);
		SDL_SetJoystickVirtualAxis(virtual_pads[pad], SDL_GAMEPAD_AXIS_LEFTX,
			walking ? (Sint16)(cos(t * 0.6 + pad) * 20000.0) : 0);
		SDL_SetJoystickVirtualAxis(virtual_pads[pad], SDL_GAMEPAD_AXIS_LEFTY,
			walking ? (Sint16)(sin(t * 0.9) * 30000.0) : 0);
		SDL_SetJoystickVirtualAxis(virtual_pads[pad], SDL_GAMEPAD_AXIS_RIGHTX,
			walking ? (Sint16)(sin(t * 0.4 + pad) * 16000.0) : 0);
		SDL_SetJoystickVirtualAxis(virtual_pads[pad], SDL_GAMEPAD_AXIS_RIGHTY, 0);
		/* (a virtual gamepad's trigger reads the axis's whole range: at rest
		its least) */
		SDL_SetJoystickVirtualAxis(virtual_pads[pad], SDL_GAMEPAD_AXIS_LEFT_TRIGGER,
			triggers[pad][0] ? (Sint16)triggers[pad][0] : -32768);
		SDL_SetJoystickVirtualAxis(virtual_pads[pad], SDL_GAMEPAD_AXIS_RIGHT_TRIGGER,
			triggers[pad][1] ? (Sint16)triggers[pad][1] : -32768);
	}
#endif
}

/* ---------- XAPI */

VOID WINAPI XInitDevices(DWORD preallocation_type_count, PXDEVICE_PREALLOC_TYPE preallocation_types)
{
	(void)preallocation_type_count;
	(void)preallocation_types;
	platform_sdl_initialize();
}

static DWORD connected_gamepads(void)
{
	SDL_Gamepad *gamepads[PORT_COUNT];
	int count = sdl_gamepads(gamepads);
	DWORD mask = XDEVICE_PORT0_MASK;
	int port;

	/* the first pad shares port 0 with the keyboard (port_gamepad) */
	for (port = 0; port < PORT_COUNT; port++)
		controller_device_update((short)port, port_gamepad(gamepads, count, port));
	for (port = 1; port < PORT_COUNT; port++)
	{
		if (port_gamepad(gamepads, count, port))
			mask |= 1UL << port;
	}
	return mask;
}

/* the gamepads on each port, in the game's log (debug.txt: the 32-bit builds'
platform_log reaches standard error alone), when they change, each with
SDL's mapping on a line of its own: which of the device's axes are the
sticks (a stick that turns too slowly on one axis, Android's #977, shows
there). Android's 32-bit guest has neither SDL_GetGamepadID nor
SDL_GetGamepadName; the native 64-bit build has SDL itself */
#if !defined(HALO_ANDROID) || defined(HALO_64BIT)
static void gamepads_log(void)
{
	static SDL_JoystickID logged[PORT_COUNT];
	static BOOL logged_once;
	SDL_Gamepad *gamepads[PORT_COUNT];
	SDL_JoystickID ids[PORT_COUNT];
	int count = sdl_gamepads(gamepads), port, listed = 0;
	char line[512];
	size_t length = 0;

	for (port = 0; port < PORT_COUNT; port++)
	{
		SDL_Gamepad *gamepad = port_gamepad(gamepads, count, port);

		ids[port] = gamepad ? SDL_GetGamepadID(gamepad) : 0;
	}
	if (logged_once && !memcmp(ids, logged, sizeof(ids)))
		return;
	logged_once = TRUE;
	memcpy(logged, ids, sizeof(ids));
	SDL_free(SDL_GetGamepads(&listed));
	length = (size_t)snprintf(line, sizeof(line), "gamepads: %d connected", listed);
	for (port = 0; port < PORT_COUNT && length < sizeof(line); port++)
	{
		SDL_Gamepad *gamepad = port_gamepad(gamepads, count, port);
		const char *name = gamepad ? SDL_GetGamepadName(gamepad) : NULL;

		if (gamepad)
		{
			length += (size_t)snprintf(line + length, sizeof(line) - length, "; port %d: %s", port + 1,
				name && *name ? name : "(unnamed)");
		}
	}
#ifdef HALO_64BIT
	platform_log("%s", line);
	for (port = 0; port < PORT_COUNT; port++)
	{
		SDL_Gamepad *gamepad = port_gamepad(gamepads, count, port);
		char *mapping = gamepad ? SDL_GetGamepadMapping(gamepad) : NULL;

		if (mapping)
			platform_log("gamepads: port %d's mapping: %s", port + 1, mapping);
		SDL_free(mapping);
	}
#else
	{
		void error(short priority, const char *format, ...);

		/* (cseries/errors.h's _error_log: debug.txt alone) */
		error(3, "%s", line);
	}
#endif
}
#endif

BOOL WINAPI XGetDeviceChanges(PXPP_DEVICE_TYPE device_type, PDWORD insertions, PDWORD removals)
{
	*insertions = 0;
	*removals = 0;
	if (device_type == XDEVICE_TYPE_GAMEPAD)
	{
		DWORD connected = connected_gamepads();

		*insertions = connected & ~reported_gamepads;
		*removals = reported_gamepads & ~connected;
#if !defined(HALO_ANDROID) || defined(HALO_64BIT)
		gamepads_log();
#endif
		reported_gamepads = connected;
	}
	else if (device_type == XDEVICE_TYPE_DEBUG_KEYBOARD)
	{
		if (!reported_keyboard)
		{
			*insertions = 1;
			reported_keyboard = TRUE;
		}
	}
	return *insertions || *removals;
}

HANDLE WINAPI XInputOpen(PXPP_DEVICE_TYPE device_type, DWORD port, DWORD slot,
	PXINPUT_POLLING_PARAMETERS polling_parameters)
{
	(void)slot;
	(void)polling_parameters;
	if (device_type == XDEVICE_TYPE_GAMEPAD && port < PORT_COUNT)
	{
		memset(&controllers[port], 0, sizeof(controllers[port]));
		controllers[port].open = TRUE;
		return (HANDLE)&controllers[port];
	}
	if (device_type == XDEVICE_TYPE_DEBUG_KEYBOARD && port == 0)
	{
		keyboard_device.open = TRUE;
		return (HANDLE)&keyboard_device;
	}
	SetLastError(ERROR_DEVICE_NOT_CONNECTED);
	return NULL;
}

VOID WINAPI XInputClose(HANDLE device)
{
	struct controller *controller = (struct controller *)device;

	if (controller)
		controller->open = FALSE;
}

static int controller_port(HANDLE device)
{
	int port;

	for (port = 0; port < PORT_COUNT; port++)
	{
		if (device == (HANDLE)&controllers[port] && controllers[port].open)
			return port;
	}
	return -1;
}

/* debug camera (director.c): the middle button, R and F, and the wheel's
notches since the director last asked */
static BOOL debug_cam_middle = FALSE;
static BOOL debug_cam_up = FALSE;
static BOOL debug_cam_down = FALSE;
static float debug_cam_wheel = 0.0f;
static BOOL forge_tools_key, forge_browser_key, forge_flight_key, forge_grab_key, forge_rotate_key;
static int forge_vertical_input;
static BOOL forge_thrust;

int halo_linux_forge_thrust(void)
{
	int thrust;
	pthread_mutex_lock(&mouse_lock);
	thrust = forge_thrust;
	pthread_mutex_unlock(&mouse_lock);
	return thrust;
}
static unsigned int machinima_buttons;
static int machinima_roll, machinima_zoom, machinima_speed;
static float machinima_wheel;

static unsigned int machinima_shortcuts(const struct platform_input_state *input, BOOL blocked, BOOL reviewing)
{
	unsigned int buttons = 0;

	if (blocked)
		return 0;
	if (reviewing)
	{
		if (keyboard_action_down(input, HALO_KEYBOARD_THEATER_CONTROLS))
			return HALO_MACHINIMA_REVIEW_CONTROLS;
	}
	else
	{
		if (keyboard_action_down(input, HALO_KEYBOARD_FREE_CAMERA))
			return HALO_MACHINIMA_TOGGLE;
		if (keyboard_action_down(input, HALO_KEYBOARD_THIRD_PERSON))
			return HALO_CAMERA_TOGGLE_THIRD_PERSON;
	}
	if (keyboard_alt_down(input))
	{
		if (input->keys[SDL_SCANCODE_C]) buttons |= HALO_MACHINIMA_FOCUS;
		if (input->keys[SDL_SCANCODE_B]) buttons |= HALO_MACHINIMA_SAVE;
		if (input->keys[SDL_SCANCODE_N]) buttons |= HALO_MACHINIMA_LOAD;
		if (input->keys[SDL_SCANCODE_S]) buttons |= HALO_MACHINIMA_SMOOTHING;
		if (input->keys[SDL_SCANCODE_X]) buttons |= HALO_MACHINIMA_COLLISION;
		if (input->keys[SDL_SCANCODE_P]) buttons |= HALO_MACHINIMA_REVIEW;
		if (input->keys[SDL_SCANCODE_K]) buttons |= HALO_MACHINIMA_REVIEW_PLAY;
		if (input->keys[SDL_SCANCODE_PAGEUP]) buttons |= HALO_MACHINIMA_REVIEW_OLDER;
		if (input->keys[SDL_SCANCODE_PAGEDOWN]) buttons |= HALO_MACHINIMA_REVIEW_NEWER;
		if (input->keys[SDL_SCANCODE_LEFT]) buttons |= HALO_MACHINIMA_REVIEW_PREVIOUS;
		if (input->keys[SDL_SCANCODE_RIGHT]) buttons |= HALO_MACHINIMA_REVIEW_NEXT;
		if (input->keys[SDL_SCANCODE_DOWN]) buttons |= HALO_MACHINIMA_REVIEW_SLOWER;
		if (input->keys[SDL_SCANCODE_UP]) buttons |= HALO_MACHINIMA_REVIEW_FASTER;
		if (reviewing && input->keys[SDL_SCANCODE_LEFTBRACKET]) buttons |= HALO_MACHINIMA_REVIEW_PREV_CUT;
		if (reviewing && input->keys[SDL_SCANCODE_RIGHTBRACKET]) buttons |= HALO_MACHINIMA_REVIEW_NEXT_CUT;
		if (input->keys[SDL_SCANCODE_HOME]) buttons |= HALO_MACHINIMA_REVIEW_FIRST;
		if (input->keys[SDL_SCANCODE_END]) buttons |= HALO_MACHINIMA_REVIEW_LAST;
	}
	return buttons;
}

unsigned int halo_linux_machinima_keys(int reviewing, int *roll, int *zoom, int *speed, float *wheel, int *boost)
{
	unsigned int buttons;

	if (reviewing)
	{
		struct platform_input_state input;

		/* The review clock runs without the game's controllers advancing. */
		platform_input_read(&input, FALSE);
		test_input_menu_keys(&input);
		*roll = *zoom = *speed = *boost = 0;
		*wheel = 0.0f;
		return machinima_shortcuts(&input, console_is_active() || chat_typing || network_chat_typing(), TRUE);
	}
	pthread_mutex_lock(&mouse_lock);
	buttons = machinima_buttons;
	*roll = machinima_roll;
	*zoom = machinima_zoom;
	*speed = machinima_speed;
	*wheel = machinima_wheel;
	*boost = forge_thrust;
	machinima_wheel = 0.0f;
	pthread_mutex_unlock(&mouse_lock);
	return buttons;
}

void halo_linux_forge_keys(int *tools, int *flight, int *vertical)
{
	pthread_mutex_lock(&mouse_lock);
	*tools = forge_tools_key;
	*flight = forge_flight_key;
	*vertical = forge_vertical_input;
	pthread_mutex_unlock(&mouse_lock);
}

void halo_linux_forge_edit_keys(int *grab, int *rotate, int *browse)
{
	pthread_mutex_lock(&mouse_lock);
	*grab = forge_grab_key;
	*rotate = forge_rotate_key;
	*browse = forge_browser_key;
	pthread_mutex_unlock(&mouse_lock);
}

static void debug_camera_update(const struct platform_input_state *input, BOOL blocked, BOOL camera_owns_wheel)
{
	pthread_mutex_lock(&mouse_lock);
	debug_cam_middle = !blocked && !input->mouse_released &&
		input->mouse_buttons[SDL_BUTTON_MIDDLE] != 0;
	debug_cam_up = !blocked && input->keys[SDL_SCANCODE_R] != 0;
	debug_cam_down = !blocked && input->keys[SDL_SCANCODE_F] != 0;
	forge_tools_key = !blocked && input->keys[SDL_SCANCODE_F5];
	forge_browser_key = !blocked && (input->keys[SDL_SCANCODE_E] ||
		(!input->mouse_released && input->mouse_buttons[SDL_BUTTON_RIGHT]));
	forge_flight_key = !blocked && ((input->keys[SDL_SCANCODE_M] &&
		!input->keys[SDL_SCANCODE_LALT] && !input->keys[SDL_SCANCODE_RALT]) || input->keys[SDL_SCANCODE_F7] ||
		input->keys[SDL_SCANCODE_F4] || input->keys[SDL_SCANCODE_F8]);
	forge_grab_key = !blocked && !input->mouse_released && input->mouse_buttons[SDL_BUTTON_LEFT];
	forge_rotate_key = !blocked && input->keys[SDL_SCANCODE_R];
	forge_thrust = !blocked && (input->keys[SDL_SCANCODE_LSHIFT] || input->keys[SDL_SCANCODE_RSHIFT]);
	forge_vertical_input = blocked ? 0 : !!input->keys[SDL_SCANCODE_SPACE] -
		!!(input->keys[SDL_SCANCODE_LCTRL] || input->keys[SDL_SCANCODE_RCTRL] || input->keys[SDL_SCANCODE_C]);
	machinima_buttons = machinima_shortcuts(input, blocked, FALSE);
	machinima_roll = blocked ? 0 : !!input->keys[SDL_SCANCODE_G] - !!input->keys[SDL_SCANCODE_T];
	machinima_zoom = blocked ? 0 : !!input->keys[SDL_SCANCODE_PERIOD] - !!input->keys[SDL_SCANCODE_COMMA];
	machinima_speed = blocked ? 0 : !!input->keys[SDL_SCANCODE_EQUALS] - !!input->keys[SDL_SCANCODE_MINUS];
	if (camera_owns_wheel)
		machinima_wheel += input->mouse_wheel;
	else
		machinima_wheel = 0.0f;
	if (debug_cam_middle && !camera_owns_wheel)
		debug_cam_wheel += input->mouse_wheel;
	else
		debug_cam_wheel = 0.0f;
	pthread_mutex_unlock(&mouse_lock);
}

/* read by director.c (halo_linux_source_fixups.h); the wheel's notches are
returned once, then cleared */
int halo_linux_debug_camera_input(int *middle, int *up, int *down, float *wheel)
{
	pthread_mutex_lock(&mouse_lock);
	*middle = debug_cam_middle;
	*up = debug_cam_up;
	*down = debug_cam_down;
	*wheel = debug_cam_wheel;
	debug_cam_wheel = 0.0f;
	pthread_mutex_unlock(&mouse_lock);
	return TRUE;
}

/* reads a controller's state; for port 0 the keyboard, mouse, debug input
and touchscreen are merged into the first gamepad's; runs on the game's main
thread (touch_input_gamepad relies on it); returns ERROR_SUCCESS or
ERROR_DEVICE_NOT_CONNECTED for an unknown port */
DWORD WINAPI XInputGetState(HANDLE device, PXINPUT_STATE state)
{
	int port = controller_port(device);
	SDL_Gamepad *gamepads[PORT_COUNT];
	int count;
	XINPUT_GAMEPAD physical;
	XINPUT_GAMEPAD const *prompt_pad;
#ifdef HALO_OPENXR
	XINPUT_GAMEPAD xr, prompt;
	BOOL xr_connected = FALSE;
#endif
	int captured;
	BOOL physical_connected;
	BOOL prompt_connected;
	unsigned long prompt_buttons;
	int prompt_index;

	memset(state, 0, sizeof(*state));
	if (port < 0)
		return ERROR_DEVICE_NOT_CONNECTED;
#if !defined(HALO_ANDROID) && !defined(HALO_CONSOLE_NO_TEST_GAMEPADS)
	test_virtual_pads_update();
#endif
	/* (and OpenCE's: debug.virtual_gamepads, pressed by
	debug.virtual_gamepad_script) */
	virtual_gamepads_update();
	platform_pump_events();
#ifdef HALO_PORT_GYRO_SDL
	if (port == 0)
		gyro_sensors_follow();
#endif
	split_players = pc_menu_split_players() != 0;
	count = sdl_gamepads(gamepads);
#ifdef HALO_HALO2
	gamepad_state_port = port;
	first_port_pad = port_gamepad(gamepads, count, 0);
#endif
	controller_device_update((short)port, port_gamepad(gamepads, count, port));
	/* Keep physical remapping separate from the keyboard and touch controls. */
	memset(&physical, 0, sizeof(physical));
	physical_connected = port_gamepad(gamepads, count, port) != NULL;
	if (port_gamepad(gamepads, count, port))
		sdl_gamepad_state(port_gamepad(gamepads, count, port), &physical);
#ifdef HALO_HALO2
	/* (tests: HALO_TEST_PROMPT_PAD=<port>, that port's controller used, at every reading of any port) */
	{
		static int test_port = -2;

		if (test_port == -2)
			test_port = SDL_getenv("HALO_TEST_PROMPT_PAD") ? atoi(SDL_getenv("HALO_TEST_PROMPT_PAD")) : -1;
		if (test_port >= 0)
		{
			last_input_scheme = last_pad_scheme = 1;
			last_input_seen = TRUE;
			if (test_port == 0)
				FIRST_PLAYER_USED(1);
		}
	}
#endif

	prompt_pad = &physical;
	prompt_connected = physical_connected;
#ifdef HALO_OPENXR
	memset(&xr, 0, sizeof(xr));
	if (port == 0 && vr_openxr_running())
	{
		BOOL xr_menus;

		/* Peek without consuming mouse/key deltas. Keep XR focus separate
		   from SDL's remapper, with one combined raw controller hint sample. */
		xr_menus = vr_openxr_menu_active(platform_menus_active());
		xr_connected = openxr_gamepad_read(&xr, xr_menus);
		if (xr_connected)
		{
			prompt = physical;
			controller_remap_merge(&xr, &prompt);
			prompt_pad = &prompt;
			prompt_connected = TRUE;
		}
	}
	else if (port == 0)
	{
		openxr_talk_armed = openxr_talk_held = FALSE;
		openxr_layout_known = FALSE;
		openxr_layout_wait = TRUE;
	}
#endif
	/* Keep the opening chat press so even B can open it without immediately closing it. */
	chat_pad_record((short)port, &physical);
	chat_physical_pad[port] = chat_pad[port];
	/* Observe controller input before keyboard/touch merging or remapping. */
	prompt_buttons = prompt_pad->wButtons;
	for (prompt_index = 0; prompt_index < 8; prompt_index++)
		if (prompt_pad->bAnalogButtons[prompt_index] > 30) prompt_buttons |= 1UL << (16 + prompt_index);
	keyboard_prompt_pad((short)port, prompt_buttons,
		abs(prompt_pad->sThumbLX) > 12000 || abs(prompt_pad->sThumbLY) > 12000 ||
		abs(prompt_pad->sThumbRX) > 12000 || abs(prompt_pad->sThumbRY) > 12000,
		prompt_connected);
	captured = controller_remap_input((short)port, &physical, physical_connected);
	if (port == 0)
	{
		struct platform_input_state input;
		unsigned long held;
		BOOL console_active;
		BOOL camera_owns_wheel = FALSE;
		short aiming_deflection;

		platform_input_read(&input, TRUE);
		if (input.focused)
		{
			unsigned int mouse = 0;
			for (prompt_index = 0; prompt_index < PLATFORM_MOUSE_BUTTON_COUNT; prompt_index++)
				if (input.mouse_buttons[prompt_index]) mouse |= 1U << prompt_index;
			if (input.mouse_dx || input.mouse_dy || input.mouse_wheel) mouse |= 0x100;
			keyboard_prompt_keys(input.keys, sizeof(input.keys), mouse);
		}
#ifndef HALO_ANDROID
		test_input_menu_pointer(&input);
#endif
		mouse_poll(&input);
		keyboard_actions_held = 0;
		forge_keys_held = number_keys_held = game_menu_keys_held = menu_letters_held = 0;
		title_keys = 0;
		test_input_menu_keys(&input);
		keys_held_over_switch(&input);
		chat_escape_update(&input);
		/* (nothing bound while the console or a chat line, either text
		chat's, is being typed) */
		console_active = console_is_active() != 0 || chat_typing || network_chat_typing();
#if defined(HALO_GAME_BROWSER) && !defined(HALO_WEB)
		camera_owns_wheel = !console_active && !text_typing && !input.menus && !input.mouse_released &&
			!captured && director_machinima_flying();
#ifdef HALO_GUIDE
		camera_owns_wheel = camera_owns_wheel && !guide_capture;
#endif
#endif
#if defined(HALO_GAME_BROWSER) && !defined(HALO_WEB)
		/* SDL clears held keys at focus loss. Process release even when
		 * free flight takes the wheel, so the last adjustments are saved. */
		wheel_update(third_person_framing(&input,
			!console_active && !text_typing && !input.menus && !input.mouse_released && !captured
#ifdef HALO_GUIDE
			&& !guide_capture
#endif
			) || camera_owns_wheel);
#else
		wheel_update(camera_owns_wheel);
#endif
		debug_camera_update(&input, console_active, camera_owns_wheel);
		held = keyboard_bound_actions(&input);
		{
			static BOOL hud_toggle_held;
			BOOL down = (held & (1UL << HALO_KEYBOARD_TOGGLE_HUD)) != 0;
			BOOL gameplay = !console_active && !text_typing && !input.menus && !captured;

			BOOL xr_toggle = FALSE;
#ifdef HALO_OPENXR
			xr_toggle = xr_connected && openxr_hud_pressed;
#endif
#ifdef HALO_GUIDE
			gameplay = gameplay && !guide_capture;
#endif
			weapon_inspect_input_update(keyboard_action_down(&input, HALO_KEYBOARD_INSPECT),
				gameplay && !(held & (1UL << HALO_KEYBOARD_SCOREBOARD)));
#ifndef HALO_CONSOLE_NO_PLAYER_NAMES
			hud_teammate_names_input(keyboard_action_down(&input, HALO_KEYBOARD_TEAMMATE_NAMES), gameplay);
#endif
			if ((xr_toggle || (down && !hud_toggle_held)) && gameplay)
			{
				int slot;
				BOOL shift = input.keys[SDL_SCANCODE_LSHIFT] || input.keys[SDL_SCANCODE_RSHIFT];

				if (xr_toggle) hud_toggle_combat_readouts();
				/* Shift+Backquote belongs to the debug console. */
				for (slot = 0; !xr_toggle && slot < MAXIMUM_BINDINGS; slot++)
				{
					int code = bindings[HALO_KEYBOARD_TOGGLE_HUD][slot];
					if ((!shift || code != SDL_SCANCODE_GRAVE) && input_held(&input, code))
					{
						hud_toggle_combat_readouts();
						break;
					}
				}
			}
			hud_toggle_held = down;
		}
		if (console_active)
			held = 0;
		/* (what the player last used: a gamepad's button or stick, or a key
		or mouse button bound to an action) */
		{
			enum { MOVED = 8000 };
			int index;
			int used = physical.wButtons != 0 || abs(physical.sThumbLX) > MOVED || abs(physical.sThumbLY) > MOVED ||
				abs(physical.sThumbRX) > MOVED || abs(physical.sThumbRY) > MOVED;

			for (index = 0; index < 8 && !used; index++)
				used = physical.bAnalogButtons[index] > 0x40;
			pthread_mutex_lock(&mouse_lock);
			if (used)
				pad_used_ms = SDL_GetTicks();
			if (held)
				keyboard_used_ms = SDL_GetTicks();
			pthread_mutex_unlock(&mouse_lock);
		}
		keyboard_screenshot(held);
		if (!console_active)
		{
#ifdef HALO_GUIDE
			if (guide_capture)
			{
				guide_keyboard(&input, &state->Gamepad);
				guide_key_a = state->Gamepad.bAnalogButtons[XINPUT_GAMEPAD_A];
				guide_key_b = state->Gamepad.bAnalogButtons[XINPUT_GAMEPAD_B];
				state->Gamepad.bAnalogButtons[XINPUT_GAMEPAD_A] = 0;
				state->Gamepad.bAnalogButtons[XINPUT_GAMEPAD_B] = 0;
			}
			else
#endif
			if (input.menus)
			{
				menu_letters_held = menu_letters(&input);
				keyboard_gamepad(&input, &state->Gamepad);
			}
			else
				{
					int action;
					for (action = HALO_KEYBOARD_VEHICLE_SECONDARY_FIRE; action < NUMBER_OF_HALO_KEYBOARD_ACTIONS; ++action)
						if (keyboard_action_down(&input, action))
							title_keys |= 1ULL << action;
					keyboard_mode_actions(&input, camera_owns_wheel);
					keyboard_controls(held, &state->Gamepad);
				}
		}
		if (physical_connected)
			controller_remap_merge(&physical, &state->Gamepad);
		{
			/* one person in the game: every gamepad is theirs (port, this fork:
			the others' as they are, port 0's remapped above) */
			BOOL sharing = !input.menus && !pc_menu_split_players();
			int other;

			for (other = 1; other < PORT_COUNT; other++)
			{
				SDL_Gamepad *gamepad = port_gamepad(gamepads, count, other);

				if (gamepad_shares_first_port(other, sharing, gamepad != NULL, gamepad && gamepad_idle(gamepad)))
					sdl_gamepad_state(gamepad, &state->Gamepad);
			}
		}
#ifdef HALO_OPENXR
		/* OpenH1's merge stage: the runtime owns XR focus. Existing guide,
		   chat and capture ownership still process the final native pad. */
		if (xr_connected)
		{
			BOOL talk_allowed = !console_active && !input.menus && !captured;

#ifdef HALO_GUIDE
			talk_allowed = talk_allowed && !guide_capture;
#endif
			if (!talk_allowed)
				openxr_talk_armed = openxr_talk_held = FALSE;
			if (openxr_talk_held)
				keyboard_actions_held |= 1UL << HALO_KEYBOARD_PUSH_TO_TALK;
			if (!console_active)
				controller_remap_merge(&xr, &state->Gamepad);
		}
#endif
#ifdef HALO_GUIDE
		/* (CONFIRM BUTTON: RIGHT, the Guide's alone: the pads' right face
		button is its A, the bottom one its B; then the keyboard's back in) */
		if (guide_capture)
		{
			BYTE *buttons = state->Gamepad.bAnalogButtons;

			if (guide_confirm_swap)
			{
				BYTE a = buttons[XINPUT_GAMEPAD_A];

				buttons[XINPUT_GAMEPAD_A] = buttons[XINPUT_GAMEPAD_B];
				buttons[XINPUT_GAMEPAD_B] = a;
			}
			if (guide_key_a > buttons[XINPUT_GAMEPAD_A])
				buttons[XINPUT_GAMEPAD_A] = guide_key_a;
			if (guide_key_b > buttons[XINPUT_GAMEPAD_B])
				buttons[XINPUT_GAMEPAD_B] = guide_key_b;
			guide_key_a = guide_key_b = 0;
		}
#endif
		test_input_gamepad(&state->Gamepad);
#ifdef HALO_HALO2
		{ void halo2_test_pad_apply(XINPUT_GAMEPAD *pad); halo2_test_pad_apply(&state->Gamepad); }
#endif
		touch_input_gamepad(&state->Gamepad);
#if defined(HALO_ANDROID) || defined(HALO_WEB)
		touch_input_controls(&state->Gamepad, input.menus);
#endif
#ifdef HALO_GUIDE
		{
			/* (the first player's own gamepads: port 0's, and those sharing
			its player) */
			SDL_Gamepad *own[PORT_COUNT];
			int own_count = 0, other;

			if (port_gamepad(gamepads, count, 0))
				own[own_count++] = port_gamepad(gamepads, count, 0);
			for (other = 1; other < PORT_COUNT; other++)
			{
				if (port_gamepad_shared[other] && port_gamepad(gamepads, count, other))
					own[own_count++] = port_gamepad(gamepads, count, other);
			}
#ifdef HALO_CAPTURE
			/* (first: a capture's Back is not DELTA's hold, nor, cleared from
			the pad, a release that would make a tap: guide_asks cancels the
			hold while capture_combination is set) */
			capture_asks(&input, own, own_count, &state->Gamepad);
#endif
			guide_asks(&input, own, own_count, &state->Gamepad);
		}
		guide_take(&state->Gamepad);
#ifdef HALO_OPENXR
		if (guide_capture)
			openxr_talk_armed = openxr_talk_held = FALSE;
#endif
#endif
		/* (a right stick dead zone set below it aims from that) */
		aiming_deflection = halo_stick_dead_range(1);
		if (aiming_deflection > STICK_AIMING_DEFLECTION)
			aiming_deflection = STICK_AIMING_DEFLECTION;
		if (abs(state->Gamepad.sThumbRX) > aiming_deflection ||
			abs(state->Gamepad.sThumbRY) > aiming_deflection)
		{
			pthread_mutex_lock(&mouse_lock);
			stick_aimed_ms = SDL_GetTicks();
			pthread_mutex_unlock(&mouse_lock);
		}
	}
	else if (port_gamepad(gamepads, count, port))
	{
		state->Gamepad = physical;
	}
	/* Record the owner's navigation before suppressing their gameplay input. */
	chat_pad_record((short)port, &state->Gamepad);
	chat_pad_hold_over((short)port, &state->Gamepad);
	/* (and a vote running takes the first controller's D-pad left and
	right: network_votekick.c) */
	if (port == 0)
		vote_pad_hold_over(&state->Gamepad);
	if (captured) memset(&state->Gamepad, 0, sizeof(state->Gamepad));

	if (memcmp(&state->Gamepad, &controllers[port].previous, sizeof(state->Gamepad)))
	{
		controllers[port].packet_number++;
		controllers[port].previous = state->Gamepad;
	}
	state->dwPacketNumber = controllers[port].packet_number;
	return ERROR_SUCCESS;
}

#ifdef HALO_HALO2
#define GUIDE_BUZZ_TIME 120
#define GUIDE_BUZZ_LOW 0x3000
#define GUIDE_BUZZ_HIGH 0x5000
static Uint64 guide_buzz_until;

void platform_guide_buzz(void)
{
	SDL_Gamepad *gamepads[PORT_COUNT];
	int count = sdl_gamepads(gamepads), port;

	guide_buzz_until = SDL_GetTicks() + GUIDE_BUZZ_TIME;
	for (port = 0; port < PORT_COUNT; port++)
	{
		if ((port == 0 || port_gamepad_shared[port]) && port_gamepad(gamepads, count, port))
			SDL_RumbleGamepad(port_gamepad(gamepads, count, port), GUIDE_BUZZ_LOW, GUIDE_BUZZ_HIGH, GUIDE_BUZZ_TIME);
	}
}
#endif

DWORD WINAPI XInputSetState(HANDLE device, PXINPUT_FEEDBACK feedback)
{
	int port = controller_port(device);
	SDL_Gamepad *gamepads[PORT_COUNT];
	int count;

	if (!feedback)
		return ERROR_INVALID_PARAMETER;
	feedback->Header.dwStatus = ERROR_SUCCESS;
	if (port < 0)
		return ERROR_DEVICE_NOT_CONNECTED;
#ifdef HALO_OPENXR
	/* OpenH1's motor-to-hand mapping, refreshed like SDL's existing rumble. */
	if (port == 0)
	{
		vr_openxr_motor(1 - vr_openxr_weapon_hand(), feedback->Rumble.wLeftMotorSpeed / 65535.0f, 0.1f);
		vr_openxr_motor(vr_openxr_weapon_hand(), feedback->Rumble.wRightMotorSpeed / 65535.0f, 0.1f);
	}
#endif
#if defined(HALO_ANDROID) || defined(HALO_WEB)
	/* the phone vibrates for the touch controls' player (in a browser, where
	it can) */
	if (port == 0)
		touch_input_rumble(feedback->Rumble.wLeftMotorSpeed, feedback->Rumble.wRightMotorSpeed);
#endif
	Uint16 low = feedback->Rumble.wLeftMotorSpeed, high = feedback->Rumble.wRightMotorSpeed;
#ifdef HALO_HALO2
	if (port == 0 && SDL_GetTicks() < guide_buzz_until)
	{
		low = low > GUIDE_BUZZ_LOW ? low : GUIDE_BUZZ_LOW;
		high = high > GUIDE_BUZZ_HIGH ? high : GUIDE_BUZZ_HIGH;
	}
#endif
	count = sdl_gamepads(gamepads);
	if (port_gamepad(gamepads, count, port))
	{
		/* the game refreshes the motors every frame; rumble a little longer
		than that so they do not stutter */
		SDL_RumbleGamepad(port_gamepad(gamepads, count, port), low,
			high, 100);
	}
	if (port == 0)
	{
		int other;

		/* (and the gamepads sharing port 0's player: XInputGetState) */
		for (other = 1; other < PORT_COUNT; other++)
		{
			if (port_gamepad_shared[other] && port_gamepad(gamepads, count, other))
			{
				SDL_RumbleGamepad(port_gamepad(gamepads, count, other), low,
					high, 100);
			}
		}
	}
	return ERROR_SUCCESS;
}

DWORD WINAPI XInputDebugInitKeyboardQueue(PXINPUT_DEBUG_KEYQUEUE_PARAMETERS parameters)
{
	(void)parameters;
	return ERROR_SUCCESS;
}

DWORD WINAPI XInputDebugGetKeystroke(PXINPUT_DEBUG_KEYSTROKE keystroke)
{
	struct platform_keystroke next;

	memset(keystroke, 0, sizeof(*keystroke));
	while (platform_next_keystroke(&next))
	{
		BOOL key_up = (next.flags & XINPUT_DEBUG_KEYSTROKE_FLAG_KEYUP) != 0;

		/* key ups always pass, so no key is left latched down; while typing,
		escape does not (it cancels, as B: the game's own escape leaves the
		menus, main.c); text chat's line and log take every key, escape
		included (chat.c: it closes them), as OpenCE's text chat's line does
		(network_chat.c) */
#ifdef HALO_GUIDE
		/* (the Guide takes the keys: only their key ups pass) */
		if (guide_capture && !key_up && !console_is_active() && !text_typing)
			continue;
#endif
		if (key_up || (next.virtual_key == VK_OEM_3_BACKQUOTE &&
			(next.flags & XINPUT_DEBUG_KEYSTROKE_FLAG_SHIFT)) || console_is_active() || chat_typing ||
			network_chat_typing() ||
			(text_typing && next.virtual_key != 0x1B /* escape */))
		{
			keystroke->VirtualKey = next.virtual_key;
			keystroke->Ascii = next.ascii;
			keystroke->Flags = next.flags;
			return ERROR_SUCCESS;
		}
	}
	return ERROR_HANDLE_EOF;
}

int halo_console_wheel_steps(void)
{
	int steps;

	pthread_mutex_lock(&mouse_lock);
	steps = (int)console_wheel_accumulated;
	console_wheel_accumulated -= (float)steps;
	pthread_mutex_unlock(&mouse_lock);
	return steps;
}


#ifdef HALO_HALO2
/* (port, Halo 2 and Halo 3 modes: Project Ark's xinput_sdl.c) the campaign
harnesses' "@aim pad lx ly rx ry buttons reads" (player_control.c): the
sticks (-1 to 1) and buttons held for that many pad reads - buttons 1 the
right trigger, 2 the left, 4 the left stick's click, 8 A, 16 B, 32 the
right stick's click, 64 Y, 128 X, 256 white, 512 black, 1024 Back -, let go in a
cutscene (a press there skips it) */
static struct
{
	float sticks[4];
	int trigger;
	int reads;
} halo2_test_pad_hold;

void test_input_hold_pad(float lx, float ly, float rx, float ry, int trigger, int reads)
{
	halo2_test_pad_hold.sticks[0] = lx;
	halo2_test_pad_hold.sticks[1] = ly;
	halo2_test_pad_hold.sticks[2] = rx;
	halo2_test_pad_hold.sticks[3] = ry;
	halo2_test_pad_hold.trigger = trigger;
	halo2_test_pad_hold.reads = reads;
}

void halo2_test_pad_apply(XINPUT_GAMEPAD *pad)
{
	extern unsigned char cinematic_in_progress(void);

	static int held, held_trigger;

	if (halo2_test_pad_hold.reads > 0 && cinematic_in_progress())
		halo2_test_pad_hold.reads = 0;
	if (halo2_test_pad_hold.reads <= 0)
	{
		/* (a hold ended: what it set let go - the state is the caller's,
		kept from read to read, and nothing else clears a trigger or a
		button that no pad holds) */
		if (held)
		{
			int b;

			held = 0;
			pad->sThumbLX = pad->sThumbLY = pad->sThumbRX = pad->sThumbRY = 0;
			for (b = 0; b < 8; b++)
				pad->bAnalogButtons[b] = 0;
			pad->wButtons &= (WORD)~(XINPUT_GAMEPAD_LEFT_THUMB | XINPUT_GAMEPAD_RIGHT_THUMB | XINPUT_GAMEPAD_BACK);
		}
		return;
	}
	/* (a hold whose buttons changed lets go of
	the ones it no longer holds - they stayed down before, as a release does
	not come from anywhere else) */
	if (held && halo2_test_pad_hold.trigger != held_trigger)
	{
		int b;

		for (b = 0; b < 8; b++)
			pad->bAnalogButtons[b] = 0;
		pad->wButtons &= (WORD)~(XINPUT_GAMEPAD_LEFT_THUMB | XINPUT_GAMEPAD_RIGHT_THUMB | XINPUT_GAMEPAD_BACK);
	}
	held_trigger = halo2_test_pad_hold.trigger;
	held = 1;
	halo2_test_pad_hold.reads--;
	pad->sThumbLX = (SHORT)(halo2_test_pad_hold.sticks[0] * 32767.0f);
	pad->sThumbLY = (SHORT)(halo2_test_pad_hold.sticks[1] * 32767.0f);
	pad->sThumbRX = (SHORT)(halo2_test_pad_hold.sticks[2] * 32767.0f);
	pad->sThumbRY = (SHORT)(halo2_test_pad_hold.sticks[3] * 32767.0f);
	if (halo2_test_pad_hold.trigger & 1)
		pad->bAnalogButtons[XINPUT_GAMEPAD_RIGHT_TRIGGER] = 255;
	if (halo2_test_pad_hold.trigger & 2)
		pad->bAnalogButtons[XINPUT_GAMEPAD_LEFT_TRIGGER] = 255;
	if (halo2_test_pad_hold.trigger & 4)
		pad->wButtons |= XINPUT_GAMEPAD_LEFT_THUMB;
	if (halo2_test_pad_hold.trigger & 8)
		pad->bAnalogButtons[XINPUT_GAMEPAD_A] = 255;
	if (halo2_test_pad_hold.trigger & 16)
		pad->bAnalogButtons[XINPUT_GAMEPAD_B] = 255;
	if (halo2_test_pad_hold.trigger & 32)
		pad->wButtons |= XINPUT_GAMEPAD_RIGHT_THUMB;
	if (halo2_test_pad_hold.trigger & 64)
		pad->bAnalogButtons[XINPUT_GAMEPAD_Y] = 255;
	if (halo2_test_pad_hold.trigger & 128)
		pad->bAnalogButtons[XINPUT_GAMEPAD_X] = 255;
	if (halo2_test_pad_hold.trigger & 256)
		pad->bAnalogButtons[XINPUT_GAMEPAD_WHITE] = 255;
	if (halo2_test_pad_hold.trigger & 512)
		pad->bAnalogButtons[XINPUT_GAMEPAD_BLACK] = 255;
	/* (Back: the scoreboard while held) */
	if (halo2_test_pad_hold.trigger & 1024)
		pad->wButtons |= XINPUT_GAMEPAD_BACK;
}
#endif


#ifdef HALO_HALO2
static int input_blocked(void)
{
	static int checked, blocked;

	if (!checked)
	{
		checked = 1;
		blocked = !strncmp(config_string("debug.network_test"), "monitor:", 8);
	}
	return blocked;
}

/* whether both sticks are clicked in now, on any pad, or the keyboard's
Crouch and Zoom are held (the stick clicks' actions) - for a screen drawn
while nothing else reads input (Halo 3's loading screen's date egg). Reads
the pads as they are, taking no taps from the game's own reading */
int halo_stick_clicks_held(void)
{
	SDL_Gamepad *gamepads[PORT_COUNT];
	struct platform_input_state input;
	int count, k, slot, crouch = 0, zoom = 0;

	if (input_blocked())
		return 0;
#if !defined(HALO_ANDROID) && !defined(HALO_CONSOLE_NO_TEST_GAMEPADS)
	test_virtual_pads_update();
#endif
	platform_pump_events();
	count = sdl_gamepads(gamepads);
	for (k = 0; k < count; k++)
	{
		if (gamepads[k] && SDL_GetGamepadButton(gamepads[k], SDL_GAMEPAD_BUTTON_LEFT_STICK) &&
			SDL_GetGamepadButton(gamepads[k], SDL_GAMEPAD_BUTTON_RIGHT_STICK))
			return 1;
	}
	platform_input_read(&input, FALSE);
	bindings_read();
	for (slot = 0; slot < MAXIMUM_BINDINGS; slot++)
	{
		crouch |= input_held(&input, bindings[HALO_KEYBOARD_CROUCH][slot]) != 0;
		zoom |= input_held(&input, bindings[HALO_KEYBOARD_ZOOM][slot]) != 0;
	}
	return crouch && zoom;
}
#endif
