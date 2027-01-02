/*
HALO_KEYBOARD.H

The keyboard and mouse's own controls (port/common/input/host/xinput_sdl.c): in the
game they do not drive the first controller, as they do in the menus, but
the player's actions themselves, by the bindings in config.toml's
[controls] (Settings > Controls Setup changes them). The game takes them
with the first controller's (source/input/input_abstraction.c), so the
profile's button layout is the controller's alone, and reloading has a key
of its own (source/game/player_control.c).
*/

#ifndef HALO_KEYBOARD_H
#define HALO_KEYBOARD_H

enum halo_keyboard_action
{
	HALO_KEYBOARD_MOVE_FORWARD,
	HALO_KEYBOARD_MOVE_BACKWARD,
	HALO_KEYBOARD_STRAFE_LEFT,
	HALO_KEYBOARD_STRAFE_RIGHT,
	HALO_KEYBOARD_JUMP,
	HALO_KEYBOARD_CROUCH,
	HALO_KEYBOARD_FIRE,
	HALO_KEYBOARD_THROW_GRENADE,
	HALO_KEYBOARD_MELEE,
	HALO_KEYBOARD_RELOAD,
	HALO_KEYBOARD_ZOOM,
	HALO_KEYBOARD_SWITCH_WEAPON,
	HALO_KEYBOARD_SWITCH_GRENADE,
	HALO_KEYBOARD_ACTION,
	HALO_KEYBOARD_FLASHLIGHT,
	/* (these two press the controller's Back and Start, which the menus
	read from it) */
	HALO_KEYBOARD_SCOREBOARD,
	HALO_KEYBOARD_PAUSE,
	HALO_KEYBOARD_SCREENSHOT,
	/* (voice chat's, which the game itself does not read:
	halo_push_to_talk_held) */
	HALO_KEYBOARD_PUSH_TO_TALK,
	/* text chat's (port/linux/game/chat.c reads them; the game does not):
	a line to everyone, to the team, and the recent lines */
	HALO_KEYBOARD_CHAT_ALL,
	HALO_KEYBOARD_CHAT_TEAM,
	HALO_KEYBOARD_CHAT_LOG,
	/* (OpenCE's text chat's, which the game itself does not read: a line to
	everyone, or to the team: port/linux/game/network_chat.c) */
	HALO_KEYBOARD_CHAT,
	HALO_KEYBOARD_TEAM_CHAT,
	/* (the players' votes', yes and no in the vote running: port/linux/game/
	network_votekick.c, read with the chat's keys) */
	HALO_KEYBOARD_VOTE_YES,
	HALO_KEYBOARD_VOTE_NO,
	/* (ChupathingyCE's voice chat: the next channel; port/linux/game/voice_game.c) */
	HALO_KEYBOARD_VOICE_CHANNEL,
	HALO_KEYBOARD_TOGGLE_HUD,
	HALO_KEYBOARD_USE_EQUIPMENT,
	HALO_KEYBOARD_THIRD_PERSON,
	HALO_KEYBOARD_FREE_CAMERA,
	HALO_KEYBOARD_THEATER_CONTROLS,
	/* Win64's unsigned long holds 32 actions. Read additional local
	 * shortcuts directly from their bindings, outside the game mask. */
	NUMBER_OF_HALO_KEYBOARD_FLAGS,
	HALO_KEYBOARD_TEAMMATE_NAMES = NUMBER_OF_HALO_KEYBOARD_FLAGS,
	HALO_KEYBOARD_INSPECT,
	HALO_KEYBOARD_VEHICLE_SECONDARY_FIRE,
	HALO_KEYBOARD_WALK,
#ifdef HALO_HALO2
	HALO_KEYBOARD_DUAL_WIELD,
	HALO_KEYBOARD_FIRE_LEFT,
	HALO_KEYBOARD_EQUIPMENT,
	HALO_KEYBOARD_RELOAD_LEFT,
#endif
	NUMBER_OF_HALO_KEYBOARD_ACTIONS
};

/* the actions the keyboard and mouse hold for the player on the controller
(the first NUMBER_OF_HALO_KEYBOARD_FLAGS): theirs is the first's; none while a
menu or the console is up, or a chat line is typed */
unsigned long halo_keyboard_actions(short controller_index);
/* Current binding label, slot 0/1; zero and empty for unbound or invalid inputs. */
int halo_keyboard_binding_label(int action, int slot, char *shown, unsigned int size);
/* whether voice chat's push to talk is held (controls.push_to_talk), in the
game and in the menus alike */
int halo_push_to_talk_held(void);
int halo_weapon_inspect_consume(short local);

/* the number keys (1 to 9) down while the game has the keyboard, as the
actions are, bit 0 for 1: whatever they are bound to (the Shadowrun
mode's item slots read 1 and 2, shadowrun_buy_menu.c) */
unsigned long halo_keyboard_number_keys(void);

/* the keys an in-game menu of the port's reads while the game has the
keyboard, whatever they are bound to (the Shadowrun mode's buy menu,
shadowrun_buy_menu.c): B, its open and close key, and the menus' back keys,
Escape and Backspace (Escape is also the pause key's) */
#define HALO_KEYBOARD_GAME_MENU_B 0x1UL
#define HALO_KEYBOARD_GAME_MENU_BACK 0x2UL
unsigned long halo_keyboard_game_menu_keys(void);

/* the letter keys (A to Z) down while the menus have the keyboard, bit 0
for A to bit 25 for Z: none while the console, text chat, the Guide or a
text box takes it (the main menu's Konami code, menu_functions.c) */
unsigned long halo_keyboard_menu_letters(void);

/* whether an action has a key or button bound to it */
int halo_keyboard_action_bound(int action);

/* the game's button prompts show the keyboard's keys, not the
controller's buttons (the keyboard or mouse used last, unless
input.keyboard_prompts is false: platform_prompt_scheme), and the key of an action as the menus name it ("E", "Space", "Mouse
Left"): 0 for one with none (xinput_sdl.c) */
int halo_keyboard_prompts(void);
#ifdef HALO_HALO2
int halo_keyboard_prompts_player(int local_player_index);
#endif
unsigned long long halo_keyboard_title_actions(short controller_index);
int halo_keyboard_action_shown(int action, char *shown, unsigned long size);

/* Forge's monitor's keys (port/common/modes/forge/game/forge.c): config.toml's
controls.forge_*, each up to two keys, mouse buttons or wheel turns named as
the actions' are, read with them. Only Forge reads them, and only while its
player is the monitor, so they may share keys with the actions (Space flies
up and jumps). Held while the game has the keyboard, as the actions are;
the monitor flies with the movement keys (controls.move_*) and looks with
the mouse */
enum halo_forge_key
{
	HALO_FORGE_KEY_UP,
	HALO_FORGE_KEY_DOWN,
	HALO_FORGE_KEY_FAST,
	HALO_FORGE_KEY_GRAB,
	HALO_FORGE_KEY_ROTATE,
	HALO_FORGE_KEY_NEARER,
	HALO_FORGE_KEY_FARTHER,
	HALO_FORGE_KEY_COPY,
	HALO_FORGE_KEY_DELETE,
	HALO_FORGE_KEY_UPRIGHT,
	HALO_FORGE_KEY_SPEED,
	HALO_FORGE_KEY_NUDGE,
	HALO_FORGE_KEY_MENU,
	HALO_FORGE_KEY_MONITOR,
	NUMBER_OF_HALO_FORGE_KEYS
};

/* the Forge keys held (a bit for each halo_forge_key), and a key's first
binding as the prompts show it ("Mouse Left", "E"; 0 for none) */
unsigned long halo_forge_keys(void);
int halo_forge_key_shown(int key, char *shown, unsigned long size);

/* text chat's line is being typed, or its log is open (chat.c): the
keyboard's keys go to it alone, as with the console (none drives the
player or the menus) */
void platform_chat_typing(int typing);

/* escape was pressed while text chat's line or log was up (once for each
press): it closes them even if its keystroke never reaches the chat */
int platform_chat_escape(void);

/* the first controller's buttons (with the touch controls'), as the text
chat's on-screen keyboard reads them: a bit for each (port/linux/game/
network_chat.c). The game gets none of the controller while that keyboard is
up (network_chat_keyboard_open), nor the touch controls' stick and look */
enum halo_chat_pad_button
{
	HALO_CHAT_PAD_UP,
	HALO_CHAT_PAD_DOWN,
	HALO_CHAT_PAD_LEFT,
	HALO_CHAT_PAD_RIGHT,
	HALO_CHAT_PAD_A,
	HALO_CHAT_PAD_B,
	HALO_CHAT_PAD_X,
	HALO_CHAT_PAD_Y,
	HALO_CHAT_PAD_START,
	/* the left stick, pushed most of the way */
	HALO_CHAT_PAD_STICK_UP,
	HALO_CHAT_PAD_STICK_DOWN,
	HALO_CHAT_PAD_STICK_LEFT,
	HALO_CHAT_PAD_STICK_RIGHT,
	NUMBER_OF_HALO_CHAT_PAD_BUTTONS
};

unsigned long halo_chat_pad_buttons(void);
/* whether the first player last used a controller (a button pressed, a
stick moved) rather than the keyboard and mouse: the vote's box shows the
D-pad's keys then (port/linux/game/network_votekick.c) */
int halo_gamepad_last_used(void);
/* Raw physical snapshot: suppress the button which opened controller chat. */
unsigned long halo_chat_pad_buttons_for_port(short port);
/* the taps on the touchscreen outside the menus since the last call while
that keyboard is up, and where the latest was (0 to 1 across and down the
window) */
int halo_chat_taps(float *x, float *y);
/* whether the touch controls hold the screen's bottom left, where the chat
then goes at the top left: on Android, and in a browser once its touch
controls have been used */
int halo_chat_touch_layout(void);
/* Native camera hotkeys. */
enum
{
	HALO_MACHINIMA_TOGGLE = 1 << 0,
	HALO_MACHINIMA_FOCUS = 1 << 1,
	HALO_MACHINIMA_SAVE = 1 << 2,
	HALO_MACHINIMA_LOAD = 1 << 3,
	HALO_MACHINIMA_SMOOTHING = 1 << 4,
	HALO_MACHINIMA_COLLISION = 1 << 5,
	HALO_MACHINIMA_REVIEW = 1 << 6,
	HALO_MACHINIMA_REVIEW_PLAY = 1 << 7,
	HALO_MACHINIMA_REVIEW_PREVIOUS = 1 << 8,
	HALO_MACHINIMA_REVIEW_NEXT = 1 << 9,
	HALO_MACHINIMA_REVIEW_SLOWER = 1 << 10,
	HALO_MACHINIMA_REVIEW_FASTER = 1 << 11,
	HALO_MACHINIMA_REVIEW_FIRST = 1 << 12,
	HALO_MACHINIMA_REVIEW_LAST = 1 << 13,
	HALO_MACHINIMA_REVIEW_CONTROLS = 1 << 14,
	HALO_MACHINIMA_REVIEW_OLDER = 1 << 15,
	HALO_MACHINIMA_REVIEW_NEWER = 1 << 16,
	HALO_CAMERA_TOGGLE_THIRD_PERSON = 1 << 17,
	HALO_MACHINIMA_REVIEW_PREV_CUT = 1 << 18,
	HALO_MACHINIMA_REVIEW_NEXT_CUT = 1 << 19
};
unsigned int halo_linux_machinima_keys(int reviewing, int *roll, int *zoom, int *speed, float *wheel, int *boost);

/* the mouse wheel's notches turned while a chat line is typed, since the
last call (up positive): they scroll the lines, not the weapons */
int halo_chat_wheel_steps(void);

#endif
